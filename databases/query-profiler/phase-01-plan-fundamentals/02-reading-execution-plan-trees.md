---
status: learning
tags: [databases, query-profiler, plan-fundamentals]
updated: 2026-12
---

# **Lesson 02 — How to Read Any Execution Plan Tree**

Phase 1 — Execution Plan Fundamentals · Beginner to advanced

In Lesson 01, we learned how the database converts SQL into an execution plan, the difference between estimated and actual plans, and why query profiling is necessary.

In this lesson, we will learn how to **read an execution plan systematically, regardless of which database engine generates it.**

Our focus will be on SQL Server, PostgreSQL and MySQL, using our existing e-commerce database schema.

## **Learning objectives**

By the end of this lesson, you should be able to:

- Read execution plan trees and understand parent-child relationships.
- Distinguish data flow from execution order.
- Understand how physical operators communicate.
- Distinguish streaming, blocking and partially blocking operators.
- Interpret estimated rows, actual rows, rows read and loops.
- Calculate cardinality estimation errors and row amplification.
- Understand startup time, total time, inclusive time and exclusive time.
- Trace repeated execution and identify expensive subtrees.
- Understand the differences between SQL Server, PostgreSQL and MySQL execution plans.
- Systematically locate performance bottlenecks in complex multi-table queries.

# **1. Understanding the execution plan tree**

## **1.1 Why is an execution plan a tree?**

A SQL query is not generally executed as a single operation. It is decomposed into multiple smaller physical operations, called **operators** or **plan nodes**.

Consider:

```
SELECT
    u.country_code,
    COUNT(*) AS total_orders
FROM users u
JOIN orders o
    ON u.user_id = o.user_id
WHERE u.tier = 'premium'
  AND o.status = 'completed'
GROUP BY u.country_code
ORDER BY total_orders DESC;
```

Our existing tables contain:

| Table       | Total rows  |
| ----------- | ----------- |
| users       | 5,000,000   |
| orders      | 50,000,000  |
| order_items | 150,000,000 |
| products    | 500,000     |
| reviews     | 20,000,000  |
| categories  | 5,000       |

The database must perform multiple operations to answer the query:

1. Retrieve users.
2. Filter premium users.
3. Retrieve orders.
4. Filter completed orders.
5. Join users and orders.
6. Group the joined records by country.
7. Count the orders in each group.
8. Sort the results.
9. Return the results.

These operations have dependencies. For example, the aggregation requires joined rows, and the sort requires aggregated results.

That dependency structure forms an execution plan tree.

### **Example execution plan tree**

Data flows from the leaf operators toward the root. All row counts are illustrative teaching assumptions.

## **1.2 The anatomy of a plan tree**

Every execution plan contains some combination of the following.

| Component       | Meaning                           | Example                  |
| --------------- | --------------------------------- | ------------------------ |
| Root node       | Final plan operation              | Sort                     |
| Parent node     | Consumes a child's output         | Hash Aggregate           |
| Child node      | Produces input for its parent     | Hash Join                |
| Leaf node       | Has no child operator             | Table Scan               |
| Unary operator  | Takes one input                   | Sort, Filter             |
| Binary operator | Takes two inputs                  | Hash Join                |
| Subtree         | Operator and its descendants      | Join and both scans      |
| Edge            | Data dependency between operators | Output of scan into join |

Consider this simplified tree:

```
Sort                        <- Root
 |
Hash Aggregate              <- Parent of Hash Join
 |
Hash Join                   <- Binary operator
 |       |
 |       +-- Scan: orders   <- Leaf
 |
 +---------- Scan: users    <- Leaf
```

The most important relationship is this:

**The output of one operator becomes the input of another operator.**

Therefore, unnecessary work introduced in a lower operator can propagate through multiple operators above it.

## **1.3 Physical operators vs logical operations**

When reading a plan, remember that one logical operation can have multiple physical implementations.

| Logical operation | Possible physical operators                 |
| ----------------- | ------------------------------------------- |
| Retrieve rows     | Table Scan, Index Seek, Index Scan          |
| JOIN              | Nested Loop, Hash Join, Merge Join          |
| GROUP BY          | Hash Aggregate, Stream Aggregate            |
| ORDER BY          | Sort, ordered index access                  |
| DISTINCT          | Sort + Unique, Hash Aggregate               |
| WHERE             | Filter, Index Predicate, Residual Predicate |
| LIMIT / TOP       | Limit, Top, Stopkey                         |

For example, the SQL keyword `JOIN` does not mean that a particular join algorithm must be used.

The optimiser chooses a physical algorithm based on its estimates, available indexes, memory and other factors.

# **2. Which direction should you read an execution plan?**

There are three different directions you need to understand.

| Direction             | Purpose                                                     |
| --------------------- | ----------------------------------------------------------- |
| Root to leaves        | Understand what the query is trying to accomplish           |
| Leaves to root        | Trace row flow and identify unnecessary work                |
| Across execution time | Understand when operators execute, repeat, block or overlap |

These are different perspectives on the same execution plan.

## **2.1 SQL Server — right to left**

SQL Server graphical execution plans generally display data flowing from right to left.

The arrows represent rows moving between operators.

In SQL Server, arrow thickness can help visually identify larger row flows, but always inspect the numerical properties rather than relying only on appearance.

You can click an operator and open its Properties window using `F4` in SSMS.

Important properties include actual and estimated row counts, predicates, object names, execution counts and runtime warnings.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **2.2 PostgreSQL — bottom to top**

PostgreSQL displays execution plans as indented text trees.

```
Sort
  -> HashAggregate
       -> Hash Join
            -> Seq Scan on orders
            -> Hash
                 -> Seq Scan on users
```

Indentation determines parent-child relationships.

Notice that the `Hash Join` has two inputs:

- A sequential scan of `orders`.
- A hash table constructed from qualifying `users`.

You must interpret the operator semantics to understand which input is consumed first.

## **2.3 MySQL — indented iterator tree**

MySQL's tree-format execution plans follow a similar structure.

```
EXPLAIN ANALYZE
SELECT
    u.country_code,
    COUNT(*) AS total_orders
FROM users u
JOIN orders o
    ON u.user_id = o.user_id
WHERE u.tier = 'premium'
  AND o.status = 'completed'
GROUP BY u.country_code
ORDER BY total_orders DESC;
```

A possible simplified tree:

```
-> Sort: total_orders DESC
    -> Table scan on <temporary>
        -> Aggregate using temporary table
            -> Inner hash join
                -> Filter: (o.status = 'completed')
                    -> Table scan on o
                -> Hash
                    -> Filter: (u.tier = 'premium')
                        -> Table scan on u
```

MySQL may represent aggregation using temporary-table operators rather than PostgreSQL-style `HashAggregate`.

The terminology differs, but the underlying data dependencies remain recognizable.

## **2.4 Universal operator translation**

| SQL Server              | PostgreSQL                             | MySQL                                          |
| ----------------------- | -------------------------------------- | ---------------------------------------------- |
| Clustered Index Scan    | Seq Scan                               | Table scan (InnoDB)                            |
| Index Seek              | Index Scan with Index Cond             | Index lookup                                   |
| Nonclustered Index Scan | Index Scan                             | Index scan                                     |
| Covering Index Seek     | Index Only Scan                        | Covering index lookup                          |
| Key Lookup              | Heap access associated with index scan | Secondary-to-clustered lookup                  |
| Nested Loops            | Nested Loop                            | Nested loop inner join                         |
| Hash Match (Join)       | Hash Join                              | Inner hash join                                |
| Merge Join              | Merge Join                             | No general native merge-join equivalent        |
| Hash Match (Aggregate)  | HashAggregate                          | Aggregate using temporary table, in some plans |
| Stream Aggregate        | GroupAggregate                         | Group aggregate                                |
| Sort                    | Sort                                   | Sort                                           |
| Table Spool             | Materialize (related behavior)         | Materialize                                    |
| Top                     | Limit                                  | Limit                                          |

