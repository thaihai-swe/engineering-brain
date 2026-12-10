---
status: learning
tags: [databases, sql-server]
updated: 2026-12
---

# SQL Server Temporary Data & Query Materialization — Decision Guide

> SQL Server Engineering Handbook · Guide 08 · Proposed engineering standard
>
> Baseline: SQL Server 2022 (16.x), database compatibility level 160. Examples target the Database Engine, not Synapse or Fabric. Validate edition, patch level, configuration, and workload before adoption. Use synthetic data in an isolated disposable database.

## 01. Core principles and mental models

Temporary data is a design decision about **lifetime, visibility, consistency, cardinality information, and resource consumption**, not merely syntax. Choose the smallest lifetime and least expensive mechanism that satisfies the business contract. Materialization means explicitly storing an intermediate result for later consumption; a logical expression alone does not guarantee stored results.

| Principle | Engineering requirement | Evidence |
|---|---|---|
| Correctness first | Define grain, uniqueness, nullability and time boundary | Result equivalence tests |
| Minimize movement | Filter and project early where semantics allow | Reads, rows, bytes |
| Bound lifetime | Scope temporary state to the operation | Scope and cleanup tests |
| Optimize with evidence | Compare complete operation cost, not just final SELECT | CPU, elapsed, IO, allocations |
| Preserve isolation | Keep tenant and authorization predicates at the source | Negative cross-tenant tests |
| Recover safely | Persist restart checkpoints outside temporary objects | Failure and restart tests |
| Manage shared resources | Budget tempdb, memory and concurrency | Peak space and wait measurements |

A CTE is a named logical expression within a statement. A derived table is an inline expression in FROM. A local temporary table is a physical relational object with session/scope visibility and a separate schema. A table variable is scoped to its declaration batch, procedure or function; ordinary table variables still use tempdb. A table-valued parameter (TVP) is a typed, read-only relation passed to a routine. A memory-optimized table variable uses In-Memory OLTP storage instead of ordinary tempdb table storage. None of these objects is a durable workflow checkpoint.

Materialization trades the optimizer's freedom to optimize a whole expression for an explicit phase boundary. It can reduce repeated work, improve downstream estimates and allow targeted indexing; it can also cause unnecessary writes, remove predicate-pushdown opportunities, increase compilation and create consistency gaps across statements. The choice depends on distributions, repeated references, row width, reuse frequency, concurrent sessions and transaction semantics, not a universal row-count cutoff.

```mermaid
flowchart LR
    A[Business result contract] --> B[Logical query]
    B --> C{Need explicit boundary?}
    C -->|No| D[CTE or derived table]
    C -->|Yes| E[Temporary relation]
    D --> F[Measure complete workload]
    E --> F
    F --> G[Validate correctness and capacity]
```

## 02. Architecture and internal mechanisms

### 2.1 Logical expressions versus stored relations

CTEs and derived tables normally become part of the enclosing query tree. The optimizer may push predicates, eliminate columns, reorder joins, introduce spools or otherwise transform the expression. A repeated CTE reference is not a caching contract; the optimizer may perform repeated work or reuse an internal result. A spool is an optimizer-controlled physical operator, not a reusable application object. Inspect the plan rather than assuming textual references equal scans.

A `#temp` table creates a statement boundary. The consumer compiles against a separate relation, potentially with actual population information and statistics. It cannot generally push a later predicate into the already completed producer. Capture the sum of producer, index build, consumer and cleanup costs.

```mermaid
flowchart TD
    A[Source relations] --> B[Single optimizer tree]
    B --> C[CTE or derived expression]
    C --> D[Physical plan and optional spool]
    A --> E[Producer statement]
    E --> F[Stored intermediate rows]
    F --> G[Indexes and statistics]
    G --> H[Consumer statement optimization]
    H --> I[Physical plan]
```

### 2.2 Recursive CTEs

The anchor member creates the initial set. The recursive member reads the preceding recursion level; execution stops when the next level is empty. Use `UNION ALL` between the final anchor and first recursive member, compatible column types and a termination policy. Default maximum recursion is 100; `OPTION (MAXRECURSION n)` accepts 0 through 32767, where zero removes the limit. Prefer an explicit depth limit plus cycle protection; a depth limit alone can silently truncate legitimate paths if used as a filter. Recursive members have restrictions on constructs such as outer joins, grouping and scalar aggregation. For broad graphs, consider iterative frontier tables with a visited-key constraint, and distinguish path enumeration from reachability.

### 2.3 tempdb architecture

SQL Server recreates tempdb at startup. It uses data files, a transaction log, allocation maps (PFS, GAM, SGAM), catalog metadata and buffer-pool pages. User objects include local/global temporary tables and conventional table variables. Internal consumers include sort/hash spills, worktables, workfiles, spools and cursor operations. Row versioning also consumes space: for the 2022 baseline, traditional version store lives in tempdb, whereas ADR-enabled user databases maintain their persistent version store in the user database. SQL Server 2025 adds optional ADR in tempdb; do not apply that behavior to 2022.

Tempdb logging supports transactional rollback; temporary does not mean unlogged or memory-only. No tempdb backup or restore is available. Restart destroys temporary data. Data files and log have different growth and throughput constraints.

```mermaid
flowchart TD
    A[Concurrent SQL sessions] --> U[User temporary objects]
    A --> I[Internal worktables and spills]
    A --> V[Traditional row version store]
    U --> P[Allocation and metadata]
    I --> P
    V --> P
    P --> D[Tempdb data files and buffer pool]
    U --> L[Tempdb transaction log]
    I --> L
    D --> S[Storage subsystem]
    L --> S
```

### 2.4 Scope and lifecycle

| Construct | Visibility and lifetime | Notes |
|---|---|---|
| CTE / derived table | Enclosing statement | No separately queryable object afterward |
| Local #temp created in session | Current connection and child execution scopes | Explicit DROP or session termination |
| Local #temp created in procedure | Procedure and nested routines | Automatically dropped when creating procedure exits |
| Global ##temp | Instance-wide sessions | Default auto-drop after creating session ends and last active referencing statement finishes; configuration matters |
| Table variable | Declaring batch, procedure or function | GO ends batch; nested dynamic SQL cannot see outer variable |
| TVP | Receiving routine or parameterized statement | READONLY in recipient; caller supplies rows |
| Memory-optimized table variable | Variable scope | Persistent type definition; transient instances |
| Permanent staging table | Database object | Durable if ordinary durable table; explicit ownership, retention and cleanup |

Connection pooling is not a business-state persistence mechanism. Do not rely on retained session state across application requests. Nested procedures should avoid shadowing parent temporary table names; resolution can be ambiguous when duplicate names coexist. A local table created in outer scope is normally visible inside `sp_executesql`; one created only inside that dynamic batch is not available afterward.

### 2.5 Statistics, estimates and deferred compilation

Temporary tables support column/index statistics and statistics-driven recompilation. Auto-statistics depend on database settings and query needs. Table variables and TVPs lack distribution statistics; primary keys provide uniqueness information but do not produce column histograms for ordinary table variables. In SQL Server 2019+ at compatibility 150 or higher, table variable deferred compilation (TVDC) can delay compilation of a consuming statement until its first execution and use actual initial table cardinality. It does not create histograms, guarantee correct filtered estimates or adapt every subsequent execution to a different population. The cached plan can be unsuitable for later executions. TVDC is not a TVP statistics feature.

Use actual execution plans to compare estimated and actual rows at access, join and aggregate operators. Account for executions and parallel threads; estimated plan cost is not elapsed time. Statement `OPTION (RECOMPILE)` can use current cardinality and parameter information but adds compilation cost. Avoid blanket recompilation or global configuration changes before measuring.

| Feature | Version notes |
|---|---|
| TVPs | SQL Server 2008+ |
| In-Memory OLTP table types | SQL Server 2014+; validate edition and configuration |
| Inline table variable indexes | SQL Server 2014+ for supported syntax |
| TVDC | SQL Server 2019+, compatibility >= 150 |
| Memory-optimized tempdb metadata | SQL Server 2019+, instance configuration and restart |
| SQL Server 2022 DMV permissions | Many server-level performance DMVs require VIEW SERVER PERFORMANCE STATE |
| ADR in tempdb | SQL Server 2025+, optional; not baseline |

## 03. Capability comparison matrices

| Mechanism | Explicit storage | Mutable | Distribution stats | Index control | Typical use |
|---|---|---|---|---|---|
| Derived table | No guarantee | No independent DML | Underlying sources | Underlying sources | Single inline transformation |
| CTE | No guarantee | No independent storage; eligible DML can target underlying relation | Underlying sources | Underlying sources | Readable statement, recursion |
| #temp | Yes | Yes | Yes | Broad rowstore options | Multi-phase processing, uncertain cardinality |
| ##temp | Yes | Yes | Yes | Similar to #temp | Exceptional coordinated cross-session scratch |
| @table | Yes, conventional tempdb-backed | Yes | No | Inline keys/index definitions | Bounded local work |
| TVP | Yes, typed parameter | No in receiver | No | Defined in table type | Structured client batch |
| Memory-optimized @table | Yes, memory-optimized | Yes | Do not assume histograms for variable | Required supported type index | Measured tempdb contention or low-latency work |
| Durable staging | Yes | Yes | Yes | Full table design | Restartable jobs, handoff and auditing |

