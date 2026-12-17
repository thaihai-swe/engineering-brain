---
status: learning
tags: [databases, query-profiler, physical-operators]
updated: 2026-12
---

# **Lesson 05 — Sort, Aggregate, DISTINCT & Window Function Operators**

Phase 2 — Physical Operator Mastery · Database Performance Engineering

In Lesson 03, we studied how databases retrieve records using scans, seeks, lookups and bitmap access.

In Lesson 04, we studied how databases combine records using Nested Loop, Hash Join and Merge Join.

Now we will investigate what happens after those records are retrieved and joined: **how databases sort, group, aggregate, eliminate duplicates, rank records and calculate analytical results.**

These operators are particularly important because they frequently introduce:

- Blocking execution and high first-row latency.
- Large memory requirements.
- Memory grant contention.
- Temporary disk spills.
- Expensive intermediate results.
- Repeated sorting.
- Inefficient duplicate elimination.
- Poor analytical query performance.

Our goal is to understand these operations at the execution-engine level, not simply learn SQL syntax.

We will continue using SQL Server (MSSQL), PostgreSQL and MySQL with our established e-commerce database schema.

## **Lesson roadmap**

| Section | Topic                                                |
| ------- | ---------------------------------------------------- |
| 01      | Understanding data-processing operators              |
| 02      | Sort internals                                       |
| 03      | External merge sort and disk spills                  |
| 04      | Top-N Sort                                           |
| 05      | Incremental Sort and index ordering                  |
| 06      | Aggregate operator fundamentals                      |
| 07      | Hash Aggregate                                       |
| 08      | Stream Aggregate and GroupAggregate                  |
| 09      | Scalar Aggregate                                     |
| 10      | Parallel and partial aggregation                     |
| 11      | DISTINCT and duplicate elimination                   |
| 12      | COUNT(DISTINCT) at scale                             |
| 13      | Window function internals                            |
| 14      | Window frames, ranking and buffering                 |
| 15      | Memory management across database engines            |
| 16      | Complete SQL Server investigation                    |
| 17      | Complete PostgreSQL investigation                    |
| 18      | Complete MySQL investigation                         |
| 19      | Six-table anchor-query investigation                 |
| 20      | Practical laboratories                               |
| 21      | Production troubleshooting and reference cheat sheet |

All execution plans, memory models and timings in this lesson are illustrative unless explicitly stated otherwise.

# **1. Understanding data-processing operators**

## **1.1 Where these operators fit in an execution plan**

Consider the following query:

```
SELECT
    u.country_code,
    COUNT(DISTINCT o.user_id) AS unique_buyers,
    SUM(o.total_amount) AS total_revenue
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE o.status = 'completed'
GROUP BY u.country_code
HAVING SUM(o.total_amount) > 1000000
ORDER BY total_revenue DESC;
```

Our existing production-scale schema contains:

| Table       | Records     |
| ----------- | ----------- |
| users       | 5,000,000   |
| orders      | 50,000,000  |
| order_items | 150,000,000 |
| products    | 500,000     |
| reviews     | 20,000,000  |
| categories  | 5,000       |

A possible conceptual execution plan is:

A query returning only 50 rows might internally process 35 million joined records.

This is why final result count is often a poor indicator of query cost.

## **1.2 The four fundamental processing operations**

**Sort**

Changes ordering, not cardinality.

**Aggregate**

Combines records into groups.

**DISTINCT**

Eliminates duplicate values.

**Window Function**

Calculates values across related rows.

| Operator          | Input rows | Output rows                      |
| ----------------- | ---------- | -------------------------------- |
| Ordinary Sort     | N          | N                                |
| Grouped Aggregate | N          | Number of groups                 |
| Scalar Aggregate  | N          | Usually 1                        |
| DISTINCT          | N          | Number of distinct combinations  |
| Window Function   | N          | N                                |
| Top-N             | N          | At most N requested by the limit |

The most important distinction is between ordinary aggregation and window functions:

**GROUP BY collapses multiple records into groups. Window functions calculate additional values while preserving individual records.**

# **2. Sort operator — deep dive**

## **2.1 Why does a database need sorting?**

Sorting is not limited to queries containing `ORDER BY`.

Many internal operations require ordered data, even when the SQL statement does not explicitly request sorted results.

| SQL operation     | Why sorting may be required            |
| ----------------- | -------------------------------------- |
| ORDER BY          | Return records in a specified order    |
| GROUP BY          | Bring identical grouping keys together |
| DISTINCT          | Bring duplicate values together        |
| Merge Join        | Establish ordered join inputs          |
| ROW_NUMBER()      | Establish ranking order                |
| RANK()            | Identify ordered peer groups           |
| LAG() / LEAD()    | Locate previous or subsequent records  |
| UNION             | Support duplicate elimination          |
| Index creation    | Organize index keys                    |
| Ordered aggregate | Establish aggregate-specific ordering  |

The Sort operator can therefore appear in several places within the same execution plan.

## **2.2 Internal execution of a Sort**

Consider:

```
SELECT
    order_id,
    total_amount
FROM orders
ORDER BY total_amount DESC;
```

Without a suitable ordered access path, the database must establish the requested ordering.

### **Internal sorting process**

A conventional full Sort is a blocking operator.

It generally needs to consume its input before returning the first correctly ordered record.

This means a slow scan below a Sort can directly increase the query's first-row latency.

## **2.3 Sorting algorithm complexity**

Comparison-based sorting generally requires approximately:

\\[ O(N\log N) \\]

comparisons for efficient general-purpose sorting algorithms.

Consider the following approximate work scale:

| Records    | N × log₂(N)   |
| ---------- | ------------- |
| 1,000      | 9,966         |
| 10,000     | 132,877       |
| 100,000    | 1,660,964     |
| 1,000,000  | 19,931,569    |
| 10,000,000 | 232,534,967   |
| 50,000,000 | 1,278,771,238 |
| 72,000,000 | 1,879,218,025 |

These are theoretical work indicators, not measured comparison counts.

Sorting 72 million records can require vastly more CPU work than sorting 1.8 million records.

This connects directly to the 40× join fan-out we identified in Lesson 04.

## **2.4 In-memory sorting**

When the relevant input fits within the effective sort workspace, the engine can perform sorting without external merge passes.

Common conceptual algorithms include quicksort and heap-based sorting. Exact algorithm choices differ across engines.

PostgreSQL example:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT
    order_id,
    total_amount
FROM orders
WHERE user_id = 1001
ORDER BY total_amount DESC;
```

Illustrative plan:

```
Sort
  (cost=850.00..875.00 rows=10000 width=16)
  (actual time=5.100..5.800 rows=10000 loops=1)

  Sort Key: total_amount DESC
  Sort Method: quicksort
  Memory: 931kB

  -> Index Scan using idx_orders_user_id on orders
       (actual time=0.030..2.800
        rows=10000 loops=1)

       Index Cond: (user_id = 1001)

Execution Time: 6.200 ms
```

### **How to read this Sort**

| Property                 | Interpretation                          |
| ------------------------ | --------------------------------------- |
| Sort Key                 | Column or expression establishing order |
| Sort Method              | Algorithm or strategy used              |
| Memory                   | Reported memory used by the sort        |
| actual time first value  | Time until first sorted output          |
| actual time second value | Time until that invocation completes    |
| rows                     | Number of sorted rows emitted           |
| loops                    | Number of operator invocations          |

The Sort reports 5.8 ms inclusive time.

Its child reports 2.8 ms.

For this simple serial example, approximate exclusive sort time is:

\\[ 5.8-2.8=3.0\text{ ms} \\]

Remember the inclusive-timing rules from Lesson 02.

# **3. External merge sort and disk spills**

## **3.1 Why sorting spills to disk**

Suppose the database must sort 10 million records.

Assume:

```
Input rows:                10,000,000
Retained payload per row:  48 bytes
Illustrative overhead:     24 bytes
Available sort memory:     64 MiB
```

Approximate memory requirement:

\\[ 10,000,000\times(48+24) =720,000,000\text{ bytes} \\]

That is approximately 686.6 MiB.

The assumed requirement is much larger than the available workspace.

The database may use an external sorting strategy.

## **3.2 How external merge sorting works internally**

External sorting typically involves two fundamental phases.

### **Phase 1 — Create sorted runs**

### **Phase 2 — Merge the sorted runs**

If all initial runs cannot be merged together within available resources, intermediate merge passes may be required.

The expensive part is not just sorting comparisons.

It includes writing temporary records, reading them back, merging runs and possibly repeating that process.

## **3.3 Interactive sort memory calculator**

### **Sort workspace simulator**

Input records

**10,000,000**



Retained row payload

**48 bytes**



Assumed per-row overhead

**24 bytes**



Available sort memory

**64 MiB**



Modeled memory requirement

# **686.6 MiB**

Idealized initial chunks

# **11**

Memory pressure ratio

# **10.73×**

Approximate sorting work

# **232.5M**

N × log₂(N)

**Modeled records exceed the available workspace.**

This simplified model cannot predict actual sort memory, run counts or spill bytes. Engines may retain row pointers, use different record formats or apply bounded sorting.Reset example

Try reducing the retained row width from 48 bytes to 16 bytes.

Then reduce the input cardinality from 10 million to one million rows.

You will observe why reducing unnecessary intermediate records is often more effective than simply increasing memory.

## **3.4 Understanding temporary I/O cost**

In an idealized external sort where the complete sortable payload is written once and read once:

\\[ \text{Temporary I/O}\approx2\times\text{Payload} \\]

For a 720 MB payload:

\\[ 2\times720=1,440\text{ MB} \\]

An additional complete intermediate merge pass could add another approximately 1.44 GB.

Actual engines may write less than the modeled in-memory representation, compress intermediate records, retain some data in memory or perform multiple passes.

Therefore, use measured temporary I/O rather than assuming this formula predicts real disk traffic.

## **3.5 PostgreSQL external merge sort**

Illustrative plan:

```
Sort
  (actual time=7800..9600
   rows=10000000 loops=1)

  Sort Key: created_at DESC
  Sort Method: external merge
  Disk: 480000kB

  Buffers:
    shared hit=200000
    read=150000
    temp read=120000
    written=121000

  -> Seq Scan on orders
       (actual time=0.05..3800
        rows=10000000 loops=1)
```

Critical indicators:

| Evidence          | Meaning                             |
| ----------------- | ----------------------------------- |
| external merge    | Sorting used external storage       |
| Disk: 480000kB    | Reported disk-space usage           |
| temp read         | Temporary blocks read               |
| temp written      | Temporary blocks written            |
| High startup time | Input consumption and sorting delay |

Assuming an 8 KiB block size:

\\[ (120,000+121,000)\times8192 =1,974,272,000\text{ bytes} \\]

Approximately 1.97 GB of reported temporary block-access volume.

Notice the difference between `Disk` and temporary block traffic.

Disk-space usage and cumulative reads/writes are different measurements. An operation can reuse or revisit temporary storage.

PostgreSQL's EXPLAIN instrumentation identifies sorting strategy and relevant memory or disk usage.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



## **3.6 SQL Server sort spill**

A SQL Server actual execution plan might show:

```
Sort

Order By:
    orders.created_at DESC

Estimated Number of Rows:
    100000

Actual Number of Rows:
    10000000

Warnings:
    Spill to tempdb
```

The underlying estimate error is:

\\[ 10,000,000\div100,000=100\times \\]

This might cause SQL Server to request insufficient execution workspace.

Depending on SQL Server version and runtime instrumentation, the plan can provide additional spill information such as spill level, affected threads and temporary I/O details.

Inspect query-level memory grants and actual Sort properties together.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **3.7 MySQL filesort**

MySQL uses the term `filesort` for an additional sorting operation that is not satisfied by the selected index ordering.

```
EXPLAIN
SELECT
    order_id,
    total_amount
FROM orders
ORDER BY total_amount DESC;
```

Possible output:

| table  | type | rows       | Extra          |
| ------ | ---- | ---------- | -------------- |
| orders | ALL  | 50,000,000 | Using filesort |

A critical distinction:

**Using filesort does not necessarily mean that sorting spilled to disk.**

MySQL can perform filesort entirely within memory when applicable.

Supplement the plan with session-level counters:

```
SHOW SESSION STATUS
WHERE Variable_name IN (
    'Sort_rows',
    'Sort_scan',
    'Sort_range',
    'Sort_merge_passes'
);
```

Capture these values before and after the target statement in the same isolated session.

| Counter           | General meaning                                |
| ----------------- | ---------------------------------------------- |
| Sort_rows         | Records associated with sorting                |
| Sort_scan         | Sort operations associated with scans          |
| Sort_range        | Sort operations associated with range accesses |
| Sort_merge_passes | Merge passes performed by sorting operations   |

MySQL also exposes filesort details through Optimizer Trace.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



# **4. Top-N Sort — retrieving the highest or lowest N records**

## **4.1 Why sorting everything may be unnecessary**

Consider a business requirement:

> Retrieve the ten orders with the highest total amount.

PostgreSQL and MySQL:

```
SELECT order_id, total_amount
FROM orders
ORDER BY total_amount DESC
LIMIT 10;
```

SQL Server:

```
SELECT TOP (10)
    order_id,
    total_amount