These are conceptual mappings, not exact implementation equivalents.

# **3. Data flow is not the same as execution order**

This is one of the most important lessons in reading execution plans.

Many engineers learn that execution plans should be read from bottom to top and assume that the database executes the entire bottom operator before moving to the next operator.

That is incorrect.

Most traditional relational execution engines use some form of an **iterator execution model**, although modern engines also support batch-oriented and other execution approaches.

## **3.1 The Volcano iterator model**

A simplified iterator exposes three operations:

```
open()
next()
close()
```

| Method  | Purpose                     |
| ------- | --------------------------- |
| open()  | Initialize the operator     |
| next()  | Request the next row        |
| close() | Release execution resources |

SQL Server describes analogous iterator methods such as `Open()`, `GetRow()` and `Close()`.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Consider:

```
SELECT order_id, total_amount
FROM orders
WHERE status = 'completed';
```

The plan might be:

```
Filter
  |
Table Scan
```

A simplified implementation looks like this:

```
class Filter:    def next(self):        while True:            row = child.next()            if row is None:                return None            if row.status == "completed":                return row
```

The Filter operator does not necessarily wait for the entire table scan to finish.

Instead, it repeatedly requests rows from the scan and returns qualifying rows as they become available.

### **Interactive iterator execution**

Observe how requests move downward while rows move upward.

Step 1: Initialize execution

The root opens the Filter, which initializes its child Table Scan.

&#x20;Previous

1 / 7

Next&#x20;

There are two directions occurring simultaneously:

- **Control flow:** Parent operators request data from children.
- **Data flow:** Child operators return data to parents.

This explains why operators can execute incrementally rather than strictly one after another.

## **3.2 Row mode vs batch mode**

Traditional row-mode execution processes individual rows through operators.

Batch-oriented execution processes groups of rows at a time, allowing more efficient CPU usage.

**Row mode**

Individual row requests.

**Batch mode**

Multiple rows per processing batch.

For SQL Server plans, inspect:

```
Estimated Execution Mode
Actual Execution Mode
```

Possible values include `Row` and `Batch`.

Batch mode can significantly improve large aggregations, scans and joins, but the actual benefit depends on the workload.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



# **4. Streaming vs blocking operators**

Not every operator can return rows immediately.

This distinction explains why a query might have a long delay before the first result appears.

## **4.1 Streaming operators**

A streaming operator can usually produce output incrementally as it consumes input.

Examples include:

- Index Seek and Index Scan.
- Table Scan.
- Filter.
- Nested Loop Join, in ordinary cases.
- Limit / Top.
- Stream Aggregate when input ordering permits it.

Consider PostgreSQL or MySQL:

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
LIMIT 5;
```

SQL Server equivalent:

```
SELECT TOP (5)
    order_id,
    total_amount
FROM orders
WHERE user_id = 1001;
```

Possible plan:

```
Limit: 5
    |
Index Scan
```

The Limit operator can stop requesting rows after receiving five qualifying records.

The index scan does not necessarily have to consume all matching orders.

## **4.2 Blocking operators**

A blocking operator must consume some or all of its input before returning results.

Consider:

```
SELECT order_id, total_amount
FROM orders
ORDER BY total_amount DESC;
```

Assume there is no suitable ordered index.

```
Sort
  |
Table Scan: 50,000,000 rows
```

The Sort generally needs to consume the input before it can determine which order has the greatest `total_amount`.

### **Streaming versus blocking execution timeline**

Input rows

Output rows

## **4.3 Partially blocking operators**

A Hash Join has two phases.

```
Hash Join
    |
    +-- Probe input: orders
    |
    +-- Build input: users
```

First, the engine constructs a hash table from its build input. It then probes that hash table using the other input.

The build phase must generally complete before normal probing can produce joined results.

The join is blocking with respect to its build input, but can stream results during the probe phase.

## **4.4 Operator behavior reference**

| Operator            | Typical behavior                          | First-row latency risk              |
| ------------------- | ----------------------------------------- | ----------------------------------- |
| Index Seek          | Streaming                                 | Low                                 |
| Table Scan          | Streaming                                 | Depends on filtering                |
| Filter              | Streaming                                 | Depends on selectivity              |
| Nested Loop         | Streaming                                 | Depends on inner input              |
| Hash Join           | Partially blocking                        | Build phase                         |
| Merge Join          | Usually streaming once inputs are ordered | Sorting or duplicate handling       |
| Sort                | Blocking                                  | High with large input               |
| Hash Aggregate      | Generally blocking                        | High with large input               |
| Stream Aggregate    | Group-by-group                            | Depends on group size               |
| Scalar Aggregate    | Blocking for a full-input aggregate       | Must consume input                  |
| Limit               | Streaming                                 | Usually low                         |
| Materialize / Spool | Implementation-dependent                  | May buffer or eagerly consume input |

### **Why this matters for application latency**

Imagine an API returning 100,000 records.

A streaming plan might deliver its first row after 2 ms and finish after 2 seconds.

A blocking plan might deliver its first row after 1.9 seconds and finish after 2 seconds.

Their total execution time is identical, but the user experience can be very different.

# **5. Cardinality — understanding the number of rows**

Cardinality is the number of rows produced by an operator.

Every major execution-plan investigation should begin with cardinality analysis.

## **5.1 Four different row metrics**

| Metric               | Meaning                                     |
| -------------------- | ------------------------------------------- |
| Estimated rows       | Number of rows the optimiser predicts       |
| Actual rows          | Number of rows actually produced            |
| Rows read / examined | Number of candidate rows accessed or tested |
| Rows removed         | Number of rows rejected by a predicate      |

These measurements are not interchangeable.

Consider:

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Suppose an index on `user_id` identifies 10,000 candidate orders.

Only 100 orders have the required status.

We need to investigate two independent questions:

**Cardinality accuracy:** Did the optimiser correctly predict the output?

**Access efficiency:** How much work was required to produce that output?

In this example, the estimated output of 120 is close to the actual output of 100.

But the database still accessed 10,000 candidates.

An accurate cardinality estimate does not guarantee an efficient execution plan.

## **5.2 Cardinality estimation error — Q-error**

A commonly used symmetric measure is Q-error.

\\[ Q=\max\left(\frac{A}{E},\frac{E}{A}\right) \\]

Where:

- \\(A\\) = actual rows.
- \\(E\\) = estimated rows.

Examples:

| Estimated | Actual  | Q-error | Direction      |
| --------- | ------- | ------- | -------------- |
| 100       | 100     | 1×      | Accurate       |
| 100       | 120     | 1.2×    | Underestimated |
| 100       | 1,000   | 10×     | Underestimated |
| 100       | 10,000  | 100×    | Underestimated |
| 100       | 100,000 | 1,000×  | Underestimated |
| 10,000    | 100     | 100×    | Overestimated  |

Zero-row cases require special handling because the raw formula cannot divide by zero. Report such cases separately or use a documented smoothing convention.

### **Interactive cardinality error calculator**

Estimated rows

Actual rows

Q-error

# **150×**

Estimation direction

## **Underestimated**

Estimated

1,000

Actual

150,000

Major estimation error. Investigate statistics, skew, correlation and parameter sensitivity.

Reset example

## **5.3 What happens when cardinality estimates are wrong?**

Suppose the optimiser predicts that 300 users qualify for a query, but 150,000 users actually qualify.

It might choose Nested Loop because it expects only 300 index lookups into `orders`.

Estimated plan

# **300**

Outer input rows

Nested Loop

## **300 lookups**

Actual execution

# **150,000**

Outer input rows

Nested Loop

## **150,000 lookups**

The optimiser underestimated the input by:

\\[ 150,000 \div 300=500\times \\]

The selected Nested Loop may become inefficient because it performs 500 times more inner executions than anticipated.

The root cause may not be the Nested Loop operator itself.

It may be the cardinality estimation error that caused the optimiser to choose that operator.

## **5.4 Find the first significant estimation error**

Consider:

| Operator         | Estimated rows | Actual rows | Q-error |
| ---------------- | -------------- | ----------- | ------- |
| Scan users       | 300            | 150,000     | 500×    |
| Join orders      | 1,200          | 600,000     | 500×    |
| Join order_items | 3,600          | 1,800,000   | 500×    |
| Join reviews     | 144,000        | 72,000,000  | 500×    |
| Aggregate        | 500            | 600         | 1.2×    |

The reviews join processes 72 million rows, but the first major estimation error occurs at the scan of `users`.

Start investigating there.

An apparently accurate estimate at the final Aggregate does not mean the intermediate estimates were accurate.

# **6. Loops — the hidden multiplier**

This is arguably the most important execution-plan metric to understand after cardinality.

## **6.1 What is a loop?**

A loop represents an execution or invocation of an operator, according to the engine's instrumentation.

Consider:

```
SELECT
    u.user_id,
    o.order_id,
    o.total_amount
