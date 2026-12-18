---
status: learning
tags: [databases, query-profiler, optimizer-and-cardinality]
updated: 2026-12
---

# **Lesson 10 — Plan Caching, Parameter Sensitivity, Parameter Sniffing & Adaptive Query Processing**

Phase 3 — Query Optimizer & Cardinality Estimation Mastery

In Lesson 08, we studied how the optimizer estimates cardinality using statistics, histograms, density, NDV and data distributions.

In Lesson 09, we studied how the optimizer uses that information to explore alternative execution strategies, calculate costs, reorder joins and select a physical execution plan.

Now we will investigate what happens **after an execution plan has been compiled**.

Consider the following production incident:

```
09:00 — Query execution time: 12 ms
09:15 — Query execution time: 15 ms
09:30 — Query execution time: 11 ms

09:45 — Execution plan recompiles

09:46 — Query execution time: 28 seconds
09:47 — Query execution time: 31 seconds
09:48 — Query execution time: 26 seconds
```

The SQL statement has not changed. The indexes have not changed. The hardware has not changed.

Yet the query is suddenly thousands of times slower.

Possible explanations include:

- A different parameter value was used during compilation.
- A previously efficient cached plan was replaced.
- A generalized execution plan was selected.
- The memory grant no longer matches the actual workload.
- A different cardinality estimation model or feedback mechanism influenced optimization.
- The optimizer selected an inappropriate join algorithm or degree of parallelism.
- A plan regression occurred following statistics, schema or configuration changes.

This lesson will teach you how to diagnose these problems and understand the internal mechanisms designed to prevent them.

## **Lesson roadmap**

| Section | Topic                                                 |
| ------- | ----------------------------------------------------- |
| 01      | Compilation and execution lifecycle                   |
| 02      | Plan caching architecture                             |
| 03      | Plan cache keys and query identity                    |
| 04      | Ad hoc, prepared and stored procedure plans           |
| 05      | Parameterization                                      |
| 06      | Parameter sensitivity and data skew                   |
| 07      | SQL Server parameter sniffing internals               |
| 08      | Parameter-sniffing execution-plan analysis            |
| 09      | Compilation, recompilation and invalidation           |
| 10      | RECOMPILE, OPTIMIZE FOR and mitigation strategies     |
| 11      | Parameter Sensitive Plan optimization — PSP           |
| 12      | Optional Parameter Plan Optimization — OPPO           |
| 13      | PostgreSQL prepared statements                        |
| 14      | PostgreSQL custom versus generic plans                |
| 15      | MySQL prepared statements and automatic repreparation |
| 16      | Cross-engine plan reuse comparison                    |
| 17      | Intelligent Query Processing architecture             |
| 18      | Adaptive Join                                         |
| 19      | Memory Grant Feedback                                 |
| 20      | Cardinality Estimation Feedback                       |
| 21      | Degree of Parallelism Feedback                        |
| 22      | Interleaved execution and deferred compilation        |
| 23      | SQL Server Query Store                                |
| 24      | Plan regression detection and plan forcing            |
| 25      | Cache pollution and compilation storms                |
| 26      | Complete before-and-after investigations              |
| 27      | Six-table anchor-query optimization                   |
| 28      | Practical laboratories                                |
| 29      | Production troubleshooting framework                  |
| 30      | Reference cheat sheet                                 |

Our reference platforms are SQL Server 2022/2025, PostgreSQL 18 and MySQL 8.4 InnoDB. We will distinguish features that require particular versions, database compatibility levels and configuration settings.

As in previous lessons, execution-plan excerpts and performance calculations are illustrative unless explicitly identified as measured results.

# **1. Compilation and execution lifecycle**

## **1.1 From SQL text to reusable execution strategy**

Consider:

```
SELECT
    order_id,
    user_id,
    total_amount,
    created_at
FROM orders
WHERE user_id = 1001;
```

Before the execution engine can retrieve records, the database generally needs to perform some combination of:

| Stage                  | Responsibility                                       |
| ---------------------- | ---------------------------------------------------- |
| Parsing                | Validate syntax and construct a query representation |
| Binding                | Resolve tables, columns, data types and names        |
| Transformation         | Simplify and rewrite eligible expressions            |
| Cardinality estimation | Predict qualifying and intermediate records          |
| Optimization           | Compare alternative physical strategies              |
| Plan construction      | Produce executable operations                        |
| Execution              | Process actual records                               |
| Reuse or feedback      | Retain eligible information for future executions    |

Repeatedly performing all optimization work for an identical statement can be expensive.

Plan reuse attempts to avoid unnecessary compilation work.

## **1.2 Compilation lifecycle diagram**

Generalized lifecycle. SQL Server, PostgreSQL and MySQL differ substantially in which information is cached and when physical optimization occurs.

## **1.3 Compilation versus execution cost**

Suppose a query requires:

```
Compilation CPU time:  8 ms
Execution CPU time:    2 ms
Executions per second: 1,000
```

Without plan reuse:

\\[ 1000(8+2)=10,000\text{ CPU-ms/s} \\]

That is ten CPU-seconds per second, equivalent to approximately ten fully utilized logical CPUs under this simplified model.

With a 99% effective plan-reuse rate:

```
Compilations per second: 10
Executions per second:   1,000
```

\\[ 10(8)+1000(2)=2080\text{ CPU-ms/s} \\]

Approximately 2.08 CPU-equivalents.

The modeled reduction in CPU demand is:

\\[ 1-\frac{2080}{10000}=79.2\\% \\]

Plan reuse can therefore be essential for high-throughput OLTP systems.

## **1.4 Interactive compilation-cost simulator**

### **Plan reuse and CPU capacity calculator**

Executions per second

**1,000**

Compilation CPU per request

**8 ms**

Execution CPU per request

**2 ms**

Effective plan reuse rate

**99%**

Without reuse

**10.00 CPUs**

With reuse

**2.08 CPUs**

Compilations per second

# **10**

Modeled CPU savings

# **79.2%**

CPU-capacity model assuming constant per-call costs. Does not account for concurrency contention, cache synchronization or differences in execution-plan quality.

## **1.5 The fundamental plan-reuse trade-off**

Reusing a plan avoids compilation overhead.

However, compiling a new plan can allow the optimizer to specialize it for the current parameter values.

| Reuse-oriented strategy             | Specialization-oriented strategy          |
| ----------------------------------- | ----------------------------------------- |
| Lower compilation overhead          | Higher compilation overhead               |
| More predictable plan identity      | Potentially different plans per execution |
| Efficient for homogeneous workloads | Useful for heterogeneous workloads        |
| Potential parameter sensitivity     | Better value-specific estimates           |
| Lower optimization frequency        | Increased optimizer CPU demand            |

The ideal solution is not always maximum reuse or maximum specialization.

It is an appropriate balance between compilation cost and execution quality.

# **2. SQL Server plan cache architecture**

SQL Server provides the most extensive shared compiled-plan cache architecture among the three database engines covered in this lesson.

Understanding this architecture is essential when investigating parameter sniffing, cache pollution, recompilation and plan regressions.

## **2.1 Compiled plan versus execution context**

A compiled execution plan describes how a query should execute.

An execution context contains information associated with an individual execution.

Suppose three application sessions execute:

```
EXEC dbo.GetUserOrders @user_id = 1001;
EXEC dbo.GetUserOrders @user_id = 2002;
EXEC dbo.GetUserOrders @user_id = 3003;
```

They may reuse the same compiled plan while processing different parameter values and maintaining separate execution state.

The shared compiled plan does not contain the actual result set for each user. It contains the execution strategy.

SQL Server maintains execution-specific information separately from shared compiled plans.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **2.2 Important cache stores**

SQL Server organizes different types of cached information into cache stores and other memory structures.

| Cache store      | General purpose                                       |
| ---------------- | ----------------------------------------------------- |
| CACHESTORE_SQLCP | Ad hoc and prepared SQL plans                         |
| CACHESTORE_OBJCP | Object-related plans, such as stored procedures       |
| CACHESTORE_PHDR  | Bound/algebrized representations and related metadata |

The complete SQL Server memory architecture contains many additional cache stores, memory clerks and execution-memory structures.

Inspect applicable cache counters:

```
SELECT
    name,
    type,
    pages_kb,
    entries_count,
    entries_in_use_count
FROM sys.dm_os_memory_cache_counters
WHERE type IN (
    'CACHESTORE_SQLCP',
    'CACHESTORE_OBJCP',
    'CACHESTORE_PHDR'
)
ORDER BY pages_kb DESC;
```

Illustrative output:

| Cache store | Memory   | Entries |
| ----------- | -------- | ------- |
| SQLCP       | 1,024 MB | 25,000  |
| OBJCP       | 256 MB   | 1,800   |
| PHDR        | 64 MB    | 900     |

A large SQLCP cache may be legitimate. The important question is whether the cached objects provide useful reuse.

## **2.3 Plan cache versus data cache**

This distinction is critical.

**Plan cache**

Stores compiled execution strategies and related metadata.

Examples: join order, physical operators, estimated costs.

**Buffer pool**

Retains database pages in memory.

Examples: table pages and index pages.

A query can experience:

| Plan cache state | Data cache state | Consequence                                         |
| ---------------- | ---------------- | --------------------------------------------------- |
| Hit              | Hit              | Reuse strategy and cached pages                     |
| Hit              | Miss             | Reuse strategy but perform physical reads           |
| Miss             | Hit              | Compile plan, then read cached pages                |
| Miss             | Miss             | Compile plan and potentially perform physical reads |

This is why the second execution of a query may become faster for more than one reason.

It may benefit from plan reuse, warmed data pages, memory feedback or different resource contention.

Do not automatically attribute every warm-run improvement to plan caching.

## **2.4 Inspect cached plans**

```
SELECT TOP (100)
    cp.plan_handle,
    cp.cacheobjtype,
    cp.objtype,
    cp.usecounts,
    cp.refcounts,

    CAST(
        cp.size_in_bytes / 1024.0
        AS DECIMAL(18,2)
    ) AS plan_size_kb,

    st.dbid,
    st.objectid,
    st.text AS batch_text

FROM sys.dm_exec_cached_plans cp

CROSS APPLY
    sys.dm_exec_sql_text(cp.plan_handle) st

ORDER BY cp.size_in_bytes DESC;
```

Important fields:

| Field         | Interpretation                                         |
| ------------- | ------------------------------------------------------ |
| plan_handle   | Identifier for the cached plan                         |
| cacheobjtype  | Kind of cached representation                          |
| objtype       | Adhoc, Prepared, Proc and other object classifications |
| usecounts     | Cache lookup/use counter, with documented caveats      |
| refcounts     | References to the cached object                        |
| size_in_bytes | Cache object memory size                               |

`usecounts` should not be treated as an exact statement-execution counter in every circumstance.

Use the appropriate statement-level runtime statistics when analyzing execution frequency.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **2.5 Inspect cache utilization by object type**

```
SELECT
    objtype,
    cacheobjtype,

    COUNT_BIG(*) AS cached_objects,

    SUM(
        CAST(size_in_bytes AS BIGINT)
    ) / 1048576.0 AS total_size_mb,

    SUM(CASE
        WHEN usecounts = 1
        THEN 1 ELSE 0
    END) AS single_use_objects,

    SUM(CASE
        WHEN usecounts = 1
        THEN CAST(size_in_bytes AS BIGINT)
        ELSE 0
    END) / 1048576.0 AS single_use_mb

FROM sys.dm_exec_cached_plans

GROUP BY
    objtype,
    cacheobjtype

ORDER BY total_size_mb DESC;
```

Illustrative result:

| Object type | Cached objects | Total memory | Single-use memory |
| ----------- | -------------- | ------------ | ----------------- |
| Adhoc       | 30,000         | 1,500 MB     | 1,350 MB          |
| Prepared    | 2,000          | 220 MB       | 20 MB             |
| Proc        | 500            | 100 MB       | 5 MB              |

The ad hoc cache deserves investigation because much of its memory is associated with objects that have only one recorded use.

However, a single-use plan is not necessarily useless. It might be reused later or represent an infrequent but expensive-to-compile statement.

# **3. Plan cache keys and query identity**

## **3.1 Why apparently identical queries may have different cached plans**

Consider:

```
SELECT * FROM dbo.orders WHERE user_id = 1001;
```

And:

```
SELECT * FROM dbo.orders WHERE user_id = 2002;
```

These statements have the same general query shape, but different literal text.

Depending on parameterization and compilation context, SQL Server may store separate ad hoc entries, use a common prepared representation or employ other reuse mechanisms.

Even identical SQL text can acquire different cached plans when relevant session or database settings differ.

## **3.2 Cache identity is more than SQL text**

Conceptually:

```
Statement or batch identity
          +
Database and object context
          +
Parameter metadata
          +
Relevant SET options
          +
Other compilation-context attributes
          =
Applicable cache identity
```

This is not a literal formula for the SQL Server internal cache key.

It illustrates why comparing SQL text alone is insufficient.

## **3.3 Important identifiers**

| Identifier          | Purpose                                                       |
| ------------------- | ------------------------------------------------------------- |
| sql_handle          | Identifies SQL text or batch-related representation           |
| plan_handle         | Identifies a cached compiled plan                             |
| query_hash          | Helps group statements with similar normalized logical shape  |
| query_plan_hash     | Helps group similar physical execution-plan shapes            |
| plan_generation_num | Helps distinguish successive plan generations for a statement |

Query hashes and plan hashes are useful investigative grouping values.

They are not guaranteed globally unique identifiers for all possible SQL expressions or complete plans.

## **3.4 Inspect cache-key attributes**

```
SELECT
    cp.plan_handle,
    cp.objtype,
    pa.attribute,
    pa.value,
    pa.is_cache_key

FROM sys.dm_exec_cached_plans cp

CROSS APPLY
    sys.dm_exec_plan_attributes(
        cp.plan_handle
    ) pa

WHERE pa.is_cache_key = 1

ORDER BY
    cp.plan_handle,
    pa.attribute;
```

For targeted troubleshooting, restrict the query to a known `plan_handle`.

Relevant attributes can include:

```
dbid
objectid
set_options
language_id
date_format
date_first
user_id
```

The applicable attributes depend on the cached object.

SQL Server exposes these attributes and indicates which participate in cache lookup through `sys.dm_exec_plan_attributes`.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **3.5 The application-versus-SSMS problem**

A common production investigation begins with:

```
Application execution: 30 seconds
SSMS execution:         20 milliseconds
```

Possible causes:

| Cause                        | Investigation                                  |
| ---------------------------- | ---------------------------------------------- |
| Different SET options        | Compare plan attributes                        |
| Different parameter metadata | Inspect data types, lengths and values         |
| Different cached plans       | Compare plan handles and plan hashes           |
| Parameter sensitivity        | Compare compiled/runtime values                |
| Blocking                     | Inspect waits and blockers                     |
| Different database context   | Confirm database and schema                    |
| Client consumption           | Investigate result retrieval and network waits |

One frequently encountered difference involves `ARITHABORT` or other relevant session settings.

Inspect the current session:

```
DBCC USEROPTIONS;
```

Inspect a targeted application session:

```
SELECT
    session_id,
    program_name,
    host_name,
    database_id,
    language,
    date_format,
    date_first,
    arithabort,
    ansi_nulls,
    ansi_warnings,
    quoted_identifier
FROM sys.dm_exec_sessions
WHERE session_id = 57;
```

Replace `57` with the actual session ID.

Do not change an application setting solely because a different setting produces a faster SSMS plan. The difference may merely expose another cached-plan instance.

## **3.6 Multiple plans for a similar query shape**

```
SELECT TOP (50)
    query_hash,

    COUNT(DISTINCT plan_handle)
        AS cached_plan_handles,

    COUNT(DISTINCT query_plan_hash)
        AS distinct_plan_hashes,

    SUM(execution_count)
        AS executions,

    SUM(total_worker_time)
        AS total_cpu_us

FROM sys.dm_exec_query_stats

GROUP BY query_hash

HAVING COUNT(DISTINCT plan_handle) > 1

ORDER BY total_cpu_us DESC;
```

Multiple plans can indicate:

- Different cache-key attributes.
- Different literal statements.
- Parameter-sensitive plan variants.
- Separate compilation contexts.
- Legitimate differences in physical plans.

Multiple plans are not automatically evidence of a problem.

# **4. Ad hoc, prepared and stored procedure plans**

## **4.1 Ad hoc SQL**

```
SELECT *
FROM dbo.orders
WHERE user_id = 1001;
```

An application that constructs a different literal query for every user can generate enormous numbers of distinct statements.

```
SELECT ... WHERE user_id = 1001
SELECT ... WHERE user_id = 1002
SELECT ... WHERE user_id = 1003
...
```

Unless parameterization or another reuse mechanism applies, these can consume compilation CPU and plan-cache memory.

## **4.2 Explicit parameterization with sp_executesql**

```
DECLARE @sql NVARCHAR(MAX) =
    N'SELECT order_id, total_amount
      FROM dbo.orders
      WHERE user_id = @uid;';

EXEC sys.sp_executesql
    @sql,
    N'@uid BIGINT',
    @uid = 1001;
```

Execute the same statement shape with another value:

```
EXEC sys.sp_executesql
    @sql,
    N'@uid BIGINT',
    @uid = 2002;
```

Because the SQL text and parameter declaration remain stable, eligible plan reuse becomes possible.

This also avoids incorporating an ordinary user ID directly into executable SQL text.

## **4.3 Stored procedure**

```
CREATE OR ALTER PROCEDURE dbo.GetUserOrders
    @user_id BIGINT
AS
BEGIN
    SET NOCOUNT ON;

    SELECT
        order_id,
        total_amount
    FROM dbo.orders
    WHERE user_id = @user_id;
END;
```

Execute:

```
EXEC dbo.GetUserOrders @user_id = 1001;

EXEC dbo.GetUserOrders @user_id = 2002;
```

Stored procedures provide a stable database object and a convenient parameterized execution interface.

However, stored procedures are not inherently immune to parameter sensitivity.

A reusable stored procedure plan can be excellent for one parameter and inappropriate for another.

## **4.4 Comparison**

| Characteristic             | Literal ad hoc              | sp_executesql                  | Stored procedure               |
| -------------------------- | --------------------------- | ------------------------------ | ------------------------------ |
| Stable statement shape     | Depends on application      | Yes, if text is stable         | Normally                       |
| Reuse opportunity          | Depends on parameterization | Strong                         | Strong                         |
| Value-specific compilation | Possible                    | Possible                       | Possible                       |
| Parameter sensitivity      | Possible                    | Possible                       | Possible                       |
| Database object required   | No                          | No                             | Yes                            |
| Injection resistance       | Depends on construction     | Safe for properly bound values | Safe for properly bound values |

Using a stored procedure or prepared statement does not make unsafe dynamic SQL construction secure. Dynamic identifiers and syntax fragments require separate validation and safe construction.

# **5. Parameterization — deep dive**

Parameterization separates the statement's structure from its runtime values.

## **5.1 Literal-specific statements**

```
SELECT *
FROM orders
WHERE user_id = 1001;

SELECT *
FROM orders
WHERE user_id = 999999;
```

The statement text differs.

A value-specific optimization may use the exact statistical frequency for each user.

## **5.2 Parameterized statement**

```
SELECT *
FROM orders
WHERE user_id = :user_id;
```

The syntax of the parameter placeholder depends on the engine and application driver.

The logical query shape remains constant.

## **5.3 Parameterization modes in SQL Server**

| Mode                      | General behavior                                        |
| ------------------------- | ------------------------------------------------------- |
| Simple parameterization   | Automatically parameterizes eligible simpler statements |
| Forced parameterization   | Broadens eligible automatic parameterization            |
| Explicit parameterization | Application or procedure declares parameters            |

Inspect database configuration:

```
SELECT
    name,
    is_parameterization_forced
FROM sys.databases
WHERE database_id = DB_ID();
```

A database-level configuration change:

```
ALTER DATABASE YourLabDatabase
SET PARAMETERIZATION FORCED;
```

This is a workload-wide decision, not a routine fix for one statement.

Some statement types and query constructs remain ineligible for automatic parameterization.

Restore the original setting after controlled laboratory experiments.

## **5.4 Parameter metadata matters**

These two declarations are not necessarily equivalent for cache reuse or optimization:

```
N'@user_id INT'
```

```
N'@user_id BIGINT'
```

Similarly:

```
N'@email NVARCHAR(20)'
```

and:

```
N'@email NVARCHAR(4000)'
```

can affect compilation context and type conversion.

Parameter metadata should match the application's intended data domain and corresponding database column type.

## **5.5 Dynamic query shapes versus dynamic literal values**

Consider an optional-filter search form.

Poor construction:

```
-- Do not build SQL by concatenating untrusted values.
SELECT ...
WHERE user_id = 1001
  AND status = 'completed';
```

A better dynamic strategy can construct different approved predicate shapes while binding all values.

```
DECLARE @sql NVARCHAR(MAX) =
    N'SELECT order_id, total_amount
      FROM dbo.orders
      WHERE 1 = 1';

DECLARE @uid BIGINT = 1001;
DECLARE @status VARCHAR(20) = 'completed';

IF @uid IS NOT NULL
    SET @sql += N' AND user_id = @uid';

IF @status IS NOT NULL
    SET @sql += N' AND status = @status';

EXEC sys.sp_executesql
    @sql,
    N'@uid BIGINT, @status VARCHAR(20)',
    @uid = @uid,
    @status = @status;
```

Here the trusted SQL fragments determine the query shape.

The parameter values remain bound data.

This can create a small collection of reusable plans for different combinations of search predicates rather than a separate plan for every possible value.

However, with \\(n\\) independent optional predicates, the theoretical number of shapes can be:

\\[ 2^n \\]

For ten optional predicates:

\\[ 2^{10}=1024 \\]

Specialization should therefore be designed with both execution efficiency and plan-cache growth in mind.

# **6. Parameter sensitivity and data skew**

Parameter sensitivity means that different parameter values can produce substantially different execution workloads for the same SQL statement.

It is a property of the data and query, not necessarily a database defect.

