---
status: learning
tags: [databases, query-profiler, plan-fundamentals]
updated: 2026-12
---

# **Lesson 01 — Understanding Execution Plans and Query Profilers**

Phase 1 · Lesson 1

Fundamentals · Theory + hands-on practice

Learning progress — 16 chapters

1 / 16

We will follow our SQL Execution Plans & Query Profiling handbook, progressing from fundamentals to advanced production troubleshooting.

For each lesson, we will study the theory, understand what happens internally, examine SQL examples, interpret execution plans, and finish with a practical exercise.

By the end of this first lesson, you should understand:

- How SQL is converted into an execution plan.
- The difference between logical and physical execution.
- Estimated, actual, live and historical execution information.
- What execution plans can and cannot tell you.
- How to capture execution evidence in different database engines.

## **1. What exactly is an execution plan?**

Consider the following query from our existing e-commerce database schema.

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Assume that the `orders` table contains **50 million rows**.

When you write this query, you tell the database **what data you want**, but you do not tell it **how to retrieve that data**.

This is why SQL is called a declarative language.

The database must decide:

- Should it read all 50 million rows?
- Should it use an index on `user_id`?
- Should it use a composite index on `user_id` and `status`?
- Does it need to retrieve additional columns from the table?
- Can it execute the work using multiple CPU workers?

These decisions form the execution plan.

### **One SQL query, different execution strategies**

Illustrative row counts. Different physical strategies can produce identical results with dramatically different resource consumption.

All three strategies can return the correct result. However, their CPU consumption, disk reads, memory usage and execution time can be completely different.

**An execution plan is the database's physical strategy for executing a SQL statement.**

## **2. How a database executes a SQL query**

SQL Server, PostgreSQL, MySQL and Oracle have different internal implementations, but they share broadly similar query-processing stages.

### **2.1. Parser**

The parser checks whether your SQL follows the language grammar.

For example:

```
SELECT order_id
FORM orders;
```

This fails because `FORM` should be `FROM`.

For a valid query, the parser constructs an internal syntax tree representing the statement.

At this stage, it is not deciding whether to use an index.

### **2.2. Binder / Analyser**

The database resolves references to actual database objects.

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001;
```

It needs to determine whether the table and columns exist, which schema owns the table, the data types involved and which comparisons are valid.

Data type resolution is particularly important for performance.

For example, if `user_id` is a `BIGINT`, an incompatible parameter type might introduce a conversion that affects index usage. The precise behavior depends on the database engine and conversion direction.

The query can be syntactically correct but still have poor performance characteristics.

### **2.3. Logical transformation**

The database may rewrite relational expressions into equivalent forms.

Consider:

```
SELECT *
FROM (
    SELECT order_id, user_id, status
    FROM orders
) AS o
WHERE o.user_id = 1001;
```

The optimiser may flatten this derived table and push the predicate down:

```
SELECT order_id, user_id, status
FROM orders
WHERE user_id = 1001;
```

This is an example of query transformation and predicate pushdown.

The principle is to avoid unnecessary operations where a semantically equivalent expression is cheaper.

### **2.4. Query optimiser**

This is one of the most important components for database performance engineering.

The optimiser uses information such as table statistics, existing indexes, estimated row counts, data distribution, available physical operators and cost models to choose a strategy.

Suppose the optimiser estimates the following strategies:

| Candidate strategy         | Estimated relative cost |
| -------------------------- | ----------------------- |
| Full Table Scan            | 150,000                 |
| Index access + row lookups | 250                     |
| Covering Index access      | 15                      |

The optimiser would generally prefer the cheapest eligible plan it finds.

However, remember:

**The cheapest estimated plan is not necessarily the fastest actual plan.**

An optimiser makes decisions using imperfect information, and it does not necessarily explore every possible execution strategy.

This is why we need actual execution plans.

### **2.5. Execution engine**

The execution engine performs the physical work selected by the optimiser.

For our query, that might involve:

```
Index Seek
    |
    | 20 candidate rows
    v
Key Lookup
    |
    | 20 retrieved rows
    v
Filter: status = 'completed'
    |
    | 8 matching rows
    v
