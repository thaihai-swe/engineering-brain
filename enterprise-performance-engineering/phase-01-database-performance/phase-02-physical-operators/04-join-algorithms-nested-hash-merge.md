---
status: learning
tags: [databases, query-profiler, physical-operators]
updated: 2026-12
---

# **Lesson 04 — Join Algorithms: Nested Loop, Hash Join & Merge Join**

Phase 2 — Physical Operator Mastery · Database Performance Engineering

In Lesson 03, we learned how databases retrieve records through scans, seeks, lookups and bitmap access.

Now we will study what happens when the database needs to combine records from multiple tables.

Understanding join algorithms is essential because many serious SQL performance problems originate from:

- Incorrect join order.
- Incorrect cardinality estimation.
- Millions of repeated index lookups.
- Oversized hash tables.
- Insufficient memory and temporary storage spills.
- Many-to-many join amplification.
- Unnecessary sorting.
- Parameter-sensitive execution plans.
- Poor parallel worker distribution.

Our objective is not simply to memorize the three fundamental join algorithms.

**You need to understand why an optimiser selects a particular join algorithm, how that algorithm works internally, how to read its execution statistics, and how to determine whether it is appropriate for the actual workload.**

We will continue using SQL Server, PostgreSQL and MySQL with our established e-commerce database schema.

## **Lesson roadmap**

| Section | Topic                                                |
| ------- | ---------------------------------------------------- |
| 01      | Logical joins vs physical join algorithms            |
| 02      | Join cardinality and cost fundamentals               |
| 03      | Nested Loop Join                                     |
| 04      | Index Nested Loop Join                               |
| 05      | Nested Loop optimization and caching                 |
| 06      | Hash Join internals                                  |
| 07      | Hash collisions and data skew                        |
| 08      | Hash memory requirements and disk spills             |
| 09      | Merge Join internals                                 |
| 10      | Many-to-many joins and cardinality explosion         |
| 11      | Semi Join, Anti Join and Outer Join                  |
| 12      | Join algorithm selection and tipping points          |
| 13      | Join order optimization                              |
| 14      | Adaptive joins and parallel execution                |
| 15      | SQL Server execution-plan investigation              |
| 16      | PostgreSQL execution-plan investigation              |
| 17      | MySQL execution-plan investigation                   |
| 18      | Complete six-table anchor-query investigation        |
| 19      | Advanced join anti-patterns and fixes                |
| 20      | Practical laboratories                               |
| 21      | Production troubleshooting and reference cheat sheet |

All numerical execution plans and performance comparisons are illustrative unless explicitly identified as measured results.

# **1. Logical joins vs physical join algorithms**

## **1.1 What is a join?**

A join combines records from two relational inputs according to a specified relationship.

Consider:

```
SELECT
    u.user_id,
    u.email,
    o.order_id,
    o.total_amount
FROM users u
JOIN orders o
    ON u.user_id = o.user_id;
```

Our production-scale schema contains:

| Table       | Rows        |
| ----------- | ----------- |
| users       | 5,000,000   |
| orders      | 50,000,000  |
| order_items | 150,000,000 |
| products    | 500,000     |
| reviews     | 20,000,000  |
| categories  | 5,000       |

A simplified subset of the data:

**users**

| user_id | tier       |
| ------- | ---------- |
| 101     | premium    |
| 102     | standard   |
| 103     | enterprise |

**orders**

| order_id | user_id |
| -------- | ------- |
| 5001     | 101     |
| 5002     | 103     |
| 5003     | 101     |
| 5004     | 102     |

The database must match each order to its corresponding user.

The SQL statement specifies which records should match.

It does not specify how the database should locate those matching records.

That decision belongs to the query optimiser.

## **1.2 Logical join types**

| Logical join    | Meaning                                 |
| --------------- | --------------------------------------- |
| INNER JOIN      | Return matching combinations            |
| LEFT JOIN       | Preserve all left-side rows             |
| RIGHT JOIN      | Preserve all right-side rows            |
| FULL OUTER JOIN | Preserve unmatched rows from both sides |
| CROSS JOIN      | Return every combination                |
| Semi Join       | Return a row when a match exists        |
| Anti Join       | Return a row when no match exists       |

## **1.3 Physical join algorithms**

There are three fundamental physical join algorithms.

**Nested Loop**

Search the inner input for each outer row.

**Hash Join**

Build a hash table, then probe matching keys.

**Merge Join**

Walk two ordered inputs together.

The same INNER JOIN statement could be implemented using any eligible physical join algorithm.

## **1.4 Cross-database terminology**

| Algorithm         | SQL Server                      | PostgreSQL                                  | MySQL 8.4                              |
| ----------------- | ------------------------------- | ------------------------------------------- | -------------------------------------- |
| Nested Loop       | Nested Loops                    | Nested Loop                                 | Nested loop inner join                 |
| Index Nested Loop | Nested Loops + Index Seek       | Nested Loop + Index Scan                    | Nested loop + Index lookup             |
| Hash Join         | Hash Match                      | Hash Join                                   | Inner hash join                        |
| Merge Join        | Merge Join                      | Merge Join                                  | No general native merge-join operator  |
| Semi Join         | Left/Right Semi Join            | Hash/Nested Loop/Merge Semi Join            | Semijoin strategies                    |
| Anti Join         | Left/Right Anti Semi Join       | Hash/Nested Loop/Merge Anti Join            | Antijoin strategies                    |
| Adaptive Join     | Adaptive Join in eligible plans | No direct equivalent in standard PostgreSQL | No direct equivalent in standard MySQL |

These are conceptual correspondences. Implementation details and supported logical join types vary by engine.

# **2. Join cardinality and cost fundamentals**

Before learning individual algorithms, you must understand how the number of input rows determines the amount of join work.

## **2.1 Join cardinality**

Join cardinality is the number of rows produced by a join.

There are three important relationship types.

**One-to-one**

3 input records → 3 matching combinations

**One-to-many**

2 users → 5 orders

**Many-to-many**

3 order items × 4 reviews → 12 combinations

A join does not necessarily return the number of records in its largest input.

For many-to-many relationships, the output can be significantly larger than both inputs combined.

## **2.2 Exact equijoin cardinality formula**

For an inner equality join on a non-null key:

\\[ |R\bowtie S|=\sum_k f_R(k)f_S(k) \\]

Where:

- \\(f_R(k)\\) is the frequency of key \\(k\\) in the first input.
- \\(f_S(k)\\) is its frequency in the second input.

Consider joining `order_items` with `reviews` by `product_id`.

| Product | Order items | Reviews | Joined rows |
| ------- | ----------- | ------- | ----------- |
| 1001    | 1,000       | 40      | 40,000      |
| 1002    | 2,000       | 20      | 40,000      |
| 1003    | 500         | 100     | 50,000      |
| Total   | 3,500       | 160     | 130,000     |

Only 3,660 input records produce 130,000 output combinations.

This matters because the join algorithm must produce those combinations unless subsequent operations can safely eliminate or transform the work.

Even a theoretically efficient Hash Join cannot eliminate logically required output.

## **2.3 How the optimiser estimates join cardinality**

A simplified estimation model for an equality join is:

\\[ E(R\bowtie S)\approx \frac{|R|\times|S|} {\max(NDV_R,NDV_S)} \\]

`NDV` means number of distinct values.

For example:

```
users:                  5,000,000 rows
Distinct user_id:       5,000,000

orders:                50,000,000 rows
Distinct user_id:       5,000,000
```

Estimated result:

\\[ \frac{5M\times50M}{5M}=50M \\]

This matches a complete foreign-key relationship in which every order belongs to one user.

However, this simplified model assumes reasonably uniform distributions and compatible key domains. Real optimisers also use statistics, constraints, histograms, null fractions, frequency information and other estimation mechanisms.

When a few users have millions of orders while others have none, uniform-distribution assumptions can become inaccurate.

## **2.4 Comparing algorithm complexity**

Let:

- \\(N\\) = outer or first input rows.
- \\(M\\) = inner or second input rows.
- \\(K\\) = output rows.

| Algorithm                      | Simplified computational complexity |
| ------------------------------ | ----------------------------------- |
| Naive Nested Loop              | O(N × M + K)                        |
| Index Nested Loop              | Approximately O(N × log M + K)      |
| In-memory Hash Join            | Expected O(N + M + K)               |
| Merge Join with ordered inputs | O(N + M + K)                        |
| Sort-Merge Join                | O(N log N + M log M + N + M + K)    |

These formulas describe simplified computational behavior, not actual database execution time.

Physical I/O, caching, row width, spills, parallelism and data skew can change the practical cost substantially.

# **3. Nested Loop Join — deep dive**

## **3.1 How Nested Loop works**

Nested Loop is the simplest conceptual join algorithm.

For every record in the outer input, search the inner input for matching records.

```
for outer_row in users:    for inner_row in orders:        if outer_row.user_id == inner_row.user_id:            yield outer_row, inner_row
```

Consider:

```
Outer input — users
101
102
103

Inner input — orders
5001 → user 101
5002 → user 103
5003 → user 101
5004 → user 102
```

### **Interactive Nested Loop visualization**

Compare 101 with 101

Match

Comparisons performed

# **1 / 12**

Joined rows produced

# **1**

Results produced so far

User 101 → Order 5001

Previous

ResetNext comparison

The naive algorithm performs:

\\[ 3\times4=12 \\]

comparisons to produce four matching records.

## **3.2 Outer input vs inner input**

The outer input drives the repeated execution.

```
Nested Loop
    |
    +-- Outer input
    |      users
    |
    +-- Inner input
           orders
```

If the outer input returns 100,000 records, the inner input may execute 100,000 times.

This is why the size of the outer input is critically important.

In SQL Server graphical plans, the top child of an ordinary Nested Loops operator represents the outer input and the bottom child represents the inner input.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **3.3 Nested Loop without an index**

Suppose:

```
Outer: 150,000 qualifying users
Inner: 50,000,000 orders
```

Naive comparison count:

\\[ 150,000\times50,000,000 =7,500,000,000,000 \\]

That is **7.5 trillion comparisons**.

Even if the entire inner relation is cached in memory, the computational cost remains enormous.

Materialization can avoid repeatedly fetching the inner input from storage, but it does not necessarily eliminate the repeated comparisons.

## **3.4 When Nested Loop is the right choice**

Nested Loop can be excellent when:

| Condition             | Reason                                            |
| --------------------- | ------------------------------------------------- |
| Small outer input     | Few inner executions                              |
| Efficient inner index | Cheap targeted retrieval                          |
| Selective query       | Few records required                              |
| TOP / LIMIT           | Potential early termination                       |
| OLTP lookup           | Small transaction-oriented result                 |
| Existence test        | Can stop after finding the first qualifying match |
| Non-equality join     | Supports general join predicates                  |

An efficient Nested Loop is often the ideal join algorithm for transactional applications.

# **4. Index Nested Loop Join**

The database does not have to scan the entire inner table for every outer row.

It can use an index.

## **4.1 Internal execution**

Create an index on the foreign-key join column:

```
CREATE INDEX idx_orders_user_id
ON orders (user_id);
```

Query:

```
SELECT
    u.user_id,
    o.order_id,
    o.total_amount
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.user_id IN (101, 102, 103);
```

Instead of:

```
for user in qualifying_users:    for order in all_orders:        if user.user_id == order.user_id:            yield user, order
```

The database can conceptually perform:

```
for user in qualifying_users:    matching_orders = orders_index.lookup(user.user_id)    for order in matching_orders:        yield user, order
```

### **Index Nested Loop internals**

The join passes each outer user_id into a parameterized index access on orders.

The outer input has only three rows.

The inner B-tree access executes three times rather than scanning 50 million orders three times.

## **4.2 PostgreSQL execution plan**

```
Nested Loop
  (cost=0.99..180.00 rows=30 width=24)
  (actual time=0.050..0.450 rows=30 loops=1)

  -> Index Only Scan using users_pkey on users u
       (actual time=0.020..0.040 rows=3 loops=1)

       Index Cond:
         (user_id = ANY ('{101,102,103}'))

       Heap Fetches: 0

  -> Index Scan using idx_orders_user_id on orders o
       (actual time=0.008..0.120 rows=10 loops=3)

       Index Cond:
         (user_id = u.user_id)
```

Interpretation:

| Metric                            | Value   |
| --------------------------------- | ------- |
| Outer records                     | 3       |
| Inner executions                  | 3       |
| Average orders per user           | 10      |
| Joined output                     | 30      |
| Approximate cumulative inner time | 0.36 ms |

The inner index condition references a value from the outer input.

This is called a parameterized access path.

## **4.3 SQL Server execution plan**

```
Nested Loops (Inner Join)
    |
    +-- Index Seek: users
    |     Actual Rows: 3
    |
    +-- Index Seek: orders
          Actual Executions: 3
          Actual Rows for All Executions: 30

          Seek Predicate:
            orders.user_id = users.user_id
```

Important properties to inspect:

| Property                    | Purpose                                             |
| --------------------------- | --------------------------------------------------- |
| Outer References            | Values passed from the outer input                  |
| Actual Number of Executions | Repeated inner work                                 |
| Actual Number of Rows       | Total output under the property's scope             |
| Seek Predicates             | How the inner input is accessed                     |
| Predicate                   | Additional join or row filtering                    |
| Actual Rebinds / Rewinds    | Relevant repeated initialization and reuse behavior |

## **4.4 MySQL execution plan**

```
-> Nested loop inner join
   (actual time=0.050..0.460 rows=30 loops=1)

    -> Index range scan on u using PRIMARY
       (actual rows=3 loops=1)

    -> Index lookup on o using idx_orders_user_id
       (user_id=u.user_id)
       (actual time=0.008..0.120 rows=10 loops=3)
```

MySQL's Nested Loop implementation follows the same fundamental outer-to-inner matching strategy.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **4.5 The catastrophic loops multiplier**

Now assume the optimiser estimates 300 qualifying users, but 150,000 actually qualify.

```
Nested Loop
  Estimated Rows: 1,200
  Actual Rows: 600,000

  Outer:
    Estimated Rows: 300
    Actual Rows: 150,000

  Inner:
    Average time: 0.037 ms
    Executions: 150,000
```

Expected inner executions

# **300**

Expected inner work

# **11.1 ms**

Actual inner executions

# **150,000**

Cumulative inner work

# **5,550 ms**

The cardinality error is:

\\[ 150,000\div300=500\times \\]

The database performs 500 times more inner executions than expected.

### **Interactive Nested Loop cost calculator**

Outer input rows

**150,000**



Matching inner rows per execution

**4**



Page accesses per inner execution

**5**



Average inner execution time

**0.037 ms**



Join output

# **600,000**

Logical page accesses

# **750,000**

Cumulative inner time

# **5.55 s**

8 KiB logical page volume

# **6.14 GB**

Reset exampleSimplified independent averages. Cumulative inclusive time and logical page volume are not necessarily wall-clock time and physical disk traffic.

The lesson from this example is that an inexpensive index access can become the dominant performance problem when repeated enough times.

# **5. Advanced Nested Loop optimizations**

Modern database engines use additional techniques to reduce the cost of repeated inner access.

## **5.1 Materialization**

Suppose a small inner result is reused for many outer records.

Without materialization:

```
Outer row 1 → execute inner scan
Outer row 2 → execute inner scan
Outer row 3 → execute inner scan
```

With materialization:

```
Execute inner scan once
        |
Store intermediate result
        |
        +-- Outer row 1 → reuse
        +-- Outer row 2 → reuse
        +-- Outer row 3 → reuse
```

PostgreSQL example:

```
Nested Loop
  -> Seq Scan on products
  -> Materialize
       -> Seq Scan on categories
```

The inner relation can be buffered and replayed rather than repeatedly performing the underlying scan.

However, materialization does not eliminate all join comparisons.

It can also require temporary storage when its buffered result is large.

## **5.2 PostgreSQL Memoize**

Consider:

```
SELECT
    o.order_id,
    u.email
FROM orders o
JOIN users u
    ON u.user_id = o.user_id
WHERE o.status = 'completed';
```

Many orders can belong to the same user.

Instead of repeatedly executing an identical user index lookup, PostgreSQL may use a `Memoize` node.

Illustrative actual plan:

```
Nested Loop
  -> Seq Scan on orders o
       (actual rows=1000000 loops=1)

  -> Memoize
       Cache Key: o.user_id
       Cache Mode: logical

       Hits: 950000
       Misses: 50000
       Evictions: 0
       Overflows: 0
       Memory Usage: 4096kB

       -> Index Scan using users_pkey on users u
            (actual rows=1 loops=50000)

            Index Cond:
              (user_id = o.user_id)
```

Memoize hit ratio:

\\[ \frac{950,000}{1,000,000}\times100=95\\% \\]

Without caching:

```
1,000,000 user index lookups
```

With caching:

```
50,000 user index lookups
```

This is a 95% reduction in underlying lookup executions.

PostgreSQL's planner can use Memoize for eligible parameterized scans inside Nested Loop plans.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



### **Memoize properties**

| Property     | Interpretation                                 |
| ------------ | ---------------------------------------------- |
| Cache Key    | Parameter values identifying cached results    |
| Hits         | Requests served from cache                     |
| Misses       | Requests requiring underlying execution        |
| Evictions    | Cached entries removed                         |
| Overflows    | Results that could not be retained as intended |
| Memory Usage | Memory consumed by the cache                   |

A large number of evictions may reduce the effectiveness of this strategy.

## **5.3 SQL Server Spool operators**

SQL Server may use spool operators to buffer or reuse intermediate records.

Examples include:

- Table Spool.
- Index Spool.
- Lazy Spool.
- Eager Spool.

A simplified conceptual plan:

```
Nested Loops
    |
    +-- Outer input
    |
    +-- Index Spool
            |
         Inner input
```

An Index Spool can construct an indexed intermediate structure to support repeated access.

A Lazy Spool fills as rows are requested, while an Eager Spool generally consumes its input before returning its buffered result.

Investigate actual rebinds, rewinds, execution counts and tempdb activity.

A spool can be beneficial because it avoids expensive repeated work. It can also become expensive when the intermediate result is large or repeatedly rebuilt.

Do not treat every spool as an operator that must be removed.

## **5.4 MySQL Batched Key Access**

MySQL provides Batched Key Access, commonly abbreviated BKA.

Instead of processing every outer key as an entirely separate inner retrieval, it can collect keys and perform more locality-friendly access through applicable storage-engine mechanisms.

```
Ordinary Nested Loop:

User 101 → index lookup
User 102 → index lookup
User 103 → index lookup

Batched Key Access:

Collect users 101, 102, 103
             |
      Batched inner access
             |
       Matching orders
```

Applicable traditional EXPLAIN output may show:

```
Using join buffer (Batched Key Access)
```

BKA is related to Multi-Range Read, which we studied in Lesson 03. It should not be confused with the older Block Nested Loop algorithm, which has been superseded by hash joining in modern MySQL 8.x.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone+1



# **6. Hash Join — deep dive**

Hash Join is one of the most important algorithms for large-scale relational data processing.

## **6.1 Fundamental idea**

Instead of repeatedly searching one input for each row of the other input, create a lookup structure in memory.

A traditional Hash Join has two main phases.

```
Phase 1: Build hash table
Phase 2: Probe hash table
```

Simplified implementation:

```
hash_table = {}# Build phasefor user in qualifying_users:    hash_table.setdefault(user.user_id, []).append(user)# Probe phasefor order in qualifying_orders:    matches = hash_table.get(order.user_id, [])    for user in matches:        yield user, order
```

The actual database uses specialized hash-table implementations, memory management and tuple representations.

## **6.2 Build input vs probe input**

Consider:

```
SELECT
    u.country_code,
    SUM(o.total_amount) AS total_revenue
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.tier = 'premium'
  AND o.status = 'completed'
GROUP BY u.country_code;
```

Assume:

```
Qualifying users:     150,000
Qualifying orders: 35,000,000
```

A reasonable Hash Join strategy might be:

```
Build input: 150,000 users
Probe input: 35,000,000 orders
```

### **Hash Join build and probe architecture**

The smaller input is often selected for the build phase because the hash table must retain its required data.

However, build selection depends on estimated byte size, join type, plan properties and other constraints, not simply row count.

## **6.3 Interactive hash-table simulation**

Use a deliberately simple hash function:

\\[ h(k)=k\bmod4 \\]

Real database hash functions are more sophisticated, but this example demonstrates the essential mechanism.

### **Hash bucket lookup**

Build a hash table from five user IDs, then choose an order's user_id to probe it.

101103105109

Candidate keys in bucket

# **2**

Exact matching keys

# **1**

The hash directs the engine to bucket 1. It checks the candidate keys and finds user 105.

Notice that users 101 and 105 are stored in the same bucket.

This introduces the concept of hash collisions.

# **7. Hash collisions, duplicate keys and skew**

## **7.1 Hash collision**

Different keys can map to the same hash bucket.