FROM dbo.orders
ORDER BY total_amount DESC;
```

A naive implementation might:

```
Read 50 million records
          |
Sort all 50 million records
          |
Return the first 10
```

However, the database may use a bounded sorting algorithm that retains only the best candidates encountered so far.

```
Read 50 million records
          |
Maintain the best 10 candidates
          |
Sort retained candidates
          |
Return 10 records
```

This is commonly known as Top-N sorting.

## **4.2 Top-N heap internals**

Suppose we want the three highest order amounts.

Input:

```
450, 100, 850, 250, 600, 150, 920, 300
```

The database can maintain a bounded heap containing the three best candidates.

### **Interactive Top-3 sorting simulation**

Input records examined

# **1 / 8**

Records retained

# **1**

The incoming value 450 qualifies for the current top three.

Previous

ResetNext record

The retained values are displayed in ranking order for clarity, rather than in the actual internal heap layout.

The engine does not need to retain every input record.

However, it still generally needs to examine every candidate record unless an earlier operator provides the necessary ordering or another valid early-termination mechanism.

## **4.3 Top-N complexity**

| Strategy               | Approximate CPU complexity | Retained-record complexity         |
| ---------------------- | -------------------------- | ---------------------------------- |
| Full comparison sort   | O(N log N)                 | O(N), for a simple in-memory model |
| Bounded heap Top-K     | O(N log K)                 | O(K)                               |
| Suitable ordered index | Approximately O(log N + K) | Small streaming workspace          |

For 50 million records and ten requested results:

\\[ 50M\times\log_2(50M)\approx1.279B \\]

Compared with:

\\[ 50M\times\log_2(10)\approx166.1M \\]

These are simplified work estimates. Actual comparisons depend on implementation and the distribution of input values.

## **4.4 PostgreSQL Top-N execution plan**

```
Limit
  (actual time=6800.00..6800.01
   rows=10 loops=1)

  -> Sort
       (actual time=6800.00..6800.01
        rows=10 loops=1)

       Sort Key: total_amount DESC
       Sort Method: top-N heapsort
       Memory: 26kB

       -> Seq Scan on orders
            (actual time=0.05..4800.00
             rows=50000000 loops=1)
```

Notice the difference:

```
Sort output:       10 rows
Sort input:        50,000,000 rows
Sort memory:       26kB
Total execution:   approximately 6.8 seconds
```

The sort consumes very little memory, but the query remains slow because it must examine 50 million orders.

**A small-memory Sort is not necessarily a cheap Sort.**

## **4.5 SQL Server Top N Sort**

An eligible SQL Server plan can use a Top N Sort operator to combine bounded sorting with the requested row limit.

Inspect:

```
Physical Operation: Top N Sort
Order By: total_amount DESC
Top Rows: 10
```

Compare the number of records produced by the Sort with the actual records supplied by its child.

SQL Server may also represent the query using separate Top and Sort operators, depending on the plan.

## **4.6 MySQL Top-N optimization**

MySQL can use a priority-queue optimization for eligible filesort operations involving `LIMIT`.

Inspect:

```
SET optimizer_trace = 'enabled=on';

SELECT order_id, total_amount
FROM orders
ORDER BY total_amount DESC
LIMIT 10;

SELECT TRACE
FROM information_schema.OPTIMIZER_TRACE;

SET optimizer_trace = 'enabled=off';
```

Look for:

```
filesort_priority_queue_optimization
```

This helps establish whether the optimiser selected a bounded sorting strategy.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **4.7 The better optimization — eliminate sorting altogether**

Create a suitable ordered index.

PostgreSQL:

```
CREATE INDEX idx_orders_amount_desc
ON orders (total_amount DESC)
INCLUDE (order_id);
```

SQL Server, assuming `order_id` is the clustered key:

```
CREATE INDEX idx_orders_amount_desc
ON dbo.orders (total_amount DESC);
```

MySQL InnoDB, assuming `order_id` is the primary key:

```
CREATE INDEX idx_orders_amount_desc
ON orders (total_amount DESC);
```

A possible PostgreSQL plan:

```
Limit
  (actual time=0.040..0.055 rows=10 loops=1)

  -> Index Only Scan using idx_orders_amount_desc
       on orders

       (actual time=0.038..0.051
        rows=10 loops=1)

       Heap Fetches: 0
       Buffers: shared hit=4
```

### **Three approaches to the same Top-10 query**

**Full sort**

**Top-N heapsort**

**Ordered index**

| Metric                      | Top-N Sort              | Ordered index    |
| --------------------------- | ----------------------- | ---------------- |
| Candidate rows examined     | 50,000,000              | Approximately 10 |
| Explicit sorting            | Yes                     | No               |
| Early termination           | No, for unordered input | Yes              |
| Illustrative execution time | 6,800 ms                | 0.055 ms         |

For stable ordering when amounts tie, add a unique secondary ordering key:

```
ORDER BY total_amount DESC, order_id DESC
```

The matching index should provide that ordering when deterministic early termination is important.

# **5. Incremental Sort and exploiting existing ordering**

## **5.1 What is Incremental Sort?**

Suppose the query requires ordering by three columns:

```
SELECT
    user_id,
    created_at,
    order_id
FROM orders
ORDER BY user_id, created_at, order_id;
```

An existing index provides ordering on `user_id`.

The records are already grouped in user order, but not necessarily ordered by date within each user.

Instead of sorting all records together, PostgreSQL can potentially sort smaller batches using the presorted prefix.

### **Full Sort versus Incremental Sort**

Conceptual prefix-based sorting. PostgreSQL may combine small groups into larger sorting batches internally.

## **5.2 Computational benefit**

Assume:

```
Total rows:       1,000,000
Distinct users:      10,000
Rows per user:          100
```

Full sorting work:

\\[ 1,000,000\log_2(1,000,000) \approx19.93M \\]

Idealized per-group sorting work:

\\[ 10,000\times100\log_2(100) \approx6.64M \\]

Approximately three times less comparison work in this balanced example.

Memory requirements can also decrease because the engine may not need to retain all one million records at once.

## **5.3 PostgreSQL execution plan**

```
Incremental Sort
  (actual rows=1000000 loops=1)

  Sort Key:
    user_id, created_at, order_id

  Presorted Key:
    user_id

  Full-sort Groups: 10000
    Sort Method: quicksort
    Average Memory: 32kB
    Peak Memory: 32kB

  -> Index Scan using idx_orders_user_id
       on orders
```

Important properties:

| Field             | Meaning                                                  |
| ----------------- | -------------------------------------------------------- |
| Presorted Key     | Ordering already supplied by child                       |
| Sort Key          | Complete ordering required                               |
| Full-sort Groups  | Batches processed using the full-sort strategy           |
| Pre-sorted Groups | Additional prefix-group sorting statistics, when present |
| Average Memory    | Average reported memory for applicable batches           |
| Peak Memory       | Peak reported memory for applicable batches              |

Incremental Sort can reduce workspace requirements and provide earlier output, but incorrect assumptions about group sizes can make the chosen plan less attractive.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



SQL Server and MySQL can also exploit existing index ordering to avoid unnecessary sorting. However, do not assume that they expose an identical general-purpose PostgreSQL `Incremental Sort` operator.

# **6. Aggregate operator fundamentals**

## **6.1 What aggregation does internally**

Consider:

```
SELECT
    status,
    COUNT(*) AS total_orders,
    SUM(total_amount) AS total_revenue
FROM orders
GROUP BY status;
```

Input:

| order_id | status    | total_amount |
| -------- | --------- | ------------ |
| 1001     | completed | 100          |
| 1002     | pending   | 200          |
| 1003     | completed | 300          |
| 1004     | cancelled | 400          |
| 1005     | completed | 500          |

Output:

| status    | total_orders | total_revenue |
| --------- | ------------ | ------------- |
| completed | 3            | 900           |
| pending   | 1            | 200           |
| cancelled | 1            | 400           |

Five records become three groups.

Internally, an aggregate maintains a state representing the calculation for each relevant group.

## **6.2 Aggregate transition state**

| Aggregate       | Conceptual state                                   |
| --------------- | -------------------------------------------------- |
| COUNT(\*)       | Running record count                               |
| COUNT(column)   | Running non-null count                             |
| SUM             | Running sum and null state                         |
| AVG             | Sum and non-null count                             |
| MIN             | Smallest non-null value                            |
| MAX             | Largest non-null value                             |
| COUNT(DISTINCT) | Deduplicated values or equivalent exact processing |
| STRING_AGG      | Accumulated string data and applicable ordering    |

For example, `AVG` does not need to retain every original record merely to calculate an average.

Conceptually:

```
total = 0count = 0for order in matching_orders:    if order.total_amount is not None:        total += order.total_amount        count += 1result = total / count if count > 0 else None
```

Actual data types, precision and transition-state implementations vary by database.

## **6.3 Fundamental aggregation strategies**

**Hash aggregation**

Maintain states in a group-key hash table.

**Ordered aggregation**

Process adjacent rows with the same grouping key.

# **7. Hash Aggregate — deep dive**

## **7.1 How Hash Aggregate works**

A Hash Aggregate maintains a hash table keyed by the `GROUP BY` columns.

Consider:

```
SELECT
    user_id,
    COUNT(*) AS total_orders,
    SUM(total_amount) AS total_revenue
FROM orders
GROUP BY user_id;
```

Conceptual implementation:

```
groups = {}for order in orders:    key = order.user_id    if key not in groups:        groups[key] = {            "count": 0,            "revenue": 0        }    groups[key]["count"] += 1    groups[key]["revenue"] += order.total_amountfor key, state in groups.items():    yield key, state
```

Unlike a Hash Join, which retains records for matching, an ordinary Hash Aggregate can retain compact transition states for each group.

## **7.2 Interactive Hash Aggregate simulation**

### **Build group states one record at a time**

Input records processed

# **1 / 6**

Group states retained

# **1**

Previous

ResetNext record

The number of retained group states depends primarily on the number of distinct grouping keys, not simply the number of input records.

This is a fundamental difference between full sorting and ordinary hash aggregation.

## **7.3 Why group cardinality matters**

Compare two queries against our 50-million-row orders table.

**Query A — few groups**

```
SELECT status, SUM(total_amount)
FROM orders
GROUP BY status;
```

**Query B — many groups**

```
SELECT user_id, SUM(total_amount)
FROM orders
GROUP BY user_id;
```

Assume four statuses and five million distinct users.

| Metric                  | Query A    | Query B          |
| ----------------------- | ---------- | ---------------- |
| Input rows              | 50 million | 50 million       |
| Output groups           | 4          | 5 million        |
| Aggregate updates       | 50 million | 50 million       |
| Group states            | 4          | 5 million        |
| Hash workspace pressure | Very low   | Potentially high |

Both queries scan the same number of records.

But Query B may require a vastly larger aggregation hash table.

## **7.4 Hash Aggregate memory calculation**

A simplified model:

\\[ M\_{\text{aggregate}}\approx G(W_k+W_s+O)+M_b \\]

Where \\(G\\) is the number of groups, \\(W_k\\) is grouping-key width, \\(W_s\\) is aggregate-state width, \\(O\\) is per-entry overhead, and \\(M_b\\) is other structural overhead.

Suppose:

```
Distinct groups:     5,000,000
Grouping key:        8 bytes
Aggregate state:     32 bytes
Entry overhead:      32 bytes
```

Estimated entry storage:

\\[ 5,000,000\times72=360,000,000 \\]

Approximately 360 MB before additional bucket-array and allocator overhead.

## **7.5 Interactive aggregation memory calculator**

### **Hash Aggregate workspace simulator**

Distinct groups

**1,000,000**



Group key width

**8 bytes**



Aggregate state width

**32 bytes**



Available workspace

**64 MiB**



Modeled memory requirement

# **75.5 MiB**

Memory pressure ratio

# **1.18×**

**Modeled group states exceed available workspace.**

Assumes 32 bytes of per-group overhead and another 10% structural allowance. Actual aggregate states can have variable sizes and different memory requirements.Reset example

## **7.6 PostgreSQL HashAggregate execution plan**

Healthy example:

```
HashAggregate
  (cost=1500000..1500001 rows=4 width=48)
  (actual time=8500..8500.01 rows=4 loops=1)

  Group Key: status
  Batches: 1
  Memory Usage: 24kB

  -> Seq Scan on orders
       (actual rows=50000000 loops=1)
