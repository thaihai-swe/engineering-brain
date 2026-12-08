---
status: learning
tags: [databases, query-profiler, physical-operators]
updated: 2026-12
---

# **Lesson 03 — Physical Access Operators: Scan, Seek, Lookup & Bitmap**

Phase 2 — Physical Operator Mastery · Database Performance Engineering

In Lesson 01, we learned how databases generate execution plans. In Lesson 02, we learned how to read plan trees, trace row counts, interpret operator timings and calculate repeated execution costs.

Now we will investigate the operators responsible for retrieving data from storage.

This is one of the most important subjects in database performance engineering because almost every execution plan begins with an access operator.

By the end of this lesson, you should be able to explain **why the optimiser chooses a particular access method, how that method interacts with storage, how much work it actually performs, and whether an alternative would be more efficient.**

We will continue using SQL Server (MSSQL), PostgreSQL and MySQL, with the existing e-commerce database schema.

## **Lesson roadmap**

| Section | Topic                                                |
| ------- | ---------------------------------------------------- |
| 01      | Understanding physical data access                   |
| 02      | Pages, storage and buffer cache                      |
| 03      | Table Scan and Sequential Scan                       |
| 04      | Clustered Index Scan                                 |
| 05      | Index Seek                                           |
| 06      | Index Scan                                           |
| 07      | Key Lookup and RID Lookup                            |
| 08      | Covering Index and Index Only Scan                   |
| 09      | Bitmap Index Scan and Bitmap Heap Scan               |
| 10      | MySQL Index Merge                                    |
| 11      | Seek vs Scan tipping point                           |
| 12      | SARGability and predicate analysis                   |
| 13      | Logical reads, physical reads and read amplification |
| 14      | Complete cross-database execution plan investigation |
| 15      | Advanced access-path diagnostics                     |
| 16      | Practical laboratories                               |
| 17      | Production troubleshooting and reference cheat sheet |

All execution plans and performance numbers below are constructed teaching examples unless otherwise stated. They are intended to explain actual engine behavior without pretending to be measured production benchmarks.

# **1. Understanding physical data access**

## **1.1 What is an access method?**

An access method is the mechanism a database uses to locate and retrieve records from a table or index.

Consider:

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Our existing database contains:

| Table       | Number of rows |
| ----------- | -------------- |
| users       | 5,000,000      |
| products    | 500,000        |
| orders      | 50,000,000     |
| order_items | 150,000,000    |
| reviews     | 20,000,000     |
| categories  | 5,000          |

The database has several possible strategies for accessing the `orders` table.

### **Four fundamental access strategies**

Each rectangle represents a storage page. These strategies differ in how they locate pages and retrieve candidate records.

All these strategies can potentially produce the same result.

However, they differ significantly in:

- Number of pages accessed.
- Number of records examined.
- Random versus sequential access.
- CPU processing.
- Memory requirements.
- Base-table lookups.
- First-row and total execution latency.

The optimiser's responsibility is to choose a strategy that is expected to minimize overall execution cost.

## **1.2 Cross-database access operator terminology**

| Access method          | SQL Server                            | PostgreSQL                                | MySQL                                 |
| ---------------------- | ------------------------------------- | ----------------------------------------- | ------------------------------------- |
| Full table access      | Table Scan                            | Seq Scan                                  | Table scan / `ALL`                    |
| Clustered table access | Clustered Index Scan                  | No equivalent maintained clustered index  | InnoDB clustered index scan           |
| Targeted index access  | Index Seek                            | Index Scan with Index Cond                | `ref`, `range`, `const`, index lookup |
| Full index traversal   | Index Scan                            | Index Scan without restrictive conditions | `index`                               |
| Covering access        | Covering Index Seek/Scan              | Index Only Scan                           | Covering index lookup/scan            |
| Base-table retrieval   | Key Lookup / RID Lookup               | Heap tuple access                         | Secondary-to-clustered index lookup   |
| Bitmap-based access    | Bitmap filtering, different mechanism | Bitmap Index Scan + Bitmap Heap Scan      | No direct equivalent                  |
| Combining indexes      | Index intersection/union strategies   | BitmapAnd / BitmapOr                      | `index_merge`                         |
| Partition access       | Partition elimination                 | Partition pruning                         | Partition pruning                     |

These are conceptual mappings. Do not assume that operators with similar purposes have identical internal implementations.

**Important:** PostgreSQL's `Index Scan` can perform targeted index access comparable to a SQL Server Index Seek. It does not necessarily mean the entire index is scanned.

# **2. Pages, storage and the buffer cache**

Before we can understand an Index Seek or Table Scan, we must understand what the database actually reads.

Databases generally do not retrieve individual records directly from storage. They retrieve pages containing records.

## **2.1 A page is the fundamental unit of storage access**

| Database     | Default data page size |
| ------------ | ---------------------- |
| SQL Server   | 8 KiB                  |
| PostgreSQL   | 8 KiB                  |
| MySQL InnoDB | 16 KiB                 |

PostgreSQL and InnoDB support alternative page sizes through specific build or instance configuration choices.

A simplified data page looks like this:

### **Internal structure of a data page**

Conceptual slotted-page layout. Actual headers, tuple formats and page directories differ by database engine.

When the database needs order `10003`, it generally accesses the page containing that record.

Other records on the same page may become available in memory at the same time.

This explains why data locality is so important.

## **2.2 Estimating the number of pages**

Assume:

```
orders table:       50,000,000 rows
Average row size:   160 bytes
Page size:          8,192 bytes
Usable page space:  approximately 7,200 bytes
```

Approximate rows per page:

\\[ \frac{7200}{160}=45 \\]

Approximate number of pages:

\\[ \left\lceil\frac{50,000,000}{45}\right\rceil =1,111,112 \\]

Approximate allocated page volume:

\\[ 1,111,112\times8192\approx9.10\text{ GB} \\]

A full table scan could therefore involve approximately 9 GB of page data.

Real table size will also depend on tuple overhead, page utilization, compression, variable-length columns, row versions and off-page storage.

## **2.3 Logical reads vs physical reads**

A logical page access represents the database accessing a page through its buffer-management system.

A physical read generally represents a page being brought in from a lower storage layer, according to engine-specific counters.

PostgreSQL shared-buffer misses, for example, may still be satisfied by the operating system's filesystem cache.

### **A critical misconception**

```
Physical reads = 0
```

does not mean that a query is efficient.

A query could perform five million cached page accesses, consume several seconds of CPU and produce unnecessary contention without performing any physical storage reads.

Always investigate logical work as well as physical I/O.

## **2.4 Sequential access vs random access**

**Sequential access**

**Random access**

Sequential or locality-friendly access can benefit from read-ahead, larger I/O requests and better cache behavior.

Random access can involve many separate requests, repeated B-tree traversals and scattered data pages.

NVMe SSDs reduce the cost difference compared with traditional hard disks, but locality, request overhead and caching still matter.

This is one of the reasons a full scan can outperform a large number of index lookups.

# **3. Table Scan and Sequential Scan**

## **3.1 What is a full table scan?**

A full table scan reads the relevant table storage and evaluates the query predicates against its records.

Consider:

```
SELECT order_id, total_amount
FROM orders
WHERE status = 'completed';
```

Assume:

```
Total orders:       50,000,000
Completed orders:   35,000,000
Selectivity:        70%
```

The query returns a large proportion of the table.

Using a full scan may be the most efficient strategy.

Qualifying record

Rejected record

A scan can also terminate early when an upstream operator no longer needs rows, such as a `LIMIT` or `TOP` without a blocking operation.

A Table Scan operator does not prove that every row was actually consumed.

## **3.2 PostgreSQL Sequential Scan**

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT order_id, total_amount
FROM orders
WHERE status = 'completed';
```

Illustrative output:

```
Seq Scan on orders
  (cost=0.00..1736112.00 rows=34800000 width=16)
  (actual time=0.050..9200.000
   rows=35000000 loops=1)

  Filter: (status = 'completed')
  Rows Removed by Filter: 15000000

  Buffers:
    shared hit=711112
    read=400000

Planning Time: 0.300 ms
Execution Time: 10200.000 ms
```

### **Interpretation**

| Metric                 | Value        |
| ---------------------- | ------------ |
| Estimated output       | 34,800,000   |
| Actual output          | 35,000,000   |
| Rows rejected          | 15,000,000   |
| Candidate rows         | 50,000,000   |
| Shared-buffer accesses | 1,111,112    |
| Total execution time   | 10.2 seconds |

Cardinality error:

\\[ 35,000,000\div34,800,000\approx1.006 \\]

Read amplification:

\\[ 50,000,000\div35,000,000\approx1.43 \\]

For a query returning 70% of the table, examining the table once is reasonable.

Do not attempt to eliminate this scan simply because it is a scan.

## **3.3 SQL Server Table Scan**

SQL Server uses a `Table Scan` operator when scanning a heap, which is a rowstore table without a clustered index.

Simplified plan:

```
SELECT
  |
Table Scan
  Object: dbo.orders
  Predicate: status = 'completed'
```

Important properties:

```
Physical Operation: Table Scan
Actual Number of Rows: 35000000
Actual Number of Rows Read: 50000000
Actual Number of Executions: 1
```

Capture I/O and CPU usage:

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT order_id, total_amount
FROM dbo.orders
WHERE status = 'completed';

SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

A scan of a clustered rowstore table will instead commonly appear as `Clustered Index Scan`.

## **3.4 MySQL full table scan**

```
EXPLAIN
SELECT order_id, total_amount
FROM orders
WHERE status = 'completed';
```

Possible traditional EXPLAIN output:

| table  | type | key  | rows       | filtered | Extra       |
| ------ | ---- | ---- | ---------- | -------- | ----------- |
| orders | ALL  | NULL | 50,000,000 | 70.00    | Using where |

Interpretation:

- `ALL`: Full table access.
- `key = NULL`: No index selected for this access path.
- `rows`: Estimated records examined.
- `filtered`: Estimated percentage surviving applicable table conditions.
- `Using where`: Additional filtering is applied.

Expected output:

\\[ 50,000,000\times0.70=35,000,000 \\]

MySQL's classic `rows` and `filtered` fields are estimates, not actual runtime counts.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



Use actual instrumentation:

```
EXPLAIN ANALYZE
SELECT order_id, total_amount
FROM orders
WHERE status = 'completed';
```

```
-> Filter: (orders.status = 'completed')
   (actual time=0.05..11000
    rows=35000000 loops=1)

    -> Table scan on orders
       (actual time=0.03..8500
        rows=50000000 loops=1)