Result
```

During execution, the database consumes CPU, memory, cached pages, storage I/O and worker threads. It may also wait for locks or other resources.

These are the runtime behaviors we will eventually diagnose.

## **3. Logical execution vs physical execution**

This distinction is fundamental.

Consider a slightly more complicated query:

```
SELECT
    u.country_code,
    COUNT(*) AS total_orders
FROM users u
JOIN orders o
    ON u.user_id = o.user_id
WHERE o.status = 'completed'
  AND u.tier = 'premium'
GROUP BY u.country_code
HAVING COUNT(*) > 100
ORDER BY total_orders DESC;
```

**Logical processing order**

FROM

JOIN

WHERE

GROUP BY

HAVING

SELECT

ORDER BY

**Possible physical strategy**

Index access: users

Scan: completed orders

Hash Join

Hash Aggregate

Filter: count > 100

Sort

Return results

Logical processing defines the meaning of the SQL. Physical processing defines how the database implements that meaning.

For instance, although the `WHERE` clause logically follows the join, the optimiser can often filter rows before joining them.

Suppose we have:

| Table  | Original rows | Rows after filtering |
| ------ | ------------- | -------------------- |
| users  | 5,000,000     | 150,000              |
| orders | 50,000,000    | 10,000,000           |

Filtering the inputs before joining can substantially reduce the amount of work.

When reading execution plans, do not assume the database executes your query in the order you wrote it.

## **4. The four types of execution evidence**

### **4.1. Estimated execution plan**

An estimated plan shows what the database predicts will happen, without executing the target query.

Example PostgreSQL output:

```
Index Scan using idx_orders_user_id on orders
  (cost=0.56..82.40 rows=8 width=16)
  Index Cond: (user_id = 1001)
  Filter: (status = 'completed')
```

Let's understand every field.

| Field              | Meaning                                        |
| ------------------ | ---------------------------------------------- |
| Index Scan         | Chosen physical operator                       |
| idx_orders_user_id | Index being used                               |
| 0.56               | Estimated startup cost                         |
| 82.40              | Estimated total cost                           |
| rows=8             | Estimated number of output rows                |
| width=16           | Estimated average output row size in bytes     |
| Index Cond         | Predicate used for index access                |
| Filter             | Additional predicate applied to retrieved rows |

Notice that there is no actual execution time.

PostgreSQL's cost values are relative planner units, **not milliseconds**.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



### **4.2. Actual execution plan**

An actual plan adds observed execution information.

```
Index Scan using idx_orders_user_id on orders
  (cost=0.56..82.40 rows=8 width=16)
  (actual time=0.035..0.120 rows=8 loops=1)
  Index Cond: (user_id = 1001)
  Filter: (status = 'completed')
  Rows Removed by Filter: 12
  Buffers: shared hit=6

Planning Time: 0.250 ms
Execution Time: 0.180 ms
```

Now we have both predictions and reality.

| Metric                   | Estimated | Actual   |
| ------------------------ | --------- | -------- |
| Output rows              | 8         | 8        |
| Time to first row        | Unknown   | 0.035 ms |
| Operator completion time | Unknown   | 0.120 ms |
| Executions               | —         | 1        |
| Rows discarded           | —         | 12       |
| Shared buffer hits       | —         | 6        |

### **Understanding the row flow**

The index narrows the candidates by user_id. The remaining filter rejects orders that are not completed.

Our first finding is that the cardinality estimate is accurate: the database expected eight output rows and returned eight.

Our second finding is that 12 additional rows were retrieved and rejected by the filter.

This is not necessarily a performance problem, but it is evidence worth investigating if the number becomes much larger.

### **4.3. Live execution statistics**

What happens when a query has already been running for five minutes and has not completed?

Waiting for a completed actual plan may not be practical.

Live instrumentation helps investigate current execution progress, waits, blocking sessions, rows processed and resource usage, depending on the engine.

**Illustrative live query statistics**

Running

Elapsed time: 84 seconds

Index Scan — users

100%

Table Scan — orders

100%

Hash Join

72%

Hash Aggregate

38%

Sort

0%

Operator progress is approximate and can depend on inaccurate cardinality estimates.

SQL Server provides operator-level Live Query Statistics. PostgreSQL's `pg_stat_activity` provides session activity and wait information, but not an equivalent native operator-progress display.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **4.4. Historical query profiling**

Imagine that customers report poor application performance yesterday, but everything is fast today.

Running an actual plan now may not reproduce yesterday's problem.

You need historical evidence.

0 ms350 ms700 ms1K ms1.4K ms08:0009:0010:0011:0012:0013:0014:0015:0016:00

Illustrative query regression beginning at 11:00 and recovering at 15:00.

Historical monitoring can help determine whether a plan changed, query execution frequency increased, resource consumption increased or a performance regression occurred.

Common tools include SQL Server Query Store, PostgreSQL `pg_stat_statements`, MySQL Performance Schema and Oracle workload diagnostics.

Not all these tools retain the same information. For example, `pg_stat_statements` aggregates statement statistics but does not provide a complete history of execution plans by itself.

## **5. How to capture execution plans in each database**

We will use exactly the same query so you can learn the transferable concepts rather than memorising database-specific syntax.

### **5.1. SQL Server (MSSQL)**

**Estimated execution plan**

In SQL Server Management Studio (SSMS), use `Ctrl + L` or execute:

```
SET SHOWPLAN_XML ON;
GO

SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
GO

SET SHOWPLAN_XML OFF;
GO
```

**Actual execution plan**

In SSMS, enable Include Actual Execution Plan using `Ctrl + M`, then execute your query.

Alternatively:

```
SET STATISTICS XML ON;
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';

SET STATISTICS XML OFF;
SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

These options provide the executed plan and additional I/O and timing information.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



Illustrative SQL Server graphical execution planSQL Server graphical plans generally represent row flow from right to left. The lookup in this example applies the status filter.

Example Statistics IO output:

```
Table 'orders'.
Scan count 1,
logical reads 24,
physical reads 0,
read-ahead reads 0.
```

Example Statistics TIME output:

```
SQL Server Execution Times:
   CPU time = 1 ms,
   elapsed time = 2 ms.
```

We now know that the query accessed 24 logical pages, required no physical reads according to these counters, and completed in approximately two milliseconds.

Later lessons will explain exactly how these metrics are counted.

### **5.2. PostgreSQL**

Estimated plan:

```
EXPLAIN
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Actual plan:

```
EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS
)
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Machine-readable JSON plan:

```
EXPLAIN (
    ANALYZE,
    BUFFERS,
    FORMAT JSON
)
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

JSON plans are useful for automated plan analysis and comparison.

### **5.3. MySQL**

Estimated plan:

```
EXPLAIN FORMAT=TREE
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Actual plan, supported since MySQL 8.0.18:

```
EXPLAIN ANALYZE
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Example:

```
-> Filter: (orders.status = 'completed')
   (cost=7.25 rows=8)
   (actual time=0.04..0.15 rows=8 loops=1)

    -> Index lookup on orders
       using idx_orders_user_id
       (user_id=1001)
       (cost=7.25 rows=20)
       (actual time=0.03..0.13 rows=20 loops=1)
```

Notice the conceptual similarity to PostgreSQL, even though the output format is different.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



### **5.4. Oracle**

Estimated plan:

```
EXPLAIN PLAN FOR
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';

SELECT *
FROM TABLE(DBMS_XPLAN.DISPLAY());
```

Actual cursor statistics:

```
SELECT /*+ GATHER_PLAN_STATISTICS */
    order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';

SELECT *
FROM TABLE(
    DBMS_XPLAN.DISPLAY_CURSOR(
        NULL,
        NULL,
        'ALLSTATS LAST'
    )
);
```

For reliable investigation, identify the relevant SQL ID and child cursor explicitly when needed, and ensure the statement was fully fetched and runtime statistics collected.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.oracle.com\&sz=32)

Oracle Docs



### **5.5. SQLite**

```
EXPLAIN QUERY PLAN
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Possible result:

```
SEARCH orders USING INDEX idx_orders_user_id
(user_id=?)
```

