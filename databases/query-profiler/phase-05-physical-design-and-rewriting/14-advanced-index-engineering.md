---
status: learning
tags: [databases, query-profiler, physical-design-and-rewriting]
updated: 2026-12
---

# **Lesson 14 — Advanced Index Engineering, Physical Database Design & Workload Optimization**

Phase 5 — Advanced Physical Database Design & Enterprise Performance Engineering

In Lessons 01–13, we studied the database engine from SQL compilation, query optimization and physical execution all the way down to CPU scheduling, memory management, physical pages, transaction logging and crash recovery.

Now we will combine those concepts into a practical engineering discipline: **designing an indexing strategy for an entire database workload, rather than simply creating indexes for individual slow queries.**

Consider an enterprise payment platform with:

- 500 million payment transactions.
- Billions of financial ledger entries.
- Thousands of concurrent transactional requests.
- Real-time fraud detection.
- Historical reporting and reconciliation.
- Strict consistency, durability and recovery requirements.

Creating an index might improve a reporting query from 30 seconds to 20 milliseconds. But that same index might increase transaction-log generation, reduce insert throughput, consume buffer-pool capacity and introduce additional maintenance costs.

A professional database engineer must evaluate both sides of that equation.

## **Lesson roadmap**

| Section | Topic                                         |
| ------- | --------------------------------------------- |
| 01      | Index engineering principles                  |
| 02      | Physical index architecture                   |
| 03      | Composite indexes and key ordering            |
| 04      | Equality, range and sorting predicates        |
| 05      | Covering indexes and included columns         |
| 06      | Filtered and partial indexes                  |
| 07      | Expression and functional indexes             |
| 08      | SARGability and implicit conversions          |
| 09      | Index intersection and union                  |
| 10      | Index skip scans                              |
| 11      | Clustered-key engineering                     |
| 12      | Unique indexes and constraints                |
| 13      | Columnstore architecture                      |
| 14      | PostgreSQL BRIN indexes                       |
| 15      | PostgreSQL GIN indexes                        |
| 16      | PostgreSQL GiST, SP-GiST and hash indexes     |
| 17      | MySQL specialized and invisible indexes       |
| 18      | Partitioned tables and indexes                |
| 19      | Index compression                             |
| 20      | Index selectivity and costing                 |
| 21      | Read/write break-even calculations            |
| 22      | Redundant and overlapping indexes             |
| 23      | Missing-index recommendations                 |
| 24      | Index usage and runtime monitoring            |
| 25      | Index maintenance and lifecycle management    |
| 26      | Workload-driven index selection               |
| 27      | Enterprise banking and payment indexes        |
| 28      | Before-and-after execution-plan optimizations |
| 29      | Complete six-table database investigation     |
| 30      | Practical laboratories                        |
| 31      | Production readiness and reference guide      |

Reference platforms:

| Database             | Version     |
| -------------------- | ----------- |
| Microsoft SQL Server | 2022 / 2025 |
| PostgreSQL           | 18          |
| MySQL InnoDB         | 8.4 LTS     |

We will continue using our established six-table e-commerce database.

Our continuing e-commerce workload. Relationships include users to orders, orders to items, products to items and reviews, users to reviews, and categories to products.

All numerical performance measurements and abbreviated execution plans in this lesson are illustrative unless specifically identified otherwise. Laboratory scripts are intended for disposable database environments.

# **1. Index engineering principles**

## **1.1 An index is a physical access structure**

An index is an additional physical representation of data designed to make certain operations more economical.

It may support:

| Operation          | Index benefit                          |
| ------------------ | -------------------------------------- |
| Point lookup       | Locate a specific record               |
| Range search       | Locate an ordered interval             |
| Join               | Retrieve related records efficiently   |
| Sorting            | Produce records in a useful order      |
| Grouping           | Supply ordered grouping keys           |
| Aggregation        | Read narrower covering data            |
| Uniqueness         | Enforce business constraints           |
| Existence checking | Stop after finding a qualifying record |
| Full-text search   | Locate indexed terms                   |
| Spatial search     | Identify spatial relationships         |
| Analytics          | Read compressed column-oriented data   |

An index is not simply a mechanism for making a `WHERE` clause faster.

It can change the entire physical execution strategy.

## **1.2 The complete index cost**

Every index should have a reason to exist.

That reason might be performance, correctness or both.

## **1.3 Index tuning versus index engineering**

| Reactive index tuning          | Workload-driven index engineering                  |
| ------------------------------ | -------------------------------------------------- |
| Fix one slow query             | Optimize the complete workload                     |
| Examine one execution plan     | Examine query families and parameter distributions |
| Create recommended indexes     | Evaluate competing index designs                   |
| Focus on read latency          | Evaluate reads, writes and concurrency             |
| Ignore long-term maintenance   | Include storage and recovery costs                 |
| Optimize an isolated benchmark | Validate production-like throughput                |
| Accumulate indexes             | Consolidate and manage an index portfolio          |

The objective is not to create the maximum number of useful indexes.

The objective is to maintain the smallest practical collection of indexes that satisfies correctness and workload-performance requirements.

## **1.4 Index engineering lifecycle**

An index that was appropriate six months ago might no longer be appropriate after changes in data distribution, application behavior or business requirements.

# **2. Physical index architecture**

## **2.1 Review of B-tree access**

Recall Lessons 03 and 13.

A B-tree organizes searchable keys into a hierarchy of pages.

The index provides logarithmic-style navigation through an ordered structure.

For a simplified B-tree:

\\[ H \approx 1+\left\lceil\log_F(L)\right\rceil \\]

Where:

- \\(H\\) is the modeled tree height.
- \\(F\\) is the average internal fan-out.
- \\(L\\) is the number of leaf pages.

Actual tree shape depends on page capacity, key width, variable-length entries, density and implementation.

## **2.2 Why key width matters**

Suppose an index contains 50 million leaf entries, with 8,000 usable bytes per page in a simplified model.

| Leaf entry width | Entries/page | Approximate leaf pages |
| ---------------- | ------------ | ---------------------- |
| 16 bytes         | 500          | 100,000                |
| 32 bytes         | 250          | 200,000                |
| 64 bytes         | 125          | 400,000                |
| 128 bytes        | 62           | 806,452                |

Doubling index-entry width can approximately double the required leaf-page capacity.

It can also reduce internal fan-out if the additional bytes are part of internal routing keys.

This is why narrow search keys and carefully selected payload columns matter.

## **2.3 Cross-engine base-row lookup**

SQL Server

Nonclustered index

Clustered key / RID

Clustered leaf / heap

PostgreSQL

B-tree index

Heap TID

Heap tuple

InnoDB

Secondary index

Primary key

Clustered leaf

A noncovering index lookup can require an additional access to the base record.

SQL Server and InnoDB also propagate applicable clustered-key columns into secondary index entries. PostgreSQL ordinarily uses physical heap tuple identifiers instead.

These architectural differences determine the correct index design for each engine.

Official reference material:&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+2



# **3. Composite indexes and key ordering**

Composite indexes are among the most important tools in relational database performance engineering.

A composite index contains multiple search-key columns in a defined order.

```
CREATE INDEX ix_orders_user_status_date
ON orders(user_id, status, created_at);
```

This is fundamentally different from creating three independent indexes.

```
CREATE INDEX ix_orders_user
ON orders(user_id);

CREATE INDEX ix_orders_status
ON orders(status);

CREATE INDEX ix_orders_date
ON orders(created_at);
```

The composite index maintains a combined ordering relationship.

## **3.1 Lexicographical ordering**

Consider these records:

| user_id | status    | created_at |
| ------- | --------- | ---------- |
| 1001    | completed | 2026-10-01 |
| 1001    | completed | 2026-10-05 |
| 1001    | pending   | 2026-10-02 |
| 1001    | pending   | 2026-10-08 |
| 1002    | completed | 2026-10-03 |
| 1002    | completed | 2026-10-09 |
| 1002    | pending   | 2026-10-04 |

An index on `(user_id, status, created_at)` orders entries first by user ID, then by status within each user, then by date within each user/status combination.

### **Composite B-tree leaf ordering**

Query:

```
SELECT *
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

The index can locate the beginning of the matching range and traverse the relevant contiguous entries.

The database does not need to search every user or every status group.

## **3.2 The leftmost-prefix principle**

For an index on:

```
(A, B, C)
```

The conventional efficient search prefixes are:

```
(A)
(A, B)
(A, B, C)
```

| Predicate                    | Conventional access efficiency                                            |
| ---------------------------- | ------------------------------------------------------------------------- |
| A = 10                       | Good leading-key access                                                   |
| A = 10 AND B = 20            | More selective contiguous access                                          |
| A = 10 AND B = 20 AND C = 30 | Highly targeted access                                                    |
| B = 20                       | Leading key absent                                                        |
| C = 30                       | Leading keys absent                                                       |
| A = 10 AND C = 30            | Can constrain A; C may require additional filtering or skip-scan behavior |

Do not interpret this as meaning that an index is completely unusable whenever a leading column is absent.

An engine can still scan the index, evaluate additional predicates from it, or use an eligible skip-scan optimization.

PostgreSQL 18 and MySQL 8.4 support applicable B-tree skip-scan strategies, which we will examine in Section 10.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



## **3.3 Interactive composite-index simulator**

### **Composite index access simulator**

Index order: (user_id, status, created_at)

Leading key: user_id1001

Second key: statuscompleted

Third key: created_at

All datesOct 5 onward

| user_id | status    | date   | Access |
| ------- | --------- | ------ | ------ |
| 1001    | completed | Oct 1  | Match  |
| 1001    | completed | Oct 10 | Match  |
| 1001    | pending   | Oct 1  | Skip   |
| 1001    | pending   | Oct 10 | Skip   |
| 1002    | completed | Oct 1  | Skip   |
| 1002    | completed | Oct 10 | Skip   |
| 1002    | pending   | Oct 1  | Skip   |
| 1002    | pending   | Oct 10 | Skip   |
| 1003    | completed | Oct 1  | Skip   |
| 1003    | completed | Oct 10 | Skip   |
| 1003    | pending   | Oct 1  | Skip   |
| 1003    | pending   | Oct 10 | Skip   |

Modeled entries examined

# **2**

Qualifying entries

# **2**

Simplified contiguous-prefix access model. It intentionally excludes skip scans, multiple disjoint ranges and other optimizer transformations.

Try removing the `user_id` restriction.

You will see why a predicate on a trailing index column can be logically selective while providing a less economical conventional access path.

# **4. Equality, range and ordering predicates**

## **4.1 The equality-range-ordering design principle**

Consider:

```
SELECT
    order_id,
    total_amount,
    created_at
FROM orders
WHERE user_id = 1001
  AND status = 'completed'
  AND created_at >= '2026-10-01'
  AND created_at <  '2026-11-01'
ORDER BY created_at DESC;
```

A natural candidate is:

```
CREATE INDEX ix_orders_user_status_date
ON orders
(
    user_id,
    status,
    created_at DESC
);
```

Its key roles are:

| Column     | Role                                    |
| ---------- | --------------------------------------- |
| user_id    | Equality restriction                    |
| status     | Equality restriction                    |
| created_at | Range restriction and required ordering |

The equality columns establish the search prefix.

The date column narrows the interval and supplies a useful order.

## **4.2 Why a range can limit subsequent navigation**

Compare:

```
Index A: (user_id, status, created_at)
Index B: (created_at, user_id, status)
```

Suppose:

```
Orders within October:           5,000,000
Orders for user 1001 in October:        500
Completed orders for that user:        200
```

A conventional date-first range scan could examine entries across the entire October interval and then filter by user and status.

The user/status/date index can directly target the more specific interval.

### **Illustrative candidate-entry population**

Date-first conventional range

**5,000,000**

User/status/date range

**200**

Potential 25,000× difference in examined entries under the stated conventional range-access assumptions. Actual optimizers may use other strategies.

However, if your dominant workload is a global monthly report, the date-first index might be more useful.

This is why index order must reflect query families, not merely individual column selectivity.

## **4.3 The most-selective-column-first myth**

Suppose both columns are constrained by equality:

```
WHERE tenant_id = 20
  AND payment_status = 'settled'
```

Either of these index orders can establish a fully constrained equality prefix:

```
(tenant_id, payment_status)
(payment_status, tenant_id)
```

For this exact predicate, the resulting matching key population is generally the same.

The more selective leading column is not automatically the better choice.

Instead, investigate:

| Design consideration | Question                                                      |
| -------------------- | ------------------------------------------------------------- |
| Prefix reuse         | Which column is frequently queried independently?             |
| Ordering             | Which trailing columns can satisfy ORDER BY?                  |
| Tenant locality      | Should tenant-specific records be physically grouped?         |
| Statistics           | Which leading-column distribution is important?               |
| Compression          | How do repeated leading values affect representation?         |
| Write pattern        | Does the key create localized or distributed insert pressure? |
| Other queries        | Which ordering supports more of the workload?                 |

For a multi-tenant OLTP application, `tenant_id` is often a useful leading column because tenant-scoped access is a dominant workload pattern.

That is a workload-specific design decision, not a universal rule.

## **4.4 Index ordering and TOP/LIMIT**

Consider:

```
SELECT
    order_id,
    created_at,
    total_amount
FROM orders
WHERE user_id = 1001
ORDER BY created_at DESC, order_id DESC
LIMIT 20;
```

SQL Server uses `TOP (20)` instead of `LIMIT`.

Without a suitable ordered index:

```
Access all qualifying user orders
             |
Sort by created_at and order_id
             |
Return first 20
```

Candidate:

```
CREATE INDEX ix_orders_recent
ON orders
(
    user_id,
    created_at DESC,
    order_id DESC
);
```

Potential optimized plan:

```
Targeted ordered index access
             |
Stop after sufficient qualifying rows
             |
Return 20
```

The index changes both the access path and the sorting requirement.

## **4.5 Mixed ascending and descending keys**

An ascending B-tree can generally be traversed backward for the complete reverse ordering.

An index on:

```
(created_at ASC, order_id ASC)
```

can support the reverse ordering:

```
created_at DESC, order_id DESC
```

But this mixed ordering is different:

```
ORDER BY created_at DESC, order_id ASC;
```

A matching mixed-direction index may be necessary to avoid an explicit Sort.

```
CREATE INDEX ix_orders_mixed
ON orders(created_at DESC, order_id ASC);
```

For nullable columns, also account for the engine's NULL-ordering rules.

## **4.6 Grouping with an ordered index**

```
SELECT
    user_id,
    SUM(total_amount)
FROM orders
GROUP BY user_id;
```

A suitable index ordered by `user_id` can enable applicable streaming aggregation.

```
Ordered index access
          |
Stream Aggregate / GroupAggregate
          |
Return grouped records
```

This may avoid a large Sort or Hash Aggregate.

The optimizer can still choose another plan if the ordered index is wide, requires many base-row lookups or is otherwise more expensive.

# **5. Covering indexes and included columns**

## **5.1 What does covering mean?**

An index covers a query when it provides the required column values without needing ordinary base-table retrieval for missing columns.

Covering is a property of the relationship between an index and a query.

An index is not inherently covering for every query against the table.

Original query:

```
SELECT
    order_id,
    total_amount,
    created_at
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

A search index on:

```
(user_id, status)
```

can locate qualifying entries, but it may not contain `total_amount` and `created_at`.

## **5.2 Key columns versus payload columns**

Conceptual SQL Server/PostgreSQL INCLUDE architecture. The actual physical locator and internal representation differ by engine.

Key columns define the index's searchable ordering.

Included columns supply additional data without becoming ordinary search-key columns.

## **5.3 SQL Server implementation**

```
CREATE INDEX IX_orders_cover
ON dbo.orders
(
    user_id,
    status
)
INCLUDE
(
    created_at,
    total_amount
);
```

Assuming `order_id` is the clustered key, it is already available through the applicable nonclustered index representation.

Before:

```
Nested Loops
 ├─ Index Seek on IX_orders_user_status
 └─ Key Lookup on clustered primary key
```

After:

```
Index Seek on IX_orders_cover
```

The Key Lookup can disappear.

## **5.4 PostgreSQL implementation**

```
CREATE INDEX ix_orders_cover
ON orders
(
    user_id,
    status
)
INCLUDE
(
    order_id,
    created_at,
    total_amount
);
```

Potential plan:

```
Index Only Scan using ix_orders_cover
  Index Cond:
    ((user_id = 1001)
     AND (status = 'completed'))

  Heap Fetches: 0
```

The important qualification is `Heap Fetches`.

PostgreSQL must establish tuple visibility. If the relevant heap pages are not marked all-visible, an Index Only Scan can still access the heap.

Furthermore, PostgreSQL B-tree indexes with included columns do not use B-tree deduplication. Adding payload to an index with many duplicate keys may therefore increase its footprint more than a simple payload-width calculation suggests.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



## **5.5 MySQL implementation**

MySQL InnoDB does not offer SQL Server/PostgreSQL-style `INCLUDE` syntax for ordinary B-tree indexes.

Instead, append the required additional columns:

```
CREATE INDEX ix_orders_cover
ON orders
(
    user_id,
    status,
    created_at,
    total_amount
);
```

If `order_id` is the InnoDB primary key, it is already represented in the secondary index.

Illustrative EXPLAIN output:

```
type: ref

key: ix_orders_cover

Extra: Using index
```

`Using index` generally indicates covering access.

Do not confuse it with:

```
Using index condition
```

That indicates Index Condition Pushdown, which can reduce unnecessary base-row retrieval but does not itself establish that the query is covering.

## **5.6 Before-and-after lookup amplification**

Suppose:

```
Matching index entries: 20,000
Average modeled base-row lookup: 3 logical pages
```

Lookup-related page accesses:

\\[ 20,000\times3=60,000 \\]

If a covering index instead needs approximately 200 leaf pages and three initial navigation pages:

\\[ 200+3=203 \\]

The simplified comparison is:

Noncovering lookup work

# **60,000**

Modeled logical page accesses

Covering access work

# **203**

Modeled logical page accesses

Actual results depend on page reuse, prefetching, index width and visibility behavior.

## **5.7 The danger of over-covering**

Consider:

```
CREATE INDEX ix_everything
ON orders(user_id, status)
INCLUDE
(
    order_id,
    total_amount,
    created_at,
    shipped_at
);
```

This might be reasonable for a particular workload.

But continuously adding every new projected column creates an increasingly wide copy of the base data.

Potential problems:

- Larger leaf pages and more total index pages.
- Lower cache residency.
- More index maintenance when included values change.
- Additional logging and backups.
- Increased build and maintenance duration.
- Larger PostgreSQL tuple versions and fewer HOT opportunities when indexed payload changes.

**Include only the payload that produces a measurable workload benefit.**

# **6. Filtered and partial indexes**

Large tables frequently contain a small subset of records that receives a disproportionately large amount of application attention.

Examples:

| Table                | Frequently accessed subset |
| -------------------- | -------------------------- |
| payments             | Pending or failed payments |
| orders               | Orders awaiting shipment   |
| reconciliation_items | Unreconciled records       |
| users                | Active users               |
| jobs                 | Unprocessed jobs           |
| fraud_alerts         | Open alerts                |
| ledger_imports       | Unvalidated entries        |

An ordinary index contains entries for the complete table.

A filtered or partial index can contain only records satisfying a defined predicate.

## **6.1 Physical architecture**

Suppose an orders table contains 50 million records:

### **Orders table distribution**

47M completed or cancelled

Pending orders: 3 million (6%)

**Full index**

# **50M**

Index entries

**Pending-only index**

# **3M**

Index entries

94% fewer entries, before considering differences in key width and page density.

For the same modeled 40-byte leaf-entry width:

Full index payload:

\\[ 50M\times40=2,000,000,000\text{ bytes} \\]

Filtered index payload:

\\[ 3M\times40=120,000,000\text{ bytes} \\]

The smaller index can consume less memory, storage and maintenance work.

## **6.2 SQL Server filtered index**

```
CREATE INDEX IX_orders_pending
ON dbo.orders
(
    created_at,
    order_id
)
INCLUDE
(
    user_id,
    total_amount
)
WHERE status = 'pending';
```

Query:

```
SELECT TOP (100)
    order_id,
    user_id,
    total_amount,
    created_at

FROM dbo.orders

WHERE status = 'pending'

ORDER BY
    created_at,
    order_id;
```

Potential plan:

```
Top — 100 rows
 └─ Index Scan on IX_orders_pending
       Ordered = True
```

Notice that an Index Scan is not necessarily a problem.

The engine can scan the beginning of a small, appropriately ordered filtered index and stop after obtaining the required records.

## **6.3 PostgreSQL partial index**

```
CREATE INDEX ix_orders_pending
ON orders
(
    created_at,
    order_id
)
INCLUDE
(
    user_id,
    total_amount
)
WHERE status = 'pending';
```

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT
    order_id,
    user_id,
    total_amount,
    created_at

FROM orders

WHERE status = 'pending'

ORDER BY
    created_at,
    order_id