## **6.1 The hot-customer problem**

Consider our established e-commerce database with 50 million orders.

```
SELECT
    order_id,
    created_at,
    total_amount
FROM orders
WHERE user_id = :user_id;
```

Suppose the distribution is:

| Customer                           | Matching orders |
| ---------------------------------- | --------------- |
| 1001 — Ordinary customer           | 10              |
| 2002 — Frequent customer           | 1,000           |
| 3003 — Business customer           | 100,000         |
| 999999 — Large enterprise customer | 2,000,000       |

### **Parameter values and execution cardinality**

Ordinary customer

**10**

Frequent customer

**1,000**

Business customer

**100,000**

Large enterprise customer

**2,000,000**

Logarithmic cardinality scale. The largest customer produces 200,000 times as many orders as the ordinary customer.

The ideal physical strategy may differ dramatically.

## **6.2 Small parameter value**

For ten matching orders:

```
Index Seek
    |
Key Lookup
    |
10 result rows
```

This can be an excellent strategy.

The index quickly locates the matching keys, and only ten base-row lookups are needed.

## **6.3 Large parameter value**

For two million matching orders:

```
Index Seek
    |
2,000,000 Key Lookups
    |
2,000,000 result rows
```

The same physical strategy can become extremely expensive.

A broad scan, covering index, different join algorithm or parallel strategy may be more economical.

## **6.4 Parameter sensitivity does not require stale statistics**

Suppose the statistics are perfectly accurate.

They correctly identify:

```
user_id = 1001:
    10 rows

user_id = 999999:
    2,000,000 rows
```

The optimizer may still reuse a physical plan compiled for the ordinary customer when executing the large enterprise customer.

The problem is not necessarily missing statistical information.

It is the relationship between the information used during compilation and the value supplied during execution.

## **6.5 Parameter sensitivity versus parameter sniffing**

| Concept                             | Meaning                                                           |
| ----------------------------------- | ----------------------------------------------------------------- |
| Parameter sensitivity               | Different parameter values require materially different workloads |
| Parameter sniffing                  | SQL Server uses applicable parameter values during compilation    |
| Parameter-sensitive plan regression | A reused plan is inappropriate for a subsequent value             |
| Generic-plan mismatch               | A value-independent plan performs poorly for a particular value   |

Parameter sniffing is usually beneficial.

It allows SQL Server to optimize a parameterized statement using relevant value-specific information.

Problems arise when a plan specialized for one distribution is reused for a materially different distribution.

# **7. SQL Server parameter sniffing internals**

## **7.1 First compilation scenario**

Consider:

```
CREATE OR ALTER PROCEDURE dbo.GetCustomerRevenue
    @user_id BIGINT
AS
BEGIN
    SELECT
        SUM(total_amount) AS revenue
    FROM dbo.orders
    WHERE user_id = @user_id;
END;
```

First execution:

```
EXEC dbo.GetCustomerRevenue
    @user_id = 1001;
```

Suppose:

```
Actual matching orders: 10
Estimated matching orders: 10
```

The optimizer chooses a narrow index-access strategy.

That plan becomes reusable.

Second execution:

```
EXEC dbo.GetCustomerRevenue
    @user_id = 999999;
```

The execution engine applies the new runtime value.

But the cached physical plan may still reflect the original ten-row assumption.

## **7.2 Internal diagram**

This describes a traditional single-plan reuse scenario. Eligible modern SQL Server statements may instead benefit from PSP optimization.

## **7.3 Reverse compilation order**

Now suppose the enterprise customer triggers compilation first.

```
EXEC dbo.GetCustomerRevenue
    @user_id = 999999;
```

The optimizer could choose a scan-based or parallel plan suitable for a large result.

The next ordinary-customer execution may reuse that plan.

```
EXEC dbo.GetCustomerRevenue
    @user_id = 1001;
```

A query that could have performed ten targeted lookups may instead process a large portion of the table.

Parameter-sensitive regressions can therefore occur in both directions.

## **7.4 The first execution is not always the first procedure call**

A new compilation can occur after:

- Plan invalidation.
- Cache eviction.
- Applicable schema or statistics changes.
- Explicit recompilation.
- A different cache-key context.
- Server restart or failover.
- Compilation of a previously unexecuted statement in an applicable context.

The term "first parameter" should be understood as the parameter available during the relevant compilation, not necessarily the first invocation in the application's lifetime.

# **8. Reading a parameter-sensitive execution plan**

## **8.1 Inspect actual-plan parameters**

Use SSMS actual execution plans or:

```
SET STATISTICS XML ON;
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

EXEC dbo.GetCustomerRevenue
    @user_id = 999999;

SET STATISTICS TIME OFF;
SET STATISTICS IO OFF;
SET STATISTICS XML OFF;
```

Inspect the statement's parameter information.

Illustrative Showplan XML:

```
<ParameterList>
    <ColumnReference
        Column="@user_id"
        ParameterDataType="bigint"
        ParameterCompiledValue="(1001)"
        ParameterRuntimeValue="(999999)" />
</ParameterList>
```

This is powerful evidence.

```
Compiled value: 1001
Runtime value:  999999
```

These fields are not available in every plan or compilation context. A cached estimated plan does not normally provide the current execution's runtime parameter values.

## **8.2 Before — ordinary-customer plan reused for enterprise customer**

```
Stream Aggregate
  Actual Rows: 1

  └─ Nested Loops
       Estimated Rows: 10
       Actual Rows: 2000000

       ├─ Index Seek: IX_orders_user_id
       │    Estimated Rows: 10
       │    Actual Rows: 2000000
       │
       └─ Key Lookup: orders
            Actual Executions: 2000000
```

The query returns a single aggregate row.

But it may perform two million base-row lookups.

That is why final-result cardinality tells you almost nothing about the workload of this query.

## **8.3 Calculate the estimation error**

\\[ Q=\frac{2,000,000}{10}=200,000 \\]

The plan contains a 200,000-fold estimate mismatch at the relevant orders access.

If each lookup has a modeled average cost of 0.015 ms:

\\[ 2,000,000\times0.015 =30,000\text{ ms} \\]

Approximately 30 seconds of modeled lookup work.

This is not necessarily 30 seconds of wall-clock time because caching, pipelining, concurrency and other physical factors affect execution.

## **8.4 After — value-specific plan**

An illustrative recompilation for the enterprise customer:

```
Stream Aggregate
  Actual Rows: 1

  └─ Clustered Index Scan
       Predicate:
           user_id = 999999

       Estimated Rows: 1990000
       Actual Rows: 2000000
```

Depending on indexes and costs, an alternative could also be a covering-index range scan rather than a clustered scan.

| Metric                    | Reused small plan | Specialized large plan           |
| ------------------------- | ----------------- | -------------------------------- |
| Estimated matching rows   | 10                | 1,990,000                        |
| Actual matching rows      | 2M                | 2M                               |
| Q-error                   | 200,000×          | 1.005×                           |
| Repeated base-row lookups | 2M                | Not required by illustrated scan |
| Illustrative elapsed      | 30 s              | 2.5 s                            |

## **8.5 Parameter sensitivity simulator**

### **Cached plan specialization versus runtime workload**

Cached strategy

Small-value plan — indexed lookups

Large-value plan — broad scan

Actual qualifying rows

**2,000,000**

10 rows1K100K2M

Indexed lookup strategy

**30,000.2 ms**

Broad scan strategy

**2,500 ms**

Reused plan modeled cost

# **30,000.2 ms**

Best of these two strategies

# **2,500 ms**

Reused-plan penalty

# **12×**

Simplified fixed-scan-cost model with logarithmic bars. The comparison excludes compilation cost and does not predict a specific engine's actual plan.

Select the large-value cached strategy and then choose ten actual rows.

Observe the opposite kind of parameter-sensitive regression.

## **8.6 Find queries with large runtime variation**

```
SELECT TOP (50)
    qs.query_hash,
    qs.query_plan_hash,
    qs.execution_count,

    qs.min_elapsed_time / 1000.0
        AS min_elapsed_ms,

    qs.max_elapsed_time / 1000.0
        AS max_elapsed_ms,

    qs.total_elapsed_time
        / NULLIF(qs.execution_count, 0)
        / 1000.0 AS avg_elapsed_ms,

    qs.min_worker_time / 1000.0
        AS min_cpu_ms,

    qs.max_worker_time / 1000.0
        AS max_cpu_ms,

    CAST(qs.max_elapsed_time AS FLOAT)
        / NULLIF(qs.min_elapsed_time, 0)
        AS elapsed_variation,

    st.text

FROM sys.dm_exec_query_stats qs

CROSS APPLY
    sys.dm_exec_sql_text(qs.sql_handle) st

WHERE qs.execution_count >= 10

ORDER BY elapsed_variation DESC;
```

The time fields used here are reported in microseconds.

Large elapsed variation is a useful investigation signal.

It does not prove parameter sniffing because blocking, I/O, cache state, result size and resource contention can produce similar variation.

# **9. Compilation, recompilation, invalidation and eviction**

These terms describe different events.

## **9.1 Definitions**

| Term                | Meaning                                                          |
| ------------------- | ---------------------------------------------------------------- |
| Initial compilation | Construct a plan when a suitable reusable plan is unavailable    |
| Recompilation       | Compile a replacement plan for an applicable statement or object |
| Invalidation        | Mark an existing plan as unsuitable for future reuse             |
| Eviction            | Remove a cached representation from memory                       |
| Cache miss          | No applicable reusable plan found                                |
| Execution failure   | The statement fails while being prepared or executed             |

A plan can be invalidated without immediately being recompiled.

The next applicable execution may trigger compilation.

Similarly, memory-pressure eviction does not necessarily imply a schema or statistics problem.

## **9.2 Common causes of new compilation**

| Event                                  | Potential effect                           |
| -------------------------------------- | ------------------------------------------ |
| Table or index definition changes      | Invalidate affected plans                  |
| Relevant statistics updates            | Trigger applicable statement recompilation |
| Procedure alteration                   | Replace affected compiled representations  |
| Explicit RECOMPILE                     | Request new compilation                    |
| Temporary-table changes                | Trigger applicable recompilation           |
| Relevant SET-option differences        | Different cache context                    |
| Memory pressure                        | Evict cached entries                       |
| Server restart                         | Lose in-memory plans                       |
| Configuration or compatibility changes | Affect optimization and reuse              |

The exact invalidation scope and recompilation behavior vary.

A statistics update does not necessarily mean every statement on the server must recompile.

## **9.3 Statement-level versus procedure-level recompilation**

A procedure may contain many SQL statements.

```
CREATE OR ALTER PROCEDURE dbo.ProcessCustomer
    @user_id BIGINT
AS
BEGIN
    SELECT email
    FROM dbo.users
    WHERE user_id = @user_id;

    SELECT SUM(total_amount)
    FROM dbo.orders
    WHERE user_id = @user_id
    OPTION (RECOMPILE);
END;
```

Only the second statement explicitly requests statement-level recompilation.

This can be preferable to recompiling the entire procedure when only one statement is highly parameter-sensitive.

## **9.4 Inspect plan generations**

```
SELECT TOP (50)
    qs.plan_handle,
    qs.query_hash,
    qs.plan_generation_num,
    qs.creation_time,
    qs.last_execution_time,
    qs.execution_count,
    st.text

FROM sys.dm_exec_query_stats qs

CROSS APPLY
    sys.dm_exec_sql_text(qs.sql_handle) st

ORDER BY
    qs.plan_generation_num DESC,
    qs.creation_time DESC;
```

This information only describes currently available cached statistics.

When a plan is evicted, corresponding DMV evidence may disappear.

For historical plan changes, Query Store is more appropriate.

## **9.5 Extended Events for recompilation**

First inspect whether the desired event is available:

```
SELECT
    name,
    description
FROM sys.dm_xe_objects
WHERE object_type = 'event'
  AND name = 'sql_statement_recompile';
```

On a disposable SQL Server instance, an example event session:

```
CREATE EVENT SESSION lab_recompile
ON SERVER

ADD EVENT sqlserver.sql_statement_recompile

ADD TARGET package0.ring_buffer;
```

Start it:

```
ALTER EVENT SESSION lab_recompile
ON SERVER STATE = START;
```

Retrieve the ring-buffer contents:

```
SELECT
    CAST(t.target_data AS XML) AS event_data
FROM sys.dm_xe_sessions s
JOIN sys.dm_xe_session_targets t
    ON t.event_session_address = s.address
WHERE s.name = 'lab_recompile'
  AND t.target_name = 'ring_buffer';
```

Inspect event data for the applicable statement and recompile cause.

Cleanup:

```
ALTER EVENT SESSION lab_recompile
ON SERVER STATE = STOP;

DROP EVENT SESSION lab_recompile
ON SERVER;
```

This is a deliberately simple laboratory event session. Production sessions should have appropriate filters, retention targets, permissions and overhead controls.

# **10. Traditional parameter-sensitivity mitigation strategies**

Modern adaptive features are valuable, but traditional techniques remain important.

## **10.1 OPTION (RECOMPILE)**

```
SELECT
    SUM(total_amount)
FROM dbo.orders
WHERE user_id = @user_id
OPTION (RECOMPILE);
```

This requests a new statement plan for the current execution.

Advantages:

- Value-specific optimization.
- Applicable parameter embedding and simplification opportunities.
- Avoid reuse of an unsuitable specialized statement plan.

Disadvantages:

- Repeated optimizer CPU consumption.
- Increased latency for cheap, frequently executed statements.
- No ordinary reusable statement plan for repeated execution feedback.

`RECOMPILE` can be excellent for a relatively infrequent analytical statement and unsuitable for an extremely high-throughput point lookup.

## **10.2 RECOMPILE break-even calculation**

Assume:

```
Execution frequency:      1,000/minute
Compile CPU cost:        5 ms/execution

Ordinary parameters:        99%
Exceptional parameters:      1%

Ordinary execution CPU:     1 ms
Exceptional cached-plan CPU: 20,000 ms
Exceptional specialized CPU: 2,000 ms
```

Cached strategy:

\\[ 0.99(1)+0.01(20000)=200.99 \\]

Expected CPU per execution: 200.99 ms.

Recompile strategy:

\\[ 5+0.99(1)+0.01(2000)=25.99 \\]

Even though 99% of executions are inexpensive, preventing the exceptional regression can outweigh the compilation cost.

The exceptional-value frequency at which recompilation breaks even in this simplified model is:

\\[ p(20000-2000)=5 \\]

\\[ p=\frac{5}{18000} \approx0.000278 \\]

Approximately 0.0278% of executions.

This model ignores cache effects, alternative plan variants and other workload differences, but demonstrates the correct decision principle: compare total workload cost, not compile cost in isolation.

## **10.3 OPTIMIZE FOR UNKNOWN**

```
SELECT
    SUM(total_amount)
FROM dbo.orders
WHERE user_id = @user_id
OPTION (OPTIMIZE FOR UNKNOWN);
```

The optimizer uses applicable generalized estimation rather than specializing for the sniffed runtime value.

This can improve stability when a single representative strategy works adequately for most parameter values.

It does not guarantee that the generic estimate is close to any particular value.

For a strongly skewed workload, the generalized plan may be unsuitable for both extremes.

## **10.4 OPTIMIZE FOR a representative value**

```
SELECT
    SUM(total_amount)
FROM dbo.orders
WHERE user_id = @user_id
OPTION (OPTIMIZE FOR (@user_id = 1001));
```

The plan is optimized using the specified value rather than the actual execution value.

This can be useful when there is a stable, well-understood representative workload.

The danger is that the selected representative can become obsolete as data distributions and application usage change.

## **10.5 Procedure-level recompilation**

```
CREATE OR ALTER PROCEDURE dbo.GetCustomerRevenue
    @user_id BIGINT
WITH RECOMPILE
AS
BEGIN
    SELECT SUM(total_amount)
    FROM dbo.orders
    WHERE user_id = @user_id;
END;
```

Or request recompilation for an individual procedure invocation:

```
EXEC dbo.GetCustomerRevenue
    @user_id = 999999
WITH RECOMPILE;
```

For complex procedures, statement-level recompilation is often a more targeted experiment.

## **10.6 sp_recompile**

```
EXEC sys.sp_recompile
    N'dbo.GetCustomerRevenue';
```

This marks the specified object for recompilation on a subsequent applicable execution.

It is useful for controlled experiments, such as reversing the initial compilation parameter.

It is not a permanent solution to data skew.

## **10.7 Parameter sniffing configuration**

Inspect:

```
SELECT
    name,
    value,
    value_for_secondary
FROM sys.database_scoped_configurations
WHERE name = 'PARAMETER_SNIFFING';
```

A query-level diagnostic option:

```
OPTION (
    USE HINT('DISABLE_PARAMETER_SNIFFING')
);
```

Disabling sniffing broadly can also prevent useful specialization mechanisms, including PSP eligibility.

Prefer a targeted investigation rather than a blanket database-level change.

## **10.8 Branching and dynamic SQL**

Different workload classes can be assigned separate query shapes.

```
IF @user_id IS NULL
BEGIN
    SELECT SUM(total_amount)
    FROM dbo.orders;
END
ELSE
BEGIN
    SELECT SUM(total_amount)
    FROM dbo.orders
    WHERE user_id = @user_id;
END;
```

This separates the all-orders request from the selective customer request.

However, merely placing statements inside IF branches does not guarantee that every branch compiles using the ideal parameter context.

Each branch may still require investigation for its own sensitivity.

## **10.9 Mitigation decision matrix**

| Strategy                  | Best suited to                                     | Principal risk                              |
| ------------------------- | -------------------------------------------------- | ------------------------------------------- |
| Normal cached plan        | Relatively homogeneous workload                    | Specialized plan reused for outliers        |
| RECOMPILE                 | Expensive, variable, relatively infrequent queries | Repeated compilation                        |
| OPTIMIZE FOR UNKNOWN      | Stable compromise plan                             | Generic estimate unsuitable for skew        |
| OPTIMIZE FOR value        | Known representative workload                      | Representative value becomes obsolete       |
| Dynamic parameterized SQL | Different optional predicate shapes                | Too many cached shapes                      |
| Covering index            | Repeated lookup problem                            | Storage and write overhead                  |
| PSP                       | Eligible skewed parameter predicates               | Does not cover every query                  |
| OPPO                      | Eligible optional search predicates                | Version and eligibility restrictions        |
| Query Store plan forcing  | Validated regression containment                   | Locks optimization into a selected strategy |

# **11. Parameter Sensitive Plan optimization — PSP**

PSP is one of the most important improvements to SQL Server's traditional single-plan reuse model.

Instead of requiring one cached plan to handle every parameter value, PSP can maintain multiple specialized execution-plan variants for an eligible parameterized statement.

## **11.1 Version requirements**

| SQL Server version | Compatibility level | PSP                                        |
| ------------------ | ------------------- | ------------------------------------------ |
| SQL Server 2019    | 150                 | Not available                              |
| SQL Server 2022    | 160                 | Available                                  |
| SQL Server 2025    | 160                 | Available with applicable earlier behavior |
| SQL Server 2025    | 170                 | Available with additional improvements     |

PSP requires the applicable feature configuration and query eligibility.

SQL Server 2025 extends PSP capabilities, including support for applicable DML scenarios and additional predicate handling.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **11.2 Traditional architecture versus PSP**

### **Traditional single-plan reuse**

### **PSP multiplan architecture**

The displayed three variants are illustrative. Actual variant count, boundaries and selected physical plans depend on query eligibility and SQL Server version.

## **11.3 Three important PSP components**

| Component             | Responsibility                                                            |
| --------------------- | ------------------------------------------------------------------------- |
| Interesting predicate | Parameterized predicate identified as potentially sensitive               |
| Dispatcher plan       | Evaluates applicable runtime parameter information and determines routing |
| Query variant         | Specialized execution strategy associated with a parameter bucket         |

The optimizer uses available statistical information to determine whether parameter-dependent plan specialization could be useful.

PSP does not require a separate cached plan for every customer ID.

Instead, it groups applicable parameter values into bounded classes.

## **11.4 Cardinality bucketing**

Consider an illustrative workload:

| Customer | Estimated matching orders | Illustrative bucket |
| -------- | ------------------------- | ------------------- |
| 1001     | 10                        | Small               |
| 2002     | 1,000                     | Small               |
| 3003     | 100,000                   | Medium              |
| 999999   | 2,000,000                 | Large               |

Conceptually:

```
Small-cardinality range:
    Reusable seek-oriented plan

Medium-cardinality range:
    Reusable intermediate strategy

Large-cardinality range:
    Reusable scan/hash/parallel strategy
```

An important distinction: the dispatcher does not execute `COUNT(*)` against the complete table before every request.

It uses compiled dispatcher information associated with the predicates and statistical boundaries.

The actual boundaries are determined by the optimizer, not by manually assigning fixed thresholds in the application.

## **11.5 Inspect the database configuration**

```
SELECT
    SERVERPROPERTY('ProductVersion')
        AS product_version,

    SERVERPROPERTY('Edition')
        AS edition,

    d.name,
    d.compatibility_level

FROM sys.databases d

WHERE d.database_id = DB_ID();
```

```
SELECT
    name,
    value
FROM sys.database_scoped_configurations
WHERE name IN (
    'PARAMETER_SNIFFING',
    'PARAMETER_SENSITIVE_PLAN_OPTIMIZATION'
);
```

For an eligible SQL Server 2022 laboratory database:

```
ALTER DATABASE YourLabDatabase
SET COMPATIBILITY_LEVEL = 160;
```

Then:

```
ALTER DATABASE SCOPED CONFIGURATION
SET PARAMETER_SENSITIVE_PLAN_OPTIMIZATION = ON;
```

Do not change a production database's compatibility level merely to test a single feature. Compatibility changes can influence many optimizer and execution behaviors.

## **11.6 PSP-compatible procedure example**

```
CREATE OR ALTER PROCEDURE dbo.GetCustomerRevenue
    @user_id BIGINT
AS
BEGIN
    SELECT
        SUM(total_amount) AS revenue
    FROM dbo.orders
    WHERE user_id = @user_id;
END;
```