```

## **3.5 When a full scan is a good choice**

| Good reason                            | Explanation                                |
| -------------------------------------- | ------------------------------------------ |
| Large proportion of rows required      | Random row lookups may cost more           |
| Small table                            | Index traversal may provide little benefit |
| Analytical aggregation                 | Most data must be processed                |
| Efficient parallel scan                | Multiple workers can divide scan work      |
| No restrictive predicate               | Most records are logically required        |
| Narrow covering index scan unavailable | Base-table access may be necessary         |

## **3.6 When a full scan is a red flag**

Suppose the same 50-million-row table is queried as follows:

```
SELECT order_id, total_amount
FROM orders
WHERE order_id = 10001;
```

Execution plan:

```
Seq Scan on orders
  (actual rows=1 loops=1)

  Filter: (order_id = 10001)
  Rows Removed by Filter: 49999999
```

Here, the database examined 50 million records to return one.

If `order_id` is intended to be a primary key but the plan performs a full scan, investigate whether the index actually exists, whether a conversion or expression prevents efficient use, and whether the observed plan corresponds to the intended table and parameter.

An appropriate B-tree access path should normally make this type of equality lookup much cheaper.

# **4. Clustered Index Scan**

## **4.1 What does clustered mean?**

The term clustered has different meanings across database engines.

In a SQL Server clustered rowstore B-tree, leaf-level pages contain the table records.

In MySQL InnoDB, table records are stored in the clustered index, typically organized by the primary key.

PostgreSQL normally stores table records in separate heap storage. Its `CLUSTER` command physically reorganizes a table using an index, but does not continuously maintain that ordering after subsequent modifications.

### **Clustered B-tree structure**

The B-tree maintains logical key ordering. That does not guarantee that all leaf pages occupy consecutive physical storage locations.

Page splits, allocations and fragmentation can affect locality.

## **4.2 SQL Server Clustered Index Scan**

Assume:

```
-- Example table storage design
CREATE UNIQUE CLUSTERED INDEX
    CX_orders_order_id
ON dbo.orders (order_id);
```

This statement is only appropriate if the table does not already have a clustered index and its primary-key design permits it.

Query:

```
SELECT order_id, total_amount
FROM dbo.orders
WHERE status = 'completed';
```

Possible plan:

```
Clustered Index Scan
  Object: dbo.orders.CX_orders_order_id

  Predicate:
    status = 'completed'

  Actual Number of Rows Read:
    50000000

  Actual Number of Rows:
    35000000
```

The database traverses the clustered index's leaf-level records rather than performing a targeted search using `status`.

For rowstore access, SQL Server distinguishes heap scans from clustered-index scans, and it separately identifies clustered-index seeks.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **4.3 MySQL InnoDB clustered storage**

Assume the table has:

```
PRIMARY KEY (order_id)
```

The InnoDB clustered index contains the complete table records at its leaf level.

A MySQL execution plan showing:

```
-> Table scan on orders
```

normally means scanning the table's clustered storage.

The plan does not need to use the SQL Server operator name `Clustered Index Scan` for the underlying storage concept to be similar.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **4.4 PostgreSQL physical clustering**

PostgreSQL supports:

```
CLUSTER orders USING idx_orders_user_id;
```

This reorganizes the table according to the chosen index.

But the table remains a heap, and subsequent writes do not guarantee that its physical order remains aligned with the index.

Physical correlation can improve range access by reducing scattered heap-page visits.

Inspect correlation statistics:

```
SELECT
    attname,
    correlation
FROM pg_stats
WHERE tablename = 'orders'
  AND attname IN (
      'order_id',
      'user_id',
      'created_at'
  );
```

Correlation values closer to either `1` or `-1` indicate stronger alignment between the column's logical ordering and the physical row ordering.

`CLUSTER` rewrites the table and requires significant locking and additional storage considerations. It should not be treated as a routine low-risk production index operation.

# **5. Index Seek — targeted B-tree navigation**

## **5.1 How a B-tree lookup works internally**

Consider:

```
SELECT order_id, total_amount
FROM orders
WHERE order_id = 10001;
```

Assume a B-tree index on `order_id`.

### **Interactive B-tree traversal**

**Step 1 — Root navigation**\
Start at the root page. Compare the search key with the separator values.

Previous

1 / 4

Next

Simplified B-tree with illustrative separator keys; actual routing and page structures vary.

A B-tree avoids searching millions of rows by following a small number of page pointers.

## **5.2 Why B-trees remain shallow**

Suppose an internal page contains approximately 300 usable child pointers.

| Tree level | Approximate addressable pages |
| ---------- | ----------------------------- |
| Root       | 1                             |
| Next level | 300                           |
| Next level | 90,000                        |
| Next level | 27,000,000                    |

Because the tree has a high branching factor, millions of records can often be accessed through only a few levels.

A common equality lookup may need approximately three or four index-page accesses, followed by any necessary base-row retrieval.

The exact depth depends on index key width, page size, occupancy and record count.

## **5.3 Equality seek**

```
SELECT order_id, total_amount
FROM orders
WHERE order_id = 10001;
```

Cross-database representation:

| Database   | Possible operator                        |
| ---------- | ---------------------------------------- |
| SQL Server | Clustered Index Seek                     |
| PostgreSQL | Index Scan with Index Cond               |
| MySQL      | Single-row index lookup / `const` access |

PostgreSQL:

```
Index Scan using orders_pkey on orders
  (cost=0.56..8.58 rows=1 width=16)
  (actual time=0.025..0.027 rows=1 loops=1)

  Index Cond: (order_id = 10001)
  Buffers: shared hit=4
```

SQL Server:

```
Clustered Index Seek

Seek Predicates:
    order_id = 10001

Actual Number of Rows Read: 1
Actual Number of Rows: 1
```

MySQL:

```
-> Single-row index lookup on orders
   using PRIMARY (order_id=10001)
   (actual time=0.015..0.016 rows=1 loops=1)
```

Although the operator names differ, all three are performing targeted index access.

## **5.4 Range seek**

An Index Seek is not necessarily a single-row lookup.

```
SELECT order_id, total_amount
FROM orders
WHERE order_id BETWEEN 10000 AND 20000;
```

The B-tree navigates to the beginning of the requested range and traverses relevant leaf entries until the upper boundary is reached.

### **Range access across leaf pages**

If every integer key in the interval exists, the range contains:

\\[ 20,000-10,000+1=10,001 \\]

records.

The database does not necessarily perform 10,001 separate root-to-leaf searches.

## **5.5 The dangerous Index Seek**

Consider:

```
SELECT order_id, total_amount
FROM orders
WHERE created_at >= '2025-01-01';
```

Assume that the date predicate qualifies 40 million orders.

Possible SQL Server plan:

```
Index Seek
  Seek Predicate:
    created_at >= '2025-01-01'

  Actual Number of Rows Read:
    40000000

  Actual Number of Rows:
    40000000
```

This is technically a seek, but it processes 80% of the table's records.

If the index does not cover `total_amount`, the plan may also require substantial base-row retrieval.

**The word Seek describes how the range is located, not how much work is ultimately performed.**

Whenever you see an Index Seek, inspect the range boundaries, actual records read, output rows, execution count and any associated lookups.

# **6. Index Scan — when scanning an index is better than scanning a table**

An Index Scan traverses index records rather than necessarily scanning the complete base table.

The advantage is that an index can be considerably narrower than the table it represents.

## **6.1 Table width vs index width**

Consider our `orders` table.

```
orders
├── order_id
├── user_id
├── status
├── total_amount
├── created_at
└── shipped_at
```

Create an index:

```
CREATE INDEX idx_orders_user_id
ON orders (user_id);
```

Conceptually, the secondary index contains indexed keys and row locators.

**Base table — wide records**

**Secondary index — narrower records**

Conceptual record layout. Row locators and index overhead differ across engines.

Suppose we use the following simplified storage assumptions:

| Metric                    | Base table  | Secondary index |
| ------------------------- | ----------- | --------------- |
| Records                   | 50 million  | 50 million      |
| Average record size       | 160 bytes   | 24 bytes        |
| Usable space per page     | 7,200 bytes | 7,200 bytes     |
| Records per page          | 45          | 300             |
| Estimated leaf/data pages | 1,111,112   | 166,667         |

An entire index scan might access approximately:

\\[ \frac{1,111,112}{166,667}\approx6.67 \\]

times fewer pages than a complete table scan.

This excludes additional index levels and other storage overhead.

## **6.2 When an Index Scan is desirable**

Consider:

```
SELECT user_id
FROM orders
ORDER BY user_id;
```

The query needs only one column, and the index already provides the desired ordering.

Without the index:

```
Sort
  |
Table Scan
  50,000,000 rows
```

With the index:

```
Index Scan
  50,000,000 index entries
```

The database may avoid both reading the wider base records and performing a separate sort.

## **6.3 SQL Server Index Scan**

Illustrative plan:

```
Index Scan
  Object: dbo.orders.idx_orders_user_id
  Ordered: True

  Actual Number of Rows Read: 50000000
  Actual Number of Rows: 50000000
```

The `Ordered` property is useful when determining whether the access operator must preserve index ordering to satisfy another operator.

Do not assume every Index Scan returns records in a guaranteed order. The final SQL result is guaranteed to have a particular ordering only when the statement specifies an appropriate `ORDER BY`.

## **6.4 PostgreSQL Index Scan**

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT user_id
FROM orders
ORDER BY user_id;
```

Possible plan:

```
Index Only Scan using idx_orders_user_id on orders
  (actual time=0.030..3500.000
   rows=50000000 loops=1)

  Heap Fetches: 0
```

This is an Index Only Scan traversing a large portion or all of the index.

There is no selective `Index Cond` in this example.

## **6.5 MySQL Index Scan**

Traditional EXPLAIN:

