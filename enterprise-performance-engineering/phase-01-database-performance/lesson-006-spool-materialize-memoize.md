---
status: learning
tags: [databases, query-profiler, physical-operators]
updated: 2026-12
---

# **Lesson 06 — Spool, Materialize, Memoize & Intermediate Result Operators**

Phase 2 — Physical Operator Mastery · Database Performance Engineering

In the previous lessons, we studied the major operators responsible for retrieving, joining, sorting and aggregating data.

Now we will investigate a more subtle part of database execution: **how database engines store, buffer, cache and reuse intermediate results during query execution.**

These operators are particularly interesting because they can represent either an intelligent optimization or a significant performance bottleneck.

For example:

- A Spool can prevent a table from being scanned one million times.
- A Materialize operator can buffer an expensive intermediate result for reuse.
- A Memoize operator can reduce one million index lookups to only a few thousand.
- A materialized CTE can prevent repeated computation but also block predicate pushdown.
- A temporary intermediate structure can consume gigabytes of storage.
- A Spool can be essential for the correctness of an UPDATE operation.

Our objective is to understand when intermediate-result storage is beneficial, when it is harmful, and how to distinguish those situations by reading actual execution plans.

We will continue with SQL Server, PostgreSQL and MySQL using our established e-commerce schema.

## **Lesson roadmap**

| Section | Topic                                               |
| ------- | --------------------------------------------------- |
| 01      | Intermediate results and execution pipelines        |
| 02      | Iterator lifecycle and repeated execution           |
| 03      | Rebinds, Rewinds and Rescans                        |
| 04      | SQL Server Table Spool                              |
| 05      | Eager Spool vs Lazy Spool                           |
| 06      | Index Spool                                         |
| 07      | Row Count Spool                                     |
| 08      | Window Spool                                        |
| 09      | PostgreSQL Materialize                              |
| 10      | PostgreSQL Memoize                                  |
| 11      | Cache hit ratios, evictions and memory calculations |
| 12      | MySQL materialization and temporary tables          |
| 13      | CTE inlining vs materialization                     |
| 14      | Derived tables and optimization fences              |
| 15      | Correlated subqueries and decorrelation             |
| 16      | Explicit temporary tables                           |
| 17      | Halloween protection                                |
| 18      | Memory, disk and temporary-storage diagnostics      |
| 19      | Cost-based materialization decisions                |
| 20      | Cross-database before-and-after investigations      |
| 21      | Six-table anchor-query investigation                |
| 22      | Advanced anti-patterns                              |
| 23      | Practical laboratories                              |
| 24      | Production troubleshooting framework                |
| 25      | Reference cheat sheet                               |

The primary reference platforms are modern SQL Server, PostgreSQL 18 and MySQL 8.4 InnoDB. Execution plans, memory calculations and benchmark numbers are constructed teaching examples rather than live measurements.

# **1. Intermediate results and execution pipelines**

## **1.1 What is an intermediate result?**

An intermediate result is a set or stream of records produced by one operation for consumption by another operation before the final query result is returned.

Consider:

```
SELECT
    u.country_code,
    SUM(o.total_amount) AS total_revenue
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE o.status = 'completed'
GROUP BY u.country_code;
```

Our established production-scale database:

| Table       | Records     |
| ----------- | ----------- |
| users       | 5,000,000   |
| orders      | 50,000,000  |
| order_items | 150,000,000 |
| products    | 500,000     |
| reviews     | 20,000,000  |
| categories  | 5,000       |

The database could produce several intermediate results.

The important distinction is that an intermediate result is not necessarily a physically materialized table.

It might exist only as a stream of records passing between operators.

## **1.2 Pipelined execution vs materialized execution**

**Pipelined execution**

Records or batches move between operators as they are requested.

**Materialized execution**

Intermediate records are retained for later consumption or reuse.

| Property                | Pipelined              | Materialized                  |
| ----------------------- | ---------------------- | ----------------------------- |
| Intermediate storage    | Usually limited        | Potentially substantial       |
| First-row latency       | Often low              | Depends on buffering strategy |
| Repeated access         | May repeat computation | Can reuse stored results      |
| Memory requirements     | Often smaller          | Depends on retained data      |
| Disk spill potential    | Operator-dependent     | Possible                      |
| Random access or replay | Often limited          | Can support reuse             |

Neither approach is universally superior.

## **1.3 Why databases materialize data**

There are several fundamental reasons for introducing an intermediate-result structure.

| Reason                             | Example                                   |
| ---------------------------------- | ----------------------------------------- |
| Avoid repeated computation         | Reuse a costly inner query                |
| Avoid repeated scans               | Buffer a Nested Loop's inner relation     |
| Cache parameterized results        | Reuse lookups for repeated customer IDs   |
| Support multiple consumers         | A shared materialized CTE                 |
| Establish an access structure      | Build a temporary index                   |
| Support window calculations        | Retain partition or frame data            |
| Preserve modification correctness  | Halloween protection                      |
| Implement relational semantics     | DISTINCT, grouping or subquery processing |
| Establish an optimization boundary | Explicit temporary-table phase            |

The critical question whenever you see one of these operators is:

**What work is being avoided, and how expensive is the structure that avoids it?**

# **2. Iterator lifecycle and repeated execution**

Before understanding Spool and Materialize, you need to understand how execution operators interact with one another.

## **2.1 The iterator execution model**

A traditional row-oriented execution engine can be understood through three conceptual operations:

```
Open()
GetNext()
Close()
```

SQL Server documentation also describes the row-retrieval method as `GetRow()`.

| Operation             | Responsibility                                         |
| --------------------- | ------------------------------------------------------ |
| Open                  | Initialize the operator and its execution state        |
| GetNext               | Request the next available record                      |
| Close                 | Finish execution and release applicable resources      |
| Rescan / Reinitialize | Prepare an operator for another execution or traversal |

This is a conceptual model. Modern engines can also process batches or vectors of records.

Consider:

```
SELECT
    order_id,
    total_amount
FROM orders
WHERE user_id = 1001;
```

The execution might conceptually follow:

```
index_scan.open()while True:    row = index_scan.get_next()    if row is None:        break    return_to_parent(row)index_scan.close()
```

Each parent operator requests records from its child.

A parent such as Nested Loop can repeatedly initialize or rescan an inner child.

## **2.2 Repeated execution inside Nested Loop**

```
SELECT
    u.user_id,
    o.order_id
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.country_code = 'SG';
```

Suppose the outer input produces 150,000 users.

Without a reuse mechanism, repeated initialization may cause the inner operation to retrieve or calculate the same information again.

But what happens if multiple outer records request exactly the same inner result?

That is where intermediate-result caching becomes useful.

# **3. Rebinds, Rewinds and Rescans**

This is a fundamental concept for interpreting SQL Server execution plans and repeated execution across all relational databases.

## **3.1 What is a Rebind?**

A rebind generally occurs when an operator is initialized with changed correlated parameter values, requiring reevaluation of its parameter-dependent input.

Consider the following outer keys:

```
101, 101, 102, 102, 101
```

An inner operation requests:

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = @outer_user_id;
```

When the value changes from 101 to 102, the operator may need to rebuild or reevaluate its inner result.

## **3.2 What is a Rewind?**

A rewind occurs when an operator is initialized without a change to the relevant correlated parameters.

If the previous result has been retained in a suitable structure, the operator may replay that result instead of executing its child again.

A rewind is an opportunity for reuse, not a universal guarantee that no work occurs.

SQL Server exposes `ActualRebinds` and `ActualRewinds` for applicable execution operators.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **3.3 Step-by-step example**

Suppose the outer input requests the following users:

| Execution | Parameter | Initialization | Possible behavior                               |
| --------- | --------- | -------------- | ----------------------------------------------- |
| 1         | 101       | Initial rebind | Build result for 101                            |
| 2         | 101       | Rewind         | Replay result                                   |
| 3         | 102       | Rebind         | Build result for 102                            |
| 4         | 102       | Rewind         | Replay result                                   |
| 5         | 101       | Rebind         | Reevaluate 101 unless a keyed cache retained it |

In this simplified single-result buffer model:

```
Rebinds: 3
Rewinds: 2
Total initializations: 5
```

The last request for user 101 is particularly important.

A simple buffer containing only the most recent result may have discarded the previous 101 result.

A keyed cache, however, could retain both 101 and 102 simultaneously.

## **3.4 Interactive comparison — reexecution, rewind and keyed caching**

### **Intermediate-result reuse simulator**

No cacheLast resultKeyed cache

Outer requests processed

**5 / 9**

Child executions

# **2**

Cache reuses

# **3**

Reuse ratio

# **60%**

The last-result and keyed-cache models illustrate different reuse strategies; they are not exact simulations of every SQL Server Spool or PostgreSQL Memoize implementation.

## **3.5 Cross-database interpretation**

| Concept                 | SQL Server                      | PostgreSQL                     | MySQL                                 |
| ----------------------- | ------------------------------- | ------------------------------ | ------------------------------------- |
| Repeated initialization | Actual Executions               | loops                          | loops                                 |
| Changed parameters      | Actual Rebinds, where supported | Rescan with changed parameters | Dependent iterator reevaluation       |
| Replay previous result  | Actual Rewinds                  | Materialize rescan             | Reuse of eligible materialized result |
| Reuse by parameter key  | Certain Index Spool strategies  | Memoize                        | No direct general Memoize equivalent  |

Do not compare `Actual Rewinds` directly with PostgreSQL Memoize hits. They measure different implementation events.

# **4. SQL Server Table Spool — deep dive**

## **4.1 What is a Table Spool?**

A Table Spool is a physical operator that stores intermediate records in an internal worktable.

SQL Server manages this structure through `tempdb`, and it normally exists only for the duration of the query.

The operator can subsequently retrieve stored records instead of repeating the underlying operation.

Importantly, storage in `tempdb` does not automatically mean that every operation performs physical disk I/O. Worktable pages can also be cached in memory.

## **4.2 Why a Table Spool can improve performance**

Consider:

```
SELECT
    p.product_id,
    c.category_id
FROM dbo.products p
CROSS JOIN dbo.categories c
WHERE p.is_published = 1
  AND p.product_id BETWEEN 1000 AND 1099
  AND c.parent_id = 10;
```

Assume:

```
Outer products:                  100
Qualifying inner categories:      20
Total categories:               5,000
```

Without intermediate-result reuse, an implementation using Nested Loops and repeated category scans could examine:

\\[ 100\times5,000=500,000 \\]

category records.

However, the inner category result does not depend on the current product.

SQL Server could evaluate the inner input once and replay the 20 qualifying category rows for each outer product.

### **Nested Loops with Table Spool**

The worktable stores only 20 qualifying rows.

The original categories table may be scanned only once.

## **4.3 Reading a Table Spool execution plan**

Illustrative SQL Server plan:

```
Nested Loops (Inner Join)
  Actual Rows: 2000

  +-- Index Seek: products
  |     Actual Rows: 100
  |
  +-- Table Spool (Lazy Spool)
        Actual Number of Executions: 100
        Actual Rebinds: 1
        Actual Rewinds: 99
        Actual Rows for All Executions: 2000

        +-- Table Scan: categories
              Actual Number of Executions: 1
              Actual Number of Rows Read: 5000
              Actual Number of Rows: 20
```

The most important observation is the difference between the Spool execution count and its child's execution count.

```
Spool executions:       100
Underlying scans:         1
Replayed executions:     99
```

Reduction in underlying scans:

\\[ 1-\frac{1}{100}=99\\% \\]

The database still returns 2,000 combinations because those combinations are logically required.

It simply avoids unnecessarily recreating the inner result.

## **4.4 When a Table Spool becomes expensive**

Now consider:

```
Outer executions:                 150,000
Spool rebinds:                    140,000
Spool rewinds:                     10,000
Average child rows per rebind:         50
```

Under a simplified full-rebuild Table Spool model:

\\[ 140,000\times50=7,000,000 \\]

records may be supplied to the spool during rebuilds.

Reuse ratio:

\\[ \frac{10,000}{150,000}\times100 \approx6.67\\% \\]

A spool rebuilt almost every time may provide little benefit relative to its maintenance cost.

But even this is not sufficient to conclude that the Spool is unnecessary. It may serve another purpose, including modification correctness.

Inspect the reason it exists before attempting to remove it.

# **5. Eager Spool vs Lazy Spool**

SQL Server distinguishes between when intermediate records are collected and when they are returned.

## **5.1 Eager Spool**

An Eager Spool consumes its child input before beginning to return stored records.

Conceptually:

```
def open():    worktable = []    for row in child:        worktable.append(row)def get_next():    return next_stored_row()
```

This creates a blocking boundary.

Potential advantages include establishing a complete reusable result, separating read and write phases, and supporting other operators that require a fully populated structure.

Potential disadvantages include increased first-row latency, larger temporary storage, and unnecessary input consumption if the parent ultimately needs only a few records.

## **5.2 Lazy Spool**

A Lazy Spool populates its stored result incrementally as records are requested.

Conceptually:

```
def get_next():    if stored_row_available():        return next_stored_row()    row = child.get_next()    if row is not None:        worktable.append(row)    return row
```

The operator can begin returning records without first consuming its complete child.

Microsoft's Showplan reference documents the distinction between these population strategies.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **5.3 Interactive Eager vs Lazy visualization**

### **How much input must each spool consume?**

Child records available

**10**

Records requested by parent

**3**

**Eager Spool**

**Lazy Spool**

Eager records retained

# **10**

Lazy records retained

# **3**

Conceptual first-pass behavior assuming one input row is needed for each output row and no other requirements force additional consumption.

If the parent requests only three records from an available ten, an Eager Spool may consume all ten, whereas a Lazy Spool can initially store only the requested three.

If the parent eventually consumes every record, both strategies may ultimately retain the complete input.

## **5.4 Performance comparison**

Suppose a child produces one million records, but an upper Top operator needs only 100.

| Metric                                                 | Eager strategy   | Lazy strategy    |
| ------------------------------------------------------ | ---------------- | ---------------- |
| Available input                                        | 1,000,000        | 1,000,000        |
| Initial child consumption                              | 1,000,000        | Potentially 100  |
| First-row latency                                      | Potentially high | Potentially low  |
| Retained storage                                       | Complete input   | Demand-dependent |
| Complete result available immediately after population | Yes              | No               |

An Eager Spool cannot always be replaced with a Lazy Spool. The requirements that caused the operator to be selected may demand a blocking boundary.

# **6. SQL Server Index Spool**

## **6.1 What is an Index Spool?**

An Index Spool creates an indexed internal intermediate structure.

Unlike a simple sequential replay buffer, the indexed worktable can support searching by appropriate key values.

It provides a query-local access structure when the underlying relation does not offer the desired access path, or when a temporary result needs indexed access.

## **6.2 Internal architecture**

Suppose a query repeatedly retrieves review information by `product_id`.

```
SELECT
    p.product_id,
    a.avg_rating
FROM dbo.products p
OUTER APPLY (
    SELECT AVG(CAST(r.rating AS DECIMAL(12,4)))
        AS avg_rating
    FROM dbo.reviews r
    WHERE r.product_id = p.product_id
) a
WHERE p.product_id BETWEEN 1000 AND 2000;
```

Without a suitable index on `reviews.product_id`, repeated review retrieval could become expensive.

A possible optimiser strategy is to construct a temporary indexed access structure.

### **Index Spool as a query-local access structure**

Conceptual eager indexed-spool strategy. Lazy indexed caching variants can populate their structures differently.

The structure is not a permanent index on the original table.

It is created for the current execution and must be maintained during that execution.

## **6.3 Illustrative plan**

```
Nested Loops (Left Outer Join)
  |
  +-- Index Seek: products
  |
  +-- Stream Aggregate
        |
        +-- Index Spool (Eager Spool)
              Seek Predicate:
                reviews.product_id = products.product_id

              +-- Scan: reviews
```

This is only one possible plan. SQL Server may instead transform the correlated aggregation into a different join or grouping strategy.

## **6.4 Missing-index signal**

An expensive Eager Index Spool can suggest that a useful permanent index is missing.

Candidate index:

```
CREATE INDEX idx_reviews_product_rating
ON dbo.reviews (product_id)
INCLUDE (rating);
```

A potential alternative plan:

```
Nested Loops
  |
  +-- Products access
  |
  +-- Stream Aggregate
        |
        +-- Index Seek
              idx_reviews_product_rating
```

The existing permanent index eliminates the need to build a temporary index for this access pattern.

However, a spool may index computed or intermediate results that cannot be replaced directly with an index on one base table.

## **6.5 Before-and-after comparison**

Assume a controlled query that retrieves review information for 10,000 products.

| Metric                                 | Temporary Index Spool | Permanent covering index     |
| -------------------------------------- | --------------------- | ---------------------------- |
| Reviews scanned for index construction | 20,000,000            | 0 at query time              |
| Temporary index construction           | Required              | Not required                 |
| Parameterized searches                 | 10,000                | 10,000                       |
| Temporary worktable storage            | 800 MB                | Minimal for this access path |
| Illustrative execution time            | 12,000 ms             | 450 ms                       |

Illustrative speedup:

\\[ 12,000\div450\approx26.67\times \\]

The permanent index has its own storage and write-maintenance costs.

If the query executes once per year, constructing a temporary access structure may be preferable to maintaining another permanent index continuously.

# **7. Row Count Spool**

## **7.1 What is a Row Count Spool?**

A Row Count Spool supports situations where the number or existence of matching records matters, but the actual inner-record columns are not required.

Consider:

```
SELECT
    u.user_id