Execute with materially different values:

```
EXEC dbo.GetCustomerRevenue
    @user_id = 1001;

EXEC dbo.GetCustomerRevenue
    @user_id = 3003;

EXEC dbo.GetCustomerRevenue
    @user_id = 999999;
```

Capture actual plans for each execution.

Look for evidence of:

```
Dispatcher plan
Parameter-sensitive predicate
QueryVariantID
PLAN PER VALUE
```

PSP is not guaranteed to engage merely because the statement contains an equality predicate.

## **11.7 Reading dispatcher metadata**

An illustrative, abbreviated dispatcher representation:

```
<Dispatcher>
    <ParameterSensitivePredicate
        LowBoundary="..."
        HighBoundary="...">

        <StatisticsInfo
            Statistics="..."
            Table="[orders]" />

        <Predicate>
            ...
        </Predicate>

    </ParameterSensitivePredicate>
</Dispatcher>
```

A variant's statement text can contain generated metadata resembling:

```
OPTION (
    PLAN PER VALUE(
        ObjectID = ...,
        QueryVariantID = ...,
        predicate_range(...)
    )
)
```

The placeholders indicate engine-generated values.

`PLAN PER VALUE` is internal optimizer metadata. It is not a hint that you should copy into application SQL and attempt to invoke manually.

## **11.8 Query Store variant relationships**

On supported versions, inspect:

```
SELECT
    v.parent_query_id,
    v.query_variant_query_id,
    v.dispatcher_plan_id,

    p.plan_id,
    p.plan_type_desc,
    p.is_forced_plan,

    qt.query_sql_text

FROM sys.query_store_query_variant v

JOIN sys.query_store_query q
    ON q.query_id = v.query_variant_query_id

JOIN sys.query_store_query_text qt
    ON qt.query_text_id = q.query_text_id

LEFT JOIN sys.query_store_plan p
    ON p.query_id = v.query_variant_query_id

ORDER BY
    v.parent_query_id,
    v.query_variant_query_id,
    p.plan_id;
```

This connects parent queries, dispatcher plans and variant query records.

The dispatcher itself does not produce Query Store runtime statistics in the same way as executable variants. Analyze the variant plans when calculating execution-resource consumption.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **11.9 PSP diagnostic Extended Events**

Discover applicable events on your SQL Server build:

```
SELECT
    name,
    description
FROM sys.dm_xe_objects
WHERE object_type = 'event'
  AND name IN (
    'parameter_sensitive_plan_optimization_skipped_reason',
    'query_with_parameter_sensitivity'
  );
```

Inspect documented skip-reason mappings:

```
SELECT
    map_key,
    map_value
FROM sys.dm_xe_map_values
WHERE name = 'psp_skipped_reason_enum'
ORDER BY map_key;
```

These events and mappings can help explain why a statement did not receive PSP optimization.

Event payload details differ across versions.

## **11.10 PSP versus RECOMPILE**

Suppose the workload contains:

```
95% ordinary customers
 4% medium customers
 1% enterprise customers
```

The following timings are hypothetical CPU costs per execution.

| Parameter class | Small cached plan | Specialized plan |
| --------------- | ----------------- | ---------------- |
| Ordinary        | 1 ms              | 1 ms             |
| Medium          | 500 ms            | 100 ms           |
| Enterprise      | 30,000 ms         | 2,500 ms         |

Single small-plan reuse:

\\[ 0.95(1)+0.04(500)+0.01(30000) =320.95\text{ ms} \\]

Specialized execution:

\\[ 0.95(1)+0.04(100)+0.01(2500) =29.95\text{ ms} \\]

If compilation requires 5 ms every time, a fully recompiled strategy would cost approximately:

\\[ 29.95+5=34.95\text{ ms} \\]

An idealized PSP strategy could approach the specialized execution cost while amortizing variant compilation across many requests.

0 ms85 ms170 ms255 ms340 msSingle cached planRECOMPILEIdealized PSP

This calculation omits dispatcher overhead, cache misses and actual variant-estimation errors. It demonstrates why multiple reusable plans can be economically attractive.

# **12. Optional Parameter Plan Optimization — OPPO**

PSP addresses eligible parameter sensitivity caused by differing value distributions.

OPPO addresses a related but distinct problem: optional predicates that can require different physical access strategies depending on whether a parameter is NULL.

## **12.1 The optional-search problem**

```
CREATE OR ALTER PROCEDURE dbo.SearchOrders
    @user_id BIGINT = NULL
AS
BEGIN
    SELECT
        SUM(total_amount) AS revenue
    FROM dbo.orders
    WHERE user_id = @user_id
       OR @user_id IS NULL;
END;
```

Two very different requests use the same statement:

```
EXEC dbo.SearchOrders @user_id = 1001;
```

Meaning:

```
Return revenue for customer 1001.
```

And:

```
EXEC dbo.SearchOrders @user_id = NULL;
```

Meaning:

```
Return revenue across all orders.
```

If the database contains 50 million orders and customer 1001 has ten:

| Parameter state            | Qualifying records |
| -------------------------- | ------------------ |
| Non-NULL ordinary customer | 10                 |
| NULL                       | 50M                |

A five-million-fold difference in input cardinality.

## **12.2 Why a traditional reusable seek plan can be difficult**

For the non-NULL case, the engine may want:

```
WHERE user_id = @user_id
```

For the NULL case, that restriction must disappear entirely.

A simple seek-only strategy on the user ID would not correctly implement the all-orders case without an additional mechanism.

Therefore, the traditional optimizer may choose a broader plan that remains valid for both parameter states.

## **12.3 OPPO architecture**

## **12.4 Version requirements**

OPPO is available in SQL Server 2025 under compatibility level 170, with the relevant database-scoped configuration enabled.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Inspect:

```
SELECT
    name,
    value
FROM sys.database_scoped_configurations
WHERE name = 'OPTIONAL_PARAMETER_OPTIMIZATION';
```

For a dedicated SQL Server 2025 laboratory database:

```
ALTER DATABASE YourLabDatabase
SET COMPATIBILITY_LEVEL = 170;
```

```
ALTER DATABASE SCOPED CONFIGURATION
SET OPTIONAL_PARAMETER_OPTIMIZATION = ON;
```

## **12.5 Multiple optional predicates**

A realistic search procedure might contain:

```
CREATE OR ALTER PROCEDURE dbo.SearchOrdersAdvanced
    @user_id BIGINT = NULL,
    @status VARCHAR(20) = NULL,
    @from_date DATETIME2 = NULL
AS
BEGIN
    SELECT
        order_id,
        user_id,
        status,
        total_amount
    FROM dbo.orders
    WHERE
        (@user_id IS NULL OR user_id = @user_id)

        AND
        (@status IS NULL OR status = @status)

        AND
        (@from_date IS NULL
         OR created_at >= @from_date);
END;
```

There are eight theoretical NULL/non-NULL combinations for three parameters.

However, OPPO is not required to produce eight variants. The optimizer decides which optional predicates are interesting and which combinations warrant specialization.

## **12.6 Inspect OPPO variants**

An abbreviated generated plan-metadata example:

```
PLAN PER VALUE(
    ObjectID = ...,
    QueryVariantID = ...,
    optional_predicate(@user_id IS NULL)
)
```

Look for query variants and optional-predicate information in Showplan.

Use Query Store to inspect variant runtime characteristics.

## **12.7 Disable OPPO for a controlled comparison**

On an applicable SQL Server version:

```
SELECT SUM(total_amount)
FROM dbo.orders
WHERE user_id = @user_id
   OR @user_id IS NULL
OPTION (
    USE HINT(
        'DISABLE_OPTIONAL_PARAMETER_OPTIMIZATION'
    )
);
```

The query must be executed in a context where the parameter is declared.

This allows you to compare normal OPPO behavior with an alternative optimization path.

## **12.8 OPPO diagnostics**

```
SELECT
    name,
    description
FROM sys.dm_xe_objects
WHERE object_type = 'event'
  AND name IN (
    'optional_parameter_optimization_skipped_reason',
    'query_with_optional_parameter_predicate'
  );
```

Inspect skip-reason mappings:

```
SELECT
    map_key,
    map_value
FROM sys.dm_xe_map_values
WHERE name = 'opo_skipped_reason_enum'
ORDER BY map_key;
```

If an optional-search statement does not generate variants, investigate feature eligibility and skip reasons rather than assuming the feature is broken.

## **12.9 PSP versus OPPO**

| Characteristic            | PSP                           | OPPO                                 |
| ------------------------- | ----------------------------- | ------------------------------------ |
| Main problem              | Different value frequencies   | Optional predicate states            |
| Example                   | `user_id = @uid`              | `user_id = @uid OR @uid IS NULL`     |
| Introduced                | SQL Server 2022               | SQL Server 2025                      |
| Compatibility requirement | 160+                          | 170                                  |
| Specialization            | Applicable cardinality ranges | Applicable optional-predicate states |
| Shared architecture       | Dispatcher and variants       | Dispatcher and variants              |
| Can coexist               | Yes, for eligible statements  | Yes, for eligible statements         |

An optional-search query can be sensitive in both ways.

```
NULL:
    All orders

Non-NULL ordinary customer:
    Ten orders

Non-NULL enterprise customer:
    Two million orders
```

OPPO can address the optional predicate state, while PSP can address applicable differences within parameter distributions.

Neither feature guarantees an ideal plan for every combination.

# **13. PostgreSQL prepared statements**

PostgreSQL uses a substantially different reuse architecture from SQL Server.

## **13.1 Session-local preparation**

```
PREPARE get_customer_revenue(BIGINT) AS
SELECT
    SUM(total_amount) AS revenue
FROM orders
WHERE user_id = $1;
```

Execute:

```
EXECUTE get_customer_revenue(1001);

EXECUTE get_customer_revenue(999999);
```

The prepared statement belongs to the current database session.

Another PostgreSQL backend does not automatically inherit that named prepared statement.

## **13.2 PostgreSQL session architecture**

## **13.3 What PREPARE accomplishes**

The SQL PREPARE operation performs parsing, analysis and rewriting.

Subsequent EXECUTE operations use that prepared statement and can select either custom planning or generic-plan reuse.

This separates some preparation work from the decision about whether a particular execution should receive a value-specific plan.

## **13.4 SQL PREPARE versus driver preparation**

PostgreSQL applications can use the extended query protocol, commonly involving:

```
Parse
Bind
Execute
Sync
```

A driver can maintain named prepared statements and reuse them across requests made through the same applicable server connection.

A driver may also delay server-side preparation until a statement has been used several times.

These behaviors depend on the specific driver and connection-pooling configuration.

A driver-side preparation threshold is not the same mechanism as PostgreSQL's internal generic/custom plan selection.

## **13.5 Inspect prepared statements**

```
SELECT
    name,
    statement,
    prepare_time,
    parameter_types,
    from_sql,
    generic_plans,
    custom_plans

FROM pg_prepared_statements

ORDER BY prepare_time DESC;
```

Illustrative output:

| Name                 | Generic plans selected | Custom plans selected |
| -------------------- | ---------------------- | --------------------- |
| get_customer_revenue | 12                     | 5                     |
| get_recent_orders    | 0                      | 20                    |
| find_user            | 95                     | 5                     |

The view exposes prepared statements available within the current session and counts of each plan-selection type.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **13.6 Deallocate prepared statements**

Remove one statement:

```
DEALLOCATE get_customer_revenue;
```

Remove all SQL-visible prepared statements in the current session:

```
DEALLOCATE ALL;
```

These are session-level operations.

Do not confuse deallocating prepared statements with flushing the database buffer cache.

# **14. PostgreSQL custom versus generic plans**

## **14.1 Custom plan**

A custom plan is constructed for a particular execution using its supplied parameter values.

For example:

```
EXECUTE get_customer_revenue(1001);
```

The planner can consider the statistical frequency of customer 1001.

A later execution for customer 999999 can receive a different physical strategy.

## **14.2 Generic plan**

A generic plan is not specialized to the particular bound parameter values.

It can be reused across executions.

A generic plan can reduce repeated planning overhead, but may make less accurate estimates for extreme parameter values.

## **14.3 Automatic plan-selection heuristic**

For parameterized prepared statements under the normal `auto` mode, PostgreSQL begins with five custom-plan executions. It then evaluates a generic alternative against the average estimated custom-plan cost, accounting for planning economics.

It does not simply switch permanently to a generic plan on the sixth execution.

If value-specific planning remains sufficiently beneficial, custom planning can continue.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



### **Automatic custom/generic decision**

Run 1

Custom

Run 2

Custom

Run 3

Custom

Run 4

Custom

Run 5

Custom

**Compare estimated custom-plan economics against generic alternative**

## **14.4 plan_cache_mode**

```
SHOW plan_cache_mode;
```

Supported choices:

| Mode               | Behavior                                           |
| ------------------ | -------------------------------------------------- |
| auto               | Allow PostgreSQL to choose                         |
| force_custom_plan  | Require custom planning for applicable executions  |
| force_generic_plan | Require generic planning for applicable executions |

The setting affects plan selection at execution time.

It is not necessary to redefine the prepared statement each time you want to test a different mode.

## **14.5 Inspect a custom plan**

```
BEGIN;

SET LOCAL plan_cache_mode = force_custom_plan;

EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS
)
EXECUTE get_customer_revenue(1001);

ROLLBACK;
```

Illustrative output:

```
Aggregate
  (actual rows=1 loops=1)

  -> Index Scan using idx_orders_user_id
       on orders

       Index Cond: (user_id = '1001'::bigint)

       (cost=... rows=10)
       (actual rows=10 loops=1)
```

The plan is specialized for customer 1001.

## **14.6 Inspect the large-value custom plan**

```
BEGIN;

SET LOCAL plan_cache_mode = force_custom_plan;

EXPLAIN (
    ANALYZE,
    BUFFERS,
    SETTINGS
)
EXECUTE get_customer_revenue(999999);

ROLLBACK;
```

Illustrative alternative:

```
Finalize Aggregate
  -> Gather

       -> Partial Aggregate

            -> Parallel Seq Scan on orders

                 Filter:
                   (user_id = '999999'::bigint)
```

A covering index or bitmap strategy might be preferred instead, depending on physical layout and cost estimates.

## **14.7 Inspect a generic plan**

```
BEGIN;

SET LOCAL plan_cache_mode = force_generic_plan;

EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS
)
EXECUTE get_customer_revenue(999999);

ROLLBACK;
```

Illustrative output:

```
Aggregate

  -> Index Scan using idx_orders_user_id
       on orders

       Index Cond: (user_id = $1)

       (cost=... rows=10)
       (actual rows=2000000 loops=1)
```

The unresolved `$1` parameter expression in the displayed condition is useful evidence of a generic plan in this example.

Do not expect every generic estimate to equal the table cardinality divided by NDV. PostgreSQL's estimation logic includes statistics, parameter context and applicable safeguards.

## **14.8 Compare planning and execution time**

| Parameter           | Custom planning | Custom execution | Generic execution |
| ------------------- | --------------- | ---------------- | ----------------- |
| Ordinary customer   | 0.4 ms          | 0.2 ms           | 0.2 ms            |
| Enterprise customer | 0.5 ms          | 2,500 ms         | 30,000 ms         |

These are constructed measurements.

The planning overhead is negligible compared with the enterprise execution regression.

For a small query executed thousands of times per second, the trade-off can reverse.

## **14.9 Interactive custom-versus-generic cost calculator**

### **Workload economics of PostgreSQL plan specialization**

Large-value executions

**1.0%**

Custom planning cost per execution

**0.4 ms**

Large-value generic execution

**30,000 ms**

Large-value custom execution

**2,500 ms**

Generic-plan reuse

**300.20 ms**

Custom planning

**25.60 ms**

Lower modeled average time

## **Custom planning**

Assumes ordinary executions take 0.2 ms under either plan and generic planning cost is amortized away. This is a workload decision model, not PostgreSQL's internal cost-selection algorithm.

## **14.10 PostgreSQL plan invalidation**

Prepared statements can require reanalysis or replanning following applicable schema changes, planner statistics changes or changes in name-resolution context such as `search_path`.

For a session-local experiment, you can discard cached plans:

```
DISCARD PLANS;
```

This does not deallocate every named prepared statement. It discards cached query plans so later uses can replan as appropriate.

It does not flush shared data buffers.

## **14.11 PostgreSQL historical planning statistics**

When `pg_stat_statements` is installed and planning tracking is enabled:

```
SELECT
    queryid,
    calls,
    plans,

    total_plan_time,
    mean_plan_time,

    total_exec_time,
    mean_exec_time,
    min_exec_time,
    max_exec_time,
    stddev_exec_time,

    shared_blks_hit,
    shared_blks_read,

    temp_blks_read,
    temp_blks_written

FROM pg_stat_statements

ORDER BY total_exec_time DESC

LIMIT 30;
```

A query with high execution variance deserves further investigation.

However, `pg_stat_statements` does not provide a complete historical inventory of every individual execution-plan tree or bound parameter value.

For plan-regression analysis, you may also need controlled plan captures, appropriate `auto_explain` instrumentation or other historical monitoring.

# **15. MySQL prepared statements and automatic repreparation**

MySQL's prepared-statement architecture must not be confused with either SQL Server's shared compiled-plan cache or PostgreSQL's generic/custom plan selection.

## **15.1 SQL-level prepared statement**

```
PREPARE get_customer_revenue FROM
    'SELECT SUM(total_amount) AS revenue
     FROM orders
     WHERE user_id = ?';
```

Execute with different values:

```
SET @uid = 1001;

EXECUTE get_customer_revenue USING @uid;
```

```
SET @uid = 999999;

EXECUTE get_customer_revenue USING @uid;
```

Cleanup:

```
DEALLOCATE PREPARE get_customer_revenue;
```

MySQL also supports prepared statements through its client/server binary protocol, used by applicable application drivers.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com



## **15.2 What MySQL actually caches**

MySQL retains internal prepared-statement representations within the applicable session.

Preparation can reduce repeated parsing and related statement-processing work.

Execution can still involve optimization work using the current execution context and parameter values.

Therefore, it is incorrect to assume that MySQL permanently retains the physical plan selected for the first parameter in the same way as traditional SQL Server parameter sniffing.

## **15.3 Automatic repreparation**

Suppose an application prepares:

```
PREPARE customer_orders FROM
    'SELECT order_id, total_amount
     FROM orders
     WHERE user_id = ?';
```

Later, a relevant schema modification occurs:

```
CREATE INDEX idx_orders_user_amount
ON orders (user_id, total_amount);
```

The server may detect that retained preparation information is no longer valid and automatically reprepare the affected statement when it is next executed.

MySQL supports this mechanism for applicable metadata changes affecting prepared statements and stored programs.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com



## **15.4 Inspect prepared-statement counters**

```
SHOW SESSION STATUS LIKE 'Com_stmt%';
```

Important counters include:

| Counter            | General meaning                         |
| ------------------ | --------------------------------------- |
| Com_stmt_prepare   | Prepared-statement preparation requests |
| Com_stmt_execute   | Prepared-statement execution requests   |
| Com_stmt_close     | Statement close requests                |
| Com_stmt_reprepare | Internal automatic repreparations       |

Compare counter differences before and after a controlled experiment rather than interpreting cumulative values without context.

## **15.5 Inspect Performance Schema**

```
SELECT
    STATEMENT_ID,
    STATEMENT_NAME,
    SQL_TEXT,

    COUNT_REPREPARE,
    COUNT_EXECUTE,

    TIMER_PREPARE / 1000000000.0
        AS prepare_ms,

    AVG_TIMER_EXECUTE / 1000000000.0
        AS avg_execute_ms,

    SUM_ROWS_EXAMINED,
    SUM_ROWS_SENT

FROM performance_schema.prepared_statements_instances

ORDER BY COUNT_EXECUTE DESC;
```

Performance Schema timing fields use normalized picosecond units, so dividing by one billion converts them to milliseconds.

An instrumented prepared statement can expose preparation, execution and automatic-reprepare information.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com



Illustrative result:

| Statement       | Executions | Reprepares | Average execution |
| --------------- | ---------- | ---------- | ----------------- |
| customer_orders | 10,000     | 2          | 3.2 ms            |
| monthly_report  | 50         | 1          | 820 ms            |
| search_orders   | 2,000      | 0          | 12.5 ms           |

## **15.6 Prepared-statement capacity**

```
SHOW VARIABLES LIKE 'max_prepared_stmt_count';

SHOW GLOBAL STATUS LIKE 'Prepared_stmt_count';

SHOW GLOBAL STATUS LIKE
    'Performance_schema_prepared_statements_lost';
```

An application can consume excessive prepared-statement resources when it creates large numbers of distinct prepared statements and fails to close them.

Connection pools can multiply this effect.

For example:

```
Application connections:       200
Prepared shapes per connection: 500
```

Potential prepared-statement instances:

\\[ 200\times500=100,000 \\]

This is an illustrative capacity calculation, not a claim that the server will permit that number under its current configured limit.

## **15.7 MySQL execution-plan investigation**

Compare:

```
EXPLAIN ANALYZE
SELECT SUM(total_amount)
FROM orders
WHERE user_id = 1001;
```

With:

```
EXPLAIN ANALYZE
SELECT SUM(total_amount)
FROM orders
WHERE user_id = 999999;
```

Inspect:

```
Estimated rows
Actual rows
Index range
Access method
Iterator timing
Loops
```

Then examine Optimizer Trace for the applicable execution context when investigating why a particular access strategy was selected.

This is the appropriate continuation of Lesson 09's MySQL optimizer-search investigation.

# **16. Cross-engine plan reuse comparison**

This comparison is particularly important for engineers who work with multiple database platforms.