```

Spilling example:

```
HashAggregate
  (rows=100000)
  (actual rows=5000000 loops=1)

  Group Key: user_id

  Planned Partitions: 16
  Batches: 129
  Memory Usage: 32800kB
  Disk Usage: 1840000kB

  -> Seq Scan on orders
       (actual rows=50000000 loops=1)
```

Interpretation:

| Evidence                  | Diagnosis                             |
| ------------------------- | ------------------------------------- |
| Estimated groups: 100,000 | Expected relatively small hash table  |
| Actual groups: 5,000,000  | Significant underestimation           |
| Q-error: 50×              | Investigate distinct-value statistics |
| Batches: 129              | Multi-batch hash aggregation          |
| Disk Usage                | Temporary storage involved            |
| Memory Usage              | Reported peak hash-aggregation memory |

Notice that `Batches` is not necessarily the number of times the entire table was scanned.

It represents batching and partition-processing behavior.

## **7.7 SQL Server Hash Match Aggregate**

SQL Server uses `Hash Match` for several logical operations.

For aggregation:

```
Physical Operation: Hash Match
Logical Operation: Aggregate

Group By:
    orders.user_id

Defined Values:
    COUNT(*)
    SUM(total_amount)
```

Always inspect both properties.

```
Hash Match (Inner Join)
```

and:

```
Hash Match (Aggregate)
```

are different logical operations implemented using related hashing mechanisms.

## **7.8 MySQL aggregate processing**

MySQL may use internal temporary-table aggregation.

```
-> Table scan on <temporary>

    -> Aggregate using temporary table

        -> Table scan on orders
```

Do not automatically translate this into a PostgreSQL-style HashAggregate with identical memory or batching behavior.

The important questions are how the groups are maintained, how many are produced, and whether internal temporary storage is involved.

# **8. Stream Aggregate and GroupAggregate**

## **8.1 How ordered aggregation works**

If input records arrive ordered by the grouping key, the database can process one group at a time.

```
Input:

101, 101, 101, 102, 102, 103
```

Conceptual implementation:

```
current_key = Nonecurrent_sum = 0for row in ordered_rows:    if row.user_id != current_key:        if current_key is not None:            yield current_key, current_sum        current_key = row.user_id        current_sum = 0    current_sum += row.total_amountif current_key is not None:    yield current_key, current_sum
```

This simplified example assumes non-null grouping keys and amounts.

The engine does not need a large hash table for all five million users.

### **Ordered aggregation data flow**

For simple fixed-size aggregate states, ordered aggregation generally requires little group-state memory.

However, aggregates involving DISTINCT, ordered values or growing transition states can still require substantial memory or temporary work.

## **8.2 SQL Server Stream Aggregate**

Candidate index:

```
CREATE INDEX idx_orders_user_amount
ON dbo.orders (user_id)
INCLUDE (total_amount);
```

Query:

```
SELECT
    user_id,
    SUM(total_amount) AS total_revenue
FROM dbo.orders
GROUP BY user_id;
```

Possible plan:

```
Stream Aggregate
  Group By: user_id
  Defined Values: SUM(total_amount)

  -> Index Scan
       Object: idx_orders_user_amount
       Ordered: True
```

SQL Server may insert a Sort before Stream Aggregate if the necessary ordering is not already provided by its child.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **8.3 PostgreSQL GroupAggregate**

```
CREATE INDEX idx_orders_user_amount
ON orders (user_id)
INCLUDE (total_amount);
```

Possible plan:

```
GroupAggregate
  (actual rows=5000000 loops=1)

  Group Key: user_id

  -> Index Only Scan using idx_orders_user_amount
       on orders

       (actual rows=50000000 loops=1)

       Heap Fetches: 0
```

The index provides both grouping order and required data.

## **8.4 MySQL index-based grouping**

```
CREATE INDEX idx_orders_user_amount
ON orders (user_id, total_amount);
```

MySQL may exploit the index's ordering and coverage to process the groups without an additional general sort or large temporary-table operation.

An important specialized optimization is Loose Index Scan.

For example:

```
SELECT
    user_id,
    MAX(total_amount)
FROM orders
GROUP BY user_id;
```

With a suitable `(user_id, total_amount)` index, eligible MySQL queries can access selected keys for each group rather than examining every key entry.

Look for:

```
Using index for group-by
```

This optimization has specific eligibility rules. Do not assume that arbitrary `SUM()` or `COUNT(*)` queries can skip the other records in each group.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone+1



## **8.5 Hash Aggregate vs Stream Aggregate**

| Characteristic               | Hash Aggregate                         | Stream Aggregate                                                |
| ---------------------------- | -------------------------------------- | --------------------------------------------------------------- |
| Input must be ordered        | No                                     | Yes                                                             |
| Expected grouping CPU        | O(N), under normal hashing assumptions | O(N) for ordered input                                          |
| Memory for simple aggregates | Depends on group count                 | Usually small                                                   |
| First-group latency          | Generally waits for input processing   | Can emit completed groups early                                 |
| Large number of groups       | High memory pressure possible          | Attractive with ordered input                                   |
| Additional Sort required     | Not inherently                         | If ordering unavailable                                         |
| Spill risk                   | Hash partitioning                      | Often associated with preceding Sort or complex aggregate state |

The important comparison is not simply Hash Aggregate versus Stream Aggregate.

It is often:

```
Hash Aggregate
```

versus:

```
Sort + Stream Aggregate
```

versus:

```
Ordered index access + Stream Aggregate
```

The entire subtree must be considered.

# **9. Scalar Aggregate**

## **9.1 Aggregation without GROUP BY**

```
SELECT
    COUNT(*) AS total_orders,
    SUM(total_amount) AS total_revenue,
    AVG(total_amount) AS average_amount
FROM orders;
```

The query produces one aggregate result row.

Even when there are no qualifying input records, an ordinary scalar aggregate produces a row: COUNT returns zero, while SUM and AVG ordinarily return NULL.

A grouped aggregate can instead produce zero groups.

Possible PostgreSQL plan:

```
Aggregate
  (actual rows=1 loops=1)

  -> Seq Scan on orders
       (actual rows=50000000 loops=1)
```

Notice the cardinality reduction:

\\[ 50,000,000\rightarrow1 \\]

This does not prove the scan is inefficient.

The database may genuinely need all 50 million qualifying records to calculate the exact result.

## **9.2 COUNT(\*) vs COUNT(column)**

| Expression              | Meaning                                     |
| ----------------------- | ------------------------------------------- |
| COUNT(\*)               | Counts records                              |
| COUNT(order_id)         | Counts non-null order IDs                   |
| COUNT(shipped_at)       | Counts records with a non-null shipped date |
| COUNT(DISTINCT user_id) | Counts distinct non-null users              |

These operations are not universally interchangeable.

For SQL Server, use `COUNT_BIG(*)` when counts can exceed the signed 32-bit integer range.

## **9.3 Why exact COUNT(\*) can be expensive**

```
SELECT COUNT(*) FROM orders;
```

Some engineers assume that every database maintains an immediately accessible, exact table-row count.

For transactional engines, an exact count can depend on transaction visibility and other semantics.

The database may need to scan an appropriate table or index access path.

A catalog row estimate can be useful for monitoring, but it is not automatically an exact substitute for the query.

## **9.4 MIN/MAX optimization**

Consider:

```
SELECT MAX(total_amount)
FROM orders;
```

With a suitable B-tree index, the database may retrieve an extreme key rather than scanning all records.

In PostgreSQL, a suitable plan may contain an InitPlan with Limit and ordered index access rather than an ordinary full Aggregate.

Always investigate whether an aggregate genuinely needs the entire input.

# **10. Parallel and partial aggregation**

## **10.1 Why partial aggregation is powerful**

Suppose we calculate:

```
SELECT
    status,
    SUM(total_amount),
    COUNT(*)
FROM orders
GROUP BY status;
```

A naive parallel strategy might scan records on four workers and send all 50 million records to one aggregation operator.

A better strategy may allow each worker to aggregate locally before combining the partial results.

### **Parallel partial aggregation**

Instead of moving 50 million records to the final stage, the workers can potentially move only a handful of aggregate states.

This can dramatically reduce inter-worker data transfer and final-stage processing.

## **10.2 Combining aggregate states correctly**

| Aggregate             | Worker state                               | Final combination                       |
| --------------------- | ------------------------------------------ | --------------------------------------- |
| COUNT                 | Partial count                              | SUM of counts                           |
| SUM                   | Partial sum                                | SUM of sums                             |
| MIN                   | Partial minimum                            | MIN of minima                           |
| MAX                   | Partial maximum                            | MAX of maxima                           |
| AVG                   | Partial sum and count                      | Total sum / total count                 |
| Exact COUNT(DISTINCT) | Distinct-state or equivalent deduplication | Cannot simply add local distinct counts |

### **The average-of-averages trap**

Worker A:

```
100 orders
Average = 10
```

Worker B:

```
900 orders
Average = 100
```

Incorrect:

\\[ (10+100)\div2=55 \\]

Correct weighted result:

\\[ \frac{100(10)+900(100)}{1000}=91 \\]

The engine must combine the appropriate transition states, not blindly average the partial averages.

## **10.3 PostgreSQL parallel plan**

```
Finalize GroupAggregate
  Group Key: status

  -> Gather Merge
       Workers Planned: 4
       Workers Launched: 4

       -> Sort
            Sort Key: status

            -> Partial HashAggregate
                 Group Key: status

                 -> Parallel Seq Scan on orders
```

This plan contains a Sort, but the Sort may process only a few partial groups per participant.

The operator name alone does not tell you whether it is expensive.

PostgreSQL supports eligible aggregates through partial and final processing stages. Ordinary parallel aggregation has restrictions when aggregate calls include DISTINCT or aggregate-specific ORDER BY.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



## **10.4 SQL Server partial aggregation**

A possible parallel plan:

```
Stream Aggregate / Hash Match
  Global aggregation
          |
Parallelism (Gather Streams)
          |
Hash Match
  Partial aggregation
          |
Parallel Scan
```

SQL Server can also use repartitioning by grouping key.

Investigate:

- Partial versus global group counts.
- Actual worker row distribution.
- Exchange operators.
- Memory grants.
- Spills per worker, where exposed.
- Total CPU compared with wall-clock time.

Standard MySQL InnoDB does not generally expose arbitrary parallel aggregate execution trees equivalent to those of SQL Server and PostgreSQL.

# **11. DISTINCT and duplicate elimination**

## **11.1 What DISTINCT actually does**

```
SELECT DISTINCT user_id
FROM orders;
```

Input:

```
101, 102, 101, 103, 102, 101
```

Output:

```
101, 102, 103
```

There are several possible implementations.

**Sort + Unique**

Sort all candidate values

Remove adjacent duplicates

**Hash-based DISTINCT**

Insert keys into a hash set

Retain one entry per distinct key

**Ordered index access**

Read already ordered keys

Skip or eliminate repeated keys

## **11.2 PostgreSQL DISTINCT plans**

Sort-based:

```
Unique
  (actual rows=5000000 loops=1)

  -> Sort
       Sort Key: user_id
       Sort Method: external merge
       Disk: 850000kB

       -> Seq Scan on orders
            (actual rows=50000000 loops=1)
```

Hash-based:

```
HashAggregate
  Group Key: user_id

  -> Seq Scan on orders
       (actual rows=50000000 loops=1)
```

Ordered-index strategy:

```
Unique
  -> Index Only Scan using idx_orders_user_id
       on orders
```

An ordinary ordered DISTINCT plan may still traverse the relevant index entries rather than jump directly between distinct keys.

## **11.3 SQL Server DISTINCT plans**

Possible physical operators:

```
Sort (Distinct Sort)
```

or:

```
Hash Match (Aggregate)
```

or:

```
Stream Aggregate
    |
Ordered Index Scan
```

SQL Server might also eliminate an unnecessary DISTINCT if it can establish that the input is already unique.

## **11.4 DISTINCT across multiple columns**

These two queries have very different group cardinalities:

```
SELECT DISTINCT user_id
FROM orders;
```

```
SELECT DISTINCT
    user_id,
    status,
    created_at,
    total_amount