| Property | SELECT INTO #temp | CREATE TABLE #temp + INSERT |
|---|---|---|
| Schema | Inferred from expression metadata | Explicit contract |
| Nullability and precision | Derived; inspect before relying | Declared |
| Indexes / constraints | Add afterward; source definitions not copied | Define upfront or add afterward |
| Identity | Inherited only in qualifying cases | Deliberate definition |
| Collation | Derived from selected expressions | Explicit or tempdb default; use DATABASE_DEFAULT where appropriate |
| Failure | Creation and insertion are separate phases; empty object may remain | Existing empty table may remain |
| Logging | Depends on operation and recovery conditions | Depends on operation and recovery conditions |
| Use | Exploratory/controlled one-off shape | Stable interfaces, constraints, predictable schema |

| Index strategy | Benefit | Cost / limitation |
|---|---|---|
| Heap | Fast simple staging | Scans or expensive repeated joins |
| Clustered key | Ordered access, unique contract if PK | Build cost, wider locator in nonclustered indexes |
| Nonclustered covering index | Selective access, fewer lookups | Extra writes and pages |
| Inline unique key on @table/TVP | Duplicate prevention, optimizer uniqueness | Fixed type/declaration; no column statistics |
| Memory-optimized hash | Equality on full key | Bucket sizing; poor range access |
| Memory-optimized nonclustered | Range and ordered access | Memory overhead; validate supported operations |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
    A[Intermediate relation needed] --> B{Must survive restart or session?}
    B -->|Yes| P[Durable staging with job key]
    B -->|No| C{Caller passes structured rows?}
    C -->|Yes| T[TVP then evaluate staging]
    C -->|No| D{Single logical statement sufficient?}
    D -->|Yes| E{Hierarchy or named steps?}
    E -->|Yes| F[CTE]
    E -->|No| G[Derived table]
    D -->|No| H{Need stats or flexible indexes?}
    H -->|Yes| I[Local temp table]
    H -->|No| J[Evaluate table variable]
    J --> K{Measured tempdb bottleneck?}
    K -->|Yes| L[Evaluate memory-optimized type]
    K -->|No| M[Retain simpler choice]
    T --> N[Benchmark whole operation]
    I --> N
    L --> N
    M --> N
    F --> N
    G --> N
    P --> N
```

Selection rules:

- Use a CTE or derived table by default for a readable single relational statement; do not materialize simply because syntax is complex.
- Use a local temp table when intermediate rows are reused across statements, need constraints/indexes, or a phase boundary improves downstream plan quality.
- Consider table variables for demonstrably bounded data and predictable access patterns; test both small-first and large-first executions.
- Use a TVP for typed client-to-server batch transport. Copy to `#temp` only when downstream statistics/indexes justify copying.
- Avoid global temp tables for customer data or routine integration; if cross-session durability is required, use authorized durable staging.
- Evaluate memory-optimized types only after measuring the bottleneck and budgeting memory; provision their database objects at deployment, not per request.

### Materialization economics

Compare `T_inline` with `T_extract + T_write + T_index + sum(T_consume) + T_cleanup`. Include concurrency and compile costs rather than assuming linear scaling. Consider how many times the source expression runs, selectivity, row width, distribution skew, logical reads, memory grants and spill risk. A reusable intermediate result may freeze a business view of data, but separate statements under READ COMMITTED or RCSI may still observe different source versions during subsequent joins. Use appropriate isolation or a durable cutoff when a coherent snapshot is required (Guide 04).

```mermaid
flowchart TD
    A[Slow consuming query] --> B{Estimate mismatch?}
    B -->|Yes| C[Inspect source and intermediate statistics]
    C --> D[Compare temp table or recompile]
    B -->|No| E{Repeated source work?}
    E -->|Yes| F[Benchmark explicit reuse]
    E -->|No| G[Investigate IO CPU blocking and spills]
    D --> H[Compare end-to-end metrics]
    F --> H
    G --> H
    H --> I[Retain only measured improvement]
```

## 05. Practical implementation examples

### Lab setup — deterministic banking workload

Use SSMS or sqlcmd with GO batch support, an authorized lab administrator and a new database. Do not run on production. Run setup once; if the name already exists, stop and choose a unique name or remove only the disposable database you own. Subsequent labs assume the database context below and an idle session with no open transaction. All amounts represent fictional single-currency payments.

```sql
USE master;
GO
CREATE DATABASE TempDataDecisionLab;
GO
ALTER DATABASE TempDataDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE TempDataDecisionLab;
GO
SET NOCOUNT ON;
CREATE TABLE dbo.Account
(
    TenantId int NOT NULL,
    AccountId int NOT NULL,
    AccountName nvarchar(80) NOT NULL,
    CONSTRAINT PK_Account PRIMARY KEY (TenantId, AccountId)
);
CREATE TABLE dbo.Payment
(
    PaymentId bigint NOT NULL PRIMARY KEY,
    TenantId int NOT NULL,
    AccountId int NOT NULL,
    BookedDate date NOT NULL,
    Amount decimal(19,4) NOT NULL,
    Status char(1) NOT NULL CHECK (Status IN ('P','S','R')),
    FOREIGN KEY (TenantId, AccountId)
        REFERENCES dbo.Account(TenantId, AccountId)
);
;WITH D(n) AS
(
    SELECT n FROM (VALUES (0),(1),(2),(3),(4),(5),(6),(7),(8),(9)) v(n)
), N(n) AS
(
    SELECT 1 + a.n + 10*b.n + 100*c.n
    FROM D a CROSS JOIN D b CROSS JOIN D c
)
INSERT dbo.Account(TenantId,AccountId,AccountName)
SELECT t.TenantId,n,CONCAT(N'Account ',n)
FROM N CROSS JOIN (VALUES (1),(2)) t(TenantId);
;WITH D(n) AS
(
    SELECT n FROM (VALUES (0),(1),(2),(3),(4),(5),(6),(7),(8),(9)) v(n)
), N(n) AS
(
    SELECT 1+a.n+10*b.n+100*c.n+1000*d.n+10000*e.n
    FROM D a CROSS JOIN D b CROSS JOIN D c CROSS JOIN D d CROSS JOIN D e
)
INSERT dbo.Payment(PaymentId,TenantId,AccountId,BookedDate,Amount,Status)
SELECT n, CASE WHEN n <= 80000 THEN 1 ELSE 2 END,
       CASE WHEN n <= 60000 THEN 1 ELSE 2 + (n % 999) END,
       DATEADD(day,n%90,CONVERT(date,'20250101')),
       CONVERT(decimal(19,4),1 + (n%10000)/100.0),
       CASE WHEN n%10=0 THEN 'P' WHEN n%10=1 THEN 'R' ELSE 'S' END
FROM N;
CREATE INDEX IX_Payment_Tenant_Account_Date
ON dbo.Payment(TenantId,AccountId,BookedDate)
INCLUDE (Amount,Status);
IF (SELECT COUNT_BIG(*) FROM dbo.Payment) <> 100000
    THROW 51000, 'Unexpected payment row count', 1;
IF (SELECT COUNT_BIG(*) FROM dbo.Payment WHERE TenantId=1) <> 80000
    THROW 51001, 'Unexpected tenant distribution', 1;
SELECT TenantId, COUNT_BIG(*) AS Payments, SUM(Amount) AS Amount
FROM dbo.Payment GROUP BY TenantId;
GO
```

Expected: 2,000 accounts, 100,000 payments, tenant 1 has 80,000 and tenant 2 has 20,000; tenant 1/account 1 has 60,000. Each status P and R has 10,000 rows overall; S has 80,000. These are deterministic inputs, not measured performance results.

### Lab A — CTE and derived table equivalence

```sql
;WITH Totals AS
(
    SELECT AccountId, SUM(Amount) AS TotalAmount
    FROM dbo.Payment WHERE TenantId=1 AND Status='S'
    GROUP BY AccountId
)
SELECT AccountId,TotalAmount FROM Totals WHERE TotalAmount >= 1000
ORDER BY AccountId;

SELECT d.AccountId,d.TotalAmount
FROM (SELECT AccountId,SUM(Amount) AS TotalAmount
      FROM dbo.Payment WHERE TenantId=1 AND Status='S'
      GROUP BY AccountId) AS d
WHERE d.TotalAmount >= 1000
ORDER BY d.AccountId;
```

Expected identical rows and values. Plans may be identical but that is not guaranteed. Use the same session settings and actual plans. The CTE does not survive the following statement. Avoid unnecessary ORDER BY in a CTE; the final ORDER BY determines presentation order.

### Lab B — recursive account hierarchy

Model a small organizational hierarchy independently of payment ownership. The path delimiter prevents partial-ID collisions. The explicit depth predicate is a business limit; report any truncated branches in a production hierarchy.

```sql
DROP TABLE IF EXISTS #Org;
CREATE TABLE #Org
(
    NodeId int NOT NULL PRIMARY KEY,
    ParentId int NULL,
    Label nvarchar(40) NOT NULL
);
INSERT #Org VALUES (1,NULL,N'Bank'),(2,1,N'Retail'),
 (3,1,N'Corporate'),(4,2,N'Branch A'),(5,4,N'Desk A');
;WITH Tree AS
(
    SELECT NodeId,ParentId,Label,0 AS Depth,
           CONVERT(varchar(max),CONCAT('/',NodeId,'/')) AS Path
    FROM #Org WHERE NodeId=1
    UNION ALL
    SELECT o.NodeId,o.ParentId,o.Label,t.Depth+1,
           CONVERT(varchar(max),CONCAT(t.Path,o.NodeId,'/'))
    FROM #Org o JOIN Tree t ON o.ParentId=t.NodeId
    WHERE t.Depth < 20
      AND CHARINDEX(CONCAT('/',o.NodeId,'/'),t.Path)=0
)
SELECT NodeId,ParentId,Label,Depth,Path FROM Tree ORDER BY Depth,NodeId
OPTION (MAXRECURSION 100);
DROP TABLE #Org;
```