FROM users u
JOIN orders o
    ON u.user_id = o.user_id
WHERE u.tier = 'premium'
  AND u.country_code = 'SG'
  AND o.status = 'completed';
```

Possible execution strategy:

```
Nested Loop
    |
    +-- Index Scan: users
    |
    +-- Index Scan: orders
```

The engine retrieves one qualifying user, then searches the orders index for that user's orders.

It repeats the process for every qualifying user.

With 150,000 qualifying users, the inner operator may execute 150,000 times.

## **6.2 PostgreSQL loops**

Consider:

```
Index Scan using idx_orders_user_id on orders o
  (cost=0.56..8.70 rows=4 width=24)
  (actual time=0.010..0.030 rows=4 loops=150000)

  Index Cond: (user_id = u.user_id)
  Filter: (status = 'completed')
  Rows Removed by Filter: 6
```

In PostgreSQL, the displayed actual rows and times are per-loop averages when a node executes multiple times.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



Therefore:

**Total output rows**

\\[ 4\times150,000=600,000 \\]

**Approximate total rows removed**

\\[ 6\times150,000=900,000 \\]

**Approximate candidate rows**

\\[ 600,000+900,000=1,500,000 \\]

**Cumulative inclusive operator time**

\\[ 0.030\text{ ms}\times150,000 =4,500\text{ ms} \\]

A seemingly cheap index access contributes approximately 4.5 seconds of cumulative measured work.

Displayed values may be rounded, so calculated totals are approximate.

## **6.3 SQL Server execution counts**

The equivalent SQL Server Index Seek might have these properties:

```
Physical Operation: Index Seek
Estimated Number of Rows Per Execution: 4
Actual Number of Rows for All Executions: 600000
Actual Number of Executions: 150000
Actual Number of Rows Read: 1500000

Seek Predicates:
    user_id = u.user_id

Predicate:
    status = 'completed'
```

The main difference is that SQL Server's actual row properties can already represent totals across executions.

You should inspect whether the selected property is a total or a per-execution value.

Do not automatically calculate:

```
600000 × 150000
```

That would incorrectly multiply an already aggregated value.

Instead:

\\[ \text{Rows per execution} =\frac{600,000}{150,000} =4 \\]

SQL Server exposes additional execution-related properties, including rebinds and rewinds for relevant operators. These can help explain repeated initialization and reuse of results.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **6.4 MySQL loops**

MySQL `EXPLAIN ANALYZE` might report:

```
-> Filter: (o.status = 'completed')
   (cost=2.75 rows=4)
   (actual time=0.012..0.030 rows=4 loops=150000)

    -> Index lookup on o using idx_orders_user_id
       (user_id=u.user_id)
       (cost=2.50 rows=10)
       (actual time=0.008..0.022 rows=10 loops=150000)
```

Approximate total output:

```
Index lookup:
10 × 150,000 = 1,500,000 rows

Filter:
4 × 150,000 = 600,000 rows

Rejected:
1,500,000 - 600,000 = 900,000 rows
```

MySQL's iterator timing is also averaged across loops when multiple loops occur.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone+1



## **6.5 Interactive loops simulator**

### **Explore the cost of repeated execution**

Inner operator executions

150,000

Rows read per execution

**10**



Rows returned per execution

**4**



Average time per execution

**0.030 ms**



Total candidate rows

# **1,500,000**

Total output rows

# **600,000**

Total rejected rows

# **900,000**

Cumulative inclusive time

# **4.500 s**

Candidate rows

100%

Returned: 40.0%

Rejected: 60.0%

Reset to original exampleCumulative inclusive time is not necessarily equivalent to total query wall-clock time.

The principle is simple:

**Never judge an operator's performance using its per-execution time without checking how many times it executes.**

# **7. Understanding execution timing**

Execution timing is frequently misinterpreted, even by experienced engineers.

You need to distinguish:

| Timing metric       | Meaning                                                                     |
| ------------------- | --------------------------------------------------------------------------- |
| Startup time        | Time until the first output row becomes available                           |
| Total operator time | Time until that invocation completes                                        |
| Inclusive time      | Time including work performed through child operators                       |
| Exclusive time      | Work attributable to the operator itself, under a defined measurement model |
| CPU time            | Processor time consumed                                                     |
| Elapsed time        | Wall-clock time                                                             |
| Planning time       | Time spent preparing or optimising the plan                                 |

## **7.1 Startup time vs total time**

Consider PostgreSQL:

```
Index Scan on orders
  (actual time=0.050..120.000 rows=10000 loops=1)
```

The first value, `0.050`, represents the time to first output.

The second value, `120.000`, represents completion time.

Compare that with:

```
Sort
  (actual time=115.000..120.000 rows=10000 loops=1)
```

Both operators finish after approximately 120 ms.

However:

| Operator   | First row | Completion |
| ---------- | --------- | ---------- |
| Index Scan | 0.05 ms   | 120 ms     |
| Sort       | 115 ms    | 120 ms     |

Before first output

Output available

This timing pattern can help you recognize blocking behavior.

However, a scan can also have high startup latency if it must search through many nonqualifying rows before finding its first match.

Startup time alone does not prove that an operator is blocking.

## **7.2 Inclusive vs exclusive time**

Consider this illustrative serial PostgreSQL plan:

```
Sort
  (actual time=950..1000 rows=200 loops=1)

  -> HashAggregate
       (actual time=850..900 rows=200 loops=1)

       -> Hash Join
            (actual time=100..800 rows=3000000 loops=1)

            -> Seq Scan on orders
                 (actual time=0.05..450 rows=15000000 loops=1)

            -> Hash
                 (actual time=200..200 rows=1000000 loops=1)

                 -> Seq Scan on users
                      (actual time=0.04..150 rows=1000000 loops=1)