FROM orders;
```

The second query deduplicates complete four-column combinations.

It may produce far more distinct values and requires wider deduplication keys.

Therefore, `SELECT DISTINCT *` can be particularly expensive when applied to large joined intermediate results.

## **11.5 DISTINCT as a symptom of incorrect joins**

Consider:

```
SELECT DISTINCT
    u.user_id,
    u.email
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE o.status = 'completed';
```

If the business requirement is simply to retrieve users with at least one completed order, write:

```
SELECT
    u.user_id,
    u.email
FROM users u
WHERE EXISTS (
    SELECT 1
    FROM orders o
    WHERE o.user_id = u.user_id
      AND o.status = 'completed'
);
```

Illustrative logical work. An optimiser may already transform either SQL form into an efficient equivalent strategy.

Do not remove DISTINCT indiscriminately.

First determine whether duplicates are genuinely required, accidentally introduced, or logically irrelevant to the business requirement.

# **12. COUNT(DISTINCT) at scale**

This is one of the most important aggregate performance topics for analytical workloads.

## **12.1 Why COUNT(DISTINCT) is expensive**

Ordinary COUNT requires a simple counter.

```
SELECT COUNT(*) FROM orders;
```

Exact distinct counting requires additional information.

```
SELECT COUNT(DISTINCT user_id)
FROM orders;
```

The database must ensure that repeated user IDs are counted only once.

| Operation                    | Conceptual retained state                         |
| ---------------------------- | ------------------------------------------------- |
| COUNT(\*)                    | Counter                                           |
| COUNT(DISTINCT user_id)      | Distinct keys or equivalent ordered deduplication |
| COUNT(DISTINCT product_id)   | Distinct product identifiers                      |
| Multiple distinct aggregates | Potentially multiple deduplication strategies     |

For a single category with millions of distinct buyers, exact distinct processing can consume substantial workspace.

## **12.2 Multiple DISTINCT aggregates**

Return to our existing anchor query:

```
COUNT(DISTINCT o.user_id)     AS unique_buyers,
COUNT(DISTINCT oi.product_id) AS products_sold
```

These are two different distinct dimensions.

Even when grouped by the same category, sorting by:

```
category_id, user_id
```

does not necessarily establish the ordering required for:

```
category_id, product_id
```

The engine may need different sorting, hashing or aggregation work for each distinct calculation.

Some internal aggregate sorting may not appear as a separate visible Sort node.

This is especially important when a PostgreSQL GroupAggregate has substantial temporary I/O that cannot be explained solely by its visible child Sort.

## **12.3 Result-preserving pre-deduplication**

Original:

```
SELECT
    p.category_id,
    COUNT(DISTINCT o.user_id) AS unique_buyers
FROM orders o
JOIN order_items oi
    ON oi.order_id = o.order_id
JOIN products p
    ON p.product_id = oi.product_id
WHERE o.status = 'completed'
GROUP BY p.category_id;
```

Alternative:

```
WITH distinct_buyers AS (
    SELECT DISTINCT
        p.category_id,
        o.user_id
    FROM orders o
    JOIN order_items oi
        ON oi.order_id = o.order_id
    JOIN products p
        ON p.product_id = oi.product_id
    WHERE o.status = 'completed'
      AND o.user_id IS NOT NULL
)
SELECT
    category_id,
    COUNT(*) AS unique_buyers
FROM distinct_buyers
GROUP BY category_id;
```

The explicit null filter is important because COUNT(DISTINCT) ignores NULL values.

This rewrite assumes the relevant groups contain non-null buyers, as would normally be established by the schema. If nullable buyers can produce a group consisting entirely of NULLs, additional logic is needed to preserve that group's zero count.

The rewrite makes the deduplication grain explicit, but does not guarantee faster execution. The optimiser might already perform an equivalent operation.

## **12.4 Approximate distinct counting**

For some dashboards, an approximate number may be acceptable.

SQL Server supports:

```
SELECT
    APPROX_COUNT_DISTINCT(user_id)
        AS estimated_unique_buyers
FROM dbo.orders;
```

This uses a memory-efficient approximate distinct-counting approach and can be valuable for large datasets where exact counting is unnecessary.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



A conceptual comparison:

| Property                         | Exact distinct count                 | Approximate distinct count          |
| -------------------------------- | ------------------------------------ | ----------------------------------- |
| Exact result required            | Yes                                  | No                                  |
| Memory growth with distinct keys | Potentially significant              | Usually much smaller                |
| Large dashboards                 | Can be expensive                     | Attractive when error is acceptable |
| Financial reconciliation         | Exact calculation typically required | Usually inappropriate               |
| User-facing analytics            | Depends on accuracy requirement      | Often acceptable                    |

PostgreSQL can use suitable extensions for probabilistic distinct-counting algorithms. Standard PostgreSQL and MySQL 8.4 should not be assumed to expose SQL Server's exact function interface.

An approximation is a business-semantics decision, not merely a transparent query optimization.

## **12.5 Why local DISTINCT counts cannot simply be added**

Suppose:

```
Worker 1 buyers: 101, 102, 103
Worker 2 buyers: 102, 103, 104
```

Local distinct counts:

```
Worker 1 = 3
Worker 2 = 3
```

Global distinct count:

```
101, 102, 103, 104 = 4
```

Adding the counts gives six, which is incorrect.

This is why distinct aggregation can require additional repartitioning, deduplication or specialized mergeable state representations.

# **13. Window function operators — deep dive**

Window functions are fundamental to reporting, banking transaction analysis, running balances, ranking, event history and analytical workloads.

## **13.1 GROUP BY vs window functions**

Consider:

```
SELECT
    user_id,
    SUM(total_amount) AS total_revenue
FROM orders
GROUP BY user_id;
```

This produces one record per user.

Now compare:

```
SELECT
    order_id,
    user_id,
    total_amount,
    SUM(total_amount) OVER (
        PARTITION BY user_id
    ) AS user_total_revenue
FROM orders;
```

This produces one record per original order while adding the user-level aggregate.

**GROUP BY**

Three input records become one group.

**Window aggregate**

Three input records remain three records.

This distinction has major performance implications.

Window functions preserve cardinality, so subsequent sorting, filtering and result delivery may still process millions of records.

## **13.2 Anatomy of a window definition**

```
SUM(total_amount) OVER (
    PARTITION BY user_id
    ORDER BY created_at, order_id
    ROWS BETWEEN UNBOUNDED PRECEDING
             AND CURRENT ROW
)
```

| Component           | Purpose                                                |
| ------------------- | ------------------------------------------------------ |
| PARTITION BY        | Defines independent groups for window evaluation       |
| ORDER BY            | Establishes sequence within each partition             |
| ROWS / RANGE        | Defines how frame boundaries are interpreted           |
| UNBOUNDED PRECEDING | Begins at the partition's start                        |
| CURRENT ROW         | Ends at the current record or applicable peer boundary |

The window ORDER BY determines the calculation sequence. It does not guarantee final output ordering without an appropriate outer `ORDER BY`.

## **13.3 Internal physical processing**

A window query commonly requires a data stream ordered by:

```
PARTITION BY columns
        +
ORDER BY columns
```

Example:

```
SELECT
    order_id,
    user_id,
    created_at,
    total_amount,
    ROW_NUMBER() OVER (
        PARTITION BY user_id
        ORDER BY created_at DESC, order_id DESC
    ) AS rn
FROM orders;
```

Conceptual execution:

```
Scan orders
     |
Sort by user_id, created_at DESC, order_id DESC
     |
Identify partition boundaries
     |
Evaluate window function
     |
Return records
```

The Sort may dominate execution cost even when calculating `ROW_NUMBER()` itself is inexpensive.

## **13.4 Cross-database window operators**

| SQL Server       | PostgreSQL                          | MySQL                       |
| ---------------- | ----------------------------------- | --------------------------- |
| Sort             | Sort / Incremental Sort             | Sort                        |
| Segment          | Partition handling within WindowAgg | Window partition processing |
| Sequence Project | WindowAgg                           | Window aggregate iterator   |
| Window Spool     | Internal partition buffering        | Window buffering            |
| Window Aggregate | WindowAgg                           | Window aggregate            |

These are related mechanisms, not exact operator equivalents. SQL Server can choose different combinations depending on window semantics and execution mode.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



# **14. Window ranking, frames and buffering**

## **14.1 ROW_NUMBER, RANK and DENSE_RANK**

Consider orders sorted by descending amount.

| order_id | total_amount | ROW_NUMBER | RANK | DENSE_RANK |
| -------- | ------------ | ---------- | ---- | ---------- |
| 1001     | 900          | 1          | 1    | 1          |
| 1002     | 800          | 2          | 2    | 2          |
| 1003     | 800          | 3          | 2    | 2          |
| 1004     | 500          | 4          | 4    | 3          |
| 1005     | 400          | 5          | 5    | 4          |

`ROW_NUMBER()` assigns a unique sequential number.

`RANK()` gives equal ordering values the same rank and leaves gaps.

`DENSE_RANK()` gives equal ordering values the same rank without gaps.

For ROW_NUMBER, the ordering of tied amounts is nondeterministic unless an additional tie-breaking key is provided.

## **14.2 Running totals**

```
SELECT
    user_id,
    order_id,
    created_at,
    total_amount,
    SUM(total_amount) OVER (
        PARTITION BY user_id
        ORDER BY created_at, order_id
        ROWS BETWEEN UNBOUNDED PRECEDING
                 AND CURRENT ROW
    ) AS running_total
FROM orders;
```

For a simple SUM over an expanding frame, a conceptual engine can maintain a running transition state.

```
running_total = 0for row in ordered_partition:    running_total += row.total_amount    yield row, running_total
```

The calculation itself can be streaming once the required ordering is established.

But actual window operators may still buffer records depending on implementation, other window functions and frame requirements.

## **14.3 Interactive window-frame visualization**

### **Explore how window frames select records**

Running totalMoving frameWhole partition

Current row position

**4 / 7**

ROWS BETWEEN 2 PRECEDING AND CURRENT ROW

Frame rows

# **3**

SUM

# **650**

AVG

# **216.67**

Observe how the frame changes as you move the current record.

A whole-partition frame may require knowledge of future records before producing the current result, while a simple running aggregate can conceptually be updated using preceding records and the current record.

## **14.4 ROWS vs RANGE**

Consider:

| order_id | created_at | amount |
| -------- | ---------- | ------ |
| 1001     | November 1 | 100    |
| 1002     | November 1 | 200    |
| 1003     | November 2 | 300    |
| 1004     | November 3 | 400    |

Using:

```
SUM(total_amount) OVER (
    ORDER BY created_at
    ROWS BETWEEN UNBOUNDED PRECEDING
             AND CURRENT ROW
)
```

One possible result, assuming the displayed peer order:

| order_id | Running total |
| -------- | ------------- |
| 1001     | 100           |
| 1002     | 300           |
| 1003     | 600           |
| 1004     | 1,000         |

Using:

```
SUM(total_amount) OVER (
    ORDER BY created_at
    RANGE BETWEEN UNBOUNDED PRECEDING
              AND CURRENT ROW
)
```

Results:

| order_id | Running total |
| -------- | ------------- |
| 1001     | 300           |
| 1002     | 300           |
| 1003     | 600           |
| 1004     | 1,000         |

RANGE includes peer records according to the applicable ordering semantics.

For deterministic transaction-by-transaction running balances, explicitly specify the desired ROWS frame and a unique ordering sequence.

This is not just a performance concern. It can change calculated financial values.

## **14.5 LAG and LEAD**

```
SELECT
    user_id,
    order_id,
    created_at,
    total_amount,
    LAG(total_amount) OVER (
        PARTITION BY user_id
        ORDER BY created_at, order_id
    ) AS previous_order_amount
FROM orders;
```

Conceptually:

```
Current row 1 → no previous row
Current row 2 → reference row 1
Current row 3 → reference row 2
```

LEAD requires access to a subsequent record.

Large offsets, multiple offsets and particular window definitions can increase buffering requirements.

Do not assume every window function executes with constant memory merely because the function appears simple.

## **14.6 LAST_VALUE — the default frame trap**

```
LAST_VALUE(total_amount) OVER (
    PARTITION BY user_id
    ORDER BY created_at, order_id
)
```

This may return the last value within the current default frame rather than the final value of the entire partition.

If the requirement is the final order amount for each user:

```
LAST_VALUE(total_amount) OVER (
    PARTITION BY user_id
    ORDER BY created_at, order_id
    ROWS BETWEEN UNBOUNDED PRECEDING
             AND UNBOUNDED FOLLOWING
)
```

That frame can require access to future records.

PostgreSQL's window-function documentation specifically highlights the effect of default frames on functions such as `LAST_VALUE`.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **14.7 Multiple windows and repeated sorting**

Consider:

```
SELECT
    order_id,
    user_id,
    total_amount,

    ROW_NUMBER() OVER (
        PARTITION BY user_id
        ORDER BY created_at DESC, order_id DESC
    ) AS latest_order_rank,

    RANK() OVER (
        PARTITION BY user_id
        ORDER BY total_amount DESC
    ) AS amount_rank