| table  | type  | key                | rows       | Extra       |
| ------ | ----- | ------------------ | ---------- | ----------- |
| orders | index | idx_orders_user_id | 50,000,000 | Using index |

Here:

- `type = index` indicates full index access.
- `Using index` indicates that the requested columns can be obtained from the index.

These describe two different properties. An index access method can be covering or non-covering.

## **6.6 When an Index Scan becomes problematic**

```
SELECT user_id, total_amount, shipped_at
FROM orders
ORDER BY user_id;
```

If the selected index contains only `user_id` and a row locator, the database may need to access the base table for a very large number of records.

A narrow index scan followed by millions of lookups can be more expensive than a base-table scan followed by a sort.

The correct choice depends on the total cost of the entire subtree, not the access operator alone.

# **7. Key Lookup, RID Lookup and base-table access**

This section is particularly important for SQL Server engineers, but the underlying concept applies to PostgreSQL and MySQL as well.

## **7.1 Why does a lookup exist?**

Assume we have this index:

```
CREATE INDEX idx_orders_user_id
ON orders (user_id);
```

And this query:

```
SELECT
    order_id,
    user_id,
    total_amount,
    shipped_at
FROM orders
WHERE user_id = 1001;
```

The secondary index can locate matching users, but it does not necessarily contain `total_amount` or `shipped_at`.

The database must retrieve the missing columns from the base table.

## **7.2 SQL Server Key Lookup internals**

Assume `orders` has a clustered index on `order_id`.

### **Secondary index to clustered index lookup**

For each relevant clustered key, the lookup retrieves the remaining columns from the clustered rowstore.

Typical SQL Server plan:

```
Nested Loops
    |
    +-- Index Seek
    |     Object: idx_orders_user_id
    |
    +-- Key Lookup
          Object: CX_orders_order_id
```

The Index Seek produces clustered key values. Nested Loops passes those keys to the lookup operator, which retrieves the missing columns.

Key Lookup is a normal access mechanism, not automatically a performance defect.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **7.3 When Key Lookup becomes expensive**

Suppose the Index Seek returns 100,000 records.

```
Index Seek:
    Actual Rows: 100000

Key Lookup:
    Actual Executions: 100000
```

Assume each lookup requires an average of four logical page accesses.

\\[ 100,000\times4=400,000 \\]

The lookup subtree alone might generate 400,000 logical page accesses.

Many of those accesses may revisit cached root and internal pages, so they are not necessarily 400,000 physical reads.

### **Interactive lookup amplification calculator**

Lookup executions

**100,000**

Average logical reads per lookup

**4**

Average time per lookup

**0.025 ms**

Logical page accesses

# **400,000**

Cumulative lookup time

# **2.50 s**

Logical page-access volume

# **3.28 GB**

Average output per lookup

# **1 row**

Simplified model using SQL Server's 8 KiB page size. Page-access volume is not physical disk traffic, and cumulative time is not necessarily query elapsed time.Reset example

## **7.4 SQL Server RID Lookup**

If the table is a heap rather than a clustered rowstore, a nonclustered index can identify records through a row identifier, or RID.

The RID conceptually contains:

```
File ID : Page ID : Slot ID
```

For example:

```
1 : 50182 : 7
```

This identifies a record location in the heap.

A RID Lookup does not ordinarily require a clustered B-tree navigation because the heap record location is available.

However, heap updates can produce forwarded records, potentially requiring additional page accesses.

## **7.5 PostgreSQL equivalent — heap tuple access**

PostgreSQL secondary index entries refer to heap tuple locations, commonly represented as:

```
(Block number, tuple offset)
```

Unlike SQL Server, an ordinary PostgreSQL Index Scan generally integrates index navigation and necessary heap retrieval within the access operator.

```
Index Scan using idx_orders_user_id on orders

  Index Cond: (user_id = 1001)
```

You may not see a separate Key Lookup operator, even though the database retrieves base-table records.

## **7.6 MySQL equivalent — secondary-to-clustered lookup**

InnoDB secondary indexes contain the primary-key value as part of their row-location mechanism.

For our schema:

```
Secondary index:
    user_id → order_id

Clustered index:
    order_id → complete order record
```

If the query needs noncovered columns, InnoDB retrieves them using the clustered index.

This access may occur internally without a separate lookup iterator in the displayed plan.

A major lesson is that **the absence of a visible Key Lookup operator does not establish that no base-table retrieval occurred.**

# **8. Covering Index and Index Only Scan**

## **8.1 What is a covering index?**

An index covers a query when the required data columns can be supplied from that index without ordinary base-table retrieval for missing columns.

Consider:

```
SELECT
    order_id,
    total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Required columns:

| Column       | Purpose          |
| ------------ | ---------------- |
| user_id      | Search predicate |
| status       | Search predicate |
| order_id     | Output           |
| total_amount | Output           |

A covering access path must provide the necessary predicate and output values.

## **8.2 SQL Server covering index**

```
CREATE INDEX idx_orders_user_status
ON dbo.orders (user_id, status)
INCLUDE (order_id, total_amount);
```

If `order_id` is already the clustered rowstore key, it is generally available through the nonclustered index, making its explicit inclusion unnecessary.

A more concise candidate in that situation is:

```
CREATE INDEX idx_orders_user_status
ON dbo.orders (user_id, status)
INCLUDE (total_amount);
```

## **8.3 PostgreSQL covering index**

```
CREATE INDEX idx_orders_user_status
ON orders (user_id, status)
INCLUDE (order_id, total_amount);
```

Possible actual plan:

```
Index Only Scan using idx_orders_user_status on orders
  (cost=0.56..12.00 rows=100 width=16)
  (actual time=0.030..0.080 rows=100 loops=1)

  Index Cond:
    ((user_id = 1001)
     AND (status = 'completed'))

  Heap Fetches: 0

  Buffers: shared hit=5
```

## **8.4 MySQL covering index**

Assuming `order_id` is the InnoDB primary key:

```
CREATE INDEX idx_orders_user_status
ON orders (
    user_id,
    status,
    total_amount
);
```

Possible plan:

```
-> Covering index lookup on orders
   using idx_orders_user_status
   (user_id=1001, status='completed')

   (actual time=0.025..0.075 rows=100 loops=1)
```

MySQL does not provide the same `INCLUDE` syntax. The additional explicitly indexed columns are part of the index key definition.

## **8.5 Key columns vs included columns**

### **Composite covering-index structure**

Conceptual PostgreSQL/SQL Server INCLUDE design. Clustered row locators and index uniqueness rules can add implementation-specific key content.

| Property                             | Key columns                | Included columns |
| ------------------------------------ | -------------------------- | ---------------- |
| Can define B-tree search ranges      | Yes                        | No               |
| Can provide key ordering             | Yes                        | No               |
| Can supply output values             | Yes                        | Yes              |
| Add index storage requirements       | Yes                        | Yes              |
| Participate in uniqueness definition | Yes, for unique index keys | No               |

Included columns can help avoid lookups without unnecessarily making every output column part of the search key.

## **8.6 Before-and-after lookup elimination**

**Before: noncovering**

Repeated base-row retrieval.

**After: covering**

Ordinary lookup eliminated.

Illustrative performance comparison:

| Metric           | Before   | After   |
| ---------------- | -------- | ------- |
| Results          | 100,000  | 100,000 |
| Base-row lookups | 100,000  | 0       |
| Logical reads    | 400,350  | 500     |
| Execution time   | 2,500 ms | 110 ms  |

The read reduction is approximately 99.88%.

However, a covering index can increase database size, logging, index-maintenance work, memory pressure and write latency. Cover only the queries whose workload benefits justify those costs.

## **8.7 PostgreSQL's visibility-map problem**

PostgreSQL has an additional requirement related to MVCC visibility.

Even if an index contains every requested column, the database must establish that the record is visible to the current transaction.

The visibility map helps avoid heap retrieval when a heap page is known to be all-visible.

Compare these two actual plans.

**Ideal visibility conditions:**

```
Index Only Scan
  (actual rows=100000 loops=1)

  Heap Fetches: 0
  Buffers: shared hit=500
```

**Frequent modifications or limited all-visible coverage:**

```
Index Only Scan
  (actual rows=100000 loops=1)

  Heap Fetches: 85000
  Buffers: shared hit=12500
```

Both plans say `Index Only Scan`, but their runtime behavior differs significantly.

PostgreSQL documents that index-only access depends both on available index values and on whether heap visibility can be established without fetching tuples.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



Investigate table maintenance:

```
SELECT
    relname,
    n_live_tup,
    n_dead_tup,
    last_vacuum,
    last_autovacuum,
    last_analyze,
    last_autoanalyze
FROM pg_stat_user_tables
WHERE relname = 'orders';
```

In a controlled test environment:

```
VACUUM (ANALYZE) orders;
```

Re-run the actual plan and inspect `Heap Fetches`.

Vacuum may improve visibility-map coverage, but ongoing writes, old snapshots and other conditions can limit the improvement.

# **9. PostgreSQL Bitmap Index Scan and Bitmap Heap Scan**

Bitmap access is an important intermediate strategy between individual index-driven heap accesses and scanning the entire table.

## **9.1 Why bitmap access exists**

Suppose:

```
SELECT order_id, total_amount
FROM orders
WHERE user_id BETWEEN 1000 AND 10000;
```

Assume this condition qualifies 90,000 orders scattered across many heap pages.

Ordinary Index Scan might visit heap pages in an order determined by index keys.

```
Page 501
Page 17
Page 802
Page 501
Page 302
Page 17
```

A bitmap strategy first collects candidate tuple locations and then visits the corresponding heap blocks in block order.

### **Bitmap access internal workflow**

The actual PostgreSQL TID bitmap can track tuple offsets within exact blocks, not merely one bit per page as shown here.

## **9.2 Actual execution-plan interpretation**

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT order_id, total_amount
FROM orders
WHERE user_id BETWEEN 1000 AND 10000;
```

Illustrative output:

```
Bitmap Heap Scan on orders
  (cost=1800.00..95000.00 rows=92000 width=16)
  (actual time=25.000..280.000 rows=90000 loops=1)

  Recheck Cond:
    ((user_id >= 1000)
     AND (user_id <= 10000))

  Heap Blocks: exact=22000

  Buffers: shared hit=17000 read=5300

  -> Bitmap Index Scan on idx_orders_user_id
       (cost=0.00..1777.00 rows=92000 width=0)
       (actual time=22.000..22.000
        rows=90000 loops=1)

       Index Cond:
         ((user_id >= 1000)
          AND (user_id <= 10000))

       Buffers: shared hit=250 read=50

Execution Time: 285.000 ms
```

Interpretation:

| Field                         | Meaning                                                                  |
| ----------------------------- | ------------------------------------------------------------------------ |
| Bitmap Index Scan             | Collects candidate tuple locations                                       |
| Bitmap Heap Scan              | Retrieves records from relevant heap pages                               |
| Index Cond                    | Condition used during index processing                                   |
| Recheck Cond                  | Condition available for re-evaluation where required                     |
| Heap Blocks: exact            | Blocks whose tuple locations are tracked precisely                       |
| Heap Blocks: lossy            | Blocks for which individual tuple information was not retained precisely |
| Rows Removed by Index Recheck | Records rejected during rechecking                                       |

The presence of `Recheck Cond` alone does not indicate that the bitmap was lossy or that significant rechecking work occurred.

## **9.3 Exact vs lossy bitmap**

A bitmap requires memory. If its exact representation grows too large, PostgreSQL can use a lossy representation that identifies entire heap pages instead of individual tuple positions.

**Exact bitmap**

Specific tuple offsets are retained.

**Lossy bitmap**

More tuples may need predicate rechecking.

Problematic example:

```
Bitmap Heap Scan on orders
  (actual time=35..1250 rows=90000 loops=1)

  Recheck Cond:
    ((user_id >= 1000)
     AND (user_id <= 10000))

  Rows Removed by Index Recheck: 780000

  Heap Blocks:
    exact=2000
    lossy=20000
```

The rechecking activity causes additional CPU work.

Approximate recheck candidates in this simplified case:

\\[ 90,000+780,000=870,000 \\]

Potential diagnosis: insufficient memory for retaining precise bitmap information for this access pattern.

Test with a session-local change:

```
BEGIN;

SET LOCAL work_mem = '64MB';

EXPLAIN (ANALYZE, BUFFERS)
SELECT order_id, total_amount
FROM orders
WHERE user_id BETWEEN 1000 AND 10000;

ROLLBACK;
```

Compare exact blocks, lossy blocks, rechecked rows and elapsed time.

Do not globally increase `work_mem` based on a single query. Multiple operations, sessions and parallel workers can each consume memory.

## **9.4 BitmapAnd — combining two predicates**

Suppose we have independent indexes:

```
CREATE INDEX idx_orders_status
ON orders (status);

CREATE INDEX idx_orders_created_at
ON orders (created_at);
```

Query:

```
SELECT order_id, total_amount
FROM orders
WHERE status = 'cancelled'
  AND created_at >= '2026-11-01'
  AND created_at < '2026-12-01';
```

The optimiser can potentially combine the two indexes using a BitmapAnd operation.

### **BitmapAnd — logical intersection**

Possible plan:

```
Bitmap Heap Scan on orders
  Recheck Cond:
    ((status = 'cancelled')
     AND (created_at >= '2026-11-01')
     AND (created_at < '2026-12-01'))

  -> BitmapAnd
       -> Bitmap Index Scan on idx_orders_status
            Index Cond: (status = 'cancelled')

       -> Bitmap Index Scan on idx_orders_created_at
            Index Cond:
              ((created_at >= '2026-11-01')
               AND (created_at < '2026-12-01'))
```

The resulting bitmap represents candidate locations satisfying both predicates.

## **9.5 BitmapOr — combining OR predicates**

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
   OR status = 'cancelled';
```

### **BitmapOr — logical union**

Possible plan:

```
Bitmap Heap Scan on orders
  Recheck Cond:
    ((user_id = 1001)
     OR (status = 'cancelled'))

  -> BitmapOr
       -> Bitmap Index Scan on idx_orders_user_id
       -> Bitmap Index Scan on idx_orders_status
```

PostgreSQL can combine separate index scans through bitmap intersection and union operations. This generally sacrifices the original index ordering, potentially requiring an additional Sort.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **9.6 Bitmap Scan vs Index Scan vs Sequential Scan**

| Characteristic             | Index Scan              | Bitmap Heap Scan                     | Seq Scan          |
| -------------------------- | ----------------------- | ------------------------------------ | ----------------- |
| Small selective result     | Often ideal             | Extra startup work                   | Usually excessive |
| Moderate scattered result  | Random heap access risk | Often attractive                     | May be excessive  |
| Large percentage of table  | Potentially expensive   | Potentially expensive                | Often attractive  |
| Preserve index key order   | Can                     | Generally no                         | Not guaranteed    |
| Startup work               | Usually low             | Bitmap construction                  | Usually low       |
| Additional bitmap memory   | No                      | Yes                                  | No                |
| Supports early termination | Often effective         | Less effective at bitmap-build stage | Possible          |

# **10. MySQL Index Merge and SQL Server Bitmap**

## **10.1 MySQL Index Merge**

MySQL can combine multiple index access paths for a single table.

Common algorithms are:

- Intersection.
- Union.
- Sort-union.

Consider:

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
   OR status = 'cancelled';
```

Possible EXPLAIN output:

| Field         | Value                                                          |
| ------------- | -------------------------------------------------------------- |
| table         | orders                                                         |
| type          | index_merge                                                    |
| possible_keys | idx_orders_user_id, idx_orders_status                          |
| key           | idx_orders_user_id, idx_orders_status                          |
| Extra         | Using union(idx_orders_user_id,idx_orders_status); Using where |

The engine combines candidate record identifiers from separate index accesses.

```
idx_orders_user_id
          |
          | Matching record IDs
          |
          +------------------+
                             |
                         Union IDs
                             |
          +------------------+
          |
idx_orders_status
                             |
                             v
                    Retrieve needed records
```

Index Merge can be useful, but it is not always better than a suitable composite index or a single well-chosen access path.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **10.2 MySQL Multi-Range Read (MRR)**

MySQL also provides Multi-Range Read optimization.

Its purpose is to reduce scattered base-row access by gathering row identifiers and retrieving records in a more locality-friendly order where applicable.

```
Ordinary secondary access:

Secondary index
    -> PK 5001
    -> PK 100
    -> PK 8000
    -> PK 102

MRR strategy:

Collect primary keys
    -> Organize access
    -> PK 100
    -> PK 102
    -> PK 5001
    -> PK 8000
```

Look for:

```
Using MRR
```

in applicable traditional EXPLAIN output.

MRR and PostgreSQL bitmap access address related locality problems, but use different mechanisms.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **10.3 SQL Server Bitmap operator**

SQL Server also has an operator called `Bitmap`, but do not confuse it with PostgreSQL's Bitmap Heap Scan.

A SQL Server bitmap filter is commonly associated with hash-based join processing and can reduce rows passed through other operators.

Example:

```
SELECT COUNT(*)
FROM orders o
JOIN users u
    ON o.user_id = u.user_id
WHERE u.country_code = 'SG';
```

Conceptual plan:

```
Hash Match Join
    |
    +-- Build input: qualifying users
    |       |
    |    Bitmap filter creation
    |
    +-- Probe input: orders scan
            |
         Apply bitmap filter
```

The bitmap can help reject rows that cannot match the join, reducing downstream work.

It does not represent PostgreSQL-style collection of heap tuple locations for page-ordered retrieval.

| Engine     | Feature          | Primary purpose                                    |
| ---------- | ---------------- | -------------------------------------------------- |
| PostgreSQL | Bitmap Heap Scan | Retrieve candidate heap pages and tuples           |
| MySQL      | Index Merge      | Combine multiple index-derived record sets         |
| MySQL      | Multi-Range Read | Improve base-record access locality                |
| SQL Server | Bitmap filter    | Reduce candidate rows for operations such as joins |

Understanding the purpose of the operator is more important than recognizing its name.

# **11. Seek vs Scan — the tipping point**

This is one of the most useful concepts in the entire lesson.

## **11.1 What is the tipping point?**

The tipping point is the region where the estimated cost of targeted index access and associated row retrieval becomes greater than the estimated cost of scanning the relevant data.

There is no universal percentage at which this occurs.

It depends on:

- Table and index width.
- Number of qualifying records.
- Data locality and physical correlation.
- Cached versus uncached pages.
- Lookup requirements.
- Storage and CPU costs.
- Parallelism.
- Compression.
- Required output ordering.
- Optimiser cost assumptions.

## **11.2 Simplified cost model**

Assume a hypothetical table containing 1,000,000 rows and 10,000 pages.

A complete scan has a relative cost of:

\\[ C\_{\text{scan}}=10,000 \\]

An index plus lookup strategy has a simplified cost of:

\\[ C\_{\text{index}}=4+R\times3 \\]

Where \\(R\\) is the number of qualifying rows.

The crossing point is:

\\[ 4+3R=10,000 \\]

\\[ R=3,332 \\]

Selectivity:

\\[ \frac{3,332}{1,000,000}\times100 \approx0.333\\% \\]

In this deliberately simplified model, the scan becomes cheaper at approximately 0.333% selectivity.

That is very different from the commonly repeated 5% rule.

## **11.3 Interactive tipping-point simulator**

### **Index access versus scan cost simulator**

Total table rows

**1,000,000**



Full-scan relative cost

**10,000**



Average lookup cost per record

**3.0**



Covering index — use lower marginal record cost

Query selectivity

**0.5%**



Index access

Full scan

Tipping point

Qualifying rows

# **5,000**

Estimated tipping point

# **0.333%**

Index strategy cost

## **15,004**

Scan strategy cost

## **10,000**

**Lower-cost strategy in this model: Full scan**

This is an educational linear cost model, not the actual optimiser formula of any database. Real lookup cost is nonlinear and influenced by page reuse, clustering and caching.Reset simulator

Try enabling the covering index option.

You should observe that the tipping point moves because the expensive base-row retrieval has been removed from the simplified model.

## **11.4 Why cardinality errors change access-path decisions**

Suppose the optimiser predicts 100 qualifying orders but the actual result contains 500,000.