| Capability                              | SQL Server                           | PostgreSQL 18                      | MySQL 8.4                              |
| --------------------------------------- | ------------------------------------ | ---------------------------------- | -------------------------------------- |
| Broad shared compiled-plan cache        | Yes                                  | No equivalent architecture in core | No equivalent architecture             |
| SQL-level parameterized preparation     | sp_executesql / prepared execution   | PREPARE                            | PREPARE                                |
| Named session-local prepared statements | Applicable prepared handles          | Yes                                | Yes                                    |
| Value-specific optimization             | Parameter sniffing and recompilation | Custom plans                       | Applicable execution-time optimization |
| Generalized reusable plans              | Applicable unknown-value strategies  | Generic plans                      | Different statement reuse model        |
| Automatic parameter-based plan variants | PSP / OPPO                           | No direct core equivalent          | No direct core equivalent              |
| Automatic invalidation/repreparation    | Yes                                  | Yes                                | Yes                                    |
| Inspect prepared state                  | Plan-cache DMVs                      | pg_prepared_statements             | Performance Schema                     |
| Historical query and plan repository    | Query Store                          | Requires additional plan capture   | Requires additional plan capture       |

## **16.1 Different mechanisms, similar symptoms**

Consider the same production symptom:

```
Ordinary value: 5 ms
Large value:    20 seconds
```

| Engine     | Investigation                                                                            |
| ---------- | ---------------------------------------------------------------------------------------- |
| SQL Server | Compiled/runtime parameters, plan reuse, PSP eligibility                                 |
| PostgreSQL | Custom versus generic selection, estimated versus actual rows                            |
| MySQL      | Current parameter estimates, range optimization, physical access and preparation context |

The symptom is not enough to identify the mechanism.

## **16.2 PostgreSQL and MySQL are not immune to parameter sensitivity**

Both engines can still encounter:

- Skewed distributions.
- Incorrect cardinality estimates.
- Optional-predicate problems.
- Unsuitable indexes.
- Inefficient join strategies.
- Excessive intermediate data.
- Generic or otherwise unsuitable optimization assumptions.

But it is important to use the correct engine-specific explanation.

Calling every value-dependent performance issue "parameter sniffing" obscures the actual cause.

# **17. SQL Server Intelligent Query Processing architecture**

Intelligent Query Processing, or IQP, is a family of SQL Server features designed to improve query-processing decisions using additional compilation information, runtime adaptation and execution feedback.

These features solve different problems at different points in the query lifecycle.

## **17.1 Feature architecture**

Conceptual placement of major adaptive and feedback features. Multiple eligible mechanisms can affect the same workload.

## **17.2 Compatibility-level matrix**

| Feature                                                 | Introduced      | Minimum applicable compatibility        |
| ------------------------------------------------------- | --------------- | --------------------------------------- |
| Query Store                                             | SQL Server 2016 | Not tied to one IQP compatibility level |
| Batch mode Adaptive Join                                | SQL Server 2017 | 140                                     |
| Batch mode Memory Grant Feedback                        | SQL Server 2017 | 140                                     |
| Interleaved execution                                   | SQL Server 2017 | 140                                     |
| Row mode Memory Grant Feedback                          | SQL Server 2019 | 150                                     |
| Table variable deferred compilation                     | SQL Server 2019 | 150                                     |
| Batch mode on rowstore                                  | SQL Server 2019 | 150                                     |
| PSP                                                     | SQL Server 2022 | 160                                     |
| CE Feedback                                             | SQL Server 2022 | 160                                     |
| DOP Feedback                                            | SQL Server 2022 | 160                                     |
| Memory feedback persistence and percentile improvements | SQL Server 2022 | Applicable memory-feedback levels       |
| OPPO                                                    | SQL Server 2025 | 170                                     |

Query Store read-write requirements, edition capabilities, database-scoped configurations and statement eligibility can further restrict feature availability.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **17.3 Adaptation timing matters**

| Feature               | When adaptation happens               | What changes                                   |
| --------------------- | ------------------------------------- | ---------------------------------------------- |
| Interleaved execution | During optimization                   | Available intermediate cardinality information |
| Deferred compilation  | At delayed first compilation          | Initial table-variable estimate                |
| PSP                   | Parameter-dependent variant selection | Physical plan                                  |
| OPPO                  | Optional-parameter dispatch           | Applicable specialized plan                    |
| Adaptive Join         | During current execution              | Join algorithm within a compiled operator      |
| Memory Grant Feedback | Subsequent executions                 | Workspace memory grant                         |
| CE Feedback           | Subsequent optimization/execution     | Applicable estimation assumptions              |
| DOP Feedback          | Subsequent executions                 | Effective degree of parallelism                |

These mechanisms are not interchangeable.

Memory Grant Feedback does not automatically fix a bad join order, and Adaptive Join does not automatically correct an inappropriate cached Sort or access path.

## **17.4 Inspect enabled configurations**

```
SELECT
    name,
    value,
    value_for_secondary
FROM sys.database_scoped_configurations
WHERE name IN (
    'BATCH_MODE_ADAPTIVE_JOINS',
    'BATCH_MODE_MEMORY_GRANT_FEEDBACK',
    'ROW_MODE_MEMORY_GRANT_FEEDBACK',
    'MEMORY_GRANT_FEEDBACK_PERSISTENCE',
    'MEMORY_GRANT_FEEDBACK_PERCENTILE_GRANT',
    'INTERLEAVED_EXECUTION_TVF',
    'DEFERRED_COMPILATION_TV',
    'PARAMETER_SNIFFING',
    'PARAMETER_SENSITIVE_PLAN_OPTIMIZATION',
    'OPTIONAL_PARAMETER_OPTIMIZATION',
    'CE_FEEDBACK',
    'DOP_FEEDBACK'
)
ORDER BY name;
```

Unsupported configurations will not necessarily appear on older versions.

Always inspect the actual database environment before assuming a feature is active.

# **18. Adaptive Join — runtime algorithm selection**

This section connects directly with Lesson 04's physical join algorithms.

## **18.1 The problem**

During compilation, the optimizer predicts that a join will receive a certain number of records.

But the predicted number may be inaccurate.

Example:

```
Estimated outer input: 1,000 records

Possible actual input:
    10 records
    100,000 records
    2,000,000 records
```

Nested Loop may be appropriate for the first case, while Hash Join may be more economical for the larger cases.

Traditional compilation commits to a physical join algorithm.

Batch mode Adaptive Join can defer an eligible algorithm decision until runtime.

## **18.2 Internal architecture**

Batch mode Adaptive Join can retain a compiled threshold while choosing an eligible Hash Join or Nested Loop implementation according to current input cardinality.

SQL Server supports this decision inside a single cached adaptive plan.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **18.3 Adaptive threshold cost calculation**

Suppose our simplified competing cost models are:

\\[ C\_{NL}(N)=0.05N \\]

\\[ C_H(N)=100+0.005N \\]

The crossover occurs when:

\\[ 0.05N=100+0.005N \\]

\\[ 0.045N=100 \\]

\\[ N\approx2222.22 \\]

Below approximately 2,222 records, Nested Loop is cheaper under this model.

Above that threshold, Hash Join is cheaper.

Actual SQL Server threshold derivation is more sophisticated and uses the applicable physical operator cost estimates.

## **18.4 Interactive adaptive-join simulator**

### **Runtime join algorithm selection**

Actual first-input records

**1,000**

Nested Loop cost per record

**0.050**

Hash Join startup cost

**100**

Modeled adaptive threshold

# **2,222 rows**

Nested Loop region

Hash Join region

Nested Loop cost

# **50.00**

Hash Join cost

# **105.00**

Modeled runtime selection

# **Nested Loop**

Educational crossover model in arbitrary cost units. This does not reproduce the SQL Server threshold algorithm.

## **18.5 Reading an actual Adaptive Join plan**

Look for applicable properties such as:

```
Physical Operation: Adaptive Join

Adaptive Threshold Rows: 2222.22
Estimated Join Type: Nested Loops
Actual Join Type: Hash Match
```

The threshold and estimated/actual join types above are illustrative.

The actual selected branch can differ between executions even when the compiled plan is reused.

When inspecting child operators, distinguish between:

- The branch actually used.
- An alternative branch that was not executed.
- Operators shared between the two possibilities.

A child with zero executions may simply belong to the unused alternative.

## **18.6 Adaptive Join memory trade-offs**

An adaptive plan must be prepared for its eligible Hash Join path.

It can therefore require a larger memory grant than a conventional Nested Loop plan.

For a consistently tiny workload, that additional grant and preparation can make Adaptive Join unattractive.

Adaptive execution trades some additional preparation for flexibility.

## **18.7 Adaptive Join limitations**

Adaptive Join does not:

- Reorder the complete join tree during execution.
- Automatically replace every incorrect access path.
- Convert an arbitrary Merge Join into a different algorithm.
- Correct logical many-to-many fan-out.
- Guarantee that a query will be eligible for batch mode or adaptive optimization.

It adapts a particular physical decision inside a compiled plan.

## **18.8 Controlled comparison**

```
SELECT
    u.country_code,
    SUM(o.total_amount)
FROM dbo.users u
JOIN dbo.orders o
    ON o.user_id = u.user_id
WHERE u.country_code = 'SG'
GROUP BY u.country_code
OPTION (
    USE HINT('DISABLE_BATCH_MODE_ADAPTIVE_JOINS')
);
```

Compare with the original query without the hint.

If an Adaptive Join is not selected in either case, that is a valid experimental result. The query may not satisfy its eligibility or economic requirements.

# **19. Memory Grant Feedback — deep dive**

This feature connects Lessons 05, 07 and 08.

Memory grant problems occur when a query receives substantially more or less execution workspace than its operators require.

## **19.1 SQL Server execution-memory lifecycle**

```
Optimizer estimates:
    Input cardinality
    Row width
    Number of groups
    Sort/hash requirements

                 ↓

Requested memory grant

                 ↓

Available memory / resource semaphore

                 ↓

Granted workspace

                 ↓

Execution

                 ↓

Actual memory usage and spills
```

The optimizer must estimate workspace requirements before execution.

Incorrect estimates can cause either memory shortages or excessive grants.

## **19.2 Undergrant scenario**

Suppose:

```
Estimated Sort input:  100,000 records
Actual Sort input:   5,000,000 records
Retained width:              96 bytes
```

Estimated payload:

\\[ 100,000\times96=9.6\text{ MB} \\]

Actual payload:

\\[ 5M\times96=480\text{ MB} \\]

The modeled payload requirement differs by 50 times.

If the query receives insufficient workspace, Sort or Hash operations may spill to tempdb.

## **19.3 Overgrant scenario**

Suppose:

```
Granted memory: 1,024 MiB
Maximum used:      64 MiB
```

Grant utilization:

\\[ 64/1024=6.25\\% \\]

Unused grant at peak recorded usage:

\\[ 1024-64=960\text{ MiB} \\]

Excessive reservation can reduce workspace availability for other concurrent queries.

It does not mean SQL Server physically allocated and touched every byte of the granted memory.

## **19.4 Inspect active grants**

```
SELECT
    mg.session_id,
    mg.request_id,
    mg.dop,

    mg.request_time,
    mg.grant_time,
    mg.wait_time_ms,

    mg.required_memory_kb,
    mg.requested_memory_kb,
    mg.granted_memory_kb,
    mg.used_memory_kb,
    mg.max_used_memory_kb,

    st.text

FROM sys.dm_exec_query_memory_grants mg

OUTER APPLY
    sys.dm_exec_sql_text(mg.sql_handle) st

ORDER BY mg.requested_memory_kb DESC;
```

This DMV describes currently relevant memory-grant requests, not a permanent history of completed queries.

## **19.5 Important actual-plan properties**

Illustrative XML:

```
<MemoryGrantInfo
    SerialRequiredMemory="1024"
    SerialDesiredMemory="65536"
    RequiredMemory="2048"
    DesiredMemory="131072"
    RequestedMemory="131072"
    GrantedMemory="131072"
    MaxUsedMemory="122880"
    GrantWaitTime="0"
    IsMemoryGrantFeedbackAdjusted="Yes: Adjusting" />
```

The memory quantities in these applicable Showplan fields are expressed in KB.

| Property                      | Meaning                                  |
| ----------------------------- | ---------------------------------------- |
| RequiredMemory                | Applicable minimum requirement           |
| DesiredMemory                 | Estimated desired workspace              |
| RequestedMemory               | Amount requested                         |
| GrantedMemory                 | Amount granted                           |
| MaxUsedMemory                 | Maximum measured grant usage             |
| GrantWaitTime                 | Time associated with acquiring the grant |
| IsMemoryGrantFeedbackAdjusted | Applicable feedback status               |

Do not confuse a query's workspace memory grant with its complete process memory, buffer-pool usage or total server memory consumption.

## **19.6 How feedback works**

Memory Grant Feedback can increase future grants after relevant spills or reduce grants that are substantially excessive.

Microsoft documents an excessive-grant condition based on a grant more than twice the observed usage, with applicable minimum-size restrictions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **19.7 Before-and-after feedback sequence**

Illustrative repeated execution:

| Execution | Granted memory | Max used | Spill volume | Elapsed |
| --------- | -------------- | -------- | ------------ | ------- |
| 1         | 32 MiB         | 32 MiB   | 900 MiB      | 12.0 s  |
| 2         | 160 MiB        | 158 MiB  | 220 MiB      | 5.5 s   |
| 3         | 384 MiB        | 310 MiB  | 0            | 2.4 s   |
| 4         | 384 MiB        | 305 MiB  | 0            | 2.3 s   |
| 5         | 384 MiB        | 308 MiB  | 0            | 2.3 s   |

Granted memoryMaximum usedSpill volume

0 MiB250 MiB500 MiB750 MiB1K MiB12345

Constructed feedback sequence, not measured SQL Server output or a guaranteed adjustment schedule.

## **19.8 Overgrants and concurrent query capacity**

Suppose the available workspace budget is 8 GiB.

Each query initially receives a 1 GiB grant.

Simplified concurrency capacity:

\\[ 8192/1024=8 \\]

If feedback reduces each grant to 128 MiB:

\\[ 8192/128=64 \\]

Under this idealized calculation, workspace capacity rises eightfold.

Real SQL Server admission behavior depends on resource semaphores, grant limits, resource governance, minimum requirements, workload groups and other memory consumers.

## **19.9 Interactive workspace-capacity calculator**

### **Memory-grant utilization and modeled concurrency**

Available workspace budget

**8 GiB**

Original grant per query

**1024 MiB**

Observed maximum usage

**64 MiB**

Alternative grant per query

**128 MiB**

Original grant utilization

# **6.3%**

Unused original grant

# **960 MiB**

Original modeled concurrency

# **8**

Alternative modeled concurrency

# **64**

Idealized division of a fixed workspace budget. Actual query admission and safe grant sizing are more complex.

## **19.10 Feedback oscillation**

A parameter-sensitive workload can have radically different memory requirements.

```
Small parameter:  8 MiB needed
Large parameter: 512 MiB needed
```

If successive executions alternate between these values, a simple last-execution adjustment can oscillate.

Illustrative required workspaceIllustrative grant

0 MiB200 MiB400 MiB600 MiB800 MiB123456

Older feedback mechanisms can disable adjustments when sufficiently unstable behavior is detected.

SQL Server 2022 introduces percentile-based feedback that incorporates historical execution information, as well as persistence improvements.

These improvements aim to make grants more robust when execution requirements vary. They do not promise to eliminate every spill or overgrant.

## **19.11 Feedback persistence**

Before persistence improvements, useful memory feedback could be lost when its cached plan was removed.

SQL Server 2022 and later support retaining applicable feedback through Query Store.

Relevant requirements include Query Store being enabled and operating in read-write mode for persistence and percentile functionality.

Basic memory feedback does not itself universally require Query Store.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **19.12 Inspect historical grant metrics**

```
SELECT TOP (50)
    qs.execution_count,

    qs.last_grant_kb,
    qs.min_grant_kb,
    qs.max_grant_kb,

    qs.last_used_grant_kb,
    qs.min_used_grant_kb,
    qs.max_used_grant_kb,

    qs.last_spills,
    qs.total_spills,

    st.text

FROM sys.dm_exec_query_stats qs

CROSS APPLY
    sys.dm_exec_sql_text(qs.sql_handle) st

WHERE qs.max_grant_kb > 0

ORDER BY qs.max_grant_kb DESC;
```

Use the applicable SQL Server versions that expose these columns.

Spill counters are reported as pages in these DMVs, rather than elapsed time.

## **19.13 PostgreSQL comparison**

PostgreSQL uses different workspace controls.

```
SHOW work_mem;

SHOW hash_mem_multiplier;
```

`work_mem` applies to relevant operations, not necessarily to an entire query as one shared grant.

For a Hash Join, the applicable hash-memory limit incorporates `hash_mem_multiplier`.

Illustrative query:

```
Sort
  Sort Method: external merge
  Disk: 524288kB
```

Or:

```
Hash
  Buckets: ...
  Batches: 16
  Memory Usage: 65536kB
```

Controlled experiment:

```
BEGIN;

SET LOCAL work_mem = '128MB';

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    user_id,
    SUM(total_amount)
FROM orders
GROUP BY user_id;

ROLLBACK;
```

Compare with the original setting.

A query can have several memory-consuming operations and multiple parallel participants.

Do not globally increase `work_mem` based solely on one spilling query.

Core PostgreSQL 18 does not provide a direct equivalent of SQL Server's persisted per-plan Memory Grant Feedback architecture.

## **19.14 MySQL comparison**

Inspect relevant settings:

```
SHOW VARIABLES LIKE 'sort_buffer_size';

SHOW VARIABLES LIKE 'join_buffer_size';

SHOW VARIABLES LIKE 'tmp_table_size';

SHOW VARIABLES LIKE 'temptable_max_ram';
```

MySQL's Sort, Hash Join and internal temporary-table mechanisms use different applicable limits and allocation behavior.

Useful evidence includes:

```
SHOW SESSION STATUS LIKE 'Created_tmp%';

SHOW SESSION STATUS LIKE 'Sort_merge_passes';
```

Compare session counter deltas across a controlled query execution.

As with PostgreSQL, these mechanisms should not be described as SQL Server Memory Grant Feedback under another name.

# **20. Cardinality Estimation Feedback — CE Feedback**

Lesson 08 established that accurate base statistics are not always sufficient for accurate cardinality estimation.

An estimator may still make an inappropriate assumption about correlation, join containment or applicable row-goal behavior.

CE Feedback is designed to address certain repeated estimation problems through supported model adjustments.

## **20.1 The original problem**

Suppose:

```
SELECT *
FROM dbo.users
WHERE country_code = 'SG'
  AND tier = 'premium';
```

Statistics accurately describe:

```
P(SG)      = 10%
P(premium) = 5%
```

But the predicates are correlated.

Actual overlap:

```
P(SG AND premium) = 4%
```

Under an illustrative independence assumption:

\\[ 0.10\times0.05=0.005 \\]

Estimated rows from five million users:

\\[ 5M\times0.005=25,000 \\]

Actual rows:

\\[ 5M\times0.04=200,000 \\]

Underestimation:

\\[ 200,000/25,000=8\times \\]

Simply recollecting the same individual-column distributions may not resolve the underlying model mismatch.

## **20.2 Conceptual feedback architecture**

CE Feedback addresses supported model assumptions. It is not an unrestricted system that learns an arbitrary perfect estimator for every query.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **20.3 Inspect prerequisites**

```
SELECT
    name,
    compatibility_level
FROM sys.databases
WHERE database_id = DB_ID();
```

```
SELECT
    name,
    value
FROM sys.database_scoped_configurations
WHERE name = 'CE_FEEDBACK';
```

```
SELECT
    actual_state_desc,
    desired_state_desc,
    readonly_reason
FROM sys.database_query_store_options;
```

For eligible SQL Server 2022 behavior, compatibility level 160 and an appropriately configured read-write Query Store are required.

## **20.4 Inspect feedback records**

```
SELECT
    pf.plan_feedback_id,
    pf.plan_id,

    pf.feature_desc,
    pf.state_desc,
    pf.feedback_data,

    pf.create_time,
    pf.last_updated_time,

    p.query_id,
    qt.query_sql_text

FROM sys.query_store_plan_feedback pf

JOIN sys.query_store_plan p
    ON p.plan_id = pf.plan_id

JOIN sys.query_store_query q
    ON q.query_id = p.query_id

JOIN sys.query_store_query_text qt
    ON qt.query_text_id = q.query_text_id

ORDER BY pf.last_updated_time DESC;
```

The feedback view supports inspection of applicable feature state and recorded feedback information.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



The exact feedback contents and available features depend on version.

## **20.5 Controlled CE comparison**

For a dedicated investigation:

```
SELECT *
FROM dbo.users
WHERE country_code = 'SG'
  AND tier = 'premium'
OPTION (
    USE HINT('ASSUME_MIN_SELECTIVITY_FOR_FILTER_ESTIMATES')
);
```

This tests an applicable alternative selectivity assumption.

It is not guaranteed to reproduce the adjustment CE Feedback would choose.

Compare:

```
Estimated qualifying records
Actual qualifying records
Join order
Physical join algorithm
Memory grant
CPU
Logical reads
Elapsed time
```

## **20.6 CE Feedback versus statistics improvements**

| Correction             | Changes                                              |
| ---------------------- | ---------------------------------------------------- |
| UPDATE STATISTICS      | Statistical representation of underlying data        |
| Multicolumn statistics | Available distinct-value information                 |
| Filtered statistics    | Distribution information for an applicable subset    |
| CE Feedback            | Supported estimator assumptions for repeated queries |
| PSP                    | Plan specialization for parameter ranges             |
| Query rewrite          | Logical work presented to the optimizer              |

These can complement each other.

CE Feedback cannot automatically remove the 72-million-row review expansion in our anchor query if that expansion is logically requested.

Even a perfect estimate of an inherently expensive operation leaves the operation expensive.

# **21. Degree of Parallelism Feedback — DOP Feedback**

Lesson 07 studied parallel workers, exchange operators, MAXDOP, skew and CPU versus elapsed time.

DOP Feedback addresses a recurring parallel query that may be using more parallelism than is economically useful.

## **21.1 More workers do not always mean better performance**

Suppose:

| DOP | CPU time  | Elapsed time |
| --- | --------- | ------------ |
| 1   | 4,000 ms  | 4,100 ms     |
| 2   | 4,300 ms  | 2,250 ms     |
| 4   | 4,800 ms  | 1,350 ms     |
| 8   | 6,200 ms  | 1,100 ms     |
| 16  | 10,500 ms | 1,250 ms     |