FROM orders;
```

The two windows require different orderings.

Possible plan:

```
WindowAgg: amount ranking
    |
Sort: user_id, total_amount DESC
    |
WindowAgg: latest order ranking
    |
Sort: user_id, created_at DESC, order_id DESC
    |
Scan orders
```

The same 50 million records might be sorted multiple times.

When multiple window definitions have compatible ordering requirements, the optimiser may be able to share ordering work.

When they are incompatible, separate sorts may be necessary.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



# **15. Top-N per group — a critical real-world pattern**

A common requirement is:

> Retrieve the three most recent completed orders for each user.

## **15.1 Window-function approach**

```
WITH ranked_orders AS (
    SELECT
        order_id,
        user_id,
        total_amount,
        created_at,

        ROW_NUMBER() OVER (
            PARTITION BY user_id
            ORDER BY created_at DESC,
                     order_id DESC
        ) AS rn

    FROM orders
    WHERE status = 'completed'
)
SELECT
    order_id,
    user_id,
    total_amount,
    created_at
FROM ranked_orders
WHERE rn <= 3;
```

Possible PostgreSQL plan:

```
WindowAgg
  Run Condition:
    (row_number() OVER (?) <= 3)

  -> Sort
       Sort Key:
         user_id, created_at DESC, order_id DESC

       Sort Method: external merge

       -> Seq Scan on orders
            Filter: (status = 'completed')
```

The WindowAgg may avoid unnecessary window-result processing using its run condition.

However, that does not prove that the child scan and sort avoided reading all qualifying orders.

## **15.2 Index design for window ordering**

Candidate SQL Server index:

```
CREATE INDEX idx_orders_window
ON dbo.orders (
    status,
    user_id,
    created_at DESC,
    order_id DESC
)
INCLUDE (total_amount);
```

PostgreSQL:

```
CREATE INDEX idx_orders_window
ON orders (
    status,
    user_id,
    created_at DESC,
    order_id DESC
)
INCLUDE (total_amount);
```

MySQL:

```
CREATE INDEX idx_orders_window
ON orders (
    status,
    user_id,
    created_at DESC,
    order_id DESC,
    total_amount
);
```

The equality condition on `status` allows the remaining keys to provide the required partition and ordering sequence when the optimiser chooses an appropriate ordered access path.

PostgreSQL and SQL Server may eliminate the explicit Sort in suitable plans.

MySQL can still choose additional window sorting depending on its execution strategy. Verify rather than assume elimination.

## **15.3 Alternative strategy — seek three records per user**

For a small set of selected users, repeated targeted access can outperform globally ranking all qualifying orders.

### **SQL Server CROSS APPLY**

```
SELECT
    u.user_id,
    o.order_id,
    o.total_amount,
    o.created_at
FROM dbo.users u
CROSS APPLY (
    SELECT TOP (3)
        o.order_id,
        o.total_amount,
        o.created_at
    FROM dbo.orders o
    WHERE o.user_id = u.user_id
      AND o.status = 'completed'
    ORDER BY
        o.created_at DESC,
        o.order_id DESC
) o
WHERE u.country_code = 'SG'
  AND u.tier = 'premium';
```

### **PostgreSQL LATERAL**

```
SELECT
    u.user_id,
    o.order_id,
    o.total_amount,
    o.created_at
FROM users u
CROSS JOIN LATERAL (
    SELECT
        o.order_id,
        o.total_amount,
        o.created_at
    FROM orders o
    WHERE o.user_id = u.user_id
      AND o.status = 'completed'
    ORDER BY
        o.created_at DESC,
        o.order_id DESC
    LIMIT 3
) o
WHERE u.country_code = 'SG'
  AND u.tier = 'premium';
```

MySQL 8.4 also supports eligible lateral derived-table expressions.

A suitable inner index:

```
-- PostgreSQL / SQL Server
CREATE INDEX idx_orders_latest_user
ON orders (
    user_id,
    status,
    created_at DESC,
    order_id DESC
)
INCLUDE (total_amount);
```

For MySQL, replace INCLUDE with `total_amount` as an additional key column.

### **Global ranking versus targeted per-user access**

**Window ranking**

Read qualifying orders

Sort all partitions

Calculate ROW_NUMBER

Keep first 3 per user

**Lateral / APPLY**

Read selected users

Seek each user's orders

Retrieve first 3

Stop inner access

Suppose 1,000 users qualify and each has 10,000 completed orders.

| Metric                      | Rank all selected users' orders | Indexed per-user Top-3                  |
| --------------------------- | ------------------------------- | --------------------------------------- |
| Candidate orders            | 10 million                      | Approximately 3,000 matching entries    |
| Index navigation executions | Plan-dependent                  | 1,000                                   |
| Final rows                  | 3,000                           | 3,000                                   |
| Large global sort           | Potentially                     | Usually unnecessary with matching index |

The comparison assumes both approaches apply the same user restrictions and use the same deterministic ranking semantics.

For millions of users, the repeated access strategy can become expensive. The best plan depends on the selectivity of the outer input, the number of inner matches and the available indexes.

This connects directly to our Nested Loop discussion in Lesson 04.

# **16. Memory management across database engines**

Sort, Hash Aggregate, Hash Join and certain window operations compete for execution resources.

The most dangerous mistake is treating memory as unlimited.

## **16.1 SQL Server memory grants**

SQL Server commonly allocates query workspace through a memory grant.

```
Cardinality estimation
        |
Estimated row width
        |
Operator memory requirements
        |
Query memory grant request
        |
Execution
```

Underestimation can contribute to spills.

Overestimation can cause a query to reserve excessive memory and reduce concurrency.

**Under-grant**

Required: 500 MB

Grant: 100 MB

Potential spill and additional temporary I/O.

**Over-grant**

Granted: 500 MB

Used: 100 MB

Potentially unnecessary reservation of workspace.

Inspect active grants:

```
SELECT
    session_id,
    request_id,
    requested_memory_kb,
    granted_memory_kb,
    required_memory_kb,
    used_memory_kb,
    max_used_memory_kb,
    wait_time_ms
FROM sys.dm_exec_query_memory_grants
ORDER BY requested_memory_kb DESC;
```

Memory grant feedback can adjust eligible future executions, depending on the SQL Server version and compatibility configuration.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **16.2 PostgreSQL work_mem**

```
SHOW work_mem;
SHOW hash_mem_multiplier;
```

`work_mem` is not simply a per-query memory limit.

A query can contain multiple memory-consuming operations, and parallel participants can introduce additional allocations.

Hash-based operations have an effective memory allowance influenced by `hash_mem_multiplier`.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



Consider an illustrative concurrent workload:

```
20 sessions
Each session has 3 simultaneously active sorts
Each sort uses approximately 64 MiB
```

Potential modeled usage:

\\[ 20\times3\times64=3,840\text{ MiB} \\]

Approximately 3.75 GiB, excluding other database memory and process overhead.

With parallel execution, potential memory consumption may be higher.

## **16.3 MySQL sorting and temporary-table memory**

Relevant configuration:

```
SELECT
    @@SESSION.sort_buffer_size,
    @@SESSION.tmp_table_size,
    @@SESSION.max_heap_table_size,
    @@GLOBAL.temptable_max_ram,
    @@GLOBAL.temptable_max_mmap;
```

| Setting             | General purpose                                                |
| ------------------- | -------------------------------------------------------------- |
| sort_buffer_size    | Sorting workspace for applicable sessions                      |
| tmp_table_size      | Limit affecting individual internal temporary tables           |
| max_heap_table_size | MEMORY-engine limits, including relevant temporary-table cases |
| temptable_max_ram   | Shared TempTable-engine RAM threshold                          |
| temptable_max_mmap  | TempTable memory-mapped storage allowance                      |

These settings control different memory structures.

Increasing `sort_buffer_size` does not necessarily solve a large internal aggregation temporary table.

Increasing `tmp_table_size` does not necessarily eliminate filesort merge passes.

MySQL 8.4 can transition internal temporary-table storage through applicable TempTable and InnoDB mechanisms depending on the configuration and resource requirements.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone+1



## **16.4 Interactive concurrency memory model**

### **Concurrent workspace pressure simulator**

Concurrent queries

**20**



Active memory operations per query

**3**



Independent allocating participants

**1**



Memory per operation

**64 MiB**



Hypothetical workspace budget

**8 GiB**



Modeled concurrent memory

# **3.75 GiB**

Budget consumption

# **47%**

This is a hypothetical simultaneous-allocation model, particularly useful for understanding per-operation memory settings. It is not the memory-grant algorithm of SQL Server or a prediction of actual PostgreSQL/MySQL process memory.

The objective is to understand why optimizing one query by allocating more memory may harm overall system throughput.

# **17. Complete SQL Server investigation**

## **17.1 Target query**

Find the total revenue and number of orders per user, ranked by revenue.

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
SET STATISTICS XML ON;

SELECT
    user_id,
    COUNT_BIG(*) AS total_orders,
    SUM(total_amount) AS total_revenue
FROM dbo.orders
WHERE status = 'completed'
GROUP BY user_id
ORDER BY total_revenue DESC;

SET STATISTICS XML OFF;
SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

Assume 35 million completed orders and four million distinct qualifying users.

## **17.2 Before optimization**

```
Sort
  Order By: SUM(total_amount) DESC

  Estimated Rows: 100000
  Actual Rows: 4000000

  Warning: Spill to tempdb

  -> Hash Match (Aggregate)

       Estimated Groups: 100000
       Actual Groups: 4000000

       Warning: Hash spill

       -> Clustered Index Scan

            Actual Number of Rows Read: 50000000
            Actual Number of Rows: 35000000

            Predicate:
              status = 'completed'
```

Illustrative runtime statistics:

```
orders logical reads:     1,111,112
CPU time:                 18,500 ms
Elapsed time:             36,000 ms
Granted memory:           64 MiB
Spills:                   Hash and Sort
```

## **17.3 Root-cause diagnosis**

Group cardinality error:

\\[ 4,000,000\div100,000=40\times \\]

The optimiser substantially underestimated the number of aggregate groups.

Possible consequences:

- Insufficient hash-aggregation workspace.
- Insufficient final-sort workspace.
- Additional tempdb activity.
- Longer first-row latency.

The scan reads many records, but most qualify.

A targeted seek alone may not substantially improve the access volume because the query requires 70% of the orders.

## **17.4 Candidate index**

```
CREATE INDEX idx_orders_status_user
ON dbo.orders (status, user_id)
INCLUDE (total_amount);
```

This can provide:

```
status = completed
        |
Records ordered by user_id
        |
Stream Aggregate
```

## **17.5 Possible improved plan**

```
Sort
  Order By: SUM(total_amount) DESC

  -> Stream Aggregate
       Group By: user_id

       -> Index Seek
            Index: idx_orders_status_user

            Seek Predicate:
              status = 'completed'

            Ordered: True
```

The Hash Aggregate may be eliminated.

The final Sort still exists because the query orders by computed total revenue, not by `user_id`.

A base-table index on `total_amount` cannot generally provide ordering by the sum of all amounts for each user.

## **17.6 If the requirement is only the top 100 users**

SQL Server:

```
SELECT TOP (100)
    user_id,
    COUNT_BIG(*) AS total_orders,
    SUM(total_amount) AS total_revenue
FROM dbo.orders
WHERE status = 'completed'
GROUP BY user_id
ORDER BY total_revenue DESC, user_id;
```

A bounded final Sort may retain only the best 100 aggregate groups.

However, the engine still ordinarily needs to calculate all four million group totals before determining the top 100.

| Metric                      | Original full report | Indexed full report | Top-100 report         |
| --------------------------- | -------------------- | ------------------- | ---------------------- |
| Qualifying orders processed | 35M                  | 35M                 | 35M                    |
| Aggregate groups calculated | 4M                   | 4M                  | 4M                     |
| Final rows                  | 4M                   | 4M                  | 100                    |
| Aggregate strategy          | Hash                 | Stream              | Stream                 |
| Final sorting               | Full                 | Full                | Potential bounded sort |
| Illustrative elapsed time   | 36 s                 | 14 s                | 7 s                    |

The first two columns represent potentially equivalent query semantics.

The Top-100 report deliberately changes the requested result size and is a separate business-level optimization.

# **18. Complete PostgreSQL investigation**

## **18.1 Capture the actual plan**

```
EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS
)
SELECT
    user_id,
    COUNT(*) AS total_orders,
    SUM(total_amount) AS total_revenue