SQLite's `EXPLAIN QUERY PLAN` describes strategy rather than actual execution timings. Additional runtime diagnostics are available through supported scan-status instrumentation and CLI profiling commands.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.sqlite.org\&sz=32)

SQLite



## **6. Why estimated and actual execution plans matter**

Consider two executions of the same parameterised query.

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = :user_id;
```

The placeholder syntax here is conceptual; it differs by driver and database.

Suppose two customers have very different numbers of orders.

Customer A

# **10**

Matching orders

**Index access**

Potentially very efficient.

Customer B

# **2,000,000**

Matching orders

**Scan or another strategy**

Potentially more efficient.

What if the database compiles a plan for Customer A and then reuses that plan for Customer B?

A strategy designed to retrieve ten rows may end up performing two million row lookups.

This introduces several advanced topics we will study later:

- Parameter sniffing.
- Parameter-sensitive plans.
- Plan caching.
- Generic versus custom plans.
- Data skew.
- Cardinality estimation.
- Execution plan regression.

The key lesson is that **the same SQL statement does not necessarily have the same performance characteristics for every parameter value.**

## **7. Execution plan vs query profiler**

An execution plan explains the work. A profiler helps explain the resource consumption and elapsed time.

Consider four executions that each take five seconds.

### **Same latency, different root causes**

Query A — CPU intensive

5,000 ms

Query B — Storage I/O

5,000 ms

Query C — Blocking

5,000 ms

Query D — Client/network waits

5,000 ms

CPU

I/O

Lock waits

Client/network waits

Simplified illustrative breakdown for serial execution. Real CPU and wait counters can overlap, especially in parallel queries.

| Query | Root cause to investigate | Possible solution                             |
| ----- | ------------------------- | --------------------------------------------- |
| A     | Excessive computation     | Reduce rows and expensive operations          |
| B     | Expensive page access     | Improve access paths or storage behavior      |
| C     | Lock contention           | Investigate blocking transactions             |
| D     | Slow result consumption   | Reduce result size or improve client fetching |

All four queries appear equally slow to the application.

But all four require different solutions.

This is why you should never start performance troubleshooting by immediately creating an index.

## **8. Your first execution plan investigation**

Study the following illustrative PostgreSQL plan:

```
Seq Scan on orders
  (cost=0.00..1250000.00 rows=10 width=16)
  (actual time=125.00..4200.00 rows=8 loops=1)

  Filter:
    ((user_id = 1001)
     AND (status = 'completed'))

  Rows Removed by Filter: 49999992

  Buffers:
    shared hit=200000
    read=350000

Planning Time: 0.350 ms
Execution Time: 4200.150 ms
```

Let's investigate it systematically.

Rows examined

# **50M**

Rows returned

# **8**

Execution time

# **4.2 s**

Buffer accesses

# **550,000**

### **Finding 1 — Cardinality estimation**

Estimated output: 10 rows.

Actual output: 8 rows.

\\[ Q\text{-error}=\frac{10}{8}=1.25 \\]

The cardinality estimate is reasonably accurate.

We should not automatically blame stale statistics.

### **Finding 2 — Read amplification**

\\[ \frac{50,000,000}{8}=6,250,000 \\]

The database examined 6.25 million rows for every result row returned.

This is a strong reason to investigate alternative access paths.

### **Finding 3 — Buffer activity**

\\[ \frac{200,000}{550,000}\times100 =36.36\\% \\]

Approximately 36.36% of the reported shared-buffer accesses were hits.

The remaining reads required pages to be brought into shared buffers. That does not necessarily mean all of them came from physical storage, because the operating system may also cache data.

### **Finding 4 — Candidate optimization**

A potential PostgreSQL or SQL Server index is:

```
CREATE INDEX idx_orders_user_status
ON orders (user_id, status)
INCLUDE (order_id, total_amount);
```

For MySQL, a possible covering index is:

```
CREATE INDEX idx_orders_user_status
ON orders (user_id, status, total_amount);
```

This assumes InnoDB and `order_id` as the primary key, which is available in secondary index records.

A possible improved PostgreSQL plan is:

```
Index Only Scan using idx_orders_user_status
  on orders
  (cost=0.56..8.80 rows=10 width=16)
  (actual time=0.025..0.055 rows=8 loops=1)

  Index Cond:
    ((user_id = 1001)
     AND (status = 'completed'))

  Heap Fetches: 0
  Buffers: shared hit=4