FROM dbo.users u
WHERE NOT EXISTS (
    SELECT 1
    FROM dbo.orders o
    WHERE o.user_id = u.user_id
      AND o.status = 'completed'
);
```

The query does not need to return an order's amount, date or ID.

It only needs to establish whether qualifying orders exist.

A Row Count Spool can retain information needed to represent the relevant row occurrences without storing the full inner payload.

It is not necessarily equivalent to a single scalar `COUNT(*)` result.

## **7.2 Possible execution plan**

```
Nested Loops (Left Anti Semi Join)
  |
  +-- Users access
  |
  +-- Row Count Spool
        |
        +-- Orders access
```

The precise usefulness of the Spool depends on parameter values, reuse opportunities and the selected anti-join implementation.

## **7.3 What to inspect**

| Property               | Diagnostic question                                    |
| ---------------------- | ------------------------------------------------------ |
| Actual Executions      | How often is the existence/counting operation invoked? |
| Rebinds                | How often must the relevant inner result change?       |
| Rewinds                | How often can retained information be reused?          |
| Child records examined | Is the underlying existence check expensive?           |
| Seek predicates        | Can a better index reduce the inner search?            |

A candidate supporting index might be:

```
CREATE INDEX idx_orders_user_status
ON dbo.orders (user_id, status);
```

This can allow a targeted existence check that stops after discovering an eligible matching record.

Do not assume that removing the Row Count Spool itself is the optimization. Improving the underlying access path may be what makes the Spool unnecessary.

# **8. Window Spool**

We studied window functions in Lesson 05. Now we will investigate their intermediate storage requirements.

## **8.1 Why windows require buffering**

Consider a moving aggregate:

```
SELECT
    user_id,
    order_id,
    created_at,
    total_amount,
    SUM(total_amount) OVER (
        PARTITION BY user_id
        ORDER BY created_at, order_id
        ROWS BETWEEN 2 PRECEDING
                 AND 1 FOLLOWING
    ) AS moving_total
FROM dbo.orders;
```

The current result depends on previous records and one subsequent record.

The execution engine may need to retain records until their required frame calculations can be completed.

### **Moving window and retained records**

This illustrates logical frame membership, not the exact physical number of rows stored by SQL Server.

## **8.2 SQL Server physical operators**

Depending on the selected execution mode and window definition, a plan may contain combinations of:

```
Sort
  |
Segment
  |
Sequence Project
  |
Window Spool
  |
Stream Aggregate
```

Modern execution strategies can also use Window Aggregate operators.

Do not expect every window query to expose a separate Window Spool.

## **8.3 Expensive window example**

```
SELECT
    user_id,
    order_id,
    SUM(total_amount) OVER (
        PARTITION BY user_id
        ORDER BY created_at, order_id
        ROWS BETWEEN UNBOUNDED PRECEDING
                 AND UNBOUNDED FOLLOWING
    ) AS user_total
FROM dbo.orders;
```

The complete partition total must be known for each returned record.

If one exceptional user owns millions of orders, the corresponding partition may require substantial processing and intermediate storage.

Compare it with:

```
SUM(total_amount) OVER (
    PARTITION BY user_id
    ORDER BY created_at, order_id
    ROWS BETWEEN UNBOUNDED PRECEDING
             AND CURRENT ROW
)
```

The second expression calculates a running total and is conceptually amenable to incremental accumulation.

The two expressions are not semantically equivalent.

## **8.4 Alternative for whole-partition aggregation**

If the business requirement is the complete total for each user, an equivalent relational strategy worth testing is:

```
WITH user_totals AS (
    SELECT
        user_id,
        SUM(total_amount) AS user_total
    FROM dbo.orders
    GROUP BY user_id
)
SELECT
    o.user_id,
    o.order_id,
    t.user_total
FROM dbo.orders o
JOIN user_totals t
    ON t.user_id = o.user_id;
```

This assumes non-null `user_id` values, consistent with the intended orders schema.

The trade-off is that the query may perform two table/index accesses and an additional join, but it may avoid expensive partition buffering.

Always compare actual plans instead of assuming that the join-based form is faster.

# **9. PostgreSQL Materialize — deep dive**

## **9.1 What is a Materialize operator?**

PostgreSQL's `Materialize` operator retains records produced by its child so they can be retrieved again without necessarily repeating the child's underlying computation.

It is commonly useful when an execution plan requires repeated traversal of an intermediate result.

Typical scenarios include:

- An uncorrelated inner input of a Nested Loop.
- Repeated access to a small filtered relation.
- Supporting required executor capabilities, such as mark-and-restore behavior in certain Merge Join plans.
- Avoiding repeated execution of an expensive subtree.

The underlying storage can use an in-memory tuple store and temporary files when necessary.

## **9.2 Internal structure**

### **PostgreSQL Materialize architecture**

The operator can retain data incrementally as it reads its child, then replay that data during subsequent traversals.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **9.3 Example execution plan**

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT
    p.product_id,
    c.category_id
FROM products p
CROSS JOIN categories c
WHERE p.product_id BETWEEN 1000 AND 1099
  AND p.is_published = TRUE
  AND c.parent_id = 10;
```

Illustrative plan:

```
Nested Loop
  (actual time=0.060..1.500
   rows=2000 loops=1)

  -> Index Scan using products_pkey on products p
       (actual time=0.030..0.120
        rows=100 loops=1)

       Index Cond:
         ((product_id >= 1000)
          AND (product_id <= 1099))

       Filter: is_published

  -> Materialize
       (actual time=0.000..0.008
        rows=20 loops=100)

       -> Seq Scan on categories c
            (actual time=0.020..0.350
             rows=20 loops=1)

            Filter: (parent_id = 10)
            Rows Removed by Filter: 4980
```

## **9.4 Reading the plan correctly**

| Evidence                            | Value |
| ----------------------------------- | ----- |
| Outer product rows                  | 100   |
| Materialize loops                   | 100   |
| Average Materialize output per loop | 20    |
| Total Materialize output            | 2,000 |
| Underlying category scan loops      | 1     |
| Records examined by category scan   | 5,000 |

Normalize the Materialize output:

\\[ 20\times100=2,000 \\]

The underlying category scan is executed once.

Without materialization, a naive repeated scan strategy could examine approximately 500,000 category rows.

The Materialize operator avoids those repeated scans while still emitting the required 2,000 joined rows.

## **9.5 Materialize does not automatically solve every Nested Loop problem**

Suppose:

```
Outer rows:             100,000
Materialized inner:       5,000
```

Even if the inner relation is scanned only once, a Nested Loop may still process:

\\[ 100,000\times5,000=500,000,000 \\]

inner-row visits or potential combinations.

Materialization eliminates repeated child computation, not necessarily repeated parent-side matching work.

This distinction is essential.

| Work type                            | Can Materialize reduce it? |
| ------------------------------------ | -------------------------- |
| Repeated underlying scans            | Yes                        |
| Repeated expensive child expressions | Potentially                |
| Required Cartesian output            | No                         |
| All repeated join comparisons        | Not necessarily            |
| Required final result size           | No                         |

## **9.6 Materialize spilling to temporary files**

Suppose a Materialize operator retains eight million intermediate records.

Assume an illustrative retained representation of 96 bytes per row.

\\[ 8,000,000\times96 =768,000,000\text{ bytes} \\]

Approximately 732 MiB.

If the effective memory threshold is 64 MiB, substantial temporary-file activity is possible.

An illustrative plan fragment:

```
Materialize
  (actual rows=8000000 loops=3)

  Buffers:
    shared hit=20000
    read=100000

    temp read=180000
    written=90000

  -> Seq Scan on intermediate_source
       (actual rows=8000000 loops=1)

       Buffers:
         shared hit=20000
         read=100000
```

Approximate reported temporary block-access volume, assuming 8 KiB blocks:

\\[ (180,000+90,000)\times8192 =2,211,840,000\text{ bytes} \\]

Approximately 2.21 GB.

Unlike a Sort node, Materialize does not necessarily expose a convenient `Sort Method` or `Disk` field. Inspect its temporary-buffer counters and those of its child.

PostgreSQL distinguishes temporary working-file blocks from the local blocks associated with explicit temporary tables.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



# **10. PostgreSQL Memoize — parameterized result caching**

Memoize is one of the most important reuse operators to understand in modern PostgreSQL.

## **10.1 Materialize vs Memoize**

These operators solve different problems.

**Materialize**

Replay a retained tuple stream.

**Memoize**

Retrieve cached results associated with particular keys.

Materialize is primarily a retained tuple stream.

Memoize associates cached result sets with parameter values.

This allows Memoize to reuse results even when requests for a particular key are separated by requests for other keys.

## **10.2 A practical Memoize scenario**

Consider:

```
SELECT
    o.order_id,
    o.user_id,
    u.email,
    u.country_code
FROM orders o
JOIN users u
    ON u.user_id = o.user_id
WHERE o.status = 'completed';
```

Assume:

```
Qualifying orders:          1,000,000
Distinct referenced users:     50,000
Average orders per user:           20
```

Without Memoize, a Nested Loop might perform one million user lookups.

With an effective Memoize cache, it may perform only 50,000 underlying user lookups.

## **10.3 Internal execution**

Conceptual pseudocode:

```
cache = {}for order in outer_orders:    key = order.user_id    if key in cache:        users = cache[key]    else:        users = execute_inner_lookup(key)        cache[key] = users    for user in users:        yield order, user
```

The real implementation must also handle memory limits, tuple representation, cache completeness and eviction.

PostgreSQL uses Memoize for eligible parameterized inner scans within Nested Loop joins.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **10.4 Reading a Memoize execution plan**

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT
    o.order_id,
    u.email
FROM orders o
JOIN users u
    ON u.user_id = o.user_id
WHERE o.status = 'completed';
```

Illustrative output:

```
Nested Loop
  (actual time=0.080..1400.000
   rows=1000000 loops=1)

  -> Seq Scan on orders o
       (actual rows=1000000 loops=1)

       Filter: (status = 'completed')

  -> Memoize
       (actual time=0.000..0.001
        rows=1 loops=1000000)

       Cache Key: o.user_id
       Cache Mode: logical

       Hits: 950000
       Misses: 50000
       Evictions: 0
       Overflows: 0
       Memory Usage: 8192kB

       -> Index Scan using users_pkey on users u
            (actual time=0.008..0.010
             rows=1 loops=50000)

            Index Cond:
              (user_id = o.user_id)
```

## **10.5 Meaning of every important counter**

| Property     | Interpretation                                                                  |
| ------------ | ------------------------------------------------------------------------------- |
| Cache Key    | Parameter values used to identify cached entries                                |
| Cache Mode   | Equality semantics used for cache-key matching                                  |
| Hits         | Requests satisfied using retained cache entries                                 |
| Misses       | Requests for which suitable cached results were unavailable                     |
| Evictions    | Entries removed to accommodate memory pressure                                  |
| Overflows    | Cases where a result could not be retained within the available cache allowance |
| Memory Usage | Reported cache memory usage                                                     |
| loops        | Number of executions represented by the node                                    |
| Child loops  | Underlying work performed when needed                                           |

Cache mode can be `logical` or `binary`. These describe how key equivalence is established, not whether cache data is stored on disk.

An empty result can also be valuable to cache. For example, repeated requests for a product with no reviews can reuse the fact that the inner lookup returned no records.

## **10.6 Calculate the benefit**

Cache hit ratio:

\\[ \frac{950,000}{950,000+50,000}\times100=95\\% \\]

Underlying lookup reduction:

\\[ 1-\frac{50,000}{1,000,000}=95\\% \\]

Assume each user lookup requires four logical page accesses.

Without Memoize:

\\[ 1,000,000\times4=4,000,000 \\]

With Memoize:

\\[ 50,000\times4=200,000 \\]

Potential avoided page accesses:

\\[ 4,000,000-200,000=3,800,000 \\]

These calculations assume the same page-access cost per underlying lookup. Actual cache locality and physical reads can differ.

## **10.7 The repeated-lookup performance model**

Suppose:

```
Total outer requests:           1,000,000
Average underlying lookup:       0.025 ms
Average cache processing:        0.001 ms
Cache misses:                      50,000
```

Without cache:

\\[ 1,000,000\times0.025=25,000\text{ ms} \\]

With cache:

\\[ 1,000,000(0.001)+50,000(0.025) =2,250\text{ ms} \\]

Modeled inner-work speedup:

\\[ 25,000\div2,250\approx11.11\times \\]

This excludes other query processing, result delivery and any additional cache-allocation costs.

# **11. Memoize memory, evictions and cache locality**

## **11.1 Why the number of distinct keys matters**

Consider two queries with the same outer cardinality.

| Metric                  | Query A   | Query B   |
| ----------------------- | --------- | --------- |
| Outer requests          | 1,000,000 | 1,000,000 |
| Distinct parameter keys | 10,000    | 950,000   |
| Maximum ideal hit ratio | 99%       | 5%        |

Assuming an initially empty cache, complete result retention and no evictions:

\\[ H\_{\max}=1-\frac{D}{N} \\]

Where \\(D\\) is the number of distinct parameter keys and \\(N\\) is the total number of requests.

A high-cardinality outer input is not necessarily bad for Memoize.

A high number of distinct cache keys relative to request count is often more problematic.

## **11.2 Memory calculation**

Suppose:

```
Distinct cached keys:              50,000
Average result tuples per key:          1
Key and entry overhead:           48 bytes
Retained tuple representation:    80 bytes
```

Simplified cache requirement:

\\[ 50,000(48+80)=6,400,000\text{ bytes} \\]

Approximately 6.1 MiB before additional structural overhead.

Now suppose each key returns 100 tuples.

\\[ 50,000(48+100\times80) =402,400,000\text{ bytes} \\]

Approximately 383.8 MiB.

A cache storing one user record per key has very different memory requirements from a cache storing hundreds of reviews per product.

## **11.3 Interactive Memoize cost calculator**

### **Parameterized-cache benefit simulator**

Outer requests

**1,000,000**

Distinct parameter keys

**50,000**

Target cache hit ratio

**95%**

Average underlying lookup time

**0.025 ms**

Average result tuples per cached key

**1**

Effective modeled hit ratio

# **95.0%**

Underlying lookup executions

# **50,000**

Without cache

# **25.00 s**

With cache

# **2.25 s**

Modeled inner-work speedup

# **11.11×**

Full distinct-key retention

# **6.1 MiB**

Assumes an initially empty cache, 0.001 ms cache overhead per request and simplified memory sizes. The actual hit ratio cannot exceed the ideal distinct-key limit in this model. Real evictions depend on access order, capacity and implementation.Reset example

## **11.4 What happens when the cache becomes full?**

Memoize does not behave like a disk-backed Materialize operator.

Under memory pressure, it can evict existing entries to accommodate new entries. When an individual result is too large to cache, it can bypass caching for that result.

This means a poorly sized Memoize cache may repeatedly execute its child for keys that were previously encountered.

Illustrative problematic plan:

```
Memoize
  (actual rows=1 loops=1000000)

  Cache Key: o.user_id

  Hits: 120000
  Misses: 880000
  Evictions: 850000
  Overflows: 0
  Memory Usage: 4096kB

  -> Index Scan on users
       (actual rows=1 loops=880000)
```

Hit ratio:

\\[ 120,000\div1,000,000=12\\% \\]

Despite repeated keys, the cache retained relatively few useful results when needed.

## **11.5 Access order and cache locality**

Two request sequences can contain the same number of distinct keys but behave differently under a small cache.

### **Cache locality and eviction simulator**

Grouped keysScattered keys

Cache capacity in keys

**2**

Request 1

**101**

Miss

Request 2

**102**

Miss

Request 3

**103**

Miss

Request 4

**104**

Miss

Request 5

**101**

Miss

Request 6

**102**

Miss

Request 7

**103**

Miss

Request 8

**104**

Miss

Request 9

**101**

Miss

Request 10

**102**

Miss

Request 11

**103**

Miss

Request 12

**104**

Miss

Hits

# **0**

Misses

# **12**

Evictions

# **10**

Both sequences contain 12 requests and four distinct keys. The simplified least-recently-used cache demonstrates why key locality matters independently of distinct-key count.

With a two-key cache, grouped requests can achieve substantial reuse, while the scattered sequence repeatedly evicts keys before they are needed again.

However, adding an expensive Sort merely to improve Memoize locality might cost more than it saves. Compare the complete execution plan.

## **11.6 Memoize diagnostic matrix**

| Observation                     | Interpretation                                            |
| ------------------------------- | --------------------------------------------------------- |
| High hits, few misses           | Strong reuse                                              |
| Many misses, few distinct keys  | Investigate evictions or incomplete caching               |
| Many misses, many distinct keys | Little inherent reuse opportunity                         |
| Many evictions                  | Working set may exceed available cache                    |
| Overflows                       | Some individual result sets may be too large              |
| Low child loops                 | Effective avoidance of repeated execution                 |
| Low hits but cheap child        | Memoize overhead may outweigh benefit                     |
| High hits but slow query        | Large replayed results or expensive downstream processing |

# **12. MySQL materialization and internal temporary tables**

MySQL uses several intermediate-result strategies, but it does not expose direct equivalents of every SQL Server Spool or PostgreSQL Memoize operator.

## **12.1 Derived-table merging**

Consider:

```
SELECT
    d.order_id,
    d.total_amount
