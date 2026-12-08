---
status: learning
tags: [databases, sql-server]
updated: 2026-12
---

# SQL Server Query Optimization & Execution Plans — Decision Guide

> SQL Server Engineering Handbook | Guide 03 | Baseline: SQL Server 2022, compatibility level 160 | Audience: developers, DBAs, architects and engineering agents

**Purpose:** choose evidence-driven interventions that improve workload latency, throughput and resource efficiency without changing business semantics or weakening isolation. This guide follows Guide 02 (Indexing Strategy). Examples are original, synthetic and designed for a disposable SQL Server instance. They have not been executed against a live engine; predicted plan shapes are hypotheses, not captured results.

## 1. Core principles and mental models

Query optimization is a constrained engineering problem, not a search for the smallest graphical plan cost. A good plan meets business correctness, latency and concurrency requirements within CPU, memory, I/O and operational budgets.

| Principle | Engineering implication |
|---|---|
| Correctness first | Preserve duplicates, NULL behavior, precision, ordering guarantees and transactional semantics. |
| Optimize the workload | Rank queries by total resource use and business impact, not only single-execution duration. |
| Estimates drive choices | Incorrect row estimates can distort join selection, access paths and memory grants. |
| Plans are contextual | Parameters, distribution, statistics, indexes, compatibility, SET options and available resources matter. |
| Measure before and after | Capture comparable inputs and workload conditions; include writes and concurrency. |
| Prefer reversible changes | Start with query shape, targeted statistics and justified indexes; use hints only with evidence. |

### Latency is not CPU time

Elapsed time includes execution, waiting, and potentially client consumption. CPU time measures processor work across workers; in a parallel query it can exceed elapsed time. Logical reads represent page accesses, not necessarily distinct pages or physical disk operations. A low-CPU request can still be slow due to blocking, I/O or memory waits. A fast single execution may be expensive at 10,000 executions per minute.

For a query executed N times, total CPU is approximately N × mean CPU. A 5 ms saving at 100,000 executions saves approximately 500 CPU-seconds, before accounting for changing workload conditions.

## 2. Architecture and internal mechanisms

```mermaid
flowchart TD
 A[SQL statement and parameters] --> B[Parse and bind]
 B --> C[Logical relational expression]
 C --> D[Optimizer transformations and search]
 S[Statistics and cardinality estimates] --> D
 I[Indexes and schema metadata] --> D
 D --> E[Selected physical plan]
 E --> F[Execution engine]
 F --> G[Rows and runtime counters]
 E --> H[Plan cache when eligible]
 G --> J[Query Store when enabled and captured]
 H --> F
```

### 2.1 Compilation and reuse

SQL Server resolves names and types, transforms expressions and searches candidate physical implementations using estimated costs. Search is bounded; the chosen plan is not guaranteed globally optimal. Eligible plans may be cached and reused, avoiding repeated compilation. Recompilation can follow schema/statistics changes, explicit requests or other engine conditions. Distinguish plan cache (transient) from Query Store (historical, database-scoped, policy-limited).

### 2.2 Cardinality and statistics

Cardinality is the expected number of rows produced by an operator. Statistics include a histogram on the leading statistics column (up to 200 steps) and density information. Composite statistics do not provide a full multidimensional histogram. Skew, correlations, expressions, stale samples, ascending values and missing information may lead to estimate errors. Compatibility level influences cardinality estimator behavior and feature availability; changing it is a workload-wide release, not a local tuning shortcut.

### 2.3 Execution mechanics

Physical operators consume and produce rows. Row mode processes rows individually; batch mode processes groups of rows and can be available on eligible rowstore workloads starting with SQL Server 2019. Sorts and hash operations may need execution memory. Insufficient grants can cause tempdb spills; oversized grants can reduce concurrent throughput. Parallel plans use exchanges to redistribute work; uneven distribution can limit scaling. Neither parallelism nor a spill warning alone establishes the root cause.

### 2.4 Version-aware features

| Feature | SQL Server introduction / typical minimum compatibility | Qualification |
|---|---|---|
| Batch-mode memory grant feedback | 2017 / 140 | Eligible batch-mode plans |
| Row-mode memory grant feedback | 2019 / 150 | Eligible row-mode plans |
| Batch mode on rowstore | 2019 / 150 | Optimizer eligibility; not every query |
| Table variable deferred compilation | 2019 / 150 | First execution informs compilation; no column histogram |
| Scalar UDF inlining | 2019 / 150 | Function and calling context must qualify |
| Parameter Sensitive Plan (PSP) optimization | 2022 / 160 | Eligible parameterized queries; multiple variants possible |
| Persisted/percentile memory grant feedback | 2022 / 140+ for applicable feedback | Requires Query Store read-write for persistence improvements; mode-specific eligibility still applies |
| Optional Parameter Plan Optimization (OPPO) | 2025 / 170 | Eligible optional predicates; not part of this lab baseline |