LIMIT 100;
```

Potential plan:

```
Limit
  -> Index Only Scan using ix_orders_pending
       Heap Fetches: 12
```

Partial indexes can be particularly effective when the targeted subset is stable enough and substantially smaller than the complete relation.

PostgreSQL supports a broader range of partial-index predicates than SQL Server's filtered-index syntax.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **6.4 Predicate implication**

The optimizer must establish that using the filtered index cannot omit required rows.

For an index defined with:

```
WHERE status = 'pending'
```

Compare:

| Query predicate                       | Logically eligible                            |
| ------------------------------------- | --------------------------------------------- |
| status = 'pending'                    | Yes                                           |
| status = 'pending' AND user_id = 1001 | Yes                                           |
| status = 'completed'                  | No                                            |
| status IN ('pending', 'completed')    | No, not as the sole complete access path      |
| status = unknown_parameter            | Depends on compilation and parameter handling |

Formally:

\\[ Q(x)\Rightarrow I(x) \\]

Where \\(Q(x)\\) is the query predicate and \\(I(x)\\) is the index predicate.

Every row satisfying the query must also satisfy the index condition.

Actual eligibility additionally depends on the optimizer's ability to recognize that implication.

## **6.5 Parameter sensitivity and filtered indexes**

SQL Server:

```
SELECT order_id, created_at
FROM dbo.orders
WHERE status = @status;
```

A reusable plan must remain correct for the applicable parameter values.

If `@status` could contain `completed`, a plan relying exclusively on the pending-only index would be unsafe.

Possible approaches include a dedicated query with a constant status or applicable parameter specialization:

```
SELECT order_id, created_at
FROM dbo.orders
WHERE status = @status
OPTION (RECOMPILE);
```

The current parameter value may then be available for optimization.

However, recompilation introduces its own CPU cost.

PostgreSQL has a related distinction between custom and generic prepared plans. A generic parameterized condition cannot necessarily establish the implication required by a partial index.

These are direct applications of Lesson 10.

## **6.6 MySQL alternatives**

MySQL InnoDB does not provide native general-purpose partial B-tree indexes using a `WHERE` clause.

This is a reasonable full-index alternative:

```
CREATE INDEX ix_orders_pending_queue
ON orders
(
    status,
    created_at,
    order_id
);
```

The status prefix allows efficient navigation to pending orders.

But the index still contains entries for other statuses.

For certain designs, a generated column can encode membership in the desired subset:

```
ALTER TABLE orders

ADD COLUMN pending_created_at DATETIME

GENERATED ALWAYS AS
(
    CASE
        WHEN status = 'pending'
        THEN created_at
        ELSE NULL
    END
) STORED;
```

```
CREATE INDEX ix_orders_pending_generated
ON orders(pending_created_at);
```

Query:

```
SELECT order_id, pending_created_at
FROM orders

WHERE pending_created_at IS NOT NULL

ORDER BY pending_created_at

LIMIT 100;
```

**Important:** InnoDB indexes NULL values. This generated-column index is not physically equivalent to a PostgreSQL partial index or SQL Server filtered index.

The nonpending rows still have applicable index entries.

A separate active-work table or queue can provide a genuinely smaller physical structure, but that is an architectural transformation requiring transactional consistency and lifecycle management.

## **6.7 Filtered-index write maintenance**

Consider an order transitioning between statuses.

| Modification                              | Effect on pending-only index           |
| ----------------------------------------- | -------------------------------------- |
| Insert pending order                      | Insert index entry                     |
| Insert completed order                    | No corresponding filtered entry        |
| Pending → completed                       | Remove applicable entry                |
| Completed → pending                       | Insert applicable entry                |
| Update included amount of pending order   | Maintain included value                |
| Update included amount of completed order | No corresponding filtered-entry update |

The maintenance benefit depends not only on how many rows qualify, but also on how frequently rows move into and out of the filtered population.

# **7. Expression and functional indexes**

A conventional B-tree indexes stored column values.

An expression index indexes the result of a computation.

## **7.1 The problem**

```
SELECT user_id
FROM users
WHERE LOWER(email) = 'customer@example.com';
```

An ordinary index on `email` might not provide a targeted lookup for `LOWER(email)`.

This depends on collation, expression semantics and optimizer capabilities.

An expression index can provide an appropriate searchable representation.

## **7.2 Internal representation**

| Stored email          | Indexed expression    |
| --------------------- | --------------------- |
| Alice\@Example.com    | alice\@example.com    |
| BOB\@example.com      | bob\@example.com      |
| Customer\@Example.com | customer\@example.com |

The expression result becomes the searchable key rather than requiring every stored email to be transformed during the query.

## **7.3 PostgreSQL expression index**

```
CREATE INDEX ix_users_lower_email
ON users
(
    LOWER(email)
);
```

Query:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT user_id
FROM users
WHERE LOWER(email) =
      'customer@example.com';
```

Potential plan:

```
Index Scan using ix_users_lower_email
  Index Cond:
    (lower(email) = 'customer@example.com')
```

A unique expression index can enforce uniqueness according to the expression:

```
CREATE UNIQUE INDEX ux_users_lower_email
ON users(LOWER(email));
```

This implements the selected case-normalization rule.

It does not establish that every real-world email system has identical case and Unicode-normalization semantics. Define the business identity rule deliberately.

## **7.4 SQL Server indexed computed column**

```
ALTER TABLE dbo.users
ADD normalized_email
    AS LOWER(email) PERSISTED;
```

```
CREATE INDEX IX_users_normalized_email
ON dbo.users(normalized_email);
```

Query:

```
SELECT user_id
FROM dbo.users
WHERE normalized_email =
      'customer@example.com';
```

SQL Server can sometimes match an applicable expression in a query to an indexed computed column even when the computed column is not directly referenced.

Explicitly referencing it makes the intended access path clearer.

Indexed computed columns must meet applicable determinism, precision, ownership, data-type and connection-setting requirements.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Inspect:

```
SELECT
    name,
    definition,
    is_persisted,

    COLUMNPROPERTY(
        object_id,
        name,
        'IsDeterministic'
    ) AS is_deterministic,

    COLUMNPROPERTY(
        object_id,
        name,
        'IsPrecise'
    ) AS is_precise

FROM sys.computed_columns

WHERE object_id =
      OBJECT_ID('dbo.users');
```

Required session settings for applicable indexed computed columns and filtered indexes include:

```
SET ANSI_NULLS ON;
SET ANSI_PADDING ON;
SET ANSI_WARNINGS ON;
SET ARITHABORT ON;
SET CONCAT_NULL_YIELDS_NULL ON;
SET QUOTED_IDENTIFIER ON;
SET NUMERIC_ROUNDABORT OFF;
```

`PERSISTED` is not universally required for every indexable computed expression. It is selected here to make the example's stored representation explicit.

## **7.5 MySQL functional key parts**

```
CREATE INDEX ix_users_lower_email
ON users
(
    (LOWER(email))
);
```

The additional parentheses identify an expression key part.

```
EXPLAIN ANALYZE
SELECT user_id
FROM users

WHERE LOWER(email) =
      'customer@example.com';
```

MySQL implements functional key parts using applicable hidden virtual generated columns.

Alternatively, define the generated column explicitly:

```
ALTER TABLE users

ADD COLUMN normalized_email VARCHAR(254)

GENERATED ALWAYS AS
(
    LOWER(email)
) STORED;
```

```
CREATE INDEX ix_users_normalized_email
ON users(normalized_email);
```

The actual expression and its resulting data type must satisfy the applicable functional-index restrictions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **7.6 JSON attribute indexing**

Suppose a payment contains gateway metadata:

```
{
  "provider": "gateway-a",
  "risk_level": "high",
  "external_reference": "TX-1001"
}
```

A frequent lookup searches by `external_reference`.

### **SQL Server**

Assume a `metadata` column containing JSON text:

```
ALTER TABLE dbo.payments

ADD external_reference AS
(
    CONVERT(
        NVARCHAR(100),
        JSON_VALUE(
            metadata,
            '$.external_reference'
        )
    )
);
```

```
CREATE INDEX IX_payments_external_reference
ON dbo.payments(external_reference);
```

The chosen 100-character maximum must be compatible with the business data contract.

Otherwise, conversion may truncate values and create incorrect lookup or uniqueness semantics.

SQL Server 2025 also introduces native JSON-index capabilities for applicable native JSON columns; the computed-column approach above is useful across the stated SQL Server reference versions.

### **PostgreSQL**

Assuming `metadata` is `jsonb`:

```
CREATE INDEX ix_payments_external_reference
ON payments
(
    (metadata ->> 'external_reference')
);
```

Query:

```
SELECT payment_id
FROM payments
WHERE metadata ->> 'external_reference'
      = 'TX-1001';
```

### **MySQL**

Assuming `metadata` is JSON:

```
ALTER TABLE payments

ADD COLUMN external_reference VARCHAR(100)

GENERATED ALWAYS AS
(
    JSON_UNQUOTE(
        JSON_EXTRACT(
            metadata,
            '$.external_reference'
        )
    )
) STORED;
```

```
CREATE INDEX ix_payments_external_reference
ON payments(external_reference);
```

For a frequently queried scalar JSON attribute, a targeted B-tree can be more economical than a broad document-search index.

## **7.7 Expression-index trade-offs**

Expression indexes shift computation from read time into index construction and applicable modification time.

Suppose:

```
Rows examined by original query: 5 million
Expression computation per row:  0.5 microseconds
```

Modeled expression CPU:

\\[ 5,000,000\times0.5\ \mu s=2.5\text{ seconds} \\]

An expression index can avoid performing that computation against every candidate row during each lookup.

But the expression result must now be maintained as relevant source data changes.

The appropriate decision depends on read frequency, modification frequency, expression complexity and storage cost.

# **8. SARGability and implicit conversions**

SARGability describes whether a predicate can be used effectively as a search argument for an applicable access method.

It connects logical SQL expressions to physical index navigation.

## **8.1 Function on an indexed date**

Original SQL Server/MySQL:

```
SELECT *
FROM orders
WHERE YEAR(created_at) = 2026;
```

PostgreSQL equivalent:

```
SELECT *
FROM orders
WHERE EXTRACT(YEAR FROM created_at) = 2026;
```

Conventional range rewrite:

```
SELECT *
FROM orders

WHERE created_at >= '2026-01-01'
  AND created_at <  '2027-01-01';
```

Candidate:

```
CREATE INDEX ix_orders_created_at
ON orders(created_at);
```

The range version directly describes an interval in the existing index ordering.

## **8.2 Why half-open intervals matter**

For timestamp columns, this predicate is frequently incorrect:

```
WHERE created_at BETWEEN
      '2026-10-01' AND '2026-10-31'
```

It may exclude records occurring after midnight on October 31.

Prefer:

```
WHERE created_at >= '2026-10-01'
  AND created_at <  '2026-11-01'
```

This covers the complete intended interval without assuming a particular fractional-second precision.

For banking systems with UTC timestamps and local business-day reporting, establish the correct timezone boundaries before constructing the range.

## **8.3 Common predicate transformations**

| Original predicate                      | Candidate improvement                             |
| --------------------------------------- | ------------------------------------------------- |
| YEAR(created_at) = 2026                 | Half-open date range                              |
| amount + 100 = 500                      | amount = 400, if numeric semantics permit         |
| LOWER(email) = value                    | Appropriate expression/computed index             |
| LIKE 'ABC%'                             | Potential ordered prefix search                   |
| LIKE '%ABC%'                            | Specialized substring/text search                 |
| CAST(indexed_id AS text) = value        | Supply correctly typed search value               |
| COALESCE(status, 'pending') = 'pending' | Explicit NULL-aware predicate or expression index |

Always preserve NULL, collation, numeric overflow and timezone semantics during a rewrite.

A query that returns a different answer is not an equivalent optimization.

## **8.4 SQL Server implicit conversion**

Suppose:

```
CREATE TABLE dbo.lab_reference
(
    reference_code VARCHAR(30) PRIMARY KEY,
    amount DECIMAL(14,2)
);
```

The application sends an `NVARCHAR` parameter:

```
DECLARE @ref NVARCHAR(30) = N'PAY-1001';

SELECT amount
FROM dbo.lab_reference
WHERE reference_code = @ref;
```

Depending on applicable collation and optimizer behavior, a conversion may be applied to the indexed column.

Inspect the actual plan for:

```
CONVERT_IMPLICIT
PlanAffectingConvert
Seek Predicates
Predicate
Actual Number of Rows Read
```

Correctly typed parameter:

```
DECLARE @ref VARCHAR(30) = 'PAY-1001';

SELECT amount
FROM dbo.lab_reference
WHERE reference_code = @ref;
```

The strongest correction is often at the application-driver parameter-binding layer.

Do not indiscriminately cast indexed columns just to make different application types compile successfully.

## **8.5 Seek predicate versus residual predicate**

Suppose an index contains:

```
(user_id, created_at, status)
```

Query:

```
WHERE user_id = 1001
  AND created_at >= '2026-10-01'
  AND status = 'completed'
```

A conventional seek may use:

```
Seek:
    user_id = 1001
    created_at >= October 1
```

Additional filtering:

```
status = completed
```

The trailing status value may be evaluated directly from the index even when it does not narrow the main contiguous navigation interval.

For SQL Server, compare:

```
Actual Number of Rows Read: 100,000
Actual Number of Rows:       1,000
```

The operator is called an Index Seek, but it examines 100 times the required population.

\\[ \text{Entry amplification} = \frac{100000}{1000}=100 \\]

In PostgreSQL, an `Index Cond` does not necessarily mean every listed condition equally reduces the traversed index interval.

In MySQL, inspect `used_key_parts`, `key_len`, attached conditions and applicable index-condition information.

The operator name alone is not sufficient evidence of efficient navigation.

# **9. Index intersection and index union**

So far, we have mostly designed a single index to satisfy a complete search predicate.

Database optimizers can also combine multiple indexes on the same table.

## **9.1 Index intersection**

Consider:

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Existing indexes:

```
CREATE INDEX ix_orders_user
ON orders(user_id);

CREATE INDEX ix_orders_status
ON orders(status);
```

The engine could independently retrieve matching record identifiers from both indexes, then calculate their intersection.

Mathematically:

\\[ R=A\cap B \\]

Where \\(A\\) contains records satisfying the first predicate and \\(B\\) contains records satisfying the second.

## **9.2 Index union**

For an OR predicate:

```
SELECT order_id
FROM orders
WHERE user_id = 1001
   OR status = 'pending';
```

The engine may combine record identifiers using union semantics.

\\[ R=A\cup B \\]

Duplicate identifiers must be handled so that a record satisfying both conditions is not incorrectly returned twice.

## **9.3 Interactive index-combination simulator**

### **Index intersection and union**

Intersection — ANDUnion — OR

**Index A**

1

2

3

4

5

6

7

8

9

10

**Index B**

1

2

3

4

5

6

7

8

9

10

**Combined result**

1

2

3

4

5

6

7

8

9

10

Combined qualifying population

# **2 records**

Matching identifiers: 3, 7

## **9.4 PostgreSQL BitmapAnd and BitmapOr**

PostgreSQL can combine multiple index scans using bitmap operations.

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Potential execution plan:

```
Bitmap Heap Scan on orders
  Recheck Cond:
    ((user_id = 1001)
      AND (status = 'completed'))

  -> BitmapAnd

       -> Bitmap Index Scan on ix_orders_user
            Index Cond: (user_id = 1001)

       -> Bitmap Index Scan on ix_orders_status
            Index Cond: (status = 'completed')
```

A Bitmap Heap Scan can organize base-table retrieval by heap block rather than immediately fetching each tuple in index-key order.

This can improve access locality.

However, bitmap combination introduces its own construction and processing cost, and ordinary index ordering is generally lost.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **9.5 SQL Server index intersection**

SQL Server can construct plans that combine multiple nonclustered index access paths.

An illustrative shape:

```
Hash Match / Merge Join
 ├─ Index Seek on IX_orders_user
 └─ Index Seek on IX_orders_status
```

The engine can combine qualifying row locators, followed by additional base-record retrieval when needed.

SQL Server does not necessarily expose a dedicated operator named `Index Intersection`.

Also distinguish index intersection from a Bitmap operator used as a filtering mechanism in a parallel join.

## **9.6 MySQL Index Merge**

MySQL supports applicable Index Merge strategies:

| Strategy     | Purpose                                               |
| ------------ | ----------------------------------------------------- |
| Intersection | Combine qualifying identifiers for AND predicates     |
| Union        | Combine qualifying identifiers for OR predicates      |
| Sort-union   | Collect and sort identifiers before combining results |

Illustrative traditional EXPLAIN:

```
type: index_merge

key:
    ix_orders_user,ix_orders_status

Extra:
    Using intersect(ix_orders_user,ix_orders_status);
    Using where
```

Index Merge applies to access paths for a single table. It is not a general mechanism for combining indexes belonging to different joined tables.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **9.7 Composite index versus index intersection**

Suppose:

```
Total orders:                50,000,000
Matching user_id entries:       100,000
Matching status entries:     35,000,000
Matching both predicates:         1,000
```

A simplistic independent-index intersection could require processing a large status-index population.

A composite index on `(user_id,status)` directly targets the combined key interval.

| Strategy                       | Modeled candidate population           |
| ------------------------------ | -------------------------------------- |
| User index and residual filter | 100,000                                |
| Independent index intersection | Potentially millions of identifiers    |
| Composite index                | Approximately 1,000 qualifying entries |

Actual intersection implementations can avoid some work, and the optimizer might not select intersection at all.

The engineering principle is that a frequently executed, stable combination of predicates often justifies a composite index, while independent indexes provide flexibility for more varied query combinations.

# **10. Index skip scans**

A skip scan can exploit a multicolumn index even when its leading column is not explicitly constrained.

## **10.1 Example**

```
CREATE INDEX ix_orders_status_user
ON orders(status, user_id);
```

Suppose `status` has only three distinct values:

```
cancelled
completed
pending
```

Query:

```
SELECT user_id
FROM orders
WHERE user_id = 1001;
```

The ordinary leading-key restriction is absent.

A skip-scan strategy can conceptually perform searches resembling:

```
status = cancelled AND user_id = 1001
status = completed AND user_id = 1001
status = pending   AND user_id = 1001
```

Instead of scanning every leaf entry, the engine can navigate into each relevant leading-key group.

## **10.2 Skip-scan cost model**

Suppose:

```
Index leaf pages: 100,000
Distinct leading values: 4
Navigation cost/search: 3 page accesses
Matching leaf work/search: 2 pages
```

Simplified skip-scan cost:

\\[ 4\times(3+2)=20 \\]

Approximately 20 modeled page accesses, compared with a complete 100,000-page index traversal.

But if the leading column contains 100,000 distinct values:

\\[ 100000\times5=500000 \\]

The repeated navigation strategy could become more expensive than a scan.

The number of distinct leading values is therefore a critical consideration.

## **10.3 PostgreSQL 18**

```
CREATE INDEX ix_orders_status_user
ON orders(status, user_id);
```

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT user_id
FROM orders
WHERE user_id = 1001;
```

An eligible plan might report:

```
Index Only Scan using ix_orders_status_user

  Index Cond: (user_id = 1001)

  Index Searches: 3

  Heap Fetches: 0