FROM (
    SELECT
        order_id,
        user_id,
        total_amount
    FROM orders
    WHERE status = 'completed'
) AS d
WHERE d.user_id = 1001;
```

The optimiser may merge the derived table into its parent query.

Conceptually:

```
SELECT
    order_id,
    total_amount
FROM orders
WHERE status = 'completed'
  AND user_id = 1001;
```

With a suitable composite index, the database may retrieve only the requested user's completed orders.

No intermediate temporary table is necessary.

## **12.2 Derived-table materialization**

Now consider:

```
SELECT
    u.user_id,
    u.email,
    d.total_revenue
FROM users u
JOIN (
    SELECT
        user_id,
        SUM(total_amount) AS total_revenue
    FROM orders
    WHERE status = 'completed'
    GROUP BY user_id
) AS d
    ON d.user_id = u.user_id
WHERE u.country_code = 'SG';
```

The derived result contains one aggregate record per qualifying user.

MySQL can materialize this intermediate result and may construct an internal index to support its subsequent use.

### **MySQL derived-table materialization**

MySQL can delay eligible derived-table materialization until the result is actually required. It can also create suitable automatic indexes on materialized results.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **12.3 Illustrative execution plan**

```
-> Nested loop inner join

    -> Filter: (u.country_code = 'SG')
        -> Table scan on u

    -> Index lookup on d using <auto_key0>
       (user_id = u.user_id)

        -> Materialize

            -> Group aggregate:
                 sum(orders.total_amount)

                -> Orders access
```

Important indicators:

| Evidence            | Meaning                                         |
| ------------------- | ----------------------------------------------- |
| Materialize         | Intermediate result is physically produced      |
| Derived table alias | Consumer of the intermediate result             |
| `<auto_key0>`       | Illustrative automatically generated index name |
| Child rows          | Amount of data used to build the result         |
| Materialize loops   | How often the intermediate result is populated  |
| Consumer loops      | How often the retained result is accessed       |

Operator names and placement can differ depending on the MySQL release and plan format.

## **12.4 Deferred materialization**

Consider:

```
SELECT
    u.user_id,
    d.total_revenue
FROM users u
JOIN (
    SELECT
        user_id,
        SUM(total_amount) AS total_revenue
    FROM orders
    GROUP BY user_id
) d
    ON d.user_id = u.user_id
WHERE u.user_id = -1;
```

Assume no user has ID `-1`.

If MySQL evaluates that users access first, the query can establish that the join returns no records.

The expensive orders aggregation might never execute.

A possible `EXPLAIN ANALYZE` indication:

```
-> Nested loop inner join
   (actual rows=0 loops=1)

    -> Single-row index lookup on u
       (actual rows=0 loops=1)

    -> Index lookup on d
       (never executed)

        -> Materialize
           (never executed)
```

This is an important distinction between estimated and actual plans.

The estimated plan can contain an expensive intermediate operation that performs no actual work during a particular execution.

## **12.5 MySQL semijoin materialization**

Consider:

```
SELECT
    u.user_id,
    u.email
FROM users u
WHERE u.user_id IN (
    SELECT o.user_id
    FROM orders o
    WHERE o.status = 'completed'
);
```

The optimiser may transform this into a semijoin strategy.

One possibility is:

```
Find qualifying order user IDs
              |
     Deduplicate the keys
              |
  Materialize temporary result
              |
 Match users against stored keys
```

MySQL also provides other eligible semijoin strategies, including FirstMatch, LooseScan and Duplicate Weedout.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



Do not assume that every `IN` subquery is executed independently once for every outer row.

## **12.6 Optimizer Trace**

For deeper investigation:

```
SET optimizer_trace = 'enabled=on';

SELECT
    u.user_id,
    COUNT(*) AS total_orders
FROM users u
JOIN (
    SELECT user_id, order_id
    FROM orders
    WHERE status = 'completed'
) d
    ON d.user_id = u.user_id
WHERE u.country_code = 'SG'
GROUP BY u.user_id;

SELECT TRACE
FROM information_schema.OPTIMIZER_TRACE;

SET optimizer_trace = 'enabled=off';
```

Inspect applicable trace sections for:

```
merged
materialized
creating_tmp_table
reusing_tmp_table
considered_execution_plans
```

Optimizer Trace explains optimisation decisions. It is not a substitute for runtime measurements.

# **13. CTE inlining versus materialization**

A Common Table Expression is a SQL-language construct.

It is not, by itself, a physical execution operator.

This is one of the most misunderstood concepts in SQL performance engineering.

## **13.1 What a CTE represents**

```
WITH completed_orders AS (
    SELECT
        order_id,
        user_id,
        total_amount
    FROM orders
    WHERE status = 'completed'
)
SELECT *
FROM completed_orders
WHERE user_id = 1001;
```

Conceptually, the CTE gives a name to a relational expression.

The physical engine can potentially:

- Inline or merge the expression.
- Execute its logic multiple times.
- Retain intermediate results.
- Materialize it and reference the retained result.
- Transform it into another equivalent relational expression.

The behavior depends on the database engine and query.

## **13.2 Inline versus materialized execution**

**Inlining**

Joint optimisation of the CTE and parent query.

**Materialization**

Separate evaluation and subsequent consumption.

Materialization can prevent repeated computation.

Inlining can enable more selective filtering, better join reordering and cheaper access paths.

## **13.3 SQL Server CTE behavior**

SQL Server does not provide a general guarantee that a nonrecursive CTE will be physically evaluated once and stored.

Consider:

```
;WITH user_totals AS (
    SELECT
        user_id,
        SUM(total_amount) AS total_revenue
    FROM dbo.orders
    WHERE status = 'completed'
    GROUP BY user_id
)
SELECT
    a.user_id,
    a.total_revenue,
    b.total_revenue AS comparison_revenue
FROM user_totals a
JOIN user_totals b
    ON b.user_id = a.user_id + 1;
```

The CTE is referenced twice.

Possible physical implementation:

```
Hash Match Join
  |
  +-- Aggregate
  |     |
  |     Orders access
  |
  +-- Aggregate
        |
        Orders access
```

The optimiser might also introduce reuse mechanisms or other transformations.

The important rule is that **CTE syntax does not guarantee materialization or reuse in SQL Server.** Microsoft recommends considering temporary objects where repeated references need explicit reuse.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



SQL Server does not support PostgreSQL's `AS MATERIALIZED` and `AS NOT MATERIALIZED` CTE syntax.

## **13.4 PostgreSQL CTE behavior**

Modern PostgreSQL allows explicit control over eligible CTE materialization.

Default:

```
WITH completed_orders AS (
    SELECT
        order_id,
        user_id,
        total_amount
    FROM orders
    WHERE status = 'completed'
)
SELECT *
FROM completed_orders
WHERE user_id = 1001;
```

For an eligible, nonrecursive, side-effect-free CTE referenced once, PostgreSQL can normally fold the expression into the parent query.

Explicit materialization:

```
WITH completed_orders AS MATERIALIZED (
    SELECT
        order_id,
        user_id,
        total_amount
    FROM orders
    WHERE status = 'completed'
)
SELECT *
FROM completed_orders
WHERE user_id = 1001;
```

Explicit inlining preference:

```
WITH completed_orders AS NOT MATERIALIZED (
    SELECT
        order_id,
        user_id,
        total_amount
    FROM orders
    WHERE status = 'completed'
)
SELECT *
FROM completed_orders
WHERE user_id = 1001;
```

Multiple references normally favor separate CTE evaluation by default, although `NOT MATERIALIZED` can permit joint optimisation for eligible expressions.

Recursive and side-effecting CTEs have additional restrictions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



## **13.5 Execution plan — materialized CTE**

Illustrative PostgreSQL plan:

```
CTE Scan on completed_orders
  (actual rows=100 loops=1)

  Filter: (user_id = 1001)

  Rows Removed by Filter: 34999900

  CTE completed_orders

    -> Seq Scan on orders
         (actual rows=35000000 loops=1)

         Filter: (status = 'completed')
```

The parent needs only 100 records but consumes a much larger CTE result.

Candidate-row amplification:

\\[ 35,000,000\div100=350,000\times \\]

Potential optimised plan:

```
Index Only Scan using idx_orders_user_status
  on orders

  Index Cond:
    ((user_id = 1001)
     AND (status = 'completed'))

  Heap Fetches: 0

  (actual rows=100 loops=1)
```

Materialization was harmful in this example because it prevented the selective user condition from being combined with the underlying access path.

## **13.6 When materialized CTEs are beneficial**

Consider an expensive product-level review aggregation used twice.

```
WITH review_stats AS MATERIALIZED (
    SELECT
        product_id,
        COUNT(*) AS review_count,
        AVG(rating) AS avg_rating
    FROM reviews
    GROUP BY product_id
)
SELECT
    'popular_products' AS metric,
    COUNT(*) AS metric_value
FROM review_stats
WHERE review_count >= 100

UNION ALL

SELECT
    'highly_rated_products',
    COUNT(*)
FROM review_stats
WHERE avg_rating >= 4.5;
```

A materialized strategy can:

```
Read 20 million reviews once
              |
Aggregate into product summaries
              |
        Retain result
         /           \
    Consumer A    Consumer B
```

Illustrative plan:

```
Append

  CTE review_stats
    -> HashAggregate
         Group Key: product_id
         -> Seq Scan on reviews
              (actual rows=20000000 loops=1)

  -> Aggregate
       -> CTE Scan on review_stats
            Filter: (review_count >= 100)

  -> Aggregate
       -> CTE Scan on review_stats
            Filter: (avg_rating >= 4.5)
```

In this case, both consumers require substantial portions of the same expensive summary. Reusing it may be more efficient than performing separate aggregations.

## **13.7 MySQL CTE behavior**

MySQL can merge or materialize eligible CTEs using its derived-table optimisation framework.

A materialized CTE can be reused across references within the statement. MySQL may create different suitable internal indexes for different consumers.

MySQL's hints for applicable CTEs and derived tables include:

```
/*+ MERGE(cte_name) */
```

and:

```
/*+ NO_MERGE(cte_name) */
```

For example:

```
WITH completed_orders AS (
    SELECT order_id, user_id, total_amount
    FROM orders
    WHERE status = 'completed'
)
SELECT /*+ NO_MERGE(completed_orders) */
    order_id,
    total_amount
FROM completed_orders
WHERE user_id = 1001;
```

The hints operate subject to legal transformations and optimizer constraints.

Also note that MySQL can support derived-condition pushdown in eligible cases even when the derived result is materialized. Therefore, `NO_MERGE` is not automatically a complete predicate-pushdown fence.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone+1



## **13.8 Cross-database CTE comparison**

| Behavior                                     | SQL Server                | PostgreSQL 18                      | MySQL 8.4                   |
| -------------------------------------------- | ------------------------- | ---------------------------------- | --------------------------- |
| CTE necessarily materialized                 | No                        | No                                 | No                          |
| Eligible expression inlining                 | Yes                       | Yes                                | Yes                         |
| Explicit `AS MATERIALIZED`                   | No                        | Yes                                | No                          |
| Explicit `AS NOT MATERIALIZED`               | No                        | Yes                                | No                          |
| MERGE / NO_MERGE controls                    | Not equivalent            | Not these hints                    | Supported in eligible cases |
| Repeated references guarantee one evaluation | No                        | Normally for materialized CTE      | For materialized CTE        |
| Internal automatic indexing                  | Possible spool structures | Not general indexing of CTE result | Possible                    |
| Explicit temporary table available           | Yes                       | Yes                                | Yes                         |

# **14. Optimization fences and intermediate-result boundaries**

## **14.1 What is an optimization fence?**

An optimization fence limits the extent to which the optimiser can transform operations across a particular query boundary.

The concept is important because performance often depends on moving operations closer to their data sources.

Consider:

```
Filter
  |
Join
  |
Scan
```

If the filter applies only to one table and moving it is semantically safe, the optimiser may transform the plan into:

```
Join
  |
Filter
  |
Scan
```

A boundary that prevents the transformation may increase intermediate data volume.

## **14.2 Predicate pushdown example**

Suppose:

```
Orders:                         50M
Completed orders:               35M
Completed orders for user:      100
```

**Without pushdown**

Read orders

## **50M**

Apply status

## **35M**

Materialize

## **35M**

Apply user filter

## **100**

**With pushdown**

Composite index

## **50M keys**

Locate user + status

## **100**

Return qualifying rows

## **100**

The indexed path does not need to traverse all 50 million keys. It navigates to the qualifying composite-key range.

## **14.3 Common reasons pushdown or merging may be restricted**

| Construct                 | Potential restriction                              |
| ------------------------- | -------------------------------------------------- |
| Materialized CTE          | Separate evaluation                                |
| GROUP BY                  | Predicate must respect group semantics             |
| DISTINCT                  | Transformations must preserve uniqueness semantics |
| LIMIT / TOP               | Moving filters can change selected records         |
| Window functions          | Filtering can change rankings or frames            |
| Outer joins               | Moving conditions can change preserved rows        |
| Volatile functions        | Reordering may change observable evaluation        |
| Explicit temporary tables | Separate statement and optimisation phases         |
| Recursive CTE             | Recursive evaluation dependencies                  |

These are not blanket prohibitions. Some predicates can safely be pushed through aggregation, DISTINCT or window operations when their semantics permit it.

## **14.4 A dangerous pushdown example**

Original query:

```
SELECT *
FROM (
    SELECT
        order_id,
        user_id,
        ROW_NUMBER() OVER (
            ORDER BY total_amount DESC, order_id
        ) AS global_rank
    FROM orders
) ranked
WHERE user_id = 1001;
```

This calculates global order rankings and then returns records belonging to one user.

Moving the user filter inside:

```
SELECT
    order_id,
    user_id,
    ROW_NUMBER() OVER (
        ORDER BY total_amount DESC, order_id
    ) AS global_rank
FROM orders
WHERE user_id = 1001;
```

Now calculates rankings only among that user's orders.

The second version may be much faster, but it produces different results.

The optimisation boundary protects the intended semantics.

**Never push a predicate across a boundary unless the transformation preserves the required result.**

# **15. Correlated subqueries and decorrelation**

## **15.1 What is a correlated subquery?**

A correlated subquery references values from an outer query.

Consider:

```
SELECT
    u.user_id,
    u.email,
    (
        SELECT SUM(o.total_amount)
        FROM orders o
        WHERE o.user_id = u.user_id
          AND o.status = 'completed'
    ) AS total_revenue
FROM users u
WHERE u.country_code = 'SG';
```

The inner query references `u.user_id`.

A possible execution strategy is to evaluate the inner calculation once per qualifying outer user.

## **15.2 Internal execution model**

```
for user in selected_users:    revenue = execute_subquery(        user_id=user.user_id    )    yield user, revenue
```

Assume 150,000 qualifying users.

If the inner aggregate takes an average of 0.2 ms:

\\[ 150,000\times0.2=30,000\text{ ms} \\]

Approximately 30 seconds of cumulative inner processing.

This does not mean correlated subqueries are inherently inefficient.

If the outer input contains only ten users and the inner access path is efficient, the same strategy might be excellent.

## **15.3 PostgreSQL SubPlan example**

```
Index Scan on users u
  (actual rows=150000 loops=1)

  Index Cond: (country_code = 'SG')

  SubPlan 1

    -> Aggregate
         (actual time=0.150..0.200
          rows=1 loops=150000)

         -> Index Scan on orders o
              (actual rows=10 loops=150000)

              Index Cond:
                (user_id = u.user_id)

              Filter:
                (status = 'completed')
```

Calculate:

```
Inner aggregate executions:    150,000
Inner output rows:             150,000
Inner scan candidate output: 1,500,000
Cumulative aggregate time:       30 s
```

The scalar aggregate's one-row result is not evidence of small underlying work.

The `loops` multiplier is the critical field.

## **15.4 Decorrelation through preaggregation**

A possible rewrite:

```
WITH order_totals AS (
    SELECT
        user_id,
        SUM(total_amount) AS total_revenue
    FROM orders
    WHERE status = 'completed'
    GROUP BY user_id
)
SELECT
    u.user_id,
    u.email,
    t.total_revenue
FROM users u
LEFT JOIN order_totals t
    ON t.user_id = u.user_id