Engine version, compatibility, configuration, edition and current updates all matter. Verify official feature requirements before adoption.

## 3. Capability comparison matrices

### 3.1 Access methods and joins

| Operator | Good fit | Investigate when | Typical evidence |
|---|---|---|---|
| Index seek | Selective predicates on usable keys | Large range or expensive residual filtering | Seek predicates, rows read vs returned |
| Index/table scan | Large fraction of table, narrow covering index | Tiny result with large reads | Pages read, residual predicate |
| Key/RID lookup | Few rows need missing columns | Repeated thousands of times | Actual executions and reads |
| Nested loops | Small outer input and cheap inner access | Outer estimate far below actual | Repeated inner work |
| Hash match | Larger unsorted inputs, equality joins | Spills or large build input | Grant, warnings, build/probe rows |
| Merge join | Inputs ordered by join keys | Sort overhead or duplicate handling | Ordering, sort and many-to-many properties |
| Sort | Required ordering or grouping | Spill, large grant, avoidable ordering | Order keys, memory and spill details |
| Stream aggregate | Input ordered by grouping keys | Extra sort required | Input ordering |
| Hash aggregate | Unordered grouping | Many groups, spills | Estimated and actual groups |
| Spool | Reuse or correctness-related protection | High tempdb use or repeated rewinds | Rebinds, rewinds, purpose |
| Exchange | Parallel execution | Skew or exchange overhead | Per-thread counters, waits |

### 3.2 Intervention selection

| Intervention | Use when | Costs / limitations |
|---|---|---|
| SARGable rewrite | Expressions prevent efficient access | Must preserve boundary and NULL semantics |
| Covering index | Repeated lookup/read overhead | Storage, DML, log and maintenance cost |
| Targeted statistics update | Evidence of stale/misrepresentative distribution | Scan/sample cost and recompilation |
| Temporary table | Intermediate results need a compilation boundary or statistics | tempdb and extra writes |
| PSP | Eligible parameter skew at level 160 | More cached variants; not universal |
| OPTION (RECOMPILE) | Strong per-execution variation, tolerable compile cost | CPU, reduced reuse |
| OPTIMIZE FOR UNKNOWN | Average-like plan is robust across inputs | May harm extremes |
| Query Store plan forcing | Verified plan-choice regression | Plan can age or fail to force |
| Query Store hint | Controlled mitigation without application deployment | Override risk; monitor and expire |
| Resource/concurrency tuning | Wait evidence shows environmental bottleneck | Wider workload effects |

## 4. Decision trees and selection criteria

```mermaid
flowchart TD
 A[Slow request or regression] --> B[Capture inputs, time, waits, plan and reads]
 B --> C{Dominant waiting?}
 C -->|Yes| D[Identify blocking, I/O, grant or client bottleneck]
 C -->|No or mixed| E{Large estimate error?}
 E -->|Yes| F[Check statistics, skew, correlations and predicates]
 E -->|No| G{Excessive rows read or repeated work?}
 F --> H[Choose targeted rewrite, stats or parameter strategy]
 G -->|Yes| I[Evaluate access path, index or query shape]
 G -->|No| J[Inspect CPU, sort, hash and parallelism]
 D --> K[Benchmark candidate under concurrency]
 H --> K
 I --> K
 J --> K
 K --> L{Correct and meets workload gates?}
 L -->|Yes| M[Canary, observe and document]
 L -->|No| N[Revert and refine hypothesis]
```

```mermaid
flowchart TD
 A[Different parameters have different optimal plans] --> B{Eligible PSP at level 160?}
 B -->|Yes| C[Inspect dispatcher and variants]
 B -->|No or insufficient| D{Compilation cost acceptable?}
 C --> E[Measure all parameter cohorts]
 D -->|Yes| F[Test statement recompile]
 D -->|No| G[Test robust plan or parameterized query branches]
 F --> E
 G --> E
 E --> H{All cohorts within SLO?}
 H -->|Yes| I[Release with monitoring]
 H -->|No| J[Revisit indexes, data model or routing]
```

Do not treat these trees as automatic remediation. A blocking problem can coexist with bad estimates, and fixing either can expose the other.

## 5. Practical implementation examples

### 5.1 Disposable lab setup

Run in SSMS or sqlcmd on a nonproduction SQL Server 2022 instance. `GO` is a client batch separator. Use a principal with permission to create a database and objects. Stop on errors (sqlcmd `-b` is useful); do not continue if the database already exists. Data contains no real customer information.