```
hash(101) = 1
hash(105) = 1
hash(109) = 1
```

That does not mean the keys are equal.

The engine must verify the actual join condition before returning a record.

Good hash functions and suitable bucket allocation reduce unnecessary candidate comparisons.

## **7.2 Collision vs duplicate join key**

These are different problems.

| Situation          | Meaning                                           |
| ------------------ | ------------------------------------------------- |
| Hash collision     | Different keys map to the same bucket             |
| Duplicate join key | Multiple records genuinely have the same join key |
| Data skew          | Some keys occur much more frequently than others  |

Suppose:

```
reviews:
product_id = 1001 → 500,000 reviews
product_id = 1002 → 10 reviews
product_id = 1003 → 15 reviews
```

Even a perfect hash function cannot eliminate the 500,000 genuine matches associated with product 1001.

If 10,000 order items reference that product:

\\[ 10,000\times500,000 =5,000,000,000 \\]

The join must logically produce five billion combinations unless a valid relational transformation reduces the work.

This is a join-cardinality problem, not merely a hashing problem.

## **7.3 Hash partition skew**

A parallel or spilling Hash Join may distribute rows according to hash values.

### **Uniform distribution vs skewed distribution**

**Uniform distribution**

Partition 1

25%

Partition 2

25%

Partition 3

25%

Partition 4

25%

**Skewed distribution**

Partition 1

5%

Partition 2

5%

Partition 3

5%

Partition 4

85%

With skewed distribution, one partition may consume much more memory and processing time than the others.

Possible consequences include uneven parallel workers, oversized spilled partitions, repeated partitioning and poor tail latency.

Investigate the underlying key distribution:

```
SELECT
    product_id,
    COUNT(*) AS review_count
FROM reviews
GROUP BY product_id
ORDER BY review_count DESC;
```

Use a controlled environment or an appropriately scoped query when analyzing very large tables.

# **8. Hash memory requirements and disk spills**

## **8.1 How much memory does a Hash Join need?**

A simplified memory model is:

\\[ M\_{\text{hash}}\approx N\_{\text{build}}\times (W\_{\text{stored row}}+O\_{\text{entry}}) +M\_{\text{buckets}} \\]

Where:

- \\(N\_{\text{build}}\\) is the number of build records.
- \\(W\_{\text{stored row}}\\) is the retained row payload.
- \\(O\_{\text{entry}}\\) is per-entry implementation overhead.
- \\(M\_{\text{buckets}}\\) is bucket-array and related overhead.

Suppose:

```
Build rows:             2,000,000
Retained row payload:   48 bytes
Assumed entry overhead: 32 bytes
Bucket/other overhead:  16 MB
```

Estimated memory:

\\[ 2,000,000\times80+16,000,000 =176,000,000\text{ bytes} \\]

Approximately 176 MB, or 168 MiB.

Actual memory usage depends on the engine's representation, load factor, alignment, duplicate-key handling and other structures.

## **8.2 Why the smaller row count is not always the smaller input**

| Input | Rows      | Retained width | Approximate payload |
| ----- | --------- | -------------- | ------------------- |
| A     | 1,000,000 | 500 bytes      | 500 MB              |
| B     | 3,000,000 | 32 bytes       | 96 MB               |

Input B contains three times more rows, but its payload is substantially smaller.

Building a hash table from the smallest input by byte size may be more economical than choosing solely by row count.

## **8.3 In-memory Hash Join**

When the hash table fits into the available memory, the engine can perform the build and probe operations without partitioning the join into disk-backed batches.

```
Build rows
    |
In-memory hash table
    |
Probe rows → matching output
```

This is commonly the most desirable execution behavior for a large equality join.

## **8.4 Grace Hash Join — when memory is insufficient**

Suppose the hash table requires approximately 176 MB, but only 32 MB is available.

The database may partition build and probe inputs into smaller corresponding groups.

### **Disk-backed partitioned Hash Join**

Conceptual Grace Hash Join. Hybrid implementations may keep one or more partitions in memory and spill only the remaining data.

The engine writes temporary partition data, reads it back and joins corresponding partitions.

This adds storage activity and CPU work.

If a partition remains too large, additional partitioning passes may be necessary.

SQL Server supports in-memory and disk-backed hash-join strategies, including further partitioning when memory is insufficient.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **8.5 Interactive hash memory simulator**

### **Hash Join memory pressure simulator**

Build-side records

**2,000,000**



Stored payload per record

**48 bytes**



Assumed per-entry overhead

**32 bytes**



Available hash memory

**32 MiB**



Estimated memory requirement

**167.8 MiB**

Available memory

Excess requirement

Memory requirement

# **5.25×**

Idealized minimum partitions

# **6**

**The modeled hash table exceeds available memory.**

Educational model with 10% additional structural overhead and uniform partitioning. Actual spill batches, allocation overhead and disk traffic cannot be predicted precisely from this formula.Reset example

Try reducing the build-row width without increasing available memory.

You will see why projecting only necessary values can improve a hash operation, provided the optimiser has not already pruned unnecessary columns.

# **9. Reading Hash Join spills in PostgreSQL**

## **9.1 Healthy in-memory Hash Join**

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT
    u.country_code,
    SUM(o.total_amount)
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.tier = 'premium'
  AND o.status = 'completed'
GROUP BY u.country_code;
```

Illustrative plan fragment:

```
Hash Join
  (actual time=100.000..4200.000
   rows=3000000 loops=1)

  Hash Cond:
    (o.user_id = u.user_id)

  -> Seq Scan on orders o
       (actual rows=35000000 loops=1)

       Filter: (status = 'completed')

  -> Hash
       (actual rows=500000 loops=1)

       Buckets: 524288
       Batches: 1
       Memory Usage: 28000kB

       -> Seq Scan on users u
            (actual rows=500000 loops=1)

            Filter: (tier = 'premium')
```

Interpret the `Hash` child rather than looking only at the parent Hash Join.

| Field                       | Meaning                                                             |
| --------------------------- | ------------------------------------------------------------------- |
| Hash Cond                   | Equality relationship used for hashing                              |
| Buckets                     | Hash bucket allocation                                              |
| Batches                     | Number of hash-processing batches                                   |
| Memory Usage                | Reported hash-table memory                                          |
| Actual rows                 | Build input cardinality                                             |
| Rows Removed by Join Filter | Additional candidate pairs rejected by a join filter, when reported |

`Batches: 1` indicates that this hash operation did not need multiple disk-backed batches.

## **9.2 Spilling Hash Join**

```
Hash Join
  (actual time=1500.000..18500.000
   rows=3000000 loops=1)

  Hash Cond:
    (o.user_id = u.user_id)

  Buffers:
    shared hit=300000
    read=900000
    temp read=240000
    written=240000

  -> Seq Scan on orders o
       (actual rows=35000000 loops=1)

  -> Hash
       (actual rows=2000000 loops=1)

       Buckets: 262144
           (originally 32768)

       Batches: 16
           (originally 1)

       Memory Usage: 16384kB

       -> Seq Scan on users u
            (rows=50000)
            (actual rows=2000000 loops=1)
```

### **Critical findings**

The planner expected 50,000 build rows but encountered two million.

\\[ 2,000,000\div50,000=40\times \\]

The hash operation increased from one planned batch to 16 actual batches.

Assuming an 8 KiB PostgreSQL block size, the reported temporary block traffic at this plan subtree is approximately:

\\[ (240,000+240,000)\times8192 =3,932,160,000\text{ bytes} \\]

Approximately **3.93 GB of temporary block-access volume**.

This is not necessarily the number of unique bytes stored on disk, but it demonstrates the additional temporary I/O activity.

## **9.3 PostgreSQL memory configuration**

Relevant settings:

```
SHOW work_mem;
SHOW hash_mem_multiplier;
```

PostgreSQL's hash operation memory allowance is influenced by both settings.

A controlled experiment:

```
BEGIN;

SET LOCAL work_mem = '64MB';
SET LOCAL hash_mem_multiplier = 2.0;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    u.country_code,
    SUM(o.total_amount)
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.tier = 'premium'
  AND o.status = 'completed'
GROUP BY u.country_code;

ROLLBACK;
```

Compare:

| Metric                    | Original | Modified |
| ------------------------- | -------- | -------- |
| Build-side estimated rows |          |          |
| Build-side actual rows    |          |          |
| Hash batches              |          |          |
| Hash memory usage         |          |          |
| Temporary blocks read     |          |          |
| Temporary blocks written  |          |          |
| Execution time            |          |          |

An increase in memory can reduce spills, but it does not correct a cardinality estimation error or eliminate unnecessary join output.

Do not globally increase `work_mem` simply because one query spills.

Multiple concurrent operations, sessions and workers can consume memory simultaneously.

# **10. Reading Hash Join spills in SQL Server**

## **10.1 Memory grant fundamentals**

SQL Server reserves execution memory for operations that require workspace, including many sorts and hash operations.

The execution plan can expose a `MemoryGrantInfo` section.

Illustrative XML:

```
<MemoryGrantInfo
    SerialRequiredMemory="1024"
    SerialDesiredMemory="180224"
    RequestedMemory="32768"
    GrantedMemory="32768"
    MaxUsedMemory="32500"
/>
```

Memory values in these properties are expressed in KB.

Important properties:

| Property         | Meaning                                                      |
| ---------------- | ------------------------------------------------------------ |
| Required memory  | Minimum workspace requirement under the relevant calculation |
| Desired memory   | Estimated preferred workspace                                |
| Requested memory | Memory requested for execution                               |
| Granted memory   | Memory allocated for execution                               |
| Max used memory  | Peak reported grant usage                                    |
| Grant wait time  | Time waiting for a memory grant, when reported               |

The grant is generally a query-level workspace allocation. Multiple operators can consume portions of it, so it is not necessarily the memory granted exclusively to one Hash Match operator.

## **10.2 Hash spill warnings**

In an actual execution plan, inspect warnings on the Hash Match operator.

Example:

```
Hash Match (Inner Join)

Hash Keys Build:
    users.user_id

Hash Keys Probe:
    orders.user_id

Estimated Build Rows:
    50000

Actual Build Rows:
    2000000

Warnings:
    Hash spill to tempdb
```

Depending on the SQL Server version, plan format and instrumentation, additional details may include spill level, spilled threads and tempdb reads or writes.

## **10.3 Investigate active memory grants**

```
SELECT
    mg.session_id,
    mg.request_id,
    mg.requested_memory_kb,
    mg.granted_memory_kb,
    mg.required_memory_kb,
    mg.used_memory_kb,
    mg.max_used_memory_kb,
    mg.wait_time_ms,
    st.text AS sql_text