Expected five nodes, maximum depth 3. A root-based traversal does not discover disconnected cycles; separately validate graph integrity. For cycle tests, construct a reachable graph with a separate edge table, or anchor at a node in an intentionally cyclic component. Do not disable MAXRECURSION simply to hide an invalid graph.

### Lab C — local temporary table and explicit reuse

```sql
DROP TABLE IF EXISTS #PaymentStage;
CREATE TABLE #PaymentStage
(
    PaymentId bigint NOT NULL PRIMARY KEY,
    AccountId int NOT NULL,
    BookedDate date NOT NULL,
    Amount decimal(19,4) NOT NULL,
    Status char(1) COLLATE DATABASE_DEFAULT NOT NULL
);
INSERT #PaymentStage(PaymentId,AccountId,BookedDate,Amount,Status)
SELECT PaymentId,AccountId,BookedDate,Amount,Status
FROM dbo.Payment WHERE TenantId=1;
CREATE INDEX IX_Stage_Account_Date ON #PaymentStage(AccountId,BookedDate)
INCLUDE (Amount,Status);
SELECT AccountId,SUM(Amount) AS Settled FROM #PaymentStage
WHERE Status='S' GROUP BY AccountId;
SELECT BookedDate,COUNT_BIG(*) AS PendingCount FROM #PaymentStage
WHERE Status='P' GROUP BY BookedDate;
IF (SELECT COUNT_BIG(*) FROM #PaymentStage) <> 80000
    THROW 51002,'Unexpected stage size',1;
DROP TABLE #PaymentStage;
```

The stage is deliberately tenant-specific; do not reuse it for other tenants. For multi-tenant staging retain TenantId as part of relational keys. Index creation after load may reduce maintenance during insert, but build and sort costs count. Compare an index-free version and inline indexes. Avoid explicitly named temporary constraints in high concurrency transaction paths (name conflicts can serialize creation).

### Lab D — SELECT INTO versus explicit schema

```sql
DROP TABLE IF EXISTS #Inferred;
DROP TABLE IF EXISTS #Explicit;
SELECT PaymentId,AccountId,Amount INTO #Inferred
FROM dbo.Payment WHERE TenantId=2;
CREATE TABLE #Explicit
(
    PaymentId bigint NOT NULL PRIMARY KEY,
    AccountId int NOT NULL,
    Amount decimal(19,4) NOT NULL
);
INSERT #Explicit(PaymentId,AccountId,Amount)
SELECT PaymentId,AccountId,Amount FROM dbo.Payment WHERE TenantId=2;
SELECT OBJECT_NAME(object_id,DB_ID('tempdb')) AS ObjectName,
       name,system_type_id,max_length,precision,scale,is_nullable
FROM tempdb.sys.columns
WHERE object_id IN (OBJECT_ID('tempdb..#Inferred'),OBJECT_ID('tempdb..#Explicit'));
IF EXISTS (SELECT * FROM #Inferred EXCEPT SELECT * FROM #Explicit)
 OR EXISTS (SELECT * FROM #Explicit EXCEPT SELECT * FROM #Inferred)
    THROW 51003,'Stage results differ',1;
DROP TABLE #Inferred;
DROP TABLE #Explicit;
```

Both contain 20,000 rows. EXCEPT is set comparison, not duplicate-sensitive; here unique PaymentId in the source and explicit target makes it sufficient with row counts. SELECT INTO does not inherit the source primary key. To compare loading speed fairly, include equivalent constraint/index creation for both variants. Wrap a SELECT INTO in an explicit transaction with proper error handling when creation and population must be atomic.

### Lab E — scope, dynamic SQL and global visibility

```sql
DROP TABLE IF EXISTS #Outer;
CREATE TABLE #Outer(Id int NOT NULL);
EXEC sys.sp_executesql N'INSERT #Outer VALUES (1);';
SELECT * FROM #Outer; -- 1
EXEC sys.sp_executesql N'CREATE TABLE #Inner(Id int); INSERT #Inner VALUES(2);';
SELECT OBJECT_ID('tempdb..#Inner') AS InnerAfterBatch; -- NULL
DROP TABLE #Outer;
```

Use two independent lab connections for the following demonstration. Choose a globally unique scratch name first; do not drop someone else's global table. Do not use sensitive data.

```sql
-- Session A: execute and keep connected.
CREATE TABLE ##TempDataGuide08Demo(Id int NOT NULL);
INSERT ##TempDataGuide08Demo VALUES(42);
```

```sql
-- Session B: while A remains connected.
SELECT * FROM ##TempDataGuide08Demo; -- 42
```

```sql
-- Session A: after B's statement completes.
DROP TABLE ##TempDataGuide08Demo;
```

The global object is not tenant-private. A session-local `@table` declared outside dynamic SQL is not directly visible in that SQL text. Pass typed parameters or use an outer #temp when necessary. Avoid sharing temp state between pooled requests.

### Lab F — rollback semantics

```sql
DROP TABLE IF EXISTS #RollbackProbe;
CREATE TABLE #RollbackProbe(Id int PRIMARY KEY);
DECLARE @RollbackProbe TABLE(Id int PRIMARY KEY);
BEGIN TRANSACTION;
INSERT #RollbackProbe VALUES(1);
INSERT @RollbackProbe VALUES(1);
ROLLBACK TRANSACTION;
SELECT COUNT(*) AS TempRows FROM #RollbackProbe; -- 0
SELECT COUNT(*) AS VariableRows FROM @RollbackProbe; -- 1
DROP TABLE #RollbackProbe;
GO
```

Do not treat retained table variable rows, including captured OUTPUT data, as evidence of successful commit. Ordinary table variable modifications are not undone by an outer user transaction rollback; failed individual statements still have their own semantics. Use durable transaction outcome records (Guide 06).

### Lab G — table variables, TVDC and plan reuse

Run with actual execution plans enabled in SSMS. Create the two procedures below in the lab database. The first uses a conventional table variable; the second has the same shape with a local temp table. Both return an aggregate to avoid network transfer bias. The input controls stage size; distribution remains skewed by construction.

```sql
CREATE OR ALTER PROCEDURE dbo.ProbeVariable @MaxPaymentId bigint
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Stage TABLE
    (
        PaymentId bigint PRIMARY KEY,
        AccountId int NOT NULL,
        Amount decimal(19,4) NOT NULL,
        INDEX IX_Stage_Account NONCLUSTERED (AccountId)
    );
    INSERT @Stage(PaymentId,AccountId,Amount)
    SELECT PaymentId,AccountId,Amount FROM dbo.Payment
    WHERE TenantId=1 AND PaymentId<=@MaxPaymentId;
    SELECT COUNT_BIG(*) AS RowsMatched,SUM(s.Amount) AS Total
    FROM @Stage s JOIN dbo.Account a
      ON a.TenantId=1 AND a.AccountId=s.AccountId
    WHERE a.AccountId=1;
END;
GO
CREATE OR ALTER PROCEDURE dbo.ProbeTemp @MaxPaymentId bigint
AS
BEGIN
    SET NOCOUNT ON;
    CREATE TABLE #Stage
    (
        PaymentId bigint PRIMARY KEY,
        AccountId int NOT NULL,
        Amount decimal(19,4) NOT NULL,
        INDEX IX_Stage_Account NONCLUSTERED (AccountId)
    );
    INSERT #Stage(PaymentId,AccountId,Amount)
    SELECT PaymentId,AccountId,Amount FROM dbo.Payment
    WHERE TenantId=1 AND PaymentId<=@MaxPaymentId;
    SELECT COUNT_BIG(*) AS RowsMatched,SUM(s.Amount) AS Total
    FROM #Stage s JOIN dbo.Account a
      ON a.TenantId=1 AND a.AccountId=s.AccountId
    WHERE a.AccountId=1;
END;
GO
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
-- Mark only the lab procedure for recompilation; do not clear instance cache.
EXEC sys.sp_recompile N'dbo.ProbeVariable';
EXEC dbo.ProbeVariable @MaxPaymentId=20;
EXEC dbo.ProbeVariable @MaxPaymentId=80000;
EXEC sys.sp_recompile N'dbo.ProbeVariable';
EXEC dbo.ProbeVariable @MaxPaymentId=80000;
EXEC dbo.ProbeVariable @MaxPaymentId=20;
EXEC sys.sp_recompile N'dbo.ProbeTemp';
EXEC dbo.ProbeTemp @MaxPaymentId=20;
EXEC dbo.ProbeTemp @MaxPaymentId=80000;
EXEC sys.sp_recompile N'dbo.ProbeTemp';
EXEC dbo.ProbeTemp @MaxPaymentId=80000;
EXEC dbo.ProbeTemp @MaxPaymentId=20;
SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

Expected output: 20 or 60,000 matched rows depending on input; each mechanism returns the same total for a given parameter. The stage sizes are 20 and 80,000. The first-execution population is an input to compilation, not a prediction of the filtered cardinality. Investigate whether subsequent executions retain estimates from earlier compilation. Auto-recompilation, optimizer simplifications and plan variants may change results. No particular join operator, memory grant or latency is promised.

To isolate TVDC, in a separate session repeat the following batch at compatibility level 160. It uses a statement-scoped hint rather than disabling an instance feature. Compare access operator estimates before filtering if visible; do not compare estimated operator percentages between plans as if they were runtime measurements.

```sql
DECLARE @Probe TABLE (PaymentId bigint PRIMARY KEY, Amount decimal(19,4));
INSERT @Probe SELECT PaymentId,Amount FROM dbo.Payment WHERE TenantId=1;
SELECT SUM(Amount) AS Total FROM @Probe;
SELECT SUM(Amount) AS Total FROM @Probe
OPTION (USE HINT('DISABLE_DEFERRED_COMPILATION_TV'));
SELECT SUM(Amount) AS Total FROM @Probe OPTION (RECOMPILE);
GO
```

Compare the estimated rows, actual rows, compile CPU/time, elapsed time and logical reads across the three statements. TVDC should be eligible in the first statement, but optimizer transformations may obscure the estimate. The disable hint demonstrates legacy estimation behavior without changing compatibility; statement recompile is a separate alternative, not a persistent plan cache solution. For a more sensitive benchmark, add a join to a large relation and group by a skewed attribute, retaining identical semantics in every variant.

### Lab H — table-valued parameters and typed batch contracts

Define the type once, as a deployment artifact. A caller must have the required EXECUTE and REFERENCES permissions on the type or containing schema/database, plus EXECUTE on the procedure. Avoid broad grants. The caller is responsible for binding the TVP using a supported driver; SQL Server does not maintain distribution statistics on TVP columns.

```sql
CREATE TYPE dbo.PaymentKeyList AS TABLE
(
    PaymentId bigint NOT NULL PRIMARY KEY
);
GO
CREATE OR ALTER PROCEDURE dbo.GetPaymentBatch
    @TenantId int,
    @Keys dbo.PaymentKeyList READONLY