```sql
USE master;
GO
IF DB_ID(N'QueryOptimizationLab') IS NOT NULL
    THROW 50001, 'Lab already exists; use a fresh instance or review it.', 1;
GO
CREATE DATABASE QueryOptimizationLab;
GO
ALTER DATABASE QueryOptimizationLab SET COMPATIBILITY_LEVEL = 160;
ALTER DATABASE QueryOptimizationLab SET QUERY_STORE = ON
    (OPERATION_MODE = READ_WRITE, QUERY_CAPTURE_MODE = ALL,
     MAX_STORAGE_SIZE_MB = 256, INTERVAL_LENGTH_MINUTES = 5,
     WAIT_STATS_CAPTURE_MODE = ON);
GO
USE QueryOptimizationLab;
GO
CREATE TABLE dbo.Customers
(
    CustomerId int NOT NULL PRIMARY KEY,
    Segment varchar(12) NOT NULL
);
CREATE TABLE dbo.Orders
(
    OrderId bigint NOT NULL PRIMARY KEY CLUSTERED,
    CustomerId int NOT NULL REFERENCES dbo.Customers(CustomerId),
    OrderDate datetime2(0) NOT NULL,
    Status varchar(12) NOT NULL,
    Amount decimal(12,2) NOT NULL,
    Notes varchar(200) NOT NULL
);
GO
;WITH D AS (SELECT n FROM (VALUES(0),(1),(2),(3),(4),(5),(6),(7),(8),(9)) v(n)),
N AS (SELECT 1+a.n+10*b.n+100*c.n AS n FROM D a CROSS JOIN D b CROSS JOIN D c)
INSERT dbo.Customers(CustomerId, Segment)
SELECT n, CASE WHEN n=1 THEN 'Enterprise' ELSE 'Retail' END FROM N;
GO
;WITH D AS (SELECT n FROM (VALUES(0),(1),(2),(3),(4),(5),(6),(7),(8),(9)) v(n)),
N AS (SELECT 1+a.n+10*b.n+100*c.n+1000*d.n+10000*e.n+100000*f.n AS n
      FROM D a CROSS JOIN D b CROSS JOIN D c CROSS JOIN D d CROSS JOIN D e CROSS JOIN D f)
INSERT dbo.Orders(OrderId, CustomerId, OrderDate, Status, Amount, Notes)
SELECT n,
       CASE WHEN n<=160000 THEN 1 ELSE 2+(n-160001)%999 END,
       DATEADD(second,n%86400,DATEADD(day,n%365,CONVERT(datetime2(0),'20240101',112))),
       CASE WHEN n%20=0 THEN 'Pending' ELSE 'Settled' END,
       CONVERT(decimal(12,2), 1+(n%100000)/100.0),
       REPLICATE('x',120)
FROM N WHERE n<=200000;
GO
CREATE INDEX IX_Orders_Customer ON dbo.Orders(CustomerId);
CREATE INDEX IX_Orders_Date ON dbo.Orders(OrderDate) INCLUDE(Amount);
UPDATE STATISTICS dbo.Orders WITH FULLSCAN;
GO
SELECT COUNT_BIG(*) AS total,
       SUM(CASE WHEN CustomerId=1 THEN 1 ELSE 0 END) AS hot_customer,
       SUM(CASE WHEN Status='Pending' THEN 1 ELSE 0 END) AS pending
FROM dbo.Orders;
-- Expected: 200000, 160000, 10000.
```

### 5.2 Capture actual plans and baseline

Enable Include Actual Execution Plan (Ctrl+M in SSMS) before executing the following. Alternatively, use `SET STATISTICS XML ON` to obtain XML actual plans; avoid enabling both mechanisms simultaneously in SSMS. An actual plan executes the statement, including any writes. Estimated plans do not execute it. Capture actual plans only for authorized workloads and handle embedded values as sensitive.

```sql
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
SELECT SUM(Amount) FROM dbo.Orders WHERE CustomerId=2;
SELECT SUM(Amount) FROM dbo.Orders WHERE CustomerId=1;
SET STATISTICS TIME OFF;
SET STATISTICS IO OFF;
```

Record elapsed/CPU milliseconds, logical reads, actual row counts, estimated rows, executions, chosen indexes and warnings. Compare rare and hot keys separately. Do not clear the global plan or buffer cache to make tests look comparable.

### 5.3 SARGability and date ranges

```sql
DECLARE @day date='20240615';
SET STATISTICS IO ON;
-- Expression on indexed column; optimizer may still transform certain conversions.
SELECT SUM(Amount) FROM dbo.Orders WHERE CONVERT(date,OrderDate)=@day;
-- Explicit half-open interval, generally easier to reason about.
SELECT SUM(Amount) FROM dbo.Orders
WHERE OrderDate>=@day AND OrderDate<DATEADD(day,1,@day);
-- A deliberately less searchable expression for contrast.
SELECT SUM(Amount) FROM dbo.Orders WHERE DATEPART(year,OrderDate)=2024;
SELECT SUM(Amount) FROM dbo.Orders
WHERE OrderDate>='20240101' AND OrderDate<'20250101';
SET STATISTICS IO OFF;
```