```
Estimated:
    Index Seek
        -> 100 lookups

Actual:
    Index Seek
        -> 500,000 lookups
```

The original seek decision may have been completely reasonable given the information available during optimisation.

The problem is that the estimated cardinality placed the query on the wrong side of the tipping point.

This connects directly to Lesson 02.

Before forcing a scan or eliminating Nested Loops, investigate why the estimates were incorrect.

# **12. SARGability — making predicates searchable**

## **12.1 What does SARGable mean?**

SARG stands for Search ARGument.

A SARGable predicate can be used effectively to define searchable index access boundaries, subject to the index structure and optimiser capabilities.

Consider an index:

```
CREATE INDEX idx_orders_created_at
ON orders (created_at);
```

A straightforward searchable predicate is:

```
WHERE created_at >= '2026-11-01'
  AND created_at < '2026-11-02'
```

The database can navigate to the lower date boundary and traverse records until the upper boundary.

## **12.2 The function trap**

PostgreSQL or MySQL:

```
-- Before
SELECT order_id, total_amount
FROM orders
WHERE DATE(created_at) = '2026-11-01';
```

SQL Server equivalent:

```
-- Before
SELECT order_id, total_amount
FROM dbo.orders
WHERE CAST(created_at AS DATE) = '2026-11-01';
```

Preferred explicit range:

```
-- After
SELECT order_id, total_amount
FROM orders
WHERE created_at >= '2026-11-01'
  AND created_at < '2026-11-02';
```

**Function on column**

**Searchable range**

SQL Server can transform certain date conversions into range-based seeks, sometimes called dynamic seeks. Therefore, casting a datetime to a date does not invariably cause a scan.

Nevertheless, explicit half-open ranges generally make the intended boundaries clearer.

Use matching timezone semantics when rewriting predicates on timezone-aware timestamps.

## **12.3 Common SARGability anti-patterns**

| Potentially problematic predicate            | Candidate alternative                                 |
| -------------------------------------------- | ----------------------------------------------------- |
| `DATE(created_at) = ...`                     | Half-open timestamp range                             |
| `user_id + 1 = 1002`                         | `user_id = 1001`, when arithmetic semantics permit    |
| `LOWER(email) = ...`                         | Appropriate expression index or normalized value      |
| `LEFT(name, 3) = 'Pro'`                      | `name LIKE 'Pro%'`, when equivalent                   |
| `name LIKE '%phone%'`                        | Suitable text-search index                            |
| `COALESCE(shipped_at, ...) = ...`            | Explicit equivalent predicates                        |
| Incompatible parameter data type             | Match the indexed column type                         |
| Optional filters using complex OR conditions | Query variants or other suitable parameter strategies |

Do not mechanically rewrite expressions without checking null semantics, collations, overflow behavior and data types.

## **12.4 Implicit conversions**

Assume `users.email` is a `VARCHAR` column in SQL Server.

A parameter is defined as:

```
DECLARE @email NVARCHAR(255) =
    N'customer@example.com';

SELECT user_id
FROM dbo.users
WHERE email = @email;
```

Depending on the conversion and collation behavior, SQL Server may need to apply an implicit conversion affecting the access path or estimates.

Inspect the plan for:

```
CONVERT_IMPLICIT
```

and relevant `PlanAffectingConvert` warnings.

A possible correction:

```
DECLARE @email VARCHAR(255) =
    'customer@example.com';

SELECT user_id
FROM dbo.users
WHERE email = @email;
```

The best solution is usually to align application parameter types with the database schema rather than converting indexed columns during every execution.

The mere presence of an implicit conversion does not prove that index access is inefficient.

## **12.5 Expression indexes and computed columns**

Sometimes the expression is an intentional part of the search requirement.

PostgreSQL:

```
CREATE INDEX idx_users_lower_email
ON users (LOWER(email));
```

Query:

```
SELECT user_id
FROM users
WHERE LOWER(email) = 'customer@example.com';
```

MySQL 8.x supports functional key parts:

```
CREATE INDEX idx_users_lower_email
ON users ((LOWER(email)));
```

Subject to expression and data-type restrictions.

SQL Server can use indexed computed columns:

```
ALTER TABLE dbo.users
ADD email_normalized AS LOWER(email) PERSISTED;

CREATE INDEX idx_users_email_normalized
ON dbo.users (email_normalized);
```

Then:

```
SELECT user_id
FROM dbo.users
WHERE email_normalized = 'customer@example.com';
```

The SQL Server computed column is an optional schema extension for demonstration, rather than part of our original six-table schema.

These alternatives demonstrate that expressions are not inherently inefficient. The question is whether the database has a suitable access structure for the expression.

## **12.6 Composite-index search boundaries**

Suppose:

```
CREATE INDEX idx_orders_user_status_created
ON orders (
    user_id,
    status,
    created_at
);
```

The index is ordered lexicographically by:

```
user_id
    -> status
        -> created_at
```

### **Composite index logical ordering**

Ideal query shape:

```
WHERE user_id = 1001
  AND status = 'completed'
  AND created_at >= '2026-11-02'
```

This supplies equality conditions on leading columns, followed by a date range.

Compare other patterns:

| Predicates                             | Likely index suitability                                                    |
| -------------------------------------- | --------------------------------------------------------------------------- |
| `user_id = 1001`                       | Strong leading-key access                                                   |
| `user_id = 1001 AND status = ...`      | Strong composite access                                                     |
| All three conditions                   | Strong composite range access                                               |
| `status = ...` alone                   | Missing leading key                                                         |
| `created_at >= ...` alone              | Missing leading keys                                                        |
| `user_id = 1001 AND created_at >= ...` | May navigate by user and apply later-key filtering or additional navigation |

The leftmost-prefix principle is important, but not absolute.

PostgreSQL 18 and MySQL 8.4 support forms of skip-scan optimization under suitable conditions. These can sometimes exploit later index columns without an explicit leading-column restriction.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



The correct approach is to inspect the actual access boundaries and records visited.

# **13. Logical reads, physical reads and read amplification**

## **13.1 Three different forms of amplification**

Performance problems can arise even when a query returns very few records.

| Metric                      | Formula                             | Meaning                               |
| --------------------------- | ----------------------------------- | ------------------------------------- |
| Candidate-row amplification | Candidates examined / output rows   | Unnecessary candidate processing      |
| Page-access amplification   | Logical page accesses / output rows | Page work per returned record         |
| Lookup amplification        | Base-row lookups / output rows      | Repeated retrieval relative to output |

These measures are diagnostic heuristics, not universal database performance scores.

A scalar aggregate returns one row even when it legitimately needs to read millions of records.

Always interpret amplification relative to the business requirement.

## **13.2 SQL Server STATISTICS IO**

```
SET STATISTICS IO ON;

SELECT order_id, total_amount
FROM dbo.orders
WHERE user_id = 1001
  AND status = 'completed';

SET STATISTICS IO OFF;
```

Illustrative output:

```
Table 'orders'.
Scan count 1,
logical reads 30024,
physical reads 120,
read-ahead reads 80,
lob logical reads 0,
lob physical reads 0,
lob read-ahead reads 0.
```

| Counter           | Interpretation                                        |
| ----------------- | ----------------------------------------------------- |
| Logical reads     | Page accesses through the buffer cache                |
| Physical reads    | Pages read from storage under this counter            |
| Read-ahead reads  | Pages prefetched into the cache                       |
| Scan count        | Scan or seek starts under the engine's counting rules |
| LOB logical reads | Buffer accesses associated with large-object data     |

SQL Server's I/O statistics distinguish cached page work from physical and read-ahead activity.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Logical volume:

\\[ 30,024\times8192 =245,956,608\text{ bytes} \\]

Approximately 246 MB of logical page-access volume.

If only 100 orders are returned:

\\[ 30,024\div100=300.24 \\]

logical page accesses per returned record.

This would be worth investigating for a routine selective OLTP lookup.

## **13.3 PostgreSQL BUFFERS**

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Example:

```
Buffers:
  shared hit=28000
  read=2024
```

Total reported shared-buffer accesses:

\\[ 28,000+2,024=30,024 \\]

Shared-buffer hit ratio:

\\[ \frac{28,000}{30,024}\times100 \approx93.26\\% \\]

That may look like a healthy ratio, but the database still performed over 30,000 page accesses.

A cache-hit ratio is not a substitute for measuring the amount of work.

When supported and enabled, I/O timing instrumentation can provide additional evidence:

```
SHOW track_io_timing;
```

With `track_io_timing` enabled, applicable EXPLAIN output can include time spent reading and writing data blocks.

## **13.4 MySQL profiling**

MySQL's `EXPLAIN ANALYZE` does not provide a direct equivalent of SQL Server `STATISTICS IO` for each query.

Use Performance Schema and session-level handler counters as supplementary evidence.

Statement summaries:

```
SELECT
    DIGEST_TEXT,
    COUNT_STAR,
    SUM_ROWS_EXAMINED,
    SUM_ROWS_SENT,
    SUM_TIMER_WAIT / 1000000000000
        AS total_seconds
FROM performance_schema
    .events_statements_summary_by_digest
WHERE DIGEST_TEXT IS NOT NULL
ORDER BY SUM_ROWS_EXAMINED DESC
LIMIT 20;
```

Session handler counters:

```
SHOW SESSION STATUS LIKE 'Handler_read%';
```

Run the target query, then capture the counters again.

| Counter               | General indication                                   |
| --------------------- | ---------------------------------------------------- |
| Handler_read_key      | Requests to retrieve records using a key             |
| Handler_read_next     | Requests to retrieve subsequent records in key order |
| Handler_read_prev     | Requests to retrieve preceding records in key order  |
| Handler_read_rnd      | Requests using a fixed record position               |
| Handler_read_rnd_next | Requests to retrieve subsequent data records         |

Use before-and-after differences in an isolated session.

These counters are handler-level requests, not direct counts of physical disk pages.

For storage-level analysis, investigate InnoDB buffer-pool and file-I/O instrumentation separately.

# **14. Complete cross-database execution-plan investigation**

Now we will investigate the same problematic query in all three database engines.

## **14.1 Business requirement**

Retrieve completed orders for a specific customer.