```

A common mistake is to add all displayed total times.

```
1000 + 900 + 800 + 450 + 200 + 150
= 3500 ms
```

This is incorrect as a calculation of query elapsed time because parent timings include child work.

The Sort's measured time of 1,000 ms includes work performed by the Aggregate, which includes work performed by the Join.

### **Inclusive timings overlap**

For a simple serial tree with compatible timing counters, an approximate exclusive-time calculation is:

\\[ T\_{\text{exclusive}} \approx T\_{\text{inclusive}} -\sum T\_{\text{immediate children}} \\]

Applying this approximation:

| Operator      | Inclusive | Approx. exclusive |
| ------------- | --------- | ----------------- |
| Sort          | 1,000 ms  | 100 ms            |
| HashAggregate | 900 ms    | 100 ms            |
| Hash Join     | 800 ms    | 150 ms            |
| Orders Scan   | 450 ms    | 450 ms            |
| Hash          | 200 ms    | 50 ms             |
| Users Scan    | 150 ms    | 150 ms            |
| Total         | —         | 1,000 ms          |

Now we have a better understanding of where the work occurs.

The Sort has the highest inclusive time, but the Orders Scan accounts for the largest approximate exclusive contribution.

### **Important limitations**

Do not blindly apply this subtraction formula when the plan involves parallel execution, asynchronous operations, incompatible timing scopes, shared subplans, repeated executions or overlapping work.

For repeated nodes, normalize timings to a compatible total scope before attempting attribution.

Even then, the result is a diagnostic approximation, not a precise CPU profiler.

## **7.3 CPU time vs elapsed time**

Consider a serial query:

```
CPU time:       200 ms
Elapsed time: 5000 ms
```

The query consumed relatively little CPU but took five seconds to finish.

Possible explanations include storage I/O, locking, memory waits, scheduler delays or slow result consumption.

Now consider a parallel query:

```
CPU time:     18000 ms
Elapsed time:  5000 ms
```

CPU time can exceed elapsed time because multiple workers consume CPU simultaneously.

**Serial execution**

Likely dominated by non-CPU time.

**Parallel execution**

CPU work accumulated across four workers.

For SQL Server, enable:

```
SET STATISTICS TIME ON;
```

PostgreSQL's ordinary `EXPLAIN ANALYZE` timings are elapsed operator timings, not a direct breakdown of CPU time.

MySQL also requires additional instrumentation for a comprehensive resource and wait analysis.

# **8. Estimated cost — what it actually means**

Consider a PostgreSQL operator:

```
Hash Join
  (cost=25000.00..450000.00 rows=3000000 width=32)
```

| Field        | Interpretation               |
| ------------ | ---------------------------- |
| 25000.00     | Estimated startup cost       |
| 450000.00    | Estimated total cost         |
| rows=3000000 | Estimated output cardinality |
| width=32     | Estimated output row width   |

Cost is a model-based estimate used to compare candidate execution strategies.

It is not the actual number of milliseconds required to execute the query.

Similarly, SQL Server provides estimated operator costs and estimated subtree costs.

## **8.1 The SQL Server cost percentage trap**

Consider a graphical execution plan:

### **Estimated cost versus observed behavior**

Index Seek

Estimated

5%

Observed

65%

Hash Join

Estimated

20%

Observed

25%

Sort

Estimated

75%

Observed

10%

Illustrative estimated cost percentages versus independently attributed runtime work.

An operator showing 75% of estimated plan cost is not necessarily responsible for 75% of actual elapsed time.

Even in an actual execution plan, the graphical cost percentages generally remain based on optimiser estimates.

Use runtime rows, executions, reads, memory warnings, timing and waits to investigate actual performance.

# **9. Reading seek predicates, filters and residual predicates**

An Index Seek is not automatically efficient.

You must understand which predicates are used to navigate the index and which predicates are evaluated afterward.

Consider:

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Existing index:

```
CREATE INDEX idx_orders_user_id
ON orders (user_id);
```

Conceptual execution:

```
Seek: user_id = 1001
         |
         | 10,000 candidate rows
         v
Filter: status = 'completed'
         |
         | 100 qualifying rows
         v
Result
```

The `user_id` predicate can navigate the index.

The `status` condition may require examination of candidate records and rejection of nonmatching rows.

## **9.1 Database-specific representation**

| Concept              | SQL Server                        | PostgreSQL                    | MySQL                                       |
| -------------------- | --------------------------------- | ----------------------------- | ------------------------------------------- |
| Index navigation     | Seek Predicates                   | Index Cond                    | Index lookup / range condition              |
| Additional filtering | Predicate                         | Filter                        | Filter / attached condition                 |
| Candidate rows       | Actual Number of Rows Read        | Scan-related runtime counters | Child iterator output, examined-row metrics |
| Rejected rows        | Derived from read/output counters | Rows Removed by Filter        | Derived from compatible iterator counts     |

Not all operators expose all these measurements.

In particular, a storage-engine predicate or visibility check may not be fully represented by a simple output-row subtraction.

## **9.2 Read amplification**

A useful diagnostic measure is:

\\[ \text{Read amplification} =\frac{\text{Candidate rows examined}}{\text{Rows returned}} \\]

For our example:

\\[ 10,000\div100=100\times \\]

The database examines 100 candidate rows for every qualifying result row.

Candidate fix:

```
-- PostgreSQL and SQL Server
CREATE INDEX idx_orders_user_status
ON orders (user_id, status)
INCLUDE (order_id, total_amount);
```

MySQL InnoDB equivalent, assuming `order_id` is the primary key:

```
CREATE INDEX idx_orders_user_status
ON orders (user_id, status, total_amount);
```

**Before**

100× read amplification.

**After**

Approximately 1× candidate-row amplification.

The exact page reads and underlying storage operations still require measurement. A covering index also has storage and write-maintenance costs.

# **10. Row flow — the cardinality funnel**

One of the best ways to investigate complex queries is to draw the row flow through the execution plan.

Return to our original six-table anchor query:

```
SELECT
    c.name AS category_name,
    COUNT(DISTINCT o.user_id) AS unique_buyers,
    SUM(oi.quantity * oi.unit_price) AS total_revenue,
    AVG(r.rating) AS avg_rating,
    COUNT(DISTINCT oi.product_id) AS products_sold
FROM order_items oi
JOIN orders o
    ON oi.order_id = o.order_id
JOIN users u
    ON o.user_id = u.user_id
JOIN products p
    ON oi.product_id = p.product_id
JOIN categories c
    ON p.category_id = c.category_id
JOIN reviews r
    ON r.product_id = oi.product_id
WHERE o.status = 'completed'
  AND o.created_at >= NOW() - INTERVAL '90 days'
  AND u.tier IN ('premium', 'enterprise')
  AND u.country_code IN ('SG', 'MY')
  AND p.is_published = TRUE