The date conversion can be optimized into a dynamic seek; do not assume every function forces a scan. The year-wide interval matches the entire lab, so even the rewritten predicate may reasonably scan. Test selective intervals as well. For real timestamps, define the business time zone and convert boundaries appropriately rather than wrapping the indexed column.

### 5.4 Covering index and lookup trade-off

```sql
-- Before candidate index: capture plan and reads for both cohorts.
SELECT SUM(Amount) FROM dbo.Orders WHERE CustomerId=2;
SELECT SUM(Amount) FROM dbo.Orders WHERE CustomerId=1;
GO
CREATE INDEX IX_Orders_Customer_Cover ON dbo.Orders(CustomerId) INCLUDE(Amount);
GO
SELECT SUM(Amount) FROM dbo.Orders WHERE CustomerId=2;
SELECT SUM(Amount) FROM dbo.Orders WHERE CustomerId=1;
```

A narrow seek plus lookup may be efficient for 41 rows. A scan of the base table or covering index may be better for 160,000 rows. The covering index may reduce reads for both. This is not guaranteed, and the original index is retained solely for experimentation; review overlapping indexes before production adoption.

### 5.5 Statistics investigation

```sql
SELECT s.name, p.last_updated, p.rows, p.rows_sampled, p.modification_counter
FROM sys.stats AS s
CROSS APPLY sys.dm_db_stats_properties(s.object_id,s.stats_id) AS p
WHERE s.object_id=OBJECT_ID(N'dbo.Orders');
DBCC SHOW_STATISTICS ('dbo.Orders','IX_Orders_Customer') WITH HISTOGRAM;
-- Targeted update only if evidence warrants it:
UPDATE STATISTICS dbo.Orders IX_Orders_Customer WITH FULLSCAN;
```

Inspect histogram frequency for the hot customer and the sampled population. A full scan is convenient here, not a default production prescription. A fresh histogram cannot represent every correlation; investigate query shape and data distribution when updates fail to help.

### 5.6 Parameter sensitivity experiment

```sql
CREATE OR ALTER PROCEDURE dbo.GetCustomerTotal @CustomerId int
AS
BEGIN
    SET NOCOUNT ON;
    SELECT SUM(Amount) AS TotalAmount
    FROM dbo.Orders WHERE CustomerId=@CustomerId;
END;
GO
EXEC dbo.GetCustomerTotal @CustomerId=2;
EXEC dbo.GetCustomerTotal @CustomerId=1;
EXEC dbo.GetCustomerTotal @CustomerId=999;
GO
CREATE OR ALTER PROCEDURE dbo.GetCustomerTotalRecompile @CustomerId int
AS
BEGIN
    SET NOCOUNT ON;
    SELECT SUM(Amount) AS TotalAmount
    FROM dbo.Orders WHERE CustomerId=@CustomerId OPTION(RECOMPILE);
END;
GO
EXEC dbo.GetCustomerTotalRecompile @CustomerId=2;
EXEC dbo.GetCustomerTotalRecompile @CustomerId=1;
```

To isolate classic plan reuse in this disposable database, optionally set `PARAMETER_SENSITIVE_PLAN_OPTIMIZATION = OFF` using `ALTER DATABASE SCOPED CONFIGURATION`, repeat the cached procedure with different first inputs using `EXEC sys.sp_recompile N'dbo.GetCustomerTotal'`, then restore the setting to ON. This is a database-wide configuration experiment, never an incident shortcut. The covering index may reduce observable sensitivity; test with and without the candidate index in separate runs. PSP may not engage if its cost/eligibility criteria are not met.

### 5.7 Joins, memory grants and spills

```sql
SELECT c.Segment, o.Status, COUNT_BIG(*) AS Orders, SUM(o.Amount) AS Total
FROM dbo.Orders o JOIN dbo.Customers c ON c.CustomerId=o.CustomerId
GROUP BY c.Segment,o.Status;

SELECT OrderId, CustomerId, Amount,
       ROW_NUMBER() OVER(PARTITION BY CustomerId ORDER BY Amount DESC,OrderId) AS rn
FROM dbo.Orders;
```

Inspect join inputs, aggregate type, sort and MemoryGrantInfo in actual XML. Compare requested, granted and used memory where available. A spill may not occur in this small lab; do not manufacture a spill by restricting production memory. The second query can return 200,000 rows; client consumption can dominate elapsed time. Compare equivalent result consumption in every test.