Planning Time: 0.210 ms
Execution Time: 0.090 ms
```

### **Before vs after**

### **Execution time comparison**

Before — Sequential Scan

**4,200 ms**

After — Index Only Scan

**0.090 ms**

| Metric                     | Before  | After   |
| -------------------------- | ------- | ------- |
| Rows returned              | 8       | 8       |
| Candidate table/index rows | 50M     | 8       |
| Buffer accesses            | 550,000 | 4       |
| Execution time             | 4.2 s   | 0.09 ms |

Constructed teaching example, not a measured production benchmark. Actual improvements depend on data, indexes, caching, visibility and workload.

The important thing is not merely that execution time decreased.

We can explain **why** it decreased: the database performed substantially less work to produce the same result.

That is evidence-driven optimization.

## **9. Important production safety rules**

`EXPLAIN ANALYZE` actually executes the statement.

For example:

```
EXPLAIN ANALYZE
DELETE FROM orders
WHERE status = 'cancelled';
```

In PostgreSQL, this can actually delete records.

Even a `SELECT` may consume significant resources, acquire locks or invoke functions with side effects.

When investigating production queries, begin with existing telemetry and estimated plans. Use actual execution instrumentation in a controlled environment or with appropriate safeguards. Do not indiscriminately flush caches, force plans, rebuild indexes or run expensive profiling operations against production.

## **10. Lesson 01 — Knowledge assessment**

Complete this assessment before moving to the next lesson.

### **Lesson 01 quiz**

0 / 6 answered

**1. What does an estimated execution plan tell you?**

The actual execution time

The database's predicted execution strategy

The exact physical disk reads

The application's total response time

**2. In PostgreSQL, cost=0.56..82.40 means what?**

The query takes 82.40 ms

The query consumes 82.40 MB

Estimated startup and total costs in planner units

The query reads 82 pages

**3. A query has a very efficient Index Seek but takes 30 seconds due to lock contention. What should you investigate first?**

Create another index

Replace the seek with a scan

Increase statistics sampling

The blocking transaction

**4. An operator estimates 10 rows and returns 8 after scanning 50 million rows. What is the strongest finding?**

The cardinality estimate is catastrophically wrong

The access path performs excessive work

The database needs more CPU cores

The query must use a Hash Join

**5. Can EXPLAIN ANALYZE modify database records?**

Yes, when it executes supported modifying statements

No, it only describes a plan

Only when an index is missing

Never inside a database transaction

**6. Why might the same SQL query perform differently for different parameter values?**

SQL syntax changes automatically

Execution plans never use statistics

Different parameter values may select very different amounts of data

The parser randomly chooses an execution time

Check my answers

## **11. Lesson summary — What you must remember**

| Concept             | Key principle                                 |
| ------------------- | --------------------------------------------- |
| SQL                 | Describes what you want                       |
| Optimiser           | Determines how to retrieve it                 |
| Estimated plan      | Predicted work                                |
| Actual plan         | Observed execution                            |
| Live profiler       | Current execution behavior                    |
| Historical profiler | Performance across time                       |
| Cardinality         | Number of rows                                |
| Cost                | Model-based estimated work                    |
| CPU time            | Processor time consumed                       |
| Elapsed time        | Wall-clock duration                           |
| Root cause          | The reason unnecessary work or waiting occurs |

The most important principle from this lesson:

**Do not optimize SQL based solely on its execution time. Understand the work it performs, the resources it consumes, and the reason that work was chosen.**

## **Next lesson**

**Lesson 02 — How to Read Any Execution Plan Tree**

We will study parent and child operators, data flow versus execution order, startup versus completion time, inclusive versus exclusive timing, actual and estimated rows, loops, repeated execution, streaming and blocking operators, and how to trace a bottleneck through a complex execution plan.

This is where we begin reading execution plans like database performance engineers.

Start Lesson 02&#x20;