FROM sys.dm_exec_query_memory_grants AS mg
OUTER APPLY sys.dm_exec_sql_text(
    mg.sql_handle
) AS st
ORDER BY mg.requested_memory_kb DESC;
```

Appropriate server-level permissions are required.

This DMV helps investigate active queries requesting or using execution memory.

It does not provide a complete history of finished query grants.

## **10.4 Spill vs memory grant wait**

These problems are related but different.

| Problem                                | Runtime behavior                                          |
| -------------------------------------- | --------------------------------------------------------- |
| Memory grant wait                      | Query waits before obtaining required execution workspace |
| Insufficient effective operator memory | Operator executes but spills intermediate data            |
| Excessive grant                        | Query reserves significantly more memory than it needs    |
| Concurrent grant pressure              | Several large queries compete for workspace memory        |

For SQL Server, investigate `RESOURCE_SEMAPHORE` waits when queries are waiting for execution memory grants.

A query may also receive a grant and still spill during execution.

## **10.5 Memory grant feedback**

Supported SQL Server versions and compatibility levels include memory grant feedback mechanisms for eligible plans.

Repeated executions can adjust future grant decisions based on previous memory usage and spills.

However, grant feedback is not a substitute for:

- Correct statistics.
- Appropriate join cardinality.
- Efficient query shape.
- Reasonable concurrency.
- Avoiding unnecessary intermediate rows.

A query with unnecessary 40× join fan-out should not simply be given enough memory to process the inflated result.

# **11. Reading Hash Join behavior in MySQL**

MySQL 8.x supports Hash Join for a range of eligible joins.

MySQL 8.4 uses hash joins in situations historically associated with Block Nested Loop and can spill hash-join data when its memory allowance is exceeded.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone+1



## **11.1 Example**

```
EXPLAIN ANALYZE
SELECT
    u.country_code,
    SUM(o.total_amount)
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.tier = 'premium'
  AND o.status = 'completed'
GROUP BY u.country_code;
```

Illustrative tree fragment:

```
-> Inner hash join (o.user_id = u.user_id)
   (actual time=1300..7400
    rows=3000000 loops=1)

    -> Filter: (o.status = 'completed')
        -> Table scan on o
           (actual rows=50000000 loops=1)

    -> Hash
        -> Filter: (u.tier = 'premium')
            -> Table scan on u
               (actual rows=5000000 loops=1)
```

The `Hash` child indicates the build-side processing.

Unlike PostgreSQL, ordinary MySQL EXPLAIN ANALYZE output does not generally expose a directly equivalent combination of `Buckets`, `Batches` and hash memory fields.

## **11.2 Hash memory configuration**

Inspect:

```
SELECT @@SESSION.join_buffer_size;
```

Controlled session-level experiment:

```
SET @old_join_buffer_size =
    @@SESSION.join_buffer_size;

SET SESSION join_buffer_size = 67108864;

EXPLAIN ANALYZE
SELECT
    u.country_code,
    SUM(o.total_amount)
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.tier = 'premium'
  AND o.status = 'completed'
GROUP BY u.country_code;

SET SESSION join_buffer_size =
    @old_join_buffer_size;
```

MySQL documents `join_buffer_size` as an important memory control for Hash Join. If the available memory is exceeded, disk-backed processing can occur.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone+1



Use supplementary Performance Schema file-I/O, wait and memory instrumentation to investigate resource activity.

Do not interpret `Created_tmp_disk_tables` as a definitive count of Hash Join spills. Internal temporary tables and hash-join partition files are not necessarily accounted for by the same counters.

# **12. Merge Join — deep dive**

Merge Join exploits ordered inputs.

It is particularly attractive when both relations are already sorted by their join keys.

## **12.1 Basic algorithm**

Suppose we have:

```
users sorted by user_id:

101, 102, 103, 105

orders sorted by user_id:

101, 101, 103, 104, 105
```

A Merge Join walks the two inputs in order.

If the current left key is smaller, advance the left input.

If the current right key is smaller, advance the right input.

If the keys match, return the matching combinations and handle any duplicate-key groups.

## **12.2 Interactive Merge Join visualization**

### **Merge Join step-by-step**

**Step 1: 101 equals 101. Emit matching order.**

Joined rows produced

# **1**

Previous

1 / 8

Next

Unlike naive Nested Loop, the Merge Join does not compare every left record against every right record.

For unique or efficiently handled duplicate keys, it can progress through the ordered streams efficiently.

## **12.3 Where does the required ordering come from?**

There are two main possibilities.

**Already ordered**

Ordering supplied by indexes or earlier operators.

**Explicit sorting**

Additional Sort operators establish the required ordering.

A Merge Join with already ordered inputs can be highly efficient.

A Merge Join requiring two enormous external sorts may be expensive.

## **12.4 PostgreSQL Merge Join execution plan**

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT
    u.user_id,
    o.order_id
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.user_id BETWEEN 10000 AND 100000;
```

Assume suitable indexes.

Illustrative plan:

```
Merge Join
  (actual time=0.100..210.000
   rows=900000 loops=1)

  Merge Cond:
    (u.user_id = o.user_id)

  -> Index Only Scan using users_pkey on users u
       (actual rows=90001 loops=1)

       Index Cond:
         ((user_id >= 10000)
          AND (user_id <= 100000))

       Heap Fetches: 0

  -> Index Only Scan using idx_orders_user_id
       on orders o

       (actual rows=1000001 loops=1)

       Heap Fetches: 0
```

Assume that the orders index covers the requested `order_id` as well.

Notice that the Join consumes ordered inputs.

The exact number of records consumed from either input may be less than the full relation because the Merge Join can terminate when no further matches are possible.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **12.5 SQL Server Merge Join**

Illustrative properties:

```
Physical Operation:
    Merge Join

Logical Operation:
    Inner Join

OuterSideJoinColumns:
    users.user_id

InnerSideJoinColumns:
    orders.user_id

Many-to-Many:
    False

Actual Number of Rows:
    900000
```

Inspect:

| Property           | Why it matters                                                          |
| ------------------ | ----------------------------------------------------------------------- |
| Join columns       | Establish the merge equality condition                                  |
| Input ordering     | Determines whether extra sorting is required                            |
| Residual predicate | Additional conditions evaluated on candidates                           |
| Many-to-Many       | Indicates whether duplicate handling requires the many-to-many strategy |
| Actual output rows | Measures the resulting cardinality                                      |

## **12.6 MySQL limitation**

Standard MySQL 8.4 does not provide a general native Merge Join operator equivalent to SQL Server and PostgreSQL.

For comparable workloads, it may use Nested Loop, Hash Join or other applicable optimizations.

Do not confuse MySQL Index Merge with Merge Join.

| Feature     | Purpose                                  |
| ----------- | ---------------------------------------- |
| Index Merge | Combines access paths for a single table |
| Merge Join  | Combines two ordered relational inputs   |

They solve entirely different problems.

# **13. Many-to-many Merge Join and duplicate handling**

Consider joining `order_items` to `reviews`.

Both inputs can contain multiple records for the same product.

```
order_items                 reviews
product 1001, item A        product 1001, rating 5
product 1001, item B        product 1001, rating 4
product 1001, item C        product 1001, rating 3
```

The join must produce:

```
Item A × Rating 5
Item A × Rating 4
Item A × Rating 3

Item B × Rating 5
Item B × Rating 4
Item B × Rating 3

Item C × Rating 5
Item C × Rating 4
Item C × Rating 3
```

Nine matching combinations.

A many-to-many Merge Join may need to buffer or revisit one duplicate-key group while processing matching records from the other input.

SQL Server's many-to-many Merge Join can use a temporary worktable to support duplicate handling.

In PostgreSQL, mark-and-restore behavior or materialization can support appropriate repeated access to duplicate groups.

The exact implementation differs.

The key lesson is that **Merge Join is only approximately linear when we also account for the number of matching output combinations.**

# **14. Semi Join, Anti Join and Outer Join**

Logical join semantics are just as important as the physical algorithm.

## **14.1 Semi Join — existence checking**

Suppose you want all users who have at least one completed order.

An inefficient or unnecessarily expansive expression might be:

```
SELECT DISTINCT
    u.user_id,
    u.email
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE o.status = 'completed';
```

The join may produce many matching order records before `DISTINCT` eliminates duplicate users, although the optimiser can sometimes transform this query.

A clearer expression of the business requirement is:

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

**Ordinary Inner Join**

**Semi Join**

A Semi Join returns an outer record at most once per outer occurrence, regardless of how many qualifying inner matches exist.

An indexed Nested Loop Semi Join can often stop looking after the first qualifying match.

### **Example plans**

```
SQL Server:
Nested Loops (Left Semi Join)

PostgreSQL:
Nested Loop Semi Join
or Hash Semi Join

MySQL:
Semijoin transformation, FirstMatch,
materialization or another eligible strategy
```

## **14.2 Anti Join — absence checking**

Find users without any completed orders.

```
SELECT
    u.user_id,
    u.email
FROM users u
WHERE NOT EXISTS (
    SELECT 1
    FROM orders o
    WHERE o.user_id = u.user_id
      AND o.status = 'completed'
);
```

Possible plans:

```
SQL Server:
Hash Match (Left Anti Semi Join)

PostgreSQL:
Hash Anti Join

MySQL:
Antijoin transformation, when eligible
```

The Anti Join returns an outer record only when no qualifying inner record exists.

## **14.3 NOT IN and the NULL problem**

Consider:

```
SELECT user_id
FROM users
WHERE user_id NOT IN (
    SELECT user_id
    FROM orders
);
```

If the subquery contains a NULL `user_id`, SQL's three-valued logic can cause otherwise nonmatching records to evaluate to UNKNOWN rather than TRUE.

This can produce unexpected results.

`NOT EXISTS` is often the clearer expression of absence checking.

However, replacing `NOT IN` with `NOT EXISTS` is not universally result-preserving when nullable values are involved. Confirm the intended null semantics.

## **14.4 Outer Join predicate placement**

This is a particularly dangerous correctness issue.

**Query A:**

```
SELECT
    u.user_id,
    o.order_id
FROM users u
LEFT JOIN orders o
    ON o.user_id = u.user_id
   AND o.status = 'completed';
```

**Query B:**

```
SELECT
    u.user_id,
    o.order_id
FROM users u
LEFT JOIN orders o
    ON o.user_id = u.user_id
WHERE o.status = 'completed';
```

These queries are not equivalent.

Suppose:

```
User 101 → completed order
User 102 → pending order
User 103 → no orders
```

| User | Query A         | Query B         |
| ---- | --------------- | --------------- |
| 101  | Completed order | Completed order |
| 102  | NULL order      | Removed         |
| 103  | NULL order      | Removed         |

Query A preserves every user.

Query B rejects NULL-extended rows through the WHERE predicate and behaves like an Inner Join for this condition.

The optimiser may simplify Query B to an Inner Join.

Always understand the logical requirement before interpreting or modifying the physical plan.

# **15. How the optimiser chooses a join algorithm**

The optimiser must compare candidate strategies using estimated inputs and costs.

## **15.1 Join selection matrix**

| Condition                       | Nested Loop              | Hash Join                       | Merge Join                    |
| ------------------------------- | ------------------------ | ------------------------------- | ----------------------------- |
| Very small outer input          | Excellent                | May have excessive startup      | Usually unnecessary           |
| Efficient inner index           | Excellent                | Possible                        | Possible                      |
| Large unsorted inputs           | Often costly             | Strong candidate                | May require sorting           |
| Both inputs already ordered     | Possible                 | Possible                        | Strong candidate              |
| Limited workspace memory        | Often attractive         | Spill risk                      | Attractive if ordered         |
| Non-equality predicates         | General support          | Limited or special handling     | Implementation-dependent      |
| Early first-row delivery        | Often excellent          | Build delay                     | Good if inputs ordered        |
| Significant many-to-many output | Expensive                | Expensive                       | Expensive                     |
| Highly skewed join keys         | Parameter-sensitive risk | Partition/collision/output risk | Duplicate-group handling risk |

These are decision heuristics rather than fixed rules.

## **15.2 Simplified join cost models**

**Index Nested Loop:**

\\[ C\_{NL}=C\_{\text{outer}}+ N\_{\text{outer}}\times C\_{\text{inner}} \\]

**Hash Join:**

\\[ C_H=C\_{\text{build scan}}+ C\_{\text{probe scan}}+ C\_{\text{hash work}}+ C\_{\text{spill}} \\]

**Merge Join:**

\\[ C_M=C\_{\text{left access}}+ C\_{\text{right access}}+ C\_{\text{sorting}}+ C\_{\text{merge work}} \\]

The cost of producing and processing output records also matters.

## **15.3 Nested Loop vs Hash Join tipping point**

Suppose:

```
Average inner index access: 0.030 ms
Alternative Hash Join:      1,200 ms
```

Ignoring other costs, the crossing point is:

\\[ N\times0.030=1,200 \\]

\\[ N=40,000 \\]

Below approximately 40,000 outer rows, the modeled index lookup work is cheaper.

Above that point, the modeled Hash Join becomes more attractive.

But this assumes an unchanged Hash Join cost and fixed per-lookup cost, which real workloads do not guarantee.

### **Interactive join selection cost model**

### **Compare three join strategies**

Outer input records

**150,000**



Average index lookup cost

**0.030 ms**



Hash Join base cost

**1200 ms**



Additional hash spill cost

**0 ms**



Merge Join base cost

**800 ms**



Both Merge Join inputs are already ordered

Nested Loop

**4,500 ms**

Hash Join

**1,200 ms**

Merge Join

**2,600 ms**

Lowest modeled execution cost

# **Hash Join**

Nested Loop / Hash Join crossing point: 40,000 outer rows.Reset exampleIllustrative fixed-cost simulator, not an actual database optimiser. Merge Join is included as a general SQL Server/PostgreSQL comparison, not a native MySQL algorithm.

Experiment with the controls:

- Reduce the outer input and observe Nested Loop becoming attractive.
- Increase Hash Join spill cost and observe how its advantage disappears.
- Enable preordered inputs and observe Merge Join becoming competitive.

This is the practical mental model behind join algorithm selection.

# **16. Join order optimization**

Choosing a join algorithm is only part of the optimisation problem.

The database must also determine which tables to join first.

## **16.1 Join order can change intermediate cardinality dramatically**

Consider:

```
SELECT
    o.order_id,
    oi.product_id
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
JOIN order_items oi
    ON oi.order_id = o.order_id
WHERE u.country_code = 'SG'
  AND u.tier = 'premium';
```

Two possible strategies:

**Strategy A — selective input first**

Filter users

## **150,000**

Join orders

## **600,000**

Join order_items

## **1,800,000**

Smaller intermediate result.

**Strategy B — large join first**

Read orders

## **50,000,000**

Join order_items

## **150,000,000**

Join filtered users

## **1,800,000**

Much larger intermediate result.

Both strategies can produce the same result.

But Strategy B may process significantly more data before applying the selective user conditions.

That does not prove Strategy A is always faster. Strategy A might require millions of random lookups, while Strategy B could use efficient parallel scans and hashing.

The optimiser evaluates these trade-offs.

## **16.2 Join-order search space**

For six tables, there are:

\\[ 6!=720 \\]

possible linear table permutations.

The actual plan search space is larger when considering binary tree shapes, access paths, join algorithms, parallelism and other physical alternatives.

Real optimisers prune the search space because exhaustively evaluating every possible plan can become expensive.

## **16.3 Left-deep, right-deep and bushy trees**

A bushy plan can independently combine smaller groups before joining the resulting subtrees.

Different engines explore different plan shapes under their optimiser rules and search limits.

## **16.4 Why the written SQL join order is not necessarily the executed order**

```
FROM users u
JOIN orders o
JOIN order_items oi
JOIN products p
```

For reorderable Inner Joins, the optimiser may choose a different physical sequence.

Outer joins, lateral dependencies and other semantic constraints can restrict reordering.

PostgreSQL also provides settings such as `join_collapse_limit` and `geqo_threshold` that influence the search process for suitable queries.

Do not change optimizer search settings globally without understanding the workload consequences.

# **17. Adaptive joins and parallel joins**

## **17.1 SQL Server Adaptive Join**

A traditional compiled plan chooses its join algorithm before execution.

An eligible Adaptive Join can defer the choice between Hash Join and Nested Loops until runtime information about an input becomes available.

Important properties include:

```
AdaptiveThresholdRows
ActualJoinType
EstimatedJoinType
```

This feature is available in eligible SQL Server batch-mode execution scenarios, subject to version, compatibility level and plan requirements.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



It is not an unrestricted mechanism that can replace any join with any other algorithm during execution.

## **17.2 Parallel Hash Join**

A parallel join can distribute processing across multiple workers.

PostgreSQL supports both parallel-aware hash joining with a shared hash-table mechanism and plans where cooperating processes perform separate inner hash builds, depending on the selected plan.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



In SQL Server, inspect exchange operators such as Repartition Streams and Gather Streams.

Parallel processing can reduce elapsed time, but it can also increase total CPU, workspace requirements and synchronization costs.

# **18. Complete worked investigation — SQL Server**

Now we will diagnose a realistic join problem from beginning to end.

## **18.1 Target query**

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT
    u.country_code,
    COUNT_BIG(*) AS total_orders,
    SUM(o.total_amount) AS total_revenue
FROM dbo.users u
JOIN dbo.orders o
    ON o.user_id = u.user_id
WHERE u.tier IN ('premium', 'enterprise')
  AND u.country_code IN ('SG', 'MY')
  AND o.status = 'completed'
GROUP BY u.country_code;

SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

Enable the actual execution plan in SSMS.

Assume:

```
Estimated qualifying users: 300
Actual qualifying users:    150,000
Actual completed orders:    600,000
```

## **18.2 Before optimization**

```
Hash Match (Aggregate)
  Actual Rows: 2

  -> Nested Loops (Inner Join)
       Estimated Rows: 1200
       Actual Rows: 600000

       -> Index Seek: users
            Estimated Rows: 300
            Actual Rows: 150000

       -> Nested Loops
            -> Index Seek: orders
                 Actual Executions: 150000
                 Actual Rows: 1500000

            -> Key Lookup: orders
                 Actual Executions: 1500000
                 Actual Rows: 600000
                 Predicate: status = 'completed'
```

The inner access retrieves ten candidate orders per qualifying user.

Only four orders on average survive the status predicate.

### **Work amplification**

Estimated users

**300**

Actual users

**150,000**

Orders index candidates

**1,500,000**

Key Lookup executions

**1,500,000**

Joined output

**600,000**

Final grouped output

**2**

Logarithmic scale. The large number of lookups is driven by underestimated outer cardinality and noncovering inner access.

Illustrative IO:

```
Table 'users'.
Logical reads: 4200

Table 'orders'.
Logical reads: 5200000

SQL Server Execution Times:
CPU time = 12800 ms
Elapsed time = 18600 ms
```

## **18.3 Root-cause analysis**

There are two separate issues.

First, cardinality estimation is wrong by 500 times.

Second, the inner index does not efficiently provide the status condition and required amount.

These problems amplify each other.

Investigate statistics:

```
SELECT
    s.name,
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

Inspect the actual distribution:

```
SELECT
    tier,
    country_code,
    COUNT_BIG(*) AS user_count
FROM dbo.users
GROUP BY tier, country_code;
```

## **18.4 Candidate fixes**

Update appropriate stale statistics where justified:

```
UPDATE STATISTICS dbo.users;
```

Test a multi-column statistic if suitable:

```
CREATE STATISTICS st_users_tier_country
ON dbo.users (tier, country_code);
```

This provides density information for key prefixes but does not provide arbitrary multi-column frequency histograms.

Create a suitable inner covering index:

```
CREATE INDEX idx_orders_user_status
ON dbo.orders (user_id, status)
INCLUDE (total_amount);
```

Apply changes separately when possible, so you can determine which change produces which effect.

## **18.5 After optimization**

One possible improved strategy remains Nested Loop:

```
Hash Match (Aggregate)

  -> Nested Loops
       Estimated Rows: 580000
       Actual Rows: 600000

       -> Index Seek: users
            Estimated Rows: 145000
            Actual Rows: 150000

       -> Index Seek: idx_orders_user_status
            Actual Executions: 150000
            Actual Rows Read: 600000
            Actual Rows: 600000
```

No ordinary Key Lookup is required.

Another possible strategy is Hash Join:

```
Hash Match (Aggregate)

  -> Hash Match (Inner Join)
       Actual Rows: 600000

       -> Filtered users access
            Actual Rows: 150000

       -> Orders access
            Qualifying completed orders