### 5.8 Intermediate materialization

```sql
DROP TABLE IF EXISTS #PendingCustomers;
SELECT CustomerId, COUNT_BIG(*) AS PendingCount
INTO #PendingCustomers
FROM dbo.Orders WHERE Status='Pending' GROUP BY CustomerId;
CREATE UNIQUE CLUSTERED INDEX IX_Pending ON #PendingCustomers(CustomerId);
SELECT c.CustomerId,c.Segment,p.PendingCount
FROM #PendingCustomers p JOIN dbo.Customers c ON c.CustomerId=p.CustomerId;
DROP TABLE #PendingCustomers;
```

Compare with a single-statement CTE that groups pending orders and joins to Customers. CTE syntax does not promise materialization; a temp table can expose intermediate statistics but introduces writes and a statement boundary. If concurrent changes matter, check whether both implementations provide equivalent transaction consistency.

### 5.9 Execution plan reading example (illustrative, not measured)

```mermaid
flowchart RL
 A[Index seek: estimated 40, actual 160000] --> B[Nested loops]
 C[Key lookup: many executions] --> B
 B --> D[Aggregate]
 D --> E[Result]
```

If such a plan is captured, investigate the first major estimation divergence rather than blaming the aggregate. Normalize row counts for execution count and parallel threads: an estimated per-execution row count is not directly comparable with a cumulative actual total. A 4,000× difference in comparable row counts (160,000/40) is significant evidence, not proof of a specific fix. Check compiled/runtime parameters, predicate definitions, actual rows read, lookup executions, statistics and warnings. The displayed graphical operator cost percentages are estimates, not measured elapsed-time shares.

### 5.10 Query Store regression investigation

```sql
-- Weighted averages per plan for completed intervals in the last day.
SELECT TOP (30) q.query_id,p.plan_id,
       SUM(rs.count_executions) AS executions,
       SUM(CONVERT(float,rs.avg_duration)*rs.count_executions)
         /NULLIF(SUM(rs.count_executions),0)/1000.0 AS avg_duration_ms,
       SUM(CONVERT(float,rs.avg_cpu_time)*rs.count_executions)
         /NULLIF(SUM(rs.count_executions),0)/1000.0 AS avg_cpu_ms,
       SUM(CONVERT(float,rs.avg_logical_io_reads)*rs.count_executions)
         /NULLIF(SUM(rs.count_executions),0) AS avg_logical_reads,
       SUM(CONVERT(float,rs.avg_cpu_time)*rs.count_executions)/1000000.0 AS total_cpu_seconds
FROM sys.query_store_query q
JOIN sys.query_store_plan p ON p.query_id=q.query_id
JOIN sys.query_store_runtime_stats rs ON rs.plan_id=p.plan_id
JOIN sys.query_store_runtime_stats_interval i ON i.runtime_stats_interval_id=rs.runtime_stats_interval_id
WHERE i.start_time>=DATEADD(day,-1,SYSUTCDATETIME())
  AND i.end_time<=SYSUTCDATETIME() AND rs.execution_type=0
GROUP BY q.query_id,p.plan_id
ORDER BY total_cpu_seconds DESC;
```

The query excludes incomplete intervals and aborted/exception executions; review those separately. Query Store averages cannot recover exact percentiles. Use application telemetry or appropriate controlled execution measurements for p95/p99. Compare plans across matched pre/post time windows and parameter mixes, not just aggregated averages.

```sql
-- Inspect identified plan before any intervention.
DECLARE @query_id bigint=0; -- replace with verified ID
SELECT plan_id,is_forced_plan,force_failure_count,last_force_failure_reason_desc,query_plan
FROM sys.query_store_plan WHERE query_id=@query_id;
-- Approved mitigation only; replace placeholders with verified IDs:
-- EXEC sys.sp_query_store_force_plan @query_id=123, @plan_id=456;
-- EXEC sys.sp_query_store_unforce_plan @query_id=123, @plan_id=456;
-- EXEC sys.sp_query_store_set_hints @query_id=123, @query_hints=N'OPTION(RECOMPILE)';
-- EXEC sys.sp_query_store_clear_hints @query_id=123;
```

Plan forcing is an incident mitigation, not a substitute for root-cause investigation. Confirm that the candidate was good for the current workload, monitor forcing failures, and define expiry and rollback. Do not stack overrides casually.

### 5.11 Current requests and grants

```sql
SELECT session_id,status,blocking_session_id,wait_type,wait_time,
       cpu_time,total_elapsed_time,logical_reads,granted_query_memory
FROM sys.dm_exec_requests
WHERE database_id=DB_ID() AND session_id<>@@SPID;

SELECT session_id,requested_memory_kb,granted_memory_kb,used_memory_kb,
       max_used_memory_kb,wait_time_ms,grant_time
FROM sys.dm_exec_query_memory_grants;
```