WHERE u.country_code = 'SG';
```

This expresses the calculation as a grouped relation joined to the users table.

**Correlated execution**

**Decorrelated execution**

A database optimiser can perform some decorrelation transformations automatically.

Writing the query explicitly in relational form may make alternative execution strategies easier to discover or evaluate.

## **15.5 Preserve empty-input semantics**

The previous rewrite uses a LEFT JOIN intentionally.

For a user with no completed orders:

```
SUM(o.total_amount)
```

returns NULL.

The missing grouped record from the LEFT JOIN also produces NULL.

But consider the correlated expression:

```
SELECT COUNT(*)
FROM orders o
WHERE o.user_id = u.user_id
```

For a user with no orders, this returns zero.

The equivalent grouped LEFT JOIN must account for the missing group:

```
COALESCE(t.total_orders, 0)
```

| Scalar subquery | No matching inner records | Grouped LEFT JOIN adjustment |
| --------------- | ------------------------- | ---------------------------- |
| SUM             | NULL                      | Usually none                 |
| AVG             | NULL                      | Usually none                 |
| MIN             | NULL                      | Usually none                 |
| MAX             | NULL                      | Usually none                 |
| COUNT(\*)       | 0                         | COALESCE to zero             |
| COUNT(column)   | 0                         | COALESCE to zero             |

For nonaggregate scalar subqueries, also preserve the error semantics associated with unexpectedly returning more than one record.

A normal join may multiply rows instead of raising the scalar-subquery error.

MySQL supports eligible correlated scalar-subquery transformations through its `subquery_to_derived` optimisation, with restrictions designed to preserve scalar semantics.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **15.6 Selective preaggregation**

The previous decorrelated query may aggregate all completed orders, even when only a small subset of users qualifies.

A more selective version:

```
WITH selected_users AS (
    SELECT
        user_id,
        email
    FROM users
    WHERE country_code = 'SG'
),
order_totals AS (
    SELECT
        o.user_id,
        SUM(o.total_amount) AS total_revenue
    FROM orders o
    JOIN selected_users u
        ON u.user_id = o.user_id
    WHERE o.status = 'completed'
    GROUP BY o.user_id
)
SELECT
    u.user_id,
    u.email,
    t.total_revenue
FROM selected_users u
LEFT JOIN order_totals t
    ON t.user_id = u.user_id;
```

This restricts the aggregation logically to orders belonging to selected users.

The optimiser must still choose appropriate physical access paths.

| Strategy                  | Strong use case               | Main risk                         |
| ------------------------- | ----------------------------- | --------------------------------- |
| Correlated indexed lookup | Very small outer set          | Repeated inner work               |
| Memoized inner lookup     | Repeated parameter keys       | Eviction or large cached results  |
| Global preaggregation     | Broad analytical workload     | Aggregates unnecessary groups     |
| Selective preaggregation  | Large but selective outer set | Additional join and grouping cost |

There is no universal best expression.

# **16. Explicit temporary tables**

Sometimes the best solution is to deliberately divide a complicated SQL statement into multiple execution phases.

Unlike an implicit Spool or materialized CTE, an explicit temporary table gives the developer more control over intermediate storage, indexing and reuse.

## **16.1 Why introduce a temporary table?**

Consider a complex reporting query:

```
Filter users
    |
Join orders
    |
Join order_items
    |
Join products
    |
Aggregate revenue
    |
Perform additional analytics
```

The optimiser must estimate the cardinality of every intermediate stage.

An early estimate error can propagate through the rest of the plan.

An explicit temporary table allows us to establish a physical boundary between phases.

### **Breaking a complex plan into phases**

This can improve downstream estimation, although accurate statistics and good plans are still not guaranteed.

## **16.2 SQL Server temporary tables**

```
SELECT
    user_id,
    country_code
INTO #selected_users
FROM dbo.users
WHERE tier IN ('premium', 'enterprise')
  AND country_code IN ('SG', 'MY');

CREATE UNIQUE CLUSTERED INDEX
    CX_selected_users
ON #selected_users (user_id);
```

Then:

```
SELECT
    u.country_code,
    COUNT_BIG(*) AS total_orders,
    SUM(o.total_amount) AS total_revenue
FROM #selected_users u
JOIN dbo.orders o
    ON o.user_id = u.user_id
WHERE o.status = 'completed'
GROUP BY u.country_code;
```

Cleanup:

```
DROP TABLE #selected_users;
```

SQL Server temporary tables support indexes and applicable statistics. They can provide a useful phase boundary and more information for subsequent compilation.

However, they also incur:

- `tempdb` allocations.
- Data population costs.
- Index creation costs.
- Possible recompilation overhead.
- Additional statement execution and management complexity.

## **16.3 SQL Server temporary table versus table variable**

```
DECLARE @selected_users TABLE (
    user_id BIGINT PRIMARY KEY,
    country_code CHAR(2)
);
```

Table variables are not simply memory-only structures.

Their estimation and optimisation behavior differs from temporary tables.

Modern SQL Server supports deferred compilation for eligible table-variable workloads under appropriate compatibility settings, improving some initial cardinality estimates.

That does not make table variables equivalent to temporary tables with full statistics.

| Feature                          | `#temp` table                      | `@table` variable                   |
| -------------------------------- | ---------------------------------- | ----------------------------------- |
| Stored through tempdb mechanisms | Yes                                | Yes                                 |
| Column-distribution statistics   | Supported                          | Generally unavailable               |
| Index flexibility                | Greater                            | More restricted                     |
| Compilation behavior             | Can use temporary-table statistics | Version and compatibility dependent |
| Lifetime                         | Session/procedure scope rules      | Variable scope                      |
| Large skewed intermediate data   | Often worth investigating          | Requires careful validation         |

## **16.4 PostgreSQL temporary tables**

```
BEGIN;

CREATE TEMP TABLE selected_users
ON COMMIT DROP
AS
SELECT
    user_id,
    country_code
FROM users
WHERE tier IN ('premium', 'enterprise')
  AND country_code IN ('SG', 'MY');

CREATE UNIQUE INDEX idx_selected_users_id
ON selected_users (user_id);

ANALYZE selected_users;

EXPLAIN (ANALYZE, BUFFERS)
SELECT
    u.country_code,
    COUNT(*) AS total_orders,
    SUM(o.total_amount) AS total_revenue
FROM selected_users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE o.status = 'completed'
GROUP BY u.country_code;

COMMIT;
```

The explicit `ANALYZE` is important because temporary tables may otherwise lack useful statistics for subsequent planning.

The `ON COMMIT DROP` option removes the temporary table when the transaction finishes.

In PostgreSQL EXPLAIN output:

```
Buffers: local hit=200 read=10
```

can indicate access to explicit temporary-table storage.

This differs from:

```
Buffers: temp read=200 written=100
```

which represents temporary working-file activity.

## **16.5 MySQL temporary tables**

```
CREATE TEMPORARY TABLE selected_users (
    user_id BIGINT NOT NULL PRIMARY KEY,
    country_code CHAR(2) NOT NULL
) ENGINE = InnoDB;

INSERT INTO selected_users (
    user_id,
    country_code
)
SELECT
    user_id,
    country_code
FROM users
WHERE tier IN ('premium', 'enterprise')
  AND country_code IN ('SG', 'MY');
```

Then:

```
EXPLAIN ANALYZE
SELECT
    u.country_code,
    COUNT(*) AS total_orders,
    SUM(o.total_amount) AS total_revenue
FROM selected_users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE o.status = 'completed'
GROUP BY u.country_code;
```

Cleanup:

```
DROP TEMPORARY TABLE selected_users;
```

Explicit temporary tables are distinct from internal temporary tables created automatically during optimisation and execution.

MySQL also has restrictions on referring to the same explicit temporary table multiple times within some statements.

## **16.6 Intermediate cardinality and compilation**

Suppose:

```
Estimated selected users in original plan:     300
Actual selected users:                     150,000
```

A single-statement plan might propagate that 500× error into repeated order lookups, hash-table sizing and sort workspace decisions.

A subsequent statement using a populated and appropriately analyzed temporary table may estimate the downstream input more accurately.

### **Illustrative cardinality propagation**

**Single-statement plan**

Estimated users

**300**

Estimated orders

**1,200**

Estimated order items

**3,600**

**Actual workload**

Actual users

**150,000**

Actual orders

**600,000**

Actual order items

**1,800,000**

**Reoptimized downstream phase**

Estimated users

**150,000**

Estimated orders

**580,000**

Estimated order items

**1,740,000**

Logarithmic scale. A temporary-table boundary can improve estimation in suitable plans, but the illustrated accuracy is not guaranteed.

## **16.7 When temporary tables are a good choice**

| Situation                                              | Reason                                            |
| ------------------------------------------------------ | ------------------------------------------------- |
| Expensive intermediate result reused across statements | Explicit reuse                                    |
| Large and complex optimisation search space            | Divide query into phases                          |
| Severe intermediate estimate errors                    | Obtain better information for downstream planning |
| Intermediate result requires its own index             | Create a query-specific access path               |
| Multi-step reporting workflow                          | Separate computation and consumption              |
| Repeated calculations within a stored procedure        | Avoid reconstructing the same relation            |

## **16.8 When temporary tables are harmful**

| Situation                                     | Potential cost                             |
| --------------------------------------------- | ------------------------------------------ |
| Small selective query                         | Unnecessary population overhead            |
| Intermediate result used once                 | No meaningful reuse                        |
| Large unfiltered data copied                  | Excessive temporary storage                |
| Many concurrent users create large tables     | Storage and allocation pressure            |
| Excessive temporary indexes                   | High construction cost                     |
| Boundary prevents useful transformations      | Lost predicate pushdown or join reordering |
| Multiple statements read changing source data | Consistency differences                    |

The last point is especially important.

A single SQL statement and a multi-statement temporary-table workflow can observe different database states depending on transaction isolation.

When result consistency matters, explicitly design the transaction boundary and isolation behavior.

# **17. Halloween protection**

This is an advanced database-engine correctness concept that every senior SQL Server performance engineer should understand.

## **17.1 The Halloween problem**

Suppose an UPDATE uses an index to locate records whose order amount is below a threshold.

```
UPDATE dbo.orders
SET total_amount = total_amount + 100
WHERE total_amount < 500;
```

Imagine an index on `total_amount`.

If the engine scans the index while simultaneously changing the indexed values, an updated row might move to a location that the same scan has not yet visited.

A naive execution implementation could encounter and update the same record multiple times.

## **17.2 Internal diagram**

### **Why reading and updating the same index can be dangerous**

Conceptual example of an unsafe implementation, not behavior that a correctly functioning SQL Server UPDATE should exhibit.

## **17.3 How an Eager Spool can protect correctness**

One traditional solution is to introduce a blocking boundary between identifying the qualifying records and modifying those records.

Conceptual SQL Server plan:

```
Index Update
    |
Eager Table Spool
    |
Index Seek
    |
Qualifying records
```

The Eager Spool captures the necessary modification inputs before the update operator consumes them.

This prevents changes to the scanned index from causing incorrect repeated processing through that access path.

SQL Server can also use other appropriate protection strategies rather than inserting a spool in every modification plan.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://techcommunity.microsoft.com\&sz=32)

Microsoft Community Hub



## **17.4 Why removing this Spool is dangerous**

A performance Spool is introduced primarily to reduce execution work.

A protection Spool may be introduced to guarantee correct modification semantics.

| Performance Spool                             | Correctness protection Spool                           |
| --------------------------------------------- | ------------------------------------------------------ |
| Avoids repeated computation                   | Separates or protects modification phases              |
| May be unnecessary with better indexing       | May be required despite expensive storage              |
| Can sometimes be avoided through plan changes | Must be replaced by another valid protection mechanism |
| Main concern is efficiency                    | Main concern is correctness                            |

SQL Server provides the query hint:

```
OPTION (NO_PERFORMANCE_SPOOL);
```

It can discourage optional performance spools, subject to documented exceptions. It is not a general mechanism for disabling required update protection.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Do not attempt to bypass correctness mechanisms to improve benchmark timings.

## **17.5 Modern SQL Server behavior**

Newer SQL Server releases can use alternative Halloween-protection implementations in certain scenarios.

Therefore, the presence or absence of an Eager Spool alone is not proof that a modification plan is protected or unprotected.

Version, build, compatibility settings and plan characteristics matter.

For PostgreSQL and MySQL, modification correctness is handled through their own executor, storage-engine, locking and row-version mechanisms.

Do not expect them to display a SQL Server-style Halloween-protection Spool.

## **17.6 Recursive CTEs and working structures**

Recursive queries are another case where intermediate storage serves a structural requirement.

Our categories table contains:

```
category_id
name
parent_id
```

SQL Server example:

```
;WITH category_tree AS (
    SELECT
        category_id,
        parent_id,
        name,
        0 AS depth
    FROM dbo.categories
    WHERE parent_id IS NULL

    UNION ALL

    SELECT
        c.category_id,
        c.parent_id,
        c.name,
        t.depth + 1
    FROM dbo.categories c
    JOIN category_tree t
        ON c.parent_id = t.category_id
)
SELECT *
FROM category_tree
OPTION (MAXRECURSION 100);
```

PostgreSQL and MySQL use `WITH RECURSIVE`:

```
WITH RECURSIVE category_tree AS (
    SELECT
        category_id,
        parent_id,
        name,
        0 AS depth
    FROM categories
    WHERE parent_id IS NULL

    UNION ALL

    SELECT
        c.category_id,
        c.parent_id,
        c.name,
        t.depth + 1
    FROM categories c
    JOIN category_tree t
        ON c.parent_id = t.category_id
    WHERE t.depth < 100
)
SELECT *
FROM category_tree;
```

Depending on the engine, execution may involve:

| Engine     | Recursive execution evidence                           |
| ---------- | ------------------------------------------------------ |
| SQL Server | Stack spool and related recursive plan operators       |
| PostgreSQL | Recursive Union and WorkTable Scan                     |
| MySQL      | Recursive CTE materialization and iterative processing |

Conceptually:

```
Anchor rows
    |
Working relation
    |
Recursive member
    |
New rows
    |
Repeat until termination
```

An index on `categories(parent_id)` can make recursive child retrieval much cheaper.

A recursive working structure cannot simply be removed because it appears expensive.

Depth limits protect these examples from unbounded recursion, but production hierarchical queries should also account for cycles and the intended traversal semantics.

# **18. Memory, disk and temporary-storage diagnostics**

Now we will connect intermediate-result operators to actual resource measurements.

## **18.1 SQL Server — tempdb usage**

SQL Server Spools commonly use internal worktable structures through `tempdb`.

Other operations, including sorts, hashes and temporary LOB storage, also consume internal tempdb space.

Consequently, a large tempdb allocation does not establish that a Spool alone caused it.

### **Capture statement I/O**

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
```

Execute the target query and inspect output such as:

```
Table 'orders'.
Logical reads 150000

Table 'Worktable'.
Logical reads 850000
Physical reads 1200

SQL Server Execution Times:
CPU time = 4200 ms
Elapsed time = 7300 ms
```

`Worktable` activity can provide evidence of internal intermediate processing.

However, the counters do not always identify one individual Spool when several worktable-consuming operations exist.

## **18.2 Measure session-level temporary allocations**

Run before and after the target query in the same SQL Server session:

```
SELECT
    session_id,

    user_objects_alloc_page_count,
    user_objects_dealloc_page_count,

    internal_objects_alloc_page_count,
    internal_objects_dealloc_page_count

FROM sys.dm_db_session_space_usage
WHERE session_id = @@SPID;
```

Suppose the results show:

| Counter                    | Before | After   | Difference |
| -------------------------- | ------ | ------- | ---------- |
| Internal allocated pages   | 100    | 200,100 | 200,000    |
| Internal deallocated pages | 80     | 190,080 | 190,000    |

Allocation volume:

\\[ 200,000\times8192 =1,638,400,000\text{ bytes} \\]

Approximately 1.64 GB of allocated page volume.

Net allocation increase:

\\[ (200,000-190,000)\times8192 =81,920,000\text{ bytes} \\]

Approximately 81.92 MB.

These are allocation counters, not cumulative physical disk-write counts.

The difference between allocated and deallocated pages also does not necessarily represent peak usage during the statement.

Session counters reflect completed-task accounting, so use task-level diagnostics when investigating active requests.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **18.3 Investigate an actively running request**

From an appropriately privileged monitoring session:

```
SELECT
    session_id,
    request_id,

    SUM(internal_objects_alloc_page_count)
        AS internal_allocated_pages,

    SUM(internal_objects_dealloc_page_count)
        AS internal_deallocated_pages,

    SUM(user_objects_alloc_page_count)
        AS user_allocated_pages

FROM sys.dm_db_task_space_usage

WHERE session_id = 57  -- Replace with target session

GROUP BY
    session_id,
    request_id;
```

Parallel requests can have multiple tasks. Aggregate the applicable task counters rather than inspecting only one worker.

## **18.4 SQL Server wait diagnostics**

Relevant symptoms may include:

| Wait or resource symptom         | Potential interpretation                                           |
| -------------------------------- | ------------------------------------------------------------------ |
| `PAGELATCH_*`                    | In-memory page latch contention; investigate the affected resource |
| `PAGEIOLATCH_*`                  | Waiting for applicable data-page I/O                               |
| `RESOURCE_SEMAPHORE`             | Execution-memory grant pressure                                    |
| High tempdb file latency         | Storage pressure from temporary activity                           |
| High Worktable reads             | Extensive internal result access                                   |
| Large internal allocation deltas | Significant workspace or worktable activity                        |

A wait type alone does not identify a Spool.

Correlate waits, actual operator metrics, tempdb file usage and concurrent requests.

## **18.5 PostgreSQL — temporary working files**

Use:

```
EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS
)
SELECT ...;
```

Important distinctions:

| Counter           | General meaning                                         |
| ----------------- | ------------------------------------------------------- |
| shared hit        | Shared-buffer cache accesses satisfied by cached blocks |
| shared read       | Blocks brought into shared buffers                      |
| local hit/read    | Access to temporary relations and their indexes         |
| temp read/written | Temporary working-file block activity                   |

Suppose the parent Materialize reports:

```
Buffers:
  shared hit=10000
  temp read=150000
  written=75000