```

The better strategy must be determined through actual measurement.

| Metric               | Before    | Illustrative optimized Nested Loop |
| -------------------- | --------- | ---------------------------------- |
| User estimate error  | 500×      | 1.03×                              |
| Orders candidates    | 1,500,000 | 600,000                            |
| Key Lookups          | 1,500,000 | 0                                  |
| Orders logical reads | 5,200,000 | 480,000                            |
| CPU time             | 12,800 ms | 1,500 ms                           |
| Elapsed time         | 18,600 ms | 2,100 ms                           |

Illustrative speedup:

\\[ 18,600\div2,100\approx8.86\times \\]

The important observation is that we did not need to force a Hash Join to solve the repeated-access problem.

# **19. Complete worked investigation — PostgreSQL**

## **19.1 Original query**

```
EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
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
GROUP BY u.country_code;
```

## **19.2 Before optimization**

```
HashAggregate
  (actual time=6400..6400.1 rows=2 loops=1)

  Group Key: u.country_code
  Batches: 1  Memory Usage: 24kB

  -> Nested Loop
       (rows=1200)
       (actual time=0.08..6100
        rows=600000 loops=1)

       -> Index Scan on users u
            (rows=300)
            (actual rows=150000 loops=1)

       -> Index Scan using idx_orders_user_id
            on orders o

            (rows=4)
            (actual time=0.010..0.037
             rows=4 loops=150000)

            Index Cond:
              (user_id = u.user_id)

            Filter:
              (status = 'completed')

            Rows Removed by Filter: 6
```

### **Normalize the counters**

\\[ 150,000\times4=600,000 \\]

actual inner output rows.

\\[ 150,000\times6=900,000 \\]

approximately rejected records.

\\[ 150,000\times0.037=5,550\text{ ms} \\]

cumulative inclusive inner execution time.

The immediate expensive operation is the repeated orders Index Scan.

The first substantial estimate error is the users access.

## **19.3 Improve statistics**

```
CREATE STATISTICS st_users_tier_country
    (dependencies, mcv)
ON tier, country_code
FROM users;

ANALYZE users;
```

These extended statistics may help estimate the combined user filters.

They do not guarantee correction of all join-cardinality errors across tables.

## **19.4 Improve inner access**

```
CREATE INDEX idx_orders_user_status
ON orders (user_id, status)
INCLUDE (total_amount);
```

In a disposable test database:

```
VACUUM (ANALYZE) orders;
```

## **19.5 Compare against a Hash Join alternative**

PostgreSQL allows session-local experimentation with planner preferences.

```
BEGIN;

SET LOCAL enable_nestloop = off;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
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
GROUP BY u.country_code;

ROLLBACK;
```

This discourages Nested Loop. It does not guarantee that every possible Nested Loop disappears or that a Hash Join must be selected.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



Potential comparison:

| Metric                          | Original Nested Loop | Improved Nested Loop | Alternative Hash Join |
| ------------------------------- | -------------------- | -------------------- | --------------------- |
| Cumulative repeated lookup time | 5,550 ms             | 1,200 ms             | —                     |
| Join output                     | 600,000              | 600,000              | 600,000               |
| Hash Join batches               | —                    | —                    | 1                     |
| Elapsed time                    | 6,400 ms             | 1,900 ms             | 3,200 ms              |

In this example, the corrected Nested Loop remains faster because the alternative Hash Join reads a much larger orders input.

That is precisely why you should test alternative strategies rather than assume that Hash Join always wins for large results.

# **20. Complete worked investigation — MySQL**

## **20.1 Before optimization**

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
GROUP BY u.country_code;
```

Illustrative plan:

```
-> Aggregate using temporary table

    -> Nested loop inner join
       (cost=9200 rows=1200)
       (actual time=0.10..6400
        rows=600000 loops=1)

        -> Index range scan on u
           (cost=100 rows=300)
           (actual rows=150000 loops=1)

        -> Filter: (o.status = 'completed')
           (actual time=0.012..0.037
            rows=4 loops=150000)

            -> Index lookup on o
               using idx_orders_user_id
               (user_id=u.user_id)
               (actual rows=10 loops=150000)
```

Findings:

```
Outer cardinality error:       500x
Inner executions:          150,000
Candidate order rows:    1,500,000
Output order rows:         600,000
Rejected order rows:       900,000
```

## **20.2 Improve statistics and access**

```
ANALYZE TABLE users, orders;
```

Where appropriate, test histogram creation:

```
ANALYZE TABLE users
UPDATE HISTOGRAM ON tier, country_code
WITH 128 BUCKETS;
```

These histograms describe individual column distributions, not a joint multi-column distribution.

Candidate indexes:

```
CREATE INDEX idx_users_tier_country
ON users (tier, country_code);
```

```
CREATE INDEX idx_orders_user_status
ON orders (user_id, status, total_amount);
```

Check whether equivalent indexes already exist before creating them.

## **20.3 Improved plan**

```
-> Aggregate using temporary table

    -> Nested loop inner join
       (actual rows=600000 loops=1)

        -> Index range scan on u
           using idx_users_tier_country
           (actual rows=150000 loops=1)

        -> Covering index lookup on o
           using idx_orders_user_status

           (user_id=u.user_id,
            status='completed')

           (actual time=0.004..0.009
            rows=4 loops=150000)
```

Cumulative modeled inner work:

\\[ 150,000\times0.009=1,350\text{ ms} \\]

Compared with:

\\[ 150,000\times0.037=5,550\text{ ms} \\]

This is approximately a 75.7% reduction in cumulative inner iterator time.

## **20.4 MySQL optimiser investigation**

Use Optimizer Trace to investigate candidate access paths and join-order decisions.

```
SET optimizer_trace = 'enabled=on';

EXPLAIN FORMAT=JSON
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
GROUP BY u.country_code;

SELECT TRACE
FROM information_schema.OPTIMIZER_TRACE;

SET optimizer_trace = 'enabled=off';
```

Optimizer Trace is an optimisation diagnostic, not an actual operator runtime profiler.

Combine it with EXPLAIN ANALYZE and Performance Schema when investigating production behavior.

# **21. Full six-table anchor-query investigation**

We now return to the primary query from our database internals handbook.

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

This is the original PostgreSQL-style anchor query.

For SQL Server, use `TOP (5)`, `DATEADD(DAY,-90,SYSDATETIME())` and an appropriate `BIT` comparison.

For MySQL, use `NOW() - INTERVAL 90 DAY`.

## **21.1 Illustrative execution plan**

One possible conceptual join order, not a captured engine plan. Hash build/probe choices are omitted here to emphasize the row funnel.

## **21.2 Why each join might be selected**

| Join stage            | Input and output assumptions | Potential algorithm | Reason                                              |
| --------------------- | ---------------------------- | ------------------- | --------------------------------------------------- |
| Users → Orders        | 150K → 600K                  | Index Nested Loop   | Selective users and indexed order access            |
| Orders → Items        | 600K → 1.8M                  | Index Nested Loop   | Foreign-key index and moderate matches per order    |
| Items → Products      | 1.8M → 1.8M                  | Hash Join           | Repeated product matching against smaller dimension |
| Products → Categories | 1.8M → 1.8M                  | Hash Join           | Very small categories build input                   |
| Items → Reviews       | 1.8M → 72M                   | Hash Join           | Large equality join, but severe fan-out             |

The choices are illustrative. The actual optimiser may choose a different order, different build inputs or different algorithms.

## **21.3 Identify the fundamental problem**

The reviews join amplifies the intermediate result:

\\[ 72,000,000\div1,800,000=40\times \\]

This is not necessarily caused by a bad join algorithm.

The join relationship itself requires each matching order item to be combined with every review for that product.

Changing Nested Loop to Hash Join does not eliminate that requirement.

## **21.4 Result-preserving optimization through algebraic factorization**

Can we reduce the intermediate rows without changing the original query's intended mathematical result?

Yes, under suitable data types and semantics, by aggregating reviews at the product level first.

Define:

```
review_count = COUNT(*)
rating_count = COUNT(rating)
rating_sum   = SUM(rating)
```

Then for each order item:

```
Original repeated revenue
= item_revenue × review_count
```

The original rating average becomes:

```
SUM(rating_sum per matching item)
--------------------------------
SUM(rating_count per matching item)
```

A PostgreSQL-style rewrite:

```
WITH review_stats AS (
    SELECT
        product_id,
        COUNT(*) AS review_count,
        COUNT(rating) AS rating_count,
        SUM(rating::numeric) AS rating_sum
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

HAVING
    SUM(rs.rating_sum)
        / NULLIF(SUM(rs.rating_count), 0) > 4.0

ORDER BY total_revenue DESC
LIMIT 5;
```

This preserves the original review-weighted revenue and rating-average mathematics rather than silently replacing the business metric.

`COUNT(*)` and `COUNT(rating)` are intentionally different so that nullable ratings are handled appropriately.

Validate numeric precision, overflow, rounding and aggregate result types for your database. Also use a deterministic secondary sort key when exact top-five comparison must account for tied revenues.

## **21.5 Why this can improve performance**

### **Intermediate row reduction**

Original reviews join

**72,000,000**



Reviews pre-aggregated by product

**1,800,000**



Join output reduction

# **97.5%**

Fewer intermediate rows

# **40×**

Assumes every qualifying item has reviews. The review aggregation itself still has a cost and may read all 20 million reviews unless further valid filtering is applied.

The final join can now match each order item to at most one product-level review summary.

This reduces downstream aggregation work and potentially memory requirements.

It is a relational optimization rather than simply an index optimization.

## **21.6 Business-correctness optimization**

The original query has a likely business defect.

Revenue should normally count each sold item once, rather than multiply it by the number of reviews.

If the intended requirements are:

```
Revenue:
    Sum actual sold-item revenue.

Rating:
    Average review rating for products sold
    in the selected category.

Unique buyers:
    Count distinct qualifying users.
```

Then sales and ratings should be aggregated independently.

A robust conceptual structure is:

```
Qualifying sales
    |
    +-- Aggregate sales by category
    |      revenue
    |      distinct buyers
    |      distinct products
    |
    +-- Identify distinct sold products
           |
        Join reviews
           |
        Aggregate ratings by category

Join category-level sales and ratings
              |
        HAVING / ORDER / TOP 5
```

This changes the original metric semantics intentionally.

Before deploying the corrected query, confirm whether unrated products should contribute to sales totals and whether ratings should be review-weighted, product-weighted or sales-weighted.

These definitions produce different results.

**A faster query that calculates the wrong financial metric is not a successful optimization.**

# **22. Advanced join anti-patterns and fixes**