These are snapshots, not a history. Appropriate server permissions are required (on SQL Server 2022 many performance DMVs require VIEW SERVER PERFORMANCE STATE). Do not expose SQL text or plan XML broadly. `granted_query_memory` in requests is in 8-KB pages; the grant DMV columns shown are KB.

## 6. Real-world enterprise scenarios

| Scenario | Diagnostic evidence | Candidate intervention | Guardrail |
|---|---|---|---|
| Banking ledger search | High reads for selective account/date query | Half-open range and covering index | Exact ledger reconciliation; tenant authorization |
| Payment settlement | Hot merchants and rare merchants share a procedure | PSP or tested statement recompile | p99 per merchant cohort; duplicate prevention |
| SaaS reporting | Large tenant dominates CPU and grants | Parameter cohorts, workload routing, narrow projection | No tenant leakage; small tenant latency |
| Retail checkout | Slow requests with low CPU and lock waits | Shorter transactions, access-path improvement | Preserve inventory consistency |
| Data warehouse | Large scans and aggregations | Columnstore/batch-mode evaluation | Load windows and freshness |
| Regulatory report | Sudden regression after deployment | Query Store historical comparison, reversible mitigation | Audit trail and report correctness |
| API pagination | Increasing reads on deep offsets | Keyset pagination with unique tie-breaker | Stable cursor semantics and authorization |

Example keyset pagination: for ascending `(OrderDate, OrderId)` use `WHERE OrderDate > @LastDate OR (OrderDate = @LastDate AND OrderId > @LastId)` with the same `ORDER BY` and `TOP (@PageSize)`; test supporting keys and concurrent inserts. It does not guarantee a stable snapshot across independent requests.

## 7. Performance and security considerations

### 7.1 Wait-driven triage

| Signal | Possible explanation | Next evidence |
|---|---|---|
| LCK_M_* | Blocking | Blocker chain, transaction duration and isolation |
| PAGEIOLATCH_* | Waiting for page I/O | File latency and logical/physical reads |
| RESOURCE_SEMAPHORE | Waiting for execution grant | Grant queue, concurrent memory demand |
| SOS_SCHEDULER_YIELD | CPU-intensive execution | CPU utilization and high-read plans |
| CXPACKET/CXCONSUMER | Parallel coordination | Per-thread skew and workload CPU |
| ASYNC_NETWORK_IO | Slow consumption | Result size, client fetch behavior and network |
| WRITELOG | Log flush wait | Transaction patterns, log latency |

Waits are clues, not diagnoses. Use interval deltas and correlate with workload. Do not change MAXDOP, cost threshold, memory configuration or isolation globally on the basis of one wait type.

### 7.2 Secure optimization

Parameterize values via `sp_executesql` or driver parameters. Dynamic identifiers cannot be parameterized as values; use a strict allowlist and `QUOTENAME` where appropriate. Match parameter types and lengths to schema to avoid unwanted conversions. Never concatenate untrusted input into query text. Preserve row-level security and authorization predicates. Treat plans, Query Store text and parameter values as potentially confidential; restrict access, redact exports and set retention policies. Do not use NOLOCK to bypass correctness or authorization requirements.

### 7.3 Operational budget

Index changes consume storage, log bandwidth and write capacity. Statistics updates consume resources and can trigger recompiles. Recompilation increases CPU. Query Store needs size/retention monitoring; check `sys.database_query_store_options` for actual state and read-only reasons. Include replicas, tempdb, backups and failover in operational validation.

## 8. Best practices and anti-patterns

| Anti-pattern | Why it fails | Preferred approach |
|---|---|---|
| Every scan is bad | Broad reads may favor scanning | Compare selectivity, coverage and cost |
| Every seek is good | Large range/residual reads can be expensive | Inspect rows read and returned |
| Trust estimated cost as runtime | Cost is model-based | Actual CPU, duration, reads and waits |
| Apply every missing-index suggestion | Suggestions lack whole-workload trade-offs | Consolidate and benchmark indexes |
| Blanket FULLSCAN updates | Expensive and may recompile unnecessarily | Target statistics with evidence |
| Force join types immediately | Brittle across distributions | Correct estimates/access before hints |
| Clear entire plan cache | Disrupts unrelated workloads | Targeted, approved mitigation |
| NOLOCK for speed | Dirty/inconsistent results possible | Correct isolation and blocking analysis |
| SELECT * everywhere | Excess reads/network and coverage costs | Explicit required projection |
| Rewrite OR to UNION ALL blindly | Overlaps can duplicate rows | Prove disjointness or preserve semantics |
| Assume EXISTS always beats IN | Optimizer and NULL semantics matter | Test equivalent formulations |
| Change compatibility directly in prod | Broad plan changes | Baseline, staging, canary and rollback |
| Tune only a hot parameter | Rare cohorts may regress | Weighted and worst-case cohort tests |