```

Its child reports:

```
Buffers:
  shared hit=10000
  temp read=50000
  written=25000
```

For a simple serial subtree where these counters can be directly compared:

```
Materialize-local temp reads:
150000 - 50000 = 100000

Materialize-local temp writes:
75000 - 25000 = 50000
```

Approximate local temporary block-access volume:

\\[ 150,000\times8192 =1,228,800,000\text{ bytes} \\]

Approximately 1.23 GB.

Avoid summing inclusive parent and child counters indiscriminately, which can double-count activity.

## **18.6 PostgreSQL database-level temporary statistics**

```
SELECT
    datname,
    temp_files,
    temp_bytes,

    pg_size_pretty(temp_bytes)
        AS temporary_bytes_display,

    stats_reset

FROM pg_stat_database
WHERE datname = current_database();
```

These counters are cumulative across the database's workload, not operator-specific.

For statement-level aggregation, if `pg_stat_statements` is installed and configured:

```
SELECT
    queryid,
    calls,
    total_exec_time,
    mean_exec_time,
    temp_blks_read,
    temp_blks_written,
    query
FROM pg_stat_statements
ORDER BY
    temp_blks_read + temp_blks_written DESC
LIMIT 20;
```

This identifies statements associated with substantial temporary-file activity.

It does not identify which node within each statement caused it. Capture a representative actual plan for that investigation.

## **18.7 PostgreSQL memory configuration**

```
SHOW work_mem;
SHOW hash_mem_multiplier;
SHOW temp_buffers;
SHOW temp_file_limit;
SHOW track_io_timing;
```

| Setting             | Relevance                                                                    |
| ------------------- | ---------------------------------------------------------------------------- |
| work_mem            | Workspace for eligible operations, including tuple-store-related processing  |
| hash_mem_multiplier | Additional allowance for applicable hash-based operations, including Memoize |
| temp_buffers        | Session-local buffers for explicit temporary relations                       |
| temp_file_limit     | Limit on applicable temporary working-file usage                             |
| track_io_timing     | Enables additional I/O timing evidence                                       |

The temporary-file limit does not cover explicit temporary tables in the same way it covers executor working files.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



Increasing `temp_buffers` is not the general solution to a spilling Materialize operator.

Increasing `work_mem` is also not the same as increasing SQL Server's query-level execution-memory grant.

## **18.8 MySQL — internal temporary-table storage**

Inspect:

```
SELECT
    @@SESSION.tmp_table_size,
    @@SESSION.max_heap_table_size,
    @@SESSION.sort_buffer_size,
    @@GLOBAL.temptable_max_ram,
    @@GLOBAL.temptable_max_mmap;
```

Different settings affect different execution structures.

MySQL 8.4 commonly uses the TempTable engine for internal in-memory temporary tables, with applicable transitions to memory-mapped or InnoDB-backed storage according to configuration and limits.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



### **Session counters**

```
SHOW SESSION STATUS
WHERE Variable_name IN (
    'Created_tmp_tables',
    'Created_tmp_disk_tables',
    'Sort_merge_passes',
    'Handler_read_key',
    'Handler_read_rnd_next'
);
```

Capture before-and-after differences.

The existence of an internal temporary table does not mean that it necessarily used physical disk storage.

Also, a zero `Created_tmp_disk_tables` delta does not rule out every form of temporary backing or working-file activity.

## **18.9 MySQL Performance Schema memory monitoring**

Where the relevant instruments are available:

```
SELECT
    EVENT_NAME,
    CURRENT_COUNT_USED,
    CURRENT_NUMBER_OF_BYTES_USED,
    HIGH_NUMBER_OF_BYTES_USED
FROM performance_schema
    .memory_summary_global_by_event_name
WHERE EVENT_NAME LIKE 'memory/temptable/%'
ORDER BY CURRENT_NUMBER_OF_BYTES_USED DESC;
```

Global memory counters represent workload-wide state.

They are not automatically attributable to a particular derived table.

Use a controlled session, actual plan, statement history and applicable I/O instrumentation to build a stronger causal diagnosis.

# **19. Cost-based materialization decisions**

An intermediate-result structure should normally be evaluated by comparing the work it saves against the cost of constructing, storing and retrieving it.

## **19.1 The fundamental cost equation**

Without materialization:

\\[ C\_{\text{repeat}}=R\times C\_{\text{child}} \\]

With materialization:

\\[ C\_{\text{materialized}}= C\_{\text{child}}+C\_{\text{store}} +R\times C\_{\text{replay}}+C\_{\text{spill}} \\]

Where:

| Variable    | Meaning                                 |
| ----------- | --------------------------------------- |
| R           | Number of consumers or traversals       |
| Child cost  | Cost of producing the underlying result |
| Store cost  | Cost of retaining the result            |
| Replay cost | Cost of reading the stored result once  |
| Spill cost  | Additional temporary-storage processing |

This model assumes one complete construction, independent consumers and consistent replay costs.

Real engines can populate lazily, rebuild after parameter changes, cache by key or process only a portion of the result.

## **19.2 Worked example — beneficial materialization**

Suppose an expensive intermediate aggregation is referenced five times.

```
Child execution cost:       2,000 ms
Materialization cost:         300 ms
Replay cost:                  100 ms
Number of references:           5
Additional spill cost:          0 ms
```

Without materialization:

\\[ 5\times2000=10,000\text{ ms} \\]

With materialization:

\\[ 2000+300+5(100)=2800\text{ ms} \\]

Modeled speedup:

\\[ 10,000\div2800=3.57\times \\]

## **19.3 Worked example — harmful materialization**

Suppose the same intermediate result is consumed only once.

```
Child cost:                2,000 ms
Materialization cost:        300 ms
Replay cost:                 100 ms
Additional spill cost:     1,000 ms
```

Without materialization:

\\[ 1\times2000=2000\text{ ms} \\]

With materialization:

\\[ 2000+300+100+1000=3400\text{ ms} \\]

In this simplified example, materialization is 70% more expensive.

Unless another requirement justifies the boundary, the storage cost is unnecessary.

## **19.4 Interactive materialization decision simulator**

### **Recompute versus materialize cost model**

Result consumers

**5**

Child execution cost

**2,000 ms**

Storage construction cost

**300 ms**

Cost per complete replay

**100 ms**

Additional temporary-storage cost

**0 ms**

Repeated computation

**10,000 ms**

Materialize and replay

**2,800 ms**

Lower-cost strategy

## **Materialize**

Break-even consumers

# **1.21**

Educational fixed-cost model. Materialization can additionally change join choices, predicate pushdown, retained width and cardinality, which this model does not account for.Reset example

Try increasing the number of consumers, then increase spill cost.

The model demonstrates why the same intermediate result might be worth retaining in one query but not another.

## **19.5 Calculate the materialization tipping point**

Set the modeled costs equal:

\\[ R C\_{\text{child}}= C\_{\text{child}}+C\_{\text{store}} +R C\_{\text{replay}}+C\_{\text{spill}} \\]

Rearrange:

\\[ R= \frac{ C\_{\text{child}}+C\_{\text{store}}+C\_{\text{spill}} }{ C\_{\text{child}}-C\_{\text{replay}} } \\]

Using:

```
Child cost:    2,000 ms
Store cost:      300 ms
Replay cost:     100 ms
Spill cost:    5,000 ms
```

The crossing point is:

\\[ R=\frac{7300}{1900}\approx3.84 \\]

In this model, four or more complete consumers make materialization cheaper than recomputing the result.

There is no universal materialization tipping point.

# **20. Complete cross-database before-and-after investigations**

We will now investigate three common intermediate-result performance problems.

The scenarios are different because the engines expose different physical reuse mechanisms. The objective is to learn a transferable diagnostic method, not force identical operator names across all three databases.

## **20.1 SQL Server case study — expensive Index Spool**

### **Target query**

Retrieve the average review rating for selected products.

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
SET STATISTICS XML ON;

SELECT
    p.product_id,
    a.avg_rating
FROM dbo.products p
OUTER APPLY (
    SELECT AVG(CAST(r.rating AS DECIMAL(12,4)))
        AS avg_rating
    FROM dbo.reviews r
    WHERE r.product_id = p.product_id
) a
WHERE p.is_published = 1
  AND p.category_id = 100;

SET STATISTICS XML OFF;
SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

Assume:

```
Selected products:       10,000
Reviews table:       20,000,000
Average reviews:            40 per selected product
Existing review index:      review_id only
```

### **Before optimization**

Illustrative plan:

```
Nested Loops
  Actual Rows: 10000

  +-- Products access
  |     Actual Rows: 10000
  |
  +-- Stream Aggregate
        Actual Executions: 10000

        +-- Index Spool (Eager Spool)

              Seek Predicate:
                reviews.product_id = products.product_id

              Actual Executions: 10000

              +-- Clustered Index Scan: reviews
                    Actual Executions: 1
                    Actual Rows: 20000000
```

### **Interpret the actual work**

The Index Spool is not scanning the reviews table 10,000 times.

Instead, it builds an indexed intermediate structure from 20 million reviews and then uses that structure for repeated searches.

The Spool may be substantially better than the naive alternative.

But its construction is still expensive.

### **Before — temporary index construction**

Illustrative resource consumption:

```
Reviews logical reads:         240,000
Worktable logical reads:       750,000
Internal tempdb allocations:   920 MiB
CPU time:                      9,500 ms
Elapsed time:                 14,200 ms
```

### **Candidate correction**

```
CREATE INDEX idx_reviews_product_rating
ON dbo.reviews (product_id)
INCLUDE (rating);
```

### **After optimization**

```
Nested Loops
  Actual Rows: 10000

  +-- Products access
  |
  +-- Stream Aggregate
        Actual Executions: 10000

        +-- Index Seek
              idx_reviews_product_rating

              Actual Executions: 10000
              Actual Rows: 400000
```

The permanent index provides the desired lookup path without rebuilding an index during each execution.

| Metric                                     | Before    | After            |
| ------------------------------------------ | --------- | ---------------- |
| Temporary indexed construction             | Yes       | No               |
| Review rows supplied to index construction | 20M       | 0 at query time  |
| Qualifying review rows retrieved           | 400K      | 400K             |
| Worktable logical reads                    | 750K      | 0 for this spool |
| Illustrative elapsed time                  | 14,200 ms | 620 ms           |

Modeled speedup:

\\[ 14,200\div620\approx22.9\times \\]

### **Production consideration**

Do not automatically create a permanent index whenever an Index Spool appears.

Evaluate query frequency, index overlap, write overhead, storage size and whether the Spool indexes data that a base-table index can actually provide.

## **20.2 PostgreSQL case study — effective Memoize versus excessive inner lookups**

### **Target query**

```
EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    o.order_id,
    o.user_id,
    u.email
FROM orders o
JOIN users u
    ON u.user_id = o.user_id
WHERE o.status = 'completed';
```

Assume a filtered test workload with:

```
Qualifying orders:       1,000,000
Distinct user IDs:          50,000
```

### **Before — Nested Loop without caching**

```
Nested Loop
  (actual time=0.05..12500
   rows=1000000 loops=1)

  -> Orders access
       (actual rows=1000000 loops=1)

  -> Index Scan using users_pkey on users u
       (actual time=0.008..0.011
        rows=1 loops=1000000)

       Index Cond:
         (user_id = o.user_id)
```

Approximate cumulative inner execution time:

\\[ 1,000,000\times0.011=11,000\text{ ms} \\]

### **After — effective Memoize**

```
Nested Loop
  (actual time=0.06..1800
   rows=1000000 loops=1)

  -> Orders access
       (actual rows=1000000 loops=1)

  -> Memoize
       (actual rows=1 loops=1000000)

       Cache Key: o.user_id
       Cache Mode: logical

       Hits: 950000
       Misses: 50000
       Evictions: 0
       Overflows: 0
       Memory Usage: 8192kB

       -> Index Scan using users_pkey on users u
            (actual time=0.008..0.011
             rows=1 loops=50000)
```

Underlying lookup time:

\\[ 50,000\times0.011=550\text{ ms} \\]

The engine still needs to process one million joined records, but it avoids most user index accesses.

| Metric                    | Without Memoize | With Memoize |
| ------------------------- | --------------- | ------------ |
| Outer records             | 1,000,000       | 1,000,000    |
| Underlying user lookups   | 1,000,000       | 50,000       |
| Underlying lookup time    | 11 s            | 0.55 s       |
| Cache reuse               | None            | 95%          |
| Illustrative elapsed time | 12.5 s          | 1.8 s        |

### **How to investigate an alternative in PostgreSQL**

```
BEGIN;

SET LOCAL enable_memoize = off;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    o.order_id,
    o.user_id,
    u.email
FROM orders o
JOIN users u
    ON u.user_id = o.user_id
WHERE o.status = 'completed';

ROLLBACK;
```

Compare with the same query under `enable_memoize = on`.

Enabling Memoize permits the strategy; it does not force the optimiser to choose it.

The observed alternative may be Hash Join rather than Nested Loop without Memoize.

## **20.3 MySQL case study — unnecessary derived-table materialization**

### **Target query**

Retrieve completed orders for one customer.

```
SELECT
    d.order_id,
    d.total_amount
FROM (
    SELECT
        order_id,
        user_id,
        total_amount
    FROM orders
    WHERE status = 'completed'
) d
WHERE d.user_id = 1001;
```

Assume a suitable index:

```
CREATE INDEX idx_orders_user_status
ON orders (
    user_id,
    status,
    total_amount
);
```

### **Before — intentionally constrained materialization**

For laboratory investigation, disable derived merging and eligible condition pushdown in the current session.

```
SET @old_switch = @@SESSION.optimizer_switch;

SET SESSION optimizer_switch =
    'derived_merge=off,derived_condition_pushdown=off';

EXPLAIN ANALYZE
SELECT
    d.order_id,
    d.total_amount
FROM (
    SELECT
        order_id,
        user_id,
        total_amount
    FROM orders
    WHERE status = 'completed'
) d
WHERE d.user_id = 1001;
```

Illustrative plan:

```
-> Filter: (d.user_id = 1001)
   (actual rows=100 loops=1)

    -> Table scan on d
       (actual rows=35000000 loops=1)

        -> Materialize

            -> Filter: (status = 'completed')
               (actual rows=35000000 loops=1)

                -> Table scan on orders
                   (actual rows=50000000 loops=1)
```

MySQL might instead construct an automatic index on the materialized result. That could improve its consumption without eliminating the cost of building 35 million intermediate rows.

### **After — allow eligible merging**

```
SET SESSION optimizer_switch = @old_switch;

EXPLAIN ANALYZE
SELECT
    d.order_id,
    d.total_amount
FROM (
    SELECT
        order_id,
        user_id,
        total_amount
    FROM orders
    WHERE status = 'completed'
) d
WHERE d.user_id = 1001;
```

Assuming merging is enabled and selected:

```
-> Covering index lookup on orders
   using idx_orders_user_status

   (user_id=1001, status='completed')

   (actual rows=100 loops=1)
```

### **Comparison**

| Metric                       | Materialized plan | Merged plan                          |
| ---------------------------- | ----------------- | ------------------------------------ |
| Base-table candidates        | 50M               | Approximately 100 qualifying entries |
| Intermediate records         | 35M               | No large derived result              |
| Temporary-table construction | Yes               | No                                   |
| Final results                | 100               | 100                                  |
| Illustrative runtime         | 18 s              | 0.2 ms                               |

The extremely large improvement is possible because the original laboratory constraints deliberately prevent beneficial transformations.

It is not a claim about typical MySQL performance.

## **20.4 Compare the three optimization mechanisms**

### **Where the avoided work comes from**

**SQL Server**

Replace repeated temporary index construction with suitable permanent access.

Before

**14,200 ms**

After

**620 ms**

**PostgreSQL**

Reuse parameterized results and avoid repeated base-index retrieval.

Before

**12,500 ms**

After

**1,800 ms**

**MySQL**

Avoid constructing a broad intermediate relation by allowing selective access.

Before

**18,000 ms**

After

**0.2 ms**

Three separate illustrative workloads, normalized within each engine. These are not cross-database benchmarks or measured speed guarantees.

Notice that the appropriate treatment differs:

- SQL Server: eliminate an expensive construction step through better access.
- PostgreSQL: retain the cache because it prevents unnecessary work.
- MySQL: avoid the intermediate structure because it prevents efficient joint optimisation.

There is no general rule that materialization is good or bad.

# **21. Complete six-table anchor-query investigation**

We now return to our main query from the database engineering handbook.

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

In Lessons 04 and 05, we discovered that joining reviews directly to order items creates substantial fan-out.

The next question is:

**Should we physically retain and reuse intermediate relations when optimizing this query?**

## **21.1 Established illustrative row flow**

| Processing stage                             | Records     |
| -------------------------------------------- | ----------- |
| Eligible order-item result after other joins | 1,800,000   |
| Review records                               | 20,000,000  |
| Item-review joined result                    | 72,000,000  |
| Possible category groups                     | Up to 5,000 |
| Final output                                 | 5           |

A 40× increase in records occurs at the reviews join.

If the database materializes the expanded relation, temporary storage requirements may be substantial.

## **21.2 Materializing the wrong intermediate result**

Suppose we construct:

```
WITH expanded_sales AS MATERIALIZED (
    SELECT
        p.category_id,
        oi.product_id,
        o.user_id,
        oi.quantity * oi.unit_price AS revenue,
        r.rating
    FROM orders o
    JOIN users u
        ON u.user_id = o.user_id
    JOIN order_items oi
        ON oi.order_id = o.order_id
    JOIN products p
        ON p.product_id = oi.product_id
    JOIN reviews r
        ON r.product_id = oi.product_id
    WHERE o.status = 'completed'
      AND o.created_at >= NOW() - INTERVAL '90 days'
      AND u.tier IN ('premium', 'enterprise')
      AND u.country_code IN ('SG', 'MY')
      AND p.is_published = TRUE
)
SELECT
    category_id,
    SUM(revenue),
    AVG(rating)