```
SELECT
    order_id,
    total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Assumed distribution:

| Metric                         | Value                          |
| ------------------------------ | ------------------------------ |
| Total orders                   | 50,000,000                     |
| Orders belonging to user 1001  | 10,000                         |
| Completed orders for user 1001 | 100                            |
| Remaining orders for user 1001 | 9,900                          |
| Existing index                 | user_id                        |
| Missing index                  | Composite covering access path |

The unusually low completion rate for this particular user is intentional, representing a skewed customer workload.

## **14.2 SQL Server — before optimization**

Capture evidence:

```
SET STATISTICS XML ON;
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT order_id, total_amount
FROM dbo.orders
WHERE user_id = 1001
  AND status = 'completed';

SET STATISTICS XML OFF;
SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

Simplified plan:

```
Nested Loops
  Estimated Rows: 120
  Actual Rows: 100

  +-- Index Seek
  |     Index: idx_orders_user_id
  |     Actual Rows: 10000
  |
  +-- Key Lookup
        Index: CX_orders_order_id

        Actual Executions: 10000
        Actual Rows for All Executions: 100

        Predicate:
          status = 'completed'
```

### **SQL Server — before optimization**

Statistics IO:

```
Table 'orders'.
Scan count 1,
logical reads 30024,
physical reads 120,
read-ahead reads 80.
```

Statistics TIME:

```
CPU time = 110 ms
Elapsed time = 420 ms
```

Diagnosis:

```
Candidates:             10,000
Returned:                  100
Base-row lookups:       10,000
Candidate amplification:  100x
```

The problem is not the existence of an Index Seek. It is that the selected access path retrieves thousands of irrelevant records and performs repeated lookups.

## **14.3 PostgreSQL — before optimization**

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

```
Index Scan using idx_orders_user_id on orders
  (cost=0.56..28000.00 rows=120 width=16)
  (actual time=0.250..390.000 rows=100 loops=1)

  Index Cond: (user_id = 1001)
  Filter: (status = 'completed')

  Rows Removed by Filter: 9900

  Buffers:
    shared hit=8000
    read=1500

Planning Time: 0.350 ms
Execution Time: 390.200 ms
```

Cardinality error:

\\[ 120\div100=1.2 \\]

The output estimate is reasonably accurate.

Candidate amplification:

\\[ (9,900+100)\div100=100 \\]

The problem is inefficient access rather than primarily inaccurate output cardinality.

## **14.4 MySQL — before optimization**

```
EXPLAIN ANALYZE
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

```
-> Filter: (orders.status = 'completed')
   (cost=10000 rows=120)
   (actual time=0.300..415.000
    rows=100 loops=1)

    -> Index lookup on orders
       using idx_orders_user_id
       (user_id=1001)

       (cost=9000 rows=10000)
       (actual time=0.050..410.000
        rows=10000 loops=1)
```

The same access inefficiency is visible through the difference in output cardinality between the Index Lookup and Filter iterators.

## **14.5 Apply the appropriate covering indexes**

SQL Server:

```
CREATE INDEX idx_orders_user_status
ON dbo.orders (user_id, status)
INCLUDE (total_amount);
```

Assumes `order_id` is the clustered index key.

PostgreSQL:

```
CREATE INDEX idx_orders_user_status
ON orders (user_id, status)
INCLUDE (order_id, total_amount);
```

MySQL:

```
CREATE INDEX idx_orders_user_status
ON orders (user_id, status, total_amount);
```

Assumes `order_id` is the InnoDB primary key.

## **14.6 SQL Server — after optimization**

```
Index Seek
  Object: idx_orders_user_status

  Seek Predicates:
    user_id = 1001
    status = 'completed'

  Actual Number of Rows Read: 100
  Actual Number of Rows: 100
  Actual Number of Executions: 1
```

```
Table 'orders'.
Scan count 1,
logical reads 5,
physical reads 0,
read-ahead reads 0.
```

```
CPU time = 1 ms
Elapsed time = 2 ms
```

## **14.7 PostgreSQL — after optimization**

```
Index Only Scan using idx_orders_user_status on orders
  (cost=0.56..12.50 rows=120 width=16)
  (actual time=0.020..0.120 rows=100 loops=1)

  Index Cond:
    ((user_id = 1001)
     AND (status = 'completed'))

  Heap Fetches: 0

  Buffers: shared hit=5

Execution Time: 0.180 ms
```

## **14.8 MySQL — after optimization**

```
-> Covering index lookup on orders
   using idx_orders_user_status
   (user_id=1001, status='completed')

   (actual time=0.020..0.150
    rows=100 loops=1)
```

## **14.9 Before-and-after comparison**

### **Compare optimization evidence by engine**

SQL ServerPostgreSQLMySQL

Before

# **420 ms**

After

# **2 ms**

Original access path

420 ms

Composite covering access

2 ms

Illustrative speedup

# **210.0×**

Work reduction

# **99.98%**

| Metric         | Before | After |
| -------------- | ------ | ----- |
| Logical reads  | 30,024 | 5     |
| Candidate rows | 10,000 | 100   |
| Result rows    | 100    | 100   |

Constructed examples demonstrating the same optimization principle. These numbers are not measured benchmarks and must not be used to rank database engines.

The fundamental improvement across all three databases is identical: move both selective predicates into an appropriate index access path and make the requested output available without ordinary missing-column lookups.

# **15. Advanced physical access-path diagnostics**

## **15.1 MySQL EXPLAIN access types**

The traditional MySQL `type` column provides useful access-path information.

| Type          | General meaning                                         |
| ------------- | ------------------------------------------------------- |
| `system`      | Special single-row table case                           |
| `const`       | At most one matching row through suitable unique access |
| `eq_ref`      | At most one matching row per preceding join combination |
| `ref`         | Equality lookup that may return multiple records        |
| `range`       | Access through one or more key ranges                   |
| `index_merge` | Combination of multiple index accesses                  |
| `ref_or_null` | Equality lookup with additional NULL matching           |
| `index`       | Full index access                                       |
| `ALL`         | Full table access                                       |

This is not an absolute runtime ranking.

A `range` operation returning 40 million records may cost more than an `ALL` scan of a tiny table.

## **15.2 MySQL&#x20;**`Using index`**&#x20;vs&#x20;**`Using index condition`

These two EXPLAIN values are frequently confused.

| Extra field           | Meaning                                        |
| --------------------- | ---------------------------------------------- |
| Using index           | Required values can be supplied from the index |
| Using index condition | Index Condition Pushdown is being used         |
| Using where           | Additional conditions are evaluated            |
| Using MRR             | Multi-Range Read optimization is being used    |

Index Condition Pushdown, or ICP, allows the storage engine to evaluate applicable predicates using index-record values before retrieving full base records.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



Example index:

```
CREATE INDEX idx_orders_user_created_status
ON orders (user_id, created_at, status);
```

Query:

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND created_at >= '2026-01-01'
  AND status = 'completed';
```

The engine may navigate by the user and date range, then test the status using available index information before fetching `total_amount` from clustered storage.

ICP can reduce base-row access even when the number of index entries visited remains large.

## **15.3 SQL Server filtered indexes and PostgreSQL partial indexes**

Suppose cancelled orders represent only 1% of the table.

A specialized query:

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'cancelled';
```

SQL Server:

```
CREATE INDEX idx_orders_cancelled_users
ON dbo.orders (user_id)
INCLUDE (total_amount)
WHERE status = 'cancelled';
```

PostgreSQL:

```
CREATE INDEX idx_orders_cancelled_users
ON orders (user_id)
INCLUDE (order_id, total_amount)
WHERE status = 'cancelled';
```

Full index

**50,000,000 entries**

Filtered / partial index

**500,000 entries**

Illustrative 99% reduction in indexed record count, not necessarily an identical reduction in total index storage.

These specialized indexes may be smaller and cheaper to maintain for certain workloads.

The query optimiser must be able to establish that the query's predicates are compatible with the index filter. Parameterized statements may complicate that decision.

MySQL does not provide an equivalent general `CREATE INDEX ... WHERE` syntax.

## **15.4 PostgreSQL BRIN indexes**

For very large tables where values correlate strongly with physical storage order, a BRIN index can be useful.

For example, orders are often inserted approximately in creation-time order.

```
CREATE INDEX idx_orders_created_brin
ON orders
USING BRIN (created_at);
```

Conceptually, a BRIN index summarizes groups of heap blocks.

Conceptual range summaries allow irrelevant block ranges to be skipped. Candidate blocks still require examination.

Query:

```
SELECT order_id, total_amount
FROM orders
WHERE created_at >= '2026-11-01'
  AND created_at < '2026-12-01';
```

A BRIN-based plan may use Bitmap Index Scan and Bitmap Heap Scan with lossy block access.

This is not automatically a memory problem: BRIN's range-summary design intentionally identifies candidate blocks that require rechecking.

That differs from a B-tree bitmap becoming lossy because of limited bitmap memory.

## **15.5 Partition pruning**

For a large orders table partitioned by creation date, the database may exclude irrelevant partitions.

Conceptually:

```
orders
├── orders_2026_09   Skipped
├── orders_2026_10   Skipped
├── orders_2026_11   Accessed
└── orders_2026_12   Skipped
```

Query:

```
SELECT order_id, total_amount
FROM orders
WHERE created_at >= '2026-11-01'
  AND created_at < '2026-12-01';