CPU timeElapsed time

0 ms3K ms6K ms9K ms12K ms124816

DOP 8 provides the lowest isolated elapsed time in this example.

DOP 4 consumes less CPU and may allow greater concurrent throughput.

DOP 16 is inferior to DOP 8 in both displayed measurements.

## **21.2 Calculate the trade-off**

Reducing DOP from 8 to 4:

Elapsed-time increase:

\\[ \frac{1350-1100}{1100}\times100 =22.73\\% \\]

CPU-time reduction:

\\[ \frac{6200-4800}{6200}\times100 =22.58\\% \\]

For a high-concurrency workload, the CPU reduction may be more valuable than the small isolated latency improvement at higher DOP.

This depends on service-level objectives.

## **21.3 Internal feedback cycle**

DOP Feedback can reduce inefficient parallelism, verify the adjustment and revisit stable feedback after recompilation. It remains subject to applicable MAXDOP limits.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **21.4 MAXDOP versus DOP Feedback**

| MAXDOP                                   | DOP Feedback                                            |
| ---------------------------------------- | ------------------------------------------------------- |
| Configures a degree-of-parallelism limit | Learns an applicable effective DOP for repeated queries |
| Administrator or query control           | Adaptive feedback mechanism                             |
| Can affect many statements               | Targets eligible repeated workloads                     |
| Not an exact worker-count reservation    | Does not remove the underlying configured limit         |

DOP is not necessarily the total number of worker threads occupied by a complete parallel request.

Multiple active parallel branches and exchange regions can affect worker allocation.

## **21.5 Inspect active requests**

```
SELECT
    session_id,
    request_id,

    dop,
    parallel_worker_count,

    cpu_time,
    total_elapsed_time,

    wait_type,
    wait_time,

    logical_reads,
    granted_query_memory,

    plan_handle

FROM sys.dm_exec_requests

WHERE session_id <> @@SPID

ORDER BY cpu_time DESC;
```

Inspect applicable cached DOP statistics:

```
SELECT TOP (50)
    execution_count,

    last_dop,
    min_dop,
    max_dop,

    last_worker_time / 1000.0
        AS last_cpu_ms,

    last_elapsed_time / 1000.0
        AS last_elapsed_ms,

    query_hash,
    query_plan_hash

FROM sys.dm_exec_query_stats

ORDER BY total_worker_time DESC;
```

Changing DOP statistics alone does not prove that DOP Feedback was responsible. Runtime worker availability and other mechanisms can affect effective parallelism.

Use the feedback catalog and actual-plan evidence as well.

## **21.6 Controlled MAXDOP comparison**

Execute a representative analytical query with:

```
OPTION (MAXDOP 1);
```

Then compare:

```
OPTION (MAXDOP 2);
```

```
OPTION (MAXDOP 4);
```

```
OPTION (MAXDOP 8);
```

Append each hint separately to the same target query.

Capture:

```
Actual DOP
CPU time
Elapsed time
Logical reads
Memory grant
Parallel exchange behavior
Waits
Concurrent throughput
```

Do not assume MAXDOP 8 will always produce exactly eight active workers or force the optimizer to choose a parallel plan.

## **21.7 PostgreSQL comparison**

```
SHOW max_parallel_workers_per_gather;

SHOW max_parallel_workers;

SHOW max_worker_processes;
```

A controlled experiment:

```
BEGIN;

SET LOCAL max_parallel_workers_per_gather = 2;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    status,
    SUM(total_amount)
FROM orders
GROUP BY status;

ROLLBACK;
```

Inspect Workers Planned, Workers Launched and available per-worker statistics.

PostgreSQL does not provide a direct equivalent of SQL Server's persisted per-query DOP Feedback mechanism in core PostgreSQL 18.

MySQL 8.4's ordinary InnoDB query-execution architecture also differs from SQL Server's general parallel execution and DOP Feedback architecture.

# **22. Interleaved execution and deferred compilation**

Not all adaptive processing occurs after a query finishes.

Some features improve the information available during initial optimization.

## **22.1 Multi-statement table-valued function estimation**

SQL Server multi-statement table-valued functions, or MSTVFs, historically presented estimation difficulties because the optimizer could not treat their internal logic like an ordinary fully exposed relational subtree.

Example:

```
CREATE OR ALTER FUNCTION dbo.GetEligibleOrders
(
    @user_id BIGINT
)
RETURNS @result TABLE
(
    order_id BIGINT,
    total_amount DECIMAL(18,2)
)
AS
BEGIN
    INSERT INTO @result
    SELECT
        order_id,
        total_amount
    FROM dbo.orders
    WHERE user_id = @user_id
      AND status = 'completed';

    RETURN;
END;
```

Consumer:

```
SELECT
    SUM(oi.quantity * oi.unit_price)
FROM dbo.GetEligibleOrders(999999) eo
JOIN dbo.order_items oi
    ON oi.order_id = eo.order_id;
```

The function may return substantially more rows than a traditional fixed estimate suggests.

## **22.2 Interleaved execution**

For eligible statements, SQL Server can execute and materialize the relevant MSTVF during optimization, obtain its actual cardinality and use that information when optimizing the remaining query.

**Traditional estimation**

Optimize query

Fixed function estimate

Choose join

Assume small input

Execute function

Actual large result

Execute join

Potential mismatch

**Interleaved execution**

Begin optimization

Encounter eligible MSTVF

Execute function

Obtain real row count

Resume optimization

Use observed cardinality

Execute remainder

Better-informed join choice

The feature has been available since SQL Server 2017 under applicable compatibility-level and query requirements.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **22.3 Illustrative before-and-after plan**

Before:

```
Nested Loops
  Estimated rows: 300
  Actual rows: 1500000

  ├─ Table-valued function
  │    Estimated rows: 100
  │    Actual rows: 500000
  │
  └─ Index Seek: order_items
       Actual executions: 500000
```

After eligible interleaved execution:

```
Hash Match
  Estimated rows: 1500000
  Actual rows: 1500000

  ├─ Table-valued function
  │    Estimated rows: 500000
  │    Actual rows: 500000
  │
  └─ Appropriate order_items access
```

The improved function cardinality can influence downstream join strategy and workspace requirements.

The initially observed function cardinality can still be reused in a plan that later encounters different values. Interleaved execution does not eliminate every parameter-sensitive issue.

## **22.4 Table variable deferred compilation**

Consider:

```
DECLARE @EligibleUsers TABLE
(
    user_id BIGINT PRIMARY KEY
);

INSERT INTO @EligibleUsers
SELECT user_id
FROM dbo.users
WHERE country_code IN ('SG', 'MY')
  AND tier IN ('premium', 'enterprise');

SELECT
    SUM(o.total_amount)
FROM @EligibleUsers u
JOIN dbo.orders o
    ON o.user_id = u.user_id;
```

The table variable might contain 150,000 records.

Historically, a very small fixed estimate could make the optimizer prefer a repeated lookup strategy.

Under eligible SQL Server 2019+ deferred compilation, compilation of the consuming statement is delayed until the table variable has been populated.

The optimizer can then use its observed initial cardinality.

## **22.5 Deferred compilation diagram**

```
Declare table variable
         |
Populate table variable
         |
Actual cardinality becomes available
         |
Compile consuming statement
         |
Select physical operations
         |
Execute
```

Important limitations:

| Improvement                       | Remaining limitation                                        |
| --------------------------------- | ----------------------------------------------------------- |
| Better initial total row count    | No automatic full histogram for every table-variable column |
| Better downstream costing         | Data distribution may still be unknown                      |
| Eligible initial specialization   | Reused plans may encounter different future populations     |
| Avoids particular fixed estimates | Does not guarantee the best physical design                 |

## **22.6 Table variables versus temporary tables**

| Capability                   | Table variable                                    | SQL Server temporary table                 |
| ---------------------------- | ------------------------------------------------- | ------------------------------------------ |
| Typical use                  | Smaller intermediate relations                    | Broader staging requirements               |
| Deferred initial cardinality | Eligible modern versions                          | Separate applicable compilation behavior   |
| Ordinary column statistics   | Limited; no normal column distribution statistics | Supported                                  |
| Index design                 | Available through applicable definitions          | More flexible                              |
| Recompilation behavior       | Different                                         | Can recompile following applicable changes |
| Storage                      | Can use tempdb                                    | Uses tempdb                                |

Do not assume table variables are memory-only.

For a large, skewed intermediate relation, a temporary table with appropriate statistics and indexes can be more suitable.

## **22.7 PostgreSQL and MySQL alternatives**

Both engines support temporary-table staging, but their architecture differs.

PostgreSQL:

```
CREATE TEMP TABLE eligible_users AS
SELECT user_id
FROM users
WHERE country_code IN ('SG', 'MY')
  AND tier IN ('premium', 'enterprise');

CREATE INDEX ON eligible_users (user_id);

ANALYZE eligible_users;
```

MySQL:

```
CREATE TEMPORARY TABLE eligible_users
ENGINE = InnoDB
AS
SELECT user_id
FROM users
WHERE country_code IN ('SG', 'MY')
  AND tier IN ('premium', 'enterprise');

ALTER TABLE eligible_users
ADD PRIMARY KEY (user_id);
```

The later query can be optimized against the staged relation using the applicable metadata and statistics.

Staging introduces additional writes, index construction and materialization costs.

Use it when it resolves a meaningful optimization or intermediate-result problem.

# **23. SQL Server Query Store — historical execution intelligence**

Query Store is one of the most important production database-performance tools.

Traditional plan-cache DMVs describe currently retained information.

Query Store allows you to investigate historical queries, plans and aggregated runtime behavior beyond ordinary plan-cache eviction.

## **23.1 Plan cache versus Query Store**

| Plan cache                                 | Query Store                                          |
| ------------------------------------------ | ---------------------------------------------------- |
| Primarily supports current execution reuse | Supports historical performance investigation        |
| Volatile in-memory state                   | Persisted database-level repository                  |
| Entries can be evicted                     | Historical retention controlled by policy            |
| Cached plan statistics                     | Runtime statistics aggregated by intervals           |
| Current compiled plans                     | Historical plan records                              |
| Not designed as permanent history          | Designed for monitoring and regression investigation |

Query Store is not a complete trace of every individual execution.

Runtime measurements are aggregated, and collection depends on capture policy and operational state.

## **23.2 Internal Query Store architecture**

## **23.3 Inspect Query Store status**

```
SELECT
    actual_state_desc,
    desired_state_desc,

    current_storage_size_mb,
    max_storage_size_mb,

    interval_length_minutes,
    stale_query_threshold_days,

    query_capture_mode_desc,
    size_based_cleanup_mode_desc,

    readonly_reason

FROM sys.database_query_store_options;
```

Important distinction:

```
Desired state = READ_WRITE
Actual state  = READ_ONLY
```

This indicates that the configured desired behavior is not currently being achieved.

Investigate storage limits, errors and other documented read-only reasons.

## **23.4 Enable Query Store in a laboratory**

```
ALTER DATABASE YourLabDatabase
SET QUERY_STORE = ON;
```

```
ALTER DATABASE YourLabDatabase
SET QUERY_STORE (
    OPERATION_MODE = READ_WRITE,
    QUERY_CAPTURE_MODE = AUTO,
    MAX_STORAGE_SIZE_MB = 1024,
    INTERVAL_LENGTH_MINUTES = 15,
    CLEANUP_POLICY = (
        STALE_QUERY_THRESHOLD_DAYS = 30
    ),
    SIZE_BASED_CLEANUP_MODE = AUTO
);
```

These are illustrative settings, not universally appropriate production values.

A very high-throughput production workload may require different capture and storage policies.

## **23.5 Find expensive queries by cumulative CPU**

```
SELECT TOP (30)
    q.query_id,

    COUNT(DISTINCT p.plan_id)
        AS plan_count,

    SUM(rs.count_executions)
        AS executions,

    SUM(
        rs.avg_cpu_time * rs.count_executions
    ) / 1000000.0 AS total_cpu_seconds,

    SUM(
        rs.avg_duration * rs.count_executions
    ) / NULLIF(
        SUM(rs.count_executions), 0
    ) / 1000.0 AS weighted_avg_duration_ms,

    qt.query_sql_text

FROM sys.query_store_query q

JOIN sys.query_store_query_text qt
    ON qt.query_text_id = q.query_text_id

JOIN sys.query_store_plan p
    ON p.query_id = q.query_id

JOIN sys.query_store_runtime_stats rs
    ON rs.plan_id = p.plan_id

JOIN sys.query_store_runtime_stats_interval i
    ON i.runtime_stats_interval_id =
       rs.runtime_stats_interval_id

WHERE i.end_time >
      DATEADD(HOUR, -24, SYSDATETIMEOFFSET())

  AND rs.execution_type = 0

GROUP BY
    q.query_id,
    qt.query_sql_text

ORDER BY total_cpu_seconds DESC;
```

The displayed time conversions assume Query Store duration and CPU fields reported in microseconds.

The time filter selects intersecting runtime intervals, so interval-boundary measurements may include executions slightly outside the nominal 24-hour window.

## **23.6 Weighted average calculation**

Suppose two Query Store intervals contain:

| Interval | Executions | Average duration |
| -------- | ---------- | ---------------- |
| A        | 10,000     | 10 ms            |
| B        | 10         | 1,000 ms         |

Incorrect:

\\[ (10+1000)/2=505\text{ ms} \\]

Correct weighted average:

\\[ \frac{10000(10)+10(1000)}{10010} \approx10.989\text{ ms} \\]

Always weight interval averages by execution counts when aggregating them.

The unweighted average can produce an entirely misleading diagnosis.

## **23.7 Inspect historical plans for a query**

```
DECLARE @query_id BIGINT = 123;

SELECT
    p.query_id,
    p.plan_id,
    p.query_plan_hash,

    p.engine_version,
    p.compatibility_level,

    p.initial_compile_start_time,
    p.last_compile_start_time,

    p.count_compiles,
    p.avg_compile_duration,

    p.is_forced_plan,
    p.force_failure_count,
    p.last_force_failure_reason_desc,

    TRY_CONVERT(XML, p.query_plan)
        AS plan_xml

FROM sys.query_store_plan p

WHERE p.query_id = @query_id

ORDER BY p.initial_compile_start_time;
```

Replace `123` with the real Query Store query ID.

Query Store plan XML represents stored compiled-plan information. It is not ordinarily a full actual plan with every execution's actual row counts and runtime parameter values.

## **23.8 Compare historical plan performance**

```
DECLARE @query_id BIGINT = 123;

SELECT
    p.plan_id,
    i.start_time,
    i.end_time,

    SUM(rs.count_executions) AS executions,

    SUM(
        rs.avg_duration * rs.count_executions
    ) / NULLIF(
        SUM(rs.count_executions), 0
    ) / 1000.0 AS avg_duration_ms,

    SUM(
        rs.avg_cpu_time * rs.count_executions
    ) / NULLIF(
        SUM(rs.count_executions), 0
    ) / 1000.0 AS avg_cpu_ms,

    SUM(
        rs.avg_logical_io_reads
        * rs.count_executions
    ) / NULLIF(
        SUM(rs.count_executions), 0
    ) AS avg_logical_reads,

    MAX(rs.max_duration) / 1000.0
        AS max_duration_ms

FROM sys.query_store_plan p

JOIN sys.query_store_runtime_stats rs
    ON rs.plan_id = p.plan_id

JOIN sys.query_store_runtime_stats_interval i
    ON i.runtime_stats_interval_id =
       rs.runtime_stats_interval_id

WHERE p.query_id = @query_id
  AND rs.execution_type = 0

GROUP BY
    p.plan_id,
    i.start_time,
    i.end_time

ORDER BY
    i.start_time,
    p.plan_id;
```

For the active interval, multiple runtime statistics records may exist for the same plan and interval. Aggregating the applicable rows is important.

## **23.9 Query Store waits**

On supported versions:

```
DECLARE @query_id BIGINT = 123;

SELECT
    p.plan_id,
    w.wait_category_desc,

    SUM(w.total_query_wait_time_ms)
        AS total_wait_ms

FROM sys.query_store_wait_stats w

JOIN sys.query_store_plan p
    ON p.plan_id = w.plan_id

JOIN sys.query_store_runtime_stats_interval i
    ON i.runtime_stats_interval_id =
       w.runtime_stats_interval_id

WHERE p.query_id = @query_id
  AND w.execution_type = 0
  AND i.end_time >
      DATEADD(HOUR, -24, SYSDATETIMEOFFSET())

GROUP BY
    p.plan_id,
    w.wait_category_desc

ORDER BY total_wait_ms DESC;
```

Query Store provides historical wait-category information in SQL Server 2017 and later.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



This helps distinguish plan changes from resource problems.

For example:

| Evidence                                 | Investigation                  |
| ---------------------------------------- | ------------------------------ |
| CPU and reads increased with new plan    | More physical execution work   |
| Lock waits increased without plan change | Blocking or concurrency        |
| Memory-related waits increased           | Grant pressure                 |
| Parallel-related waits increased         | DOP, skew or exchange behavior |
| Buffer I/O waits increased               | Storage or cache behavior      |

Do not treat summed wait time as necessarily equivalent to elapsed time, especially for parallel execution.

# **24. Plan regression detection and plan forcing**

## **24.1 What is a plan regression?**

A plan regression occurs when a newly selected execution strategy performs materially worse than a previous strategy under comparable workload conditions.

Suppose:

```
Query ID: 123

Previous plan: 41
New plan:      78
```

Historical performance:

| Metric           | Plan 41    | Plan 78    |
| ---------------- | ---------- | ---------- |
| Average duration | 25 ms      | 2,400 ms   |
| Average CPU      | 18 ms      | 1,800 ms   |
| Logical reads    | 120        | 180,000    |
| Actual workload  | Comparable | Comparable |

The new plan appears materially less efficient.

Regression factor:

\\[ 2400/25=96\times \\]

But comparable workloads are essential to this conclusion.

A new PSP variant handling enterprise customers should not be declared a regression merely because it is slower than a variant handling ordinary customers.

## **24.2 Historical timeline**

### **Illustrative production plan regression**

0 ms750 ms1.5K ms2.2K ms3K ms09:0009:1509:3009:4510:0010:1510:3010:4511:0011:15

Before regression

# **25 ms**

During regression

# **2.4 s**

Illustrative regression factor

# **96×**

After containment

# **25–28 ms**

Example incident: Plan 78 replaces Plan 41 near 10:00; validated containment restores the earlier strategy near 10:45.

## **24.3 Find queries with multiple historical plans**

```
SELECT TOP (50)
    q.query_id,
    COUNT(*) AS plan_count,
    MAX(p.last_compile_start_time)
        AS latest_compile_time,
    qt.query_sql_text

FROM sys.query_store_query q

JOIN sys.query_store_query_text qt
    ON qt.query_text_id = q.query_text_id

JOIN sys.query_store_plan p
    ON p.query_id = q.query_id

GROUP BY
    q.query_id,
    qt.query_sql_text

HAVING COUNT(*) > 1

ORDER BY
    plan_count DESC,
    latest_compile_time DESC;
```

A high plan count is not automatically a regression.

It is an investigation starting point.

## **24.4 Force a previously validated plan**

```
EXEC sys.sp_query_store_force_plan
    @query_id = 123,
    @plan_id = 41;
```

This instructs SQL Server to attempt to reproduce the selected plan for the applicable query.

It does not guarantee that every future execution will reproduce precisely the same physical characteristics.

Forcing can fail because of schema changes, unavailable access paths or other optimizer restrictions. Inspect the documented forcing status and failure reason.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **24.5 Verify forcing**

```
SELECT
    query_id,
    plan_id,

    is_forced_plan,

    force_failure_count,
    last_force_failure_reason_desc

FROM sys.query_store_plan

WHERE query_id = 123;
```

Then execute representative requests and inspect actual plans.

Do not infer successful operational containment simply because `is_forced_plan = 1`.

That property indicates the configured forcing state. Runtime validation is still required.

## **24.6 Remove forcing**

```
EXEC sys.sp_query_store_unforce_plan
    @query_id = 123,
    @plan_id = 41;
```

Plan forcing should have an explicit rollback mechanism.

## **24.7 Query Store hints**

Query Store hints allow applicable query hints to be attached to a query without changing its application SQL text.

Example:

```
EXEC sys.sp_query_store_set_hints
    @query_id = 123,
    @query_hints = N'OPTION (MAXDOP 4)';
```

Another controlled alternative:

```
EXEC sys.sp_query_store_set_hints
    @query_id = 123,
    @query_hints =
        N'OPTION (OPTIMIZE FOR UNKNOWN)';
```

Inspect:

```
SELECT *
FROM sys.query_store_query_hints
WHERE query_id = 123;
```

Remove:

```
EXEC sys.sp_query_store_clear_hints
    @query_id = 123;
```

Use supported hints and verify compatibility with existing query behavior.

## **24.8 Automatic plan correction**

Applicable SQL Server configurations support automatic tuning with last-good-plan correction.

For a dedicated test environment:

```
ALTER DATABASE YourLabDatabase
SET AUTOMATIC_TUNING (
    FORCE_LAST_GOOD_PLAN = ON
);
```

Inspect:

```
SELECT
    name,
    desired_state_desc,
    actual_state_desc,
    reason_desc
FROM sys.database_automatic_tuning_options;
```

And:

```
SELECT *
FROM sys.dm_db_tuning_recommendations;
```

Automatic plan correction can help contain eligible regressions by restoring a previously preferable strategy and evaluating subsequent behavior.

It is not a substitute for understanding the underlying workload.

## **24.9 Plan forcing versus root-cause correction**

Plan forcing can be valuable during an incident because it may provide relatively fast containment.

The long-term solution is usually to address why normal optimization generated an unsuitable strategy.

# **25. Cache pollution and compilation storms**

These problems become especially important in large OLTP applications, banking platforms, payment systems and multi-tenant architectures.

## **25.1 Ad hoc cache pollution**

Suppose an application generates:

```
SELECT ... WHERE account_id = 1
SELECT ... WHERE account_id = 2
SELECT ... WHERE account_id = 3
...
```

Each statement contains a different literal.

If these produce independent full cached plans, the memory impact can be substantial.

Assume:

```
Distinct cached plans: 100,000
Average plan size:      48 KiB
```

Total modeled memory:

\\[ 100,000\times48=4,800,000\text{ KiB} \\]

\\[ 4,800,000/1024/1024 \approx4.58\text{ GiB} \\]

A significant amount of server memory may be retained for plans that have little reuse value.

## **25.2 Optimize for ad hoc workloads**

Inspect:

```
SELECT
    name,
    value,
    value_in_use
FROM sys.configurations
WHERE name =
      'optimize for ad hoc workloads';
```

When enabled, applicable first-use ad hoc batches can retain smaller compiled-plan stubs rather than full plans.

A subsequent matching execution can promote the entry to a full cached plan.

This can reduce memory consumption associated with one-time ad hoc queries.

It does not eliminate their initial compilation work.

The option is instance-wide. Assess the workload impact before enabling it, and understand that existing cached entries are not automatically transformed into stubs.

## **25.3 Compilation storm**

Suppose an application has 2,000 requests per second.

After cache invalidation, its compilation rate temporarily increases from 20 to 1,500 compilations per second.

Average compilation CPU:

```
12 ms per compilation
```

Normal compilation CPU demand:

\\[ 20\times12/1000=0.24 \\]

Storm demand:

\\[ 1500\times12/1000=18 \\]

The difference is 17.76 CPU-equivalents, before accounting for actual query execution.

05101520NormalCompilation storm

Potential causes include mass invalidation, deployment changes, excessive ad hoc SQL and inappropriate broad cache clearing.

## **25.4 Monitor SQL Server compilation counters**

```
SELECT
    object_name,
    counter_name,
    instance_name,
    cntr_value,
    cntr_type

FROM sys.dm_os_performance_counters

WHERE counter_name IN (
    'Batch Requests/sec',
    'SQL Compilations/sec',
    'SQL Re-Compilations/sec'
);
```

For rate counters backed by cumulative DMV values, take two samples and calculate deltas over a measured interval.

Do not treat every `cntr_value` as an already calculated instantaneous rate.

## **25.5 Diagnose high compilation activity**

Investigate:

| Evidence                                    | Possible cause                                  |
| ------------------------------------------- | ----------------------------------------------- |
| High compilations and many single-use plans | Literal ad hoc SQL                              |
| High recompilations                         | Explicit recompilation or invalidation          |
| High CompileCPU                             | Complex optimizer search                        |
| Many plans for one logical shape            | Context differences or excessive specialization |
| Sudden cache-size reduction                 | Eviction or invalidation                        |
| Compilation memory waits                    | Too many expensive concurrent compilations      |

Compilation memory pressure can contribute to `RESOURCE_SEMAPHORE_QUERY_COMPILE` waits.

This differs from ordinary query execution memory-grant pressure associated with `RESOURCE_SEMAPHORE`.

## **25.6 PostgreSQL connection-pool effects**

Prepared statements are generally scoped to server connections.

A connection pool that frequently creates or discards database connections may reduce preparation and generic-plan reuse benefits.

A large pool can also retain many independent prepared-statement instances.

Driver and pool behavior must be considered together.

For example:

```
100 server connections
200 prepared statements per connection
```

Potentially:

\\[ 100\times200=20,000 \\]

session-local prepared-statement instances.

This does not imply that all 20,000 have retained generic physical plans.

## **25.7 Production anti-pattern: clear the entire cache**

SQL Server commands such as a broad:

```
DBCC FREEPROCCACHE;
```

can invalidate valuable cached-plan state across many unrelated queries.

This may:

- Trigger widespread compilation.
- Increase CPU demand.
- Change the parameter used during each new compilation.
- Destroy useful diagnostic evidence.
- Cause additional plan regressions.

Use targeted procedures, statement experiments and Query Store investigation instead whenever possible.

A query becoming faster after broad cache clearing does not establish a durable solution.

# **26. Complete before-and-after optimization investigations**

We will now combine plan reuse, parameter sensitivity, adaptive processing and runtime evidence in complete diagnostic scenarios.

All execution-plan fragments, timings and resource measurements in these scenarios are illustrative, not live database benchmarks.

## **26.1 SQL Server case study — enterprise customer causes plan instability**

### **Original procedure**

```
CREATE OR ALTER PROCEDURE dbo.GetOrderRevenue
    @user_id BIGINT
AS
BEGIN
    SELECT SUM(total_amount) AS revenue
    FROM dbo.orders
    WHERE user_id = @user_id;
END;
```

Existing noncovering index:

```
CREATE INDEX IX_orders_user_id
ON dbo.orders (user_id);
```

Assume ordinary customers have ten orders, while enterprise customer 999999 has two million.

### **Before optimization**

The procedure compiles for customer 1001.

```
Stream Aggregate
  └─ Nested Loops
       ├─ Index Seek
       │    Estimated rows: 10
       │    Actual rows: 2,000,000
       │
       └─ Key Lookup
            Actual executions: 2,000,000
```

Actual-plan parameters:

```
ParameterCompiledValue: 1001
ParameterRuntimeValue:  999999
```

Investigation evidence:

| Metric         | Ordinary customer | Enterprise customer |
| -------------- | ----------------- | ------------------- |
| Estimated rows | 10                | 10                  |
| Actual rows    | 10                | 2M                  |
| Logical reads  | 35                | 6M                  |
| CPU            | 1 ms              | 28,000 ms           |
| Elapsed        | 2 ms              | 32,000 ms           |

The root cause is not simply that Key Lookup is an expensive operator. The problem is that a small-value access strategy is reused for a large-value workload.

### **Diagnostic alternative**

```
EXEC dbo.GetOrderRevenue
    @user_id = 999999
WITH RECOMPILE;
```

Suppose the recompiled plan chooses a broad scan and completes in 2.5 seconds.

This establishes that a different physical strategy can improve the large-value execution.

### **Structural correction**

Create a covering access path if appropriate for the broader workload:

```
CREATE INDEX IX_orders_user_amount
ON dbo.orders (user_id)
INCLUDE (total_amount);
```

Potential after-plan:

```
Stream Aggregate

  └─ Index Seek
       IX_orders_user_amount

       Seek Predicate:
           user_id = @user_id

       Actual rows: 2,000,000
```

Two million matching index entries still need to be processed.

However, the two million base-row lookups may no longer be necessary.

### **Candidate PSP optimization**

On an eligible SQL Server 2022+ configuration, allow PSP to determine whether different value ranges warrant different reusable plans.

A covering index can also make the workload less sensitive to parameter differences, potentially reducing the need for multiple variants.

### **Compare alternatives**

| Strategy                         | Ordinary elapsed | Enterprise elapsed | Reuse behavior                   |
| -------------------------------- | ---------------- | ------------------ | -------------------------------- |
| Original small-value plan        | 2 ms             | 32 s               | Single cached plan               |
| Statement RECOMPILE              | 5 ms             | 2.5 s              | Repeated compilation             |
| Covering index                   | 2 ms             | 900 ms             | Potentially robust reusable plan |
| Eligible PSP                     | 2 ms             | 2.5 s              | Multiple variants                |
| Covering index plus eligible PSP | 2 ms             | 800 ms             | Specialized where useful         |

Constructed measurements showing different possible optimization mechanisms.

The strongest engineering correction may be a physical design that makes both workload extremes efficient, rather than relying exclusively on recompilation.

## **26.2 SQL Server case study — optional-search regression**

### **Before**

```
SELECT SUM(total_amount)
FROM dbo.orders
WHERE user_id = @user_id
   OR @user_id IS NULL;
```

Illustrative reusable plan:

```
Stream Aggregate

  └─ Clustered Index Scan
       Predicate:
         user_id = @user_id
         OR @user_id IS NULL
```

For a non-NULL ordinary user:

```
Rows read:     50,000,000
Rows returned:         10
```

Read amplification:

\\[ 50M/10=5,000,000 \\]

### **Traditional correction**

Separate the query shapes using parameterized dynamic SQL or explicit branches.

### **SQL Server 2025 alternative**

Allow eligible OPPO optimization under compatibility level 170.

Potential variants:

```
NULL variant:
    Broad scan
       → Aggregate

Non-NULL variant:
    Targeted index access
       → Aggregate
```

| Metric                     | Before   | Non-NULL specialized variant |
| -------------------------- | -------- | ---------------------------- |
| Matching rows              | 10       | 10                           |
| Candidate records examined | 50M      | Approximately 10             |
| Illustrative elapsed       | 4,000 ms | 2 ms                         |

The NULL request still requires broad processing unless a suitable summary or other physical optimization exists.

OPPO cannot make an inherently all-orders calculation equivalent to a point lookup.

## **26.3 PostgreSQL case study — generic plan unsuitable for a hot customer**

### **Original prepared statement**

```
PREPARE customer_total(BIGINT) AS
SELECT SUM(total_amount)
FROM orders
WHERE user_id = $1;
```

### **Generic-plan evidence**

```
Aggregate

  -> Index Scan using idx_orders_user_id

       Index Cond: (user_id = $1)

       Estimated rows: 10
       Actual rows: 2000000

Planning Time: 0.050 ms
Execution Time: 28000.000 ms
```

### **Custom-plan alternative**

```
BEGIN;

SET LOCAL plan_cache_mode = force_custom_plan;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
EXECUTE customer_total(999999);

ROLLBACK;
```

Potential after-plan:

```
Finalize Aggregate
  -> Gather
       -> Partial Aggregate
            -> Parallel Seq Scan on orders

                 Filter:
                   (user_id = '999999'::bigint)

Planning Time: 0.600 ms
Execution Time: 2600.000 ms
```

### **Comparison**

| Metric                     | Generic      | Custom     |
| -------------------------- | ------------ | ---------- |
| Planning time              | 0.05 ms      | 0.6 ms     |
| Execution time             | 28,000 ms    | 2,600 ms   |
| Combined illustrative time | 28,000.05 ms | 2,600.6 ms |

The additional 0.55 ms of planning is negligible relative to the approximately 25.4-second execution improvement.

The production correction may involve targeted custom planning, a more robust covering index or a query shape suited to the workload distribution.

Do not automatically configure every application session to use custom plans.

## **26.4 MySQL case study — prepared statement with expensive large-value access**

### **Original prepared statement**

```
PREPARE customer_total FROM
    'SELECT SUM(total_amount)
     FROM orders
     WHERE user_id = ?';

SET @uid = 999999;

EXECUTE customer_total USING @uid;
```

Performance investigation:

```
EXPLAIN ANALYZE
SELECT SUM(total_amount)
FROM orders
WHERE user_id = 999999;
```

Illustrative plan:

```
-> Aggregate: sum(total_amount)

    -> Index lookup on orders
       using idx_orders_user_id

       (actual rows=2000000 loops=1)
```

The noncovering secondary index can require substantial clustered-index record retrieval.

### **Structural improvement**

```
CREATE INDEX idx_orders_user_amount
ON orders (user_id, total_amount);
```

Potential after-plan:

```
-> Aggregate: sum(total_amount)

    -> Covering index lookup on orders
       using idx_orders_user_amount

       (actual rows=2000000 loops=1)
```

The query may still process two million matching entries.

But covering access can eliminate substantial base-row retrieval.

### **Comparison**

| Metric                  | Before                  | After                            |
| ----------------------- | ----------------------- | -------------------------------- |
| Matching orders         | 2M                      | 2M                               |
| Access                  | Noncovering index       | Covering index                   |
| Clustered-row retrieval | Potentially substantial | Largely avoided for covered data |
| Illustrative elapsed    | 18 s                    | 1.4 s                            |

Inspect Optimizer Trace, actual iterator statistics and prepared-statement reprepare counters.

The appropriate diagnosis here is expensive physical access for a large-value workload, not an assumption of SQL Server-style first-parameter plan reuse.

# **27. Complete six-table anchor-query investigation**

We now return to the database used throughout our SQL execution-performance course.

| Relation    | Records |
| ----------- | ------- |
| users       | 5M      |
| orders      | 50M     |
| order_items | 150M    |
| products    | 500K    |
| reviews     | 20M     |
| categories  | 5K      |

## **27.1 Parameter-sensitive reporting query**

Consider a parameterized SQL Server reporting procedure:

```
CREATE OR ALTER PROCEDURE dbo.GetCategoryPerformance
    @country_code CHAR(2),
    @tier VARCHAR(20),
    @from_date DATETIME2
AS
BEGIN
    SET NOCOUNT ON;

    SELECT TOP (5)
        c.category_id,
        c.name AS category_name,

        COUNT(DISTINCT o.user_id)
            AS unique_buyers,

        SUM(oi.quantity * oi.unit_price)
            AS total_revenue,

        AVG(CAST(r.rating AS DECIMAL(20,6)))
            AS avg_rating,

        COUNT(DISTINCT oi.product_id)
            AS products_sold

    FROM dbo.order_items oi

    JOIN dbo.orders o
        ON o.order_id = oi.order_id

    JOIN dbo.users u
        ON u.user_id = o.user_id

    JOIN dbo.products p
        ON p.product_id = oi.product_id

    JOIN dbo.categories c
        ON c.category_id = p.category_id

    JOIN dbo.reviews r
        ON r.product_id = oi.product_id

    WHERE o.status = 'completed'
      AND o.created_at >= @from_date
      AND u.country_code = @country_code
      AND u.tier = @tier
      AND p.is_published = 1

    GROUP BY
        c.category_id,
        c.name

    HAVING
        AVG(CAST(r.rating AS DECIMAL(20,6))) > 4.0

    ORDER BY
        total_revenue DESC,
        c.category_id;
END;
```

This is a parameterized adaptation of our established anchor query, using one country and one tier per invocation to illustrate plan sensitivity.

It retains the original query's problematic review-weighted revenue semantics so we can distinguish physical optimization from business correction.

## **27.2 Three different workload classes**

| Parameter combination        | Eligible users | Orders  | Order items | Review-joined rows |
| ---------------------------- | -------------- | ------- | ----------- | ------------------ |
| Small market, short period   | 300            | 1,200   | 3,600       | 144,000            |
| Medium market, medium period | 25,000         | 100,000 | 300,000     | 12M                |
| Large market, long period    | 150,000        | 600,000 | 1.8M        | 72M                |

Assume 40 matching reviews per qualifying item for this teaching model.

A reusable strategy compiled for the first class may be unsuitable for the third.

## **27.3 Before — cached small-market plan**

```
Top
  └─ Sort
       └─ Aggregate
            └─ Sort
                 Spill to tempdb

                 └─ Nested Loops
                      Estimated rows: 144,000
                      Actual rows: 72,000,000

                      ├─ Eligible sales subtree
                      │    Estimated rows: 3,600
                      │    Actual rows: 1,800,000
                      │
                      └─ Reviews index access
                           Estimated per lookup: 40
                           Actual average: 40
                           Actual executions: 1,800,000
```

Calculate the cardinality error:

\\[ 72M/144,000=500\times \\]

Unlike our Lesson 08 example containing both an inherited and additional review fan-out estimation error, this scenario deliberately keeps estimated per-item review multiplicity accurate.

The 500-fold error comes from the cached workload assumptions.

## **27.4 Multiple interacting failures**

One bad reuse decision can affect:

- Join ordering.
- Repeated index access.
- Memory grants.
- Spill behavior.
- Parallelism.
- Concurrent workload availability.

## **27.5 Investigate each adaptive mechanism**

| Feature               | Potential contribution                                                    |
| --------------------- | ------------------------------------------------------------------------- |
| PSP                   | Different reusable strategies for eligible country/tier distributions     |
| OPPO                  | Separate optional-filter states if the procedure uses optional predicates |
| Adaptive Join         | Runtime choice between eligible join algorithms                           |
| Memory Grant Feedback | Adjust future workspace grants                                            |
| CE Feedback           | Correct supported repeated estimation assumptions                         |
| DOP Feedback          | Improve effective parallelism for repeated queries                        |
| Query Store           | Historical comparison and validated containment                           |

Notice what is missing from this table.

None of these features necessarily eliminates the 72 million logical item-review combinations.

That requires a relational transformation.

## **27.6 Factorize the review join**

SQL Server-compatible mathematical factorization:

```
WITH review_stats AS
(
    SELECT
        product_id,

        COUNT_BIG(*) AS review_count,

        COUNT_BIG(rating) AS rating_count,

        SUM(CAST(rating AS DECIMAL(20,6)))
            AS rating_sum

    FROM dbo.reviews

    GROUP BY product_id
)
SELECT TOP (5)
    c.category_id,
    c.name AS category_name,

    COUNT(DISTINCT o.user_id)
        AS unique_buyers,

    SUM(
        CAST(
            oi.quantity * oi.unit_price
            AS DECIMAL(28,6)
        ) * rs.review_count
    ) AS total_revenue,

    SUM(rs.rating_sum)
        / NULLIF(SUM(rs.rating_count), 0)
        AS avg_rating,

    COUNT(DISTINCT oi.product_id)
        AS products_sold

FROM dbo.order_items oi

JOIN dbo.orders o
    ON o.order_id = oi.order_id

JOIN dbo.users u
    ON u.user_id = o.user_id

JOIN dbo.products p
    ON p.product_id = oi.product_id

JOIN dbo.categories c
    ON c.category_id = p.category_id

JOIN review_stats rs
    ON rs.product_id = oi.product_id

WHERE o.status = 'completed'
  AND o.created_at >= @from_date
  AND u.country_code = @country_code
  AND u.tier = @tier
  AND p.is_published = 1

GROUP BY
    c.category_id,
    c.name

HAVING
    SUM(rs.rating_sum)
        / NULLIF(SUM(rs.rating_count), 0) > 4.0

ORDER BY
    total_revenue DESC,
    c.category_id;
```

Execute this inside the original parameter declaration or procedure context.

For production equivalence, verify numeric type propagation and overflow limits. SQL Server decimal multiplication, division and SUM have specific precision and scale rules, so the casts must be adapted to the actual schema and required financial precision.

The transformation reduces the affected downstream join cardinality:

\\[ 72M/1.8M=40\times \\]

There is additional work to construct the review summaries.

## **27.7 Cross-engine preparation**

### **PostgreSQL**

Use the corresponding factorized query with PostgreSQL syntax:

```
PREPARE category_performance
    (CHAR(2), VARCHAR(20), TIMESTAMP) AS

SELECT
    c.category_id,
    c.name,
    COUNT(DISTINCT o.user_id)
        AS unique_buyers,

    SUM(oi.quantity * oi.unit_price)
        AS total_revenue,

    AVG(r.rating) AS avg_rating,

    COUNT(DISTINCT oi.product_id)
        AS products_sold

FROM order_items oi

JOIN orders o
    ON o.order_id = oi.order_id

JOIN users u
    ON u.user_id = o.user_id

JOIN products p
    ON p.product_id = oi.product_id

JOIN categories c
    ON c.category_id = p.category_id

JOIN reviews r
    ON r.product_id = oi.product_id

WHERE o.status = 'completed'
  AND u.country_code = $1
  AND u.tier = $2
  AND o.created_at >= $3
  AND p.is_published = TRUE

GROUP BY c.category_id, c.name

HAVING AVG(r.rating) > 4.0

ORDER BY total_revenue DESC, c.category_id

LIMIT 5;
```

The prepared definition above is the unfactorized baseline. Apply the review-summary transformation separately to create the factorized comparison.

Test:

```
BEGIN;

SET LOCAL plan_cache_mode = force_custom_plan;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
EXECUTE category_performance(
    'SG',
    'premium',
    '2026-09-06 00:00:00'
);

ROLLBACK;
```

Repeat using `force_generic_plan`.

Use several known parameter distributions rather than a single country/tier combination.

### **MySQL**

Use the same logical query with:

```
? parameters
LIMIT 5
Applicable BOOLEAN/TINYINT conditions
```

Prepare it through SQL PREPARE or the application driver's server-side preparation interface.

Investigate actual value-specific access and Optimizer Trace rather than imposing PostgreSQL's custom/generic terminology.

## **27.8 Optimization hierarchy**

| Strategy                      | What it addresses                                |
| ----------------------------- | ------------------------------------------------ |
| Fresh and relevant statistics | Estimation information                           |
| PSP or custom planning        | Parameter-specific physical strategy             |
| Covering indexes              | Repeated base-row retrieval                      |
| Memory feedback               | Workspace mismatch                               |
| Adaptive Join                 | Eligible runtime join choice                     |
| DOP feedback                  | Parallel-resource efficiency                     |
| Review factorization          | Excessive relational work                        |
| Correct business aggregation  | Inflated revenue and unintended rating weighting |

## **27.9 Illustrative progression**

0 s50 s100 s150 s200 sUnsuitable cached planSpecialized planWorkspace improvementFactorized queryCombined tuning

The modeled combined improvement is:

\\[ 180/6=30\times \\]

This is not a guaranteed performance result.

The important point is that reducing required work and improving the plan used to execute that work are separate and complementary optimizations.

# **28. Practical laboratories**

The laboratories below are designed to reproduce plan reuse, parameter-dependent workload variation and applicable adaptive behavior.

Use SQL Server Developer Edition or another appropriately licensed test instance, PostgreSQL and MySQL disposable databases.

There is no knowledge assessment.

## **28.1 Laboratory dataset**

Create a one-million-row relation with deliberately skewed customer IDs.

| Population                     | Records   |
| ------------------------------ | --------- |
| Hot customer ID 1              | 400,000   |
| Ordinary customer IDs 2–10,001 | 600,000   |
| Records per ordinary customer  | 60        |
| Total records                  | 1,000,000 |

This gives the hot customer approximately 6,667 times as many matching rows as an ordinary customer.

### **Portable table definition**

```
CREATE TABLE lab_cache_orders
(
    order_id BIGINT NOT NULL PRIMARY KEY,

    customer_id INT NOT NULL,

    status VARCHAR(20) NOT NULL,

    amount DECIMAL(14,2) NOT NULL,

    created_at DATE NOT NULL,

    payload VARCHAR(200) NOT NULL
);
```