GROUP BY c.category_id, c.name
HAVING AVG(r.rating) > 4.0
ORDER BY total_revenue DESC
LIMIT 5;
```

Suppose the following row counts are observed.

### **Row-count amplification through the plan**

Qualifying users

150,000

Join orders

600,000

Join order_items

1,800,000

Join published products

1,800,000

Join categories

1,800,000

Join reviews

72,000,000

Aggregate by category

5,000

HAVING filter

600

Sort + Limit

5

Logarithmic bar scale. Counts are illustrative and assume matching categories, published products and an average review fan-out of 40.

## **10.1 Calculate join amplification**

A simple directional amplification measure is:

\\[ \text{Amplification} =\frac{\text{Join output rows}}{\text{Driving input rows}} \\]

| Join stage             | Input     | Output     | Amplification |
| ---------------------- | --------- | ---------- | ------------- |
| Users → Orders         | 150,000   | 600,000    | 4×            |
| Orders → Order Items   | 600,000   | 1,800,000  | 3×            |
| Order Items → Products | 1,800,000 | 1,800,000  | 1×            |
| Products → Categories  | 1,800,000 | 1,800,000  | 1×            |
| Order Items → Reviews  | 1,800,000 | 72,000,000 | 40×           |

A one-to-many join naturally increases row counts. Amplification is not automatically a defect.

However, the reviews join is especially important.

## **10.2 Performance and correctness problem**

Suppose a product has one order item with:

```
quantity   = 2
unit_price = 100
```

The revenue is:

```
2 × 100 = 200
```

The same product has four reviews.

### **Join fan-out**

The execution plan exposes not only a performance problem but also a potential business-metric correctness problem.

The database is doing exactly what the original query requests.

Before optimizing, you must determine whether the intended revenue should be counted once per sold item or once per item-review combination.

The likely business requirement is to count sales independently of reviews.

That requires a semantic correction, not merely an index.

## **10.3 Intermediate row width**

Row count is only one dimension of the work.

Consider the following estimated intermediate data volumes:

| Rows       | Average row width | Approximate data volume |
| ---------- | ----------------- | ----------------------- |
| 1,800,000  | 32 bytes          | 57.6 MB                 |
| 1,800,000  | 200 bytes         | 360 MB                  |
| 72,000,000 | 32 bytes          | 2.304 GB                |
| 72,000,000 | 200 bytes         | 14.4 GB                 |

The formula is:

\\[ \text{Data volume}\approx\text{Rows}\times\text{Row width} \\]

These are simplified decimal-unit estimates of row payload. They are not direct memory-grant requirements, because operator structures, compression, buffering and streaming behavior affect actual resource usage.

Large intermediate rows can increase CPU usage, memory requirements, spill risk and parallel data-exchange costs.

This is why `SELECT *` and unnecessarily wide intermediate projections can affect performance even when row counts remain unchanged.

# **11. Parallel execution plan trees**

So far, our examples have primarily assumed serial execution.

Modern databases can use multiple workers to execute different portions of a plan.

## **11.1 Parallel row flow**

Four illustrative workers collectively scan 50 million rows. Actual worker allocation and leader participation depend on the engine and plan.

Common parallel operators include:

| SQL Server                        | PostgreSQL                                           |
| --------------------------------- | ---------------------------------------------------- |
| Parallelism (Distribute Streams)  | Parallel-aware scan and related execution mechanisms |
| Parallelism (Repartition Streams) | No direct general equivalent in standard PostgreSQL  |
| Parallelism (Gather Streams)      | Gather                                               |
| Ordered gather                    | Gather Merge                                         |
| Partial aggregation strategy      | Partial Aggregate                                    |
| Global aggregation strategy       | Finalize Aggregate                                   |

MySQL InnoDB does not generally expose arbitrary parallel relational operator trees in the same way as SQL Server and PostgreSQL.

## **11.2 Worker skew**

Suppose four workers receive the following amount of work:

### **Uneven worker distribution**

Worker 1

**5M rows**

Worker 2

**5M rows**

Worker 3

**5M rows**

Worker 4

**35M rows**

The ideal average is:

\\[ 50,000,000\div4=12,500,000 \\]

Worker 4 receives 35 million rows.

\\[ 35,000,000\div12,500,000=2.8 \\]

The busiest worker handles 2.8 times the ideal average.

If the workers perform similar work per row, uneven distribution can reduce the benefits of parallelism.

A query may consume substantial total CPU while waiting for one heavily loaded worker to finish.

This is called **parallel worker skew**.

## **11.3 Parallel loops and timing**

In PostgreSQL, a parallel scan might display multiple loops representing participating processes rather than repeated parameterized index lookups.

Therefore, `loops > 1` does not automatically mean a problematic Nested Loop.

In SQL Server, runtime counters may be available per thread in the execution-plan XML.

Always establish:

- Which workers executed the operator.
- Whether rows are per worker, per invocation or aggregated.
- Whether timing represents elapsed time or cumulative work.
- Whether the operator belongs to a serial or parallel execution region.

Only then perform calculations.

# **12. Complete worked execution plan — PostgreSQL**

We will now apply everything to a realistic two-table query using our existing schema.

```
EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS
)
SELECT
    u.country_code,
    COUNT(*) AS total_orders,
    SUM(o.total_amount) AS total_revenue
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.tier IN ('premium', 'enterprise')
  AND u.country_code IN ('SG', 'MY')
  AND o.status = 'completed'
GROUP BY u.country_code
ORDER BY total_revenue DESC;
```

## **12.1 Illustrative bad execution plan**

```
Sort
  (cost=8500.00..8500.01 rows=2 width=43)
  (actual time=6400.020..6400.025 rows=2 loops=1)

  Sort Key: (sum(o.total_amount)) DESC
  Sort Method: quicksort  Memory: 25kB
  Buffers: shared hit=600000 read=150000

  -> HashAggregate
       (cost=8499.96..8499.99 rows=2 width=43)
       (actual time=6400.000..6400.005 rows=2 loops=1)

       Group Key: u.country_code
       Batches: 1  Memory Usage: 24kB
       Buffers: shared hit=600000 read=150000

       -> Nested Loop
            (cost=0.99..8490.96 rows=1200 width=15)
            (actual time=0.080..6100.000
             rows=600000 loops=1)

            Buffers: shared hit=600000 read=150000

            -> Index Scan using idx_users_tier_country
                 on users u
                 (cost=0.43..120.00 rows=300 width=11)
                 (actual time=0.030..180.000
                  rows=150000 loops=1)

                 Index Cond:
                   ((tier = ANY ('{premium,enterprise}'))
                    AND
                    (country_code = ANY ('{SG,MY}')))

                 Buffers: shared hit=2000 read=1000

            -> Index Scan using idx_orders_user_id
                 on orders o
                 (cost=0.56..27.86 rows=4 width=20)
                 (actual time=0.010..0.037
                  rows=4 loops=150000)

                 Index Cond: (user_id = u.user_id)
                 Filter: (status = 'completed')
                 Rows Removed by Filter: 6

                 Buffers: shared hit=598000 read=149000

Planning Time: 1.250 ms
Execution Time: 6400.200 ms
```

The values form a constructed teaching plan, not output captured from a running PostgreSQL server.

## **12.2 Annotated plan tree**

Select an operator to investigate its runtime properties.

Sort2 rowsEstimated: 2 · Loops: 1

HashAggregate2 rowsEstimated: 2 · Loops: 1

Nested Loop600,000 rowsEstimated: 1,200 · Loops: 1

Users Index Scan150,000 rows / loop1 loops

Orders Index Scan4 rows / loop150,000 loops

**Users Index Scan — investigation**

Estimated rows per loop

## **300**

Actual rows per loop

## **150,000**

Total output rows

## **150,000**

Q-error

## **500.0×**

First significant cardinality error: 500× underestimation. This drives unexpected inner executions.

## **12.3 Build the diagnostic worksheet**

| Operator          | Estimated / loop | Actual / loop | Loops   | Total actual rows |
| ----------------- | ---------------- | ------------- | ------- | ----------------- |
| Users Index Scan  | 300              | 150,000       | 1       | 150,000           |
| Orders Index Scan | 4                | 4             | 150,000 | 600,000           |
| Nested Loop       | 1,200            | 600,000       | 1       | 600,000           |
| HashAggregate     | 2                | 2             | 1       | 2                 |
| Sort              | 2                | 2             | 1       | 2                 |

Key findings:

**Finding A — Cardinality error**

\\[ 150,000\div300=500\times \\]

The major estimation error originates at the Users Index Scan.

**Finding B — Repeated execution**

\\[ 150,000\times0.037=5,550\text{ ms} \\]

The Orders Index Scan contributes a large amount of cumulative work.

**Finding C — Residual filtering**

\\[ 6\times150,000=900,000 \\]

Approximately 900,000 order records are rejected by the additional status filter.

**Finding D — Memory**

The Sort uses only 25 kB and the HashAggregate reports one batch. These operators are unlikely to be the primary memory bottleneck in this example.

**Finding E — Buffer activity**

\\[ 600,000+150,000=750,000 \\]

The root reports 750,000 shared-buffer accesses.

Do not add the buffer counts from every parent and child. PostgreSQL's plan buffer counters include descendant activity.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **12.4 Candidate fixes**

First, investigate the data distribution of `tier` and `country_code`.

```
SELECT
    tier,
    country_code,
    COUNT(*) AS user_count
FROM users
GROUP BY tier, country_code
ORDER BY user_count DESC;
```

Inspect statistics:

```
SELECT
    attname,
    n_distinct,
    most_common_vals,
    most_common_freqs
FROM pg_stats
WHERE schemaname = 'public'
  AND tablename = 'users'
  AND attname IN ('tier', 'country_code');
```

If the columns are correlated, PostgreSQL extended statistics may improve estimates.

```
CREATE STATISTICS st_users_tier_country
    (dependencies, mcv)
ON tier, country_code
FROM users;