FROM orders
WHERE status = 'completed'
GROUP BY user_id
ORDER BY total_revenue DESC;
```

## **18.2 Before optimization**

Illustrative plan:

```
Sort
  (rows=100000 width=48)
  (actual time=33000..36000
   rows=4000000 loops=1)

  Sort Key: (sum(total_amount)) DESC
  Sort Method: external merge
  Disk: 320000kB

  Buffers:
    shared hit=711112
    read=400000
    temp read=420000
    written=450000

  -> HashAggregate
       (rows=100000)
       (actual time=15000..30000
        rows=4000000 loops=1)

       Group Key: user_id

       Planned Partitions: 16
       Batches: 129
       Memory Usage: 32800kB
       Disk Usage: 1840000kB

       Buffers:
         shared hit=711112
         read=400000
         temp read=340000
         written=370000

       -> Seq Scan on orders
            (actual time=0.050..10000
             rows=35000000 loops=1)

            Filter: (status = 'completed')
            Rows Removed by Filter: 15000000

Execution Time: 36500 ms
```

## **18.3 Calculate exclusive temporary activity**

The root Sort reports:

```
temp read:    420,000
temp written: 450,000
```

The child Aggregate reports:

```
temp read:    340,000
temp written: 370,000
```

Because the root counters include descendant activity, approximate Sort-local temporary accesses in this simple serial plan are:

```
Sort-local reads:
420,000 - 340,000 = 80,000

Sort-local writes:
450,000 - 370,000 = 80,000
```

Sort-local temporary block volume:

\\[ 160,000\times8192 =1,310,720,000\text{ bytes} \\]

Approximately 1.31 GB.

HashAggregate subtree temporary block volume:

\\[ 710,000\times8192 =5,816,320,000\text{ bytes} \\]

Approximately 5.82 GB.

This identifies HashAggregate as the larger temporary-I/O contributor in the constructed example.

## **18.4 Improve the aggregate strategy**

```
CREATE INDEX idx_orders_status_user
ON orders (status, user_id)
INCLUDE (total_amount);
```

Refresh relevant statistics:

```
ANALYZE orders;
```

Investigate distinct-value information:

```
SELECT
    attname,
    n_distinct,
    most_common_vals,
    most_common_freqs
FROM pg_stats
WHERE tablename = 'orders'
  AND attname IN ('status', 'user_id');
```

Possible improved plan:

```
Sort
  (actual rows=4000000 loops=1)

  Sort Key: (sum(total_amount)) DESC
  Sort Method: external merge

  -> GroupAggregate
       Group Key: user_id

       -> Index Only Scan
            using idx_orders_status_user

            Index Cond:
              (status = 'completed')

            Heap Fetches: 0
```

The hash spill is gone, but the final Sort still needs attention.

## **18.5 Test session-local memory**

```
BEGIN;

SET LOCAL work_mem = '128MB';

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    user_id,
    COUNT(*) AS total_orders,
    SUM(total_amount) AS total_revenue
FROM orders
WHERE status = 'completed'
GROUP BY user_id
ORDER BY total_revenue DESC;

ROLLBACK;
```

Compare memory usage, sorting method, hash batches, temporary blocks and execution time.

Do not assume 128 MB is sufficient to sort four million wide aggregate results.

The actual retained record format matters.

# **19. Complete MySQL investigation**

## **19.1 Traditional EXPLAIN**

```
EXPLAIN
SELECT
    user_id,
    COUNT(*) AS total_orders,
    SUM(total_amount) AS total_revenue
FROM orders
WHERE status = 'completed'
GROUP BY user_id
ORDER BY total_revenue DESC;
```

Possible output:

| table  | type | rows       | Extra                                        |
| ------ | ---- | ---------- | -------------------------------------------- |
| orders | ALL  | 50,000,000 | Using where; Using temporary; Using filesort |

These fields suggest three distinct operations:

```
Using where
    → Filter orders

Using temporary
    → Maintain or materialize an intermediate result

Using filesort
    → Establish required ordering
```

Neither `Using temporary` nor `Using filesort` alone proves that disk-backed storage was used.

## **19.2 EXPLAIN ANALYZE**

```
EXPLAIN ANALYZE
SELECT
    user_id,
    COUNT(*) AS total_orders,
    SUM(total_amount) AS total_revenue
FROM orders
WHERE status = 'completed'
GROUP BY user_id
ORDER BY total_revenue DESC;
```

Illustrative tree:

```
-> Sort: total_revenue DESC
   (actual time=34000..36000
    rows=4000000 loops=1)

    -> Table scan on <temporary>
       (actual time=31000..32000
        rows=4000000 loops=1)

        -> Aggregate using temporary table
           (actual time=31000..31000
            rows=4000000 loops=1)

            -> Filter: (status = 'completed')
               (actual rows=35000000 loops=1)

                -> Table scan on orders
                   (actual rows=50000000 loops=1)
```

Identify:

- The 50-million-record table scan.
- The 35-million-record filtered input.
- The four-million-group intermediate result.
- The final Sort.

## **19.3 Collect supplemental profiling evidence**

```
SHOW SESSION STATUS
WHERE Variable_name IN (
    'Created_tmp_tables',
    'Created_tmp_disk_tables',
    'Sort_merge_passes',
    'Sort_rows',
    'Sort_scan',
    'Sort_range'
);
```

Run the query and repeat the measurement in the same session.

For workload-level profiling:

```
SELECT
    DIGEST_TEXT,
    COUNT_STAR,

    SUM_TIMER_WAIT / 1000000000000
        AS total_seconds,

    SUM_CREATED_TMP_TABLES,
    SUM_CREATED_TMP_DISK_TABLES,
    SUM_SORT_ROWS,
    SUM_SORT_MERGE_PASSES,
    SUM_ROWS_EXAMINED

FROM performance_schema
    .events_statements_summary_by_digest

WHERE DIGEST_TEXT IS NOT NULL
ORDER BY SUM_TIMER_WAIT DESC
LIMIT 20;
```

The statement-digest counters are cumulative workload statistics, not measurements of one specific Sort operator.

Also note that MySQL's disk-temporary-table counter does not account for every possible kind of temporary backing storage or sort file.

## **19.4 Candidate index**

```
CREATE INDEX idx_orders_status_user
ON orders (
    status,
    user_id,
    total_amount
);
```

Potential improved plan:

```
-> Sort: total_revenue DESC

    -> Group aggregate:
         count(*),
         sum(total_amount)

        -> Covering index lookup on orders
           using idx_orders_status_user

           (status='completed')
```

The ordered grouping strategy may eliminate a large aggregation temporary table, while the final ordering operation remains necessary.

Verify the actual execution plan and temporary-storage counters.

# **20. Cross-database operator translation**

| Operation             | SQL Server                               | PostgreSQL                 | MySQL                                     |
| --------------------- | ---------------------------------------- | -------------------------- | ----------------------------------------- |
| Full Sort             | Sort                                     | Sort                       | Sort / filesort                           |
| Bounded Sort          | Top N Sort                               | top-N heapsort             | Priority-queue filesort, when eligible    |
| Prefix-based sorting  | No direct general equivalent             | Incremental Sort           | No direct equivalent                      |
| Hash aggregation      | Hash Match (Aggregate)                   | HashAggregate              | Different aggregation mechanisms          |
| Ordered grouping      | Stream Aggregate                         | GroupAggregate             | Group aggregate / index-based grouping    |
| Scalar aggregation    | Stream Aggregate or other implementation | Aggregate                  | Aggregate                                 |
| Duplicate elimination | Distinct Sort / Aggregate                | Unique / HashAggregate     | DISTINCT processing                       |
| Window evaluation     | Sequence Project / Window Aggregate      | WindowAgg                  | Window aggregate                          |
| Window buffering      | Window Spool and related operators       | Internal buffering         | Window buffering / temporary storage      |
| Partial aggregation   | Local/global aggregate strategies        | Partial/Finalize Aggregate | No general equivalent parallel plan model |
| Spill destination     | tempdb                                   | Temporary files            | Applicable sort/temp-table storage        |

These differences are why a database engineer should understand operator behavior before memorizing engine-specific names.

# **21. Full six-table anchor-query investigation**

We now return to our original query.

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

For SQL Server, use the previously discussed TOP, DATEADD and BIT syntax. If ratings are integer values in SQL Server, explicitly choose an appropriate decimal type for AVG when fractional results are required.

## **21.1 The physical processing pipeline**

Conceptual processing stages. DISTINCT and HAVING processing may be embedded within aggregate operators rather than appearing as separate nodes.

The final Top-N Sort is not likely to be the principal bottleneck because only 600 categories need ranking.

The expensive operations occur earlier, where the database processes 72 million joined records.

## **21.2 Illustrative problematic plan**

```
Limit
  (actual rows=5 loops=1)

  -> Sort
       Sort Key: total_revenue DESC
       Sort Method: top-N heapsort
       Memory: 26kB

       -> GroupAggregate
            (actual rows=600 loops=1)

            Group Key:
              c.category_id, c.name

            Filter:
              avg(r.rating) > 4.0

            Rows Removed by Filter: 4400

            -> Sort
                 (actual rows=72000000 loops=1)

                 Sort Key:
                   c.category_id, c.name

                 Sort Method: external merge
                 Disk: 4800000kB

                 -> Hash Join
                      (actual rows=72000000 loops=1)

                      Hash Cond:
                        oi.product_id = r.product_id

                      -> Remaining join subtree
                           (actual rows=1800000 loops=1)

                      -> Hash
                           -> Seq Scan on reviews
                                (actual rows=20000000 loops=1)
```

The distinct aggregations may introduce additional internal deduplication work beyond the visible category Sort.

## **21.3 Calculate the true sorting scale**

Assume each retained intermediate record uses 64 bytes of payload and 24 bytes of sorting overhead.

Before optimization:

\\[ 72,000,000\times88=6,336,000,000 \\]

Approximately 6.34 GB of modeled sortable representation.

After reducing review fan-out:

\\[ 1,800,000\times88=158,400,000 \\]

Approximately 158.4 MB.

### **Impact of eliminating review fan-out**

Before: 72M intermediate records

**6.34 GB**



After: 1.8M intermediate records

**158.4 MB**



Intermediate row reduction

# **97.5%**

Modeled payload reduction

# **40×**

Equal assumed record width used for comparison. The actual rewritten plan may use different widths and must also process the review summaries.

Approximate comparison-sort work reduction:

\\[ \frac{72M\log_2(72M)} {1.8M\log_2(1.8M)} \approx50.2 \\]

That represents a much larger potential improvement than merely increasing sort memory.

## **21.4 Preserve the original mathematics**

As demonstrated in Lesson 04, preaggregate reviews by product:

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

    COUNT(DISTINCT o.user_id)
        AS unique_buyers,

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

FROM order_items oi
JOIN orders o
    ON oi.order_id = o.order_id
JOIN users u
    ON o.user_id = u.user_id
JOIN products p
    ON oi.product_id = p.product_id
JOIN categories c
    ON p.category_id = c.category_id
JOIN review_stats rs
    ON rs.product_id = oi.product_id

WHERE o.status = 'completed'
  AND o.created_at >= NOW() - INTERVAL '90 days'
  AND u.tier IN ('premium', 'enterprise')
  AND u.country_code IN ('SG', 'MY')
  AND p.is_published = TRUE

GROUP BY c.category_id, c.name

HAVING SUM(rs.rating_sum)
       / NULLIF(SUM(rs.rating_count), 0) > 4.0

ORDER BY total_revenue DESC
LIMIT 5;
```

This factorization avoids expanding every item into every review while retaining the original mathematical weighting, subject to compatible numeric precision, overflow and rounding semantics.

It does **not** correct the likely business defect of multiplying revenue by review count.

## **21.5 Business-corrected aggregation design**

If the intended requirement is:

- Actual sold-item revenue.
- Distinct buyers per category.
- Distinct products sold per category.
- Average of reviews associated with distinct sold products.

Then calculate sales and ratings independently.