Create the following initially noncovering index:

```
CREATE INDEX idx_lab_cache_customer
ON lab_cache_orders (customer_id);
```

### **PostgreSQL generator**

```
INSERT INTO lab_cache_orders

SELECT
    n,

    CASE
        WHEN n <= 400000 THEN 1
        ELSE 2 + (n % 10000)
    END,

    CASE
        WHEN n % 10 < 7 THEN 'completed'
        ELSE 'pending'
    END,

    (n % 10000) / 10.0,

    DATE '2026-01-01' + (n % 300),

    REPEAT('X', 200)

FROM generate_series(1, 1000000) AS g(n);

ANALYZE lab_cache_orders;
```

### **SQL Server generator**

```
;WITH digits AS
(
    SELECT n
    FROM (
        VALUES
        (0),(1),(2),(3),(4),
        (5),(6),(7),(8),(9)
    ) AS d(n)
),
numbers AS
(
    SELECT
        ROW_NUMBER() OVER (
            ORDER BY (SELECT NULL)
        ) AS n

    FROM digits a
    CROSS JOIN digits b
    CROSS JOIN digits c
    CROSS JOIN digits d
    CROSS JOIN digits e
    CROSS JOIN digits f
)
INSERT INTO dbo.lab_cache_orders

SELECT
    n,

    CASE
        WHEN n <= 400000 THEN 1
        ELSE 2 + (n % 10000)
    END,

    CASE
        WHEN n % 10 < 7 THEN 'completed'
        ELSE 'pending'
    END,

    (n % 10000) / 10.0,

    DATEADD(
        DAY,
        CAST(n % 300 AS INT),
        CAST('2026-01-01' AS DATE)
    ),

    REPLICATE('X', 200)

FROM numbers;

UPDATE STATISTICS dbo.lab_cache_orders
WITH FULLSCAN;
```

### **MySQL generator**

```
INSERT INTO lab_cache_orders

WITH digits AS
(
    SELECT 0 AS n UNION ALL
    SELECT 1 UNION ALL
    SELECT 2 UNION ALL
    SELECT 3 UNION ALL
    SELECT 4 UNION ALL
    SELECT 5 UNION ALL
    SELECT 6 UNION ALL
    SELECT 7 UNION ALL
    SELECT 8 UNION ALL
    SELECT 9
),
numbers AS
(
    SELECT
        1 + a.n
        + 10 * b.n
        + 100 * c.n
        + 1000 * d.n
        + 10000 * e.n
        + 100000 * f.n AS n

    FROM digits a
    CROSS JOIN digits b
    CROSS JOIN digits c
    CROSS JOIN digits d
    CROSS JOIN digits e
    CROSS JOIN digits f
)
SELECT
    n,

    CASE
        WHEN n <= 400000 THEN 1
        ELSE 2 + MOD(n, 10000)
    END,

    CASE
        WHEN MOD(n, 10) < 7 THEN 'completed'
        ELSE 'pending'
    END,

    MOD(n, 10000) / 10.0,

    DATE_ADD(
        '2026-01-01',
        INTERVAL (MOD(n, 300)) DAY
    ),

    REPEAT('X', 200)

FROM numbers;

ANALYZE TABLE lab_cache_orders;
```

## **28.2 Verify exact laboratory distribution**

```
SELECT COUNT(*) AS total_rows
FROM lab_cache_orders;
```

```
SELECT
    customer_id,
    COUNT(*) AS matching_orders,
    SUM(amount) AS total_amount
FROM lab_cache_orders
WHERE customer_id IN (1, 100)
GROUP BY customer_id;
```

Expected values derived from the generators:

| Customer | Records | SUM(amount)    |
| -------- | ------- | -------------- |
| 1        | 400,000 | 199,980,000.00 |
| 100      | 60      | 588.00         |

Also verify:

```
SELECT
    COUNT(DISTINCT customer_id)
        AS distinct_customers
FROM lab_cache_orders;
```

Expected distinct customers: 10,001.

The intentionally wide payload makes noncovering base-row access potentially more expensive.

Actual table and index sizes depend on storage-engine representation and compression.

## **Laboratory 01 — SQL Server plan cache inspection**

**Objective:** Observe cached object types, cache use and plan identity.

Execute:

```
EXEC sys.sp_executesql
    N'SELECT SUM(amount)
      FROM dbo.lab_cache_orders
      WHERE customer_id = @cid;',
    N'@cid INT',
    @cid = 100;
```

Repeat with values 101 and 102 while keeping the statement and declaration identical.

Inspect:

```
SELECT
    cp.objtype,
    cp.cacheobjtype,
    cp.usecounts,
    cp.size_in_bytes,
    cp.plan_handle,
    st.text

FROM sys.dm_exec_cached_plans cp

CROSS APPLY
    sys.dm_exec_sql_text(cp.plan_handle) st

WHERE st.text LIKE
      '%FROM dbo.lab_cache_orders%';
```

Compare with several literal statements.

Expected outcome: observe applicable differences between explicit parameterization and literal-specific cached entries.

Automatic parameterization can affect the result, so do not assume each literal necessarily creates a separate full plan.

## **Laboratory 02 — SQL Server reproduce traditional parameter sniffing**

Create a procedure that disables PSP for this particular controlled experiment on an applicable SQL Server 2022+ version.

```
CREATE OR ALTER PROCEDURE dbo.LabCustomerTotal
    @cid INT
AS
BEGIN
    SELECT SUM(amount) AS revenue
    FROM dbo.lab_cache_orders
    WHERE customer_id = @cid
    OPTION (
        USE HINT(
            'DISABLE_PARAMETER_SENSITIVE_PLAN_OPTIMIZATION'
        )
    );
END;
```

For older versions without PSP, omit the hint.

Mark the laboratory procedure for recompilation:

```
EXEC sys.sp_recompile
    N'dbo.LabCustomerTotal';
```

Execute the ordinary customer first:

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
SET STATISTICS XML ON;

EXEC dbo.LabCustomerTotal @cid = 100;

EXEC dbo.LabCustomerTotal @cid = 1;

SET STATISTICS XML OFF;
SET STATISTICS TIME OFF;
SET STATISTICS IO OFF;
```

Inspect:

```
ParameterCompiledValue
ParameterRuntimeValue
Estimated Number of Rows
Actual Number of Rows
Actual Number of Executions
Key Lookup
Clustered Index Scan
Logical reads
```

Record:

| Metric                    | Ordinary value | Hot value |
| ------------------------- | -------------- | --------- |
| Compiled parameter        |                |           |
| Runtime parameter         | 100            | 1         |
| Actual qualifying rows    | 60             | 400,000   |
| Estimated qualifying rows |                |           |
| Access path               |                |           |
| CPU                       |                |           |
| Logical reads             |                |           |
| Elapsed                   |                |           |

The optimizer is not guaranteed to choose a lookup plan. If the plan remains robust, inspect why.

## **Laboratory 03 — Reverse the compilation parameter**

```
EXEC sys.sp_recompile
    N'dbo.LabCustomerTotal';

EXEC dbo.LabCustomerTotal @cid = 1;

EXEC dbo.LabCustomerTotal @cid = 100;
```

Compare with Laboratory 02.

Expected learning outcome: compilation order can determine which workload class benefits from the reused plan.

Do not clear the instance-wide plan cache.

## **Laboratory 04 — RECOMPILE versus OPTIMIZE FOR UNKNOWN**

Run three alternatives with the same actual parameter.

```
DECLARE @cid INT = 1;

SELECT SUM(amount)
FROM dbo.lab_cache_orders
WHERE customer_id = @cid
OPTION (RECOMPILE);
```

```
DECLARE @cid INT = 1;

SELECT SUM(amount)
FROM dbo.lab_cache_orders
WHERE customer_id = @cid
OPTION (OPTIMIZE FOR UNKNOWN);
```

Then compare with the cached stored procedure.

Repeat each statement using customer 100.

| Alternative          | Ordinary elapsed | Hot elapsed | Compile CPU | Logical reads |
| -------------------- | ---------------- | ----------- | ----------- | ------------- |
| Cached plan          |                  |             |             |               |
| RECOMPILE            |                  |             |             |               |
| OPTIMIZE FOR UNKNOWN |                  |             |             |               |

Expected learning outcome: generalized estimates and value-specific estimates solve different problems.

## **Laboratory 05 — SQL Server PSP investigation**

Requirements: SQL Server 2022 or later and applicable compatibility level 160 or higher.

Create a separate procedure without the PSP-disable hint:

```
CREATE OR ALTER PROCEDURE dbo.LabCustomerTotalPSP
    @cid INT
AS
BEGIN
    SELECT SUM(amount) AS revenue
    FROM dbo.lab_cache_orders
    WHERE customer_id = @cid;
END;
```

Execute different workload classes:

```
EXEC dbo.LabCustomerTotalPSP @cid = 100;

EXEC dbo.LabCustomerTotalPSP @cid = 1;

EXEC dbo.LabCustomerTotalPSP @cid = 200;

EXEC dbo.LabCustomerTotalPSP @cid = 1;
```

Inspect actual execution plans and Query Store.

```
SELECT *
FROM sys.query_store_query_variant;
```

Look for dispatcher and query-variant information.

If PSP is not selected:

- Verify compatibility level.
- Verify feature configuration.
- Verify parameter sniffing is enabled.
- Inspect relevant statistics.
- Investigate applicable skip-reason events.

A two-bucket or single-plan outcome is valid if that is what the optimizer considers economical.

## **Laboratory 06 — SQL Server OPPO investigation**

Requirements: SQL Server 2025 and applicable compatibility level 170.

```
CREATE OR ALTER PROCEDURE dbo.LabOptionalCustomer
    @cid INT = NULL
AS
BEGIN
    SELECT SUM(amount)
    FROM dbo.lab_cache_orders
    WHERE customer_id = @cid
       OR @cid IS NULL;
END;
```

Execute:

```
EXEC dbo.LabOptionalCustomer @cid = NULL;

EXEC dbo.LabOptionalCustomer @cid = 100;

EXEC dbo.LabOptionalCustomer @cid = 1;
```

Expected qualifying cardinalities:

| Parameter | Rows |
| --------- | ---- |
| NULL      | 1M   |
| 100       | 60   |
| 1         | 400K |

Inspect variant metadata, estimates, access paths and logical reads.

Compare the NULL and non-NULL physical strategies.

## **Laboratory 07 — PostgreSQL generic versus custom plans**

```
PREPARE lab_customer_total(INT) AS

SELECT SUM(amount)
FROM lab_cache_orders
WHERE customer_id = $1;
```

Generic:

```
BEGIN;

SET LOCAL plan_cache_mode = force_generic_plan;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
EXECUTE lab_customer_total(1);

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
EXECUTE lab_customer_total(100);

ROLLBACK;
```

Custom:

```
BEGIN;

SET LOCAL plan_cache_mode = force_custom_plan;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
EXECUTE lab_customer_total(1);

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
EXECUTE lab_customer_total(100);

ROLLBACK;
```

Record:

| Parameter | Plan mode | Estimated rows | Actual rows | Planning | Execution |
| --------- | --------- | -------------- | ----------- | -------- | --------- |
| 1         | Generic   |                | 400K        |          |           |
| 1         | Custom    |                | 400K        |          |           |
| 100       | Generic   |                | 60          |          |           |
| 100       | Custom    |                | 60          |          |           |

## **Laboratory 08 — PostgreSQL automatic plan selection**

Prepare a fresh statement:

```
PREPARE lab_customer_auto(INT) AS
SELECT SUM(amount)
FROM lab_cache_orders
WHERE customer_id = $1;
```

Execute it with `plan_cache_mode = auto`.

```
EXECUTE lab_customer_auto(100);
EXECUTE lab_customer_auto(101);
EXECUTE lab_customer_auto(102);
EXECUTE lab_customer_auto(103);
EXECUTE lab_customer_auto(104);
EXECUTE lab_customer_auto(1);
```

Inspect:

```
SELECT
    name,
    generic_plans,
    custom_plans
FROM pg_prepared_statements
WHERE name = 'lab_customer_auto';
```

Repeat using a newly prepared statement with hot-customer values among the initial executions.

Observe whether the execution mixture influences subsequent selection.

Remember that PostgreSQL compares estimated planning economics, not a machine-learning evaluation of measured historical latency.

## **Laboratory 09 — MySQL prepared-statement repreparation**

```
PREPARE lab_customer_total FROM
    'SELECT SUM(amount)
     FROM lab_cache_orders
     WHERE customer_id = ?';

SET @cid = 100;

EXECUTE lab_customer_total USING @cid;
```

Inspect:

```
SHOW SESSION STATUS LIKE 'Com_stmt_reprepare';
```

Perform an applicable metadata change on the disposable relation:

```
ALTER TABLE lab_cache_orders
ADD COLUMN lab_note INT NULL;
```

Execute again:

```
EXECUTE lab_customer_total USING @cid;
```

Inspect the reprepare counter and the instrumented prepared-statement instance.

```
SELECT
    STATEMENT_NAME,
    COUNT_EXECUTE,
    COUNT_REPREPARE
FROM performance_schema.prepared_statements_instances
WHERE STATEMENT_NAME = 'lab_customer_total';
```

Cleanup:

```
DEALLOCATE PREPARE lab_customer_total;

ALTER TABLE lab_cache_orders
DROP COLUMN lab_note;
```

Expected learning outcome: distinguish automatic metadata-related repreparation from runtime optimization and ordinary statement reuse.

## **Laboratory 10 — Covering index reduces parameter sensitivity**

Complete the earlier experiments before adding this index, because it can materially change their physical plans.

SQL Server and PostgreSQL:

```
CREATE INDEX idx_lab_cache_customer_amount
ON lab_cache_orders (customer_id)
INCLUDE (amount);
```

MySQL:

```
CREATE INDEX idx_lab_cache_customer_amount
ON lab_cache_orders (customer_id, amount);
```

Repeat the hot and ordinary customer queries.

Inspect whether the covering access path reduces repeated base-row retrieval.

| Metric                        | Before covering | After covering |
| ----------------------------- | --------------- | -------------- |
| Hot-value access              |                 |                |
| Ordinary-value access         |                 |                |
| Logical reads/buffers         |                 |                |
| Hot-value execution time      |                 |                |
| Ordinary-value execution time |                 |                |

Expected learning outcome: a robust physical access path can reduce the penalty associated with parameter-dependent cardinality.

## **Laboratory 11 — SQL Server Adaptive Join investigation**

Create a laboratory customer dimension:

```
CREATE TABLE dbo.lab_cache_customers
(
    customer_id INT PRIMARY KEY,
    customer_group VARCHAR(20) NOT NULL
);
```

Populate it from existing orders:

```
INSERT INTO dbo.lab_cache_customers

SELECT DISTINCT
    customer_id,

    CASE
        WHEN customer_id = 1
        THEN 'enterprise'
        ELSE 'ordinary'
    END

FROM dbo.lab_cache_orders;
```

Create an analytical access path if supported by your laboratory environment:

```
CREATE NONCLUSTERED COLUMNSTORE INDEX
    NCCI_lab_cache_orders

ON dbo.lab_cache_orders
(
    customer_id,
    amount,
    status
);
```

Investigate:

```
SELECT
    c.customer_group,
    SUM(o.amount)

FROM dbo.lab_cache_customers c

JOIN dbo.lab_cache_orders o
    ON o.customer_id = c.customer_id

WHERE c.customer_id <= 100

GROUP BY c.customer_group;
```

Repeat with different customer ranges.

Look for batch execution and Adaptive Join.

Compare with:

```
OPTION (
    USE HINT('DISABLE_BATCH_MODE_ADAPTIVE_JOINS')
);
```

An Adaptive Join is not guaranteed. This lab investigates eligibility and plan behavior rather than promising the presence of a specific operator.

Run this in an isolated copy if you need to preserve the earlier laboratory's rowstore access behavior.

## **Laboratory 12 — SQL Server Memory Grant Feedback**

Create an intentionally correlated two-column filter with a large intermediate result.

Use the laboratory table and inspect:

```
SELECT
    customer_id,
    amount,
    order_id

FROM dbo.lab_cache_orders

WHERE status = 'completed'
  AND customer_id = 1

ORDER BY amount, order_id;
```

Capture an actual plan.

If the Sort does not spill or have an excessive grant, inspect why the initial estimate was sufficient.

For a more demanding experiment, use a reusable parameterized query with substantially different customer populations.

```
CREATE OR ALTER PROCEDURE dbo.LabMemorySort
    @cid INT
AS
BEGIN
    SELECT
        order_id,
        amount,
        payload

    FROM dbo.lab_cache_orders

    WHERE customer_id = @cid

    ORDER BY amount, order_id

    OPTION (
        USE HINT(
            'DISABLE_PARAMETER_SENSITIVE_PLAN_OPTIMIZATION'
        )
    );
END;
```

This example assumes a supported version for the hint. Avoid any order-aligned index that eliminates the Sort when specifically testing Sort workspace behavior.

Compile with a small value and repeatedly execute the large value.

Record:

| Execution | Requested KB | Granted KB | Max used KB | Spill | Feedback state |
| --------- | ------------ | ---------- | ----------- | ----- | -------------- |
| 1         |              |            |             |       |                |
| 2         |              |            |             |       |                |
| 3         |              |            |             |       |                |
| 4         |              |            |             |       |                |
| 5         |              |            |             |       |                |

Do not use `OPTION (RECOMPILE)` for each repetition when attempting to observe ordinary reusable-plan memory feedback.

Consume the returned result completely and consistently across tests.

## **Laboratory 13 — Feedback oscillation**

Using the previous laboratory:

```
EXEC dbo.LabMemorySort @cid = 100;
EXEC dbo.LabMemorySort @cid = 1;
EXEC dbo.LabMemorySort @cid = 100;
EXEC dbo.LabMemorySort @cid = 1;
EXEC dbo.LabMemorySort @cid = 100;
EXEC dbo.LabMemorySort @cid = 1;
```

Observe whether memory feedback:

- Increases grants for large workloads.
- Reduces excessive grants for small workloads.
- Stabilizes.
- Becomes disabled due to instability.
- Uses applicable percentile/persistence improvements.

The exact feedback sequence is implementation- and workload-dependent.

Compare results between supported configurations only within disposable environments.

## **Laboratory 14 — DOP Feedback and manual parallelism comparison**

Target:

```
SELECT
    customer_id,
    SUM(amount)
FROM dbo.lab_cache_orders
GROUP BY customer_id;
```

Compare:

```
OPTION (MAXDOP 1);
```

```
OPTION (MAXDOP 2);
```

```
OPTION (MAXDOP 4);
```

```
OPTION (MAXDOP 8);
```

Then execute the normal unhinted statement repeatedly with DOP Feedback prerequisites satisfied.

Inspect:

```
SELECT *
FROM sys.query_store_plan_feedback
ORDER BY last_updated_time DESC;
```

Compare isolated latency and cumulative CPU.

If the optimizer chooses a serial plan or does not identify useful feedback, that is a valid outcome.

## **Laboratory 15 — Deferred compilation**

```
DECLARE @customers TABLE
(
    customer_id INT PRIMARY KEY
);

INSERT INTO @customers
SELECT DISTINCT customer_id
FROM dbo.lab_cache_orders;

SELECT SUM(o.amount)
FROM @customers c
JOIN dbo.lab_cache_orders o
    ON o.customer_id = c.customer_id;
```

Compare with a temporary table:

```
CREATE TABLE #customers
(
    customer_id INT PRIMARY KEY
);

INSERT INTO #customers
SELECT DISTINCT customer_id
FROM dbo.lab_cache_orders;

SELECT SUM(o.amount)
FROM #customers c
JOIN dbo.lab_cache_orders o
    ON o.customer_id = c.customer_id;

DROP TABLE #customers;
```

Expected staged cardinality: 10,001 customers.

Inspect estimated rows, actual rows, join strategy and compilation behavior.

Test eligible deferred compilation by comparing appropriate feature settings or supported compatibility configurations in separate laboratory databases.

## **Laboratory 16 — Query Store regression investigation**

Enable Query Store in the laboratory database.

Execute the same reusable procedure under several representative parameter classes.

Use the earlier targeted `sp_recompile` experiment to investigate alternative compiled strategies.

Retrieve historical plans:

```
SELECT
    q.query_id,
    p.plan_id,
    p.query_plan_hash,
    p.initial_compile_start_time,
    p.count_compiles,
    p.is_forced_plan,
    qt.query_sql_text

FROM sys.query_store_query q

JOIN sys.query_store_query_text qt
    ON qt.query_text_id = q.query_text_id

JOIN sys.query_store_plan p
    ON p.query_id = q.query_id

WHERE qt.query_sql_text LIKE
      '%lab_cache_orders%'

ORDER BY p.initial_compile_start_time;
```

If required for visibility during a disposable lab:

```
EXEC sys.sp_query_store_flush_db;
```

Compare runtime statistics for each captured plan.

Select a validated plan and test forcing it using its real query ID and plan ID.

Then remove forcing and verify normal optimization.

Do not force a plan based solely on its estimated graphical cost.

## **Laboratory 17 — Compilation overhead**

Execute a fixed parameterized point-lookup statement repeatedly.

Compare:

```
Variant A:
    Stable parameterized statement with reuse

Variant B:
    Same logical statement with statement-level RECOMPILE

Variant C:
    Many literal-specific statements