## 9. Testing and validation strategies

### 9.1 Functional tests

```sql
IF (SELECT COUNT_BIG(*) FROM dbo.Orders)<>200000
    THROW 50002,'Unexpected order count',1;
IF (SELECT COUNT_BIG(*) FROM dbo.Orders WHERE CustomerId=1)<>160000
    THROW 50003,'Unexpected hot cohort',1;
IF (SELECT COUNT_BIG(*) FROM dbo.Orders WHERE CustomerId=2)<>41
    THROW 50004,'Unexpected rare cohort',1;
IF (SELECT COUNT_BIG(*) FROM dbo.Orders WHERE Status='Pending')<>10000
    THROW 50005,'Unexpected pending count',1;
DECLARE @d date='20240615';
IF EXISTS (
    SELECT OrderId FROM dbo.Orders WHERE CONVERT(date,OrderDate)=@d
    EXCEPT
    SELECT OrderId FROM dbo.Orders WHERE OrderDate>=@d AND OrderDate<DATEADD(day,1,@d)
) OR EXISTS (
    SELECT OrderId FROM dbo.Orders WHERE OrderDate>=@d AND OrderDate<DATEADD(day,1,@d)
    EXCEPT
    SELECT OrderId FROM dbo.Orders WHERE CONVERT(date,OrderDate)=@d
)
    THROW 50006,'Date rewrite differs',1;
SELECT 'Functional checks passed' AS Result;
```

Here OrderId is unique, so symmetric EXCEPT suffices. For nonunique results compare grouped row multiplicities (including NULL-safe matching), not just distinct sets. Include midnight boundaries, NULLs where permitted, decimal precision, empty inputs and concurrency semantics. Negative test: in a disposable session change an expected count to an incorrect value and verify THROW; do not modify the dataset merely to make a check fail.

### 9.2 Benchmark protocol

1. Record engine build, compatibility, configuration, indexes, statistics, hardware and data distribution.
2. Capture baseline with representative parameter cohorts (hot, rare, absent and intermediate) and a realistic arrival mix.
3. Warm up separately; run multiple interleaved repetitions for A/B under stable conditions. Keep result consumption identical.
4. Change one variable at a time. Record plan XML, reads, CPU, elapsed time, spills, grants and waits. Profile with actual plans separately if collection overhead biases timing.
5. Run concurrent mixed read/write workload and measure throughput, tail latency, log/tempdb use and errors.
6. Repeat across representative data growth and deployment/failover conditions. Report uncertainty and regression cohorts.

| Test | Expected validation |
|---|---|
| Rare customer | 41 rows for CustomerId=2; record plan and reads |
| Hot customer | 160,000 rows; record throughput and grant behavior |
| Absent customer | SUM returns NULL, not zero |
| Date rewrite | Identical unique keys both directions |
| Covering index | Identical output; quantify read and DML delta |
| PSP/recompile | Evaluate multiple compile orders and parameter cohorts |
| Concurrent load | No correctness regressions; measure p95/p99 and blocking |
| Rollback | Restore original query/index/override and verify behavior |

### 9.3 Acceptance matrix (illustrative, not measured)

| Metric | Example release gate |
|---|---|
| Result equivalence | 100% required tests pass |
| Critical endpoint p95 | <= 150 ms and no material cohort regression |
| Total CPU per workload replay | At least 15% reduction for CPU optimization initiative |
| Logical reads for targeted query | At least 30% reduction if I/O is target |
| Write p95 | No more than 5% regression |
| Error rate | No increase attributable to change |
| Memory/tempdb/log | Within approved capacity envelope |
| Rollback | Rehearsed within service recovery objective |

Replace example thresholds with service-owned SLOs. Gates are conjunctive, not a score that allows correctness failures to be offset by speed. No measured benchmark is supplied with this guide.

## 10. Production readiness checklist

- [ ] Identify query, business owner, incident/change ID and performance objective.
- [ ] Capture matched baseline windows, plans and representative parameters securely.
- [ ] Verify engine/compatibility, permissions and feature eligibility.
- [ ] Document causal hypothesis and candidate alternatives.
- [ ] Confirm equivalent results, duplicate/NULL handling, ordering and isolation.
- [ ] Test skew, data growth, rare and absent parameters, mixed concurrency.
- [ ] Measure resource and write overhead; validate storage/log/tempdb headroom.
- [ ] Review overlapping indexes and existing hints/forced plans.
- [ ] Establish canary, telemetry, rollback trigger, owner and observation window.
- [ ] Schedule changes according to operational risk; rehearse rollback.
- [ ] Monitor Query Store status, plan forcing failures and business-level metrics.
- [ ] Remove expired mitigations and record final measured evidence in ADR.