```
WITH qualifying_sales AS (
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
),
category_sales AS (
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

This version counts sales for unrated products when calculating the sales totals of an otherwise qualifying category. Categories without a qualifying rating average are excluded.

It deliberately uses a review-weighted average across distinct sold products, not a sales-weighted average or an average of individual product averages.

Those distinctions must match the business requirements.

### **Independent aggregation architecture**

A CTE does not necessarily guarantee that its result is computed once or physically materialized. Inspect the actual plan for repeated execution, inlining and materialization.

## **21.6 Why this lesson matters**

The query initially appears to have a Sort problem.

Then you discover a memory problem.

Then you discover a DISTINCT problem.

Finally, you find that the underlying cause is a join-grain problem that produces unnecessarily expanded data for the intended business calculation.

This is why senior database engineers investigate upstream operators rather than optimizing each expensive operator in isolation.

# **22. Common anti-patterns and optimizations**

| Anti-pattern                              | Execution-plan symptom                   | Candidate fix                                      |
| ----------------------------------------- | ---------------------------------------- | -------------------------------------------------- |
| ORDER BY without suitable access path     | Large Sort                               | Matching ordered index                             |
| Sorting all rows for small limit          | Large input below Limit                  | Ordered index or bounded sorting                   |
| Excessively wide projection               | High sort memory                         | Retrieve only required values                      |
| Group-cardinality underestimation         | HashAggregate spill                      | Investigate distinct-value statistics              |
| Unnecessary DISTINCT                      | Sort/Unique or HashAggregate             | Correct join semantics                             |
| Multiple DISTINCT aggregates              | Separate deduplication work              | Explicit preaggregation where valid                |
| Join fan-out before grouping              | Huge aggregate input                     | Aggregate at correct relational grain              |
| Incompatible window definitions           | Repeated Sort operators                  | Share compatible ordering where semantically valid |
| Ranking all orders for a few users        | Large WindowAgg input                    | Restrict input or use targeted lateral access      |
| Non-deterministic ranking                 | Unstable selected records                | Unique ordering tie-breaker                        |
| Default window frame                      | Incorrect running totals or final values | Explicit intended frame                            |
| Raising memory globally                   | Excessive concurrent memory usage        | Session-level tests and workload analysis          |
| GROUP BY assumed to sort output           | Incorrect ordering assumptions           | Explicit ORDER BY                                  |
| Exact DISTINCT for approximate dashboards | Excessive memory and CPU                 | Approximation, if acceptable                       |

## **22.1 Filtering before aggregation**

Bad or unnecessarily late expression:

```
SELECT
    status,
    SUM(total_amount)
FROM orders
GROUP BY status
HAVING status = 'completed';
```

Clearer expression:

```
SELECT
    status,
    SUM(total_amount)
FROM orders
WHERE status = 'completed'
GROUP BY status;
```

The optimiser may already push a safe grouping-key predicate downward.

However, aggregate predicates cannot generally be moved into WHERE:

```
HAVING SUM(total_amount) > 1000000
```

The aggregate must first be calculated.

## **22.2 Sorting before limiting with deep pagination**

```
SELECT
    order_id,
    created_at,
    total_amount
FROM orders
ORDER BY created_at DESC, order_id DESC
LIMIT 20 OFFSET 1000000;
```

Even with bounded sorting, the engine may need to retain or process enough records to skip the first one million results.

A keyset pagination alternative uses the final ordering values from the previous page:

```
SELECT
    order_id,
    created_at,
    total_amount
FROM orders
WHERE created_at < :last_created_at
   OR (
       created_at = :last_created_at
       AND order_id < :last_order_id
   )
ORDER BY created_at DESC, order_id DESC
LIMIT 20;
```

The parameter notation is conceptual and should be adapted to the database driver.

A suitable index:

```
CREATE INDEX idx_orders_pagination
ON orders (created_at DESC, order_id DESC);
```

For SQL Server, use `TOP (20)`.

Keyset pagination is particularly effective for sequential navigation when the application can retain the previous page's ordering values.

It is not an equivalent replacement for arbitrary random page-number navigation.

# **23. Practical laboratories**

These laboratories build directly on the synthetic one-million-order dataset from Lesson 03.

Use a disposable database. Existing indexes from earlier lessons may affect which plan is selected, so inspect them before each experiment.

No knowledge assessment is included.

## **Laboratory 01 — Full Sort versus ordered index**

**Objective:** Eliminate unnecessary sorting.

Baseline:

```
SELECT
    order_id,
    created_at,
    total_amount
FROM orders
ORDER BY created_at DESC, order_id DESC;
```

Capture the actual plan.

Create a candidate PostgreSQL or SQL Server index:

```
CREATE INDEX idx_lab_orders_created
ON orders (created_at DESC, order_id DESC)
INCLUDE (total_amount);
```

MySQL:

```
CREATE INDEX idx_lab_orders_created
ON orders (
    created_at DESC,
    order_id DESC,
    total_amount
);
```

Repeat the query.

Record:

| Metric                 | Before | After |
| ---------------------- | ------ | ----- |
| Sort operator present  |        |       |
| Sort input rows        |        |       |
| Access operator        |        |       |
| Temporary I/O          |        |       |
| CPU time, if available |        |       |
| Execution time         |        |       |

Expected learning outcome: an appropriate access path may provide ordering directly, although the optimiser must still compare its overall cost with competing strategies.

## **Laboratory 02 — Reproduce a PostgreSQL external Sort**

PostgreSQL only.

```
BEGIN;

SET LOCAL work_mem = '64kB';

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    order_id,
    total_amount,
    created_at
FROM orders
ORDER BY
    total_amount + order_id,
    created_at;

ROLLBACK;
```

Repeat with:

```
BEGIN;

SET LOCAL work_mem = '128MB';

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    order_id,
    total_amount,
    created_at
FROM orders
ORDER BY
    total_amount + order_id,
    created_at;

ROLLBACK;
```

The expression-based ordering is used here to reduce the likelihood that an existing ordinary index eliminates the Sort.

Compare:

| Evidence         | Low memory | Higher memory |
| ---------------- | ---------- | ------------- |
| Sort Method      |            |               |
| Memory / Disk    |            |               |
| Temporary reads  |            |               |
| Temporary writes |            |               |
| Startup time     |            |               |
| Execution time   |            |               |

The exact transition from external sorting to in-memory sorting depends on actual input width, parallel execution and workspace requirements.

## **Laboratory 03 — MySQL filesort profiling**

```
SET @old_sort_buffer =
    @@SESSION.sort_buffer_size;

SET SESSION sort_buffer_size = 32768;
```

Capture counters:

```
SHOW SESSION STATUS LIKE 'Sort%';
```

Execute:

```
EXPLAIN ANALYZE
SELECT
    order_id,
    total_amount,
    created_at
FROM orders
ORDER BY total_amount + order_id;
```

Capture counter differences.

Repeat with:

```
SET SESSION sort_buffer_size = 8388608;
```

Finally:

```
SET SESSION sort_buffer_size =
    @old_sort_buffer;
```

Compare `Sort_merge_passes` and runtime.

A larger sort buffer is not guaranteed to improve every workload. It can also increase memory consumption under concurrency.

## **Laboratory 04 — Top-N versus full Sort**

PostgreSQL/MySQL:

```
SELECT
    order_id,
    total_amount
FROM orders
ORDER BY total_amount DESC
LIMIT 10;
```

Compare with:

```
SELECT
    order_id,
    total_amount
FROM orders
ORDER BY total_amount DESC
LIMIT 10000;
```

SQL Server: use TOP with the corresponding values.

Inspect whether the sort strategy changes.

Then create a suitable index providing `total_amount DESC`.

Compare:

- Input rows.
- Output rows.
- Sort strategy.
- Workspace.
- First-row latency.
- Whether early termination occurs.

## **Laboratory 05 — Hash Aggregate with few versus many groups**

Query A:

```
SELECT
    status,
    SUM(total_amount)
FROM orders
GROUP BY status;
```

Query B:

```
SELECT
    user_id,
    SUM(total_amount)
FROM orders
GROUP BY user_id;
```

Capture actual plans for both.

Record input cardinality, actual groups, estimated groups, workspace consumption and spills.

The important observation is the relationship between group cardinality and aggregate memory requirements.

## **Laboratory 06 — Force alternative SQL Server grouping strategies**

Run:

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT
    user_id,
    SUM(total_amount) AS total_revenue
FROM dbo.orders
GROUP BY user_id
OPTION (HASH GROUP);
```

Then compare:

```
SELECT
    user_id,
    SUM(total_amount) AS total_revenue
FROM dbo.orders
GROUP BY user_id
OPTION (ORDER GROUP);
```

These hints are intended for a controlled experiment.

The ordered-group alternative might require a Sort if suitable ordering is not available.

Create a covering index on `user_id` and `total_amount`, if no equivalent index exists, then repeat the comparison.

Record:

| Measurement        | HASH GROUP | ORDER GROUP |
| ------------------ | ---------- | ----------- |
| Actual group count |            |             |
| Sort present       |            |             |
| Logical reads      |            |             |
| Memory grant       |            |             |
| Spill warnings     |            |             |
| CPU                |            |             |
| Elapsed            |            |             |

Do not permanently force a grouping strategy based on this isolated test.

## **Laboratory 07 — PostgreSQL HashAggregate versus GroupAggregate**

Baseline:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT
    user_id,
    SUM(total_amount)
FROM orders
GROUP BY user_id;
```

Alternative planner preference:

```
BEGIN;

SET LOCAL enable_hashagg = off;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    user_id,
    SUM(total_amount)
FROM orders
GROUP BY user_id;

ROLLBACK;
```

Then test an appropriate ordered covering index.

Compare the entire aggregation subtree, including any Sort and underlying access operators.

## **Laboratory 08 — DISTINCT versus ordered deduplication**

```
SELECT DISTINCT user_id
FROM orders;
```

Capture the baseline.

Create or reuse:

```
CREATE INDEX idx_lab_orders_user
ON orders (user_id);
```

Repeat.

Inspect whether the engine chooses hashing, Sort + Unique, Stream Aggregate or index-based duplicate elimination.

For MySQL, separately test:

```
SELECT
    user_id,
    MAX(total_amount)
FROM orders
GROUP BY user_id;
```

with a suitable `(user_id, total_amount)` index to investigate eligible index-based grouping optimizations.

## **Laboratory 09 — Window-function sort elimination**

Baseline:

```
SELECT
    user_id,
    order_id,
    created_at,

    ROW_NUMBER() OVER (
        PARTITION BY user_id
        ORDER BY created_at DESC,
                 order_id DESC
    ) AS rn

FROM orders;
```

Candidate index:

```
CREATE INDEX idx_lab_orders_window
ON orders (
    user_id,
    created_at DESC,
    order_id DESC
);
```

Repeat the actual plan.

Record:

| Evidence           | Before | After |
| ------------------ | ------ | ----- |
| Sort operator      |        |       |
| Sort input records |        |       |
| Window operator    |        |       |
| Index access       |        |       |
| Temporary storage  |        |       |
| Execution time     |        |       |

For MySQL, explicitly verify whether the chosen window implementation still performs sorting despite the available index.

## **Laboratory 10 — Running total versus full-partition frame**

Query A:

```
SELECT
    user_id,
    order_id,
    total_amount,

    SUM(total_amount) OVER (
        PARTITION BY user_id
        ORDER BY created_at, order_id
        ROWS BETWEEN UNBOUNDED PRECEDING
                 AND CURRENT ROW
    ) AS calculated_amount

FROM orders
WHERE user_id = 1001;
```

Query B:

```
SELECT
    user_id,
    order_id,
    total_amount,

    SUM(total_amount) OVER (
        PARTITION BY user_id
        ORDER BY created_at, order_id
        ROWS BETWEEN UNBOUNDED PRECEDING
                 AND UNBOUNDED FOLLOWING
    ) AS calculated_amount

FROM orders
WHERE user_id = 1001;
```

Compare the resulting values as well as execution time, window buffering and first-row behavior where instrumentation is available.

These queries intentionally calculate different results. The experiment demonstrates the effect of frame semantics, not a result-preserving optimization.

## **Laboratory 11 — Multiple window sorts**

```
SELECT
    order_id,
    user_id,

    ROW_NUMBER() OVER (
        PARTITION BY user_id
        ORDER BY created_at DESC, order_id DESC
    ) AS date_rank,

    RANK() OVER (
        PARTITION BY user_id
        ORDER BY total_amount DESC
    ) AS revenue_rank