ANALYZE users;
```

Then investigate a suitable orders index:

```
CREATE INDEX idx_orders_user_status
ON orders (user_id, status)
INCLUDE (total_amount);
```

Do not assume that either change guarantees a particular join algorithm.

Re-run the actual plan and measure the result.

## **12.5 Possible improved execution plan**

```
Sort
  (actual time=1900.010..1900.015 rows=2 loops=1)

  Sort Method: quicksort  Memory: 25kB

  -> HashAggregate
       (actual time=1900.000..1900.005 rows=2 loops=1)

       Batches: 1  Memory Usage: 24kB

       -> Nested Loop
            (cost=1.00..500000.00 rows=580000 width=15)
            (actual time=0.080..1650.000
             rows=600000 loops=1)

            -> Index Scan using idx_users_tier_country
                 on users u

                 (cost=0.43..20000.00 rows=145000 width=11)
                 (actual time=0.030..180.000
                  rows=150000 loops=1)

            -> Index Only Scan using idx_orders_user_status
                 on orders o

                 (actual time=0.004..0.008
                  rows=4 loops=150000)

                 Index Cond:
                   ((user_id = u.user_id)
                    AND (status = 'completed'))

                 Heap Fetches: 0

Execution Time: 1900.100 ms
```

The improved plan still uses Nested Loop.

This is intentional.

The goal of optimization is not to eliminate Nested Loop. It is to reduce unnecessary work and choose an appropriate strategy.

| Metric                             | Before   | After    |
| ---------------------------------- | -------- | -------- |
| Estimated users                    | 300      | 145,000  |
| Actual users                       | 150,000  | 150,000  |
| User Q-error                       | 500×     | 1.034×   |
| Inner executions                   | 150,000  | 150,000  |
| Inner time per loop                | 0.037 ms | 0.008 ms |
| Cumulative inner time              | 5,550 ms | 1,200 ms |
| Orders rejected by residual filter | 900,000  | 0        |
| Execution time                     | 6,400 ms | 1,900 ms |

### **Illustrative improvement**

Execution-time reduction

# **70.3%**

Speedup

# **3.37×**

Before

**6,400 ms**



After

**1,900 ms**



A Hash Join might also be an appropriate alternative depending on the orders data distribution and cost of reading its input.

# **13. Complete worked execution plan — SQL Server**

## **13.1 Capture the actual plan**

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
SET STATISTICS XML ON;

SELECT
    u.country_code,
    COUNT(*) AS total_orders,
    SUM(o.total_amount) AS total_revenue
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.tier IN ('premium', 'enterprise')
  AND u.country_code IN ('SG', 'MY')
  AND o.status = 'completed'
GROUP BY u.country_code
ORDER BY total_revenue DESC;

SET STATISTICS XML OFF;
SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

Alternatively, use `Ctrl + M` in SSMS and execute the query.

## **13.2 Conceptual graphical plan**

Conceptual representation of a serial SQL Server execution plan.

## **13.3 Inspect the Users Index Seek**

Illustrative operator properties:

```
Physical Operation:
    Index Seek

Estimated Number of Rows Per Execution:
    300

Actual Number of Rows for All Executions:
    150000

Actual Number of Executions:
    1

Actual Number of Rows Read:
    150000

Object:
    dbo.users.idx_users_tier_country
```

Diagnosis:

```
Access amplification:
150000 / 150000 = 1

Cardinality estimation error:
150000 / 300 = 500
```

The access method efficiently retrieves matching records, but the estimate is inaccurate.

This is an estimation problem rather than primarily an index-access problem.

## **13.4 Inspect the Orders Index Seek**

```
Physical Operation:
    Index Seek

Estimated Number of Rows Per Execution:
    4

Actual Number of Rows for All Executions:
    600000

Actual Number of Executions:
    150000

Actual Number of Rows Read:
    1500000

Seek Predicate:
    orders.user_id = users.user_id

Predicate:
    orders.status = 'completed'
```

The order-access amplification is:

\\[ 1,500,000\div600,000=2.5\times \\]

Actual average rows per execution:

\\[ 600,000\div150,000=4 \\]

The inner operator's per-execution estimate is accurate.

However, the unexpectedly large number of outer rows causes an unexpectedly large number of executions.

## **13.5 STATISTICS IO**

Example output:

```
Table 'users'.
Scan count 1,
logical reads 4200,
physical reads 40,
read-ahead reads 500.

Table 'orders'.
Scan count 150000,
logical reads 680000,
physical reads 12000,
read-ahead reads 2000.

Table 'Worktable'.
Scan count 0,
logical reads 0,
physical reads 0,
read-ahead reads 0.
```

| Counter          | Interpretation                                                             |
| ---------------- | -------------------------------------------------------------------------- |
| Scan count       | Number of qualifying scan or seek starts under SQL Server's counting rules |
| Logical reads    | Data pages accessed through the buffer cache                               |
| Physical reads   | Pages read from storage under this counter                                 |
| Read-ahead reads | Pages prefetched into the cache                                            |

Scan count is not universally identical to operator execution count, but a very high scan count can help identify repeated accesses.

Logical read volume for orders:

\\[ 680,000\times8192 =5,570,560,000\text{ bytes} \\]

That is approximately 5.57 GB of logical page-access volume.

It does not mean 5.57 GB of distinct data was fetched from physical storage. Repeated accesses to the same cached pages are counted.

## **13.6 STATISTICS TIME**

```
SQL Server Execution Times:
    CPU time = 4100 ms,
    elapsed time = 6900 ms.
```

For this illustrative serial execution:

```
Elapsed time: 6.9 seconds
CPU time:     4.1 seconds
Difference:   2.8 seconds
```

The difference suggests significant non-CPU time, but does not establish exactly which waits occurred.

Use wait instrumentation to investigate that separately.

## **13.7 SQL Server candidate optimization**

Inspect existing statistics:

```
SELECT
    s.name AS statistics_name,
    p.last_updated,
    p.rows,
    p.rows_sampled,
    p.modification_counter
FROM sys.stats AS s
CROSS APPLY sys.dm_db_stats_properties(
    s.object_id,
    s.stats_id
) AS p
WHERE s.object_id = OBJECT_ID('dbo.users');
```

Inspect a relevant histogram:

```
DBCC SHOW_STATISTICS (
    'dbo.users',
    'idx_users_tier_country'
);
```

Consider multi-column statistics where appropriate:

```
CREATE STATISTICS st_users_tier_country
ON dbo.users (tier, country_code);
```

SQL Server multi-column statistics contain density information for key prefixes, but their histogram is on the leading statistics column. They do not provide the same multivariate frequency model as PostgreSQL MCV statistics.

A covering candidate index:

```
CREATE INDEX idx_orders_user_status
ON dbo.orders (user_id, status)
INCLUDE (total_amount);
```

Then capture a new actual plan and compare actual rows, executions, logical reads, CPU and elapsed time.

# **14. Complete worked execution plan — MySQL**

## **14.1 Capture runtime iterator information**

```
EXPLAIN ANALYZE
SELECT
    u.country_code,
    COUNT(*) AS total_orders,
    SUM(o.total_amount) AS total_revenue
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.tier IN ('premium', 'enterprise')
  AND u.country_code IN ('SG', 'MY')
  AND o.status = 'completed'
GROUP BY u.country_code
ORDER BY total_revenue DESC;
```

## **14.2 Illustrative plan**

```
-> Sort: total_revenue DESC
   (actual time=6800.10..6800.12 rows=2 loops=1)

    -> Table scan on <temporary>
       (actual time=6800.05..6800.06 rows=2 loops=1)

        -> Aggregate using temporary table
           (actual time=6800.00..6800.02 rows=2 loops=1)

            -> Nested loop inner join
               (cost=9200 rows=1200)
               (actual time=0.10..6400.00
                rows=600000 loops=1)

                -> Index range scan on u
                   using idx_users_tier_country
                   (cost=100 rows=300)
                   (actual time=0.04..210.00
                    rows=150000 loops=1)

                -> Filter: (o.status = 'completed')
                   (cost=3.80 rows=4)
                   (actual time=0.012..0.037
                    rows=4 loops=150000)

                    -> Index lookup on o
                       using idx_orders_user_id
                       (user_id=u.user_id)
                       (cost=3.50 rows=10)
                       (actual time=0.008..0.025
                        rows=10 loops=150000)