```

PostgreSQL 18 can use repeated B-tree searches when this is estimated to be more economical than traversing a larger portion of the index.

`Index Searches` is useful evidence, but multiple searches can also arise from other access patterns.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



## **10.4 MySQL 8.4**

MySQL supports Skip Scan range access under specific eligibility requirements.

A suitable teaching query is:

```
CREATE INDEX ix_orders_status_date
ON orders(status, created_at);
```

```
EXPLAIN
SELECT status, created_at
FROM orders
WHERE created_at >= '2026-12-01';
```

Potential evidence:

```
type: range
key: ix_orders_status_date
Extra: Using index for skip scan
```

Eligibility is more restrictive than simply having a low-cardinality leading column. Query shape, covering requirements, range predicates and optimizer costing matter.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



Inspect:

```
SHOW VARIABLES LIKE 'optimizer_switch';
```

A session-level experiment can compare:

```
SET SESSION optimizer_switch = 'skip_scan=off';
```

Restore the previous configuration after testing.

## **10.5 SQL Server**

Do not assume SQL Server provides a direct general-purpose equivalent of PostgreSQL 18's or MySQL's B-tree skip-scan feature.

SQL Server can use multiple seeks, disjoint ranges, scans and optimizer transformations where appropriate.

A query with only a trailing-column predicate may nevertheless require a broad scan unless another suitable access path exists.

## **10.6 Interactive skip-scan calculator**

### **Skip-scan break-even model**

Distinct leading-key values

**4**

Complete index leaf pages

**100,000**

Modeled page work per search

**5**

Skip-scan work

# **20**

Complete scan work

# **100,000**

**Modeled break-even NDV: 20,000**

This is an equal-page-cost teaching model, not an implementation of any database optimizer's skip-scan costing algorithm.

# **11. Clustered-key engineering**

The clustered key can influence the physical organization and storage requirements of an entire database table.

## **11.1 Primary key versus clustered key**

These concepts are not identical.

| Primary key                                                | Clustered key                                             |
| ---------------------------------------------------------- | --------------------------------------------------------- |
| Logical uniqueness and entity identity                     | Physical organization of applicable base records          |
| Enforces a relational constraint                           | Defines an applicable storage access structure            |
| Should reflect business or surrogate identity requirements | Should consider physical access and modification behavior |

SQL Server allows the primary key to be nonclustered and a different index to be clustered.

InnoDB normally organizes base records around its primary key.

PostgreSQL ordinarily stores table records separately in a heap.

## **11.2 Characteristics of a useful clustered key**

For many OLTP workloads, useful properties include narrow width, stability, uniqueness and good locality.

| Property                | Potential benefit                |
| ----------------------- | -------------------------------- |
| Narrow                  | Smaller secondary-index locators |
| Immutable               | Avoids costly key changes        |
| Unique                  | Clear record identity            |
| Sequential or localized | Better insertion locality        |
| Workload-compatible     | Efficient common access patterns |

There is a trade-off between sequential insertion locality and high-concurrency last-page contention.

## **11.3 Key-width amplification**

Suppose a payments table has 500 million rows and five secondary indexes.

Compare an 8-byte `BIGINT` clustered key with a 16-byte binary identifier.

Additional key payload:

\\[ 500M\times5\times(16-8) \\]

\\[ =20,000,000,000\text{ bytes} \\]

Approximately 18.63 GiB of additional secondary-index key payload.

This assumes the full difference is represented in each entry and is not already part of its key.

### **Clustered-key storage amplification**

Table rows

**500 million**

Secondary indexes

**5**

Alternative locator width

16 bytes24 bytes32 bytes

Additional modeled payload compared with an 8-byte locator

# **18.63 GiB**

Applies to locator-propagation reasoning for SQL Server and InnoDB. Excludes page overhead, compression, base-table growth and changes in B-tree height.

## **11.4 SQL Server design**

A surrogate clustered key can coexist with a unique external business identifier.

```
CREATE TABLE dbo.payments
(
    payment_id BIGINT IDENTITY(1,1) NOT NULL,

    external_id UNIQUEIDENTIFIER NOT NULL,

    account_id BIGINT NOT NULL,
    amount DECIMAL(19,4) NOT NULL,

    created_at DATETIME2 NOT NULL
        DEFAULT SYSUTCDATETIME(),

    CONSTRAINT PK_payments
        PRIMARY KEY CLUSTERED(payment_id),

    CONSTRAINT UQ_payments_external
        UNIQUE NONCLUSTERED(external_id)
);
```

This separates a compact physical locator from the externally visible identifier.

For suitable high-concurrency sequential insert workloads:

```
ALTER INDEX PK_payments
ON dbo.payments
SET (OPTIMIZE_FOR_SEQUENTIAL_KEY = ON);
```

As covered in Lesson 12, measure throughput and applicable latch contention before enabling it as a universal policy.

## **11.5 PostgreSQL design**

```
CREATE TABLE payments
(
    payment_id BIGINT
        GENERATED ALWAYS AS IDENTITY PRIMARY KEY,

    external_id UUID NOT NULL UNIQUE,

    account_id BIGINT NOT NULL,
    amount NUMERIC(19,4) NOT NULL,

    created_at TIMESTAMPTZ NOT NULL
        DEFAULT CURRENT_TIMESTAMP
);
```

The primary key creates a unique index but does not permanently maintain heap rows in primary-key order.

PostgreSQL supports physical reordering through:

```
CLUSTER payments USING payments_pkey;
```

This rewrites the table according to the selected index at that time.

Future inserts and updates do not automatically preserve that organization indefinitely.

`CLUSTER` requires substantial locking and storage resources. It should not be treated as PostgreSQL's exact equivalent of a SQL Server clustered index.

## **11.6 MySQL design**

```
CREATE TABLE payments
(
    payment_id BIGINT NOT NULL AUTO_INCREMENT,
    external_id BINARY(16) NOT NULL,

    account_id BIGINT NOT NULL,
    amount DECIMAL(19,4) NOT NULL,
    created_at DATETIME(6) NOT NULL,

    PRIMARY KEY(payment_id),
    UNIQUE KEY ux_payments_external(external_id)
)
ENGINE = InnoDB;
```

The compact primary key becomes the clustered locator represented in applicable secondary indexes.

Using a binary UUID representation rather than its textual representation can also reduce the external-ID index width.

The application must consistently encode and decode identifiers.

# **12. Unique indexes and constraints**

Indexes can preserve correctness as well as improve performance.

## **12.1 Uniqueness as a business invariant**

Suppose a payment gateway may retry a request.

The database must prevent duplicate processing of the same idempotency identifier.

```
CREATE UNIQUE INDEX ux_payment_idempotency
ON payments
(
    merchant_id,
    idempotency_key
);
```

Assume both columns are defined with appropriate NOT NULL constraints.

The database can now enforce uniqueness under concurrent insert attempts.

An application-side `SELECT` followed by `INSERT` is not a sufficient replacement for this invariant.

Two sessions can both observe that a record does not exist before either inserts it.

## **12.2 Uniqueness and optimizer reasoning**

Consider:

```
SELECT *
FROM payments
WHERE merchant_id = 20
  AND idempotency_key = 'REQUEST-1001';
```

A matching unique key allows the optimizer to establish an upper bound of one matching row for that non-NULL key.

Uniqueness information can also influence join cardinality, join selection and applicable join elimination.

## **12.3 NULL semantics differ**

| Engine     | Ordinary unique-index behavior                                                                                     |
| ---------- | ------------------------------------------------------------------------------------------------------------------ |
| SQL Server | Generally treats NULL as a comparable unique-key value; a single nullable unique column ordinarily allows one NULL |
| PostgreSQL | Allows multiple NULL values by default                                                                             |
| MySQL      | Allows multiple NULL values in applicable unique indexes                                                           |

PostgreSQL supports:

```
CREATE UNIQUE INDEX ux_optional_reference
ON payments(external_reference)
NULLS NOT DISTINCT;
```

This requests uniqueness with NULL values treated as not distinct.

SQL Server can instead enforce uniqueness only for populated values:

```
CREATE UNIQUE INDEX UX_optional_reference
ON dbo.payments(external_reference)
WHERE external_reference IS NOT NULL;
```

Do not assume that migrating a unique constraint across engines preserves all NULL semantics automatically.

## **12.4 Conditional uniqueness**

Business requirement:

> Each customer may have many historical mandates, but at most one active mandate.

SQL Server:

```
CREATE UNIQUE INDEX UX_active_mandate
ON dbo.mandates(customer_id)
WHERE status = 'active';
```

PostgreSQL:

```
CREATE UNIQUE INDEX ux_active_mandate
ON mandates(customer_id)
WHERE status = 'active';
```

MySQL alternative:

```
ALTER TABLE mandates

ADD COLUMN active_customer_id BIGINT

GENERATED ALWAYS AS
(
    CASE
        WHEN status = 'active'
        THEN customer_id
        ELSE NULL
    END
) STORED;
```

```
CREATE UNIQUE INDEX ux_active_mandate
ON mandates(active_customer_id);
```

Assuming `customer_id` is NOT NULL, multiple inactive records can have NULL generated values, while duplicate active-customer values are rejected.

The MySQL index still contains applicable entries for inactive records. It implements the uniqueness rule without providing a true partial physical index.

# **13. SQL Server columnstore index architecture**

Rowstore indexes are excellent for many targeted transactional access patterns.

Columnstore indexes are designed around a different physical representation, particularly useful for large analytical scans.

## **13.1 Rowstore versus columnstore**

### **Row-oriented storage**

### **Column-oriented storage**

An aggregate that needs only Amount may read substantially less data from column-oriented storage.

## **13.2 Rowgroups and column segments**

SQL Server columnstore organizes records into rowgroups.

A compressed rowgroup normally contains up to 1,048,576 rows.

Each represented column has a corresponding segment within a compressed rowgroup.

```
Compressed Rowgroup 1
    ├─ payment_id segment
    ├─ account_id segment
    ├─ amount segment
    ├─ status segment
    └─ created_at segment
```

Rows are logically reconstructed by corresponding positions and applicable engine structures.

## **13.3 Columnstore storage lifecycle**

Conceptual rowgroup lifecycle. Eligible bulk loads can enter compressed storage directly rather than passing through the illustrated delta-store path.

Deletes and updates also introduce applicable deleted-row tracking and maintenance requirements.

## **13.4 Clustered columnstore index**

For an analytical fact table:

```
CREATE TABLE dbo.payment_fact
(
    payment_id BIGINT NOT NULL,
    merchant_id BIGINT NOT NULL,
    account_id BIGINT NOT NULL,
    amount DECIMAL(19,4) NOT NULL,
    currency_code CHAR(3) NOT NULL,
    payment_status VARCHAR(20) NOT NULL,
    created_at DATETIME2 NOT NULL
);
```

```
CREATE CLUSTERED COLUMNSTORE INDEX
    CCI_payment_fact
ON dbo.payment_fact;
```

This uses columnstore as the table's primary physical representation.

An applicable nonclustered rowstore index can support targeted access:

```
CREATE UNIQUE INDEX UX_payment_fact_id
ON dbo.payment_fact(payment_id);
```

## **13.5 Nonclustered columnstore index**

For an existing transactional rowstore table:

```
CREATE NONCLUSTERED COLUMNSTORE INDEX
    NCCI_payments_analytics

ON dbo.payments
(
    account_id,
    amount,
    created_at
);
```

This adds a column-oriented copy of selected data while retaining ordinary rowstore table organization.

This can support operational analytics without moving every transactional access to columnstore.

The additional representation still has storage and maintenance costs.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **13.6 Segment elimination**

Suppose an analytical table contains chronological data.

### **Rowgroup elimination example**

Rowgroup 1

January

Eliminate

Rowgroup 2

February

Eliminate

Rowgroup 3

March

Eliminate

Rowgroup 4

April

Read

Rowgroup 5

May

Eliminate

Rowgroup 6

June

Eliminate

Query requests April only. Effective elimination depends on available segment metadata and the actual distribution of values.

When rowgroup metadata proves that a group cannot contain qualifying values, applicable segments can be skipped.

Poor data clustering can reduce elimination effectiveness.

## **13.7 Columnstore execution plan**

```
SELECT
    merchant_id,
    SUM(amount) AS total_amount

FROM dbo.payment_fact

WHERE created_at >= '20260101'
  AND created_at <  '20260201'

GROUP BY merchant_id;
```

Illustrative plan:

```
Hash Match (Aggregate)
    Execution Mode: Batch
         |
Columnstore Index Scan
    Execution Mode: Batch
    Predicate: January date interval
    Applicable rowgroup elimination
```

Performance can benefit from:

- Reading only required columns.
- Compression.
- Rowgroup elimination.
- Batch-mode execution.
- Applicable predicate and aggregation pushdown.

These benefits are workload-dependent. Batch mode can also be available for eligible rowstore plans; it is not exclusively a columnstore feature.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **13.8 Columnstore storage model**

Suppose:

```
Rows: 100 million
Complete row representation: 160 bytes
Required projected columns: 24 bytes
Compression ratio for projected data: 4:1
```

Full row payload:

\\[ 100M\times160=16\text{ GB} \\]

Projected column payload before compression:

\\[ 100M\times24=2.4\text{ GB} \\]

After modeled 4:1 compression:

\\[ 2.4/4=0.6\text{ GB} \\]

If rowgroup elimination avoids 75% of the applicable compressed data:

\\[ 0.6\times0.25=0.15\text{ GB} \\]

0 GB5 GB10 GB15 GB20 GBFull row payloadProjected columnsCompressed columnsAfter elimination

The calculation illustrates why columnar analytics can achieve large reductions in data movement.

It is not a guarantee of actual compression or scan efficiency.

## **13.9 Columnstore diagnostics**

```
SELECT
    partition_number,
    row_group_id,
    state_desc,
    total_rows,
    deleted_rows,
    size_in_bytes,

    100.0 * deleted_rows
        / NULLIF(total_rows, 0)
        AS deleted_row_pct,

    trim_reason_desc

FROM sys.dm_db_column_store_row_group_physical_stats

WHERE object_id =
      OBJECT_ID('dbo.payment_fact')

ORDER BY
    partition_number,
    row_group_id;
```

Investigate:

| Evidence                        | Potential issue                    |
| ------------------------------- | ---------------------------------- |
| Many small compressed rowgroups | Loading or compression quality     |
| Large delta-store population    | Insufficient compression progress  |
| High deleted-row fraction       | Modification and cleanup pressure  |
| Poor rowgroup elimination       | Overlapping value distributions    |
| Many tiny partitions            | Insufficient records per partition |

## **13.10 Cross-engine columnar comparison**

| Engine       | Core architecture                                                                                                           |
| ------------ | --------------------------------------------------------------------------------------------------------------------------- |
| SQL Server   | Native clustered and nonclustered columnstore indexes                                                                       |
| PostgreSQL   | Ordinary core tables and indexes remain row-oriented; columnar capabilities require other storage extensions or systems     |
| MySQL InnoDB | Ordinary InnoDB storage remains row-oriented; separate analytical products such as HeatWave provide different architectures |

PostgreSQL BRIN is not a columnstore index.

InnoDB page compression is not columnstore storage.

These features solve different physical-design problems.

# **14. PostgreSQL BRIN indexes**

BRIN stands for Block Range INdex.

It is particularly useful for very large tables where indexed values correlate with physical heap location.

## **14.1 BRIN architecture**

Rather than storing a searchable entry for every ordinary record, a BRIN index stores summaries for ranges of heap blocks.

For an ordinary min/max BRIN operator class, each block-range summary can help identify whether the range might contain qualifying values.

BRIN access is lossy: candidate blocks must be checked for actual qualifying tuples.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **14.2 BRIN use cases**

| Good candidate                    | Reason                                         |
| --------------------------------- | ---------------------------------------------- |
| Chronological transaction history | Timestamp correlated with insertion order      |
| Append-only ledger                | Physical locality of increasing identifiers    |
| Event logs                        | Time-based access to recently appended records |
| Sensor readings                   | Ordered ingestion                              |
| Large audit tables                | Small summary index for range filtering        |

A randomly distributed value with almost no physical correlation may make an ordinary min/max BRIN index ineffective.

## **14.3 Create a BRIN index**

```
CREATE INDEX ix_orders_created_brin
ON orders
USING BRIN(created_at)
WITH
(
    pages_per_range = 128,
    autosummarize = on
);
```

With 8 KiB pages:

\\[ 128\times8192=1,048,576 \\]

Each modeled range covers 1 MiB of heap block capacity.

## **14.4 BRIN versus B-tree size**

Suppose a 100 GiB heap has:

\\[ 100\times1024^3/8192 =13,107,200\text{ blocks} \\]

At 128 blocks per range:

\\[ 13,107,200/128=102,400 \\]

Approximately 102,400 block-range summaries.

If a modeled summary occupies 64 bytes:

\\[ 102400\times64=6,553,600\text{ bytes} \\]

Approximately 6.25 MiB of summary payload.

Actual BRIN size also includes index metadata, reverse mapping and other structures.

A B-tree containing one logical entry for each of hundreds of millions of records would generally be much larger.

## **14.5 Read amplification trade-off**

Suppose a query needs ten records.

If all ten are in one 128-block BRIN candidate range, the engine may need to examine a substantial portion of that range.

A B-tree could locate those particular records far more precisely.

BRIN trades precision for a much smaller index representation.

## **14.6 Inspect physical correlation**

```
SELECT
    attname,
    correlation,
    n_distinct

FROM pg_stats

WHERE schemaname = 'public'
  AND tablename = 'orders'

ORDER BY ABS(correlation) DESC NULLS LAST;
```

A correlation near either +1 or −1 indicates stronger monotonic physical ordering.

Correlation alone does not establish BRIN performance. Measure block-range selectivity and actual plans.

## **14.7 BRIN execution plan**

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT COUNT(*)
FROM orders
WHERE created_at >= '2026-12-01'
  AND created_at <  '2026-12-02';
```

Illustrative output:

```
Aggregate
  -> Bitmap Heap Scan on orders

       Recheck Cond:
         created_at >= ...
         AND created_at < ...

       Rows Removed by Index Recheck: 19000

       Heap Blocks: lossy=256

       -> Bitmap Index Scan
            on ix_orders_created_brin
```

The lossy blocks and recheck activity are expected characteristics of BRIN-style access.

Do not mistake them automatically for insufficient `work_mem`.

# **15. PostgreSQL GIN indexes**

GIN stands for Generalized Inverted Index.

It is designed for data values containing multiple searchable components.

## **15.1 Inverted-index architecture**

Suppose three documents contain:

| Document | Terms                    |
| -------- | ------------------------ |
| D1       | payment, failed          |
| D2       | payment, settled         |
| D3       | payment, failed, timeout |

An inverted representation can organize terms into posting information.

Real GIN indexes can use posting lists or posting trees depending on the size and representation of matching populations.

## **15.2 JSONB indexing**

```
CREATE TABLE payment_events
(
    event_id BIGINT PRIMARY KEY,
    payload JSONB NOT NULL
);
```

```
CREATE INDEX ix_events_payload_gin
ON payment_events
USING GIN(payload);
```

Query:

```
SELECT event_id
FROM payment_events
WHERE payload @> '{"risk_level":"high"}';
```

Possible plan:

```
Bitmap Heap Scan on payment_events
  Recheck Cond:
    (payload @> '{"risk_level":"high"}')

  -> Bitmap Index Scan
       on ix_events_payload_gin
```

The chosen operator class determines which operations can use the index.

## **15.3 jsonb_ops versus jsonb_path_ops**

```
CREATE INDEX ix_events_payload_path
ON payment_events

USING GIN
(
    payload jsonb_path_ops
);
```

| Operator class | General characteristic                                                      |
| -------------- | --------------------------------------------------------------------------- |
| jsonb_ops      | Broader supported JSONB search operations                                   |
| jsonb_path_ops | More specialized containment and applicable JSON-path search representation |

The latter can be smaller and more selective for appropriate containment workloads, but it does not support every operation available through the default class.

Choose according to actual predicates rather than assuming one is universally superior.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **15.4 Full-text search**

```
CREATE TABLE support_cases
(
    case_id BIGINT PRIMARY KEY,
    description TEXT NOT NULL
);
```

```
CREATE INDEX ix_cases_fts
ON support_cases

USING GIN
(
    to_tsvector('english', description)
);
```

```
SELECT case_id
FROM support_cases

WHERE to_tsvector('english', description)

      @@ plainto_tsquery(
          'english',
          'payment timeout'
      );
```

The text-search expression used by the query must be compatible with the indexed representation.

Full-text search is based on applicable linguistic and tokenization semantics, not simply arbitrary substring matching.

## **15.5 GIN write amplification**

Suppose each inserted document contains 40 distinct indexable components.

For 100,000 documents:

\\[ 100000\times40=4,000,000 \\]

Four million modeled component-to-record associations.

An inverted index can introduce substantially more maintenance work than a simple scalar B-tree.

GIN supports an applicable fast-update mechanism that can accumulate pending entries before merging them into the main index structure.

This can improve foreground insertion performance, but pending-list cleanup and search overhead must also be considered.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **15.6 GIN versus targeted expression B-tree**

| Query requirement                     | Candidate index                |
| ------------------------------------- | ------------------------------ |
| Exact external reference in JSON      | Expression B-tree              |
| Several unpredictable JSON attributes | GIN                            |
| JSON containment                      | Appropriate GIN operator class |
| Ordered range on scalar JSON value    | Typed expression B-tree        |
| Full-text document search             | GIN on tsvector                |

Do not create a broad GIN index when the workload only needs one scalar JSON property.

# **16. PostgreSQL GiST, SP-GiST and hash indexes**

Not every search problem can be represented effectively through ordinary scalar B-tree ordering.

## **16.1 GiST architecture**

GiST stands for Generalized Search Tree.

It provides an extensible framework for search structures using applicable operator classes.

It can represent relationships involving ranges, geometry, similarity and other specialized data types.

Conceptual spatial-search example. GiST is a framework, not one fixed spatial index implementation.

## **16.2 Range overlap indexing**

Suppose a financial product has effective-dated interest-rate rules.

```
CREATE TABLE interest_rate_rules
(
    rule_id BIGINT PRIMARY KEY,
    product_id BIGINT NOT NULL,

    valid_during TSTZRANGE NOT NULL,

    annual_rate NUMERIC(9,6) NOT NULL
);
```

Create:

```
CREATE INDEX ix_interest_validity
ON interest_rate_rules
USING GIST(valid_during);
```

Find rules active at an instant:

```
SELECT *
FROM interest_rate_rules

WHERE valid_during
      @> TIMESTAMPTZ '2026-12-06 00:00:00+00';
```

Find overlapping validity periods:

```
SELECT *
FROM interest_rate_rules

WHERE valid_during && tstzrange(
    '2026-12-01 00:00:00+00',
    '2027-01-01 00:00:00+00',
    '[)'
);
```

## **16.3 Exclusion constraints**

Business requirement:

> Interest-rate validity periods for the same product must not overlap.

PostgreSQL can enforce this using an exclusion constraint:

```
CREATE EXTENSION IF NOT EXISTS btree_gist;
```

```
ALTER TABLE interest_rate_rules

ADD CONSTRAINT no_overlapping_rates

EXCLUDE USING GIST
(
    product_id WITH =,
    valid_during WITH &&
);
```

This combines scalar product equality with range overlap detection.

The result is not merely a faster query. It is an enforced business invariant.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **16.4 SP-GiST**

SP-GiST supports applicable space-partitioning search structures such as tries, quadtrees and k-d trees.

Candidate workloads include certain point, prefix and range searches, depending on the selected operator class.

Example:

```
CREATE TABLE service_locations
(
    location_id BIGINT PRIMARY KEY,
    location POINT NOT NULL
);
```

```
CREATE INDEX ix_service_locations
ON service_locations
USING SPGIST(location);
```

The supported operations depend on the point operator class and query semantics.

## **16.5 PostgreSQL hash index**

```
CREATE INDEX ix_users_email_hash
ON users
USING HASH(email);
```

Hash indexes are suitable for applicable equality comparisons.

They do not provide general ordered range access.

| Operation          | B-tree | Hash |
| ------------------ | ------ | ---- |
| Equality           | Yes    | Yes  |
| Range              | Yes    | No   |
| Ordered output     | Yes    | No   |
| Unique enforcement | Yes    | No   |

A B-tree remains a strong default for most scalar OLTP access patterns.

## **16.6 PostgreSQL index-method selection**

| Method  | Typical purpose                                       |
| ------- | ----------------------------------------------------- |
| B-tree  | Equality, ranges, ordered output and uniqueness       |
| Hash    | Equality access                                       |
| BRIN    | Block-range elimination on correlated data            |
| GIN     | Inverted component searches                           |
| GiST    | Range, spatial and other extensible search operations |
| SP-GiST | Applicable space-partitioned searches                 |

Always match the data type, operator and operator class.

# **17. MySQL specialized and invisible indexes**

## **17.1 Invisible indexes**

An invisible index remains physically present and maintained, but the optimizer ordinarily excludes it from index selection.

This makes it useful for testing the read-side consequences of index removal.

```
ALTER TABLE orders
ALTER INDEX ix_orders_user INVISIBLE;
```

Test representative queries:

```
EXPLAIN ANALYZE
SELECT *
FROM orders
WHERE user_id = 1001;
```

Restore:

```
ALTER TABLE orders
ALTER INDEX ix_orders_user VISIBLE;
```

Invisible indexes do not eliminate storage or write-maintenance costs. They also continue to enforce applicable uniqueness requirements.

Primary-key indexes have visibility restrictions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **17.2 Testing an invisible candidate index**

```
CREATE INDEX ix_orders_candidate

ON orders
(
    user_id,
    status,
    created_at
)

INVISIBLE;
```

In a controlled session:

```
SET SESSION optimizer_switch =
    'use_invisible_indexes=on';
```

Compare the plans with the setting enabled and disabled.

Restore the original session settings after the experiment.

This can help test a candidate without making it ordinarily available to every query optimizer session.

The index build and write-maintenance costs still affect the table.

## **17.3 Prefix indexes**

MySQL can index the beginning of applicable string values.

```
CREATE INDEX ix_users_email_prefix
ON users(email(20));
```

This can reduce index width.

However, multiple complete email values can share the same first 20 characters.

An ordinary prefix index may therefore require residual verification.

Evaluate distinctness:

```
SELECT
    COUNT(DISTINCT email)
        AS distinct_full_email,

    COUNT(DISTINCT LEFT(email, 20))
        AS distinct_prefix

FROM users;
```

Suppose:

```
Distinct full values: 5,000,000
Distinct prefixes:    4,800,000
```

Prefix distinctness ratio:

\\[ 4.8M/5M=96\\% \\]

A high ratio may suggest useful discrimination, but specific hot-prefix distributions can still cause large candidate populations.

Also, a unique prefix index would enforce uniqueness of the prefix rather than the complete original string. That may be a different business rule.

## **17.4 Multi-valued JSON indexes**

MySQL supports applicable multi-valued indexes for JSON arrays.

For example, assuming a JSON document contains an array named `tag_ids`:

```
CREATE INDEX ix_events_tags
ON payment_events
(
    (
        CAST(
            payload->'$.tag_ids'
            AS UNSIGNED ARRAY
        )
    )
);
```

An eligible membership query:

```
SELECT event_id
FROM payment_events

WHERE 42 MEMBER OF
      (payload->'$.tag_ids');
```

This is useful for array membership searches, subject to the feature's expression, data-type and operational restrictions.

It is not a general replacement for PostgreSQL GIN document indexing.

## **17.5 FULLTEXT indexes**

```
CREATE FULLTEXT INDEX ix_cases_description
ON support_cases(description);
```

```
SELECT case_id,

    MATCH(description)
        AGAINST(
            'payment timeout'
            IN NATURAL LANGUAGE MODE
        ) AS relevance

FROM support_cases

WHERE MATCH(description)
      AGAINST(
          'payment timeout'
          IN NATURAL LANGUAGE MODE
      );
```

Tokenization, stopwords, minimum token lengths and relevance behavior must be considered.

SQL Server also provides full-text indexing through its full-text search subsystem.

These mechanisms should be evaluated separately from ordinary B-tree equality and range searches.

# **18. Partitioned tables and indexes**

Partitioning divides a logical table into multiple physical data populations.

It is principally a data-management and locality mechanism.

It is not automatically a replacement for indexing.

## **18.1 Partition elimination**

Suppose a ledger contains five years of monthly partitions.

```
60 monthly partitions
```

A query requesting one complete month may need to access only one partition if pruning or elimination is possible.

### **Monthly partitioned ledger**

Once a partition is selected, the database still needs an economical access path within it.

## **18.2 SQL Server partitioned indexes**

```
CREATE PARTITION FUNCTION pf_ledger_date(DATE)

AS RANGE RIGHT FOR VALUES
(
    '20261001',
    '20261101',
    '20261201',
    '20270101'
);
```

```
CREATE PARTITION SCHEME ps_ledger_date

AS PARTITION pf_ledger_date

ALL TO ([PRIMARY]);
```

```
CREATE TABLE dbo.partitioned_ledger
(
    entry_id BIGINT NOT NULL,
    posting_date DATE NOT NULL,
    account_id BIGINT NOT NULL,
    amount DECIMAL(19,4) NOT NULL,

    CONSTRAINT PK_partitioned_ledger

        PRIMARY KEY CLUSTERED
        (
            posting_date,
            entry_id
        )

) ON ps_ledger_date(posting_date);
```

Aligned secondary index:

```
CREATE INDEX IX_ledger_account_date

ON dbo.partitioned_ledger
(
    account_id,
    posting_date,
    entry_id
)

INCLUDE(amount)

ON ps_ledger_date(posting_date);
```

Aligned indexes facilitate applicable partition-management operations.

SQL Server also supports certain nonaligned index designs, which can introduce different partition-management trade-offs.

For a unique partitioned index, account for the required partitioning-column membership.

## **18.3 PostgreSQL partitioned tables**

```
CREATE TABLE partitioned_ledger
(
    entry_id BIGINT NOT NULL,
    posting_date DATE NOT NULL,
    account_id BIGINT NOT NULL,
    amount NUMERIC(19,4) NOT NULL,

    PRIMARY KEY(posting_date, entry_id)
)
PARTITION BY RANGE(posting_date);
```

```
CREATE TABLE ledger_2026_11

PARTITION OF partitioned_ledger

FOR VALUES FROM ('2026-11-01')
TO ('2026-12-01');
```

```
CREATE TABLE ledger_2026_12

PARTITION OF partitioned_ledger

FOR VALUES FROM ('2026-12-01')
TO ('2027-01-01');
```

Create the partitioned index:

```
CREATE INDEX ix_ledger_account_date

ON partitioned_ledger
(
    account_id,
    posting_date,
    entry_id
)

INCLUDE(amount);
```

The parent index is a partitioned index structure associated with the corresponding child indexes.

PostgreSQL does not implement a single ordinary global B-tree spanning all table partitions in this design. Parent-level primary key and unique constraints must satisfy applicable partition-key requirements.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **18.4 MySQL partitioned InnoDB**

```
CREATE TABLE partitioned_ledger
(
    entry_id BIGINT NOT NULL,
    posting_date DATE NOT NULL,
    account_id BIGINT NOT NULL,
    amount DECIMAL(19,4) NOT NULL,

    PRIMARY KEY(posting_date, entry_id),

    INDEX ix_account_date
    (
        account_id,
        posting_date,
        entry_id
    )
)
ENGINE = InnoDB

PARTITION BY RANGE COLUMNS(posting_date)
(
    PARTITION p_before_nov
        VALUES LESS THAN ('2026-11-01'),

    PARTITION p_nov
        VALUES LESS THAN ('2026-12-01'),

    PARTITION p_dec
        VALUES LESS THAN ('2027-01-01'),

    PARTITION p_future
        VALUES LESS THAN (MAXVALUE)
);
```

MySQL 8.4 requires the applicable partitioning columns to be present in every unique key. User-partitioned InnoDB tables also have significant foreign-key restrictions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone+1



For a banking ledger, those restrictions can materially affect architecture and referential-integrity design.

Do not partition a transactional schema merely because it has reached an arbitrary row count.

## **18.5 Partition pruning execution plans**

| Engine     | Evidence to examine                                         |
| ---------- | ----------------------------------------------------------- |
| SQL Server | Actual partitions accessed and partition-related predicates |
| PostgreSQL | Child scans, Append, Subplans Removed and runtime execution |
| MySQL      | `partitions` field in applicable EXPLAIN output             |

Query:

```
SELECT SUM(amount)
FROM partitioned_ledger

WHERE account_id = 1001
  AND posting_date >= '2026-12-01'
  AND posting_date <  '2027-01-01';
```

Potential strategy:

```
Eliminate unrelated partitions
            |
Locate December partition
            |
Use account/date local index
            |
Aggregate qualifying entries
```

## **18.6 Partitioning cost model**

Suppose:

```
Total records: 600 million
Partitions: 60
Uniform records/partition: 10 million
```

A one-month query might reduce its initial eligible partition population by:

\\[ 600M/10M=60 \\]

However, an already selective global or unpartitioned B-tree could directly retrieve the same target records without scanning all 600 million rows.

Therefore, 60× partition elimination does not imply 60× query speedup.

## **18.7 Partitioning anti-patterns**

| Anti-pattern                                   | Consequence                                       |
| ---------------------------------------------- | ------------------------------------------------- |
| Thousands of tiny partitions                   | Planning and management overhead                  |
| Partition key absent from important queries    | Many partitions accessed                          |
| Partitioning without appropriate indexes       | Large scans within each partition                 |
| Unique key altered without reviewing semantics | Potential loss of global uniqueness               |
| Excessively small columnstore partitions       | Poor rowgroup quality                             |
| Treating partitioning as sharding              | Incorrect expectations about distributed capacity |

# **19. Index compression**

Compression can improve index density and reduce storage demand.

It can also introduce additional CPU and maintenance work.

## **19.1 SQL Server row and page compression**

SQL Server supports applicable rowstore compression methods.

| Method              | Concept                                                           |
| ------------------- | ----------------------------------------------------------------- |
| ROW                 | More compact applicable record representation                     |
| PAGE                | Row compression plus applicable prefix and dictionary compression |
| COLUMNSTORE         | Column-oriented compression                                       |
| COLUMNSTORE_ARCHIVE | Additional compression for suitable columnstore workloads         |

Example:

```
ALTER INDEX IX_ledger_account_date

ON dbo.partitioned_ledger

REBUILD WITH
(
    DATA_COMPRESSION = PAGE
);
```

Estimate potential savings before rebuilding:

```
EXEC sys.sp_estimate_data_compression_savings

    @schema_name = N'dbo',

    @object_name = N'partitioned_ledger',

    @index_id = NULL,

    @partition_number = NULL,

    @data_compression = N'PAGE';
```

The estimation itself consumes resources and does not guarantee actual runtime improvement.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **19.2 Page dictionary concept**

### **Conceptual repeated-value compression**

**Uncompressed**

SG | SGD | settled

SG | SGD | pending

SG | SGD | settled

SG | SGD | failed

**Conceptually encoded**

A = SG | SGD

A | settled

A | pending

A | settled

A | failed

Illustration of repeated-pattern elimination, not the exact binary encoding used by SQL Server.

## **19.3 PostgreSQL B-tree deduplication**

For eligible B-tree indexes with many duplicate key values, PostgreSQL can represent applicable duplicates through posting-list structures.

```
Ordinary conceptual representation:

completed → TID 1
completed → TID 2
completed → TID 3

Deduplicated representation:

completed → [TID 1, TID 2, TID 3]
```

This can reduce index size and maintenance pressure.

However, eligibility depends on index definition and operator-class requirements.

Indexes containing included nonkey columns do not use ordinary B-tree deduplication.

PostgreSQL does not provide a direct general equivalent of SQL Server's per-index PAGE compression option.

## **19.4 MySQL InnoDB compression**

InnoDB supports applicable table and page compression features.

For an eligible laboratory configuration:

```
ALTER TABLE lab_compression

ROW_FORMAT = COMPRESSED

KEY_BLOCK_SIZE = 8;
```

The supported configuration depends on InnoDB page size, tablespace placement and other prerequisites.

Compressed row format and filesystem-assisted transparent page compression are different mechanisms.

They should not be treated as interchangeable.

Inspect:

```
SELECT *
FROM information_schema.INNODB_CMP;
```

And the applicable tablespace and physical file sizes.

## **19.5 Compression economics**

Suppose:

```
Original index: 100 GiB
Compressed index: 55 GiB
Effective buffer capacity for workload: 64 GiB
```

The original index cannot fit completely in the modeled cache allocation.

The compressed representation potentially can.

0 GiB30 GiB60 GiB90 GiB120 GiBUncompressedAvailable cacheCompressed

Compression can sometimes produce a nonlinear performance improvement because the working set crosses an important cache-capacity boundary.

But if the workload is already CPU-bound and fully cached, additional compression processing could be counterproductive.

Measure:

```
Logical reads
Physical reads
CPU time
Elapsed time
Write throughput
Log generation
Compressed storage footprint
```

# **20. Index selectivity and costing**

A database optimizer chooses indexes based on estimated total execution cost, not merely whether an index exists.

## **20.1 Selectivity**

\\[ S=\frac{\text{qualifying rows}}{\text{total rows}} \\]

Suppose:

```
Table rows: 50 million
Qualifying rows: 1,000
```

\\[ S=1000/50000000=0.00002 \\]

Expressed as a percentage:

\\[ S=0.002\\% \\]

This is a highly selective predicate.

However, a selective predicate is not necessarily an efficient index-access predicate if the index key order is unsuitable.

## **20.2 Index-access cost model**

For an illustrative noncovering index:

\\[ C\_{\text{index}} = C\_{\text{navigation}} + C\_{\text{leaf}} + C\_{\text{lookup}} + C\_{\text{CPU}} \\]

For a scan:

\\[ C\_{\text{scan}} = C\_{\text{page access}} + C\_{\text{predicate CPU}} \\]

Additional operators can introduce sorting, hashing, exchange and memory costs.

## **20.3 Lookup tipping point**

Suppose:

```
Complete scan cost: 100,000 modeled units

Index navigation: 4 units

Lookup-related cost:
    3 units per qualifying row
```

Simplified index cost:

\\[ C\_{\text{index}}=4+3R \\]

Break-even:

\\[ 4+3R=100000 \\]

\\[ R=33332 \\]

For a 50-million-row table:

\\[ 33332/50000000\times100 =0.066664\\% \\]

The lookup path becomes more expensive in this simplified model beyond approximately 33,332 qualifying rows.

## **20.4 Interactive index-cost simulator**

### **Index lookup versus full scan**

Table records

**50M**

Modeled full scan cost

**100,000**

Lookup cost per qualifying row

**3.0**

Qualifying records

**20,000**

Model covering access with lower per-entry cost

Modeled index cost

# **60,004**

Modeled scan cost

# **100,000**

Index access

**60,004**

Full scan

**100,000**

**Modeled cheaper strategy: Index access**

Break-even selectivity: 0.0667%. This teaching model omits many actual optimizer cost components.

## **20.5 Why covering indexes change tipping points**

A noncovering index may become unattractive quickly because each qualifying entry requires base-record retrieval.

A covering index can substantially reduce that per-row cost.

Consequently, the optimizer might select an index-only or covering scan for a much larger qualifying population.

This is one reason that the question "What percentage of a table can an index efficiently retrieve?" has no universal answer.

## **20.6 Cardinality-estimation interaction**

Suppose:

```
Estimated qualifying records: 300
Actual qualifying records: 150,000
```

Estimated lookup cost:

\\[ 4+3\times300=904 \\]

Actual modeled lookup work:

\\[ 4+3\times150000=450004 \\]

The access strategy was selected using an estimate that understated the required work by nearly 500 times.

This is not necessarily an index-design defect.

It may be a cardinality-estimation, statistics or parameter-sensitivity problem.

Recall Lessons 08–10 before adding another index.

# **21. Read/write break-even calculations**

The real index-design question is whether a candidate produces enough workload benefit to justify its lifetime cost.

## **21.1 Workload cost equation**

A useful conceptual objective is:

\\[ J(I)= \sum_q f_qC_q(I) + \sum_w f_wC_w(I) + C\_{\text{maintenance}}(I) + C\_{\text{capacity}}(I) \\]

Where:

| Symbol       | Meaning                                          |
| ------------ | ------------------------------------------------ |
| \\(I\\)      | Selected index portfolio                         |
| \\(f_q\\)    | Read-query execution frequency                   |
| \\(C_q(I)\\) | Read cost under that portfolio                   |
| \\(f_w\\)    | Modification frequency                           |
| \\(C_w(I)\\) | Write cost under that portfolio                  |
| Maintenance  | Index build and maintenance burden               |
| Capacity     | Storage, cache and related infrastructure burden |

Actual engineering objectives may include multiple independent constraints, rather than collapsing all resources into one scalar cost.

## **21.2 Worked CPU break-even example**

Candidate index:

```
Read queries: 100 per second
CPU saved per query: 5 ms

Affected writes: 2,000 per second
Additional CPU per write: 0.15 ms
```

Read CPU savings:

\\[ 100\times5=500\text{ CPU-ms/s} \\]

Additional write CPU:

\\[ 2000\times0.15=300\text{ CPU-ms/s} \\]

Net CPU savings:

\\[ 500-300=200\text{ CPU-ms/s} \\]

Approximately 0.2 CPU-equivalents saved.

Read frequency required to offset additional write CPU:

\\[ f_q=\frac{2000\times0.15}{5}=60 \\]

The candidate becomes CPU-positive above 60 qualifying read executions per second under these assumptions.

## **21.3 Interactive index ROI calculator**

### **Workload-driven index break-even calculator**

Benefiting reads/sec

**100**

CPU saved per read

**5.0 ms**

Affected writes/sec

**2,000**

Additional CPU per write

**0.15 ms**

Additional recovery-log bytes per affected write

**80 B**

Read CPU savings/sec

# **500 ms**

Additional write CPU/sec

# **300 ms**

Net CPU-equivalents saved

# **0.200**

CPU break-even reads/sec

# **60.0**

Additional log/day

# **12.87 GiB**

Assumes constant rates over 24 hours. CPU savings alone cannot establish acceptability; also consider latency SLAs, storage, replication, correctness and capacity.

## **21.4 Write amplification across a financial platform**

Suppose a ledger receives:

```
10,000 entries/second
Additional index entry representation: 48 bytes
```

Additional modeled logical index payload:

\\[ 10000\times48=480000\text{ bytes/s} \\]

Over one day:

\\[ 480000\times86400 =41,472,000,000\text{ bytes} \\]

Approximately 38.62 GiB per day.

This is logical index payload, not actual log-generation or host-write volume.

Depending on physical representation and maintenance, actual resource consumption can differ significantly.

## **21.5 Latency constraints can override CPU break-even**

Suppose an index has:

```
Net additional CPU demand: 0.5 CPU-equivalents

Critical payment lookup:
    Before: 300 ms p99
    After:    5 ms p99
```

Even if the index increases total CPU demand, it might be essential for the payment service's latency objective.

Physical design is a constrained optimization problem.

A useful objective is:

\\[ \min(\text{total workload resource cost}) \\]

Subject to:

```
Correctness requirements
Payment latency SLA
Ledger throughput
Available storage
Maximum acceptable log generation
Maintenance window
Recovery requirements
```

# **22. Redundant and overlapping indexes**

Enterprise databases often accumulate indexes over years of application development.

Many of these structures overlap.

## **22.1 Exact duplicate indexes**

```
CREATE INDEX ix_orders_a
ON orders(user_id, status);

CREATE INDEX ix_orders_b
ON orders(user_id, status);
```

If these indexes have equivalent uniqueness, predicates, ordering, payload and applicable physical properties, retaining both generally introduces unnecessary duplication.

But an exact comparison requires inspecting complete definitions, not just names.

## **22.2 Prefix overlap**

```
Index A: (user_id)
Index B: (user_id, status)
Index C: (user_id, status, created_at)
```

Index C can support the conventional leading prefixes represented by A and B.

That does not prove A and B are redundant.

A shorter index may be:

- Substantially narrower.
- Better cached.
- Cheaper to scan.
- Different in uniqueness or filtering.
- More effective for particular query plans.

## **22.3 Consolidation example**

Suppose:

```
Index A:
    (user_id) INCLUDE(total_amount)

Index B:
    (user_id, status)

Index C:
    (user_id, status, created_at)
    INCLUDE(total_amount)
```

Candidate consolidation:

```
Keep C.

Investigate whether A and B remain justified.
```

### **Index portfolio overlap**

Index A

user_id

amount (include)

Index B

user_id

status

Index C

user_id

status

created_at

amount (include)

Shared prefixes suggest consolidation opportunities, but different width and ordering requirements can justify retaining multiple indexes.

## **22.4 SQL Server index inventory**

```
SELECT
    OBJECT_SCHEMA_NAME(i.object_id)
        AS schema_name,

    OBJECT_NAME(i.object_id)
        AS table_name,

    i.name AS index_name,

    i.type_desc,
    i.is_unique,
    i.is_primary_key,
    i.is_unique_constraint,
    i.has_filter,
    i.filter_definition,

    ic.key_ordinal,
    ic.is_included_column,
    ic.is_descending_key,

    c.name AS column_name

FROM sys.indexes i

JOIN sys.index_columns ic
    ON ic.object_id = i.object_id
   AND ic.index_id = i.index_id

JOIN sys.columns c
    ON c.object_id = ic.object_id
   AND c.column_id = ic.column_id

WHERE i.object_id = OBJECT_ID('dbo.orders')

ORDER BY
    i.index_id,
    ic.is_included_column,
    ic.key_ordinal,
    ic.index_column_id;
```

Compare complete definitions before identifying redundant indexes.

## **22.5 PostgreSQL index inventory**

```
SELECT
    schemaname,
    tablename,
    indexname,
    indexdef

FROM pg_indexes

WHERE schemaname = 'public'
  AND tablename = 'orders'

ORDER BY indexname;
```

Additional constraint and validity information:

```
SELECT
    indexrelid::regclass AS index_name,
    indisunique,
    indisprimary,
    indisvalid,
    indisready,

    pg_get_expr(
        indpred,
        indrelid
    ) AS index_predicate

FROM pg_index

WHERE indrelid = 'orders'::regclass;
```

## **22.6 MySQL index inventory**

```
SELECT
    INDEX_NAME,
    NON_UNIQUE,
    SEQ_IN_INDEX,
    COLUMN_NAME,
    COLLATION,
    CARDINALITY,
    SUB_PART,
    INDEX_TYPE,
    IS_VISIBLE,
    EXPRESSION

FROM information_schema.STATISTICS

WHERE TABLE_SCHEMA = DATABASE()
  AND TABLE_NAME = 'orders'

ORDER BY INDEX_NAME, SEQ_IN_INDEX;
```

Also:

```
SELECT *
FROM sys.schema_redundant_indexes

WHERE table_schema = DATABASE();
```

Treat the resulting redundancy recommendations as candidates for validation.

# **23. Missing-index recommendations**

## **23.1 What SQL Server missing-index recommendations represent**

During query optimization, SQL Server may identify a hypothetical index that could reduce the estimated execution cost of a considered access path.

A missing-index suggestion is not a complete database-wide physical-design decision.

## **23.2 Retrieve missing-index candidates**

```
SELECT TOP (30)

    DB_NAME(mid.database_id)
        AS database_name,

    mid.statement AS target_table,

    mid.equality_columns,
    mid.inequality_columns,
    mid.included_columns,

    migs.user_seeks,
    migs.user_scans,

    migs.avg_total_user_cost,
    migs.avg_user_impact,

    (
        migs.user_seeks + migs.user_scans
    )
    * migs.avg_total_user_cost
    * migs.avg_user_impact / 100.0

        AS modeled_benefit_score

FROM sys.dm_db_missing_index_details mid

JOIN sys.dm_db_missing_index_groups mig
    ON mig.index_handle = mid.index_handle

JOIN sys.dm_db_missing_index_group_stats migs
    ON migs.group_handle = mig.index_group_handle

WHERE mid.database_id = DB_ID()

ORDER BY modeled_benefit_score DESC;
```

The calculated score is a prioritization heuristic using optimizer estimates and recorded activity.

It is not measured CPU savings, milliseconds saved or financial ROI.

## **23.3 Common limitations**

| Limitation                                      | Implication                                   |
| ----------------------------------------------- | --------------------------------------------- |
| Based on estimated costs                        | Cardinality errors affect recommendations     |
| Usually statement-oriented                      | Overlap with other queries may be ignored     |
| Includes can be excessively broad               | Storage and maintenance may be underestimated |
| Does not solve complete key-order design        | Candidate ordering needs engineering review   |
| Does not recommend every specialized index type | Filtered and unique designs may be overlooked |
| Counter history is finite                       | Restarts and other events affect availability |
| Does not measure complete write costs           | Candidate can harm OLTP performance           |

Microsoft explicitly describes missing-index suggestions as inputs to a broader design and testing process.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **23.4 Example recommendation consolidation**

Suppose SQL Server produces:

```
Suggestion A:
    Equality: user_id
    Include: status, total_amount

Suggestion B:
    Equality: user_id, status
    Include: total_amount, created_at

Suggestion C:
    Equality: user_id
    Inequality: created_at
    Include: total_amount
```

Creating three indexes immediately could be wasteful.

Investigate two candidate families:

```
CREATE INDEX IX_orders_user_status_date

ON dbo.orders(user_id, status, created_at)

INCLUDE(total_amount);
```

```
CREATE INDEX IX_orders_user_date

ON dbo.orders(user_id, created_at)

INCLUDE(status, total_amount);
```

These are not automatically equivalent.

A query restricted by user and date but not status may benefit more from the second index because the date follows the constrained user key directly.

Workload evidence determines whether one or both are justified.

## **23.5 PostgreSQL hypothetical indexing**

PostgreSQL does not provide the same built-in missing-index DMV architecture.

Where the external HypoPG extension is installed and supported, hypothetical indexes can be tested without immediately building the full physical structure.

Example:

```
CREATE EXTENSION IF NOT EXISTS hypopg;
```

```
SELECT *
FROM hypopg_create_index(
    'CREATE INDEX ON orders
     (user_id, status, created_at)'
);
```

Then:

```
EXPLAIN
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

A hypothetical index can influence estimated-plan analysis but cannot provide an actual execution benchmark.

The extension is not part of PostgreSQL core.

## **23.6 MySQL candidate analysis**

MySQL provides optimizer trace, EXPLAIN and applicable workload-diagnostic views rather than the SQL Server missing-index recommendation architecture.

```
SET SESSION optimizer_trace = 'enabled=on';
```

Execute the relevant query or EXPLAIN:

```
EXPLAIN
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Retrieve:

```
SELECT TRACE
FROM information_schema.OPTIMIZER_TRACE;
```

```
SET SESSION optimizer_trace = 'enabled=off';
```

Investigate candidate range-access paths, estimated rows, costs and rejection reasons.

The trace helps explain why existing indexes were selected or rejected. It does not automatically enumerate every possible new index design.

# **24. Index usage and runtime monitoring**

An index portfolio should be monitored over a representative business cycle.

## **24.1 SQL Server usage statistics**

```
SELECT

    OBJECT_SCHEMA_NAME(i.object_id)
        AS schema_name,

    OBJECT_NAME(i.object_id)
        AS table_name,

    i.name AS index_name,

    COALESCE(s.user_seeks, 0) AS seeks,
    COALESCE(s.user_scans, 0) AS scans,
    COALESCE(s.user_lookups, 0) AS lookups,
    COALESCE(s.user_updates, 0) AS updates,

    s.last_user_seek,
    s.last_user_scan,
    s.last_user_lookup,
    s.last_user_update

FROM sys.indexes i

LEFT JOIN sys.dm_db_index_usage_stats s
    ON s.database_id = DB_ID()
   AND s.object_id = i.object_id
   AND s.index_id = i.index_id

WHERE i.object_id = OBJECT_ID('dbo.orders')

ORDER BY updates DESC;
```

`user_updates` counts applicable maintenance operations, not individual modified index entries.

The counters can reset, and an index can protect correctness even if its observed read usage is zero.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **24.2 SQL Server index storage size**

```
SELECT
    i.name AS index_name,

    SUM(ps.row_count) AS row_count,

    SUM(ps.used_page_count)
        * 8.0 / 1024 AS used_mib,

    SUM(ps.reserved_page_count)
        * 8.0 / 1024 AS reserved_mib

FROM sys.dm_db_partition_stats ps

JOIN sys.indexes i
    ON i.object_id = ps.object_id
   AND i.index_id = ps.index_id

WHERE ps.object_id = OBJECT_ID('dbo.orders')

GROUP BY
    i.index_id,
    i.name

ORDER BY used_mib DESC;
```

Combine usage statistics with physical size and operational modification evidence.

## **24.3 PostgreSQL usage statistics**

```
SELECT
    schemaname,
    relname,
    indexrelname,

    idx_scan,
    idx_tup_read,
    idx_tup_fetch,

    pg_size_pretty(
        pg_relation_size(indexrelid)
    ) AS index_size

FROM pg_stat_user_indexes

WHERE relname = 'orders'

ORDER BY idx_scan DESC;
```

Interpretation:

| Metric        | General meaning                                        |
| ------------- | ------------------------------------------------------ |
| idx_scan      | Applicable index searches                              |
| idx_tup_read  | Index entries retrieved                                |
| idx_tup_fetch | Applicable live heap tuple fetches through index scans |

Bitmap scans and repeated index searches have specific accounting behavior.

For PostgreSQL 18, one executor index-scan node can produce multiple index searches.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **24.4 MySQL index usage**

```
SELECT
    OBJECT_SCHEMA,
    OBJECT_NAME,
    INDEX_NAME,

    COUNT_FETCH,

    SUM_TIMER_FETCH / 1000000000000.0
        AS fetch_seconds

FROM performance_schema
    .table_io_waits_summary_by_index_usage

WHERE OBJECT_SCHEMA = DATABASE()
  AND OBJECT_NAME = 'orders'

ORDER BY COUNT_FETCH DESC;
```

Unused-index candidates:

```
SELECT *
FROM sys.schema_unused_indexes
WHERE object_schema = DATABASE();
```

These statistics depend on instrumentation coverage, observation duration and lifecycle resets.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **24.5 Example index portfolio**

| Index        | Size   | Reads/day | Investigation     |
| ------------ | ------ | --------- | ----------------- |
| PK_orders    | 12 GB  | 9.2M      | Required          |
| IX_user_date | 3.8 GB | 4.1M      | Useful            |
| IX_status    | 2.1 GB | 200       | Review            |
| IX_duplicate | 3.6 GB | 0         | Candidate removal |
| UX_external  | 2.8 GB | 0         | Correctness       |

Illustrative portfolio. Zero recorded reads on a unique business-key index does not justify removing its constraint.

## **24.6 Observation-window requirements**

A banking platform might have:

```
Daily payment processing
Weekly fraud investigation
Monthly settlement
Quarter-end reconciliation
Year-end financial reporting
```

An index unused during a normal weekday may be critical during month-end settlement.

Capture representative peak, normal and periodic business workloads before removing apparently unused indexes.

# **25. Index maintenance and lifecycle management**

Index maintenance is not just scheduled rebuilding.

It includes creation, validation, statistics maintenance, monitoring, replacement and retirement.

## **25.1 SQL Server reorganize versus rebuild**

| Operation         | General behavior                            |
| ----------------- | ------------------------------------------- |
| REORGANIZE        | Incremental physical leaf-level maintenance |
| REBUILD           | Reconstruct index representation            |
| UPDATE STATISTICS | Refresh optimizer statistical information   |

Examples:

```
ALTER INDEX IX_orders_user_date
ON dbo.orders
REORGANIZE;
```

```
ALTER INDEX IX_orders_user_date
ON dbo.orders

REBUILD WITH
(
    FILLFACTOR = 95
);
```

```
UPDATE STATISTICS dbo.orders
    IX_orders_user_date;
```

An index rebuild can refresh applicable index statistics, but rebuilding one index does not automatically refresh every other relevant column statistic.

Do not use old fragmentation thresholds as universal maintenance rules.

Measure page density, workload benefit and maintenance cost.

## **25.2 Online and resumable SQL Server operations**

Where supported by the engine edition and index definition:

```
CREATE INDEX IX_orders_candidate

ON dbo.orders
(
    user_id,
    created_at
)

INCLUDE(total_amount)

WITH
(
    ONLINE = ON,
    RESUMABLE = ON,
    MAX_DURATION = 60,
    MAXDOP = 2
);
```

Inspect:

```
SELECT *
FROM sys.index_resumable_operations;
```

Resume a paused operation:

```
ALTER INDEX IX_orders_candidate
ON dbo.orders
RESUME;
```

Online does not mean lock-free.

Online builds can still require applicable locks, consume substantial storage and interfere with concurrent workload execution. Resumable operations also have feature-specific restrictions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **25.3 PostgreSQL concurrent index creation**

```
CREATE INDEX CONCURRENTLY ix_orders_candidate

ON orders
(
    user_id,
    created_at
)

INCLUDE(total_amount);
```

This must be executed outside an explicit transaction block.

Concurrent builds avoid blocking ordinary table writes throughout the complete build, but they perform additional scanning and waiting work.

Inspect progress:

```
SELECT
    pid,
    relid::regclass,
    index_relid::regclass,
    command,
    phase,
    blocks_total,
    blocks_done,
    tuples_total,
    tuples_done

FROM pg_stat_progress_create_index;
```

If a concurrent build fails, an invalid index can remain.

Inspect `pg_index.indisvalid` before treating the build as successful.

## **25.4 PostgreSQL reindex and vacuum**

```
VACUUM (ANALYZE) orders;
```

```
REINDEX INDEX CONCURRENTLY
    ix_orders_candidate;
```

These solve different problems:

| Operation | Primary purpose                                                             |
| --------- | --------------------------------------------------------------------------- |
| VACUUM    | Reclaim eligible obsolete tuple storage and maintain visibility information |
| ANALYZE   | Refresh statistics                                                          |
| REINDEX   | Rebuild index representation                                                |
| CLUSTER   | Rewrite heap in selected physical index order                               |

A regular vacuum does not normally shrink an entire relation file down to its minimum possible size.

Concurrent reindexing requires additional resources and has transaction and index-type restrictions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **25.5 MySQL online DDL**

For an eligible InnoDB secondary index:

```
ALTER TABLE orders

ADD INDEX ix_orders_candidate
(
    user_id,
    created_at,
    total_amount
),

ALGORITHM = INPLACE,

LOCK = NONE;
```

Explicit algorithm and lock requirements help prevent an unexpected fallback to a more disruptive operation when those requested capabilities are unsupported.

Even supported online DDL can require metadata locks at relevant phases and consume significant CPU, storage and logging resources.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **25.6 Index-build capacity model**

Suppose an existing table contains 500 GiB of data and its new candidate index will occupy approximately 80 GiB.

Potential additional capacity requirements:

| Component                             | Illustrative space |
| ------------------------------------- | ------------------ |
| New index                             | 80 GiB             |
| Temporary sorting/workspace           | 40 GiB             |
| Additional retained recovery log      | 60 GiB             |
| Concurrent-version or change handling | 20 GiB             |
| Modeled total additional requirement  | 200 GiB            |

These categories are scenario-specific and may reside on different filesystems.

The correct deployment plan must account for actual engine behavior, recovery configuration and workload changes during the build.

# **26. Workload-driven index selection**

Professional index engineering requires a repeatable selection process.

## **26.1 Build a workload inventory**

Suppose the orders table supports the following queries.

| Query                        | Frequency | Criticality | Search/order pattern     |
| ---------------------------- | --------- | ----------- | ------------------------ |
| Q1: Order by ID              | 5,000/sec | Critical    | order_id                 |
| Q2: Recent customer orders   | 800/sec   | High        | user_id, created_at DESC |
| Q3: Pending processing queue | 200/sec   | Critical    | status, created_at       |
| Q4: Monthly reporting        | 2/min     | Medium      | created_at               |
| Q5: Customer completed total | 100/sec   | High        | user_id, status          |
| Q6: Reconciliation export    | Daily     | High        | status, date range       |

Do not begin by creating one independent index for each row.

## **26.2 Generate candidate indexes**

Candidate set:

```
I1: PRIMARY KEY(order_id)

I2: (user_id, created_at, order_id)
    INCLUDE(status, total_amount)

I3: (user_id, status, created_at)
    INCLUDE(total_amount)

I4: (created_at, order_id)
    WHERE status = 'pending'

I5: (created_at)
    INCLUDE(status, total_amount)

I6: Analytical columnstore or engine-specific alternative
```

For MySQL, I4 requires a full status-prefixed index or another appropriate physical design because native partial indexes are unavailable.

## **26.3 Query-to-index coverage matrix**

| Query  | I1 | I2 | I3 | I4 | I5 | I6 |
| ------ | -- | -- | -- | -- | -- | -- |
| **Q1** |    | —  | —  | —  | —  | —  |
| **Q2** | —  |    |    | —  | —  | —  |
| **Q3** | —  | —  | —  |    |    | —  |
| **Q4** | —  | —  | —  | —  |    |    |
| **Q5** | —  |    |    | —  | —  | —  |
| **Q6** | —  | —  | —  | —  |    |    |

Full check: strong candidate. Half circle: possible partial benefit. This is an authored workload hypothesis that must be tested.

The matrix reveals that some indexes support multiple query families.

It also shows where specialized structures may justify their existence.

## **26.4 Physical design as a combinatorial optimization problem**

Suppose you have 20 optional candidate indexes.

The number of possible subsets is:

\\[ 2^{20}=1,048,576 \\]

For 40 candidates:

\\[ 2^{40}\approx1.10\times10^{12} \\]

Testing every possible portfolio against the complete workload can become infeasible.

Practical physical-design tools use combinations of workload analysis, hypothetical costing, heuristics, pruning and search strategies.

This connects directly with the optimization-search principles studied in Lesson 09.

## **26.5 Interactive portfolio model**

The following simplified model allows you to select optional indexes and examine their combined costs.

### **Index portfolio resource simulator**

**Customer recent orders**

3.8 GiB · Read savings 900 CPU-ms/s · Write cost 150 CPU-ms/s

**Customer/status covering**

4.2 GiB · Read savings 500 CPU-ms/s · Write cost 190 CPU-ms/s

**Pending-only queue**

0.4 GiB · Read savings 350 CPU-ms/s · Write cost 40 CPU-ms/s

**Date reporting index**

2.5 GiB · Read savings 200 CPU-ms/s · Write cost 100 CPU-ms/s

**Analytical index**

6 GiB · Read savings 800 CPU-ms/s · Write cost 250 CPU-ms/s

Additional storage

# **4.2 GiB**

Additional log/day

# **25 GiB**

Read CPU-equivalents saved

# **1.25**

Write CPU-equivalents added

# **0.19**

Modeled net CPU savings

# **1.06 CPU-equivalents**

Constructed additive teaching model. Real indexes interact: read benefits can overlap, plans can change, and resource costs are not necessarily additive.

## **26.6 Selection workflow**

The practical sequence is:

1. Identify correctness-required indexes first.
2. Collect actual query families and execution frequencies.
3. Identify dominant resource consumers.
4. Generate narrow and covering candidates.
5. Consolidate overlapping structures.
6. Test optimizer choices across parameter distributions.
7. Measure the write-side effects.
8. Validate concurrent workload throughput and p99 latency.
9. Deploy incrementally.
10. Reassess after representative workload observation.

# **27. Enterprise banking and payment index architecture**

Now we apply the entire lesson to an enterprise financial platform.

## **27.1 Reference banking data model**

Conceptual financial-system relationships. Production ledgers normally require additional journal, currency, posting and accounting structures.

## **27.2 Payment table responsibilities**

An illustrative payment schema:

```
CREATE TABLE payments
(
    payment_id BIGINT NOT NULL PRIMARY KEY,
    merchant_id BIGINT NOT NULL,
    account_id BIGINT NOT NULL,

    idempotency_key VARCHAR(100) NOT NULL,

    external_reference VARCHAR(100),
    payment_status VARCHAR(20) NOT NULL,

    currency_code CHAR(3) NOT NULL,
    amount DECIMAL(19,4) NOT NULL,

    created_at TIMESTAMP NOT NULL
);
```

For SQL Server, use `DATETIME2` rather than `TIMESTAMP`, which represents rowversion semantics in that engine.

Use appropriate identity generation, collation, timezone, currency and monetary-precision policies for the actual platform.

## **27.3 Index 1 — idempotent payment submission**

```
CREATE UNIQUE INDEX ux_payment_idempotency

ON payments
(
    merchant_id,
    idempotency_key
);
```

Workload:

```
SELECT
    payment_id,
    payment_status

FROM payments

WHERE merchant_id = 500
  AND idempotency_key = 'PAY-REQUEST-1001';
```

Purpose:

| Responsibility | Benefit                                     |
| -------------- | ------------------------------------------- |
| Correctness    | Prevent duplicate key creation              |
| Lookup         | Efficient request reconciliation            |
| Concurrency    | Enforce invariant under concurrent writes   |
| Optimizer      | Establish applicable uniqueness information |

The complete application must still handle duplicate-key errors, retries and payment-state transitions correctly.

## **27.4 Index 2 — customer transaction history**

SQL Server and PostgreSQL:

```
CREATE INDEX ix_payment_account_history

ON payments
(
    account_id,
    created_at DESC,
    payment_id DESC
)

INCLUDE
(
    amount,
    currency_code,
    payment_status
);
```

MySQL:

```
CREATE INDEX ix_payment_account_history

ON payments
(
    account_id,
    created_at DESC,
    payment_id DESC,
    amount,
    currency_code,
    payment_status
);
```

Query:

```
SELECT
    payment_id,
    created_at,
    amount,
    currency_code,
    payment_status

FROM payments

WHERE account_id = 1001

ORDER BY
    created_at DESC,
    payment_id DESC

LIMIT 50;
```

Use `TOP (50)` for SQL Server.

The explicit payment identifier makes ordering deterministic when multiple payments share the same timestamp.

## **27.5 Keyset pagination**

An OFFSET query:

```
SELECT
    payment_id,
    created_at,
    amount

FROM payments

WHERE account_id = 1001

ORDER BY
    created_at DESC,
    payment_id DESC

LIMIT 50 OFFSET 100000;
```

The engine may need to traverse and discard a large number of preceding records.

Use keyset pagination:

```
SELECT
    payment_id,
    created_at,
    amount

FROM payments

WHERE account_id = 1001

  AND
  (
      created_at < :last_created_at

      OR
      (
          created_at = :last_created_at
          AND payment_id < :last_payment_id
      )
  )

ORDER BY
    created_at DESC,
    payment_id DESC

LIMIT 50;
```

The `:parameter` notation represents application-bound values. Adapt to the database driver's parameter syntax.

PostgreSQL also supports suitable row-value comparisons:

```
AND (created_at, payment_id)
    < (:last_created_at, :last_payment_id)
```

MySQL supports row constructors, but compare actual access-path optimization before assuming equivalent efficiency.

### **Pagination work comparison**

OFFSET pagination

Traverse preceding records, discard them, then return page.Keyset pagination

Navigate from the previous ordering boundary.

Illustrative candidate work:

| Method                  | Entries traversed                |
| ----------------------- | -------------------------------- |
| OFFSET 100,000          | 100,050                          |
| Efficient keyset access | Approximately 50 plus navigation |

Pagination consistency under concurrent changes must also be defined.

## **27.6 Index 3 — pending-payment processing**

SQL Server:

```
CREATE INDEX IX_payments_pending_queue

ON dbo.payments
(
    created_at,
    payment_id
)

INCLUDE
(
    merchant_id,
    account_id,
    amount
)

WHERE payment_status = 'pending';
```

PostgreSQL:

```
CREATE INDEX ix_payments_pending_queue

ON payments
(
    created_at,
    payment_id
)

WHERE payment_status = 'pending';
```

MySQL:

```
CREATE INDEX ix_payments_pending_queue

ON payments
(
    payment_status,
    created_at,
    payment_id
);
```

The index efficiently identifies candidates for processing.

The application must separately implement safe claiming, locking, retry and idempotency behavior.

### **PostgreSQL queue claim**

Assuming the payment state machine permits a pending-to-processing transition:

```
BEGIN;

WITH candidates AS
(
    SELECT payment_id

    FROM payments

    WHERE payment_status = 'pending'

    ORDER BY
        created_at,
        payment_id

    LIMIT 100

    FOR UPDATE SKIP LOCKED
)
UPDATE payments p

SET payment_status = 'processing'

FROM candidates c

WHERE p.payment_id = c.payment_id

RETURNING p.payment_id;

COMMIT;
```

This example atomically transitions selected candidates within the transaction.

A production workflow also needs appropriate lease/recovery behavior for workers that fail after claiming a payment.

MySQL supports applicable `FOR UPDATE SKIP LOCKED` locking reads. SQL Server queue implementations can use appropriate combinations of update locks, read-past behavior and transactional claiming, subject to isolation and configuration restrictions.

Do not use an ordinary SELECT followed by an unprotected UPDATE and assume the queue is concurrency-safe.

## **27.7 Ledger entry architecture**

```
CREATE TABLE ledger_entries
(
    entry_id BIGINT NOT NULL PRIMARY KEY,
    journal_id BIGINT NOT NULL,
    account_id BIGINT NOT NULL,

    posting_date DATE NOT NULL,
    posting_sequence BIGINT NOT NULL,

    currency_code CHAR(3) NOT NULL,
    signed_amount DECIMAL(19,4) NOT NULL
);
```

This is a simplified index-design schema, not a complete double-entry ledger implementation.

A production financial ledger needs enforced balancing, immutable posting rules, appropriate currency treatment and journal-level atomicity.

## **27.8 Index 4 — account statement retrieval**

SQL Server and PostgreSQL:

```
CREATE INDEX ix_ledger_account_statement

ON ledger_entries
(
    account_id,
    posting_date,
    posting_sequence,
    entry_id
)

INCLUDE
(
    journal_id,
    signed_amount,
    currency_code
);
```

MySQL:

```
CREATE INDEX ix_ledger_account_statement

ON ledger_entries
(
    account_id,
    posting_date,
    posting_sequence,
    entry_id,
    journal_id,
    signed_amount,
    currency_code
);
```

The index supports ordered account-history retrieval.

## **27.9 Running balance and window functions**

Recall Lesson 05.

```
SELECT
    entry_id,
    posting_date,
    posting_sequence,
    signed_amount,

    SUM(signed_amount) OVER
    (
        PARTITION BY account_id, currency_code

        ORDER BY
            posting_date,
            posting_sequence,
            entry_id

        ROWS BETWEEN
            UNBOUNDED PRECEDING
            AND CURRENT ROW
    ) AS running_balance

FROM ledger_entries

WHERE account_id = 1001
  AND currency_code = 'SGD';
```

A suitable index:

```
CREATE INDEX ix_ledger_running_balance

ON ledger_entries
(
    account_id,
    currency_code,
    posting_date,
    posting_sequence,
    entry_id
)

INCLUDE(signed_amount);
```

Use a trailing `signed_amount` key part in MySQL.

Potential plan:

```
Ordered index access
           |
Window Aggregate / WindowAgg
           |
Return account history
```

If a query filters history to a limited date range, the running total will not automatically include entries before the range. An appropriate opening balance or complete preceding history is required.

This is an important example of performance design interacting with financial correctness.

## **27.10 Index 5 — journal reconstruction**

```
CREATE INDEX ix_ledger_journal

ON ledger_entries
(
    journal_id,
    entry_id
);
```

Supports:

```
SELECT *
FROM ledger_entries
WHERE journal_id = 500001;
```

A journal can be inspected without scanning unrelated ledger entries.

This index does not itself enforce the double-entry balancing invariant.

## **27.11 Index 6 — reconciliation**

Suppose a reconciliation table contains:

```
reconciliation_id
provider_id
external_reference
settlement_date
status
amount
```

Candidate:

```
CREATE INDEX ix_reconciliation_provider_date

ON reconciliation_items
(
    provider_id,
    status,
    settlement_date
);
```

For a small active unresolved subset, SQL Server and PostgreSQL can instead consider:

```
CREATE INDEX ix_reconciliation_open

ON reconciliation_items
(
    provider_id,
    settlement_date
)

WHERE status = 'unmatched';
```

Choose between a full composite index and a filtered structure according to the complete workload.

## **27.12 Banking index architecture matrix**

| Workload               | Candidate structure                        | Primary objective            |
| ---------------------- | ------------------------------------------ | ---------------------------- |
| Payment submission     | Unique merchant/idempotency key            | Correctness                  |
| Payment status lookup  | Primary key or external reference          | Low latency                  |
| Customer statement     | Ordered account/date index                 | Range and sorting            |
| Payment processing     | Pending subset or status-prefix index      | Small candidate retrieval    |
| Journal inspection     | Journal identifier                         | Auditability                 |
| Ledger running balance | Account/currency/posting order             | Ordered window processing    |
| Reconciliation         | Provider/status/date                       | Operational filtering        |
| Fraud search           | Scalar expression or document-search index | Appropriate search semantics |
| Historical analytics   | Columnstore or analytical architecture     | High-volume aggregation      |
| Append-only archive    | Partitioning or BRIN where appropriate     | Locality and retention       |

# **28. Before-and-after execution-plan investigations**

We will now examine complete index optimization scenarios.

All timings and resource measurements below are constructed examples, not actual benchmark results.

## **28.1 SQL Server — Index Seek with excessive residual filtering**

Query:

```
SELECT
    order_id,
    total_amount

FROM dbo.orders

WHERE user_id = 1001
  AND status = 'completed';
```

Original index:

```
CREATE INDEX IX_orders_user

ON dbo.orders(user_id)

INCLUDE(status, total_amount);
```

Before-plan properties:

```
Index Seek
  Object: IX_orders_user

  Seek Predicate:
      user_id = 1001

  Predicate:
      status = 'completed'

  Actual Number of Rows Read: 100000

  Actual Number of Rows: 1000
```

The query is already covered.

The problem is unnecessary traversal of 99,000 nonqualifying index entries.

Correction:

```
CREATE INDEX IX_orders_user_status

ON dbo.orders(user_id, status)

INCLUDE(total_amount);
```

Potential after:

```
Index Seek

  Seek Predicates:
      user_id = 1001
      status = 'completed'

  Actual Number of Rows Read: 1000

  Actual Number of Rows: 1000
```

| Metric                | Before  | After |
| --------------------- | ------- | ----- |
| Rows read             | 100,000 | 1,000 |
| Logical page accesses | 850     | 12    |
| CPU                   | 120 ms  | 3 ms  |
| Elapsed               | 150 ms  | 4 ms  |

The correction improves search-key placement, not merely coverage.

## **28.2 PostgreSQL — heap retrieval despite Index Only Scan**

Before:

```
Index Only Scan using ix_orders_cover

  Index Cond: (user_id = 1001)

  actual rows=100000 loops=1

  Heap Fetches: 90000

  Buffers: shared hit=80000 read=5000
```

The index contains the required projected data, but visibility checks require extensive heap access.

Investigate:

```
SELECT
    n_live_tup,
    n_dead_tup,
    last_autovacuum,
    last_autoanalyze

FROM pg_stat_user_tables

WHERE relname = 'orders';
```

Also inspect long-running transactions from Lesson 12.

An applicable maintenance correction might allow more pages to become all-visible:

```
VACUUM (ANALYZE) orders;
```

Potential after:

```
Index Only Scan using ix_orders_cover

  actual rows=100000 loops=1

  Heap Fetches: 1000

  Buffers: shared hit=1800 read=200
```

This is not necessarily a reason to build another index.

The underlying issue may concern visibility-map state, ongoing modifications or old snapshots.

## **28.3 MySQL — eliminate filesort with ordered covering access**

Query:

```
SELECT
    order_id,
    created_at,
    total_amount

FROM orders

WHERE user_id = 1001

ORDER BY
    created_at DESC,
    order_id DESC

LIMIT 20;
```

Before:

```
-> Limit: 20

    -> Sort: created_at DESC, order_id DESC

        -> Index lookup on orders
             using ix_orders_user
             rows=100000
```

Candidate:

```
CREATE INDEX ix_orders_recent_cover

ON orders
(
    user_id,
    created_at DESC,
    order_id DESC,
    total_amount
);
```

Potential after:

```
-> Limit: 20

    -> Covering index lookup
         using ix_orders_recent_cover

         actual rows=20 loops=1
```

| Metric             | Before                | After            |
| ------------------ | --------------------- | ---------------- |
| Candidate records  | 100,000               | Approximately 20 |
| Explicit sorting   | Yes                   | No               |
| Base-row retrieval | Potentially extensive | Reduced          |
| Elapsed            | 850 ms                | 0.4 ms           |

The row goal can now be satisfied directly through ordered index access.

## **28.4 SQL Server — columnstore analytics**

Original:

```
SELECT
    merchant_id,
    SUM(amount)

FROM dbo.payment_fact

WHERE created_at >= '20260101'
  AND created_at < '20260201'

GROUP BY merchant_id;
```

Potential before:

```
Hash Aggregate
      |
Clustered Index Scan
      |
Row-oriented processing
```

Potential after:

```
Batch-mode Aggregate
      |
Columnstore Index Scan
      |
Column projection and rowgroup elimination
```

Illustrative measurements:

| Metric              | Rowstore | Columnstore                 |
| ------------------- | -------- | --------------------------- |
| Storage read volume | 25 GiB   | 1.2 GiB                     |
| CPU                 | 90 s     | 8 s                         |
| Elapsed             | 45 s     | 3 s                         |
| Write maintenance   | Lower    | Additional columnstore cost |

The columnstore alternative can dramatically improve analytical performance but must be assessed against the write workload.

## **28.5 PostgreSQL — BRIN for append-only transaction history**

Suppose:

```
Table: 500 GiB
Timestamp highly correlated with heap order
Query range: one day
```

Before:

```
Parallel Seq Scan
  Filter: event timestamp range
```

After:

```
Bitmap Heap Scan
  Recheck Cond: event timestamp range

  -> Bitmap Index Scan
       on timestamp BRIN index
```

| Metric                | Before  | Illustrative after |
| --------------------- | ------- | ------------------ |
| Heap data considered  | 500 GiB | 2 GiB              |
| Additional index size | None    | Tens of MiB        |
| Elapsed               | 240 s   | 3 s                |

The improvement depends on correlation and range summarization quality.

## **28.6 Index optimization result summary**

0×600×1.2K×1.8K×2.4K×SQL Server residual…MySQL ordered top-NColumnstore analyti…BRIN range filtering

Constructed scenarios with different workloads. These are not comparable engine benchmarks or guaranteed performance improvements.

The common mechanism is reducing necessary work:

```
Better index navigation
    + Less base-record retrieval
    + Less sorting
    + Better page or segment elimination
    = Lower resource consumption
```

# **29. Complete six-table e-commerce index investigation**

We return to the established query from our previous lessons.

## **29.1 Original business-report query**

PostgreSQL syntax:

```
SELECT
    c.category_id,
    c.name AS category_name,

    COUNT(DISTINCT o.user_id)
        AS unique_buyers,

    SUM(oi.quantity * oi.unit_price)
        AS total_revenue,

    AVG(r.rating)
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

JOIN reviews r
    ON r.product_id = oi.product_id

WHERE o.status = 'completed'

  AND o.created_at >=
      TIMESTAMP '2026-09-06 00:00:00'

  AND u.country_code IN ('SG', 'MY')

  AND u.tier IN ('premium', 'enterprise')

  AND p.is_published = TRUE

GROUP BY
    c.category_id,
    c.name

HAVING AVG(r.rating) > 4.0

ORDER BY
    total_revenue DESC,
    c.category_id

LIMIT 5;
```

As established previously, this query contains review fan-out that inflates the revenue calculation.

Physical indexing and business-correctness optimization must remain separate investigations.

## **29.2 Design indexes for competing join strategies**

There is no universal index set independent of the chosen join order.

### **Strategy A — eligible users first**

```
Filter users
      |
Retrieve each user's eligible orders
      |
Retrieve order items
      |
Join product/category/review information
```

Candidate indexes:

```
users:
    (country_code, tier, user_id)

orders:
    (user_id, status, created_at)

order_items:
    (order_id, product_id)

reviews:
    (product_id)
```

### **Strategy B — recent completed orders first**

```
Filter recent completed orders
      |
Check user country/tier
      |
Retrieve order items
      |
Join remaining relations
```

Candidate orders index:

```
(status, created_at, user_id, order_id)
```

Which strategy is better depends on selectivity, correlations, physical access costs, cache behavior and the available plans.

## **29.3 SQL Server candidate index portfolio**

```
CREATE INDEX IX_users_country_tier

ON dbo.users
(
    country_code,
    tier,
    user_id
);
```

```
CREATE INDEX IX_orders_user_completed_date

ON dbo.orders
(
    user_id,
    created_at
)

INCLUDE(order_id)

WHERE status = 'completed';
```

```
CREATE INDEX IX_order_items_order_product

ON dbo.order_items
(
    order_id,
    product_id
)

INCLUDE(quantity, unit_price);
```

```
CREATE INDEX IX_reviews_product

ON dbo.reviews(product_id)

INCLUDE(rating);
```

Potential published-product access:

```
CREATE INDEX IX_products_published

ON dbo.products(product_id)

INCLUDE(category_id)

WHERE is_published = 1;
```

These are candidate designs, not instructions to create every index blindly.

Some may duplicate existing primary-key structures or existing composite indexes.

## **29.4 PostgreSQL candidate index portfolio**

```
CREATE INDEX ix_users_country_tier

ON users
(
    country_code,
    tier,
    user_id
);
```

```
CREATE INDEX ix_orders_completed_user_date

ON orders
(
    user_id,
    created_at
)

INCLUDE(order_id)

WHERE status = 'completed';
```

```
CREATE INDEX ix_items_order_product

ON order_items
(
    order_id,
    product_id
)

INCLUDE(quantity, unit_price);
```

```
CREATE INDEX ix_reviews_product

ON reviews(product_id)

INCLUDE(rating);
```

```
CREATE INDEX ix_products_published

ON products(product_id)

INCLUDE(category_id)

WHERE is_published;
```

For the users table, also consider the extended-statistics techniques from Lesson 08.

```
CREATE STATISTICS st_users_country_tier

    (dependencies, mcv)

ON country_code, tier

FROM users;
```

```
ANALYZE users;
```

Indexes and statistical information solve related but distinct optimization problems.

## **29.5 MySQL candidate index portfolio**

```
CREATE INDEX ix_users_country_tier

ON users
(
    country_code,
    tier
);
```

Assuming `user_id` is the InnoDB primary key, it is represented in the applicable secondary index.

```
CREATE INDEX ix_orders_user_status_date

ON orders
(
    user_id,
    status,
    created_at
);
```

```
CREATE INDEX ix_items_order_product

ON order_items
(
    order_id,
    product_id,
    quantity,
    unit_price
);
```

```
CREATE INDEX ix_reviews_product_rating

ON reviews
(
    product_id,
    rating
);
```

A suitable full covering index may be considered for products, but ordinary primary-key retrieval may already be sufficiently economical.

Measure before adding another structure.

## **29.6 Physical plan before and after indexing**

**Original access strategy**

Broad users filtering

Repeated orders lookups

Repeated item lookups

Review lookups

72M intermediate rows

Sort and aggregate

**Improved indexing**

Targeted user access

Covered order access

Covered item access

Covered review access

72M intermediate rows

Sort and aggregate

Indexes reduce access costs but do not inherently eliminate the logical review fan-out.

This is a critical observation.

Even excellent indexing cannot make an unnecessarily expanded relational result disappear.

## **29.7 Indexing versus structural correction**

Recall the established row populations:

| Stage                  | Actual rows |
| ---------------------- | ----------- |
| Eligible users         | 150,000     |
| Eligible orders        | 600,000     |
| Eligible order items   | 1,800,000   |
| Review-expanded result | 72,000,000  |
| Category groups        | 3,500       |
| HAVING output          | 1,240       |
| Final result           | 5           |

The review join multiplies the downstream population by:

\\[ 72M/1.8M=40 \\]

A preaggregation of reviews by product can eliminate explicit generation of that expanded intermediate result.

```
WITH review_stats AS
(
    SELECT
        product_id,
        COUNT(*) AS review_count,
        COUNT(rating) AS rating_count,

        SUM(
            CAST(rating AS DECIMAL(20,6))
        ) AS rating_sum

    FROM reviews

    GROUP BY product_id
)
SELECT
    c.category_id,
    c.name,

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

  AND o.created_at >=
      TIMESTAMP '2026-09-06 00:00:00'

  AND u.country_code IN ('SG', 'MY')

  AND u.tier IN ('premium', 'enterprise')

  AND p.is_published = TRUE

GROUP BY
    c.category_id,
    c.name

HAVING SUM(rs.rating_sum)
       / NULLIF(SUM(rs.rating_count), 0) > 4.0

ORDER BY
    total_revenue DESC,
    c.category_id

LIMIT 5;
```