FROM orders;
```

Capture the plan and identify each ordering requirement.

Then compare with a query containing two window functions sharing the same partition and ordering.

Observe whether the engine can share sorting work.

Do not change ranking definitions merely to eliminate a Sort unless the business meaning remains correct.

## **Laboratory 12 — Anchor query preaggregation**

Use a scaled six-table dataset.

Execute the original anchor query, followed by its review-summary factorization.

Use a consistent cutoff date for both queries, rather than evaluating a changing time boundary independently.

Validate:

| Metric                 | Original | Factorized |
| ---------------------- | -------- | ---------- |
| Final category IDs     |          |            |
| Revenue                |          |            |
| Average rating         |          |            |
| Distinct buyers        |          |            |
| Distinct products      |          |            |
| Reviews join output    |          |            |
| Sort input records     |          |            |
| Hash aggregate batches |          |            |
| Temporary I/O          |          |            |
| Execution time         |          |            |

Account for numeric precision and ties in ordering. Where necessary, compare complete category-level results before applying the final Top-5 restriction.

The goal is to prove both correctness and reduced processing work.

# **24. Production troubleshooting framework**

When investigating an expensive Sort, Aggregate, DISTINCT or Window operator, use the following decision process.

## **24.1 Diagnostic evidence matrix**

| Observation                                     | First investigation                          |
| ----------------------------------------------- | -------------------------------------------- |
| Sort with huge input                            | Upstream row counts and join amplification   |
| Sort with high startup time                     | Input consumption and blocking               |
| Top-N Sort still slow                           | Number of candidates examined                |
| External merge                                  | Workspace, row width and input volume        |
| HashAggregate with many batches                 | Group cardinality and memory                 |
| Accurate group count but spills                 | Actual workspace requirements                |
| Stream Aggregate preceded by expensive Sort     | Availability of ordered access               |
| DISTINCT above a large join                     | Logical need for duplicate elimination       |
| Multiple Sorts around window operators          | Compatibility of window definitions          |
| Large Window Spool                              | Frame semantics and partition size           |
| Large grant but small actual usage              | Cardinality overestimation or grant behavior |
| RESOURCE_SEMAPHORE waits                        | Concurrent execution-memory pressure         |
| High temporary I/O                              | Locate the specific operator responsible     |
| Fast isolated query but poor production latency | Concurrency and resource competition         |

## **24.2 Where to find diagnostic evidence**

| Evidence               | SQL Server                           | PostgreSQL                         | MySQL                                  |
| ---------------------- | ------------------------------------ | ---------------------------------- | -------------------------------------- |
| Sort strategy          | Actual plan                          | Sort Method                        | EXPLAIN / Optimizer Trace              |
| Sort memory            | Runtime properties and grant context | Memory                             | Trace / supplementary instrumentation  |
| Sort spill             | Plan warnings                        | external merge, Disk               | Merge-pass and I/O evidence            |
| Hash aggregation spill | Hash Match warnings                  | Batches / Disk Usage               | Different temporary-table mechanisms   |
| Temporary I/O          | tempdb counters, plans, DMVs         | BUFFERS temp read/written          | Performance Schema and status counters |
| Query workspace        | MemoryGrantInfo                      | Operation memory and configuration | Session and TempTable configuration    |
| Group cardinality      | Actual/Estimated Rows                | actual rows / rows                 | Iterator rows                          |
| Window processing      | Window-related operators             | WindowAgg                          | Window iterators and JSON EXPLAIN      |
| Historical impact      | Query Store                          | pg_stat_statements                 | Statement-digest summaries             |

# **25. Connecting processing operators to p50, p95 and p99**

Spilling operations frequently affect tail latency more severely than median latency.

For example, ordinary customer queries may sort only a few hundred orders. A small subset of customers may generate much larger partitions that exceed available workspace.

Before optimization

After optimization

0 ms9.5K ms19K ms28.5K ms38K msp50p75p95p99

Illustrative comparison:

| Percentile | Before    | After  | Reduction |
| ---------- | --------- | ------ | --------- |
| p50        | 30 ms     | 24 ms  | 20%       |
| p75        | 80 ms     | 45 ms  | 43.8%     |
| p95        | 2,800 ms  | 180 ms | 93.6%     |
| p99        | 36,000 ms | 850 ms | 97.6%     |

The largest improvements come from removing expensive spill-prone operations rather than improving already-fast executions.

Production validation must also measure temporary-storage pressure, concurrent memory usage, throughput, CPU, write overhead and application result-consumption time.

# **26. Lesson 05 — Reference cheat sheet**

## **Operator complexity and memory**

| Operator                 | Simplified work                | Principal memory driver               |
| ------------------------ | ------------------------------ | ------------------------------------- |
| Full Sort                | O(N log N)                     | Input records and retained width      |
| Top-K Sort               | O(N log K)                     | Requested K candidates                |
| Incremental Sort         | Sum of per-batch sorting costs | Prefix group and batch sizes          |
| Hash Aggregate           | Expected O(N)                  | Distinct groups and transition states |
| Stream Aggregate         | O(N), with ordered input       | Current group state                   |
| Scalar Aggregate         | O(N), generally                | Aggregate transition state            |
| Hash DISTINCT            | Expected O(N)                  | Distinct key count                    |
| Sort DISTINCT            | O(N log N)                     | Sortable input                        |
| ROW_NUMBER               | O(N), after ordering           | Partition tracking and implementation |
| Running SUM              | Potential O(N), after ordering | Frame and transition state            |
| General window operation | Function-dependent             | Partition size, frame and buffering   |

These are simplified models. Ordered aggregates, distinct states, growing values and complex frames can require additional work.

## **Essential calculations**

| Calculation                | Formula                                              |
| -------------------------- | ---------------------------------------------------- |
| Sortable payload           | Rows × retained record width                         |
| Comparison-sort work scale | N × log₂(N)                                          |
| Bounded-sort work scale    | N × log₂(K)                                          |
| Hash Aggregate memory      | Groups × key/state/entry width + structural overhead |
| Group reduction ratio      | Input rows / output groups                           |
| Cardinality error          | max(actual / estimated, estimated / actual)          |
| Temporary block traffic    | (Temp reads + writes) × block size                   |
| Concurrent workspace model | Concurrent operations × memory per operation         |
| Exact combined average     | Combined sum / combined non-null count               |
| Speedup                    | Original runtime / optimized runtime                 |

## **The five questions for every Sort**

1. How many records enter the Sort?
2. How wide are the retained records?
3. Is the input already partially or completely ordered?
4. Does the Sort spill or use excessive workspace?
5. Can an upstream change reduce or eliminate the sorting work?

## **The five questions for every Aggregate**

1. How many input records are processed?
2. How many distinct groups actually exist?
3. Is the estimated group cardinality accurate?
4. Is hashing or ordered grouping appropriate?
5. Is the aggregation operating at the correct business-data grain?

## **The five questions for every Window operator**

1. What are the partition keys?
2. What ordering must be established?
3. What frame semantics are required?
4. How much buffering or future-row access is necessary?
5. Can indexes, compatible windows or selective access reduce the work?

# **27. Official technical references**

The following engine documentation provides deeper implementation details.

| Engine     | Documentation                                                                                                                                                                                         |
| ---------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| SQL Server | [Logical and physical Showplan operators](https://learn.microsoft.com/en-us/sql/relational-databases/showplan-logical-and-physical-operators-reference?view=sql-server-ver17\&utm_source=chatgpt.com) |
| SQL Server | [Troubleshooting memory grant issues](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/troubleshoot-memory-grant-issues?utm_source=chatgpt.com)                         |
| SQL Server | [Memory grant feedback](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing-memory-grant-feedback?view=sql-server-ver17\&utm_source=chatgpt.com)      |
| SQL Server | [OVER clause and window frames](https://learn.microsoft.com/sql/t-sql/queries/select-over-clause-transact-sql?view=sql-server-2017\&utm_source=chatgpt.com)                                           |
| SQL Server | [APPROX_COUNT_DISTINCT](https://learn.microsoft.com/en-us/sql/t-sql/functions/approx-count-distinct-transact-sql?view=sql-server-ver17\&utm_source=chatgpt.com)                                       |
| PostgreSQL | [Using EXPLAIN](https://www.postgresql.org/docs/18/using-explain.html?utm_source=chatgpt.com)                                                                                                         |
| PostgreSQL | [Resource consumption and work_mem](https://www.postgresql.org/docs/18/runtime-config-resource.html?utm_source=chatgpt.com)                                                                           |
| PostgreSQL | [Parallel execution plans](https://www.postgresql.org/docs/18/parallel-plans.html?utm_source=chatgpt.com)                                                                                             |
| PostgreSQL | [Window functions](https://www.postgresql.org/docs/18/functions-window.html?utm_source=chatgpt.com)                                                                                                   |
| PostgreSQL | [Aggregate functions](https://www.postgresql.org/docs/18/functions-aggregate.html?utm_source=chatgpt.com)                                                                                             |
| MySQL      | [ORDER BY optimization](https://dev.mysql.com/doc/refman/8.4/en/order-by-optimization.html?utm_source=chatgpt.com)                                                                                    |
| MySQL      | [GROUP BY optimization](https://dev.mysql.com/doc/refman/8.4/en/group-by-optimization.html?utm_source=chatgpt.com)                                                                                    |
| MySQL      | [Window function optimization](https://dev.mysql.com/doc/refman/8.4/en/window-function-optimization.html?ff=nopfpls\&utm_source=chatgpt.com)                                                          |
| MySQL      | [Internal temporary tables](https://dev.mysql.com/doc/refman/8.4/en/internal-temporary-tables.html?utm_source=chatgpt.com)                                                                            |
| MySQL      | [EXPLAIN statement](https://dev.mysql.com/doc/refman/8.4/en/explain.html?utm_source=chatgpt.com)                                                                                                      |

**Validation scope:** This lesson primarily uses PostgreSQL 18, MySQL 8.4 InnoDB and SQL Server rowstore with applicable modern execution features. The implementation details have been checked against official documentation. Execution plans, benchmark timings, memory models and laboratory outcomes are constructed teaching examples, not measurements captured from live instances of these three database engines.

# **28. What you must remember from Lesson 05**

The biggest performance improvements frequently come from reducing the amount of data supplied to processing operators.

**Reduce rows**

Apply valid filters early and eliminate unnecessary join fan-out.

**Reduce width**

Avoid retaining unnecessary columns and oversized intermediate values.

**Exploit ordering**

Use suitable access paths to eliminate or reduce sorting.

**Reduce group complexity**

Aggregate and deduplicate at the correct relational grain.

**Control workspace**

Balance memory requirements against spills and concurrent workload pressure.

**Verify semantics**

Ensure every rewrite preserves the intended business result.

A Sort operator processing 72 million records may be expensive not because the sorting implementation is poor, but because an earlier join produced 40 times more records than the business calculation required.

Always investigate the complete execution tree.

# **Next lesson — Lesson 06**

## **Spool, Materialize, Memoize & Intermediate Result Operators**

We have now covered the major data-access, join and analytical processing operators.

The next lesson will investigate operators that store, buffer, reuse or repeatedly retrieve intermediate results.

**Spool**

Store and replay intermediate rows.

**Memoize**

Cache parameterized execution results.

The next lesson will cover:

| Topic                    | Deep-dive focus                                       |
| ------------------------ | ----------------------------------------------------- |
| Materialize              | Why intermediate results are buffered                 |
| Eager Spool              | Complete input consumption before reuse               |
| Lazy Spool               | Incremental buffering                                 |
| Table Spool              | Temporary intermediate-row storage                    |
| Index Spool              | Indexed intermediate structures                       |
| Row Count Spool          | Existence and row-count processing                    |
| Window Spool             | Window frame and partition buffering                  |
| Memoize                  | Parameterized result caching                          |
| Rebinds and Rewinds      | Reinitialization versus reuse                         |
| CTE materialization      | Inlining and physical materialization                 |
| Derived tables           | Merge versus materialize strategies                   |
| Temporary tables         | Explicit and implicit intermediate results            |
| Correlated subqueries    | Repeated execution and decorrelation                  |
| Halloween protection     | Why some SQL Server modification plans require spools |
| Optimization fences      | Effects on predicate pushdown and join reordering     |
| Temporary storage spills | Memory, tempdb and temporary-file diagnostics         |
| Practical laboratories   | Operator-level profiling across all three engines     |

Understanding these operators will help explain why apparently simple SQL queries sometimes create large hidden intermediate structures and why removing a Spool can occasionally make performance worse rather than better.

Start Lesson 06&#x20;