```

The same underlying problems are visible:

| Finding                  | Evidence                        |
| ------------------------ | ------------------------------- |
| Incorrect outer estimate | 300 estimated vs 150,000 actual |
| Repeated work            | 150,000 inner loops             |
| Candidate rows examined  | 10 × 150,000                    |
| Rows returned            | 4 × 150,000                     |
| Rows rejected            | Approximately 900,000           |
| Cumulative Filter time   | 0.037 × 150,000 = 5,550 ms      |

Remember that the Filter's timing includes its child iterator.

Do not add the cumulative Index Lookup time to the cumulative Filter time as if they represent entirely independent work.

## **14.3 Additional MySQL profiling**

For workload-level information, inspect Performance Schema statement summaries.

```
SELECT
    DIGEST_TEXT,
    COUNT_STAR,
    SUM_TIMER_WAIT / 1000000000000 AS total_seconds,
    AVG_TIMER_WAIT / 1000000000 AS avg_ms,
    SUM_ROWS_EXAMINED,
    SUM_ROWS_SENT,
    SUM_CREATED_TMP_DISK_TABLES
FROM performance_schema
    .events_statements_summary_by_digest
WHERE DIGEST_TEXT IS NOT NULL
ORDER BY SUM_TIMER_WAIT DESC
LIMIT 20;
```

Performance Schema timing values are normalized to picoseconds for these timer fields.

This information is aggregated by normalized statement digest, not a precise operator-level breakdown of one execution.

## **14.4 Candidate fixes**

Refresh relevant table statistics in a controlled environment:

```
ANALYZE TABLE users, orders;
```

Investigate whether appropriate indexes or histograms can improve the estimates.

```
ANALYZE TABLE users
UPDATE HISTOGRAM ON tier, country_code
WITH 128 BUCKETS;
```

MySQL histograms are single-column distributions. They do not directly capture arbitrary joint correlation between `tier` and `country_code`.

Candidate index:

```
CREATE INDEX idx_orders_user_status
ON orders (user_id, status, total_amount);
```

A possible improved inner iterator:

```
-> Covering index lookup on o
   using idx_orders_user_status
   (user_id=u.user_id, status='completed')

   (actual time=0.004..0.009
    rows=4 loops=150000)
```

The separate residual Filter may no longer be necessary for these predicates.

# **15. Universal execution plan diagnostic framework**

When you receive an unfamiliar execution plan, follow this sequence.

1

**Identify the query context**

Parameters, expected results, latency and workload.

2

**Read the root**

Final operations, sorting, aggregation and output cardinality.

3

**Identify leaf operators**

Tables, indexes, scans and access predicates.

4

**Trace actual row flow**

Find unexpectedly large reductions and amplification.

5

**Compare estimated and actual rows**

Locate the first significant cardinality error.

6

**Inspect execution counts**

Calculate the total repeated work.

7

**Attribute expensive work**

Timing, reads, CPU, memory, spills and waits.

8

**Form a root-cause hypothesis**

Identify why the observed work is occurring.

9

**Apply a controlled change**

Statistics, indexes, query shape or concurrency.

10

**Verify the outcome**

Same intended results, less work, improved workload latency.

## **15.1 Root-cause decision matrix**

| Observation                                    | Investigate first                                        |
| ---------------------------------------------- | -------------------------------------------------------- |
| Large estimate error                           | Statistics, skew, correlation, parameter sensitivity     |
| Accurate estimate but huge candidate-row count | Access path and index design                             |
| High loops                                     | Outer input cardinality and repeated execution           |
| Large join output                              | Join relationships and fan-out                           |
| High startup time                              | Blocking operators or delayed qualifying rows            |
| Large sort input                               | Ordering requirements and unnecessary upstream rows      |
| Spill warnings                                 | Memory availability, estimates, row count and width      |
| High logical reads                             | Repeated access and scan volume                          |
| Low CPU but high elapsed time                  | Waits, blocking and I/O                                  |
| CPU exceeds elapsed time                       | Parallel worker consumption                              |
| Uneven worker row distribution                 | Parallel skew                                            |
| Efficient plan but slow API                    | Fetching, network, application processing and contention |

# **16. Practical laboratories**

These are hands-on exercises, not a knowledge assessment. Run them against a development or disposable test database.

All laboratories reuse our existing `users`, `orders`, `order_items`, `products`, `categories` and `reviews` schema.

## **Laboratory 01 — Trace an execution plan from leaf to root**

**Objective:** Understand operator dependencies.

```
SELECT
    user_id,
    COUNT(*) AS total_orders
FROM orders
WHERE status = 'completed'
GROUP BY user_id
ORDER BY total_orders DESC;
```

Capture the actual plan using your database-specific profiling command.

Create a worksheet:

| Operator            | Child input   | Estimated rows | Actual rows | Loops |
| ------------------- | ------------- | -------------- | ----------- | ----- |
| Scan                | orders        |                |             |       |
| Filter, if separate | Scan          |                |             |       |
| Aggregate           | Filter / Scan |                |             |       |
| Sort                | Aggregate     |                |             |       |

Your goal is to identify where rows are removed, grouped and sorted.

Expected observations include either ordered or unordered aggregation strategies, with a Sort where necessary to satisfy the final ordering.

## **Laboratory 02 — Observe streaming and blocking behavior**

**Objective:** Understand first-row versus completion latency.

Run the following two PostgreSQL or MySQL queries:

```
-- Query A
SELECT order_id, total_amount
FROM orders
LIMIT 10;
```

```
-- Query B
SELECT order_id, total_amount
FROM orders
ORDER BY total_amount DESC
LIMIT 10;
```

SQL Server equivalents:

```
SELECT TOP (10)
    order_id, total_amount
FROM orders;
```

```
SELECT TOP (10)
    order_id, total_amount
FROM orders
ORDER BY total_amount DESC;
```

Capture actual plans.

Without a suitable index providing the requested `total_amount` order, Query B may need to inspect substantially more rows than Query A.

Even a top-N sort can require consuming all candidate input before returning the highest-ranked records.

In a test environment, create:

```
CREATE INDEX idx_orders_total_amount
ON orders (total_amount DESC);
```

Repeat the experiment.

The expected learning outcome is that an ordered index can sometimes eliminate explicit sorting and enable early termination.

These two queries intentionally request different result semantics; compare Query B before and after indexing to verify a result-preserving optimization.

## **Laboratory 03 — Investigate the loops multiplier**

**Objective:** Observe repeated inner-operator execution.

```
SELECT
    u.user_id,
    o.order_id,
    o.total_amount
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.country_code = 'SG'
  AND u.tier = 'premium'
  AND o.status = 'completed';
```

If the database chooses Nested Loop, record the outer input rows, inner executions, inner output rows and filtering metrics.

Then modify the filter to include more countries:

```
SELECT
    u.user_id,
    o.order_id,
    o.total_amount
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.country_code IN ('SG', 'MY')
  AND u.tier = 'premium'
  AND o.status = 'completed';
```

Observe whether the optimiser retains Nested Loop or changes to another algorithm.

The objective is to understand how a change in input cardinality affects physical plan selection.

A Hash Join or another strategy is also a valid laboratory outcome.

## **Laboratory 04 — Measure join fan-out**

**Objective:** Detect unexpectedly large intermediate results.

Start with:

```
SELECT COUNT(*) AS total_rows
FROM order_items oi
JOIN products p
    ON oi.product_id = p.product_id
WHERE p.is_published = TRUE;
```

Then add reviews:

```
SELECT COUNT(*) AS total_rows
FROM order_items oi
JOIN products p
    ON oi.product_id = p.product_id
JOIN reviews r
    ON r.product_id = p.product_id