This preserves the original weighted mathematics under appropriate numeric and NULL-handling assumptions.

It intentionally retains the inflated revenue definition.

The genuinely corrected business query would aggregate sales revenue independently of review multiplicity.

## **29.8 Combined optimization comparison**

| Metric                | Original | Index tuning only | Combined optimization |
| --------------------- | -------- | ----------------- | --------------------- |
| Downstream rows       | 72M      | 72M               | 1.8M                  |
| Logical page accesses | 18M      | 4M                | 1.2M                  |
| Temporary I/O         | 48 GiB   | 35 GiB            | 0.3 GiB               |
| CPU                   | 420 s    | 160 s             | 18 s                  |
| Elapsed               | 180 s    | 65 s              | 6 s                   |

0 s50 s100 s150 s200 sOriginalIndex tuningCombined

These are illustrative resource measurements consistent with the learning scenario developed throughout earlier lessons.

## **29.9 What an architect should conclude**

The original bottleneck has several layers:

The correct solution is not always one new index.

It may require coordinated improvements to relational design, statistics, access paths, plan choice, workspace consumption and runtime concurrency.

# **30. Practical laboratories**

The following laboratories are designed for hands-on experimentation in SQL Server, PostgreSQL and MySQL.

There is no knowledge assessment.

Use disposable databases. Record actual execution plans, storage metrics and result correctness before and after each modification.

## **30.1 Common laboratory dataset**

Create:

```
CREATE TABLE lab_index_orders
(
    order_id BIGINT NOT NULL PRIMARY KEY,

    user_id INT NOT NULL,

    status VARCHAR(20) NOT NULL,

    created_at DATE NOT NULL,

    amount DECIMAL(14,2) NOT NULL,

    payload VARCHAR(200) NOT NULL
);
```

The dataset deliberately contains a heavy-hitter customer:

```
Total orders:         1,000,000
Orders for user 1001:   100,000
Completed for user 1001:  1,000
```

This makes it suitable for composite-index, selectivity and parameter-sensitivity experiments.

### **SQL Server generator**

```
;WITH digits AS
(
    SELECT n
    FROM (VALUES
        (0),(1),(2),(3),(4),
        (5),(6),(7),(8),(9)
    ) AS d(n)
),
numbers AS
(
    SELECT
        ROW_NUMBER() OVER
        (
            ORDER BY (SELECT NULL)
        ) AS n

    FROM digits a
    CROSS JOIN digits b
    CROSS JOIN digits c
    CROSS JOIN digits d
    CROSS JOIN digits e
    CROSS JOIN digits f
)
INSERT INTO dbo.lab_index_orders

SELECT
    n,

    CASE
        WHEN n % 10 = 0
        THEN 1001
        ELSE 10000 + n % 100000
    END,

    CASE
        WHEN n % 1000 = 0
        THEN 'completed'

        WHEN n % 10 = 0
        THEN 'pending'

        WHEN n % 7 = 0
        THEN 'cancelled'

        ELSE 'completed'
    END,

    DATEADD(
        DAY,
        CAST(n % 700 AS INT),
        CAST('20250101' AS DATE)
    ),

    ((n % 100000) + 1) / 100.0,

    REPLICATE('X', 200)

FROM numbers;

UPDATE STATISTICS dbo.lab_index_orders
WITH FULLSCAN;
```

### **PostgreSQL generator**

```
INSERT INTO lab_index_orders

SELECT
    n,

    CASE
        WHEN n % 10 = 0
        THEN 1001
        ELSE 10000 + n % 100000
    END,

    CASE
        WHEN n % 1000 = 0
        THEN 'completed'

        WHEN n % 10 = 0
        THEN 'pending'

        WHEN n % 7 = 0
        THEN 'cancelled'

        ELSE 'completed'
    END,

    DATE '2025-01-01' + (n % 700),

    ((n % 100000) + 1) / 100.0,

    REPEAT('X', 200)

FROM generate_series(1, 1000000) AS g(n);

ANALYZE lab_index_orders;
```

### **MySQL generator**

```
INSERT INTO lab_index_orders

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
        WHEN MOD(n, 10) = 0
        THEN 1001
        ELSE 10000 + MOD(n, 100000)
    END,

    CASE
        WHEN MOD(n, 1000) = 0
        THEN 'completed'

        WHEN MOD(n, 10) = 0
        THEN 'pending'

        WHEN MOD(n, 7) = 0
        THEN 'cancelled'

        ELSE 'completed'
    END,

    DATE_ADD(
        '2025-01-01',
        INTERVAL (MOD(n, 700)) DAY
    ),

    (MOD(n, 100000) + 1) / 100.0,

    REPEAT('X', 200)

FROM numbers;

ANALYZE TABLE lab_index_orders;
```

### **Verify the dataset**

```
SELECT COUNT(*)
FROM lab_index_orders;
```

```
SELECT
    status,
    COUNT(*) AS orders

FROM lab_index_orders

WHERE user_id = 1001

GROUP BY status;
```

Expected generator-derived results:

| Measurement                    | Expected       |
| ------------------------------ | -------------- |
| Complete table                 | 1,000,000 rows |
| User 1001                      | 100,000 rows   |
| Completed orders for user 1001 | 1,000          |
| Pending orders for user 1001   | 99,000         |
| Cancelled orders for user 1001 | 0              |

If resource capacity is limited, reduce the generator population before proceeding.

## **Laboratory 01 — Establish a baseline**

Query:

```
SELECT
    order_id,
    amount

FROM lab_index_orders

WHERE user_id = 1001
  AND status = 'completed';
```

SQL Server:

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
```

Capture the actual execution plan through SSMS or applicable instrumentation.

PostgreSQL:

```
EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT order_id, amount
FROM lab_index_orders
WHERE user_id = 1001
  AND status = 'completed';
```

MySQL:

```
EXPLAIN ANALYZE
SELECT order_id, amount
FROM lab_index_orders
WHERE user_id = 1001
  AND status = 'completed';
```

Expected outcome: establish the original scan or access strategy before introducing secondary indexes.

## **Laboratory 02 — Single-column index**

```
CREATE INDEX ix_lab_user
ON lab_index_orders(user_id);
```

Repeat Laboratory 01.

Observe:

```
Estimated records
Actual records
Candidate records
Residual filtering
Base-record lookup activity
Logical reads or buffers
Elapsed time
```

The index can locate 100,000 user records but does not directly identify only the 1,000 completed records.

The optimizer might still choose a scan depending on its cost estimates.

## **Laboratory 03 — Composite search index**

```
CREATE INDEX ix_lab_user_status
ON lab_index_orders(user_id, status);
```

Repeat the query.

Compare the single-column and composite access paths.

Expected outcome: the composite index provides a directly searchable combined interval.

## **Laboratory 04 — Covering index**

SQL Server:

```
CREATE INDEX ix_lab_user_status_cover

ON dbo.lab_index_orders(user_id, status)

INCLUDE(amount);
```

PostgreSQL:

```
CREATE INDEX ix_lab_user_status_cover

ON lab_index_orders(user_id, status)

INCLUDE(order_id, amount);
```

MySQL:

```
CREATE INDEX ix_lab_user_status_cover

ON lab_index_orders
(
    user_id,
    status,
    amount
);
```

Repeat the query and inspect whether base-record retrieval has been eliminated or reduced.

In PostgreSQL, record `Heap Fetches` and compare before and after an appropriate vacuum.

## **Laboratory 05 — Equality versus range ordering**

Create two competing indexes:

```
CREATE INDEX ix_lab_user_date_status

ON lab_index_orders
(
    user_id,
    created_at,
    status
);
```

```
CREATE INDEX ix_lab_user_status_date

ON lab_index_orders
(
    user_id,
    status,
    created_at
);
```

Query:

```
SELECT COUNT(*)

FROM lab_index_orders

WHERE user_id = 1001
  AND status = 'completed'
  AND created_at >= '2026-01-01';
```

Compare actual entries examined and index selection.

For a controlled comparison, remove competing experimental indexes on disposable copies or use applicable diagnostic hints/settings. Do not leave permanent production hints solely because they helped isolate one laboratory variable.

## **Laboratory 06 — Ordered TOP/LIMIT access**

Query:

```
SELECT
    order_id,
    created_at,
    amount

FROM lab_index_orders

WHERE user_id = 1001

ORDER BY
    created_at DESC,
    order_id DESC

LIMIT 20;
```

Use `TOP (20)` for SQL Server.

Candidate index:

```
CREATE INDEX ix_lab_recent

ON lab_index_orders
(
    user_id,
    created_at DESC,
    order_id DESC
);
```

Compare plans before and after creation.

Expected evidence: a separate Sort may disappear and the row goal may require substantially fewer candidate records.

## **Laboratory 07 — Keyset pagination**

Compare:

```
SELECT order_id, created_at
FROM lab_index_orders

WHERE user_id = 1001

ORDER BY created_at DESC, order_id DESC

LIMIT 20 OFFSET 50000;
```

With keyset pagination using the last key from the immediately preceding page:

```
SELECT order_id, created_at
FROM lab_index_orders

WHERE user_id = 1001

  AND
  (
      created_at < :last_date

      OR
      (
          created_at = :last_date

          AND order_id < :last_id
      )
  )

ORDER BY created_at DESC, order_id DESC

LIMIT 20;
```

For SQL Server, adapt the first query to `OFFSET ... FETCH NEXT` and the second to `TOP`.

Confirm that both variants return the same page before comparing performance.

## **Laboratory 08 — Filtered and partial indexes**

SQL Server:

```
CREATE INDEX ix_lab_pending

ON dbo.lab_index_orders
(
    created_at,
    order_id
)

WHERE status = 'pending';
```

PostgreSQL:

```
CREATE INDEX ix_lab_pending

ON lab_index_orders
(
    created_at,
    order_id
)

WHERE status = 'pending';
```

MySQL alternative:

```
CREATE INDEX ix_lab_pending

ON lab_index_orders
(
    status,
    created_at,
    order_id
);
```

Compare physical index size and the ordered pending-work query.

Use the index-size diagnostics from Section 24.

## **Laboratory 09 — Partial-index parameter sensitivity**

PostgreSQL:

```
PREPARE lab_pending_query(VARCHAR) AS

SELECT
    order_id,
    created_at

FROM lab_index_orders

WHERE status = $1

ORDER BY created_at, order_id

LIMIT 100;
```

Test:

```
SET plan_cache_mode = force_custom_plan;

EXPLAIN EXECUTE lab_pending_query('pending');
```

Then:

```
SET plan_cache_mode = force_generic_plan;

EXPLAIN EXECUTE lab_pending_query('pending');
```

Cleanup:

```
RESET plan_cache_mode;

DEALLOCATE lab_pending_query;
```

Compare partial-index eligibility and plan selection.

For SQL Server, perform the corresponding parameterized-query experiment using `sp_executesql` and compare with an appropriate `OPTION (RECOMPILE)` variant.

## **Laboratory 10 — Expression indexing**

Create a portable laboratory table:

```
CREATE TABLE lab_index_users
(
    user_id INT PRIMARY KEY,
    email VARCHAR(254) NOT NULL
);
```

```
INSERT INTO lab_index_users

VALUES
    (1, 'Alice@Example.com'),
    (2, 'Bob@Example.com'),
    (3, 'Customer@Example.com');
```

PostgreSQL:

```
CREATE INDEX ix_lab_email_lower
ON lab_index_users(LOWER(email));
```

SQL Server:

```
ALTER TABLE dbo.lab_index_users

ADD email_lower
AS LOWER(email) PERSISTED;
```

```
CREATE INDEX ix_lab_email_lower
ON dbo.lab_index_users(email_lower);
```

MySQL:

```
CREATE INDEX ix_lab_email_lower

ON lab_index_users
(
    (LOWER(email))
);
```

The three-row fixture demonstrates syntax and semantics. Populate a larger table if you want to observe a meaningful cost-based access-path comparison.

A scan is entirely reasonable for three rows.

## **Laboratory 11 — Index intersection**

On a separate copy of the main dataset, create:

```
CREATE INDEX ix_lab_intersect_user
ON lab_intersection(user_id);
```

```
CREATE INDEX ix_lab_intersect_status
ON lab_intersection(status);
```

Test:

```
SELECT COUNT(*)
FROM lab_intersection
WHERE user_id = 1001
  AND status = 'completed';
```

Inspect:

| Engine     | Potential evidence                                           |
| ---------- | ------------------------------------------------------------ |
| SQL Server | Multiple index access paths combined by relational operators |
| PostgreSQL | BitmapAnd                                                    |
| MySQL      | Index Merge intersection                                     |

The supplied distribution may cause the optimizer to choose one index rather than intersection.

That is a valid result.

Change predicate selectivities or use a controlled diagnostic experiment to investigate eligibility.

## **Laboratory 12 — Skip scan**

PostgreSQL 18 and MySQL:

```
CREATE INDEX ix_lab_status_date

ON lab_index_orders
(
    status,
    created_at
);
```

Test:

```
SELECT status, created_at

FROM lab_index_orders

WHERE created_at >= '2026-11-25';
```

Inspect repeated index searches in PostgreSQL and applicable skip-scan evidence in MySQL.

Isolate the candidate on a disposable copy if competing indexes obscure the experiment.

## **Laboratory 13 — PostgreSQL BRIN**

Create a chronological dataset:

```
CREATE TABLE lab_brin
(
    id BIGINT PRIMARY KEY,
    event_time TIMESTAMP NOT NULL,
    amount NUMERIC(12,2)
);
```

```
INSERT INTO lab_brin

SELECT
    n,

    TIMESTAMP '2025-01-01'
      + n * INTERVAL '1 second',

    100

FROM generate_series(1, 1000000) AS g(n);
```

```
CREATE INDEX ix_lab_brin_time

ON lab_brin

USING BRIN(event_time)

WITH(pages_per_range = 128);
```

```
ANALYZE lab_brin;
```

Query:

```
EXPLAIN (ANALYZE, BUFFERS)

SELECT COUNT(*)

FROM lab_brin

WHERE event_time >= '2025-01-05'
  AND event_time <  '2025-01-06';
```

Compare with an appropriate B-tree index and record both index size and heap-block processing.

## **Laboratory 14 — PostgreSQL BRIN correlation comparison**

Create a randomly ordered copy:

```
CREATE TABLE lab_brin_random AS

SELECT *

FROM lab_brin

ORDER BY random();
```

```
CREATE INDEX ix_lab_brin_random_time

ON lab_brin_random

USING BRIN(event_time);
```

```
ANALYZE lab_brin_random;
```

Run the same date-range query on both tables.

Expected outcome: randomized physical placement can significantly reduce min/max range elimination.

## **Laboratory 15 — PostgreSQL GIN JSONB**

```
CREATE TABLE lab_gin
(
    id BIGINT PRIMARY KEY,
    payload JSONB NOT NULL
);
```

```
INSERT INTO lab_gin

SELECT
    n,

    jsonb_build_object(

        'status',
        CASE
            WHEN n % 100 = 0
            THEN 'failed'
            ELSE 'completed'
        END,

        'reference',
        'PAY-' || n::text
    )

FROM generate_series(1, 100000) AS g(n);
```

```
CREATE INDEX ix_lab_gin
ON lab_gin
USING GIN(payload);
```

```
ANALYZE lab_gin;
```

```
EXPLAIN (ANALYZE, BUFFERS)

SELECT id

FROM lab_gin

WHERE payload @> '{"status":"failed"}';
```

Compare with a targeted expression B-tree on `(payload ->> 'status')` using the corresponding equivalent predicate.

Measure both lookup and write costs.

## **Laboratory 16 — PostgreSQL GiST range indexing**

```
CREATE TABLE lab_ranges
(
    id BIGINT PRIMARY KEY,
    valid_period DATERANGE NOT NULL
);
```

```
INSERT INTO lab_ranges
VALUES
    (1, '[2026-01-01,2026-03-01)'),
    (2, '[2026-03-01,2026-06-01)'),
    (3, '[2026-05-01,2026-12-01)');
```

```
CREATE INDEX ix_lab_ranges
ON lab_ranges
USING GIST(valid_period);
```

```
SELECT *
FROM lab_ranges

WHERE valid_period
      @> DATE '2026-05-15';
```

Expected matching records: 2 and 3.

The fixture demonstrates range-search semantics, not a meaningful large-scale performance benchmark.

## **Laboratory 17 — Conditional uniqueness**

SQL Server and PostgreSQL:

```
CREATE TABLE lab_active_mandate
(
    mandate_id INT PRIMARY KEY,
    customer_id INT NOT NULL,
    status VARCHAR(20) NOT NULL
);
```

```
CREATE UNIQUE INDEX ux_lab_active

ON lab_active_mandate(customer_id)

WHERE status = 'active';
```

Insert:

```
INSERT INTO lab_active_mandate
VALUES (1, 100, 'inactive');
```

```
INSERT INTO lab_active_mandate
VALUES (2, 100, 'active');
```

Then attempt:

```
INSERT INTO lab_active_mandate
VALUES (3, 100, 'active');
```

Expected: the third insert fails because it violates the active-mandate invariant.

For MySQL, implement the nullable generated-column unique-index approach from Section 12.

This laboratory demonstrates correctness enforcement.

## **Laboratory 18 — MySQL invisible indexes**

Choose a nonconstraint experimental index:

```
ALTER TABLE lab_index_orders

ALTER INDEX ix_lab_recent INVISIBLE;
```

Capture representative plans.

Restore:

```
ALTER TABLE lab_index_orders

ALTER INDEX ix_lab_recent VISIBLE;
```

Measure whether another index can replace the access path.

Remember that invisible indexes are still maintained, so this experiment does not measure the complete write-side benefit of dropping an index.

## **Laboratory 19 — SQL Server columnstore**

```
SELECT
    order_id,
    user_id,
    status,
    created_at,
    amount

INTO dbo.lab_columnstore

FROM dbo.lab_index_orders;
```

Capture baseline:

```
SELECT
    status,
    SUM(amount)

FROM dbo.lab_columnstore

GROUP BY status;
```

Create:

```
CREATE CLUSTERED COLUMNSTORE INDEX
    CCI_lab_columnstore

ON dbo.lab_columnstore;
```

Repeat and capture actual execution plans, CPU, elapsed time and applicable I/O.

Inspect rowgroup statistics using Section 13.

## **Laboratory 20 — Partition elimination**

Create a small partitioned ledger table using the appropriate Section 18 syntax.

Populate multiple monthly partitions with comparable data.

Run:

```
SELECT COUNT(*)

FROM partitioned_ledger

WHERE posting_date >= '2026-12-01'
  AND posting_date <  '2027-01-01';
```

Compare with a query lacking the date predicate.

Then add an account-specific predicate and test a suitable local index.

Expected outcome: distinguish partition pruning from index navigation within a selected partition.

## **Laboratory 21 — Compression comparison**

SQL Server:

```
EXEC sys.sp_estimate_data_compression_savings

    @schema_name = N'dbo',
    @object_name = N'lab_index_orders',
    @index_id = NULL,
    @partition_number = NULL,
    @data_compression = N'PAGE';
```

On a separate disposable copy, compare compressed and uncompressed indexes.

Record:

| Measurement       | Original | Compressed |
| ----------------- | -------- | ---------- |
| Index size        |          |            |
| Logical reads     |          |            |
| CPU               |          |            |
| Elapsed           |          |            |
| Insert throughput |          |            |
| Log generation    |          |            |

The repeated payload in the laboratory generator is intentionally compressible.

Results may not represent production data entropy.

## **Laboratory 22 — PostgreSQL deduplication and INCLUDE**

Create:

```
CREATE TABLE lab_dedup
(
    id BIGINT PRIMARY KEY,
    status VARCHAR(20),
    amount NUMERIC(12,2)
);
```

```
INSERT INTO lab_dedup

SELECT
    n,
    'completed',
    n % 100

FROM generate_series(1, 100000) AS g(n);
```

```
CREATE INDEX ix_lab_dedup_status
ON lab_dedup(status);
```

```
CREATE INDEX ix_lab_dedup_cover
ON lab_dedup(status)
INCLUDE(amount);
```

Compare:

```
SELECT
    pg_size_pretty(
        pg_relation_size('ix_lab_dedup_status')
    ) AS ordinary_index,

    pg_size_pretty(
        pg_relation_size('ix_lab_dedup_cover')
    ) AS covering_index;