| Anti-pattern                     | Execution-plan symptom             | Candidate correction                           |
| -------------------------------- | ---------------------------------- | ---------------------------------------------- |
| Missing foreign-key index        | Repeated inner scans               | Appropriate join-column index                  |
| Incorrect outer cardinality      | Excessive Nested Loop executions   | Statistics and parameter investigation         |
| Noncovering inner access         | Millions of Key Lookups            | Covering index                                 |
| Wide build rows                  | Large hash memory consumption      | Remove unnecessary retained values             |
| Oversized build relation         | Hash spills                        | Reduce build input where logically valid       |
| Duplicate-heavy joins            | Large join fan-out                 | Review cardinality and query semantics         |
| Unnecessary DISTINCT             | Large Sort or Aggregate above join | EXISTS where equivalent                        |
| Functions on join columns        | Lost index navigation              | Compatible searchable expressions              |
| Implicit join-key conversion     | Scans or poor estimates            | Align data types                               |
| Missing join predicate           | Cartesian row explosion            | Correct relationship                           |
| Unnecessary sorting              | Expensive Merge Join inputs        | Ordered access or different algorithm          |
| Forced join strategy             | Regression for other parameters    | Measure representative workload                |
| Filtering outer join incorrectly | Unexpected inner join semantics    | Place predicates according to row preservation |

## **22.1 Function on join key**

Problematic example:

```
SELECT
    u.user_id,
    o.order_id
FROM users u
JOIN orders o
    ON CAST(u.user_id AS VARCHAR(30))
       = CAST(o.user_id AS VARCHAR(30));
```

This adds unnecessary conversions and can interfere with index navigation and estimation.

When both columns are compatible numeric identifiers:

```
SELECT
    u.user_id,
    o.order_id
FROM users u
JOIN orders o
    ON u.user_id = o.user_id;
```

The correct fix is usually schema-level type consistency.

Do not assume the numeric rewrite is equivalent if the original business relationship intentionally used string representations with different semantics.

## **22.2 Missing join condition**

```
SELECT
    u.user_id,
    o.order_id
FROM users u
CROSS JOIN orders o;
```

Output cardinality:

\\[ 5,000,000\times50,000,000 =250,000,000,000,000 \\]

That is 250 trillion combinations.

At an assumed 32 bytes of output payload per row:

\\[ 250\times10^{12}\times32 =8\times10^{15}\text{ bytes} \\]

Approximately eight petabytes of theoretical output payload.

The best join algorithm cannot make an accidentally requested Cartesian product inexpensive.

# **23. Practical laboratories**

The following experiments reuse the existing schema and can be performed in a disposable development database.

They are implementation exercises, not a knowledge assessment.

Do not run the production-scale examples indiscriminately against a live database.

## **Laboratory 01 — Reproduce a small Index Nested Loop**

**Objective:** Understand why Nested Loop is excellent for selective OLTP access.

```
SELECT
    u.user_id,
    o.order_id,
    o.total_amount
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.user_id IN (101, 102, 103);
```

Create an appropriate join-column index if one does not exist:

```
CREATE INDEX idx_orders_user_id
ON orders (user_id);
```

Capture the actual plan.

Expected characteristics:

| Metric                     | Expected behavior     |
| -------------------------- | --------------------- |
| Outer rows                 | Small                 |
| Inner executions           | Small                 |
| Inner access               | Targeted index access |
| First-row latency          | Low                   |
| Hash workspace requirement | None for the join     |

Record whether your optimiser actually selects Nested Loop.

## **Laboratory 02 — Observe the join selection tipping point**

Run:

```
SELECT
    u.user_id,
    o.order_id
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.user_id BETWEEN 1000 AND 1100;
```

Then increase the upper boundary:

```
1100
2000
10000
100000
1000000
```

Record:

| Upper boundary | Outer rows | Join algorithm | Inner executions | Runtime |
| -------------- | ---------- | -------------- | ---------------- | ------- |
| 1,100          |            |                |                  |         |
| 2,000          |            |                |                  |         |
| 10,000         |            |                |                  |         |
| 100,000        |            |                |                  |         |
| 1,000,000      |            |                |                  |         |

The objective is to observe whether the optimiser switches between Nested Loop, Hash Join and, where supported, Merge Join.

The transition point is not expected to be identical across engines.

## **Laboratory 03 — Compare join algorithms in SQL Server**

Use an identical query for each experiment.

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT COUNT_BIG(*)
FROM dbo.users u
JOIN dbo.orders o
    ON o.user_id = u.user_id
WHERE u.country_code = 'SG'
  AND o.status = 'completed'
OPTION (LOOP JOIN);
```

Repeat with:

```
OPTION (HASH JOIN);
```

And:

```
OPTION (MERGE JOIN);
```

These are alternatives to the final OPTION clause, not additional statements.

Query-level hints constrain the allowed join strategies and should only be used for controlled experimentation here.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Compare:

| Measurement      | Nested Loop | Hash Join | Merge Join |
| ---------------- | ----------- | --------- | ---------- |
| Result count     |             |           |            |
| Logical reads    |             |           |            |
| CPU time         |             |           |            |
| Elapsed time     |             |           |            |
| Memory grant     |             |           |            |
| Spill warnings   |             |           |            |
| Inner executions |             |           |            |

A forced plan may fail to compile if no valid plan satisfies the restrictions.

Restore ordinary unhinted execution after the experiment.

## **Laboratory 04 — Compare join algorithms in PostgreSQL**

Start with:

```
BEGIN;

SET LOCAL enable_hashjoin = off;
SET LOCAL enable_mergejoin = off;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT COUNT(*)
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.country_code = 'SG'
  AND o.status = 'completed';

ROLLBACK;
```

For a Hash Join experiment:

```
BEGIN;

SET LOCAL enable_nestloop = off;
SET LOCAL enable_mergejoin = off;

-- Execute the same EXPLAIN ANALYZE query.

ROLLBACK;
```

For a Merge Join experiment:

```
BEGIN;

SET LOCAL enable_nestloop = off;
SET LOCAL enable_hashjoin = off;

-- Execute the same EXPLAIN ANALYZE query.

ROLLBACK;
```

These settings influence planner choices rather than representing unconditional guarantees.

Inspect the actual plan selected in each experiment.

## **Laboratory 05 — Compare Hash Join availability in MySQL**

Capture the original plan.

```
EXPLAIN ANALYZE
SELECT COUNT(*)
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.country_code = 'SG'
  AND o.status = 'completed';
```

Save the current optimizer configuration:

```
SET @old_optimizer_switch =
    @@SESSION.optimizer_switch;
```

Disable hash-join use through the relevant MySQL 8.4 switch:

```
SET SESSION optimizer_switch =
    'block_nested_loop=off';
```

Re-run the same query.

Then:

```
SET SESSION optimizer_switch =
    'block_nested_loop=on';
```

Re-run the query again.

Finally restore the original setting:

```
SET SESSION optimizer_switch =
    @old_optimizer_switch;
```

Enabling the option permits applicable Hash Join strategies but does not guarantee that one is selected.

Compare actual iterator counts, timing and examined-row metrics.

## **Laboratory 06 — Reproduce PostgreSQL hash spills**

Use a sufficiently large test dataset.

```
BEGIN;

SET LOCAL work_mem = '1MB';
SET LOCAL hash_mem_multiplier = 1.0;

SET LOCAL enable_nestloop = off;
SET LOCAL enable_mergejoin = off;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    COUNT(*)
FROM users u
JOIN orders o
    ON o.user_id = u.user_id;

ROLLBACK;
```

Repeat with:

```
SET LOCAL work_mem = '64MB';
```

inside a new transaction using the same remaining settings and query.

Record:

| Metric              | Low memory | Higher memory |
| ------------------- | ---------- | ------------- |
| Build input rows    |            |               |
| Buckets             |            |               |
| Batches             |            |               |
| Memory Usage        |            |               |
| Temp blocks read    |            |               |
| Temp blocks written |            |               |
| Elapsed time        |            |               |

Do not expect spills if the actual build input is small enough to fit in memory.

## **Laboratory 07 — Observe Merge Join sorting costs**

SQL Server or PostgreSQL.

Use:

```
SELECT
    u.user_id,
    o.order_id
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.user_id BETWEEN 1000 AND 100000;
```

First, investigate a Merge Join alternative without an appropriate ordered access path on `orders.user_id`.

Then create:

PostgreSQL:

```
CREATE INDEX idx_orders_merge_user
ON orders (user_id)
INCLUDE (order_id);
```

SQL Server:

```
CREATE INDEX idx_orders_merge_user
ON dbo.orders (user_id)
INCLUDE (order_id);
```

The included order ID may be redundant in SQL Server if it is the clustered key.

Compare the Merge Join plans before and after adding the index.

Expected learning outcome: sorted access can eliminate explicit sorting, but the total access cost must still be compared with alternative plans.

## **Laboratory 08 — Investigate Memoize**

PostgreSQL only.

```
BEGIN;

SET LOCAL enable_hashjoin = off;
SET LOCAL enable_mergejoin = off;
SET LOCAL enable_memoize = on;

EXPLAIN (ANALYZE, BUFFERS)
SELECT
    o.order_id,
    u.email
FROM orders o
JOIN users u
    ON u.user_id = o.user_id
WHERE o.status = 'completed';

ROLLBACK;
```

Repeat with:

```
SET LOCAL enable_memoize = off;
```

inside a new transaction.

Compare:

```
Inner Index Scan loops
Memoize hits
Memoize misses
Evictions
Memory Usage
Buffer activity
Execution Time
```

This laboratory works best when many outer order records reference a relatively small set of distinct users.

## **Laboratory 09 — EXISTS vs JOIN DISTINCT**

Baseline:

```
SELECT DISTINCT
    u.user_id
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE o.status = 'completed';
```

Alternative:

```
SELECT
    u.user_id
FROM users u
WHERE EXISTS (
    SELECT 1
    FROM orders o
    WHERE o.user_id = u.user_id
      AND o.status = 'completed'
);
```

Assuming `users.user_id` is unique, compare the result sets and actual plans.

Candidate index:

```
CREATE INDEX idx_orders_user_status
ON orders (user_id, status);
```

Observe whether the database can use a Semi Join or already transforms the original expression into an equivalent efficient strategy.

## **Laboratory 10 — Measure join fan-out without generating the full join**

Rather than constructing a potentially huge item-review result, compute the expected number of combinations through grouped counts.

```
WITH item_counts AS (
    SELECT
        product_id,
        COUNT(*) AS item_count
    FROM order_items
    GROUP BY product_id
),
review_counts AS (
    SELECT
        product_id,
        COUNT(*) AS review_count
    FROM reviews
    GROUP BY product_id
)
SELECT
    i.product_id,
    i.item_count,
    r.review_count,
    CAST(i.item_count AS DECIMAL(38,0))
        * r.review_count AS expected_join_rows