WHERE p.is_published = TRUE;
```

For SQL Server, replace `TRUE` with `1` if `is_published` is a `BIT` column.

Use a small test dataset or restrictive product filter to avoid executing an unnecessarily large join.

Compare the actual join output cardinality.

\\[ \text{Fan-out} =\frac{\text{Rows after adding reviews}} {\text{Rows before adding reviews}} \\]

The expected learning outcome is understanding how one-to-many joins amplify work and may change aggregate semantics.

## **Laboratory 05 — Improve a residual predicate**

**Objective:** Observe the effect of composite and covering indexes.

Baseline query:

```
SELECT
    order_id,
    total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Capture the original execution plan and record:

| Metric                          | Before | After |
| ------------------------------- | ------ | ----- |
| Physical operator               |        |       |
| Estimated rows                  |        |       |
| Actual rows                     |        |       |
| Candidate rows read             |        |       |
| Logical reads / buffer accesses |        |       |
| CPU time, if available          |        |       |
| Elapsed time                    |        |       |
| Index predicates                |        |       |
| Residual predicates             |        |       |

Create the previously discussed composite covering index in your test environment.

Re-run the query multiple times under comparable conditions.

Look for changes in actual rows read, index navigation, residual filtering and overall resource consumption.

If the database already has an equivalent index, use the existing baseline rather than adding a redundant index.

# **17. Connecting execution plans to p50, p95 and p99 latency**

Execution-plan investigations often focus on one slow query execution. Production engineering must also consider performance distributions.

Consider this illustrative workload:

Before optimization

After optimization

0 ms2K ms4K ms6K ms8K msp50p95p99

| Percentile | Before   | After  |
| ---------- | -------- | ------ |
| p50        | 25 ms    | 20 ms  |
| p95        | 850 ms   | 65 ms  |
| p99        | 6,400 ms | 180 ms |

The median latency improves only slightly, but the worst-performing portion of the workload improves dramatically.

This can happen when an optimization addresses parameter sensitivity, repeated lookups, memory spills or another issue affecting only certain executions.

A single execution plan cannot establish percentile latency. You need repeated measurements from a representative workload or production telemetry.

# **18. Lesson 02 — Reference cheat sheet**

## **Core calculations**

| Metric                                 | Formula                                     |
| -------------------------------------- | ------------------------------------------- |
| Total output rows, per-loop counters   | Actual rows × loops                         |
| Total rejected rows, per-loop counters | Removed rows × loops                        |
| Cumulative inclusive time              | Average inclusive time × loops              |
| Q-error                                | max(actual / estimated, estimated / actual) |
| Read amplification                     | Candidate rows / output rows                |
| Join amplification                     | Join output / selected input                |
| Approximate row payload                | Rows × row width                            |
| Speedup                                | Original time / improved time               |
| Percentage reduction                   | (Original − improved) / original × 100      |

## **Cross-database terminology**

| Concept               | SQL Server                  | PostgreSQL                       | MySQL                                   |
| --------------------- | --------------------------- | -------------------------------- | --------------------------------------- |
| Estimated cardinality | Estimated Number of Rows    | rows in cost section             | rows in cost section                    |
| Runtime cardinality   | Actual Number of Rows       | actual rows                      | actual rows                             |
| Repeated execution    | Actual Number of Executions | loops                            | loops                                   |
| Candidate access      | Actual Number of Rows Read  | Scan counters and filter metrics | Child iterator and examined-row metrics |
| Actual timing         | Operator runtime properties | actual time                      | actual time                             |
| Query I/O             | STATISTICS IO               | BUFFERS                          | Performance Schema                      |
| Predicate navigation  | Seek Predicate              | Index Cond                       | Index lookup condition                  |
| Additional filtering  | Predicate                   | Filter                           | Filter                                  |
| Plan format           | Graphical / XML             | Text / JSON                      | Tree / supported structured formats     |

## **Execution plan red flags**

| Red flag                               | Meaning to investigate                         |
| -------------------------------------- | ---------------------------------------------- |
| 100× or greater cardinality error      | Potentially incorrect optimisation assumptions |
| Small per-loop time but enormous loops | Hidden cumulative work                         |
| High rows read but low rows returned   | Inefficient candidate access                   |
| Unexpected join fan-out                | Excessive work or correctness issue            |
| Large blocking operator input          | Increased first-row latency                    |
| Large row width                        | Higher memory and transfer costs               |
| High logical reads                     | Excessive page-access activity                 |
| Hash or sort spill                     | Insufficient effective memory for the work     |
| Heavy worker imbalance                 | Parallel execution inefficiency                |
| Large estimated cost percentage alone  | Not sufficient evidence of a bottleneck        |

## **19. Official documentation for deeper study**

| Database   | Reference                                                                                                                                                                      |
| ---------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| PostgreSQL | [Using EXPLAIN](https://www.postgresql.org/docs/18/using-explain.html?utm_source=chatgpt.com)                                                                                  |
| PostgreSQL | [EXPLAIN command reference](https://www.postgresql.org/docs/18/sql-explain.html?utm_source=chatgpt.com)                                                                        |
| SQL Server | [Logical and physical Showplan operators](https://learn.microsoft.com/en-us/sql/relational-databases/showplan-logical-and-physical-operators-reference?utm_source=chatgpt.com) |
| SQL Server | [Query processing architecture](https://learn.microsoft.com/en-us/sql/relational-databases/query-processing-architecture-guide?utm_source=chatgpt.com)                         |
| SQL Server | [Analyze an actual execution plan](https://learn.microsoft.com/en-us/sql/relational-databases/performance/analyze-an-actual-execution-plan?utm_source=chatgpt.com)             |
| MySQL      | [EXPLAIN statement reference](https://dev.mysql.com/doc/refman/8.4/en/explain.html?utm_source=chatgpt.com)                                                                     |
| MySQL      | [Understanding EXPLAIN ANALYZE](https://dev.mysql.com/blog-archive/mysql-explain-analyze/?utm_source=chatgpt.com)                                                              |

**Technical scope:** The execution-plan examples, timings and benchmark comparisons in this lesson are constructed teaching examples. They have not been executed against a live SQL Server, PostgreSQL or MySQL database. The practical laboratories are provided for hands-on verification against your own environment.

# **20. What you must remember from Lesson 02**

The fundamental performance engineering principle is:

**Every execution plan is a network of work-producing and work-consuming operators. Your job is to determine how much work each operator performs, why it performs that work, how often it repeats, and how that work affects the entire query.**

When you see a slow plan, do not immediately focus on the most expensive-looking icon.

Follow the rows. Follow the loops. Follow the resource consumption. Find where the optimiser's expectations diverge from actual execution.

Then investigate the root cause.

# **Next lesson — Lesson 03**

## **Physical Access Operators: Scan, Seek, Lookup & Bitmap**

The next lesson will examine the physical operators responsible for retrieving data from storage.

| Topic                      | What we will investigate                              |
| -------------------------- | ----------------------------------------------------- |
| Table Scan                 | When a full scan is efficient or inefficient          |
| Sequential Scan            | Page access and filtering costs                       |
| Clustered Index Scan       | Scanning a clustered B-tree                           |
| Index Seek                 | Equality seeks, range seeks and residual predicates   |
| Index Scan                 | Full and partial index traversal                      |
| Key Lookup                 | Repeated base-table access                            |
| RID Lookup                 | Heap row retrieval                                    |
| Index Only Scan            | Covering indexes and PostgreSQL visibility checks     |
| Bitmap Index Scan          | Building row-location bitmaps                         |
| Bitmap Heap Scan           | Grouped heap-page access                              |
| Index Merge                | Combining index access paths                          |
| Seek vs Scan tipping point | Why optimisers deliberately choose scans              |
| Read amplification         | Rows examined versus rows returned                    |
| SARGability                | How expressions affect index navigation               |
| Logical and physical reads | Understanding the true cost of accessing data         |
| Practical laboratories     | Before-and-after execution plans across three engines |

This is where we will deeply investigate why an Index Seek can sometimes be worse than a Table Scan, using execution plans and measurable storage-access costs.

Start Lesson 03&#x20;