FROM expanded_sales
GROUP BY category_id;
```

This PostgreSQL example demonstrates an undesirable physical boundary after fan-out.

Assume:

```
Expanded result:           72,000,000 rows
Retained payload:                  64 bytes
Illustrative storage overhead:     24 bytes
```

Modeled representation:

\\[ 72,000,000\times88=6.336\text{ GB} \\]

Materialization does not eliminate the 40× join amplification.

It may make the amplified result more expensive by requiring substantial temporary storage.

## **21.3 Materializing the correct intermediate result**

Instead, consider retaining the smaller qualifying-sales relation before joining reviews.

```
WITH qualifying_sales AS MATERIALIZED (
    SELECT
        p.category_id,
        oi.product_id,
        o.user_id,
        oi.quantity * oi.unit_price AS revenue
    FROM orders o
    JOIN users u
        ON u.user_id = o.user_id
    JOIN order_items oi
        ON oi.order_id = o.order_id
    JOIN products p
        ON p.product_id = oi.product_id
    WHERE o.status = 'completed'
      AND o.created_at >= NOW() - INTERVAL '90 days'
      AND u.tier IN ('premium', 'enterprise')
      AND u.country_code IN ('SG', 'MY')
      AND p.is_published = TRUE
)
SELECT ...
```

The retained relation has approximately 1.8 million records rather than 72 million.

At the same illustrative retained width:

\\[ 1,800,000\times88=158.4\text{ MB} \\]

### **Choosing the correct materialization boundary**

**After fan-out**

Qualifying sales

## **1.8M**

Join reviews

## **72M**

Store expanded result

## **6.34 GB**

**Before fan-out**

Qualifying sales

## **1.8M**

Store narrow result

## **158.4 MB**

Independent aggregation

## **Small summaries**

Equal-width theoretical comparison. Actual physical storage and total query work depend on each relation's representation and the downstream operators.

The important lesson is that the choice of materialization grain can matter much more than the storage implementation itself.

## **21.4 Result-preserving version: reuse review summaries**

As learned in Lesson 04, we can mathematically factor the original item-review combinations.

PostgreSQL:

```
WITH review_stats AS (
    SELECT
        product_id,
        COUNT(*) AS review_count,
        COUNT(rating) AS rating_count,
        SUM(CAST(rating AS DECIMAL(20,6)))
            AS rating_sum
    FROM reviews
    GROUP BY product_id
)
SELECT
    c.name AS category_name,
    COUNT(DISTINCT o.user_id) AS unique_buyers,

    SUM(
        oi.quantity
        * oi.unit_price
        * rs.review_count
    ) AS total_revenue,

    SUM(rs.rating_sum)
        / NULLIF(SUM(rs.rating_count), 0)
        AS avg_rating,

    COUNT(DISTINCT oi.product_id)
        AS products_sold

FROM orders o
JOIN users u
    ON u.user_id = o.user_id
JOIN order_items oi
    ON oi.order_id = o.order_id
JOIN products p
    ON p.product_id = oi.product_id
JOIN categories c
    ON c.category_id = p.category_id
JOIN review_stats rs
    ON rs.product_id = oi.product_id

WHERE o.status = 'completed'
  AND o.created_at >= NOW() - INTERVAL '90 days'
  AND u.tier IN ('premium', 'enterprise')
  AND u.country_code IN ('SG', 'MY')
  AND p.is_published = TRUE

GROUP BY c.category_id, c.name

HAVING
    SUM(rs.rating_sum)
    / NULLIF(SUM(rs.rating_count), 0) > 4.0

ORDER BY
    total_revenue DESC,
    c.category_id

LIMIT 5;
```

This preserves the original review-weighted revenue and rating mathematics, subject to compatible numeric types, precision and overflow behavior.

A deterministic secondary sort key has been added. Apply the same key when comparing with the original query.

The original revenue multiplication is intentionally retained here. Correcting that business definition is a separate task.

Because the review summary is referenced once, explicitly forcing its materialization is not necessarily beneficial.

Test the default PostgreSQL plan before adding `MATERIALIZED`.

## **21.5 Business-corrected query: reuse qualifying sales**

Suppose the business requirement is confirmed as:

- Revenue counts every sold item once.
- Ratings include reviews of distinct sold products.
- Buyers and sold products are counted independently of review multiplicity.

The qualifying-sales relation can support two different consumers:

This is a much stronger candidate for materialization because the same expensive qualifying-sales result is consumed twice.

## **21.6 SQL Server implementation using explicit temporary tables**

The following version implements the corrected business definition, not the original review-weighted revenue calculation.

```
DECLARE @cutoff DATETIME2 =
    DATEADD(DAY, -90, SYSDATETIME());

SELECT
    p.category_id,
    oi.product_id,
    o.user_id,
    CAST(
        oi.quantity * oi.unit_price
        AS DECIMAL(28,4)
    ) AS revenue
INTO #qualifying_sales
FROM dbo.orders o
JOIN dbo.users u
    ON u.user_id = o.user_id
JOIN dbo.order_items oi
    ON oi.order_id = o.order_id
JOIN dbo.products p
    ON p.product_id = oi.product_id
WHERE o.status = 'completed'
  AND o.created_at >= @cutoff
  AND u.tier IN ('premium', 'enterprise')
  AND u.country_code IN ('SG', 'MY')
  AND p.is_published = 1;
```

Candidate indexes:

```
CREATE CLUSTERED INDEX CX_qualifying_sales
ON #qualifying_sales (
    category_id,
    product_id,
    user_id
);

CREATE INDEX IX_qualifying_sales_buyers
ON #qualifying_sales (
    category_id,
    user_id
);
```

Aggregate:

```
;WITH category_sales AS (
    SELECT
        category_id,
        COUNT_BIG(DISTINCT user_id) AS unique_buyers,
        SUM(revenue) AS total_revenue,
        COUNT_BIG(DISTINCT product_id) AS products_sold
    FROM #qualifying_sales
    GROUP BY category_id
),
sold_products AS (
    SELECT DISTINCT
        category_id,
        product_id
    FROM #qualifying_sales
),
category_ratings AS (
    SELECT
        sp.category_id,
        AVG(CAST(r.rating AS DECIMAL(20,6)))
            AS avg_rating
    FROM sold_products sp
    JOIN dbo.reviews r
        ON r.product_id = sp.product_id
    GROUP BY sp.category_id
)
SELECT TOP (5)
    c.name AS category_name,
    s.unique_buyers,
    s.total_revenue,
    r.avg_rating,
    s.products_sold
FROM category_sales s
JOIN category_ratings r
    ON r.category_id = s.category_id
JOIN dbo.categories c
    ON c.category_id = s.category_id
WHERE r.avg_rating > 4.0
ORDER BY
    s.total_revenue DESC,
    s.category_id;

DROP TABLE #qualifying_sales;
```

The intermediate indexes might help one or both consumers, but constructing them also costs CPU, storage and elapsed time.

Measure the complete sequence:

```
Phase 1 execution
+ temporary-table population
+ temporary-index construction
+ phase 2 execution
+ cleanup and transaction effects
```

Do not report only the final SELECT runtime as the total optimization benefit.

## **21.7 PostgreSQL implementation**

Use the `qualifying_sales` materialized CTE shown in section 21.3, followed by:

```
, category_sales AS (
    SELECT
        category_id,
        COUNT(DISTINCT user_id) AS unique_buyers,
        SUM(revenue) AS total_revenue,
        COUNT(DISTINCT product_id) AS products_sold
    FROM qualifying_sales
    GROUP BY category_id
),
sold_products AS (
    SELECT DISTINCT
        category_id,
        product_id
    FROM qualifying_sales
),
category_ratings AS (
    SELECT
        sp.category_id,
        AVG(CAST(r.rating AS DECIMAL(20,6)))
            AS avg_rating
    FROM sold_products sp
    JOIN reviews r
        ON r.product_id = sp.product_id
    GROUP BY sp.category_id
)
SELECT
    c.name AS category_name,
    s.unique_buyers,
    s.total_revenue,
    r.avg_rating,
    s.products_sold
FROM category_sales s
JOIN category_ratings r
    ON r.category_id = s.category_id
JOIN categories c
    ON c.category_id = s.category_id
WHERE r.avg_rating > 4.0
ORDER BY
    s.total_revenue DESC,
    s.category_id
LIMIT 5;
```

Replace the `SELECT ...` placeholder at the end of the earlier snippet with this continuation.

Compare three variants:

| Variant             | Expected investigation                         |
| ------------------- | ---------------------------------------------- |
| Default CTE         | Observe normal planner behavior                |
| AS MATERIALIZED     | Evaluate shared-result construction and replay |
| AS NOT MATERIALIZED | Evaluate independent optimization of consumers |

An explicitly indexed PostgreSQL temporary table is another candidate if both consumers need access structures that a regular CTE result cannot provide.

## **21.8 MySQL implementation**

The same logical CTE structure can be adapted to MySQL using:

```
o.created_at >= NOW() - INTERVAL 90 DAY
```

Use ordinary CTE syntax rather than PostgreSQL's `AS MATERIALIZED` clause.

Inspect `EXPLAIN ANALYZE` and `EXPLAIN FORMAT=JSON` to establish whether:

- The qualifying-sales CTE is merged.
- It is materialized once and reused.
- Automatic indexes are constructed.
- Multiple consumers access the same retained result.
- Any expensive source subtree executes more than expected.

An explicit temporary table is also an alternative, but be mindful of MySQL's restrictions on multiple references to the same explicit temporary table in one statement. Separate staging and summary statements may be required.

## **21.9 Correctness validation**

For all three engines, the corrected query intentionally changes the original business calculation.

It includes qualifying sales for unrated products when their category otherwise meets the rating condition.

It calculates a review-weighted average across distinct sold products, not a sales-weighted average.

Validate these definitions with the business owner before deploying the query.

# **22. Advanced intermediate-result anti-patterns**

| Anti-pattern                                    | Execution-plan symptom                       | Candidate correction                               |
| ----------------------------------------------- | -------------------------------------------- | -------------------------------------------------- |
| Assuming a CTE executes once                    | Repeated identical subtrees                  | Materialization or explicit staging                |
| Materializing too early                         | Large result followed by selective filtering | Allow eligible predicate pushdown                  |
| Materializing after join fan-out                | Massive worktable or temporary-file activity | Move boundary to a smaller relational grain        |
| Missing permanent index                         | Expensive Eager Index Spool                  | Suitable permanent covering index                  |
| Excessive Table Spool rebuilds                  | High rebind count and low reuse              | Investigate correlation and access paths           |
| Ineffective Memoize                             | Many misses and evictions                    | Investigate distinct keys, memory and alternatives |
| Oversized cached result sets                    | Memoize overflows                            | Reduce retained data or reconsider strategy        |
| Repeated scalar subqueries                      | Very large SubPlan or iterator loop count    | Decorrelate or improve inner access                |
| Unnecessary intermediate columns                | Wide retained records                        | Narrow projection                                  |
| Unnecessary temporary indexes                   | Long construction phase                      | Index only required access paths                   |
| Temporary tables without statistics             | Inaccurate downstream estimates              | Collect applicable statistics                      |
| Forcing materialization everywhere              | Blocked transformations                      | Choose boundaries based on measured benefit        |
| Forcing all spools away                         | Increased repeated work or restricted plans  | Understand operator purpose first                  |
| Increasing memory globally                      | Concurrent resource pressure                 | Controlled session-level testing                   |
| Ignoring construction costs                     | Misleading performance improvement           | Measure complete execution lifecycle               |
| Splitting statements without consistency design | Results based on different source states     | Appropriate transaction and isolation design       |

## **22.1 Hidden repeated calculation**

Consider:

```
WITH expensive_result AS (
    SELECT
        user_id,
        SUM(total_amount) AS revenue
    FROM orders
    GROUP BY user_id
)
SELECT
    a.user_id,
    a.revenue,
    b.revenue AS next_user_revenue
FROM expensive_result a
JOIN expensive_result b
    ON b.user_id = a.user_id + 1;
```

Do not infer the physical execution from the number of CTE declarations.

There is one logical declaration, but potentially two physical evaluations.

Inspect the plan for repeated scans and aggregate subtrees.

## **22.2 Retaining unnecessarily wide records**

Before:

```
SELECT *
FROM orders
WHERE status = 'completed';
```

If the intermediate consumer requires only:

```
user_id
total_amount
```

Prefer an explicit projection:

```
SELECT
    user_id,
    total_amount
FROM orders
WHERE status = 'completed';
```

For a simple query, the optimiser may already prune unnecessary columns.

The benefit becomes particularly important when an explicit temporary table or materialized boundary actually retains the additional payload.

Assume ten million records:

| Retained representation | Bytes per row | Total modeled volume |
| ----------------------- | ------------- | -------------------- |
| Wide result             | 160           | 1.6 GB               |
| Narrow result           | 32            | 320 MB               |

The narrow intermediate representation is five times smaller.

That can affect memory pressure, temporary storage, cache effectiveness and replay cost.

## **22.3 OFFSET pagination and unnecessary buffering**

```
SELECT
    order_id,
    created_at
FROM orders
ORDER BY created_at DESC, order_id DESC
LIMIT 20 OFFSET 1000000;
```

An intermediate sorting or buffering strategy may need to process enough records to skip one million earlier results.

For sequential pagination, the keyset approach studied in Lesson 05 can eliminate that unnecessary intermediate processing.

## **22.4 Using materialization to hide a bad join**

A temporary table containing 72 million incorrectly expanded records does not solve the join-grain problem.

It merely changes where those records are stored.

Always correct the relational operation before attempting to make its temporary representation more efficient.

# **23. Practical laboratories**

These laboratories are designed to reproduce the operators and diagnostic techniques covered in this lesson.

No knowledge assessment is included.

Use a disposable database with sufficient storage. Some experiments deliberately generate inefficient access paths or constrained-memory execution.

## **23.1 Laboratory dataset setup**

You can reuse the existing one-million-order dataset from Lesson 03.

For the intermediate-result laboratories, a smaller dedicated dataset is also useful because it makes repeated execution and caching easier to observe.

Create three independent laboratory tables:

```
CREATE TABLE lab_users (
    user_id INT NOT NULL PRIMARY KEY,
    email VARCHAR(100) NOT NULL,
    country_code CHAR(2) NOT NULL
);

CREATE TABLE lab_orders (
    order_id BIGINT NOT NULL PRIMARY KEY,
    user_id INT NOT NULL,
    status VARCHAR(20) NOT NULL,
    total_amount DECIMAL(12,2) NOT NULL
);

CREATE TABLE lab_categories (
    category_id INT NOT NULL PRIMARY KEY,
    parent_id INT NOT NULL,
    name VARCHAR(100) NOT NULL
);
```

The intended distribution:

| Table          | Records   |
| -------------- | --------- |
| lab_users      | 10,000    |
| lab_orders     | 1,000,000 |
| lab_categories | 5,000     |

Each user has approximately 100 orders.

The data generators below create the same general distribution on all three engines.

### **PostgreSQL data generator**

```
INSERT INTO lab_users
SELECT
    n,
    'user' || n || '@example.com',
    CASE WHEN n % 10 = 0 THEN 'SG' ELSE 'MY' END
FROM generate_series(1, 10000) AS g(n);

INSERT INTO lab_orders
SELECT
    n,
    1 + ((n - 1) % 10000),
    CASE
        WHEN n % 5 = 0 THEN 'pending'
        ELSE 'completed'
    END,
    (1 + n % 100000) / 100.0
FROM generate_series(1, 1000000) AS g(n);

INSERT INTO lab_categories
SELECT
    n,
    n % 250,
    'Category ' || n
FROM generate_series(1, 5000) AS g(n);