```

Partition pruning occurs at a different level from index navigation.

The database can prune partitions and then choose an index seek, bitmap access or scan inside the remaining partitions.

| Engine     | Evidence to inspect                                              |
| ---------- | ---------------------------------------------------------------- |
| SQL Server | Partition-related seek predicates and actual partitions accessed |
| PostgreSQL | Append nodes, removed subplans and executed child scans          |
| MySQL      | `partitions` field in EXPLAIN                                    |

A scan of one small partition can be much cheaper than a seek spanning many large partitions.

# **16. Practical laboratories**

These laboratories allow you to reproduce the physical access concepts using your own development database. No knowledge assessment is included.

## **16.1 Shared laboratory setup**

Use the existing `orders` schema:

```
CREATE TABLE orders (
    order_id      BIGINT NOT NULL PRIMARY KEY,
    user_id       BIGINT NOT NULL,
    status        VARCHAR(20) NOT NULL,
    total_amount  DECIMAL(12, 2) NOT NULL,
    created_at    TIMESTAMP NOT NULL,
    shipped_at    TIMESTAMP NULL
);
```

For SQL Server, use `DATETIME2` instead of `TIMESTAMP`. SQL Server's `TIMESTAMP` is a deprecated synonym for `ROWVERSION`, not a date/time data type.

For MySQL, choose `DATETIME` or `TIMESTAMP` according to the intended timezone and range semantics.

You do not need to recreate the table if it already exists. Use a disposable laboratory database.

### **Generate one million synthetic orders — PostgreSQL**

```
INSERT INTO orders (
    order_id,
    user_id,
    status,
    total_amount,
    created_at,
    shipped_at
)
SELECT
    n,
    CASE
        WHEN n % 10 = 0 THEN 1001
        ELSE 10000 + (n % 100000)
    END,
    CASE
        WHEN n % 1000 = 0 THEN 'completed'
        WHEN n % 10 = 0 THEN 'pending'
        WHEN n % 7 = 0 THEN 'cancelled'
        ELSE 'completed'
    END,
    ((n % 100000) + 1) / 100.0,
    TIMESTAMP '2025-01-01'
        + (n % 700) * INTERVAL '1 day',
    NULL
FROM generate_series(1, 1000000) AS s(n);

ANALYZE orders;
```

This creates a deliberately skewed user distribution.

Expected:

| Metric                         | Records   |
| ------------------------------ | --------- |
| Total orders                   | 1,000,000 |
| Orders for user 1001           | 100,000   |
| Completed orders for user 1001 | 1,000     |
| Other orders for user 1001     | 99,000    |

### **Generate the same distribution — SQL Server**

```
;WITH digits AS (
    SELECT n
    FROM (VALUES
        (0),(1),(2),(3),(4),
        (5),(6),(7),(8),(9)
    ) AS d(n)
),
numbers AS (
    SELECT
        ROW_NUMBER() OVER (ORDER BY (SELECT NULL)) AS n
    FROM digits a
    CROSS JOIN digits b
    CROSS JOIN digits c
    CROSS JOIN digits d
    CROSS JOIN digits e
    CROSS JOIN digits f
)
INSERT INTO dbo.orders (
    order_id,
    user_id,
    status,
    total_amount,
    created_at,
    shipped_at
)
SELECT
    n,
    CASE
        WHEN n % 10 = 0 THEN 1001
        ELSE 10000 + (n % 100000)
    END,
    CASE
        WHEN n % 1000 = 0 THEN 'completed'
        WHEN n % 10 = 0 THEN 'pending'
        WHEN n % 7 = 0 THEN 'cancelled'
        ELSE 'completed'
    END,
    CAST(((n % 100000) + 1) / 100.0 AS DECIMAL(12,2)),
    DATEADD(
        DAY,
        CAST(n % 700 AS INT),
        CAST('2025-01-01' AS DATETIME2)
    ),
    NULL
FROM numbers;

UPDATE STATISTICS dbo.orders;
```

### **Generate the same distribution — MySQL 8.x**

```
CREATE TEMPORARY TABLE lab_digits (
    n INT PRIMARY KEY
);

INSERT INTO lab_digits VALUES
    (0),(1),(2),(3),(4),
    (5),(6),(7),(8),(9);