```

Observe that adding included payload affects both entry width and deduplication eligibility.

## **Laboratory 23 — Missing-index recommendations**

Use a disposable SQL Server database.

Run representative queries against a version of the laboratory table with only its primary key.

Collect missing-index information using Section 23.

For each recommendation, compare:

```
Existing indexes
Suggested key columns
Suggested payload
Expected benefiting query families
Estimated size
Modification workload
```

Design consolidated candidates rather than automatically executing every recommendation.

## **Laboratory 24 — Index write-amplification benchmark**

Prepare two equivalent laboratory tables.

```
Table A:
    Primary key only.

Table B:
    Primary key plus several candidate secondary indexes.
```

Execute the same controlled workload against both tables:

```
UPDATE lab_index_orders

SET amount = amount + 1

WHERE order_id BETWEEN 1 AND 10000;
```

Use the appropriate table name in each test.

Capture:

| Engine     | Recovery-related evidence                    |
| ---------- | -------------------------------------------- |
| SQL Server | Transaction log bytes used                   |
| PostgreSQL | EXPLAIN ANALYZE WAL and WAL statistics       |
| MySQL      | Redo LSN advance and relevant I/O statistics |

Also compare execution CPU and elapsed time.

For stronger evidence, test changes to indexed columns separately from changes to nonindexed columns.

## **Laboratory 25 — Index maintenance**

SQL Server:

```
ALTER INDEX ix_lab_recent

ON dbo.lab_index_orders

REBUILD WITH(FILLFACTOR = 90);
```

PostgreSQL:

```
REINDEX INDEX CONCURRENTLY
    ix_lab_recent;
```

Execute outside an explicit transaction block.

MySQL:

```
ANALYZE TABLE lab_index_orders;
```

MySQL `ANALYZE TABLE` refreshes applicable statistics rather than performing an equivalent physical index rebuild.

The objective is to understand the different maintenance responsibilities and their operational costs.

## **Laboratory 26 — Banking payment-history index**

Implement a simplified payment table and the account/history index from Section 27.

Generate transactions with repeated timestamps.

Test:

```
Recent 50 payments
Date-range export
Deep OFFSET pagination
Keyset pagination
```

Confirm deterministic ordering and equivalent results.

Record actual plans and resource usage.

## **Laboratory 27 — Ledger running-balance indexing**

Generate a laboratory ledger with:

```
100,000 entries
Multiple accounts
Multiple currencies
Deterministic posting order
```

Compare a running-balance query before and after creating:

```
(account_id, currency_code, posting_date,
 posting_sequence, entry_id)
```

Include the signed amount as appropriate for the engine.

Inspect Sort elimination, window operators, spills and total resource use.

Verify running-balance values independently.

## **Laboratory 28 — Workload-driven portfolio optimization**

Use representative read and write workloads.

Test:

| Portfolio | Contents                               |
| --------- | -------------------------------------- |
| A         | Primary key only                       |
| B         | Individual single-column indexes       |
| C         | Composite search indexes               |
| D         | Composite covering indexes             |
| E         | Filtered and specialized structures    |
| F         | Consolidated workload-driven portfolio |

Measure:

```
Transaction throughput
Query latency p50, p95 and p99
CPU consumption
Logical reads
Physical reads
Temporary I/O
Storage capacity
Log generation
Maintenance overhead
```

Do not declare the portfolio with the fastest isolated SELECT the winner without evaluating the rest of the workload.

## **Laboratory 29 — Complete six-table optimization**

Run the original anchor query.

Compare:

```
Variant A — Original schema

Variant B — Access-path improvements

Variant C — Access paths plus statistics

Variant D — Index coverage improvements

Variant E — Review multiplicity factorization

Variant F — Combined equivalent-result optimization
```

Verify result equivalence under appropriate numeric semantics.

Then evaluate the separately corrected business-revenue query.

## **Laboratory completion tracker**

### **Lesson 14 practical laboratories**

0 / 29 completed

01 — Baseline execution

02 — Single-column index

03 — Composite search index

04 — Covering index

05 — Equality/range ordering

06 — Ordered TOP/LIMIT

07 — Keyset pagination

08 — Filtered and partial indexes

09 — Partial-index parameters

10 — Expression indexing

11 — Index intersection

12 — Skip scan

13 — BRIN range access

14 — BRIN correlation

15 — GIN JSONB

16 — GiST range indexing

17 — Conditional uniqueness

18 — MySQL invisible indexes

19 — SQL Server columnstore

20 — Partition elimination

21 — Compression

22 — PostgreSQL deduplication

23 — Missing-index recommendations

24 — Write amplification

25 — Index maintenance

26 — Payment-history index

27 — Ledger running balance

28 — Workload portfolio optimization

29 — Complete six-table investigation

&#x20;Copy laboratory checklist

# **31. Production readiness and index-design review**

## **31.1 Production index decision framework**

## **31.2 Production readiness checklist**

### **Index architecture review**

0/13

Business correctness and uniqueness requirements documented

Query families and parameter distributions identified

Existing indexes reviewed for overlap

Actual execution plans captured

Search-key ordering justified

Included payload minimized

Filtered or specialized index eligibility verified

Read/write break-even evaluated

Storage and transaction-log capacity verified

Concurrent workload tested

Build locking and deployment behavior understood

Rollback or recovery plan prepared

Post-deployment latency and throughput monitored

&#x20;Copy review checklist

## **31.3 Index engineering anti-patterns**

| Anti-pattern                                        | Why it fails                                                   |
| --------------------------------------------------- | -------------------------------------------------------------- |
| Index every WHERE column independently              | Misses combined key-order benefits                             |
| Always put the most selective column first          | Ignores workload prefixes and ordering                         |
| Assume every Index Seek is efficient                | Residual filtering can examine excessive entries               |
| Include every projected column                      | Creates excessive storage and write costs                      |
| Create every missing-index recommendation           | Accumulates overlapping structures                             |
| Drop all unused indexes                             | Can remove critical periodic or correctness-related structures |
| Always force index access                           | Scans can be cheaper                                           |
| Use random GUIDs universally                        | Can increase split and storage overhead                        |
| Use sequential keys universally                     | Can create hot-page contention                                 |
| Apply fill factor 70 to every index                 | Wastes capacity without workload evidence                      |
| Rebuild all indexes every night                     | Adds I/O, logging and maintenance interference                 |
| Assume partial indexes support all parameter values | Ignores predicate implication                                  |
| Treat invisible indexes as physically removed       | Maintenance overhead remains                                   |
| Assume partitioning solves every slow query         | Local access-path problems remain                              |
| Use BRIN for randomly distributed point lookups     | Can produce broad lossy block access                           |
| Use GIN for every JSON query                        | Scalar B-trees may be more economical                          |
| Optimize SELECT performance only                    | Ignores transactional write amplification                      |
| Remove business uniqueness constraints for speed    | Violates correctness                                           |

# **32. Cross-engine index reference cheat sheet**

## **32.1 Feature comparison**

| Feature                        | SQL Server 2022/2025                            | PostgreSQL 18                                | MySQL 8.4 InnoDB                 |
| ------------------------------ | ----------------------------------------------- | -------------------------------------------- | -------------------------------- |
| Composite B-tree               | Yes                                             | Yes                                          | Yes                              |
| Descending keys                | Yes                                             | Yes                                          | Yes                              |
| Included nonkey columns        | Yes                                             | Yes                                          | No                               |
| Filtered/partial indexes       | Filtered                                        | Partial                                      | No native equivalent             |
| Expression indexing            | Computed column; newer specialized capabilities | Expression indexes                           | Functional key parts             |
| Index intersection             | Applicable optimizer plans                      | BitmapAnd                                    | Index Merge                      |
| Index union                    | Applicable optimizer plans                      | BitmapOr                                     | Index Merge                      |
| General B-tree skip scan       | No direct equivalent                            | Yes                                          | Yes, restricted                  |
| Clustered base organization    | Optional                                        | No permanent ordinary clustered organization | Primary/clustered key            |
| Native columnstore indexes     | Yes                                             | No                                           | No in ordinary InnoDB            |
| BRIN                           | No direct equivalent                            | Yes                                          | No                               |
| GIN                            | No direct equivalent                            | Yes                                          | No                               |
| GiST/SP-GiST                   | Different specialized facilities                | Yes                                          | Different specialized facilities |
| Full-text indexing             | Yes                                             | Yes, appropriate index methods               | Yes                              |
| Invisible indexes              | No direct equivalent                            | No core equivalent                           | Yes                              |
| Partitioned indexes            | Yes                                             | Yes                                          | Yes                              |
| Online index construction      | Applicable edition and feature support          | CONCURRENTLY                                 | Applicable online DDL            |
| Hypothetical design facilities | DTA and applicable tooling                      | External extensions                          | No direct core equivalent        |
| Built-in missing-index DMVs    | Yes                                             | No direct equivalent                         | No direct equivalent             |

## **32.2 Index selection matrix**

| Query requirement                    | Candidate access structure                           |
| ------------------------------------ | ---------------------------------------------------- |
| Exact unique identifier              | Unique B-tree                                        |
| Equality plus range                  | Composite B-tree                                     |
| ORDER BY with LIMIT                  | Matching ordered B-tree                              |
| Repeated lookup with projection      | Covering index                                       |
| Small active population              | Filtered/partial index                               |
| Case-normalized lookup               | Expression/computed index                            |
| Large correlated chronological table | PostgreSQL BRIN                                      |
| JSON containment                     | PostgreSQL GIN or applicable specialized alternative |
| Array membership                     | GIN or applicable MySQL multi-valued index           |
| Date-range overlap                   | PostgreSQL GiST                                      |
| Full-text document search            | Engine-specific full-text index                      |
| Large analytical aggregation         | Columnstore or analytical storage architecture       |
| Global uniqueness across requests    | Unique constraint/index                              |
| Retention-driven management          | Appropriate partitioning                             |

## **32.3 Essential formulas**

| Metric                      | Formula                                              |
| --------------------------- | ---------------------------------------------------- |
| Selectivity                 | Qualifying rows / total rows                         |
| Candidate amplification     | Entries examined / qualifying entries                |
| Leaf-page model             | Entry count / entries per page                       |
| Locator-width amplification | Rows × secondary indexes × additional locator bytes  |
| Lookup access cost          | Navigation + leaf processing + base-record retrieval |
| Index/scan break-even       | Equalize modeled index and scan costs                |
| Read CPU savings            | Read executions/sec × CPU saved/read                 |
| Additional write CPU        | Affected writes/sec × CPU added/write                |
| Net CPU benefit             | Read savings − additional write CPU                  |
| Read-frequency break-even   | Write CPU/sec / CPU saved per read                   |
| Additional log capacity     | Added log bytes/write × writes/sec × duration        |
| Speedup                     | Original elapsed / alternative elapsed               |
| Page-footprint reduction    | 1 − new page volume / original page volume           |

# **33. Official technical references**

## **SQL Server**

| Documentation                                                                                                                                                                        | Subject                               |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------------- |
| [Index Architecture and Design Guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-index-design-guide?utm_source=chatgpt.com)                               | Rowstore and physical design          |
| [CREATE INDEX](https://learn.microsoft.com/en-us/sql/t-sql/statements/create-index-transact-sql?utm_source=chatgpt.com)                                                              | Index syntax and options              |
| [Create Filtered Indexes](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/create-filtered-indexes?utm_source=chatgpt.com)                                         | Workload-specific subsets             |
| [Indexes on Computed Columns](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/indexes-on-computed-columns?utm_source=chatgpt.com)                                 | Expression indexing                   |
| [Columnstore Design Guidance](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/columnstore-indexes-design-guidance?utm_source=chatgpt.com)                         | Analytical indexes                    |
| [Columnstore Query Performance](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/columnstore-indexes-query-performance?utm_source=chatgpt.com)                     | Elimination and batch processing      |
| [Data Compression](https://learn.microsoft.com/en-us/sql/relational-databases/data-compression/data-compression?utm_source=chatgpt.com)                                              | Row, page and columnstore compression |
| [Missing Index Suggestions](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/tune-nonclustered-missing-index-suggestions?utm_source=chatgpt.com)                   | Recommendation limitations            |
| [Online Index Operations](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/perform-index-operations-online?utm_source=chatgpt.com)                                 | Deployment considerations             |
| [Index Usage Statistics](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-db-index-usage-stats-transact-sql?utm_source=chatgpt.com) | Usage monitoring                      |

## **PostgreSQL**

| Documentation                                                                                                     | Subject                       |
| ----------------------------------------------------------------------------------------------------------------- | ----------------------------- |
| [Indexes](https://www.postgresql.org/docs/18/indexes.html?utm_source=chatgpt.com)                                 | Complete indexing framework   |
| [Multicolumn Indexes](https://www.postgresql.org/docs/18/indexes-multicolumn.html?utm_source=chatgpt.com)         | Composite keys and skip scans |
| [Combining Multiple Indexes](https://www.postgresql.org/docs/18/indexes-bitmap-scans.html?utm_source=chatgpt.com) | Bitmap intersection/union     |
| [Indexes on Expressions](https://www.postgresql.org/docs/18/indexes-expressional.html?utm_source=chatgpt.com)     | Expression indexing           |
| [Partial Indexes](https://www.postgresql.org/docs/18/indexes-partial.html?utm_source=chatgpt.com)                 | Predicate implication         |
| [Index-Only Scans](https://www.postgresql.org/docs/18/indexes-index-only-scans.html?utm_source=chatgpt.com)       | Coverage and visibility       |
| [BRIN](https://www.postgresql.org/docs/18/brin.html?utm_source=chatgpt.com)                                       | Block-range summaries         |
| [GIN](https://www.postgresql.org/docs/18/gin.html?utm_source=chatgpt.com)                                         | Inverted indexing             |
| [GiST](https://www.postgresql.org/docs/18/gist.html?utm_source=chatgpt.com)                                       | Extensible search trees       |
| [Range Types](https://www.postgresql.org/docs/18/rangetypes.html?utm_source=chatgpt.com)                          | Range searching and exclusion |
| [CREATE INDEX](https://www.postgresql.org/docs/18/sql-createindex.html?utm_source=chatgpt.com)                    | Build and index options       |
| [Table Partitioning](https://www.postgresql.org/docs/18/ddl-partitioning.html?utm_source=chatgpt.com)             | Partitioned relations         |
| [REINDEX](https://www.postgresql.org/docs/18/sql-reindex.html?utm_source=chatgpt.com)                             | Index maintenance             |

## **MySQL**

| Documentation                                                                                                             | Subject                              |
| ------------------------------------------------------------------------------------------------------------------------- | ------------------------------------ |
| [Optimization and Indexes](https://dev.mysql.com/doc/refman/8.4/en/optimization-indexes.html?utm_source=chatgpt.com)      | Index engineering                    |
| [CREATE INDEX](https://dev.mysql.com/doc/refman/8.4/en/create-index.html?utm_source=chatgpt.com)                          | Functional and multi-valued indexing |
| [Range Optimization](https://dev.mysql.com/doc/refman/8.4/en/range-optimization.html?utm_source=chatgpt.com)              | Composite ranges and skip scans      |
| [Index Merge Optimization](https://dev.mysql.com/doc/refman/8.4/en/index-merge-optimization.html?utm_source=chatgpt.com)  | Intersection and union               |
| [Invisible Indexes](https://dev.mysql.com/doc/refman/8.4/en/invisible-indexes.html?utm_source=chatgpt.com)                | Controlled optimizer exclusion       |
| [Partitioning Restrictions](https://dev.mysql.com/doc/refman/8.4/en/partitioning-limitations.html?utm_source=chatgpt.com) | Physical design constraints          |
| [InnoDB Compression](https://dev.mysql.com/doc/refman/8.4/en/innodb-compression.html?utm_source=chatgpt.com)              | Compression architecture             |
| [Online DDL Operations](https://dev.mysql.com/doc/refman/8.4/en/innodb-online-ddl-operations.html?utm_source=chatgpt.com) | Production index deployment          |
| [Unused Indexes View](https://dev.mysql.com/doc/refman/8.4/en/sys-schema-unused-indexes.html?utm_source=chatgpt.com)      | Index usage investigation            |

**Validation scope:** This lesson uses SQL Server 2022/2025, PostgreSQL 18 and MySQL 8.4 to maintain continuity with our previous lessons. I researched version-specific index mechanisms using official documentation. The execution plans, internal diagrams, resource calculations and before-and-after performance values are illustrative. The laboratory SQL has not been executed against live instances of these engines. Exact plan choices, feature eligibility, permissions, index-build requirements and measured benefits must be verified in your environment.

# **34. What you must remember from Lesson 14**

| Principle                                         | Essential understanding                                         |
| ------------------------------------------------- | --------------------------------------------------------------- |
| Composite indexes are ordered structures          | Key order determines navigation and ordering                    |
| Equality and range predicates differ              | Range placement affects contiguous access                       |
| Coverage is query-specific                        | Include only useful payload                                     |
| Filtered indexes require predicate implication    | A small index must still return complete results                |
| Expression indexes shift computation              | Faster reads can mean additional write work                     |
| Index intersection is not always economical       | Composite access may avoid large candidate sets                 |
| Skip scans depend on distribution and eligibility | Missing leading predicates do not always require complete scans |
| Clustered-key width propagates                    | Physical identity influences secondary storage                  |
| Unique indexes protect correctness                | Some indexes are mandatory regardless of read usage             |
| Columnstore changes data movement                 | Analytical access differs from OLTP access                      |
| BRIN trades precision for size                    | Physical correlation is critical                                |
| GIN indexes searchable components                 | Flexible search can introduce write amplification               |
| Invisible indexes remain maintained               | Visibility testing is not physical removal                      |
| Partitioning and indexing complement each other   | Pruning does not replace local access paths                     |
| Compression has CPU and storage trade-offs        | Measure workload behavior                                       |
| Index recommendations are hypotheses              | Validate against the complete portfolio                         |
| The best index strategy is workload-dependent     | Optimize sustained system performance                           |

**The most important professional principle of Lesson 14 is that indexes must be engineered as a portfolio of physical structures supporting business correctness and the complete workload.**

Creating an index is easy. Determining whether it should exist, what it should contain, how it should be ordered and whether its lifetime benefits justify its costs is the actual engineering discipline.

# **Learning progress — Lessons 01–14**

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

11

Memory Architecture & Disk Spill Internals

12

CPU Scheduling, Waits & Runtime Diagnostics

13

Storage Engine, Logging & Recovery Internals

14

Advanced Index Engineering & Physical Design

14 lessons covered. Laboratory completion and practical proficiency are separate.

**Execution engine**

Lessons 01–07

**Optimizer architecture**

Lessons 08–10

**Runtime resource engineering**

Lessons 11–12

**Storage and recovery**

Lesson 13

**Physical database design**

Lesson 14

# **Next lesson — Lesson 15**

## **Advanced SQL Query Rewriting, Relational Transformations & Performance Anti-Patterns**

Lesson 14 focused on modifying the physical database structures.

Lesson 15 will focus on modifying the SQL and relational computation itself.

A well-designed index can make an inefficient query less expensive. A mathematically correct query transformation can sometimes eliminate entire categories of unnecessary work.

## **Lesson 15 roadmap**

| Topic                          | Deep-dive focus                                |
| ------------------------------ | ---------------------------------------------- |
| Relational algebra equivalence | Prove query transformations preserve results   |
| Predicate pushdown             | Reduce records before expensive operators      |
| Projection pushdown            | Reduce intermediate row width                  |
| Join elimination               | Remove unnecessary relational dependencies     |
| Semi and anti joins            | EXISTS, NOT EXISTS and correctness             |
| Correlated subqueries          | Decorrelation and repeated execution           |
| Scalar subqueries              | Cardinality and evaluation semantics           |
| APPLY and LATERAL              | Parameterized relational access                |
| CTEs versus temporary tables   | Optimization boundaries and statistics         |
| Preaggregation                 | Reduce records before joins                    |
| Many-to-many fan-out           | Identify and eliminate unnecessary expansion   |
| Aggregate factorization        | Preserve weighted aggregate mathematics        |
| DISTINCT anti-patterns         | Avoid hiding incorrect join cardinality        |
| UNION versus UNION ALL         | Deduplication semantics and cost               |
| OR predicate decomposition     | Multiple targeted access paths                 |
| Window-function rewrites       | Replace repeated self-joins and aggregation    |
| Top-N per group                | ROW_NUMBER, APPLY and LATERAL strategies       |
| Pagination                     | OFFSET versus keyset access                    |
| Optional search predicates     | Dynamic SQL and parameter-sensitive strategies |
| Dynamic SQL                    | Safe parameterization and plan reuse           |
| Implicit conversions           | Data-type and collation correctness            |
| Scalar UDF overhead            | Inlining and set-based transformations         |
| JSON query optimization        | Expression access and specialized indexes      |
| Row-by-row processing          | Replace cursor patterns where appropriate      |
| Financial query correctness    | Ledger, balances and reconciliation            |
| Execution-plan comparison      | Verify transformation effects                  |
| Practical laboratories         | Equivalent-result and workload testing         |

Start Lesson 15 — Advanced SQL Query Rewriting&#x20;