ANALYZE lab_users;
ANALYZE lab_orders;
ANALYZE lab_categories;
```

### **SQL Server data generator**

```
;WITH digits AS (
    SELECT n
    FROM (VALUES
        (0),(1),(2),(3),(4),
        (5),(6),(7),(8),(9)
    ) d(n)
),
numbers AS (
    SELECT TOP (1000000)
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
SELECT n
INTO #lab_numbers
FROM numbers;

INSERT INTO lab_users
SELECT
    n,
    CONCAT('user', n, '@example.com'),
    CASE
        WHEN n % 10 = 0 THEN 'SG'
        ELSE 'MY'
    END
FROM #lab_numbers
WHERE n <= 10000;

INSERT INTO lab_orders
SELECT
    n,
    1 + ((n - 1) % 10000),
    CASE
        WHEN n % 5 = 0 THEN 'pending'
        ELSE 'completed'
    END,
    (1 + n % 100000) / 100.0
FROM #lab_numbers;

INSERT INTO lab_categories
SELECT
    n,
    n % 250,
    CONCAT('Category ', n)
FROM #lab_numbers
WHERE n <= 5000;

DROP TABLE #lab_numbers;

UPDATE STATISTICS lab_users;
UPDATE STATISTICS lab_orders;
UPDATE STATISTICS lab_categories;
```

### **MySQL data generator**

Create a temporary sequence through a CTE:

```
CREATE TEMPORARY TABLE lab_numbers (
    n INT PRIMARY KEY
);

INSERT INTO lab_numbers (n)
WITH digits AS (
    SELECT 0 AS n UNION ALL
    SELECT 1 UNION ALL SELECT 2 UNION ALL
    SELECT 3 UNION ALL SELECT 4 UNION ALL
    SELECT 5 UNION ALL SELECT 6 UNION ALL
    SELECT 7 UNION ALL SELECT 8 UNION ALL
    SELECT 9
)
SELECT
    1 + a.n
      + 10 * b.n
      + 100 * c.n
      + 1000 * d.n
      + 10000 * e.n
      + 100000 * f.n
FROM digits a
CROSS JOIN digits b
CROSS JOIN digits c
CROSS JOIN digits d
CROSS JOIN digits e
CROSS JOIN digits f;
```

Populate:

```
INSERT INTO lab_users
SELECT
    n,
    CONCAT('user', n, '@example.com'),
    CASE
        WHEN MOD(n, 10) = 0 THEN 'SG'
        ELSE 'MY'
    END
FROM lab_numbers
WHERE n <= 10000;

INSERT INTO lab_orders
SELECT
    n,
    1 + MOD(n - 1, 10000),
    CASE
        WHEN MOD(n, 5) = 0 THEN 'pending'
        ELSE 'completed'
    END,
    (1 + MOD(n, 100000)) / 100.0
FROM lab_numbers;

INSERT INTO lab_categories
SELECT
    n,
    MOD(n, 250),
    CONCAT('Category ', n)
FROM lab_numbers
WHERE n <= 5000;

DROP TEMPORARY TABLE lab_numbers;

ANALYZE TABLE
    lab_users,
    lab_orders,
    lab_categories;
```

### **Verify the dataset**

```
SELECT COUNT(*) FROM lab_users;
SELECT COUNT(*) FROM lab_orders;
SELECT COUNT(*) FROM lab_categories;

SELECT
    status,
    COUNT(*) AS total
FROM lab_orders
GROUP BY status;
```

Expected values:

| Record type                    | Expected count |
| ------------------------------ | -------------- |
| Users                          | 10,000         |
| Orders                         | 1,000,000      |
| Categories                     | 5,000          |
| Completed orders               | 800,000        |
| Pending orders                 | 200,000        |
| Categories with parent_id = 10 | 20             |

The generated status distribution is deliberately deterministic and correlated with user IDs. It should not be treated as realistic random production data.

## **Laboratory 01 — Reproduce repeated intermediate-result access**

**Engine:** SQL Server or PostgreSQL.

**Objective:** Observe a Nested Loop reusing an uncorrelated inner relation.

```
SELECT
    u.user_id,
    c.category_id
FROM lab_users u
CROSS JOIN lab_categories c
WHERE u.user_id BETWEEN 1 AND 100
  AND c.parent_id = 10;
```

Expected result count:

\\[ 100\times20=2,000 \\]

For PostgreSQL:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT
    u.user_id,
    c.category_id
FROM lab_users u
CROSS JOIN lab_categories c
WHERE u.user_id BETWEEN 1 AND 100
  AND c.parent_id = 10;
```

For SQL Server, enable the actual execution plan and:

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
```

Capture:

| Metric                              | Observed value |
| ----------------------------------- | -------------- |
| Join algorithm                      |                |
| Outer rows                          |                |
| Inner executions                    |                |
| Spool or Materialize present        |                |
| Underlying category scan executions |                |
| Total joined records                |                |
| Logical or shared-buffer accesses   |                |
| Elapsed time                        |                |

Expected learning outcome: the optimiser may reuse the same inner result many times instead of repeatedly evaluating it.

It may also reverse the join inputs or select a different strategy.

## **Laboratory 02 — Disable optional SQL Server performance spools**

**Objective:** Compare the benefit of an optional Spool with repeated child access.

Execute the Laboratory 01 query normally.

Then:

```
SELECT
    u.user_id,
    c.category_id
FROM lab_users u
CROSS JOIN lab_categories c
WHERE u.user_id BETWEEN 1 AND 100
  AND c.parent_id = 10
OPTION (NO_PERFORMANCE_SPOOL);
```

Compare:

| Measurement      | Default | NO_PERFORMANCE_SPOOL |
| ---------------- | ------- | -------------------- |
| Spool present    |         |                      |
| Child executions |         |                      |
| Logical reads    |         |                      |
| Worktable reads  |         |                      |
| CPU time         |         |                      |
| Elapsed time     |         |                      |
| Result records   | 2,000   | 2,000                |

If the original query has no Spool, adjust the input cardinalities or try a different repeated-inner workload.

The hint does not guarantee an otherwise identical plan.

## **Laboratory 03 — PostgreSQL Materialize on versus off**

```
BEGIN;

SET LOCAL enable_material = on;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    u.user_id,
    c.category_id
FROM lab_users u
CROSS JOIN lab_categories c
WHERE u.user_id BETWEEN 1 AND 1000
  AND c.parent_id = 10;

ROLLBACK;
```

Repeat:

```
BEGIN;

SET LOCAL enable_material = off;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    u.user_id,
    c.category_id
FROM lab_users u
CROSS JOIN lab_categories c
WHERE u.user_id BETWEEN 1 AND 1000
  AND c.parent_id = 10;

ROLLBACK;
```

Capture the number of underlying scans, Materialize loops and cumulative work.

PostgreSQL cannot suppress all materialization when it is needed for execution correctness or required capabilities.

## **Laboratory 04 — Reproduce PostgreSQL Memoize**

Create an index on the orders filter if useful, but ensure the users primary key is available.

```
BEGIN;

SET LOCAL enable_hashjoin = off;
SET LOCAL enable_mergejoin = off;
SET LOCAL enable_memoize = on;
SET LOCAL work_mem = '32MB';
SET LOCAL max_parallel_workers_per_gather = 0;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    o.order_id,
    u.email
FROM lab_orders o
JOIN lab_users u
    ON u.user_id = o.user_id
WHERE o.status = 'completed';

ROLLBACK;
```

The intended plan is a Nested Loop driven by orders with cached user lookups.

Depending on estimated costs, PostgreSQL may choose a different join orientation.

If necessary, test a parameterized LATERAL expression in the same laboratory:

```
SELECT
    o.order_id,
    u.email
FROM lab_orders o
CROSS JOIN LATERAL (
    SELECT email
    FROM lab_users u
    WHERE u.user_id = o.user_id
    OFFSET 0
) u
WHERE o.status = 'completed';
```

`OFFSET 0` is used here as an experimental query-boundary technique, not a general production recommendation.

With the intended plan and complete cache retention, the dataset has:

```
Completed-order requests: 800,000
Distinct referenced users:  8,000
Ideal misses:                8,000
Ideal hits:                792,000
Ideal hit ratio:               99%
```

Record actual rather than assumed outcomes.

## **Laboratory 05 — Reproduce Memoize eviction pressure**

Repeat Laboratory 04 using:

```
SET LOCAL work_mem = '64kB';
SET LOCAL hash_mem_multiplier = 1.0;
```

Then repeat with:

```
SET LOCAL work_mem = '32MB';
```

Keep the remaining session settings and query identical.

| Metric                 | Low memory | Higher memory |
| ---------------------- | ---------- | ------------- |
| Cache hits             |            |               |
| Cache misses           |            |               |
| Evictions              |            |               |
| Overflows              |            |               |
| Memory Usage           |            |               |
| Underlying index loops |            |               |
| Buffer accesses        |            |               |
| Execution Time         |            |               |

At very low memory, PostgreSQL may choose not to include Memoize at all.

That is itself a useful cost-based optimisation observation.

## **Laboratory 06 — PostgreSQL CTE optimization fence**

Create:

```
CREATE INDEX idx_lab_orders_user_status
ON lab_orders (user_id, status)
INCLUDE (order_id, total_amount);

ANALYZE lab_orders;
```

Materialized version:

```
EXPLAIN (ANALYZE, BUFFERS)
WITH selected_orders AS MATERIALIZED (
    SELECT
        order_id,
        user_id,
        total_amount
    FROM lab_orders
    WHERE status = 'completed'
)
SELECT *
FROM selected_orders
WHERE user_id = 1001;
```

Inline version:

```
EXPLAIN (ANALYZE, BUFFERS)
WITH selected_orders AS NOT MATERIALIZED (
    SELECT
        order_id,
        user_id,
        total_amount
    FROM lab_orders
    WHERE status = 'completed'
)
SELECT *
FROM selected_orders
WHERE user_id = 1001;
```

Expected result:

```
100 completed orders for user 1001.
```

Potential candidate comparison:

\\[ 800,000\div100=8,000\times \\]

The materialized version may construct an 800,000-record result, while the inline version can potentially access only 100 qualifying entries.

## **Laboratory 07 — PostgreSQL reusable multi-reference CTE**

```
EXPLAIN (ANALYZE, BUFFERS)
WITH totals AS MATERIALIZED (
    SELECT
        user_id,
        SUM(total_amount) AS revenue
    FROM lab_orders
    WHERE status = 'completed'
    GROUP BY user_id
)
SELECT
    'high_value' AS metric,
    COUNT(*) AS total
FROM totals
WHERE revenue >= 50000

UNION ALL

SELECT
    'low_value',
    COUNT(*)
FROM totals
WHERE revenue < 50000;
```

Repeat with `NOT MATERIALIZED`.

Inspect:

```
Underlying orders scan count
Aggregate execution count
CTE Scan nodes
Temporary-buffer activity
Total execution time
```

Here, the shared intermediate result contains 8,000 groups rather than 800,000 orders.

The cost of retaining it may be much lower than the cost of recomputing the underlying aggregation.

## **Laboratory 08 — MySQL merge versus materialization**

Create an appropriate index if absent:

```
CREATE INDEX idx_lab_orders_user_status
ON lab_orders (user_id, status, total_amount);
```

Save the session configuration:

```
SET @old_switch = @@SESSION.optimizer_switch;
```

Constrained materialization:

```
SET SESSION optimizer_switch =
    'derived_merge=off,derived_condition_pushdown=off';

EXPLAIN ANALYZE
SELECT
    d.order_id,
    d.total_amount
FROM (
    SELECT order_id, user_id, total_amount
    FROM lab_orders
    WHERE status = 'completed'
) d
WHERE d.user_id = 1001;
```

Restore the original configuration:

```
SET SESSION optimizer_switch = @old_switch;
```

Execute the same EXPLAIN ANALYZE again.

Compare actual input records, temporary-table construction and selected access methods.

You should investigate whether the optimizer can combine the parent and derived filters into a single efficient access path.

## **Laboratory 09 — MySQL semijoin materialization**

```
EXPLAIN ANALYZE
SELECT
    u.user_id
FROM lab_users u
WHERE u.user_id IN (
    SELECT o.user_id
    FROM lab_orders o
    WHERE o.status = 'completed'
);
```

Capture traditional EXPLAIN as well:

```
EXPLAIN
SELECT
    u.user_id
FROM lab_users u
WHERE u.user_id IN (
    SELECT o.user_id
    FROM lab_orders o
    WHERE o.status = 'completed'
);
```

Look for applicable semijoin strategies, materialized subquery references, deduplication and automatic lookup structures.

Experiment with the `materialization` and `semijoin` optimizer-switch settings in an isolated session, preserving and restoring the original configuration.

The intended result is 8,000 users.

## **Laboratory 10 — Correlated aggregate versus grouped join**

Baseline:

```
SELECT
    u.user_id,
    (
        SELECT SUM(o.total_amount)
        FROM lab_orders o
        WHERE o.user_id = u.user_id
          AND o.status = 'completed'
    ) AS revenue
FROM lab_users u;
```

Alternative:

```
WITH totals AS (
    SELECT
        user_id,
        SUM(total_amount) AS revenue
    FROM lab_orders
    WHERE status = 'completed'
    GROUP BY user_id
)
SELECT
    u.user_id,
    t.revenue
FROM lab_users u
LEFT JOIN totals t
    ON t.user_id = u.user_id;
```

Both should produce 10,000 users, including NULL revenue for those without completed orders.

Test with and without an appropriate orders join-column index in a disposable copy.

| Metric                  | Correlated | Grouped join |
| ----------------------- | ---------- | ------------ |
| Output rows             | 10,000     | 10,000       |
| Inner loops             |            |              |
| Orders records examined |            |              |
| Aggregate executions    |            |              |
| Temporary storage       |            |              |
| Total elapsed time      |            |              |

Do not assume the first query necessarily executes the subquery separately. Some optimisers may decorrelate it automatically.

## **Laboratory 11 — Observe Halloween protection in SQL Server**

Use a dedicated test table rather than the original orders table.

```
CREATE TABLE dbo.lab_halloween (
    id INT NOT NULL PRIMARY KEY,
    amount INT NOT NULL
);

INSERT INTO dbo.lab_halloween
VALUES
    (1, 100),
    (2, 200),
    (3, 300),
    (4, 400),
    (5, 500);

CREATE INDEX IX_lab_halloween_amount
ON dbo.lab_halloween (amount);
```

Enable the actual execution plan.

```
BEGIN TRANSACTION;

UPDATE dbo.lab_halloween
SET amount = amount + 100
WHERE amount < 500;

SELECT *
FROM dbo.lab_halloween
ORDER BY id;

ROLLBACK TRANSACTION;
```

Expected values during the transaction:

| id | amount |
| -- | ------ |
| 1  | 200    |
| 2  | 300    |
| 3  | 400    |
| 4  | 500    |
| 5  | 500    |

Inspect whether SQL Server introduces an Eager Spool, uses an alternative access path, or applies another protection strategy.

A five-row table may be too small to produce the intended index-access plan naturally. A larger disposable dataset can make the phenomenon easier to observe.

The objective is to understand the correctness requirement, not force unsafe execution.

Cleanup:

```
DROP TABLE dbo.lab_halloween;
```

## **Laboratory 12 — Explicit temporary table versus CTE**

Use the selected-users reporting query from section 16.

Test:

1. Ordinary single-statement query.
2. CTE-based query.
3. Explicit temporary table without an extra secondary index.
4. Explicit temporary table with an appropriate index and statistics.

Record the complete workflow:

| Phase                       | Elapsed time | I/O or buffer activity | Temporary storage |
| --------------------------- | ------------ | ---------------------- | ----------------- |
| Build intermediate relation |              |                        |                   |
| Create intermediate index   |              |                        |                   |
| Execute downstream query    |              |                        |                   |
| Additional consumers        |              |                        |                   |
| Total cost                  |              |                        |                   |

The key learning outcome is that a faster final statement does not necessarily mean a faster overall workflow.

## **Laboratory 13 — Find the correct anchor-query materialization boundary**

Use the scaled six-table e-commerce database.

Compare four strategies:

| Variant | Intermediate-result strategy                                      |
| ------- | ----------------------------------------------------------------- |
| A       | Original single-statement anchor query                            |
| B       | Factorized review summaries                                       |
| C       | Factorized query with explicitly retained qualifying-sales result |
| D       | Explicit temporary table with appropriate intermediate indexes    |

For equivalent-result testing, keep the original review-weighted mathematics in every variant.

Test the business-corrected query separately.

Measure:

```
Qualifying sales rows
Review summary rows
Join output rows
Number of source subtree executions
Number of intermediate consumers
Spool rebinds and rewinds
Memoize hits and misses
Temporary storage
Logical reads or buffer accesses
Total CPU where available
Total elapsed time
Final result equivalence
```

Use a fixed date cutoff for every comparison.

Run each variant several times under comparable conditions. Avoid clearing production caches.

## **Laboratory execution tracker**

### **Lesson 06 laboratory progress**

0 / 13

01 — SQL Server/PostgreSQL repeated intermediate access

02 — SQL Server optional performance Spools

03 — PostgreSQL Materialize comparison

04 — PostgreSQL Memoize

05 — PostgreSQL cache eviction

06 — PostgreSQL CTE optimization fence

07 — PostgreSQL reusable CTE

08 — MySQL merge versus materialize

09 — MySQL semijoin materialization

10 — Correlated aggregate versus grouped join

11 — SQL Server Halloween protection

12 — Temporary table versus CTE

13 — Six-table materialization boundary

&#x20;Copy progress checklist

# **24. Production troubleshooting framework**

## **24.1 Universal intermediate-result investigation**

When you encounter a Spool, Materialize, Memoize or temporary-result operation, follow this diagnostic sequence.

## **24.2 The first ten measurements to collect**

| Measurement                             | Why it matters                            |
| --------------------------------------- | ----------------------------------------- |
| Child actual rows                       | Establishes construction volume           |
| Child executions                        | Measures repeated underlying computation  |
| Parent executions                       | Establishes demand for reuse              |
| Estimated versus actual rows            | Identifies optimisation errors            |
| Retained row width                      | Indicates possible workspace requirements |
| Distinct parameter keys                 | Predicts cache reuse potential            |
| Rebinds and rewinds                     | Explains repeated initialization          |
| Hits, misses and evictions              | Explains cache effectiveness              |
| Temporary reads, writes and allocations | Measures storage-related costs            |
| Total CPU and elapsed time              | Establishes actual runtime impact         |

## **24.3 Root-cause decision matrix**

| Observation                                   | Likely investigation             | Potential correction                       |
| --------------------------------------------- | -------------------------------- | ------------------------------------------ |
| Eager Spool consumes 20M base rows            | Temporary index construction     | Permanent covering index                   |
| Lazy Spool repeatedly rebinds                 | Changing correlated parameters   | Better inner access or alternative join    |
| Spool rewinds frequently                      | Useful replay                    | Retain it unless better alternative exists |
| Materialize child executes once               | Avoided child repetition         | Often beneficial                           |
| Materialize outputs billions of rows          | Repeated consumer-side work      | Reconsider join algorithm or cardinality   |
| Memoize hit ratio 99%                         | Effective caching                | Usually preserve useful reuse              |
| Memoize hit ratio 5%                          | Low repetition or cache pressure | Compare noncached alternatives             |
| Memoize overflows                             | Per-key result too large         | Reduce result width/size where valid       |
| Materialized CTE rejects most rows afterward  | Missed selective optimisation    | Allow inlining or pushdown                 |
| Same CTE subtree executes several times       | Repeated computation             | Consider explicit reuse                    |
| Temporary table improves downstream estimates | Useful phase boundary            | Measure population and indexing costs      |
| Spool before UPDATE                           | Possible correctness protection  | Preserve modification semantics            |
| High temporary reads but low CPU              | Storage-related bottleneck       | Reduce retained data and investigate I/O   |
| High cached Worktable reads                   | Repeated memory-level work       | Reduce replay volume or repeated execution |

## **24.4 Compare all three engines**

| Diagnostic purpose            | SQL Server                        | PostgreSQL                   | MySQL                         |
| ----------------------------- | --------------------------------- | ---------------------------- | ----------------------------- |
| Actual execution plan         | SSMS / STATISTICS XML             | EXPLAIN ANALYZE              | EXPLAIN ANALYZE               |
| Repeated execution            | Actual Executions                 | loops                        | loops                         |
| Parameter changes             | Actual Rebinds                    | Rescan behavior              | Dependent execution           |
| Stored-result replay          | Actual Rewinds                    | Materialize                  | Materialize consumers         |
| Keyed caching                 | Eligible indexed spool strategies | Memoize                      | No direct general equivalent  |
| Internal intermediate storage | tempdb worktables                 | Tuple stores and temp files  | Internal temporary tables     |
| Temporary allocation evidence | Space-usage DMVs                  | Temp statistics and buffers  | Status and Performance Schema |
| Explicit temporary relation   | `#temp`                           | TEMP TABLE                   | TEMPORARY TABLE               |
| Optimizer decision analysis   | Showplan and relevant diagnostics | EXPLAIN and planner settings | Optimizer Trace               |
| Historical workload profiling | Query Store                       | pg_stat_statements           | Statement digest summaries    |

# **25. Intermediate-result operators and p50, p95, p99 latency**

Intermediate-result problems often appear only for particular parameter values or workload conditions.

Imagine an application query that retrieves the latest order history for customers.

Most customers have a small number of orders.

A minority have hundreds of thousands of orders, creating much larger intermediate structures.

A plan may perform well for ordinary customers but suffer from:

- Eager Spool construction delays.
- Repeated Spool rebuilds.
- Memoize eviction pressure.
- Temporary storage spills.
- Excessive repeated subquery execution.

Before optimization

After optimization

0 ms4K ms8K ms12K ms16K msp50p75p95p99

Illustrative latency distribution:

| Percentile | Before    | After  | Reduction |
| ---------- | --------- | ------ | --------- |
| p50        | 12 ms     | 10 ms  | 16.7%     |
| p75        | 35 ms     | 22 ms  | 37.1%     |
| p95        | 950 ms    | 90 ms  | 90.5%     |
| p99        | 14,200 ms | 620 ms | 95.6%     |

The improvement in median latency is relatively small.

The improvement in tail latency is much larger because the optimization eliminates the construction or repetition responsible for exceptional slow executions.

## **25.1 Temporary storage under concurrency**

Suppose one query uses a peak of 500 MiB of temporary intermediate storage.

If 40 similar requests execute simultaneously:

\\[ 40\times500=20,000\text{ MiB} \\]

Approximately 19.53 GiB of modeled concurrent temporary storage.

### **Concurrent temporary-storage pressure**

Simultaneous requests

**40**

Peak temporary storage per request

**500 MiB**

Hypothetical available storage

**20 GiB**

Modeled simultaneous usage

# **19.53 GiB**

Available capacity consumed

# **97.7%**

Assumes all requests reach their peak retained storage simultaneously. This is a capacity-planning scenario, not a prediction of actual storage allocation or throughput.

Production capacity planning must consider competing operations, storage latency, allocation lifetimes and available space.

A temporary-result optimization that is acceptable for one request may not scale to hundreds of concurrent requests.

# **26. Lesson 06 — Reference cheat sheet**

## **26.1 Operator master comparison**

| Operator                 | Primary purpose                             | Main risk                                      |
| ------------------------ | ------------------------------------------- | ---------------------------------------------- |
| Table Spool              | Store and replay records                    | Large worktable or repeated rebuilds           |
| Eager Spool              | Fully populate before consumption           | Blocking startup and unnecessary retention     |
| Lazy Spool               | Retain records incrementally                | Repeated rebinds or large eventual storage     |
| Index Spool              | Provide temporary indexed retrieval         | Expensive index construction                   |
| Row Count Spool          | Support count/existence-related processing  | Repeated inner evaluation                      |
| Window Spool             | Support window frame processing             | Large partitions or replay                     |
| Materialize              | Retain a tuple stream                       | Temporary-file activity and repeated traversal |
| Memoize                  | Cache results by parameter key              | Low hit ratio, evictions and overflows         |
| CTE Scan                 | Consume separately evaluated CTE            | Lost pushdown or large retained relation       |
| WorkTable Scan           | Consume recursive working relation          | Excessive recursive expansion                  |
| MySQL Materialize        | Construct an internal intermediate relation | Unnecessary population or temporary storage    |
| Explicit temporary table | Developer-controlled intermediate relation  | Construction cost and optimisation boundary    |

## **26.2 Eager versus Lazy versus Memoize**

**Eager**

Consume everything before returning.

**Lazy**

Retain records as requested.

**Memoize**

Reuse results associated with keys.

## **26.3 Essential formulas**

| Calculation                       | Formula                                            |
| --------------------------------- | -------------------------------------------------- |
| Repeated child work               | Child cost × executions                            |
| Spool rewind ratio                | Rewinds / applicable initializations               |
| Memoize hit ratio                 | Hits / (hits + misses)                             |
| Ideal cold-cache hit ratio        | 1 − distinct keys / requests                       |
| Lookup reduction                  | 1 − cached child executions / uncached executions  |
| Intermediate payload              | Retained rows × retained record width              |
| Cache memory estimate             | Keys × (entry overhead + result tuple storage)     |
| PostgreSQL temporary block volume | (Temp reads + writes) × block size                 |
| SQL Server allocation volume      | Allocated page delta × 8,192 bytes                 |
| Net temporary allocation          | Allocations − deallocations                        |
| Materialization cost              | Child + storage + replay costs + spill costs       |
| Concurrent storage estimate       | Concurrent requests × retained storage per request |
| Speedup                           | Original total runtime / optimized total runtime   |

## **26.4 What you must inspect for every intermediate operator**

**Spool**

Physical operation · Logical operation · Actual executions · Rebinds · Rewinds · Child executions · Worktable activity

Primary question: Is the Spool avoiding repeated work, building an access structure or preserving correctness?

**Materialize**

Child cardinality · Retained width · Materialize loops · Child loops · Temporary reads/writes · Consumer work

Primary question: Is retaining this stream cheaper than regenerating it?

**Memoize**

Cache key · Hits · Misses · Evictions · Overflows · Memory usage · Underlying lookup executions

Primary question: How much parameterized execution is actually being avoided?

**Materialized CTE or derived table**

Construction input · Stored output · Consumer count · Predicate pushdown · Automatic indexes · Repeated references

Primary question: Is this the correct boundary at which to retain the intermediate result?

**Explicit temporary table**

Population cost · Actual cardinality · Index build cost · Statistics · Downstream reads · Transaction consistency

Primary question: Does the complete multi-statement workflow outperform the original query?

# **27. Official technical references**

## **SQL Server**

| Reference                                                                                                                                                                                              | Subject                                  |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ---------------------------------------- |
| [Logical and Physical Showplan Operators](https://learn.microsoft.com/en-us/sql/relational-databases/showplan-logical-and-physical-operators-reference?view=sql-server-ver17\&utm_source=chatgpt.com)  | Spool operators and execution properties |
| [Common Table Expressions](https://learn.microsoft.com/en-us/sql/t-sql/queries/with-common-table-expression-transact-sql?view=sql-server-ver17\&utm_source=chatgpt.com)                                | CTE evaluation semantics                 |
| [Query Hints](https://learn.microsoft.com/en-us/sql/t-sql/queries/hints-transact-sql-query?view=sql-server-ver17\&utm_source=chatgpt.com)                                                              | NO_PERFORMANCE_SPOOL and other controls  |
| [Session Space Usage](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-objects/sys-dm-db-session-space-usage-transact-sql?utm_source=chatgpt.com)                  | Session-level tempdb allocations         |
| [Task Space Usage](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-objects/sys-dm-db-task-space-usage-transact-sql?view=sql-server-ver17\&utm_source=chatgpt.com) | Active-task temporary allocations        |
| [Halloween Protection](https://techcommunity.microsoft.com/blog/sqlserver/halloween-protection/383351?utm_source=chatgpt.com)                                                                          | Modification correctness                 |

## **PostgreSQL**

| Reference                                                                                                           | Subject                             |
| ------------------------------------------------------------------------------------------------------------------- | ----------------------------------- |
| [Using EXPLAIN](https://www.postgresql.org/docs/18/using-explain.html?utm_source=chatgpt.com)                       | Execution-plan interpretation       |
| [EXPLAIN Statement](https://www.postgresql.org/docs/18/sql-explain.html?utm_source=chatgpt.com)                     | Runtime instrumentation and buffers |
| [WITH Queries](https://www.postgresql.org/docs/18/queries-with.html?utm_source=chatgpt.com)                         | CTE inlining and materialization    |
| [Query Planning Configuration](https://www.postgresql.org/docs/18/runtime-config-query.html?utm_source=chatgpt.com) | enable_material and enable_memoize  |
| [Resource Consumption](https://www.postgresql.org/docs/18/runtime-config-resource.html?utm_source=chatgpt.com)      | Workspace and temporary-file limits |
| [Materialized Views](https://www.postgresql.org/docs/18/rules-materializedviews.html?utm_source=chatgpt.com)        | Persistent materialization          |

## **MySQL**

| Reference                                                                                                                        | Subject                       |
| -------------------------------------------------------------------------------------------------------------------------------- | ----------------------------- |
| [Derived Table Optimization](https://dev.mysql.com/doc/refman/8.4/en/derived-table-optimization.html?utm_source=chatgpt.com)     | Merge and materialization     |
| [Internal Temporary Tables](https://dev.mysql.com/doc/refman/8.4/en/internal-temporary-tables.html?utm_source=chatgpt.com)       | Intermediate storage          |
| [Semijoin and Antijoin Transformations](https://dev.mysql.com/doc/refman/8.4/en/semijoins-antijoins.html?utm_source=chatgpt.com) | Subquery execution strategies |
| [Correlated Subqueries](https://dev.mysql.com/doc/refman/8.4/en/correlated-subqueries.html?utm_source=chatgpt.com)               | Decorrelation opportunities   |
| [Switchable Optimizations](https://dev.mysql.com/doc/refman/8.4/en/switchable-optimizations.html?utm_source=chatgpt.com)         | Optimizer configuration       |
| [Optimizer Hints](https://dev.mysql.com/doc/refman/8.4/en/optimizer-hints.html?utm_source=chatgpt.com)                           | MERGE and NO_MERGE controls   |

**Validation scope:** Engine behavior and version-specific features were researched against technical documentation. The execution plans, benchmark figures, memory models and simulators are educational examples. The laboratory scripts have not been executed against live SQL Server, PostgreSQL or MySQL instances, and individual optimiser choices are not guaranteed.

# **28. What you must remember from Lesson 06**

The most important skill is distinguishing the cost of producing an intermediate result from the cost of retaining and consuming it.

| Question                                       | Principle                                                     |
| ---------------------------------------------- | ------------------------------------------------------------- |
| Is a Spool bad?                                | Not necessarily. It might avoid enormous repeated work.       |
| Is Materialize bad?                            | Not necessarily. It might provide cheap replay.               |
| Is Memoize always beneficial?                  | No. It depends on key repetition, retained size and memory.   |
| Does a CTE guarantee reuse?                    | No. Behavior depends on the engine and optimisation strategy. |
| Are temporary tables always faster?            | No. Include population, indexing and consumption costs.       |
| Does temporary storage mean physical disk I/O? | Not necessarily. Inspect the actual instrumentation.          |
| Should every expensive Spool be removed?       | No. Some serve essential correctness requirements.            |

The fundamental optimization hierarchy is:

**1**

**Correct relational semantics**

Avoid unnecessary join expansion and incorrect aggregation grain.

**2**

**Reduce construction work**

Apply appropriate filters and efficient access paths.

**3**

**Reduce retained data**

Store only necessary rows and columns.

**4**

**Choose appropriate reuse**

Compare recomputation, sequential replay and keyed caching.

**5**

**Control temporary resources**

Measure memory, allocation, I/O and concurrent demand.

**6**

**Validate complete execution**

Preserve correctness and measure the entire workflow.

Remember that a plan containing a Materialize operator with one million loops and a child with one loop can be substantially more efficient than a plan without Materialize.

Conversely, materializing 72 million unnecessary joined records can be far more expensive than correcting the original join grain.

**Optimize the reason for the operator, not merely its presence.**

# **Next lesson — Lesson 07**

## **Parallelism, Exchange Operators & Execution Engine Internals**

We have now completed the major physical operators that retrieve, join, process, buffer and reuse records.

The next step is understanding how database engines distribute that work across multiple execution workers.

**Distribute Streams**

Divide work across workers.

**Repartition Streams**

Move matching keys to appropriate workers.

**Gather Streams**

Combine parallel results.

**Parallel Skew**

One worker performs most of the work.

Lesson 07 will cover:

| Topic                        | Deep-dive focus                                  |
| ---------------------------- | ------------------------------------------------ |
| Serial vs parallel execution | Execution pipelines and worker tasks             |
| Degree of Parallelism        | DOP, MAXDOP and worker allocation                |
| Cost threshold               | SQL Server parallel-plan eligibility             |
| Exchange operators           | Distribute, Repartition and Gather Streams       |
| PostgreSQL Gather            | Parallel result consumption                      |
| PostgreSQL Gather Merge      | Preserving ordered worker output                 |
| Parallel scans               | Dividing table and index access work             |
| Parallel Hash Join           | Shared and partitioned hash processing           |
| Parallel aggregation         | Local and global transition states               |
| Row mode                     | Record-at-a-time execution                       |
| Batch mode                   | Batch and vectorized processing                  |
| Parallel worker skew         | Uneven key and row distribution                  |
| CPU versus elapsed time      | Why CPU can exceed wall-clock duration           |
| Amdahl's Law                 | The theoretical limits of parallel speedup       |
| Exchange waits               | Synchronization and consumer bottlenecks         |
| CXPACKET / CXCONSUMER        | SQL Server parallel wait interpretation          |
| Worker shortages             | THREADPOOL and worker pressure                   |
| NUMA                         | Memory locality and CPU scheduling               |
| MySQL execution model        | Differences from general intra-query parallelism |
| Parallel memory pressure     | Worker allocation and concurrent workspace       |
| Six-table anchor query       | Parallel plan investigation                      |
| Practical laboratories       | Compare serial and parallel execution            |

This lesson will be particularly important for diagnosing queries that have high CPU usage, uneven worker distribution, exchange bottlenecks and poor performance under concurrency.

Start Lesson 07 — Parallelism & Exchange Operators&#x20;