```

MySQL has restrictions on referencing the same temporary table multiple times in one query. For the cross join, use a CTE derived from literal values instead:

```
INSERT INTO orders (
    order_id,
    user_id,
    status,
    total_amount,
    created_at,
    shipped_at
)
WITH digits AS (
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
numbers AS (
    SELECT
        1 + a.n
          + b.n * 10
          + c.n * 100
          + d.n * 1000
          + e.n * 10000
          + f.n * 100000 AS n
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
        WHEN MOD(n, 10) = 0 THEN 1001
        ELSE 10000 + MOD(n, 100000)
    END,
    CASE
        WHEN MOD(n, 1000) = 0 THEN 'completed'
        WHEN MOD(n, 10) = 0 THEN 'pending'
        WHEN MOD(n, 7) = 0 THEN 'cancelled'
        ELSE 'completed'
    END,
    (MOD(n, 100000) + 1) / 100.0,
    DATE_ADD(
        '2025-01-01',
        INTERVAL MOD(n, 700) DAY
    ),
    NULL
FROM numbers;

ANALYZE TABLE orders;
```

The earlier temporary digits table is not needed for this CTE-based insertion and can be omitted or dropped.

Run the generator only against an empty laboratory table.

## **Laboratory 01 — Observe a full scan**

**Objective:** Establish the baseline when no suitable secondary index exists.

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Capture the actual plan.

Expected result count:

```
1000
```

Likely observations:

| SQL Server           | PostgreSQL             | MySQL              |
| -------------------- | ---------------------- | ------------------ |
| Clustered Index Scan | Seq Scan               | Table scan         |
| Actual Rows Read     | Rows Removed by Filter | Scan iterator rows |
| STATISTICS IO        | BUFFERS                | Performance Schema |

Candidate amplification, assuming all one million records are examined:

\\[ 1,000,000\div1,000=1,000\times \\]

## **Laboratory 02 — Create a single-column index**

```
CREATE INDEX idx_orders_user_id
ON orders (user_id);
```

Re-run the original query.

The index can identify 100,000 records for the selected user, but only 1,000 have completed status.

If the optimiser chooses this index and residual filtering:

\\[ 100,000\div1,000=100\times \\]

The database might instead retain a scan because of the lookup cost.

That is a useful observation, not a failed experiment.

Record the actual access path and explain the result using the tipping-point principle.

## **Laboratory 03 — Eliminate residual filtering and lookups**

SQL Server:

```
CREATE INDEX idx_orders_user_status
ON dbo.orders (user_id, status)
INCLUDE (total_amount);
```

PostgreSQL:

```
CREATE INDEX idx_orders_user_status
ON orders (user_id, status)
INCLUDE (order_id, total_amount);

VACUUM (ANALYZE) orders;
```

MySQL:

```
CREATE INDEX idx_orders_user_status
ON orders (user_id, status, total_amount);
```

Re-run:

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

The intended outcome is a targeted access path retrieving approximately 1,000 qualifying index entries without ordinary missing-column retrieval.

### **Expected candidate-row reduction**

Full scan

**1,000,000**



Single-column access

**100,000**



Composite access

**1,000**



Expected logical candidate counts under the intended access paths. Actual optimiser decisions must be verified.

## **Laboratory 04 — Discover the seek-to-scan tipping point**

Use a noncovered output column and vary the number of selected users.

```
SELECT order_id, shipped_at
FROM orders
WHERE user_id = 1001;
```

Then test:

```
SELECT order_id, shipped_at
FROM orders
WHERE user_id BETWEEN 10000 AND 10010;
```

Increase the upper boundary:

```
10010
10100
11000
20000
50000
109999
```

At each step, capture:

| Upper boundary | Actual rows | Access method | Logical work | Execution time |
| -------------- | ----------- | ------------- | ------------ | -------------- |
| 10,010         |             |               |              |                |
| 10,100         |             |               |              |                |
| 11,000         |             |               |              |                |
| 20,000         |             |               |              |                |
| 50,000         |             |               |              |                |
| 109,999        |             |               |              |                |

Observe whether and where the database switches from targeted access to bitmap access or a scan.

Because the generated data is skewed, do not assume that each numerical range produces a perfectly uniform increase in qualifying rows.

## **Laboratory 05 — Investigate SARGability**

Create:

```
CREATE INDEX idx_orders_created_at
ON orders (created_at);
```

PostgreSQL/MySQL baseline:

```
SELECT order_id, total_amount
FROM orders
WHERE DATE(created_at) = '2026-01-01';
```

SQL Server baseline:

```
SELECT order_id, total_amount
FROM dbo.orders
WHERE CAST(created_at AS DATE) = '2026-01-01';
```

Range-based version:

```
SELECT order_id, total_amount
FROM orders
WHERE created_at >= '2026-01-01'
  AND created_at < '2026-01-02';
```

Compare access predicates, candidate rows, residual predicates and elapsed time.

Remember that SQL Server may already optimize some date casts into seeks. Your investigation should explain actual behavior rather than assume that the rewritten query always wins.

## **Laboratory 06 — PostgreSQL exact vs lossy bitmap**

PostgreSQL only.

```
BEGIN;

SET LOCAL work_mem = '64kB';

EXPLAIN (ANALYZE, BUFFERS)
SELECT order_id, shipped_at
FROM orders
WHERE user_id BETWEEN 10000 AND 30000;

ROLLBACK;
```

Repeat:

```
BEGIN;

SET LOCAL work_mem = '64MB';

EXPLAIN (ANALYZE, BUFFERS)
SELECT order_id, shipped_at
FROM orders
WHERE user_id BETWEEN 10000 AND 30000;

ROLLBACK;
```

Compare:

```
Heap Blocks: exact
Heap Blocks: lossy
Rows Removed by Index Recheck
Execution Time
```

If PostgreSQL chooses a sequential scan instead, you can temporarily discourage it in an isolated laboratory transaction:

```
SET LOCAL enable_seqscan = off;
```

You may also need to adjust the query range or available competing access paths.

The purpose is to observe bitmap behavior, not to recommend disabling sequential scans in production.

## **Laboratory 07 — Investigate PostgreSQL visibility**

Start with the covering index from Laboratory 03.

Run:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Record `Heap Fetches`.

In the disposable database, update some rows:

```
UPDATE orders
SET total_amount = total_amount + 1
WHERE user_id = 1001
  AND status = 'completed';
```

Run the actual plan again.

Then:

```
VACUUM (ANALYZE) orders;
```

Capture another plan.

| Stage         | Heap Fetches | Buffer accesses | Time |
| ------------- | ------------ | --------------- | ---- |
| Initial       |              |                 |      |
| After updates |              |                 |      |
| After vacuum  |              |                 |      |

The purpose is to observe how table modifications and visibility maintenance influence index-only execution.

## **Laboratory 08 — Compare competing indexes**

Create these candidates in the disposable environment:

```
CREATE INDEX idx_orders_status
ON orders (status);

CREATE INDEX idx_orders_status_created
ON orders (status, created_at);
```

Query:

```
SELECT order_id, total_amount
FROM orders
WHERE status = 'cancelled'
  AND created_at >= '2026-01-01'
  AND created_at < '2026-02-01';
```

Investigate whether the optimiser chooses:

```
Separate single-column index
Composite index
BitmapAnd
Index Merge
Table Scan
```

The expected learning outcome is understanding how the database evaluates competing access paths.

Do not force every engine to choose the same operator.

# **17. Production troubleshooting framework**

## **17.1 Access-path investigation decision tree**

## **17.2 Access-operator red flags**

| Observation                                      | Likely investigation                               |
| ------------------------------------------------ | -------------------------------------------------- |
| Full scan returns only a few records             | Missing or unsuitable access path                  |
| Index Seek reads millions of records             | Broad range, weak selectivity                      |
| Rows read greatly exceed output rows             | Residual filtering                                 |
| Thousands of Key Lookup executions               | Missing covering columns                           |
| RID Lookup performs excessive work               | Repeated heap access or forwarded records          |
| PostgreSQL Index Only Scan has many Heap Fetches | Visibility-map coverage                            |
| B-tree bitmap has many lossy blocks              | Bitmap memory or excessive candidates              |
| BRIN bitmap has lossy blocks                     | Range-summary selectivity and physical correlation |
| MySQL Index Merge processes large candidate sets | Competing composite or single-index alternatives   |
| High logical reads with no physical reads        | Excessive cached work                              |
| Unexpected partition access                      | Partition pruning conditions                       |
| Index exists but is not used                     | Cost, statistics, predicate shape or index design  |

## **17.3 Which metrics should you collect?**

| Metric               | SQL Server        | PostgreSQL                                  | MySQL                                    |
| -------------------- | ----------------- | ------------------------------------------- | ---------------------------------------- |
| Actual output rows   | Actual Rows       | actual rows × loops                         | actual rows × loops                      |
| Candidate rows       | Actual Rows Read  | Output plus applicable removed-row counters | Iterator output and examined-row metrics |
| Execution count      | Actual Executions | loops                                       | loops                                    |
| Page access          | STATISTICS IO     | BUFFERS                                     | Additional storage instrumentation       |
| Base-table retrieval | Key/RID Lookup    | Heap access, Heap Fetches                   | Secondary-to-clustered access            |
| Search condition     | Seek Predicate    | Index Cond                                  | Access condition                         |
| Residual condition   | Predicate         | Filter                                      | Filter / attached condition              |
| Index-only evidence  | Covered access    | Index Only Scan                             | Using index                              |
| Elapsed time         | STATISTICS TIME   | Execution Time                              | EXPLAIN ANALYZE and Performance Schema   |

The PostgreSQL and MySQL formulas apply to ordinary per-loop row counters; SQL Server properties may already aggregate executions and threads.

# **18. Connecting physical access operators to p50, p95 and p99**

Physical access problems frequently affect different customer requests in different ways.

Suppose most users have approximately ten orders, but a few exceptional users have hundreds of thousands.

An index plus lookup plan may perform well for ordinary users while causing poor tail latency for unusually large customers.

Noncovering index

Composite covering index

0 ms700 ms1.4K ms2.1K ms2.8K msp50p75p95p99

| Percentile | Before   | After | Reduction |
| ---------- | -------- | ----- | --------- |
| p50        | 8 ms     | 5 ms  | 37.5%     |
| p75        | 15 ms    | 8 ms  | 46.7%     |
| p95        | 250 ms   | 20 ms | 92%       |
| p99        | 2,500 ms | 75 ms | 97%       |

These hypothetical results illustrate why eliminating expensive lookup patterns can have a much larger effect on tail latency than median latency.

A production validation must also measure write latency, throughput, database size and index-maintenance overhead.

Improving one read query at the expense of the entire write workload is not necessarily a successful optimization.

# **19. Lesson 03 — Reference cheat sheet**

## **Physical access operator selection**

| Situation                               | Access strategy worth investigating       |
| --------------------------------------- | ----------------------------------------- |
| Retrieve one record by primary key      | Targeted index access                     |
| Retrieve a small selective range        | Index Seek / Index Scan                   |
| Retrieve moderate scattered records     | Bitmap access or locality-aware retrieval |
| Retrieve most of a table                | Table or clustered-index scan             |
| Retrieve only indexed columns           | Covering access                           |
| Retrieve missing nonindexed columns     | Base-table lookup                         |
| Combine independent AND predicates      | Composite index or index intersection     |
| Combine independent OR predicates       | BitmapOr / Index Merge                    |
| Search strongly time-correlated storage | BRIN, partition pruning or B-tree         |
| Retrieve an ordered top-N result        | Ordered index access                      |

## **Essential formulas**

| Calculation                        | Formula                                      |
| ---------------------------------- | -------------------------------------------- |
| Approximate records per page       | Usable page bytes / average record bytes     |
| Approximate data pages             | Total records / records per page, rounded up |
| Selectivity                        | Qualifying records / total records × 100     |
| Candidate amplification            | Candidate records / output records           |
| Lookup page work                   | Lookup count × average page accesses         |
| Logical page volume                | Logical page accesses × page size            |
| Buffer hit ratio                   | Hits / (hits + reads) × 100                  |
| Q-error                            | max(actual / estimated, estimated / actual)  |
| Total output for per-loop counters | Actual rows × loops                          |
| Speedup                            | Before time / after time                     |

## **Five rules that matter most**

1. **An Index Seek is not proof of efficient access.** Inspect the range, records read and associated lookups.
2. **A Table Scan is not automatically a bad plan.** It may be the cheapest way to retrieve a large result.
3. **A covering index solves missing-column retrieval, not every performance problem.**
4. **Accurate cardinality estimates do not guarantee low read amplification.**
5. **Always measure actual work before and after changing an access path.**

# **20. Official documentation**

For deeper implementation details, use the following engine documentation.

| Database   | Reference                                                                                                                                                                      |
| ---------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| SQL Server | [Logical and physical Showplan operators](https://learn.microsoft.com/en-us/sql/relational-databases/showplan-logical-and-physical-operators-reference?utm_source=chatgpt.com) |
| SQL Server | [Index architecture and design guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-index-design-guide?utm_source=chatgpt.com)                         |
| SQL Server | [SET STATISTICS IO](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-statistics-io-transact-sql?utm_source=chatgpt.com)                                              |
| SQL Server | [Filtered indexes](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/create-filtered-indexes?utm_source=chatgpt.com)                                          |
| PostgreSQL | [Using EXPLAIN](https://www.postgresql.org/docs/18/using-explain.html?utm_source=chatgpt.com)                                                                                  |
| PostgreSQL | [Index-only scans](https://www.postgresql.org/docs/18/indexes-index-only-scans.html?utm_source=chatgpt.com)                                                                    |
| PostgreSQL | [Combining multiple indexes](https://www.postgresql.org/docs/18/indexes-bitmap-scans.html?utm_source=chatgpt.com)                                                              |
| PostgreSQL | [Multicolumn indexes](https://www.postgresql.org/docs/18/indexes-multicolumn.html?utm_source=chatgpt.com)                                                                      |
| PostgreSQL | [BRIN indexes](https://www.postgresql.org/docs/18/brin.html?utm_source=chatgpt.com)                                                                                            |
| MySQL      | [EXPLAIN output format](https://dev.mysql.com/doc/refman/8.4/en/explain-output.html?utm_source=chatgpt.com)                                                                    |
| MySQL      | [Clustered and secondary indexes](https://dev.mysql.com/doc/refman/8.4/en/innodb-index-types.html?utm_source=chatgpt.com)                                                      |
| MySQL      | [Index Merge optimization](https://dev.mysql.com/doc/refman/8.4/en/index-merge-optimization.html?utm_source=chatgpt.com)                                                       |
| MySQL      | [Index Condition Pushdown](https://dev.mysql.com/doc/refman/8.4/en/index-condition-pushdown-optimization.html?utm_source=chatgpt.com)                                          |
| MySQL      | [Multi-Range Read optimization](https://dev.mysql.com/doc/refman/8.4/en/mrr-optimization.html?utm_source=chatgpt.com)                                                          |

**Validation scope:** This lesson uses SQL Server rowstore, PostgreSQL 18 and MySQL 8.4 InnoDB as its primary technical reference points. The execution plans, numerical benchmarks and expected laboratory outcomes are illustrative. The laboratory scripts have not been executed against live instances of these three engines.

# **Next lesson — Lesson 04**

## **Join Algorithms: Nested Loop, Hash Join & Merge Join**

Now that we understand how the database retrieves records, the next step is understanding how it combines records from multiple tables.

**Nested Loop**

Repeated inner access

**Hash Join**

Build and probe

**Merge Join**

Ordered input matching

Lesson 04 will cover:

| Topic                        | Deep-dive focus                                          |
| ---------------------------- | -------------------------------------------------------- |
| Nested Loop                  | Outer and inner inputs, lookup amplification             |
| Index Nested Loop            | Parameterized index access                               |
| Hash Join                    | Hash tables, buckets, collisions, build and probe        |
| Hash spills                  | Batches, memory grants and temporary storage             |
| Merge Join                   | Sorted inputs and duplicate-key handling                 |
| Many-to-many joins           | Cardinality explosion                                    |
| Semi Join                    | EXISTS and IN strategies                                 |
| Anti Join                    | NOT EXISTS and null-sensitive behavior                   |
| Outer Join                   | Predicate placement and row preservation                 |
| Join reordering              | How the optimiser selects join order                     |
| Adaptive Join                | Runtime strategy selection in supported SQL Server plans |
| Join algorithm tipping point | Cost models and input-size decisions                     |
| Full six-table anchor query  | Operator-by-operator investigation                       |
| Practical laboratories       | Reproduce and diagnose different join strategies         |

The connection between Lesson 03 and Lesson 04 is particularly important: a Nested Loop Join can turn an otherwise inexpensive Index Seek into millions of repeated operations.

Understanding that interaction is essential for diagnosing complex SQL queries.

Start Lesson 04 — Join Algorithms&#x20;