AS
BEGIN
    SET NOCOUNT ON;
    -- Teaching lab: a trusted service chooses the authorized tenant.
    -- Production must verify entitlement independently of this parameter.
    IF @TenantId IS NULL OR @TenantId NOT IN (1,2)
        THROW 51004,'Invalid tenant',1;
    SELECT p.PaymentId,p.AccountId,p.Amount,p.Status
    FROM @Keys k JOIN dbo.Payment p ON p.PaymentId=k.PaymentId
    WHERE p.TenantId=@TenantId ORDER BY p.PaymentId;
END;
GO
CREATE OR ALTER PROCEDURE dbo.GetPaymentBatchStaged
    @TenantId int,
    @Keys dbo.PaymentKeyList READONLY
AS
BEGIN
    SET NOCOUNT ON;
    IF @TenantId IS NULL OR @TenantId NOT IN (1,2)
        THROW 51004,'Invalid tenant',1;
    CREATE TABLE #Keys(PaymentId bigint NOT NULL PRIMARY KEY);
    INSERT #Keys(PaymentId) SELECT PaymentId FROM @Keys;
    SELECT p.PaymentId,p.AccountId,p.Amount,p.Status
    FROM #Keys k JOIN dbo.Payment p ON p.PaymentId=k.PaymentId
    WHERE p.TenantId=@TenantId ORDER BY p.PaymentId;
END;
GO
DECLARE @Keys dbo.PaymentKeyList;
INSERT @Keys VALUES (1),(2),(80001),(100001);
EXEC dbo.GetPaymentBatch @TenantId=1,@Keys=@Keys;
EXEC dbo.GetPaymentBatchStaged @TenantId=1,@Keys=@Keys;
GO
```

Expected both procedures return only IDs 1 and 2, omitting a different tenant's key and a nonexistent key. Define explicitly whether an API should omit inaccessible keys, reject the entire batch, or report per-row outcomes without leaking unauthorized existence. The teaching contract silently omits both. A duplicate ID fails at insertion into the type because the type has a primary key. READONLY prohibits modifying the parameter within the receiving routine, not modifying the caller's variable.

Benchmark 0, 1, 20, 1,000 and 80,000 input keys (including mixed tenant IDs), using `INSERT @Keys SELECT TOP (...) PaymentId FROM dbo.Payment ORDER BY PaymentId` in separate batches or after deleting prior variable rows. Use an application load harness for real transport cost; local T-SQL calls omit serialization, network and client memory overhead. Capture result consumption as well as server execution. For very large imports compare bulk-copy ingestion into a controlled staging table. Do not embed large comma-separated input strings in SQL or concatenate identifiers from client input.

### Lab I — optional memory-optimized table variables

Run only on a separately approved SQL Server instance supporting In-Memory OLTP with sufficient memory. A memory-optimized filegroup and container must exist in this user database. The following provisioning template is **not directly runnable until the administrator replaces the example path**. The parent directory must exist, the container directory must not already exist, and the SQL Server service account requires access. A database with memory-optimized filegroup provisioning has additional lifecycle considerations; keep this lab optional. Skip if an approved filegroup already exists and adapt its name. Verify edition-specific resource limits and backup/restore support.

```sql
-- DBA provisioning template; edit path and review before running.
ALTER DATABASE TempDataDecisionLab
ADD FILEGROUP TempDataLabXtp CONTAINS MEMORY_OPTIMIZED_DATA;
ALTER DATABASE TempDataDecisionLab
ADD FILE (NAME=N'TempDataLabXtpContainer',
          FILENAME=N'D:\SQLData\TempDataLabXtpContainer')
TO FILEGROUP TempDataLabXtp;
GO
USE TempDataDecisionLab;
GO
CREATE TYPE dbo.MemoryPaymentKeyList AS TABLE
(
    PaymentId bigint NOT NULL PRIMARY KEY NONCLUSTERED,
    AccountId int NOT NULL,
    INDEX IX_MemoryAccount NONCLUSTERED (AccountId)
) WITH (MEMORY_OPTIMIZED=ON);
GO
DECLARE @MemoryKeys dbo.MemoryPaymentKeyList;
INSERT @MemoryKeys(PaymentId,AccountId)
SELECT PaymentId,AccountId FROM dbo.Payment
WHERE TenantId=1 AND PaymentId<=1000;
SELECT AccountId,COUNT_BIG(*) AS RowsMatched
FROM @MemoryKeys GROUP BY AccountId;
GO
```

Expected one group, account 1 with 1,000 rows. Create the memory-optimized type during deployment, then declare variables as needed. A memory-optimized table variable must use a pre-created type and supported index. Unlike a persistent `SCHEMA_ONLY` memory-optimized table, its instances have variable scope; the type remains database metadata. A `SCHEMA_ONLY` table is a shared persistent schema with non-durable rows, not a drop-in private session table. A memory-optimized type may also be used for a TVP where appropriate.

For exact full-key equality workloads, an alternative type could specify `PRIMARY KEY NONCLUSTERED HASH (PaymentId) WITH (BUCKET_COUNT=16384)` rather than the range-capable primary key above. Select bucket count against expected distinct keys and actual collision chains. Do not choose hash for range access or prefix-only composite-key searches. Memory-optimized objects can reduce tempdb table allocations but do not eliminate other tempdb users such as spills. Measure XTP memory under concurrency, enforce input bounds and validate failure behavior under memory pressure. Never assume all conventional temp table or variable semantics transfer unchanged.

### Lab J — materialize once versus repeated logical reference

This example uses a deliberately reusable aggregate relation. Each variant returns both metrics in a single result row. The temp table variant has a separate extraction statement, which may have different consistency semantics if the source changes concurrently; run against immutable lab data for equivalence.

```sql
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
;WITH Totals AS
(
    SELECT AccountId, SUM(Amount) AS Total
    FROM dbo.Payment WHERE TenantId=1 AND Status='S'
    GROUP BY AccountId
)
SELECT (SELECT COUNT_BIG(*) FROM Totals WHERE Total>=1000) AS LargeAccounts,
       (SELECT SUM(Total) FROM Totals) AS GrandTotal;