```

Measure:

```
Total batch requests
Compilation rate
Recompilation rate
Cache entry count
Cache memory
Cumulative CPU
Application response latency
```

Run with a small controlled workload first.

Do not deliberately generate a compilation storm on a shared database.

## **Laboratory 18 — Full six-table parameter-sensitive workload**

Use the established anchor database.

Test small, medium and large parameter classes under:

| Variant | Strategy                                             |
| ------- | ---------------------------------------------------- |
| A       | Default reusable plan                                |
| B       | Value-specific compilation                           |
| C       | Generalized estimation                               |
| D       | Eligible PSP or PostgreSQL automatic/custom behavior |
| E       | Targeted covering indexes                            |
| F       | Applicable memory/parallel feedback                  |
| G       | Factorized review processing                         |
| H       | Combined structural and adaptive improvements        |

For every variant capture:

```
Database version and compatibility
Statement identity
Compiled parameter
Runtime parameter
Generic/custom/variant state
Planning and compilation time
Estimated versus actual rows
Join order and algorithms
Actual execution count
Memory grant and max usage
Spills
DOP and worker evidence
CPU
Elapsed time
Logical reads
Result correctness
```

Use fixed date boundaries and equivalent result definitions.

For latency-sensitive workloads, test repeated executions and concurrency rather than comparing one isolated execution.

## **Laboratory progress tracker**

### **Lesson 10 practical laboratories**

0 / 18 completed

01 — SQL Server cache inspection

02 — Reproduce parameter sniffing

03 — Reverse compilation order

04 — RECOMPILE versus UNKNOWN

05 — PSP investigation

06 — OPPO investigation

07 — PostgreSQL generic/custom plans

08 — PostgreSQL automatic selection

09 — MySQL repreparation

10 — Covering index robustness

11 — Adaptive Join investigation

12 — Memory Grant Feedback

13 — Feedback oscillation

14 — DOP Feedback

15 — Deferred compilation

16 — Query Store regression analysis

17 — Compilation overhead

18 — Six-table workload investigation

&#x20;Copy laboratory checklist

# **29. Production troubleshooting framework**

## **29.1 Diagnose a sudden query slowdown**

Suppose a critical payment reconciliation query suddenly changes from 200 ms to 40 seconds.

Do not immediately rebuild indexes, refresh every statistic or clear cached plans.

First preserve and collect evidence.

**1**

**Confirm the regression**

Identify the affected statement, time window, execution frequency and parameter population.

**2**

**Compare historical plan identity**

Use Query Store or retained plan captures to identify physical-plan changes.

**3**

**Inspect resource evidence**

Compare CPU, logical reads, spills, waits, memory and result sizes.

**4**

**Compare compilation context**

Inspect compiled/runtime parameters, cache keys, generic/custom mode and query variants.

**5**

**Locate the first material estimate error**

Normalize actual and estimated cardinalities across execution scopes.

**6**

**Establish the root cause**

Differentiate parameter sensitivity, stale statistics, cost assumptions, blocking and resource contention.

**7**

**Test a targeted alternative**

Use value-specific compilation, controlled plan hints or a known validated plan.

**8**

**Contain the incident**

Apply the least disruptive verified correction appropriate to the service objectives.

**9**

**Implement durable improvements**

Improve indexes, statistics, query shape, variant strategy and resource efficiency.

**10**

**Monitor after deployment**

Validate representative values, tail latency, concurrency and plan stability.

## **29.2 Root-cause decision matrix**

| Observation                                    | Likely investigation                | Candidate correction                               |
| ---------------------------------------------- | ----------------------------------- | -------------------------------------------------- |
| Same query, very different parameter workloads | Parameter sensitivity               | PSP, custom planning or robust indexes             |
| Compiled value differs from runtime value      | Cached-plan specialization          | Targeted recompilation or variants                 |
| Different SSMS and application plans           | Cache-key/context differences       | Align parameter metadata and investigate settings  |
| Generic plan underestimates hot value          | PostgreSQL generic-plan mismatch    | Controlled custom planning                         |
| Optional NULL search scans unnecessarily       | Optional-predicate strategy         | OPPO or separate query shapes                      |
| Many single-use ad hoc plans                   | Cache pollution                     | Stable explicit parameterization                   |
| High CPU during compilation                    | Compilation storm or complex search | Investigate reuse and invalidation                 |
| Sort spills on initial execution               | Undergrant or cardinality error     | Improve estimates and investigate feedback         |
| Grant greatly exceeds usage                    | Overgrant                           | Targeted feedback and estimate correction          |
| Alternating small/large memory demands         | Parameter-dependent workspace       | Variants or percentile feedback                    |
| Excessive parallel CPU                         | Inefficient DOP or skew             | DOP analysis and feedback                          |
| New plan has much higher reads                 | Plan regression                     | Validate previous plan and investigate             |
| Same plan, higher lock waits                   | Blocking                            | Investigate transactions and concurrency           |
| MySQL reprepare counter increases              | Metadata invalidation               | Investigate schema changes and connection behavior |
| Accurate estimates but slow query              | Expensive logical or physical work  | Rewrite, improve access or investigate resources   |

## **29.3 Investigate tail latency**

Parameter-sensitive problems often affect only a small proportion of executions.

Assume a query runs 100,000 times:

```
99,000 executions:    5 ms each
 1,000 executions: 8,000 ms each
```

Total modeled elapsed durations:

\\[ 99,000(5)+1,000(8000) =8,495,000\text{ ms} \\]

The slowest 1% account for:

\\[ 8,000,000/8,495,000 \approx94.17\\% \\]

of accumulated execution duration.

**Share of executions**

Ordinary: 99%

Slow: 1%

**Share of accumulated execution duration**

Ordinary: 5.83%

Slow: 94.17%

Accumulated execution duration is not necessarily CPU consumption.

Nevertheless, the example demonstrates why averages alone can hide a severe workload problem.

## **29.4 Interactive parameter-sensitive workload analyzer**

### **Parameter sensitivity and workload impact**

Executions in observation period

**100,000**

Slow parameter executions

**1.0%**

Ordinary execution duration

**5 ms**

Problematic execution duration

**8,000 ms**

Optimized large-value duration

**200 ms**

Average duration before

# **84.95 ms**

Average duration after

# **6.95 ms**

Slow parameter share of original duration

# **94.2%**

Modeled overall speedup

# **12.22×**

Original accumulated durations by parameter class

Ordinary

Slow parameters

Assumes all ordinary executions remain unchanged. Does not model queuing, concurrency or compilation costs.

## **29.5 Production anti-patterns**

| Anti-pattern                                          | Why it is problematic                              |
| ----------------------------------------------------- | -------------------------------------------------- |
| Disable parameter sniffing everywhere                 | Removes useful specialization                      |
| RECOMPILE every statement                             | Can generate excessive optimizer CPU               |
| Clear the entire plan cache for one slow query        | Disrupts unrelated workloads                       |
| Force a plan without testing parameter ranges         | May improve one class while regressing another     |
| Assume PSP guarantees optimal plans                   | Eligibility and cost decisions remain bounded      |
| Assume OPPO creates every optional combination        | Variant generation is selective                    |
| Increase all memory grants                            | Can harm concurrent query admission                |
| Increase PostgreSQL work_mem globally                 | Multiple operations and workers can multiply usage |
| Increase MAXDOP for every slow query                  | Can worsen CPU and parallel overhead               |
| Assume every high-duration execution is plan-related  | Blocking and resource contention can dominate      |
| Treat Query Store averages as individual measurements | Runtime statistics are aggregated                  |
| Treat MySQL preparation as SQL Server plan caching    | Misidentifies the actual optimization mechanism    |

# **30. Reference cheat sheet**

## **30.1 SQL Server essential diagnostics**

| Purpose                             | Interface                        |
| ----------------------------------- | -------------------------------- |
| Cached plan inventory               | sys.dm_exec_cached_plans         |
| Cached statement runtime statistics | sys.dm_exec_query_stats          |
| Plan XML                            | sys.dm_exec_query_plan           |
| Query text                          | sys.dm_exec_sql_text             |
| Cache-key attributes                | sys.dm_exec_plan_attributes      |
| Active memory grants                | sys.dm_exec_query_memory_grants  |
| Active requests                     | sys.dm_exec_requests             |
| Compilation counters                | sys.dm_os_performance_counters   |
| Historical plans                    | sys.query_store_plan             |
| Historical performance              | sys.query_store_runtime_stats    |
| Historical waits                    | sys.query_store_wait_stats       |
| PSP/OPPO variant relationships      | sys.query_store_query_variant    |
| Feedback records                    | sys.query_store_plan_feedback    |
| Query Store configuration           | sys.database_query_store_options |
| Query hints                         | sys.query_store_query_hints      |

Permissions vary by SQL Server version and deployment. Use an appropriately authorized monitoring account.

## **30.2 PostgreSQL essential diagnostics**

```
SHOW plan_cache_mode;
```

```
SELECT *
FROM pg_prepared_statements;
```

```
EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
EXECUTE your_prepared_statement(100);
```

```
SELECT *
FROM pg_stat_statements
ORDER BY total_exec_time DESC
LIMIT 20;
```

The extension must be installed and configured for the final query.

## **30.3 MySQL essential diagnostics**

```
SHOW SESSION STATUS LIKE 'Com_stmt%';
```

```
SELECT *
FROM performance_schema
    .prepared_statements_instances;
```

```
SHOW VARIABLES LIKE 'max_prepared_stmt_count';
```

```
SELECT *
FROM performance_schema
    .events_statements_summary_by_digest

ORDER BY SUM_TIMER_WAIT DESC

LIMIT 20;
```

Inspect actual execution with EXPLAIN ANALYZE and applicable optimizer decisions with Optimizer Trace.

## **30.4 Essential formulas**

| Concept                       | Formula                                                   |
| ----------------------------- | --------------------------------------------------------- |
| Compilation CPU demand        | Compilations/sec × compile CPU ms / 1000                  |
| Expected workload cost        | Sum of parameter probability × execution cost             |
| Recompilation break-even      | Compile overhead / avoided outlier cost                   |
| Q-error                       | Maximum of E/A and A/E, for positive comparable counts    |
| Plan regression factor        | New elapsed / previous elapsed                            |
| Speedup                       | Original elapsed / improved elapsed                       |
| Grant utilization             | Max used memory / granted memory                          |
| Unused grant                  | Granted memory − max used memory                          |
| Modeled workspace concurrency | Workspace budget / per-query grant                        |
| Weighted interval average     | Sum of execution count × average / total count            |
| Outlier duration contribution | Outlier accumulated duration / total accumulated duration |
| Cached-plan memory            | Number of plans × average plan size                       |
| DOP CPU savings               | Original CPU − alternative CPU, relative to original      |

## **30.5 Adaptive feature selection guide**

| Problem                                                        | First feature or mechanism to investigate |
| -------------------------------------------------------------- | ----------------------------------------- |
| One parameter is selective, another is broad                   | PSP                                       |
| Optional parameter switches between all rows and selected rows | OPPO                                      |
| Actual join input differs substantially                        | Adaptive Join                             |
| Repeated Sort/Hash undergrant or overgrant                     | Memory Grant Feedback                     |
| Supported repeated estimator assumption error                  | CE Feedback                               |
| Repeated inefficient parallelism                               | DOP Feedback                              |
| MSTVF cardinality uncertainty                                  | Interleaved execution                     |
| Table variable initial estimate                                | Deferred compilation                      |
| Historical plan regression                                     | Query Store                               |
| PostgreSQL value-dependent prepared-query performance          | Custom versus generic planning            |
| MySQL metadata-related prepared-state invalidation             | Automatic repreparation                   |

# **31. Build a production plan-regression investigation worksheet**

The following tool is intended for use with measured execution statistics from a real database.

Enter representative CPU, elapsed, memory and execution frequency values.

### **Plan regression comparison**

Compare measurements for equivalent parameter populations and workload conditions.

Execution count

Avg. elapsed (ms)

Avg. CPU (ms)

Avg. grant (MiB)

Accumulated CPU

**18 seconds**

Elapsed versus baseline

**1.00×**

Execution count

Avg. elapsed (ms)

Avg. CPU (ms)

Avg. grant (MiB)

Accumulated CPU

**1,800 seconds**

Elapsed versus baseline

**96.00×**

Execution count

Avg. elapsed (ms)

Avg. CPU (ms)

Avg. grant (MiB)

Accumulated CPU

**22 seconds**

Elapsed versus baseline

**1.40×**

&#x20;Add alternative plan

**Average elapsed duration**

Previous stable plan

**25 ms**

Regressed plan

**2,400 ms**

Corrected plan

**35 ms**

&#x20;Copy investigation as CSVCPU and elapsed values must come from comparable observations. A higher-memory or lower-latency plan is not automatically preferable for a concurrent workload.

# **32. Official technical references**

## **SQL Server**

| Reference                                                                                                                                                                                     | Deep-dive subject                             |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------- |
| [Query Processing Architecture Guide](https://learn.microsoft.com/en-us/sql/relational-databases/query-processing-architecture-guide?utm_source=chatgpt.com)                                  | Compilation, cache architecture and execution |
| [Intelligent Query Processing](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing?utm_source=chatgpt.com)                                    | Feature availability and compatibility        |
| [Parameter Sensitive Plan Optimization](https://learn.microsoft.com/en-us/sql/relational-databases/performance/parameter-sensitive-plan-optimization?utm_source=chatgpt.com)                  | PSP dispatchers and variants                  |
| [Optional Parameter Plan Optimization](https://learn.microsoft.com/en-us/sql/relational-databases/performance/optional-parameter-optimization?utm_source=chatgpt.com)                         | OPPO and optional predicates                  |
| [Intelligent Query Processing Details](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing-details?utm_source=chatgpt.com)                    | Adaptive Join and deferred compilation        |
| [Memory Grant Feedback](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing-memory-grant-feedback?utm_source=chatgpt.com)                     | Memory adjustment and persistence             |
| [Cardinality Estimation Feedback](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing-cardinality-estimation-feedback?utm_source=chatgpt.com) | Estimation model adjustments                  |
| [Degree of Parallelism Feedback](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing-degree-parallelism-feedback?utm_source=chatgpt.com)      | Parallelism efficiency                        |
| [Monitor Performance Using Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store?utm_source=chatgpt.com)        | Historical performance                        |
| [Tune Performance with Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/tune-performance-with-the-query-store?utm_source=chatgpt.com)                      | Regression analysis and forcing               |
| [Query Store Best Practices](https://learn.microsoft.com/en-us/sql/relational-databases/performance/best-practice-with-the-query-store?utm_source=chatgpt.com)                                | Capture and retention                         |
| [sys.dm_exec_cached_plans](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-exec-cached-plans-transact-sql?utm_source=chatgpt.com)           | Cache inspection                              |
| [sys.dm_exec_plan_attributes](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-objects/sys-dm-exec-plan-attributes-transact-sql?utm_source=chatgpt.com)   | Cache context                                 |
| [sys.query_store_plan_feedback](https://learn.microsoft.com/en-us/sql/relational-databases/system-catalog-views/sys-query-store-plan-feedback?utm_source=chatgpt.com)                         | Feedback metadata                             |

## **PostgreSQL**

| Reference                                                                                                            | Deep-dive subject                        |
| -------------------------------------------------------------------------------------------------------------------- | ---------------------------------------- |
| [PREPARE](https://www.postgresql.org/docs/18/sql-prepare.html?utm_source=chatgpt.com)                                | Preparation and generic/custom selection |
| [EXECUTE](https://www.postgresql.org/docs/18/sql-execute.html?utm_source=chatgpt.com)                                | Prepared execution                       |
| [DEALLOCATE](https://www.postgresql.org/docs/18/sql-deallocate.html?utm_source=chatgpt.com)                          | Prepared-statement cleanup               |
| [Query Planning Configuration](https://www.postgresql.org/docs/18/runtime-config-query.html?utm_source=chatgpt.com)  | plan_cache_mode and costing              |
| [pg_prepared_statements](https://www.postgresql.org/docs/18/view-pg-prepared-statements.html?utm_source=chatgpt.com) | Prepared-statement monitoring            |
| [pg_stat_statements](https://www.postgresql.org/docs/18/pgstatstatements.html?utm_source=chatgpt.com)                | Historical planning/execution metrics    |
| [auto_explain](https://www.postgresql.org/docs/18/auto-explain.html?utm_source=chatgpt.com)                          | Execution-plan logging                   |
| [Using EXPLAIN](https://www.postgresql.org/docs/18/using-explain.html?utm_source=chatgpt.com)                        | Runtime plan inspection                  |
| [PL/pgSQL Under the Hood](https://www.postgresql.org/docs/18/plpgsql-implementation.html?utm_source=chatgpt.com)     | Function statement reuse                 |
| [Protocol Flow](https://www.postgresql.org/docs/18/protocol-flow.html?utm_source=chatgpt.com)                        | Extended query protocol                  |

## **MySQL**

| Reference                                                                                                                                                   | Deep-dive subject                  |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------- |
| [Prepared Statements](https://dev.mysql.com/doc/refman/8.4/en/sql-prepared-statements.html?utm_source=chatgpt.com)                                          | SQL-level preparation              |
| [Caching of Prepared Statements and Stored Programs](https://dev.mysql.com/doc/refman/8.4/en/statement-caching.html?utm_source=chatgpt.com)                 | Statement reuse and invalidation   |
| [prepared_statements_instances](https://dev.mysql.com/doc/refman/8.4/en/performance-schema-prepared-statements-instances-table.html?utm_source=chatgpt.com) | Preparation and execution counters |
| [Statement Summary Tables](https://dev.mysql.com/doc/refman/8.4/en/performance-schema-statement-summary-tables.html?utm_source=chatgpt.com)                 | Aggregated statement monitoring    |
| [Optimizer Trace](https://dev.mysql.com/doc/refman/8.4/en/optimizer-tracing.html?utm_source=chatgpt.com)                                                    | Optimization decisions             |
| [EXPLAIN](https://dev.mysql.com/doc/refman/8.4/en/explain.html?utm_source=chatgpt.com)                                                                      | Execution strategy                 |

**Validation scope:** Version-sensitive behavior was checked against official Microsoft, PostgreSQL and MySQL documentation. The internal diagrams are conceptual, the cost models and benchmark values are constructed teaching examples, and the SQL laboratory scripts have not been executed against live instances in this lesson. Exact plan choices, feature engagement, permissions and performance outcomes need to be verified in your environment.

# **33. What you must remember from Lesson 10**

The most important idea is that execution-plan quality is not a static property of a SQL statement.

It depends on data distributions, runtime parameter values, compilation context, available physical access paths and resource conditions.

| Fundamental principle                       | Meaning                                                  |
| ------------------------------------------- | -------------------------------------------------------- |
| Compilation is expensive                    | Reuse can substantially reduce CPU demand                |
| Reuse is not universally beneficial         | Different values may require different strategies        |
| Parameter sniffing is normally useful       | Problems arise from unsuitable reuse                     |
| PSP addresses skew                          | Multiple specialized reusable plans                      |
| OPPO addresses optional predicates          | Separate applicable NULL/non-NULL strategies             |
| Custom and generic plans differ             | PostgreSQL balances planning against specialization      |
| MySQL preparation is different              | Do not apply SQL Server cache assumptions blindly        |
| Adaptive Join acts during execution         | Chooses an eligible join algorithm at runtime            |
| Memory feedback acts across executions      | Adjusts applicable workspace requirements                |
| CE Feedback targets estimation assumptions  | Does not automatically correct all statistics problems   |
| DOP Feedback targets parallel efficiency    | Higher DOP is not always better                          |
| Query Store provides historical evidence    | Useful for identifying and containing regressions        |
| Structural optimization remains fundamental | Reduce unnecessary relational work before fine-tuning it |

The professional diagnostic mindset is:

**When a query becomes slow, determine whether the engine is executing more work, using a different strategy, reusing an unsuitable strategy, waiting for resources or spending excessive effort compiling.**

These are different problems and require different corrections.

# **Learning progress — Lessons 01–10**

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

Lessons covered: 10. Practical laboratory completion is separate.

You now have the foundations needed to investigate physical execution operators, cardinality estimation, optimizer search, cached-plan instability and adaptive query processing.

The next phase moves from understanding individual plans to understanding the runtime resources consumed by those plans.

# **Next lesson — Lesson 11**

## **Memory Architecture, Buffer Pool, Memory Grants, TempDB & Disk Spill Internals**

Lesson 10 explained how plans can adapt their memory grants.

Lesson 11 will investigate where that memory comes from, how it is allocated, what happens when it becomes unavailable and why temporary-storage operations can dominate query execution.

**Buffer pool internals**

Page caching, physical reads and memory pressure.

**Memory grants**

Allocation, admission, resource semaphores and concurrency.

**Disk spill internals**

External sorting, hash partitioning and temporary I/O.

**Memory diagnostics**

DMVs, memory contexts, buffers and runtime evidence.

## **Lesson 11 roadmap**

| Topic                           | Deep-dive focus                                 |
| ------------------------------- | ----------------------------------------------- |
| Database memory architecture    | Shared, session and execution memory            |
| SQL Server memory clerks        | Memory ownership and consumption                |
| Buffer pool                     | Page lifecycle and caching                      |
| Lazy Writer and Checkpoint      | Dirty pages and eviction                        |
| PostgreSQL shared_buffers       | Shared page-cache architecture                  |
| PostgreSQL memory contexts      | Allocation lifetime and ownership               |
| InnoDB buffer pool              | LRU, young/old regions and page management      |
| Logical versus physical reads   | Cache-aware resource accounting                 |
| Memory grant internals          | Required, desired, requested and granted memory |
| Resource semaphores             | Query admission and memory waits                |
| PostgreSQL work_mem             | Per-operation and parallel workspace            |
| MySQL memory buffers            | Sort, join and temporary-table allocation       |
| Sort spill internals            | Runs, merge passes and disk I/O                 |
| Hash spill internals            | Partitioning, batching and recursive processing |
| SQL Server tempdb               | Allocation, contention and temporary objects    |
| PostgreSQL temporary files      | Sort/Hash spill diagnostics                     |
| MySQL internal temporary tables | TempTable and on-disk transitions               |
| Parallel memory consumption     | Workers, branches and memory multiplication     |
| Memory pressure                 | Internal versus external pressure               |
| Resource Governor               | Workload isolation                              |
| Capacity calculations           | Concurrent memory budgets                       |
| Before-and-after optimization   | Reduce workspace and spill pressure             |
| Six-table anchor query          | Complete memory and temporary-I/O investigation |
| Practical laboratories          | Reproduce and diagnose memory bottlenecks       |

Start Lesson 11 — Memory Architecture & Disk Spill Internals&#x20;