FROM item_counts i
JOIN review_counts r
    ON r.product_id = i.product_id
ORDER BY expected_join_rows DESC;
```

For SQL Server on very large groups, use `COUNT_BIG(*)` where needed.

This computes the theoretical join cardinality per product without materializing every matching pair.

Compare the calculated counts with an actual join restricted to a few products.

# **24. Production join troubleshooting workflow**

When you encounter a slow join, follow this investigation sequence.

1

**Identify logical join semantics**

Inner, outer, semi, anti or many-to-many.

2

**Inspect both input cardinalities**

Estimated rows, actual rows and retained row widths.

3

**Measure join output**

Determine whether output growth is expected.

4

**Identify the physical algorithm**

Nested Loop, Hash Join, Merge Join or engine-specific variant.

5

**Inspect algorithm-specific counters**

Loops, lookups, hash batches, memory grants, sorting and spills.

6

**Locate the first estimation error**

Separate the original cause from downstream consequences.

7

**Compare alternative strategies**

Use controlled experiments, not permanent blind hints.

8

**Apply a targeted correction**

Statistics, index design, join order or relational transformation.

9

**Verify correctness and resources**

Compare results, CPU, I/O, memory and elapsed time.

10

**Validate the production workload**

Measure percentiles, concurrency, throughput and regressions.

## **24.1 Root-cause decision matrix**

| Observation                                   | Investigate                                    |
| --------------------------------------------- | ---------------------------------------------- |
| Nested Loop with enormous execution count     | Outer cardinality and inner access             |
| Accurate outer estimate but expensive loops   | Covering indexes or alternative algorithm      |
| Hash Join with multiple PostgreSQL batches    | Memory, build size and estimates               |
| SQL Server Hash Match spill                   | Grant size, build rows and tempdb activity     |
| MySQL large hash operation with storage waits | Join buffer and applicable I/O instrumentation |
| Merge Join with expensive Sort children       | Ordered input paths                            |
| Many-to-many Merge Join                       | Duplicate-key group size                       |
| All algorithms produce enormous output        | Logical join relationship                      |
| Join cardinality much larger than estimated   | Skew, correlation and statistics               |
| One parallel worker receives most rows        | Join-key distribution and exchange skew        |
| Low CPU but high elapsed time                 | Blocking, storage or memory waits              |
| High estimated cost but little actual work    | Do not optimize based on cost percentage alone |

# **25. Connecting join algorithms to latency percentiles**

A Nested Loop plan can be excellent for 95% of users while performing poorly for a small number of high-volume users.

A Hash Join can be fast when workspace memory is available but slow when concurrent workloads cause spilling or memory-grant waits.

Merge Join can be efficient with ordered inputs but regress when an access-path change introduces large Sort operators.

Before join optimization

After join optimization

0 ms5K ms10K ms15K ms20K msp50p75p95p99

| Percentile | Before    | After  |
| ---------- | --------- | ------ |
| p50        | 18 ms     | 15 ms  |
| p75        | 45 ms     | 28 ms  |
| p95        | 1,800 ms  | 160 ms |
| p99        | 18,600 ms | 850 ms |

These hypothetical numbers illustrate how correcting parameter-sensitive join costs can improve tail latency much more dramatically than median latency.

Production validation must also consider throughput and concurrency.

For example, increasing every Hash Join's memory allowance might improve isolated query benchmarks while reducing the number of queries that can execute concurrently.

Optimize the workload, not just one execution.

# **26. Lesson 04 — Reference cheat sheet**

## **Join algorithm comparison**

| Property               | Nested Loop                 | Hash Join             | Merge Join                                  |
| ---------------------- | --------------------------- | --------------------- | ------------------------------------------- |
| Primary mechanism      | Repeated inner access       | Build and probe       | Ordered stream matching                     |
| Small selective input  | Excellent                   | Sometimes unnecessary | Sometimes unnecessary                       |
| Large equality join    | Depends on access           | Often excellent       | Excellent if ordered                        |
| Workspace memory       | Usually low for basic join  | Potentially high      | Usually lower if inputs are already ordered |
| Requires sorted inputs | No                          | No                    | Yes                                         |
| Requires index         | No, but often benefits      | No                    | No, but ordering helps                      |
| Startup latency        | Usually low                 | Build phase           | Depends on sorting                          |
| Spill risk             | Related operators may spill | Hash partitions       | Sorting or duplicate handling               |
| Main danger            | Repeated work               | Memory and skew       | Sorting and duplicate groups                |

## **Essential calculations**

| Calculation                   | Formula                                                    |
| ----------------------------- | ---------------------------------------------------------- |
| Naive Nested Loop comparisons | Outer rows × inner rows                                    |
| Indexed inner work            | Outer rows × average inner cost                            |
| Cumulative iterator time      | Average time × loops                                       |
| Join output amplification     | Join output / driving input                                |
| Cardinality Q-error           | max(actual / estimated, estimated / actual)                |
| Equijoin output               | Sum of matching key frequency products                     |
| Approximate hash memory       | Build rows × retained width and overhead + bucket overhead |
| Temporary block volume        | Temp block accesses × block size                           |
| Memoize hit ratio             | Hits / (hits + misses)                                     |
| Speedup                       | Original time / improved time                              |

## **What to inspect for each algorithm**

**Nested Loop**

Outer rows · Inner executions · Inner access predicates · Lookup count · Rows read · Rebinds and rewinds · Memoize or spool effectiveness

Primary question: How much work is being repeated?

**Hash Join**

Build rows · Probe rows · Retained width · Hash conditions · Memory · Batches · Spill warnings · Data skew

Primary question: How large is the hash table, and does it fit in the available workspace?

**Merge Join**

Input ordering · Sort children · Merge conditions · Duplicate-key groups · Residual predicates · Temporary work

Primary question: How expensive is it to obtain and process the ordered inputs?

## **Seven rules to remember**

1. Nested Loop is not inherently slow.
2. Hash Join is not inherently fast.
3. Merge Join is not necessarily expensive.
4. Cardinality estimation errors frequently cause inappropriate algorithm selection.
5. Large join output cannot always be solved by changing the algorithm.
6. Memory spills are symptoms whose underlying causes must be investigated.
7. Correctness, total resource consumption and representative workload latency determine whether an optimization succeeds.

# **27. Official technical references**

| Engine     | Documentation                                                                                                                                                                  |
| ---------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| SQL Server | [Join algorithms](https://learn.microsoft.com/en-us/sql/relational-databases/performance/joins?utm_source=chatgpt.com)                                                         |
| SQL Server | [Logical and physical Showplan operators](https://learn.microsoft.com/en-us/sql/relational-databases/showplan-logical-and-physical-operators-reference?utm_source=chatgpt.com) |
| SQL Server | [Join hints](https://learn.microsoft.com/en-us/sql/t-sql/queries/hints-transact-sql-join?utm_source=chatgpt.com)                                                               |
| SQL Server | [Hash warning events](https://learn.microsoft.com/en-us/sql/relational-databases/event-classes/hash-warning-event-class?utm_source=chatgpt.com)                                |
| PostgreSQL | [Using EXPLAIN](https://www.postgresql.org/docs/18/using-explain.html?utm_source=chatgpt.com)                                                                                  |
| PostgreSQL | [Planner and optimiser](https://www.postgresql.org/docs/18/planner-optimizer.html?utm_source=chatgpt.com)                                                                      |
| PostgreSQL | [Query planning configuration](https://www.postgresql.org/docs/18/runtime-config-query.html?utm_source=chatgpt.com)                                                            |
| PostgreSQL | [Parallel plans](https://www.postgresql.org/docs/18/parallel-plans.html?utm_source=chatgpt.com)                                                                                |
| MySQL      | [Hash Join optimization](https://dev.mysql.com/doc/refman/8.4/en/hash-joins.html?utm_source=chatgpt.com)                                                                       |
| MySQL      | [Nested Loop algorithms](https://dev.mysql.com/doc/refman/8.4/en/nested-loop-joins.html?utm_source=chatgpt.com)                                                                |
| MySQL      | [Batched Key Access](https://dev.mysql.com/doc/refman/8.4/en/bnl-bka-optimization.html?utm_source=chatgpt.com)                                                                 |
| MySQL      | [Server system variables](https://dev.mysql.com/doc/refman/8.4/en/server-system-variables.html?utm_source=chatgpt.com)                                                         |

**Validation scope:** The lesson primarily uses SQL Server rowstore and supported batch-mode features, PostgreSQL 18, and MySQL 8.4 InnoDB. The technical mechanisms are grounded in official documentation. The execution plans, performance numbers, memory models and expected laboratory outcomes are illustrative, not measurements obtained from live instances of these engines.

# **Next lesson — Lesson 05**

## **Sort, Aggregate, DISTINCT & Window Function Operators**

We have now covered the operators that retrieve data and the algorithms that combine relational inputs.

The next lesson focuses on what the database does after those records have been retrieved and joined.

**Sort**

Ordering, top-N and external sorting.

**Aggregate**

Hash aggregation and stream aggregation.

**DISTINCT**

Duplicate elimination and distinct counting.

**Window Functions**

Partitioning, ordering and frame processing.

The next lesson will cover:

| Topic                  | Deep-dive focus                                            |
| ---------------------- | ---------------------------------------------------------- |
| Sort                   | Quicksort, external merge sort and disk spills             |
| Top-N Sort             | Efficient ranking and early termination limitations        |
| Incremental Sort       | Exploiting partially ordered inputs                        |
| Hash Aggregate         | Group hash tables, memory and batching                     |
| Stream Aggregate       | Ordered group processing                                   |
| Scalar Aggregate       | COUNT, SUM, AVG, MIN and MAX                               |
| DISTINCT               | Hash-based and sort-based duplicate elimination            |
| COUNT(DISTINCT)        | Cardinality and memory challenges                          |
| Window Aggregate       | Physical window-processing operators                       |
| ROW_NUMBER / RANK      | Partitioning and ordering costs                            |
| LAG / LEAD             | Offset-based row access                                    |
| Window Frames          | ROWS, RANGE and frame buffering                            |
| Partial aggregation    | Reducing parallel data movement                            |
| Memory grants          | Sort and aggregate workspace requirements                  |
| Anchor query           | Investigating its expensive aggregation and ranking stages |
| Practical laboratories | Actual plan comparisons across all three engines           |

Start Lesson 05&#x20;