DROP TABLE IF EXISTS #Totals;
SELECT AccountId,SUM(Amount) AS Total INTO #Totals
FROM dbo.Payment WHERE TenantId=1 AND Status='S'
GROUP BY AccountId;
SELECT (SELECT COUNT_BIG(*) FROM #Totals WHERE Total>=1000) AS LargeAccounts,
       (SELECT SUM(Total) FROM #Totals) AS GrandTotal;
DROP TABLE #Totals;
SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

Compare complete producer and consumer metrics. A single-pass alternative avoids both repeat references and explicit storage:

```sql
;WITH Totals AS
(
    SELECT AccountId,SUM(Amount) AS Total
    FROM dbo.Payment WHERE TenantId=1 AND Status='S'
    GROUP BY AccountId
)
SELECT COUNT_BIG(CASE WHEN Total>=1000 THEN 1 END) AS LargeAccounts,
       SUM(Total) AS GrandTotal FROM Totals;
```

All three should return identical values, including zero count and NULL grand total for an empty input. Test empty input separately. This is an example of algebraic simplification before materialization; a CTE and repeated references do not force physical repeated scans. Inspect spools, scan counts and actual executions. Include the third alternative in the comparison.

### Lab K — concurrency and tempdb allocation measurement

This is a bounded, synthetic load test for a disposable instance. Do not deliberately stress a shared or production server. Start with one worker and small iterations; stop if storage, latency or memory exceeds agreed limits. Each worker executes the same procedure using its own connection. Run 1, 2, 4 and 8 workers as capacity allows, with equal iteration counts and a coordinated start using the harness. Do not confuse worker count with CPU count.

```sql
CREATE OR ALTER PROCEDURE dbo.TempChurn @Iterations int=50
AS
BEGIN
    SET NOCOUNT ON;
    IF @Iterations IS NULL OR @Iterations NOT BETWEEN 1 AND 200
        THROW 51005,'Iteration limit exceeded',1;
    DECLARE @i int=0;
    WHILE @i<@Iterations
    BEGIN
        CREATE TABLE #Churn(Id bigint PRIMARY KEY, Amount decimal(19,4));
        INSERT #Churn SELECT TOP (1000) PaymentId,Amount
        FROM dbo.Payment ORDER BY PaymentId;
        DROP TABLE #Churn;
        SET @i+=1;
    END;
END;
GO
EXEC dbo.TempChurn @Iterations=50;
```

For a comparator with reduced creation frequency, create `#Churn` once before the loop and replace `DROP TABLE` inside the loop with `TRUNCATE TABLE`; drop after the loop. For another comparator use a conventional table variable declared before the loop and `DELETE` between iterations. Keep rows, constraints, input order and output contract identical; DELETE and TRUNCATE have different costs, so the comparison measures complete strategies, not just metadata. Temporary object caching may reduce creation cost even without explicit reuse. Repeated loops might be too short to expose contention; use a controlled harness, not unbounded loops. Capture throughput, latency, wait deltas, user-object allocation deltas and CPU. An observer can use the read-only queries in Section 07. This lab does not guarantee a specific contention wait or recommend a server change solely from synthetic results.

### Lab L — tenant-scoped, restartable settlement stage

A durable stage, unlike a #temp table, can be reconstructed and processed after a worker disconnects. This small example demonstrates keys and duplicate prevention, not a complete settlement state machine. Use dedicated service authorization and immutable upstream data or a well-defined consistent cutoff. Keep money in exact decimals and use currency as a grouping key for multi-currency workloads.

```sql
CREATE TABLE dbo.SettlementRun
(
    TenantId int NOT NULL,
    RunId uniqueidentifier NOT NULL,
    CutoffDate date NOT NULL,
    State char(1) NOT NULL CHECK (State IN ('N','C','F')),
    CreatedUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
    PRIMARY KEY(TenantId,RunId)
);
CREATE TABLE dbo.SettlementStage
(
    TenantId int NOT NULL,
    RunId uniqueidentifier NOT NULL,
    PaymentId bigint NOT NULL,
    Amount decimal(19,4) NOT NULL,
    PRIMARY KEY(TenantId,RunId,PaymentId),
    FOREIGN KEY(TenantId,RunId) REFERENCES dbo.SettlementRun(TenantId,RunId)
);
-- Add a tenant-scoped alternate key for a declarative cross-tenant FK.
ALTER TABLE dbo.Payment ADD CONSTRAINT UQ_Payment_Tenant_Payment
UNIQUE(TenantId,PaymentId);
ALTER TABLE dbo.SettlementStage ADD CONSTRAINT FK_Stage_Payment
FOREIGN KEY(TenantId,PaymentId) REFERENCES dbo.Payment(TenantId,PaymentId);
GO
SET XACT_ABORT ON;
DECLARE @RunId uniqueidentifier=NEWID(), @CutoffDate date='20250201';
BEGIN TRY
    BEGIN TRANSACTION;
    INSERT dbo.SettlementRun(TenantId,RunId,CutoffDate,State)
    VALUES(1,@RunId,@CutoffDate,'N');
    INSERT dbo.SettlementStage(TenantId,RunId,PaymentId,Amount)
    SELECT TenantId,@RunId,PaymentId,Amount FROM dbo.Payment
    WHERE TenantId=1 AND Status='S' AND BookedDate<@CutoffDate;
    UPDATE dbo.SettlementRun SET State='C'
    WHERE TenantId=1 AND RunId=@RunId;
    COMMIT;
    SELECT @RunId AS RunId,COUNT_BIG(*) AS Items,SUM(Amount) AS Total
    FROM dbo.SettlementStage WHERE TenantId=1 AND RunId=@RunId;
END TRY
BEGIN CATCH
    IF XACT_STATE()<>0 ROLLBACK;
    THROW;
END CATCH;
GO
```

State C here means capture completed, not external settlement completed. The composite foreign key prevents cross-tenant references; it does not authorize access or guarantee captured amounts equal the current payment amount. This example generates a new run ID each invocation: a real retry must use the same durable run/request ID, verify the cutoff and other request fields, and reconcile existing outcomes before restarting. Add source versions, immutable snapshot or watermark guarantees, idempotent posting keys, atomic claim/lease transitions, retry count, checkpoints and retention policy. A date alone does not establish a transactionally consistent high-water mark when late-arriving changes are possible.

```mermaid
sequenceDiagram
    participant W as Authorized batch worker
    participant S as Source payment store
    participant D as Durable run and stage
    participant T as Local temp workset
    participant P as Posting transaction
    W->>D: Create or reconcile durable run ID
    W->>S: Read approved cutoff and scope
    W->>D: Persist stage and capture outcome atomically
    W->>T: Load bounded chunk by stable key
    W->>P: Post with idempotent business keys
    P->>D: Persist outcome and checkpoint atomically
    Note over W,D: On disconnect resume from durable state
```

### Cleanup and reruns

Most scratch objects are dropped explicitly or disappear at scope exit. Labs A–K can be rerun after checking object creation prerequisites; CREATE TYPE and Lab L schema creation are one-time operations. Lab I provisioning is also one-time. Close all lab connections; if no further tests are needed, an authorized administrator can drop the isolated database by its exact name after verifying ownership and that no other users need it. Do not use forced disconnection against a shared instance. Keep benchmark evidence outside the disposable database. Remove any abandoned global scratch object only after verifying ownership. Restore altered session options or reconnect after tests. Never drop an In-Memory OLTP container directory manually while SQL Server owns it.

## 06. Enterprise scenarios

| Scenario | Recommended starting point | Required safeguards |
|---|---|---|
| Teller account inquiry | Single SELECT / CTE | Authorized tenant, narrow projection, correct isolation |
| Branch hierarchy rollup | Recursive CTE | Cycle detection, depth contract, duplicate path policy |
| Payment API receives batch IDs | TVP | Type constraints, size limits, verified tenant mapping |
| Complex batch joins with variable size | TVP to #temp or direct #temp | Compare copy/index costs and actual estimates |
| End-of-day reconciliation | #temp for working set; durable run for outcome | Exact amount, currency, consistent cutoff, restart keys |
| High-volume settlement | Durable staging plus bounded #temp chunks | Idempotent posting, checkpoints, failure recovery |
| Fraud feature aggregation | CTE or materialized phase | Point-in-time correctness, restricted sensitive fields |
| Multi-session parallel processing | Durable work queue / stage | Atomic claim, lease expiry, deduplication |
| High-frequency short requests | @table or memory-optimized type if proven | Memory budget, p95/p99, failure handling |
| Reporting repeated aggregates | #temp or maintained durable projection | Freshness, authorization, source snapshot |

### Banking reconciliation contract

Choose a grain such as `(TenantId, CurrencyCode, AccountId, BusinessDate)`. Match debits and credits to immutable journal identifiers; verify both counts and amounts, separately handle zero-row groups and rounding, and reconcile before persisting completion. Retain discrepancy records in durable authorized tables. Never use a temporary aggregate as the authoritative ledger. For dual-control workflows, preserve maker/checker identities and immutable approval evidence (Guides 05–07).

### Batch-processing contract

Use bounded chunks selected by stable key, not OFFSET on a changing source. A high-water mark requires a defined late-arrival and update policy; it is not simply MAX(identity). Record run ID, source version or cutoff, owner, input manifest, state, attempts and last durable checkpoint. Commit each independently idempotent chunk with the corresponding checkpoint if the business allows partial progress. For all-or-nothing workflows, do not silently replace atomicity with chunk commits. Publish external messages through an outbox where needed. Backpressure protects the shared tempdb and memory budget; throttle by measured resource limits rather than arbitrary sleep values.

### Multi-tenant materialization

Choose authenticated tenant context before populating intermediate rows; include tenant keys on every mixed-tenant relation and join. Do not assume base-table RLS automatically applies to copied rows in a temp table, TVP or durable stage. Temporary tables have a scope boundary, not an independent business authorization policy. Protect durable staging with explicit RBAC and RLS as applicable, and enforce tenant-scoped foreign keys. Avoid `##temp` for sensitive information, minimize copied columns, and ensure result exports and execution plans do not expose sensitive literals or values.

## 07. Performance, security and operations

### 7.1 Read actual plans and measure the whole operation

| Signal | Interpretation | Candidate action |
|---|---|---|
| Large estimate/actual mismatch | Missing distribution information, skew, stale stats | #temp stats, query rewrite, targeted recompile |
| Nested loops with many actual executions | Repeated inner work | Better join input or access path; do not force join by default |
| Hash or sort spill warning | Insufficient grant or large intermediate rows | Improve estimates, narrow rows, reduce input, inspect grant feedback |
| Excessive grant with low usage | Estimate or row-width mismatch | Improve estimate, evaluate plan stability |
| Spool | Internal reuse or Halloween protection, among other reasons | Inspect actual executions/rewinds; no automatic removal |
| Expensive index build | Materialization cost exceeds savings | Reduce indexes, load shape, or retain inline expression |
| Compile CPU growth | Frequent recompiles or dynamic shape churn | Stable procedure/type schema, targeted policies |

Capture actual plan XML in the lab and inspect `EstimatedRows`, actual rows and execution counts, join predicates, residual predicates, scan/seek behavior, memory grant information and spill warnings. Operator costs are optimizer estimates. STATISTICS IO includes worktable/workfile observations where reported; it is not a complete allocation accounting system. STATISTICS TIME reports compile and execution metrics; parallel worker CPU can exceed wall-clock duration. Query Store provides aggregated runtime and plan history for captured queries, not per-execution actual plans. A query's multiple statements must be correlated at the application operation level.

### 7.2 tempdb space inventory (read-only)

Use an authorized observer session. SQL Server 2022 commonly requires `VIEW SERVER PERFORMANCE STATE` for server-scope performance DMVs; check each DMV's requirements. Do not grant broad production visibility to application roles. Space counters are pages of 8 KiB; dividing by 128 converts pages to MiB. The following file view applies to tempdb; log capacity is monitored separately.

```sql
USE tempdb;
SELECT file_id, name, type_desc, size/128.0 AS SizeMiB,
       growth, is_percent_growth, max_size, physical_name
FROM sys.database_files ORDER BY file_id;
SELECT file_id,
       unallocated_extent_page_count/128.0 AS FreeExtentMiB,
       user_object_reserved_page_count/128.0 AS UserMiB,
       internal_object_reserved_page_count/128.0 AS InternalMiB,
       version_store_reserved_page_count/128.0 AS VersionMiB,
       mixed_extent_page_count/128.0 AS MixedExtentMiB
FROM sys.dm_db_file_space_usage;
SELECT total_log_size_in_bytes/1048576.0 AS LogMiB,
       used_log_space_in_bytes/1048576.0 AS UsedLogMiB,
       used_log_space_in_percent
FROM sys.dm_db_log_space_usage;
```

Reserved categories are not a precise sum of every byte in a file. User objects, internal objects and version store have different remedies. The log can fill even when data-file space is available. Monitor filesystem headroom and growth latency independently.

```sql
-- Completed-task counters accumulated by session, not current-task totals.
SELECT session_id,
 (user_objects_alloc_page_count-user_objects_dealloc_page_count)/128.0 AS NetUserMiB,
 (internal_objects_alloc_page_count-internal_objects_dealloc_page_count)/128.0 AS NetInternalMiB,
 user_objects_alloc_page_count/128.0 AS GrossUserMiB
FROM sys.dm_db_session_space_usage
ORDER BY NetUserMiB DESC;

-- Active request/task counters; parallel tasks can share a request.
SELECT session_id,request_id,
 SUM(user_objects_alloc_page_count-user_objects_dealloc_page_count)/128.0 AS NetUserMiB,
 SUM(internal_objects_alloc_page_count-internal_objects_dealloc_page_count)/128.0 AS NetInternalMiB
FROM sys.dm_db_task_space_usage
GROUP BY session_id,request_id
ORDER BY NetInternalMiB DESC;
```

Counters can be affected by deferred deallocation and caching; compare deltas and peak values, not just the final net difference. Session counters update when tasks end. Do not double-count completed and active counters when building totals. Capture start/end snapshots in a separate monitoring database or external system.

### 7.3 Contention taxonomy and diagnosis

```mermaid
flowchart TD
    A[Tempdb symptoms] --> B{Dominant evidence}
    B -->|PAGELATCH on allocation page| C[Allocation contention]
    B -->|PAGELATCH on catalog page| D[Metadata contention]
    B -->|PAGEIOLATCH and file latency| E[Storage IO pressure]
    B -->|Internal space and spill| F[Query grant or plan issue]
    B -->|Version space growth| G[Long version consumers]
    B -->|Log utilization or WRITELOG| H[Log capacity or latency]
    C --> I[Balance data files and reduce churn]
    D --> J[Evaluate caching and memory optimized metadata]
    E --> K[Measure storage and reduce IO]
    F --> L[Fix estimates and intermediate size]
    G --> M[Review transaction duration and isolation]
    H --> N[Review long transactions and log sizing]
```

A page latch is a synchronization mechanism for memory-resident pages, not a disk-read wait. PAGEIOLATCH generally involves I/O completion; LCK waits concern transaction locks. PAGELATCH alone does not prove tempdb allocation contention: identify the database, file, page and page type first. Inspect current requests and wait tasks, then aggregate waits over a defined interval. Do not clear global wait counters for a lab.

```sql
SELECT session_id,request_id,status,wait_type,wait_time,wait_resource,
       blocking_session_id,cpu_time,logical_reads
FROM sys.dm_exec_requests
WHERE wait_type LIKE N'PAGELATCH%'
   OR wait_type LIKE N'PAGEIOLATCH%'
   OR wait_type IN (N'WRITELOG',N'RESOURCE_SEMAPHORE');

SELECT session_id,wait_type,wait_duration_ms,resource_description,
       blocking_session_id
FROM sys.dm_os_waiting_tasks
WHERE wait_type LIKE N'PAGELATCH%';

-- Map current page resources using SQL Server 2019+ functions.
-- The page_resource field may be NULL or unavailable for non-page waits.
SELECT r.session_id,r.wait_type,p.db_id,p.file_id,p.page_id,
       i.page_type_desc,i.object_id
FROM sys.dm_exec_requests r
CROSS APPLY sys.fn_PageResCracker(r.page_resource) p
CROSS APPLY sys.dm_db_page_info(p.db_id,p.file_id,p.page_id,'LIMITED') i
WHERE r.page_resource IS NOT NULL AND p.db_id=DB_ID('tempdb')
  AND r.wait_type LIKE N'PAGELATCH%';
```

Page mappings are instantaneous and may change; use repeated snapshots and verify page type. Some page types have no meaningful object ID. For file I/O, sample cumulative DMV counters twice, compute deltas and divide stall delta by operation delta (guard against zero and counter reset).

```sql
SELECT f.name,f.type_desc,v.num_of_reads,v.io_stall_read_ms,
       v.num_of_writes,v.io_stall_write_ms,v.num_of_bytes_read,
       v.num_of_bytes_written
FROM sys.dm_io_virtual_file_stats(DB_ID('tempdb'),NULL) v
JOIN tempdb.sys.database_files f ON f.file_id=v.file_id;
```

For version retention review the transaction age, isolation and database ADR configuration; `sys.dm_tran_active_snapshot_database_transactions` is a starting point, not a complete attribution for every version consumer. Monitor PVS separately for ADR-enabled user databases. Do not kill a session simply because it is oldest; determine business impact and rollback consequences.

### 7.4 Configuration and capacity decisions

- Pre-size tempdb data and log files to measured peak usage plus agreed growth margin. Use equal initial size and growth settings among data files. Fixed MiB growth is easier to budget than percent growth; choose values appropriate to the workload and disk.
- Microsoft's conventional starting guidance is up to eight equally sized data files (one per logical processor when there are eight or fewer); beyond that, increase in groups of four only if allocation contention persists and validate. It is a starting point, not a universal target. Additional log files generally do not parallelize transaction logging.
- Avoid routine shrinking, automatic growth as a capacity plan, or obsolete trace flags copied from older SQL Server versions. Validate behavior on the deployed version and cumulative update.
- Separate or provision storage for data/log I/O as justified by measured latency and bandwidth. Multiple logical files on one slow physical device do not create bandwidth.
- Prefer reducing avoidable object churn and excess intermediate rows before server-level configuration changes. Temporary objects created in stored procedures may benefit from caching; post-creation DDL and certain patterns can inhibit caching. Test rather than assume eligibility.
- Memory-optimized tempdb metadata (2019+) targets metadata contention, not allocation map contention or I/O. It consumes XTP memory and has compatibility restrictions, including some interactions with memory-optimized objects in user databases. Review Microsoft guidance and test recovery and resource governance before enabling.

```sql
-- Read-only inventory; no instance changes.
SELECT SERVERPROPERTY('IsTempdbMetadataMemoryOptimized') AS MetadataMemoryOptimized;
SELECT name,value,value_in_use,is_dynamic
FROM sys.configurations
WHERE name=N'tempdb metadata memory-optimized';
SELECT type,SUM(pages_kb)/1024.0 AS AllocatedMiB
FROM sys.dm_os_memory_clerks
WHERE type=N'MEMORYCLERK_XTP' GROUP BY type;
```

A DBA-approved change uses `ALTER SERVER CONFIGURATION SET MEMORY_OPTIMIZED TEMPDB_METADATA = ON;` followed by a planned instance restart, and the corresponding OFF change and restart for rollback. This is not part of the runnable lab. Validate the feature and platform, monitor memory pressure, and use approved resource-pool configuration where relevant. Do not enable it just because tempdb is busy.

### 7.5 Security and operational telemetry

Keep temporary data minimal, avoid copying secrets or unnecessary PII, and ensure storage encryption, host security and diagnostic retention policies match source sensitivity. On SQL Server, tempdb is automatically encrypted when any user database has TDE enabled; validate storage protection rather than assuming that all temporary processing is automatically confidential. Encryption does not replace tenant authorization. Restrict plan and DMV access because text, parameter values and file paths can be sensitive. Parameterize dynamic SQL and use explicit type contracts (Guide 07).

Monitor per-operation input size, stage row count, elapsed and CPU time, logical reads, peak tempdb bytes, spills, retry count and outcome; avoid raw sensitive payloads in telemetry. Alert on sustained capacity depletion, excessive autogrowth, metadata/allocation wait regressions and memory pressure. Measure concurrency explicitly: one session's improvement may reduce aggregate throughput if it increases shared tempdb work.

## 08. Best practices and anti-patterns

| Anti-pattern | Why it fails | Preferred alternative |
|---|---|---|
| Assuming CTE results are cached | No materialization contract | Inspect plan; materialize only when justified |
| Replacing every CTE with #temp | Adds writes and phase boundaries | Keep single statements where efficient |
| Treating @table as memory-only | Ordinary variables use tempdb | Measure actual allocations |
| Hard-coded 100-row or 1,000-row rule | Data distributions and reuse differ | Benchmark representative sizes |
| Assuming TVDC creates histograms | Initial cardinality is not distribution | #temp statistics or query redesign |
| Testing only first execution | Cached estimates can misfit later sizes | Small-first and large-first tests |
| Recompile every query | Compile CPU and lost reuse | Target statements with demonstrated benefit |
| Indexing every temporary column | Build/write and space costs | Minimal workload-oriented indexes |
| Ignoring stage creation cost | False performance comparison | End-to-end metrics |
| SELECT * INTO production staging | Unstable schema and excess data | Explicit projection and schema |
| Assuming SELECT INTO copies constraints | Integrity gap | Define keys and constraints explicitly |
| Named temporary constraints in concurrent transactions | Potential creation serialization | Unnamed constraints or reviewed design |
| Using ##temp for tenant data | Cross-session exposure and races | Local or authorized durable stage |
| Relying on pooled session state | Unreliable lifecycle | Explicit request setup and cleanup |
| Treating variable rows as commit proof | Outer rollback does not clear ordinary table variable | Durable outcome record |
| Recursive CTE without cycle/termination policy | Runaway work or silent truncation | Depth/cycle validation and bounded recursion |
| Copying RLS-protected data without new access policy | Source policy not inherited | Re-enforce entitlement and tenant scope |
| Using #temp for restart checkpoint | Lost at disconnect/restart | Durable checkpoint and idempotent chunk |
| Shrinking tempdb routinely | Repeated growth and latency | Capacity plan and pre-size |
| Adding files for every latch wait | Wrong bottleneck diagnosis | Identify page and contention type |
| Enabling memory optimization without a budget | Memory exhaustion and new failure modes | Capacity tests and supported configuration |
| NOLOCK for faster reconciliation | Dirty/inconsistent results | Appropriate isolation and stable cutoff |

## 09. Testing and validation

### 9.1 Functional and negative test matrix

| ID | Test | Expected outcome |
|---|---|---|
| F01 | Setup row counts and distribution | 100,000 payments, 80k/20k tenants, 60k hot account |
| F02 | CTE vs derived table | Identical grouped results |
| F03 | Recursive tree | Five nodes, depth 3 |
| F04 | Cycle and disconnected component | Bounded traversal; separate integrity check detects invalid graph |
| F05 | Stage duplicate PaymentId | PK rejects duplicate |
| F06 | SELECT INTO vs explicit | Same values; schema differences documented |
| F07 | Local #temp across dynamic SQL | Outer visible to child, inner not visible after child |
| F08 | Global temp in second connection | Visible while creator remains connected |
| F09 | Rollback test | #temp insert rolled back; ordinary @table row retained |
| F10 | Empty input | Zero count; SUM NULL where expected |
| F11 | TVP duplicate input | Type key rejects duplicate |
| F12 | TVP mixed tenant input | Only authorized tenant rows for lab caller contract |
| F13 | TVP direct vs staged | Same ordered result |
| F14 | Small/large compilation orders | Same results; compare estimates and runtime |
| F15 | Repeated aggregate strategies | Same counts and total |
| F16 | Durable stage cross-tenant key | Composite FK rejects mismatched tenant |
| F17 | Worker disconnect | Local state lost; committed durable stage remains |
| F18 | Duplicate durable posting request | Production idempotency test must prevent duplicate effects |
| F19 | Memory pressure | Bounded, handled failure; no silent loss |
| F20 | Concurrent throughput | No unexplained correctness or capacity regression |

F18 is a required system-level test, not implemented by the teaching-stage schema. F19 requires approved fault injection or a constrained isolated test environment. Do not induce memory exhaustion, disk exhaustion or service interruption on production. Test global temp automatic cleanup by allowing Session A to disconnect after Session B completes, then checking from a fresh session; this assumes the default auto-drop configuration. Verify no conflicting scratch object before each run.

### 9.2 Executable integrity assertions

Run in the lab after setup; the settlement-stage FK test requires Lab L schema. For the negative test, capture the expected constraint violation and roll back any active transaction. Ensure the test cannot be falsely satisfied by an unrelated foreign key failure: use an existing run for tenant 1 and an actual tenant 2 payment.

```sql
USE TempDataDecisionLab;
IF (SELECT COUNT_BIG(*) FROM dbo.Account)<>2000
    THROW 51100,'Account count mismatch',1;
IF (SELECT COUNT_BIG(*) FROM dbo.Payment WHERE TenantId=1 AND AccountId=1)<>60000
    THROW 51101,'Hot account count mismatch',1;
IF EXISTS
(
    SELECT 1 FROM dbo.Payment p
    LEFT JOIN dbo.Account a ON a.TenantId=p.TenantId AND a.AccountId=p.AccountId
    WHERE a.AccountId IS NULL
)
    THROW 51102,'Orphaned payment',1;
GO
SET XACT_ABORT ON;
DECLARE @TestRun uniqueidentifier=NEWID(), @Caught int=0;
BEGIN TRY
    BEGIN TRAN;
    INSERT dbo.SettlementRun(TenantId,RunId,CutoffDate,State)
    VALUES(1,@TestRun,'20250201','N');
    INSERT dbo.SettlementStage(TenantId,RunId,PaymentId,Amount)
    VALUES(1,@TestRun,80001,1.0000); -- payment 80001 belongs to tenant 2
    ROLLBACK;
END TRY
BEGIN CATCH
    SET @Caught=ERROR_NUMBER();
    IF XACT_STATE()<>0 ROLLBACK;
    IF @Caught<>547 THROW;
END CATCH;
IF @Caught<>547 THROW 51103,'Expected tenant FK rejection',1;
GO
```

For exact result equivalence on arbitrary duplicate-bearing data, compare grouped values with `COUNT_BIG(*)` multiplicities in both directions using EXCEPT, or use a stable unique key and compare values including NULL semantics. A checksum alone is not proof of equivalence. Capture output with compatible schemas and verify currency, scale, rounding, date boundaries, tenant scope and stable ordering when ordering is part of the API.

### 9.3 Benchmark protocol

1. Record SQL Server build, edition, compatibility, database-scoped configurations, hardware, memory, tempdb layout, source row counts, distribution and index definitions.
2. Freeze the synthetic source or use a defined consistent snapshot. Establish functional equivalence before timing. Use the same parameter sets, isolation, connection settings and result consumption strategy.
3. Warm up each variant; test representative warm-cache conditions. If cold-start evidence is necessary, use a separate controlled test instance and describe how the state was produced. Do not flush global caches on shared systems.
4. Randomize or alternate variant order. Run enough repetitions to characterize variability (e.g., at least 30 measured runs per combination for initial comparisons, more for tail latency). Report sample counts; a p99 from 30 samples is not robust.
5. Separate first compilation and reused execution measurements. Exercise small-first and large-first, empty, typical, high-percentile and maximum input. Repeat with realistic concurrent sessions.
6. Record operation-level wall time, server CPU, reads, writes where available, compile time, actual/estimated rows, memory grants, spills, tempdb allocation and deallocation deltas, peak space and throughput. Collect plans on representative runs; plan capture itself adds overhead.
7. Use a separate observer for wait/file-space sampling. Record errors, retries, rejected requests and resource limits, not just successful operations.
8. Evaluate full business operation cost and the effect on competing workloads; retain raw measurements and plan files. Set thresholds with the service owner before rollout.

| Experiment | Independent variables | Fixed contract |
|---|---|---|
| A | CTE vs derived vs single-pass rewrite | Same rows and aggregate |
| B | Repeated CTE vs #temp | Same source and all consumer operations |
| C | SELECT INTO vs CREATE/INSERT | Same final schema/indexes for timed comparison |
| D | @table vs #temp; compilation order | Same keys, data and consumer result |
| E | TVP direct vs copied vs bulk staging | Same input rows, validation and transport scope |
| F | #temp create/drop vs reuse | Same iterations, load and concurrency |
| G | Conventional vs memory-optimized variable | Same supported key/access contract, concurrency |

### 9.4 Measurement worksheet

Record actual results; the rows below are placeholders, not observed benchmark numbers.

| Variant | Input rows | Workers | Runs | p50 ms | p95 ms | CPU ms/op | Reads/op | Peak tempdb MiB | Spill | Correct? |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|---|
| CTE | 80,000 | 1 | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| #temp | 80,000 | 1 | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| @table | 80,000 | 1 | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| TVP direct | 1,000 | 4 | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| TVP staged | 1,000 | 4 | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD |

Illustrative acceptance criteria only: all correctness and security assertions pass; p95 latency meets the agreed SLO; no material throughput regression at peak concurrency; no unplanned growth during sustained normal load; peak tempdb and XTP usage remain within approved headroom; recoverable failures leave no duplicate business effects. Define numerical limits from actual workload and infrastructure budgets. If improvement is within measurement noise, prefer the simpler design. No benchmark result is claimed by this document.

## 10. Production readiness checklist

### Design and correctness

- [ ] Define intermediate relation grain, keys, types, nullability and currency/precision.
- [ ] Choose logical expression or storage based on scope, reuse and measured cost.
- [ ] Define tenant authorization and preserve tenant keys on mixed-tenant stages.
- [ ] Define isolation, cutoff, freshness and source-change semantics across phases.
- [ ] Define empty-input, duplicate, NULL and out-of-range behavior.
- [ ] Validate recursive cycle, depth and path semantics.
- [ ] Keep persistent checkpoints and outcomes outside temporary state.
- [ ] Define error handling and transaction ownership (Guide 06).

### Performance and capacity

- [ ] Test representative row counts, skew, widths and compile orders.
- [ ] Review actual plans and memory grant/spill evidence.
- [ ] Include creation, insert, index build, consumers, cleanup and transport in benchmarks.
- [ ] Validate minimal indexes and statistics strategy.
- [ ] Measure throughput and tail latency at representative concurrency.
- [ ] Confirm tempdb data/log capacity, balanced growth, disk headroom and alerts.
- [ ] Diagnose allocation, metadata, I/O, lock and version-store pressure separately.
- [ ] Validate XTP support, memory limits and operational dependencies if applicable.

### Security, deployment and recovery

- [ ] Verify least privilege for routines, TVP types, staging and monitoring.
- [ ] Avoid sensitive global temporary data; restrict diagnostic exposure.
- [ ] Verify encryption and retention policies for staging and telemetry.
- [ ] Deploy type definitions in dependency order; version breaking type changes (types cannot simply be altered in place).
- [ ] Rehearse compatible application/database deployment and rollback.
- [ ] Test worker disconnect, duplicate retry, deadlock, timeout and restart contracts.
- [ ] Establish cleanup, durable stage retention and reconciliation ownership.
- [ ] Document operational thresholds, dashboards and escalation paths.
- [ ] Obtain workload owner, DBA and security approval before production release.

## 11. Architecture Decision Record (ADR)

### ADR-008 — Workload-driven temporary data and materialization

**Status:** Proposed; requires workload evidence and engineering approval.

**Context:** A multi-tenant payment platform processes interactive account queries, structured payment ID batches and restartable settlement jobs. Intermediate relations range from a few keys to large skewed sets. Some current queries repeat expensive aggregation; others use table variables without validating cardinality behavior. Shared tempdb and memory capacity must support concurrent tenants.

**Decision:** Default to CTEs/derived tables for single-statement transformations. Use local temp tables for justified phase separation, reuse and statistics-sensitive joins. Use typed TVPs for structured API inputs; benchmark staging copies before adopting. Allow conventional table variables for bounded, tested worksets. Require a distinct ADR for memory-optimized types or instance-wide tempdb metadata changes. Use durable tenant-scoped staging, idempotency keys and checkpoints for restartable workflows. Prohibit sensitive global temporary tables as a default architecture.

**Alternatives considered:** Always inline (optimizer freedom but possible repeated work or unstable estimates); always materialize (explicit reuse but extra I/O and reduced cross-phase optimization); always use table variables (simple scope but no distribution statistics); memory-optimize everything (memory/capability costs); durable staging for all queries (unnecessary persistence and governance overhead).

**Consequences:** More explicit schema and lifetime decisions; additional workload tests and monitoring; possible temporary storage and compilation costs; improved predictability where materialization is supported by evidence. Tenant keys and durable restart contracts remain mandatory even when a local query is optimized. No universal size threshold is adopted.

**Validation and rollout:** Run Labs A–L as applicable, then workload-specific integration and concurrency tests. Require functional equivalence, agreed SLOs, capacity headroom and security review. Canary the selected procedure version, compare end-to-end metrics and retain a reviewed previous implementation. Roll back on correctness failure, sustained resource pressure or service-level regression. Instance-level changes require their own maintenance window and restart rollback plan.

**Owners:** Database engineering (design and plans), application engineering (API and restart contract), DBA/SRE (capacity and monitoring), security (tenant isolation), business owner (reconciliation and acceptance).

**Review triggers:** Significant row growth, new tenant distribution, compatibility upgrade, deployment of new TVP type, recurring spills or contention, changed batch schedule, failure recovery incidents.

### Reusable ADR template

```text
ADR ID / Title:
Status / Date / Owners:
Business operation, invariant and result grain:
Input distribution and concurrency:
Lifetime, visibility, authorization and restart needs:
Isolation and source cutoff contract:
Alternatives (logical / local / variable / TVP / durable):
Selected mechanism and why:
Schema, keys, statistics and indexes:
Expected compilation and plan reuse behavior:
Memory and tempdb budget:
Security and failure contract:
Benchmark evidence and acceptance thresholds:
Deployment, observability and rollback:
Consequences, residual risks, review triggers:
Approvals:
```

## 12. Official Microsoft references

The primary documentation below supports the baseline semantics. Microsoft Learn pages can default to newer versions; select SQL Server 2022 (16.x) where applicable. Use version-specific guidance for newer capabilities. Examples and scenario decisions in this guide are original teaching material, not copied Microsoft samples.

1. [WITH common_table_expression (Transact-SQL)](https://learn.microsoft.com/en-us/sql/t-sql/queries/with-common-table-expression-transact-sql?view=sql-server-ver16) — logical scope, recursion restrictions, non-materialization.
2. [Recursive queries using common table expressions](https://learn.microsoft.com/en-us/sql/t-sql/queries/recursive-common-table-expression-transact-sql) — anchor and recursive members, termination.
3. [CREATE TABLE (Transact-SQL)](https://learn.microsoft.com/en-us/sql/t-sql/statements/create-table-transact-sql?view=sql-server-ver16) — temporary table syntax, lifetime and constraints.
4. [table (Transact-SQL)](https://learn.microsoft.com/en-us/sql/t-sql/data-types/table-transact-sql?view=sql-server-ver16) — table variables, limitations, rollback and statistics.
5. [Use table-valued parameters (Database Engine)](https://learn.microsoft.com/en-us/sql/relational-databases/tables/use-table-valued-parameters-database-engine?view=sql-server-ver16) — typed transport, permissions, READONLY and statistics limitations.
6. [CREATE TYPE (Transact-SQL)](https://learn.microsoft.com/en-us/sql/t-sql/statements/create-type-transact-sql?view=sql-server-ver16) — user-defined table types and indexes.
7. [SELECT INTO clause (Transact-SQL)](https://learn.microsoft.com/en-us/sql/t-sql/queries/select-into-clause-transact-sql?view=sql-server-ver16) — inferred schema, logging and atomicity considerations.
8. [Intelligent query processing details](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing-details?view=sql-server-ver16) — TVDC eligibility and limitations.
9. [Query processing architecture guide](https://learn.microsoft.com/en-us/sql/relational-databases/query-processing-architecture-guide?view=sql-server-ver16) — compilation, optimization and execution.
10. [tempdb database](https://learn.microsoft.com/en-us/sql/relational-databases/databases/tempdb-database?view=sql-server-ver16) — architecture, capacity, file configuration and memory-optimized metadata.
11. [Recommendations to reduce allocation contention in tempdb](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/recommendations-reduce-allocation-contention) — allocation wait diagnosis and remediation.
12. [Faster temp table and table variable by using memory optimization](https://learn.microsoft.com/en-us/sql/relational-databases/in-memory-oltp/faster-temp-table-and-table-variable-by-using-memory-optimization?view=sql-server-ver16) — memory-optimized variables and filegroup prerequisites.
13. [Estimate memory requirements for memory-optimized tables](https://learn.microsoft.com/en-us/sql/relational-databases/in-memory-oltp/estimate-memory-requirements-for-memory-optimized-tables?view=sql-server-ver16) — memory sizing.
14. [sys.dm_db_task_space_usage](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-db-task-space-usage-transact-sql) — active task allocation counters.
15. [sys.dm_db_session_space_usage](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-db-session-space-usage-transact-sql) — completed task/session counters.
16. [sys.dm_db_file_space_usage](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-db-file-space-usage-transact-sql) — data-file usage by category.
17. [Display an actual execution plan](https://learn.microsoft.com/en-us/sql/relational-databases/performance/display-an-actual-execution-plan) — actual execution plan capture.
18. [SET STATISTICS IO](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-statistics-io-transact-sql) — read metrics.
19. [SET STATISTICS TIME](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-statistics-time-transact-sql) — compilation and execution timing.
20. [Transparent data encryption](https://learn.microsoft.com/en-us/sql/relational-databases/security/encryption/transparent-data-encryption) — storage and tempdb encryption behavior.
21. [Monitor performance by using the Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store) — query history and regressions.

**Companion handbook guides:** 02 (indexing), 03 (query optimization), 04 (isolation and concurrency), 05 (data modeling), 06 (error handling), 07 (security).

**Validation status:** SQL Server 2022/compatibility 160 selected to match the handbook. T-SQL examples are statically prepared; no live SQL Server instance was available for execution. Expected results are predictions based on deterministic data, not observed measurements. Mermaid diagrams are conceptual and have not been render-tested. The optional memory-optimized provisioning example requires a DBA-approved path and environment. The settlement and tenant examples illustrate engineering patterns, not complete production banking, authorization or compliance implementations.