```mermaid
flowchart LR
 A[Baseline] --> B[Hypothesis]
 B --> C[Staging and replay]
 C --> D{Acceptance gates}
 D -->|Pass| E[Canary]
 D -->|Fail| F[Revise]
 E --> G{SLO and correctness stable?}
 G -->|Yes| H[Rollout and observe]
 G -->|No| I[Rollback]
 F --> B
 I --> B
```

## 11. Architecture Decision Record (ADR)

### ADR-003 — Workload-driven optimization of customer order totals

- **Status:** Proposed; not approved or benchmarked.
- **Context:** Synthetic order workload has 80% of rows belonging to one customer. Rare and hot requests have substantially different cardinality. Existing nonclustered customer index does not cover Amount.
- **Decision:** Evaluate a covering index and SQL Server 2022 PSP before applying permanent query hints. Retain a statement recompile candidate for exceptional skew if compilation cost permits.
- **Alternatives:** Existing index only; targeted statistics update; recompile; separate parameterized query branches; Query Store forcing as temporary mitigation.
- **Rationale:** Coverage directly addresses lookup cost; PSP can address eligible parameter sensitivity without manually fixing one plan for all inputs.
- **Consequences:** Extra index storage and write/log overhead; potential additional plan variants; need to review redundant original index.
- **Evidence required:** Functional test output, matched A/B results, per-cohort latency, concurrent DML performance, actual plans and Query Store history.
- **Rollback:** Remove candidate index only after checking dependencies and approved change plan; restore original procedure/configuration if altered; remove any Query Store overrides applied by the change.
- **Owner/review:** Database service owner and DBA; review after canary and representative workload cycle.

### Reusable ADR template

```text
ADR ID / title:
Status / date / owners:
Business context and SLO:
Observed baseline and evidence locations:
Root-cause hypothesis:
Options and trade-offs:
Decision and scope:
Correctness/security constraints:
Validation protocol and measured results:
Deployment, monitoring and rollback:
Residual risks and expiry/review date:
```

## 12. Official Microsoft references and further reading

The following Microsoft Learn references support the engine behavior and diagnostic approach. Use the documentation version selector for the deployed engine. SQL Server 2022 is the example baseline, not a claim that all features apply to all products.

1. [Query processing architecture guide](https://learn.microsoft.com/en-us/sql/relational-databases/query-processing-architecture-guide?view=sql-server-ver16)
2. [Execution plan overview](https://learn.microsoft.com/en-us/sql/relational-databases/performance/execution-plans)
3. [Cardinality estimation](https://learn.microsoft.com/en-us/sql/relational-databases/performance/cardinality-estimation-sql-server)
4. [Statistics](https://learn.microsoft.com/en-us/sql/relational-databases/statistics/statistics)
5. [SET STATISTICS IO](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-statistics-io-transact-sql)
6. [UPDATE STATISTICS](https://learn.microsoft.com/en-us/sql/t-sql/statements/update-statistics-transact-sql)
7. [Troubleshoot slow-running queries](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/troubleshoot-slow-running-queries)
8. [Intelligent query processing](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing?view=sql-server-ver16)
9. [Parameter Sensitive Plan optimization](https://learn.microsoft.com/en-us/sql/relational-databases/performance/parameter-sensitive-plan-optimization)
10. [Memory grant feedback](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing-memory-grant-feedback)
11. [Monitor performance using Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store)
12. [Tune performance with Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/tune-performance-with-the-query-store)
13. [Query Store hints](https://learn.microsoft.com/en-us/sql/relational-databases/performance/query-store-hints)
14. [Query Store hints best practices](https://learn.microsoft.com/en-us/sql/relational-databases/performance/query-store-hints-best-practices)
15. [Live query statistics](https://learn.microsoft.com/en-us/sql/relational-databases/performance/live-query-statistics)
16. [Automatic tuning](https://learn.microsoft.com/en-us/sql/relational-databases/automatic-tuning/automatic-tuning)

**Next guide:** SQL Server Transactions, Isolation & Concurrency — locking, blocking, deadlocks, row versioning, transaction boundaries and correctness under concurrent execution.

**Validation status:** Original illustrative T-SQL and Mermaid source; static review only. No live SQL Server execution, captured plan, measured benchmark or concurrency replay is claimed. Keep the disposable lab for repeatable experiments or remove it explicitly through an authorized administrative workflow after verifying its identity and that no one needs it.
