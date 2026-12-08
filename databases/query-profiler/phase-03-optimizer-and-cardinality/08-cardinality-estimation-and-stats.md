---
status: learning
tags: [databases, query-profiler, optimizer-and-cardinality]
updated: 2026-12
---

# **Lesson 08 — Cardinality Estimation, Statistics, Histograms & Optimizer Internals**

Phase 3 — Query Optimizer & Cardinality Estimation Mastery

In Lessons 01–07, we studied how database engines physically execute SQL queries: scans, seeks, lookups, joins, sorting, aggregation, intermediate-result operators and parallel execution.

Now we are going deeper into the intelligence behind those operations.

**Why does the query optimizer choose a Nested Loop instead of a Hash Join? Why does it choose a full table scan instead of an Index Seek? Why does it allocate insufficient memory for a Sort? Why does the same query sometimes finish in 10 milliseconds and sometimes take 30 seconds?**

Many of these problems originate from cardinality estimation.

A database optimizer can have excellent physical execution algorithms, but if it incorrectly predicts the amount of data those algorithms must process, it can still select a disastrous execution plan.

This lesson will teach you how to investigate those decisions rather than simply observing their consequences.

## **Lesson roadmap**

| Section | Topic                                         |
| ------- | --------------------------------------------- |
| 01      | Query optimizer architecture                  |
| 02      | Cardinality estimation fundamentals           |
| 03      | Selectivity calculations                      |
| 04      | NDV, density and frequency                    |
| 05      | Data distributions and skew                   |
| 06      | Histogram internals                           |
| 07      | SQL Server statistics internals               |
| 08      | SQL Server cardinality estimation models      |
| 09      | PostgreSQL statistics internals               |
| 10      | PostgreSQL extended statistics                |
| 11      | MySQL index statistics and histograms         |
| 12      | Statistics sampling                           |
| 13      | Stale statistics and automatic updates        |
| 14      | Ascending-key problem                         |
| 15      | Column correlation and predicate dependencies |
| 16      | Join cardinality estimation                   |
| 17      | GROUP BY and DISTINCT estimation              |
| 18      | Q-error and estimation accuracy               |
| 19      | Cardinality error propagation                 |
| 20      | Cost models and optimizer search space        |
| 21      | Impact on joins, memory and parallelism       |
| 22      | Parameter sensitivity                         |
| 23      | Cross-engine before-and-after investigations  |
| 24      | Six-table anchor-query investigation          |
| 25      | Practical laboratories                        |
| 26      | Production troubleshooting framework          |
| 27      | Reference cheat sheet                         |

Our reference platforms are modern SQL Server, PostgreSQL 18 and MySQL 8.4 InnoDB. As in previous lessons, we will distinguish actual engine capabilities from simplified mathematical models and illustrative execution plans.

# **1. Query optimizer architecture**

## **1.1 The journey from SQL text to physical execution**

Consider:

```
SELECT
    u.country_code,
    SUM(o.total_amount) AS revenue
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.tier = 'premium'
  AND o.status = 'completed'
GROUP BY u.country_code;
```

You have specified what result you want.

You have not specified:

- Which table to access first.
- Which indexes to use.
- Which join algorithm to select.
- How many records to expect from each predicate.
- How much execution memory to allocate.
- Whether to use parallel execution.
- Whether to sort or hash the intermediate data.

Those decisions are made by the optimizer and supporting execution infrastructure.

Conceptual optimization pipeline. In real optimizers, transformations, cardinality estimation and physical costing interact repeatedly rather than occurring in strictly separate passes.

Cardinality estimation is central to the optimizer's decision-making process.

## **1.2 Logical operations versus physical implementations**

| Logical requirement            | Possible physical implementation    |
| ------------------------------ | ----------------------------------- |
| Retrieve qualifying records    | Table Scan, Index Seek, Bitmap Scan |
| Combine relations              | Nested Loop, Hash Join, Merge Join  |
| Group records                  | Hash Aggregate, Stream Aggregate    |
| Sort records                   | In-memory Sort, external merge Sort |
| Reuse an intermediate relation | Spool, Materialize, Memoize         |
| Distribute work                | Parallel scans, exchanges, Gather   |

The optimizer must estimate the workload presented to each physical operation before deciding whether that operation is economical.

## **1.3 Why cardinality changes everything**

Suppose the optimizer has two candidate plans.

**Plan A — Nested Loop**

Potentially excellent for a small outer relation.

**Plan B — Hash Join**

Potentially better for large, unordered equality joins.

Suppose the optimizer estimates 100 outer records.

It chooses Nested Loop.

But the actual outer relation contains 500,000 records.

If the average inner lookup costs 0.025 milliseconds:

\\[ 100\times0.025=2.5\text{ ms} \\]

Actual modeled lookup work:

\\[ 500,000\times0.025=12,500\text{ ms} \\]

The optimizer's choice may have been perfectly reasonable given its estimate.

The underlying problem is that the estimate was wrong by 5,000 times.

# **2. Cardinality estimation fundamentals**

## **2.1 What is cardinality?**

In query execution, cardinality refers to the number of records produced by a relational operation.

In database statistics, the term cardinality is also sometimes used to describe the number of distinct values in a column or index.

These are related but different concepts.

| Term                     | Meaning                                            |
| ------------------------ | -------------------------------------------------- |
| Table cardinality        | Number of records in a table                       |
| Operator cardinality     | Number of records produced by an operator          |
| Estimated cardinality    | Predicted number of output records                 |
| Actual cardinality       | Number of output records observed during execution |
| Column cardinality / NDV | Number of distinct column values                   |
| Join cardinality         | Number of matching records produced by a join      |
| Group cardinality        | Number of groups produced by aggregation           |

Consider our established e-commerce database:

| Table       | Table cardinality |
| ----------- | ----------------- |
| users       | 5,000,000         |
| orders      | 50,000,000        |
| order_items | 150,000,000       |
| products    | 500,000           |
| reviews     | 20,000,000        |
| categories  | 5,000             |

The optimizer does not merely need to know these table sizes.

It needs to estimate how many records survive every filter, join and grouping operation.

## **2.2 Cardinality at each execution stage**

```
SELECT
    u.country_code,
    COUNT(*) AS total_orders
FROM orders o
JOIN users u
    ON u.user_id = o.user_id
WHERE o.status = 'completed'
  AND u.tier = 'premium'
  AND u.country_code = 'SG'
GROUP BY u.country_code;
```

Even though the query returns only one record, it can process millions of intermediate records.

Final result cardinality is not a reliable measure of query complexity.

## **2.3 Where cardinality estimates appear**

### **SQL Server**

Enable the actual execution plan in SSMS or use:

```
SET STATISTICS XML ON;

SELECT *
FROM dbo.users
WHERE country_code = 'SG'
  AND tier = 'premium';

SET STATISTICS XML OFF;
```

Inspect applicable properties:

```
Estimated Number of Rows:          300
Actual Number of Rows:          150000

Estimated Number of Rows to be Read: ...
Actual Number of Rows Read:          ...

Estimated Number of Executions: ...
Actual Number of Executions:    ...
```

The distinction between rows read and rows returned is important.

An access operator can read one million records but return only 100 after applying residual predicates.

### **PostgreSQL**

```
EXPLAIN (ANALYZE, BUFFERS, VERBOSE)
SELECT *
FROM users
WHERE country_code = 'SG'
  AND tier = 'premium';
```

Illustrative output:

```
Seq Scan on users
  (cost=0.00..105000.00 rows=300 width=80)
  (actual time=0.015..420.000
   rows=150000 loops=1)

  Filter:
    ((country_code = 'SG')
     AND (tier = 'premium'))

  Rows Removed by Filter: 4850000
```

Interpretation:

| Field                   | Value     |
| ----------------------- | --------- |
| Estimated output rows   | 300       |
| Actual output rows      | 150,000   |
| Estimated output width  | 80 bytes  |
| Actual scan invocations | 1         |
| Actual rejected records | 4,850,000 |
| Total examined records  | 5,000,000 |

### **MySQL**

```
EXPLAIN ANALYZE
SELECT *
FROM users
WHERE country_code = 'SG'
  AND tier = 'premium';
```

Illustrative output:

```
-> Filter:
     ((users.country_code = 'SG')
      and (users.tier = 'premium'))

   (cost=520000 rows=300)
   (actual time=0.020..650.000
    rows=150000 loops=1)

    -> Table scan on users

       (cost=520000 rows=5000000)
       (actual rows=5000000 loops=1)
```

The filter is responsible for the difference between the five million input rows and 150,000 qualifying output rows.

## **2.4 Why optimizers estimate instead of count**

An exact cardinality calculation may require executing much of the query before selecting its plan.

That would defeat the purpose of optimization.

Instead, optimizers use compact statistical summaries, constraints, metadata and mathematical assumptions.

The fundamental challenge is information loss.

A compact summary cannot retain every detail of a large, changing, multidimensional dataset.

# **3. Selectivity — the foundation of cardinality estimation**

## **3.1 Definition**

Selectivity describes the fraction of input records satisfying a predicate.

\\[ s=\frac{\text{Qualifying rows}}{\text{Input rows}} \\]

Estimated output cardinality:

\\[ \widehat N\_{\text{output}}=N\_{\text{input}}\times\widehat s \\]

In this lesson, smaller selectivity fractions mean more restrictive predicates.

Some database practitioners use the phrase "highly selective" to describe those same restrictive predicates.

## **3.2 Equality predicate**

Suppose:

```
Total orders:      50,000,000
Completed orders:  35,000,000
```

```
SELECT *
FROM orders
WHERE status = 'completed';
```

Selectivity:

\\[ 35M\div50M=0.70 \\]

Therefore, 70% of the table qualifies.

Compare:

```
SELECT *
FROM orders
WHERE order_id = 1001;
```

Assuming a unique primary key and an existing record:

\\[ 1\div50,000,000=0.00000002 \\]

That is 0.000002%.

| Predicate          | Qualifying rows | Selectivity |
| ------------------ | --------------- | ----------- |
| status = completed | 35,000,000      | 70%         |
| status = pending   | 10,000,000      | 20%         |
| status = cancelled | 4,000,000       | 8%          |
| status = refunded  | 1,000,000       | 2%          |
| order_id = 1001    | 1               | 0.000002%   |

The selective primary-key predicate is an excellent candidate for targeted index access.

The 70% predicate might be better served by a broad scan, particularly when retrieving many columns.

## **3.3 Range predicate**

```
SELECT *
FROM orders
WHERE total_amount BETWEEN 100 AND 200;
```

Assume an illustrative continuous uniform distribution between 0 and 1,000.

\\[ s=\frac{200-100}{1000-0}=0.10 \\]

Estimated rows:

\\[ 50,000,000\times0.10=5,000,000 \\]

Real order values are rarely uniformly distributed.

The optimizer may instead use histogram boundaries and other statistical information.

For discrete values and inclusive endpoints, exact calculations must account for the discrete domain.

## **3.4 AND predicates**

Consider:

```
SELECT *
FROM users
WHERE country_code = 'SG'
  AND tier = 'premium';
```

Assume:

```
P(country_code = SG) = 10%
P(tier = premium)    = 5%
```

Under statistical independence:

\\[ P(A\cap B)=P(A)\times P(B) \\]

\\[ 0.10\times0.05=0.005 \\]

Estimated cardinality:

\\[ 5,000,000\times0.005=25,000 \\]

But if premium users are concentrated in Singapore, the actual result might be 200,000.

Then:

\\[ 200,000\div25,000=8 \\]

The independence model underestimates the result eightfold.

## **3.5 OR predicates**

For general events:

\\[ P(A\cup B)=P(A)+P(B)-P(A\cap B) \\]

Assuming independence:

\\[ P(A\cup B)=P(A)+P(B)-P(A)P(B) \\]

Example:

```
WHERE country_code = 'SG'
   OR tier = 'premium'
```

Using the previous probabilities:

\\[ 0.10+0.05-(0.10\times0.05)=0.145 \\]

Estimated rows:

\\[ 5M\times0.145=725,000 \\]

If actual overlap is 200,000 records:

\\[ 500,000+250,000-200,000=550,000 \\]

The independence-based estimate is too large.

For mutually exclusive values of the same column, such as `country_code = 'SG' OR country_code = 'MY'`, the overlap is zero.

## **3.6 NOT and NULL semantics**

In a two-valued probability model:

\\[ P(\neg A)=1-P(A) \\]

SQL predicates use three-valued logic.

For a nullable column:

```
WHERE status <> 'completed'
```

does not include rows where `status IS NULL`.

Assume:

```
Completed:     70%
Other values:  25%
NULL:           5%
```

The qualifying fraction for `status <> 'completed'` is 25%, not 30%.

NULL fractions are therefore important to accurate predicate estimation.

## **3.7 Interactive selectivity calculator**

### **Independent predicates versus observed overlap**

Table records

**5,000,000**

Predicate A selectivity

**10%**

Predicate B selectivity

**5%**

Actual overlap

**4.0%**

Independence estimate (AND)

# **25,000**

Actual overlapping rows

# **200,000**

Estimated OR output

# **725,000**

Actual OR output

# **550,000**

The actual overlap is constrained to mathematically possible values. This models basic independent predicates, not a particular engine's complete estimator.

The key lesson is that accurate individual predicate estimates do not guarantee an accurate combined estimate.

# **4. NDV, density and frequency**

## **4.1 What is NDV?**

NDV means **Number of Distinct Values**.

```
SELECT
    COUNT(*) AS total_rows,
    COUNT(DISTINCT user_id) AS distinct_users
FROM orders;
```

Assume:

```
Orders:                50,000,000
Distinct user IDs:      5,000,000
```

Average records per distinct user:

\\[ 50M\div5M=10 \\]

If user IDs were uniformly distributed, an equality predicate would return approximately ten orders.

```
WHERE user_id = 1001
```

But a particular user might have one order or one million orders.

NDV describes how many distinct values exist, not how frequently every individual value occurs.

## **4.2 Density**

A common simplified distinct-value density model is:

\\[ d=\frac{1}{NDV} \\]

For five million distinct user IDs:

\\[ d=\frac{1}{5,000,000}=0.0000002 \\]

Estimated records for an unknown uniformly distributed value:

\\[ 50,000,000\times0.0000002=10 \\]

SQL Server's density vector includes this kind of distinct-value information for applicable column prefixes.

Do not confuse database statistical density with physical page density or storage fill factor.

## **4.3 Same NDV, completely different distributions**

**Uniform distribution — 1,000,000 records, 5 distinct values**

Value 1

20%

Value 2

20%

Value 3

20%

Value 4

20%

Value 5

20%

**Skewed distribution — 1,000,000 records, 5 distinct values**

Value 1

80%

Value 2

10%

Value 3

5%

Value 4

4%

Value 5

1%

Both distributions have:

```
NDV = 5
Average records per value = 200,000
Density = 0.2
```

However, the skewed distribution contains one value with 800,000 records and another with only 10,000.

| Value | Uniform estimate | Skewed actual | Estimation error factor |
| ----- | ---------------- | ------------- | ----------------------- |
| 1     | 200,000          | 800,000       | 4×                      |
| 2     | 200,000          | 100,000       | 2×                      |
| 3     | 200,000          | 50,000        | 4×                      |
| 4     | 200,000          | 40,000        | 5×                      |
| 5     | 200,000          | 10,000        | 20×                     |

This is why NDV alone cannot describe skew.

## **4.4 Composite NDV**

Consider the users table:

```
NDV(country_code) = 200
NDV(tier)         = 4
```

If every possible combination exists:

\\[ NDV(country\\\_code,tier)=200\times4=800 \\]

But suppose only 450 combinations actually exist.

Then the observed composite NDV is 450.

The product of individual distinct counts is merely an upper bound, additionally limited by the total number of records.

Composite distinct-value information is particularly useful for estimating:

```
GROUP BY country_code, tier
```

and applicable multicolumn equality predicates.

## **4.5 Inspect actual distributions**

All three engines support:

```
SELECT
    country_code,
    COUNT(*) AS user_count
FROM users
GROUP BY country_code
ORDER BY user_count DESC;
```

For combinations:

```
SELECT
    country_code,
    tier,
    COUNT(*) AS user_count
FROM users
GROUP BY
    country_code,
    tier
ORDER BY user_count DESC;
```

To measure multicolumn NDV portably:

```
SELECT COUNT(*) AS distinct_combinations
FROM (
    SELECT DISTINCT
        country_code,
        tier
    FROM users
) AS combinations;
```

These queries can be expensive on production-scale tables. Run them against an appropriate reporting environment or within an approved resource budget.

# **5. Data distributions and optimizer assumptions**

Statistics are useful because real-world data follows different distributions.

## **5.1 Common distribution patterns**

**Uniform**

Similar frequency for each value.

**Normal-like**

Most values cluster near the center.

**Long-tail / Zipf-like**

Few very common values and many rare values.

**Bimodal**

Two major concentrations of values.

Database examples:

| Distribution        | Example                                                     |
| ------------------- | ----------------------------------------------------------- |
| Uniform             | Randomly distributed identifier buckets                     |
| Normal-like         | Certain measured product characteristics                    |
| Long-tail           | Orders per customer, views per product                      |
| Bimodal             | Different customer segments with distinct spending patterns |
| Highly concentrated | Boolean flags or payment status                             |
| Temporal            | Transaction volume by day or hour                           |
| Sparse              | Optional attributes that are mostly NULL                    |

A uniform distribution is mathematically convenient, but financial, retail and event workloads frequently exhibit skew, seasonality and correlated attributes.

## **5.2 Most Common Values — MCV**

An MCV list stores especially informative frequently occurring values and their estimated frequencies.

For example:

| Country                 | Estimated frequency |
| ----------------------- | ------------------- |
| SG                      | 40%                 |
| MY                      | 25%                 |
| ID                      | 15%                 |
| Remaining 197 countries | 20%                 |

For:

```
WHERE country_code = 'SG'
```

the optimizer can use 40%, rather than a uniform estimate of:

\\[ 1\div200=0.5\\% \\]

For a five-million-user table:

```
Frequency-aware estimate: 2,000,000
Uniform estimate:            25,000
```

Difference:

\\[ 2,000,000\div25,000=80\times \\]

An accurate MCV entry can therefore prevent a severe access-path or join-algorithm mistake.

## **5.3 Estimate values outside the MCV list**

Suppose:

```
Total rows:            1,000,000
NULL fraction:               5%
Total non-null NDV:         100
MCV entries:                10
Combined MCV frequency:     60%
```

The remaining non-null fraction is:

\\[ 1-0.05-0.60=0.35 \\]

Remaining distinct values:

\\[ 100-10=90 \\]

Average residual frequency:

\\[ 0.35\div90\approx0.003889 \\]

Estimated rows for an ordinary non-MCV value:

\\[ 1,000,000\times0.003889\approx3,889 \\]

This residual-frequency approach is important in PostgreSQL equality estimation, subject to further implementation details and statistical safeguards.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



# **6. Histogram internals**

A histogram is a compact statistical representation of how values are distributed within a column.

Histograms are particularly important for estimating equality and range predicates.

## **6.1 From raw records to histogram buckets**

Suppose we have the following 20 order amounts:

```
10, 10, 10, 20, 20,
30, 30, 30, 30, 40,
50, 60, 70, 80, 90,
100, 100, 100, 100, 100
```

The exact frequency distribution is:

0246102030405060708090100

A database could store the frequency of every distinct value.

That would be manageable for ten distinct amounts.

But if a column contains 20 million distinct values, retaining every frequency could become expensive.

The optimizer instead uses compact statistical structures.

## **6.2 Equi-width histogram**

An equi-width histogram divides the value domain into ranges of equal width.

For example:

| Bucket | Value range | Records |
| ------ | ----------- | ------- |
| 1      | 1–20        | 5       |
| 2      | 21–40       | 5       |
| 3      | 41–60       | 2       |
| 4      | 61–80       | 2       |
| 5      | 81–100      | 6       |

The weakness is that some buckets may contain enormous numbers of records while others contain almost none.

## **6.3 Equi-height histogram**

An equi-height histogram attempts to retain approximately equal numbers of records in each bucket.

The value-range width can vary considerably.

Illustration of the general histogram concept, not a histogram computed from the preceding 20-row dataset. Repeated boundary values can prevent perfectly equal bucket populations.

Equi-height histograms are useful for capturing uneven distributions because densely populated value ranges receive more statistical resolution.

## **6.4 Singleton histogram**

A singleton histogram retains frequencies for individual values.

| Value     | Frequency | Cumulative frequency |
| --------- | --------- | -------------------- |
| completed | 0.70      | 0.70                 |
| pending   | 0.20      | 0.90                 |
| cancelled | 0.08      | 0.98                 |
| refunded  | 0.02      | 1.00                 |

The cumulative column above follows the displayed category order. Actual histogram serialization uses its applicable value ordering.

A singleton representation is especially useful for low-NDV columns such as statuses, types and categories.

## **6.5 Histograms versus MCV lists**

| Structure               | Information retained                              |
| ----------------------- | ------------------------------------------------- |
| NDV                     | Number of distinct values                         |
| Density                 | Average distinct-value frequency information      |
| Histogram               | Distribution across ordered value ranges          |
| MCV                     | Individual frequencies for selected common values |
| NULL fraction           | Proportion of missing values                      |
| Multivariate statistics | Information about combinations of columns         |

The engines do not all use the same histogram architecture.

| Engine     | Main statistical representation                                                  |
| ---------- | -------------------------------------------------------------------------------- |
| SQL Server | Histogram with boundary frequencies and range summaries, plus density vector     |
| PostgreSQL | MCV list and approximately equal-population histogram bounds for residual values |
| MySQL      | Singleton or equi-height histogram, plus separate index statistics               |

## **6.6 Interactive histogram range estimator**

Suppose a column contains one million records distributed across five numerical ranges.

### **Estimate rows for a numerical range**

Lower boundary

**50**

Upper boundary

**250**

Estimated qualifying rows

# **575,000**

Estimated selectivity

# **57.50%**

Continuous uniform interpolation within each bucket. Actual database estimators use additional boundary, type and frequency information.

With the default range of 50 to 250:

```
50–100:   50% × 400,000 = 200,000
100–200: 100% × 300,000 = 300,000
200–250:  50% × 150,000 =  75,000
                         -------
Estimated total:          575,000
```

Selectivity:

\\[ 575,000\div1,000,000=57.5\\% \\]

## **6.7 Histogram limitations**

Histograms can produce inaccurate estimates even when they were collected recently.

| Limitation         | Reason                                                             |
| ------------------ | ------------------------------------------------------------------ |
| Limited buckets    | Cannot retain every value frequency                                |
| Within-bucket skew | Interpolation may assume more uniformity than exists               |
| Sampling error     | Rare or clustered values may be underrepresented                   |
| New values         | Newly inserted values may fall outside existing boundaries         |
| Column correlation | One-dimensional distribution does not describe joint distributions |
| Expressions        | Statistics on a base column may not describe transformed values    |
| Join correlation   | Independent table summaries may not describe filtered key overlap  |

A fresh histogram is not the same as an exact distribution.

# **7. SQL Server statistics internals**

This section is particularly important for engineers investigating actual SQL Server execution plans.

## **7.1 What is a statistics object?**

A statistics object contains information that SQL Server can use to estimate the distribution of one or more columns.

A typical object exposes three major components through `DBCC SHOW_STATISTICS`:

SQL Server histograms contain at most 200 steps. A multicolumn statistics object does not create a separate histogram for every participating column.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **7.2 Types of SQL Server statistics**

| Type                             | How it originates                                         |
| -------------------------------- | --------------------------------------------------------- |
| Index statistics                 | Created as part of an index                               |
| Automatically created statistics | Generated for eligible predicate columns                  |
| User-created statistics          | Explicit `CREATE STATISTICS` statement                    |
| Filtered statistics              | Describe a specified subset of rows                       |
| Incremental statistics           | Support applicable partition-level statistics maintenance |

A statistics object is not an index.

Creating statistics does not create a physical access path.

It improves information available for optimization.

## **7.3 Inspect existing statistics**

```
SELECT
    s.stats_id,
    s.name AS statistics_name,

    s.auto_created,
    s.user_created,
    s.no_recompute,

    s.has_filter,
    s.filter_definition,

    s.is_incremental,

    p.last_updated,
    p.rows,
    p.rows_sampled,
    p.steps,
    p.modification_counter

FROM sys.stats AS s

OUTER APPLY sys.dm_db_stats_properties(
    s.object_id,
    s.stats_id
) AS p

WHERE s.object_id = OBJECT_ID(N'dbo.orders')

ORDER BY s.stats_id;
```

Illustrative output:

| Statistics           | Rows | Sampled | Steps | Modifications |
| -------------------- | ---- | ------- | ----- | ------------- |
| PK_orders            | 50M  | 50M     | 200   | 12,000        |
| IX_orders_user_id    | 50M  | 1M      | 200   | 12,000        |
| ST_orders_status     | 50M  | 500K    | 4     | 240,000       |
| ST_orders_created_at | 48M  | 600K    | 200   | 2M            |

Notice that different statistics on the same table can have different collection times, sample sizes and modification counters.

Statistics freshness must be investigated per relevant object, not merely per table.

## **7.4 Inspect statistics columns**

```
SELECT
    s.name AS statistics_name,
    sc.stats_column_id,
    c.name AS column_name

FROM sys.stats s

JOIN sys.stats_columns sc
    ON sc.object_id = s.object_id
   AND sc.stats_id = s.stats_id

JOIN sys.columns c
    ON c.object_id = sc.object_id
   AND c.column_id = sc.column_id

WHERE s.object_id = OBJECT_ID(N'dbo.orders')

ORDER BY
    s.name,
    sc.stats_column_id;
```

The first column is particularly important because it is the histogram column.

## **7.5 Create a statistics object**

```
CREATE STATISTICS ST_orders_total_amount
ON dbo.orders (total_amount)
WITH FULLSCAN;
```

`FULLSCAN` instructs SQL Server to collect the relevant statistics from all rows rather than using ordinary sampling.

It does not remove the histogram's finite resolution.

Inspect:

```
DBCC SHOW_STATISTICS (
    'dbo.orders',
    'ST_orders_total_amount'
);
```

The command returns the header, density vector and histogram.

You can inspect a particular component:

```
DBCC SHOW_STATISTICS (
    'dbo.orders',
    'ST_orders_total_amount'
)
WITH HISTOGRAM;
```

## **7.6 Reading the statistics header**

Illustrative output:

| Property           | Value                |
| ------------------ | -------------------- |
| Rows               | 50,000,000           |
| Rows Sampled       | 1,000,000            |
| Steps              | 200                  |
| Average key length | 9                    |
| Updated            | Collection timestamp |

Sampling percentage:

\\[ 1M\div50M\times100=2\\% \\]

A 2% sample is not automatically inaccurate.

Its quality depends on distribution, sampling mechanism, cardinality and the specific predicate being estimated.

Also distinguish the legacy header field named Density from the useful `All density` values in the density vector.

## **7.7 Reading the SQL Server histogram**

Assume a simplified histogram on a numeric amount column.

| RANGE_HI_KEY | EQ_ROWS | RANGE_ROWS | DISTINCT_RANGE_ROWS | AVG_RANGE_ROWS |
| ------------ | ------- | ---------- | ------------------- | -------------- |
| 10           | 50,000  | 0          | 0                   | 0              |
| 100          | 100,000 | 900,000    | 89                  | 10,112.36      |
| 200          | 80,000  | 1,980,000  | 99                  | 20,000         |
| 500          | 50,000  | 2,990,000  | 299                 | 10,000         |
| 1000         | 20,000  | 998,000    | 499                 | 2,000          |

Meaning of each field:

| Field               | Meaning                                                                                  |
| ------------------- | ---------------------------------------------------------------------------------------- |
| RANGE_HI_KEY        | Upper boundary value of the histogram step                                               |
| EQ_ROWS             | Estimated number of records exactly equal to the upper boundary                          |
| RANGE_ROWS          | Estimated records between the previous and current boundaries, excluding both boundaries |
| DISTINCT_RANGE_ROWS | Estimated distinct values inside that open range                                         |
| AVG_RANGE_ROWS      | Average records per distinct interior value                                              |

## **7.8 Visualize one histogram step**

Illustrative integer-domain step. The previous boundary's equality rows belong to the previous step.

## **7.9 Equality estimation at a boundary**

```
SELECT *
FROM dbo.orders
WHERE total_amount = 200;
```

The histogram has an exact boundary at 200.

A simplified histogram-based estimate uses:

```
EQ_ROWS = 80,000
```

The actual optimizer may apply other adjustments depending on compilation context and statistics.

## **7.10 Equality estimation inside a range**

```
SELECT *
FROM dbo.orders
WHERE total_amount = 150;
```

There is no dedicated boundary at 150 in this example.

Average interior frequency:

\\[ \frac{1,980,000}{99}=20,000 \\]

A simplified estimate is 20,000 records.

Suppose the actual amount 150 occurs 180,000 times.

The estimate is too small by:

\\[ 180,000\div20,000=9\times \\]

The histogram was unable to preserve that particular value's frequency separately.

## **7.11 Range estimation**

Consider an integer-valued example:

```
WHERE total_amount > 150
  AND total_amount <= 200
```

Interior qualifying values:

```
151–199 = 49 values
```

Estimated interior records:

\\[ 49\times20,000=980,000 \\]

Boundary contribution:

\\[ 80,000 \\]

Estimated total:

\\[ 980,000+80,000=1,060,000 \\]

This is a simplified uniform-within-step calculation, not a claim that every SQL Server CE version uses exactly this arithmetic for every type and predicate.

## **7.12 Programmatically retrieve histogram rows**

```
SELECT
    h.step_number,
    h.range_high_key,
    h.equal_rows,
    h.range_rows,
    h.distinct_range_rows,
    h.average_range_rows

FROM sys.stats AS s

CROSS APPLY sys.dm_db_stats_histogram(
    s.object_id,
    s.stats_id
) AS h

WHERE s.object_id = OBJECT_ID(N'dbo.orders')
  AND s.name = N'ST_orders_total_amount'

ORDER BY h.step_number;
```

This is useful when building automated statistics inspection tools.

## **7.13 Multicolumn density vectors**

Create:

```
CREATE STATISTICS ST_users_country_tier
ON dbo.users (
    country_code,
    tier
)
WITH FULLSCAN;
```

Inspect:

```
DBCC SHOW_STATISTICS (
    'dbo.users',
    'ST_users_country_tier'
)
WITH DENSITY_VECTOR;
```

Illustrative output:

| Columns            | All density | Implied NDV |
| ------------------ | ----------- | ----------- |
| country_code       | 0.005       | 200         |
| country_code, tier | 0.00222222  | 450         |

The second entry describes distinct combinations.

For a simplified uniformly distributed combination estimate:

\\[ 5,000,000\times0.00222222 \approx11,111 \\]

However, the real joint frequencies may vary considerably.

A composite density vector cannot tell the optimizer the exact frequency of every country/tier combination.

**Multicolumn statistics are not equivalent to a full multidimensional histogram.**

## **7.14 Statistics column order matters**

Compare:

```
CREATE STATISTICS ST_country_tier
ON dbo.users (country_code, tier);
```

With:

```
CREATE STATISTICS ST_tier_country
ON dbo.users (tier, country_code);
```

The histogram column differs.

| Object          | Histogram column | Density prefixes                  |
| --------------- | ---------------- | --------------------------------- |
| ST_country_tier | country_code     | country_code; country_code + tier |
| ST_tier_country | tier             | tier; tier + country_code         |

Creating both objects can sometimes supply useful additional information, but statistics maintenance and compilation overhead should also be considered.

## **7.15 Filtered statistics**

Suppose only 2% of orders are refunded, and the refund amount distribution differs significantly from ordinary orders.

```
CREATE STATISTICS ST_refunded_amount
ON dbo.orders (total_amount)
WHERE status = 'refunded'
WITH FULLSCAN;
```

This describes the conditional distribution:

\\[ P(\text{amount}\mid\text{status = refunded}) \\]

Rather than only the global distribution:

\\[ P(\text{amount}) \\]

It may improve estimates for an applicable query such as:

```
SELECT *
FROM dbo.orders
WHERE status = 'refunded'
  AND total_amount > 1000;
```

The optimizer must be able to establish that the filtered statistics are applicable to the query.

Parameterization and predicate form can affect that applicability.

# **8. SQL Server cardinality estimation models**

SQL Server's CE is not one fixed algorithm used identically across all versions.

## **8.1 Legacy and modern CE models**

The database compatibility level and applicable hints/configuration influence which estimation model is used.

Historically:

| Model           | General association                                           |
| --------------- | ------------------------------------------------------------- |
| CE 70           | Legacy cardinality estimation assumptions                     |
| CE 120          | Model introduced with SQL Server 2014 compatibility level 120 |
| Later CE models | Subsequent compatibility-level improvements                   |

Inspect:

```
SELECT
    name,
    compatibility_level
FROM sys.databases
WHERE database_id = DB_ID();
```

Also inspect the actual plan XML:

```
<StmtSimple
    CardinalityEstimationModelVersion="160"
    ... >
```

This is an illustrative CE version property. Your actual value depends on your database and compilation configuration.

## **8.2 Independence versus partial correlation**

The independence model estimates multiple predicates as:

\\[ s=s_1s_2s_3\cdots s_n \\]

Modern SQL Server CE can use alternative assumptions, including partial-correlation models.

A commonly discussed simplified exponential-backoff form is:

\\[ s=s_1 s_2^{1/2} s_3^{1/4} s_4^{1/8} \\]

where selectivities are arranged from most restrictive to least restrictive.

Microsoft documents partially correlated estimation and variations of exponential backoff in its CE feedback documentation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



This is not the universal formula for every SQL Server predicate combination.

## **8.3 Worked comparison**

Suppose three predicates have selectivities:

```
A = 1%
B = 10%
C = 20%
```

Independence:

\\[ 0.01\times0.10\times0.20=0.0002 \\]

For five million records:

\\[ 5M\times0.0002=1,000 \\]

Simplified partial-correlation model:

\\[ 0.01\times\sqrt{0.10} \times\sqrt[4]{0.20} \approx0.002115 \\]

Estimated cardinality:

\\[ 5M\times0.002115\approx10,574 \\]

Full positive-correlation upper-overlap model:

\\[ s=\min(0.01,0.10,0.20)=0.01 \\]

Estimated cardinality:

\\[ 5M\times0.01=50,000 \\]

015K30K45K60KIndependencePartial correlationMaximum overlap

The most accurate model depends on the actual joint distribution.

Partial correlation is not always more accurate than independence.

## **8.4 Interactive CE assumption simulator**

### **How predicate assumptions change cardinality**

Table records

**5,000,000**

Predicate A

**1%**

Predicate B

**10%**

Predicate C

**20%**

Independence

**1,000**

Partial correlation

**10,574**

Maximum possible overlap

**50,000**

Illustrative mathematical assumptions. The simulator does not reproduce the internal behavior of a particular SQL Server build.

## **8.5 Containment assumptions**

For join estimation, the optimizer also needs assumptions about whether values on different inputs overlap.

Imagine:

```
Filtered orders user IDs:       100,000 distinct
Filtered users user IDs:        100,000 distinct
```

Those sets could:

- Completely overlap.
- Partially overlap.
- Have no matching keys.

Their individual NDVs are identical in every scenario.

Join containment assumptions attempt to estimate the relationship between those value sets.

SQL Server's legacy and modern CE models differ in applicable correlation and containment assumptions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



We will investigate the join mathematics in section 16.

## **8.6 Compare CE models safely**

On an appropriately supported SQL Server version:

```
SELECT *
FROM dbo.users
WHERE country_code = 'SG'
  AND tier = 'premium'
OPTION (
    USE HINT('FORCE_LEGACY_CARDINALITY_ESTIMATION')
);
```

Compare against:

```
SELECT *
FROM dbo.users
WHERE country_code = 'SG'
  AND tier = 'premium'
OPTION (
    USE HINT('FORCE_DEFAULT_CARDINALITY_ESTIMATION')
);
```

Inspect estimated rows, actual rows, join strategy and resource usage.

The hints are experimental controls here, not blanket production recommendations.

A query that improves under the legacy model does not establish that every query on the server should use legacy CE.

## **8.7 Cardinality estimation feedback**

Eligible modern SQL Server workloads can use CE feedback to adjust certain estimation assumptions across repeated executions.

Inspect:

```
SELECT
    name,
    value
FROM sys.database_scoped_configurations
WHERE name = 'CE_FEEDBACK';
```

Where supported and configured:

```
SELECT
    plan_id,
    feature_desc,
    state_desc,
    feedback_data
FROM sys.query_store_plan_feedback;
```

CE feedback requires applicable version, compatibility-level and Query Store prerequisites.

It does not automatically create a complete statistical model of your data, nor does it correct incorrect SQL business semantics.

# **9. PostgreSQL statistics internals**

PostgreSQL exposes particularly useful statistical information through its system catalogs.

Learning to read `pg_stats` is essential for understanding PostgreSQL execution plans.

## **9.1 Statistics architecture**

The planner consumes internal statistics directly; the readable views are primarily useful for inspection.

## **9.2 Inspect table cardinality**

```
SELECT
    oid::regclass AS relation_name,
    reltuples AS estimated_rows,
    relpages AS estimated_pages
FROM pg_class
WHERE oid = 'public.orders'::regclass;
```

`reltuples` and `relpages` are approximate catalog values.

The planner can adjust its estimates using current relation size information.

Do not treat `reltuples` as an exact replacement for `COUNT(*)`.

## **9.3 Inspect column statistics**

```
SELECT
    schemaname,
    tablename,
    attname,

    null_frac,
    avg_width,
    n_distinct,

    most_common_vals,
    most_common_freqs,
    histogram_bounds,
    correlation

FROM pg_stats

WHERE schemaname = 'public'
  AND tablename = 'orders';
```

Example:

| Column       | null_frac | avg_width | n_distinct | correlation |
| ------------ | --------- | --------- | ---------- | ----------- |
| order_id     | 0         | 8         | -1         | 0.99        |
| user_id      | 0         | 8         | -0.1       | 0.02        |
| status       | 0         | 10        | 4          | 0.15        |
| total_amount | 0         | 8         | 100,000    | 0.01        |
| created_at   | 0         | 8         | -0.8       | 0.98        |

These values are illustrative.

## **9.4 Understand every important field**

| Field             | Interpretation                                                    |
| ----------------- | ----------------------------------------------------------------- |
| null_frac         | Estimated fraction of NULL records                                |
| avg_width         | Estimated average column representation width                     |
| n_distinct        | Distinct-value estimate or proportional distinct estimate         |
| most_common_vals  | Selected frequent values                                          |
| most_common_freqs | Frequencies corresponding to those values                         |
| histogram_bounds  | Ordered boundaries describing residual values                     |
| correlation       | Correlation between logical column order and physical table order |

PostgreSQL documents these statistics and their use in estimating query output.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **9.5 Negative n_distinct values**

PostgreSQL can represent NDV as a positive count or a negative proportional estimate.

For a table containing 50 million records:

| n_distinct | Interpretation                                   | Implied NDV |
| ---------- | ------------------------------------------------ | ----------- |
| 4          | Approximately four distinct values               | 4           |
| 100,000    | Approximately 100,000 distinct values            | 100,000     |
| -0.1       | Distinct count approximately 10% of table size   | 5,000,000   |
| -0.5       | Distinct count approximately 50% of table size   | 25,000,000  |
| -1         | Distinct count approximately equal to table size | 50,000,000  |

For a negative value:

\\[ NDV\approx |n\_{\text{distinct}}|\times N \\]

Example:

```
n_distinct = -0.1
Table cardinality = 50M
```

Estimated NDV:

\\[ 0.1\times50M=5M \\]

This representation allows the distinct estimate to scale with table-size estimates.

## **9.6 PostgreSQL MCV equality estimation**

Suppose:

```
most_common_vals:
{completed,pending,cancelled,refunded}

most_common_freqs:
{0.70,0.20,0.08,0.02}
```

Query:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT *
FROM orders
WHERE status = 'refunded';
```

Expected frequency-based estimate:

\\[ 50M\times0.02=1M \\]

Illustrative plan:

```
Bitmap Heap Scan on orders
  (cost=... rows=1000000 width=80)
  (actual rows=1012000 loops=1)

  Recheck Cond: (status = 'refunded')

  -> Bitmap Index Scan
       on idx_orders_status
       (actual rows=1012000 loops=1)
```

The estimate is close to reality because the statistical representation retains that particular value's frequency.

## **9.7 PostgreSQL histogram bounds**

Suppose `pg_stats.histogram_bounds` contains:

```
{0, 100, 200, 400, 1000}
```

Assume for teaching purposes:

```
MCV population:   20%
NULL population:   5%
Residual:         75%
```

The five boundaries define four approximate equal-population residual intervals.

Each interval represents:

\\[ 75\\%\div4=18.75\\% \\]

of total table records.

Bucket widths are schematic. The important relationship is the approximate residual probability assigned to each interval.

For:

```
WHERE total_amount < 300
```

A simplified histogram calculation includes:

- Two complete residual intervals.
- Approximately half the 200–400 interval.
- Applicable MCV entries satisfying the predicate.

Residual contribution:

\\[ 2.5\times0.1875=0.46875 \\]

If qualifying MCV entries contribute another 12%:

\\[ 0.46875+0.12=0.58875 \\]

For 50 million rows:

\\[ 50M\times0.58875=29,437,500 \\]

The MCV contribution and histogram contribution are combined without counting those MCV records twice.

## **9.8 Physical correlation in PostgreSQL**

This property is frequently misunderstood.

`pg_stats.correlation` is not the correlation between two SQL columns.

It describes the relationship between a column's logical ordering and the physical ordering of table tuples.

**High physical correlation**

Nearby keys tend to be stored near one another.

**Low physical correlation**

Nearby keys may require visits to scattered heap pages.

A correlation close to positive or negative one can indicate favorable physical locality for suitable ordered access.

A correlation near zero indicates weaker linear ordering correspondence.

This can influence index-access cost even if estimated qualifying row counts are identical.

## **9.9 Statistics target**

Inspect:

```
SHOW default_statistics_target;
```

The standard default is 100.

For an important skewed column, test:

```
ALTER TABLE orders
ALTER COLUMN user_id
SET STATISTICS 1000;

ANALYZE orders;
```

A larger target can increase statistical resolution and sampling effort.

It can also increase statistics collection time, storage and planning overhead.

Use column-specific increases for demonstrated problems rather than assigning very high targets to every column.

Restore the default target:

```
ALTER TABLE orders
ALTER COLUMN user_id
SET STATISTICS -1;

ANALYZE orders;
```

# **10. PostgreSQL extended statistics — deep dive**

Single-column statistics are insufficient when important predicates depend on combinations of columns.

PostgreSQL provides extended statistics for this purpose.

## **10.1 Three major extended-statistics kinds**

| Kind         | Purpose                                                               |
| ------------ | --------------------------------------------------------------------- |
| dependencies | Capture applicable functional or statistical dependency relationships |
| mcv          | Capture frequencies of common multicolumn combinations                |
| ndistinct    | Improve distinct-combination estimates, particularly grouping         |

Create all three:

```
CREATE STATISTICS ST_users_country_tier
    (dependencies, mcv, ndistinct)
ON country_code, tier
FROM users;

ANALYZE users;
```

The CREATE statement defines the statistics object. ANALYZE collects its data.

## **10.2 Functional dependency**

Suppose a laboratory users table has the following distribution:

| Country | Tier    | Records |
| ------- | ------- | ------- |
| SG      | premium | 100,000 |
| MY      | free    | 900,000 |

Every SG user is premium.

Every premium user is from SG.

Individual selectivities:

\\[ P(SG)=0.1 \\]

\\[ P(premium)=0.1 \\]

Independence estimate:

\\[ 1M\times0.1\times0.1=10,000 \\]

Actual joint cardinality:

\\[ 100,000 \\]

The predicates are redundant for this particular distribution.

Create:

```
CREATE STATISTICS ST_users_dependency
    (dependencies)
ON country_code, tier
FROM users;

ANALYZE users;
```

A strong dependency can help the planner avoid treating both qualifying predicates as fully independent.

## **10.3 Important dependency limitation**

Consider:

```
WHERE country_code = 'SG'
  AND tier = 'free'
```

In our example, the actual output is zero.

Functional-dependency statistics alone may not capture that this particular pair is impossible.

A dependency strength describes the relationship between columns, but not necessarily the detailed mapping of individual values.

This is one reason multivariate MCV statistics are useful.

## **10.4 Multivariate MCV**

```
CREATE STATISTICS ST_users_mcv
    (mcv)
ON country_code, tier
FROM users;

ANALYZE users;
```

Conceptual representation:

| country_code | tier    | Joint frequency | Independent frequency |
| ------------ | ------- | --------------- | --------------------- |
| SG           | premium | 0.10            | 0.01                  |
| MY           | free    | 0.90            | 0.81                  |

For SG/premium:

\\[ \text{Joint frequency}=0.10 \\]

Instead of:

\\[ 0.10\times0.10=0.01 \\]

The planner now has information about specific value combinations.

Multivariate MCV and dependency statistics solve related but distinct estimation problems. PostgreSQL provides worked examples of both mechanisms.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **10.5 Inspect extended statistics**

```
SELECT
    statistics_name,
    attnames,
    kinds,

    n_distinct,
    dependencies,

    most_common_vals,
    most_common_freqs,
    most_common_base_freqs

FROM pg_stats_ext

WHERE schemaname = 'public'
  AND tablename = 'users';
```

`most_common_base_freqs` provides useful comparison information about frequencies expected from individual-column distributions.

A large difference between an observed combination frequency and its corresponding base frequency indicates a meaningful statistical relationship.

## **10.6 Inspect individual multivariate MCV entries**

For appropriately privileged users:

```
SELECT
    e.stxname,
    m.index,
    m.values,
    m.nulls,
    m.frequency,
    m.base_frequency

FROM pg_statistic_ext AS e

JOIN pg_statistic_ext_data AS d
    ON d.stxoid = e.oid

CROSS JOIN LATERAL
    pg_mcv_list_items(d.stxdmcv) AS m

WHERE e.stxname = 'st_users_mcv';
```

The lower-level statistics catalogs can have access restrictions.

Prefer `pg_stats_ext` for ordinary inspection.

## **10.7 Multivariate NDV**

Suppose:

```
NDV(country_code) = 200
NDV(tier) = 4
Actual distinct combinations = 450
```

Query:

```
SELECT
    country_code,
    tier,
    COUNT(*)
FROM users
GROUP BY country_code, tier;
```

A simple product-based model might predict up to 800 groups.

Extended NDV statistics can supply a better estimate of the actual 450 combinations.

```
CREATE STATISTICS ST_users_ndv
    (ndistinct)
ON country_code, tier
FROM users;

ANALYZE users;
```

Better group estimates can improve:

- HashAggregate workspace estimates.
- Choice between hashing and sorting.
- Partial aggregation decisions.
- Cardinality of subsequent joins.

## **10.8 Expression statistics**

Suppose:

```
SELECT *
FROM orders
WHERE EXTRACT(MONTH FROM created_at) = 12;
```

Statistics on raw `created_at` values do not directly describe the distribution of extracted months.

PostgreSQL supports statistics on eligible expressions:

```
CREATE STATISTICS ST_orders_month
ON (EXTRACT(MONTH FROM created_at))
FROM orders;

ANALYZE orders;
```

This improves information about the expression but does not provide an indexed access path.

For appropriate queries, a sargable date range or expression index might separately improve physical access.

## **10.9 Extended statistics limitations**

PostgreSQL 18 extended statistics should not be treated as a general cross-table correlation model.

In particular, ordinary extended statistics do not directly solve general join-selectivity estimation between different tables.

Also, functional-dependency statistics have restrictions on the predicate forms for which they can be used.

Consult the supported behavior before expecting a particular statistics kind to fix a particular plan.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



# **11. MySQL statistics internals**

MySQL InnoDB uses index statistics and histogram statistics that must be understood separately.

## **11.1 Index cardinality**

```
SHOW INDEX FROM orders;
```

Relevant output:

| Key_name               | Seq_in_index | Column_name | Cardinality |
| ---------------------- | ------------ | ----------- | ----------- |
| PRIMARY                | 1            | order_id    | 50,000,000  |
| idx_orders_user        | 1            | user_id     | 5,000,000   |
| idx_orders_status_user | 1            | status      | 4           |
| idx_orders_status_user | 2            | user_id     | 12,000,000  |

The Cardinality field is an estimate.

For a composite index, later key parts can describe distinct index prefixes, not merely independent distinct counts of the latest column.

## **11.2 Persistent InnoDB statistics**

Inspect table-level statistics:

```
SELECT
    database_name,
    table_name,
    last_update,
    n_rows,
    clustered_index_size,
    sum_of_other_index_sizes

FROM mysql.innodb_table_stats

WHERE database_name = DATABASE()
  AND table_name = 'orders';
```

Inspect index statistics:

```
SELECT
    index_name,
    stat_name,
    stat_value,
    sample_size,
    stat_description,
    last_update

FROM mysql.innodb_index_stats

WHERE database_name = DATABASE()
  AND table_name = 'orders'

ORDER BY index_name, stat_name;
```

Illustrative result:

| Index                  | stat_name    | stat_value |
| ---------------------- | ------------ | ---------- |
| PRIMARY                | n_diff_pfx01 | 50,000,000 |
| idx_orders_user        | n_diff_pfx01 | 5,000,000  |
| idx_orders_user        | n_diff_pfx02 | 50,000,000 |
| idx_orders_status_user | n_diff_pfx01 | 4          |
| idx_orders_status_user | n_diff_pfx02 | 12,000,000 |

InnoDB secondary-index records also contain applicable primary-key information, which can appear in longer internal index-prefix statistics.

## **11.3 Estimate average value-group size**

Suppose:

```
Table records: 50,000,000
Distinct user_id index prefix: 5,000,000
```

Average value-group size:

\\[ 50M\div5M=10 \\]

That information is useful when estimating repeated access through a nonunique index.

However, index dives and other available estimation mechanisms can provide different estimates for specific values.

## **11.4 MySQL histogram architecture**

MySQL supports single-column histograms of two major forms:

**Singleton**

Retains individual value frequencies through cumulative probabilities.

**Equi-height**

Retains range boundaries, cumulative frequencies and distinct estimates.

MySQL selects an applicable histogram representation according to the column distribution and requested bucket count.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **11.5 Create a histogram**

```
ANALYZE TABLE orders
UPDATE HISTOGRAM ON status
WITH 16 BUCKETS;
```

For a high-NDV numerical column:

```
ANALYZE TABLE orders
UPDATE HISTOGRAM ON total_amount
WITH 128 BUCKETS;
```

MySQL histogram bucket counts can be configured within the documented supported range of 1 to 1,024.

Creating a histogram does not create an index.

## **11.6 Inspect histogram JSON**

```
SELECT
    SCHEMA_NAME,
    TABLE_NAME,
    COLUMN_NAME,
    JSON_PRETTY(HISTOGRAM) AS histogram

FROM information_schema.COLUMN_STATISTICS

WHERE SCHEMA_NAME = DATABASE()
  AND TABLE_NAME = 'orders';
```

Illustrative singleton representation:

```
{
  "histogram-type": "singleton",
  "null-values": 0,
  "sampling-rate": 1,
  "number-of-buckets-specified": 16,
  "data-type": "int",
  "buckets": [
    [1, 0.70],
    [2, 0.90],
    [3, 0.98],
    [4, 1.00]
  ]
}
```

This uses numeric status codes for clarity. Actual string-valued histograms can use encoded representations and additional metadata.

## **11.7 Decode cumulative frequencies**

A common mistake is treating every bucket's cumulative probability as its individual frequency.

For status code 3:

```
Current cumulative frequency = 0.98
Previous cumulative frequency = 0.90
```

Individual frequency:

\\[ 0.98-0.90=0.08 \\]

Estimated cardinality:

\\[ 50M\times0.08=4M \\]

## **11.8 Equi-height histogram representation**

Illustrative numeric histogram:

```
{
  "histogram-type": "equi-height",
  "null-values": 0,
  "buckets": [
    [0, 100, 0.25, 90],
    [101, 250, 0.50, 130],
    [251, 600, 0.75, 270],
    [601, 1000, 1.00, 350]
  ]
}
```

Each bucket contains:

```
[
    lower_bound,
    upper_bound,
    cumulative_frequency,
    distinct_value_count
]
```

For the second bucket:

\\[ P(\text{bucket})=0.50-0.25=0.25 \\]

At 50 million records:

\\[ 50M\times0.25=12.5M \\]

A simplified average interior frequency using its 130 distinct values would be:

\\[ 12.5M\div130\approx96,154 \\]

Actual estimation includes MySQL's applicable boundary and range logic.

## **11.9 Histograms and index dives**

Consider:

```
WHERE user_id = 1001
```

If a suitable index exists, MySQL can sometimes obtain an estimate by examining relevant index boundaries.

Conceptually:

```
Find lower boundary in B-tree
               |
Find upper boundary in B-tree
               |
Estimate records within the range
```

This can be more informative than relying on an overall average frequency.

MySQL uses index dives or index statistics for applicable equality-range estimation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



A histogram might not change a plan when more relevant index-based estimation is already available.

## **11.10 Traditional EXPLAIN: rows and filtered**

```
EXPLAIN
SELECT *
FROM orders
WHERE status = 'completed'
  AND total_amount > 1000;
```

Illustrative output:

| table  | type | key               | rows       | filtered |
| ------ | ---- | ----------------- | ---------- | -------- |
| orders | ref  | idx_orders_status | 35,000,000 | 5.00     |

`rows` describes the estimated candidate rows examined through the access method.

`filtered` describes the percentage estimated to survive applicable additional filtering.

Estimated records passed onward:

\\[ 35M\times0.05=1.75M \\]

These fields are particularly useful when investigating estimated join fan-out.

## **11.11 Join fan-out from traditional EXPLAIN**

Illustrative output:

| Table       | Estimated rows | filtered |
| ----------- | -------------- | -------- |
| users       | 100,000        | 10%      |
| orders      | 20             | 50%      |
| order_items | 3              | 100%     |

Modeled cumulative output:

```
Users:
100,000 × 10% = 10,000

Orders:
10,000 × 20 × 50% = 100,000

Order items:
100,000 × 3 × 100% = 300,000
```

MySQL's `filtered` information contributes to its estimates of rows passed to later join inputs.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



Use `EXPLAIN ANALYZE` to compare the actual iterator results.

## **11.12 MySQL optimizer trace**

For deeper inspection:

```
SET optimizer_trace = 'enabled=on';

EXPLAIN
SELECT *
FROM orders
WHERE user_id = 1001
  AND status = 'completed';

SELECT TRACE
FROM information_schema.OPTIMIZER_TRACE;

SET optimizer_trace = 'enabled=off';
```

Inspect applicable trace sections such as:

```
rows_estimation
range_analysis
potential_range_indexes
analyzing_range_alternatives
considered_execution_plans
condition_filtering_pct
```

Exact JSON paths depend on the query and optimizer version.

Optimizer Trace explains candidate decisions. It is not a runtime execution profile.

## **11.13 MySQL multicolumn statistics limitations**

A composite index can provide information about distinct key prefixes.

For example:

```
CREATE INDEX idx_users_country_tier
ON users (country_code, tier);
```

But this is not equivalent to PostgreSQL's general multivariate MCV or dependency statistics.

MySQL 8.4 single-column histograms cannot directly describe every joint frequency between two columns.

Possible solutions include:

- Suitable composite indexes.
- Correct schema constraints.
- Generated columns for an explicitly modeled combined attribute.
- Query rewrites.
- Physical staging or summary tables.

A generated combined attribute changes the schema and must be designed carefully, especially around NULL values, collation, delimiters and data types.

# **12. Statistics sampling**

## **12.1 Why databases sample data**

Collecting statistics from every record in a 150-million-row table can be expensive.

Sampling provides a way to estimate distributions with less collection work.

## **12.2 Sampling a rare value**

Suppose a rare fraud-related transaction classification appears in 0.01% of a table.

Probability:

\\[ p=0.0001 \\]

Under an ideal independent random sampling model with 10,000 sampled records:

Expected occurrences:

\\[ 10,000\times0.0001=1 \\]

The probability that the sample contains no occurrences is:

\\[ P(X=0)=(1-p)^n \\]

\\[ (0.9999)^{10000}\approx36.8\\% \\]

There is a substantial probability that the rare value is completely absent from that sample.

## **12.3 Interactive sampling calculator**

### **Probability of missing a rare value**

True population frequency

**0.010%**

Sample size

**10,000 rows**

100

10K

1M

Expected sampled occurrences

# **1.00**

Probability of missing value

# **36.79%**

Independent random-sampling model. Database sampling can involve pages, index dives, clustered data and other mechanisms that change these probabilities.

## **12.4 Sampling controls by database**

### **SQL Server**

```
UPDATE STATISTICS dbo.orders
    ST_orders_total_amount
WITH SAMPLE 10 PERCENT;
```

Compare:

```
UPDATE STATISTICS dbo.orders
    ST_orders_total_amount
WITH FULLSCAN;
```

### **PostgreSQL**

```
ALTER TABLE orders
ALTER COLUMN total_amount
SET STATISTICS 1000;

ANALYZE orders;
```

The statistics target influences collection effort and statistical detail. It does not specify a literal percentage of rows to sample.

### **MySQL InnoDB**

```
SHOW VARIABLES LIKE
    'innodb_stats_persistent_sample_pages';
```

Per-table experiment:

```
ALTER TABLE orders
STATS_PERSISTENT = 1,
STATS_SAMPLE_PAGES = 128;

ANALYZE TABLE orders;
```

This changes InnoDB index-statistics sampling. It is not the same setting as histogram bucket count.

Persistent statistics and their sampling controls are documented separately from histogram statistics.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **12.5 Full statistics collection does not guarantee perfect estimates**

Even if every row participates in statistics collection:

- A histogram still has limited resolution.
- Multiple columns can remain correlated.
- Expressions may have no matching statistics.
- Cross-table join relationships can remain unknown.
- Parameter values may not be available during compilation.
- The optimizer may use approximate mathematical assumptions.

Separate **sampling error** from **model error**.

# **13. Stale statistics and automatic updates**

Statistics describe an observed distribution at collection time.

When data changes, the distribution may no longer match the optimizer's representation.

## **13.1 Stale statistics scenario**

At the beginning of a reporting period:

```
Orders:             10,000,000
Refunded orders:        10,000
Refund selectivity:       0.1%
```

After a major incident:

```
Orders:             10,000,000
Refunded orders:     2,000,000
Refund selectivity:        20%
```

The table cardinality has not changed.

However, its internal distribution has changed dramatically.

Refunded

Other statuses

0%30%60%90%120%Statistics collectedCurrent data

Old estimate:

\\[ 10M\times0.001=10,000 \\]

Actual result:

\\[ 10M\times0.20=2,000,000 \\]

Underestimation:

\\[ 2M\div10,000=200\times \\]

This can cause inappropriate index access, Nested Loop joins and insufficient execution memory.

## **13.2 SQL Server automatic statistics settings**

```
SELECT
    name,
    is_auto_create_stats_on,
    is_auto_update_stats_on,
    is_auto_update_stats_async_on
FROM sys.databases
WHERE database_id = DB_ID();
```

Important options:

| Setting                      | Behavior                                                 |
| ---------------------------- | -------------------------------------------------------- |
| AUTO_CREATE_STATISTICS       | Permits applicable automatic statistics creation         |
| AUTO_UPDATE_STATISTICS       | Permits automatic refresh of applicable stale statistics |
| AUTO_UPDATE_STATISTICS_ASYNC | Allows eligible refreshes to occur asynchronously        |

With asynchronous refresh, a query may compile using existing statistics while updated information is collected separately.

That avoids some compilation delays but may allow an execution to use stale information.

## **13.3 SQL Server automatic update thresholds**

For large permanent tables, a historical threshold model was approximately:

\\[ T=500+0.20N \\]

Modern SQL Server configurations at appropriate compatibility levels use a decreasing relative threshold for large tables, commonly expressed for the applicable range as:

\\[ T=\min(500+0.20N,\sqrt{1000N}) \\]

For 50 million records:

Historical model:

\\[ 500+0.20(50M)=10,000,500 \\]

Modern dynamic model:

\\[ \sqrt{1000\times50M} \approx223,607 \\]

| Model          | Illustrative modification threshold |
| -------------- | ----------------------------------- |
| Historical     | 10,000,500                          |
| Modern dynamic | 223,607                             |

This is an important improvement for large tables.

Exact applicability depends on version, compatibility level, table type and statistics configuration. Crossing a threshold also does not mean every statistics object is immediately refreshed independently of query activity.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **13.4 SQL Server refresh experiment**

```
UPDATE STATISTICS dbo.orders
    ST_orders_status
WITH FULLSCAN;
```

Then capture a freshly compiled plan:

```
SELECT *
FROM dbo.orders
WHERE status = 'refunded'
OPTION (RECOMPILE);
```

Compare the original and refreshed statistics properties, not only the execution time.

`OPTION (RECOMPILE)` introduces compilation behavior as another experimental variable. Use a comparable recompilation strategy in both test variants when isolating statistics effects.

## **13.5 PostgreSQL automatic ANALYZE threshold**

PostgreSQL uses an applicable threshold based on:

\\[ T=T\_{\text{base}}+ f\_{\text{scale}}N \\]

Common default settings:

```
SHOW autovacuum_analyze_threshold;
SHOW autovacuum_analyze_scale_factor;
```

Assuming:

```
Threshold = 50
Scale factor = 0.1
```

For 50 million records:

\\[ 50+0.1(50M)=5,000,050 \\]

A large table can experience a meaningful distribution shift before this modification threshold is reached.

PostgreSQL documents this relationship and allows applicable per-table overrides.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **13.6 Interactive statistics-refresh threshold comparison**

### **Illustrative statistics refresh thresholds**

Table cardinality

**50M rows**

PostgreSQL ANALYZE scale factor

**10%**

SQL Server historical model

**10,000,500**

SQL Server dynamic model

**223,607**

PostgreSQL configured model

**5,000,050**

Compares simplified applicable thresholds, not equivalent scheduling mechanisms. The engines differ in modification accounting, refresh eligibility and timing.

## **13.7 PostgreSQL identify tables needing statistics investigation**

```
SELECT
    schemaname,
    relname,

    n_live_tup,
    n_dead_tup,
    n_mod_since_analyze,

    last_analyze,
    last_autoanalyze,

    analyze_count,
    autoanalyze_count,

    ROUND(
        100.0 * n_mod_since_analyze
        / NULLIF(n_live_tup, 0),
        2
    ) AS modified_pct

FROM pg_stat_user_tables

ORDER BY n_mod_since_analyze DESC;
```

These are monitoring estimates and counters.

A large modification count is a reason to investigate, not automatic proof of poor query estimates.

## **13.8 PostgreSQL targeted automatic ANALYZE tuning**

For a frequently changing orders table:

```
ALTER TABLE orders SET (
    autovacuum_analyze_scale_factor = 0.01,
    autovacuum_analyze_threshold = 1000
);
```

For 50 million records:

\\[ 1000+0.01(50M)=501,000 \\]

This makes the illustrative trigger more responsive than the default model.

However, frequent statistics collection has a resource cost.

Choose settings based on actual data-change patterns and observed plan instability.

## **13.9 MySQL persistent statistics refresh**

```
SHOW VARIABLES LIKE
    'innodb_stats_auto_recalc';

SHOW VARIABLES LIKE
    'innodb_stats_persistent';
```

Persistent InnoDB statistics support automatic recalculation after applicable significant table changes. The recalculation may occur asynchronously.

Manual refresh:

```
ANALYZE TABLE orders;
```

This updates applicable table/index statistics.

## **13.10 MySQL histogram freshness**

An important distinction in MySQL is that index statistics and histogram maintenance are not necessarily identical.

Inspect histogram timestamps:

```
SELECT
    TABLE_NAME,
    COLUMN_NAME,

    JSON_UNQUOTE(
        JSON_EXTRACT(HISTOGRAM, '$."last-updated"')
    ) AS last_updated,

    JSON_EXTRACT(
        HISTOGRAM, '$."sampling-rate"'
    ) AS sampling_rate

FROM information_schema.COLUMN_STATISTICS

WHERE SCHEMA_NAME = DATABASE();
```

Refresh:

```
ANALYZE TABLE orders
UPDATE HISTOGRAM ON status
WITH 16 BUCKETS;
```

MySQL 8.4 also supports enabling automatic histogram updates:

```
ANALYZE TABLE orders
UPDATE HISTOGRAM ON status
WITH 16 BUCKETS
AUTO UPDATE;
```

Automatic persistent-statistics recalculation can then also refresh applicable auto-update histograms.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone+1



## **13.11 Statistics age is not the same as statistics quality**

A two-year-old statistics object on an unchanged reference table may still be accurate.

A five-minute-old object on a rapidly changing transaction table may already be misleading.

The correct investigation combines:

```
Statistics collection time
        +
Modification evidence
        +
Actual distribution change
        +
Estimated versus actual cardinality
        =
Evidence-based diagnosis
```

# **14. Ascending-key problem**

The ascending-key problem frequently occurs in transaction and event-processing systems.

## **14.1 Why it happens**

Consider an orders table where `created_at` continually increases.

Statistics collected on November 30, 2026, might contain a highest timestamp near the end of November.

New records are continuously inserted in December.

Query:

```
SELECT *
FROM orders
WHERE created_at >= '2026-12-01';
```

Suppose 2.5 million December orders exist.

If the statistics poorly describe values beyond November, the estimated output may be far too small.

## **14.2 Illustrative bad plan**

```
Nested Loop
  Estimated Rows: 500
  Actual Rows: 2500000

  -> Index access: orders
       Estimated Rows: 500
       Actual Rows: 2500000

  -> Index access: users
       Actual Executions: 2500000
```

The outer date predicate is the original estimation problem.

The repeated inner accesses are the downstream consequence.

## **14.3 SQL Server ascending-key diagnostics**

```
SELECT TOP (1)
    h.range_high_key

FROM sys.stats s

CROSS APPLY sys.dm_db_stats_histogram(
    s.object_id,
    s.stats_id
) h

WHERE s.object_id = OBJECT_ID(N'dbo.orders')
  AND s.name = N'ST_orders_created_at'

ORDER BY h.step_number DESC;
```

Compare the statistical boundary with:

```
SELECT MAX(created_at)
FROM dbo.orders;
```

A difference between the two is not inherently a problem. The optimizer can account for some out-of-range values.

Modern SQL Server CE models have improvements for ascending data compared with older models.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **14.4 PostgreSQL investigation**

```
SELECT
    attname,
    histogram_bounds,
    most_common_vals
FROM pg_stats
WHERE schemaname = 'public'
  AND tablename = 'orders'
  AND attname = 'created_at';
```

Compare against:

```
SELECT
    MIN(created_at),
    MAX(created_at)
FROM orders;
```

A histogram may have been sampled, and some extreme values may be represented elsewhere, so treat its boundaries as statistical evidence rather than exact table bounds.

## **14.5 MySQL investigation**

Inspect the applicable histogram JSON and persistent index-statistics timestamps.

If `created_at` is indexed, range estimation through the index may provide information beyond an older histogram.

Therefore, do not assume the same ascending-key failure appears identically across all three engines.

## **14.6 Candidate corrections**

| Correction                                    | Purpose                                               |
| --------------------------------------------- | ----------------------------------------------------- |
| Refresh relevant statistics after large loads | Represent new data distribution                       |
| More responsive per-table maintenance         | Reduce repeated freshness gaps                        |
| Appropriate time-based partitioning           | Improve access and applicable maintenance granularity |
| Sargable date predicates                      | Improve access and available estimation paths         |
| Targeted filtered statistics in SQL Server    | Describe an important temporal subset                 |
| Appropriate composite indexes                 | Improve access to recent, filtered transactions       |

Avoid daily indiscriminate full-table statistics scans on enormous transaction tables without understanding the operational cost.

# **15. Column correlation and predicate dependencies**

This is one of the most important causes of severe cardinality-estimation errors.

## **15.1 Why single-column distributions are insufficient**

Consider a one-million-user table.

Two different datasets have identical marginal statistics:

```
SG users:       100,000
Premium users:  100,000
```

But their joint distributions differ.

**Dataset A — independent**

SG AND premium = 10,000.

**Dataset B — dependent**

SG AND premium = 100,000.

The individual-column histograms could look identical.

Yet the joint predicate returns ten times as many records in Dataset B.

A statistical model must capture the relationship between columns to distinguish these scenarios accurately.

## **15.2 Conditional probability**

Instead of assuming independence:

\\[ P(A\cap B)=P(A)P(B\mid A) \\]

Suppose:

```
P(country_code = SG) = 10%
P(tier = premium | country_code = SG) = 80%
```

Then:

\\[ P(SG\cap premium)=0.10\times0.80=0.08 \\]

For five million users:

\\[ 5M\times0.08=400,000 \\]

If global premium frequency is 10%, the independence estimate is:

\\[ 5M\times0.10\times0.10=50,000 \\]

Eightfold underestimation.

## **15.3 Common production correlations**

| Columns                          | Why they may be related                        |
| -------------------------------- | ---------------------------------------------- |
| country_code, currency           | Local currency usage                           |
| country_code, tier               | Different commercial offerings by region       |
| status, shipped_at               | Shipment timestamp depends on lifecycle status |
| product_id, category_id          | Product belongs to a category                  |
| order_date, fiscal_period        | Calendar-derived relationship                  |
| branch_id, region_id             | Organizational hierarchy                       |
| payment_type, transaction_status | Different failure patterns                     |
| risk_score, approval_status      | Business decision rules                        |

In enterprise systems, these relationships are common rather than exceptional.

## **15.4 Measure correlation using a contingency table**

Portable SQL:

```
SELECT
    country_code,
    tier,
    COUNT(*) AS records
FROM users
GROUP BY
    country_code,
    tier
ORDER BY
    country_code,
    tier;
```

A more targeted calculation:

```
SELECT
    COUNT(*) AS total_users,

    SUM(CASE
        WHEN country_code = 'SG'
        THEN 1 ELSE 0
    END) AS sg_users,

    SUM(CASE
        WHEN tier = 'premium'
        THEN 1 ELSE 0
    END) AS premium_users,

    SUM(CASE
        WHEN country_code = 'SG'
         AND tier = 'premium'
        THEN 1 ELSE 0
    END) AS joint_users

FROM users;
```

For extremely large SQL Server tables, use BIGINT expressions and `COUNT_BIG` where appropriate to prevent aggregate overflow.

From these values calculate:

\\[ P(A)=N_A/N \\]

\\[ P(B)=N_B/N \\]

\\[ P(A\cap B)=N\_{AB}/N \\]

A useful diagnostic relationship is lift:

\\[ \text{Lift}= \frac{P(A\cap B)}{P(A)P(B)} \\]

Interpretation:

| Lift            | Meaning                                                    |
| --------------- | ---------------------------------------------------------- |
| 1               | Observed overlap matches independence                      |
| Greater than 1  | More overlap than independence predicts                    |
| Between 0 and 1 | Less overlap than independence predicts                    |
| 0               | No observed overlap, assuming nonzero marginal frequencies |

Lift is a useful investigative metric, not necessarily an internal database optimizer statistic.

## **15.5 Cross-engine correction strategies**

| Strategy                      | SQL Server                 | PostgreSQL                   | MySQL                        |
| ----------------------------- | -------------------------- | ---------------------------- | ---------------------------- |
| Individual column histograms  | Yes                        | Yes                          | Yes                          |
| Composite distinct statistics | Density vector             | Extended ndistinct           | Index-prefix statistics      |
| Multivariate MCV              | No direct equivalent       | Yes                          | No direct equivalent         |
| Dependency statistics         | Different CE mechanisms    | Yes                          | No direct equivalent         |
| Filtered statistics           | Yes                        | No direct general equivalent | No direct general equivalent |
| Composite indexes             | Yes                        | Yes                          | Yes                          |
| Expression statistics         | Computed-column approaches | CREATE STATISTICS            | Generated-column approaches  |
| Explicit temporary staging    | Yes                        | Yes                          | Yes                          |

Each engine offers different ways to improve the information available to its optimizer.

Do not automatically translate PostgreSQL `CREATE STATISTICS` into an identically behaving SQL Server or MySQL object.

# **16. Join cardinality estimation**

Until now, we have mostly estimated the output of individual filters.

Joins introduce another level of complexity.

## **16.1 Fundamental equijoin formula**

For an inner equality join:

```
SELECT *
FROM R
JOIN S
    ON R.k = S.k;
```

The exact output cardinality, ignoring NULL keys that do not match under ordinary equality, is:

\\[ |R\bowtie S| =\sum_v f_R(v)f_S(v) \\]

Where:

- \\(f_R(v)\\) is the number of rows in R with key value v.
- \\(f_S(v)\\) is the number of rows in S with key value v.

This formula is foundational.

It explains why a many-to-many join can create enormous intermediate results.

## **16.2 Worked example**

| Key   | R frequency | S frequency | Joined rows |
| ----- | ----------- | ----------- | ----------- |
| A     | 3           | 4           | 12          |
| B     | 2           | 1           | 2           |
| C     | 1           | 0           | 0           |
| D     | 0           | 3           | 0           |
| Total | 6           | 8           | 14          |

A join is not merely a comparison between unique key values.

It produces combinations according to the multiplicity of each matching value.

## **16.3 Simplified NDV-based join estimation**

Under assumptions such as uniformity and suitable key-set containment:

\\[ |\widehat{R\bowtie S}| \approx \frac{|R||S|} {\max(NDV_R,NDV_S)} \\]

Assume:

```
R: 1,000,000 rows
S:   500,000 rows

NDV(R.k): 100,000
NDV(S.k): 100,000
```

Estimate:

\\[ \frac{1,000,000\times500,000}{100,000} =5,000,000 \\]

This model is useful for learning, but actual engines use additional frequency information, constraints and estimation rules.

## **16.4 Primary-key/foreign-key join**

```
SELECT *
FROM orders o
JOIN users u
    ON u.user_id = o.user_id;
```

Assume:

- `users.user_id` is unique.
- Every order has a non-null, valid referencing user ID.
- Neither input has additional filters.

Then the exact logical join cardinality equals the orders cardinality:

\\[ |orders\bowtie users|=50M \\]

The join cannot produce multiple user matches for one order because the user key is unique.

Constraints can provide powerful information beyond histograms.

However, not every engine exploits every constraint identically in its optimizer.

## **16.5 Filtered foreign-key join**

Now add:

```
WHERE u.country_code = 'SG'
```

Suppose 10% of users are in Singapore.

A simplified uniform-order-distribution estimate would be:

\\[ 50M\times0.10=5M \\]

But Singapore users could account for 40% of total orders.

Actual output:

\\[ 50M\times0.40=20M \\]

Underestimation:

\\[ 20M\div5M=4\times \\]

Accurate user-table statistics alone cannot fully describe the relationship between user geography and order frequency in another table.

This is cross-table correlation.

## **16.6 Hot-key join estimation**

Suppose:

```
R: 1,000,000 rows
S: 1,000,000 rows
Both NDVs: 10,000
```

Uniform estimate:

\\[ \frac{1M\times1M}{10,000}=100M \\]

But each input contains 100,000 records for the same hot key.

That key alone contributes:

\\[ 100,000\times100,000=10,000,000,000 \\]

Ten billion joined records, before considering other keys.

This is why average frequency can be an extremely poor substitute for actual key-specific multiplicity.

## **16.7 Interactive join fan-out simulator**

### **Uniform estimate versus a shared hot join key**

Rows in relation R

**1,000,000**

Rows in relation S

**1,000,000**

Shared distinct keys

**10,000**

Hot-key fraction in R

**10%**

Hot-key fraction in S

**10%**

Uniform NDV estimate

## **100,000,000**

Hot-key combinations alone

## **10,000,000,000**

Modeled total join output

## **10,081,008,101**

Actual-model / uniform ratio

# **100.81×**

Assumes the designated hot key matches across both relations and the remaining values are uniformly distributed across the remaining shared keys. Fractional expected row counts are rounded for display.

The simulator demonstrates why join estimation requires knowledge of matching frequency distributions, not merely total records and NDV.

## **16.8 Join containment and value-set overlap**

Imagine the following filtered inputs:

```
R keys: 1, 2, 3, 4, 5
S keys: 6, 7, 8, 9, 10
```

Each relation has five rows and five distinct values.

The simplified NDV formula gives:

\\[ 5\times5\div5=5 \\]

Actual output:

\\[ 0 \\]

The assumption of overlapping domains is completely wrong.

Compare against:

```
R keys: 1, 2, 3, 4, 5
S keys: 1, 2, 3, 4, 5
```

The same individual cardinalities and NDVs now produce five matches.

This is why histogram range information, constraints and containment assumptions are important.

## **16.9 Outer, semi and anti-join cardinalities**

| Join type       | Cardinality behavior                                              |
| --------------- | ----------------------------------------------------------------- |
| Inner join      | All matching pairs                                                |
| Left outer join | Matching pairs plus one preserved row for each unmatched left row |
| Semi join       | At most one result per qualifying outer row                       |
| Anti join       | Outer rows without a qualifying match                             |
| Cross join      | Product of both input cardinalities                               |

For a left outer join:

\\[ N\_{\text{left join}} =N\_{\text{inner join}}+N\_{\text{unmatched left}} \\]

A left join cannot return fewer rows than its preserved left input before any subsequent filtering.

A semi join does not multiply outer rows by inner-match frequency.

These logical bounds are useful sanity checks when analyzing estimated plans.

# **17. GROUP BY and DISTINCT estimation**

Cardinality estimation does not stop at joins.

The optimizer must also predict the number of distinct groups produced.

## **17.1 Low-cardinality grouping**

```
SELECT
    status,
    COUNT(*)
FROM orders
GROUP BY status;
```

If the complete input contains four non-null statuses, the final result contains four groups.

This is very different from:

```
SELECT
    order_id,
    COUNT(*)
FROM orders
GROUP BY order_id;
```

If `order_id` is unique, there are 50 million groups.

| Grouping key | Input records | Possible groups |
| ------------ | ------------- | --------------- |
| status       | 50M           | 4               |
| country_code | 50M           | 200             |
| user_id      | 50M           | 5M              |
| order_id     | 50M           | 50M             |

Group cardinality affects aggregate workspace, expected result size and subsequent processing costs.

## **17.2 Distinct values after filtering**

Suppose:

```
Table rows: 10,000,000
Distinct user IDs: 1,000,000
Average orders per user: 10
```

A filter retains 10% of records.

Does that mean only 10% of distinct users remain?

Not necessarily.

Assuming every user has exactly ten records, independently retained with probability 0.1, the probability that at least one of a user's records survives is:

\\[ 1-(1-0.1)^{10} \\]

\\[ 1-0.9^{10}\approx0.6513 \\]

Expected surviving distinct users:

\\[ 1M\times0.6513\approx651,322 \\]

A naive estimate of 100,000 groups would be much too small.

## **17.3 Interactive distinct-value survival model**

### **How filters affect surviving distinct groups**

Original distinct keys

**1,000,000**

Records per key

**10**

Record survival probability

**10%**

Estimated surviving records

# **1,000,000**

Expected distinct surviving keys

# **651,322**

Fraction of original distinct keys surviving

**65.1%**

Assumes equal frequency per key and independent row-level filtering. Real predicates may eliminate entire groups or preferentially retain particular keys.

## **17.4 Multicolumn grouping**

```
GROUP BY country_code, tier
```

A naive estimate might multiply individual NDVs.

But if one tier exists only in certain countries, that product overstates the number of possible groups.

Conversely, filtering can change the joint distribution in ways that global composite statistics may not capture precisely.

## **17.5 Group cardinality and hash workspace**

Suppose:

```
Estimated groups:     10,000
Actual groups:     1,000,000
Modeled hash state:      128 bytes per group
```

Estimated payload:

\\[ 10,000\times128=1,280,000\text{ bytes} \\]

Approximately 1.22 MiB.

Actual payload:

\\[ 1,000,000\times128=128,000,000\text{ bytes} \\]

Approximately 122.07 MiB.

A 100-fold group-cardinality error can create substantial workspace pressure.

Actual memory allocation depends on hash-table overhead, transition-state types and engine behavior.

In SQL Server, the estimate can influence execution memory grants.

In PostgreSQL, incorrect group estimates can influence aggregate strategy and expected batching, while actual memory limits remain governed by the applicable workspace settings.

# **18. Q-error — measure cardinality estimation accuracy**

Q-error is a widely used metric for evaluating cardinality estimation.

## **18.1 Formula**

For positive estimated and actual cardinalities:

\\[ Q(E,A)=\max\left( \frac{E}{A}, \frac{A}{E} \right) \\]

Where:

- E = estimated cardinality.
- A = actual cardinality.

Properties:

| Q-error | Interpretation     |
| ------- | ------------------ |
| 1       | Exact estimate     |
| 2       | Twofold error      |
| 10      | Tenfold error      |
| 100     | Hundredfold error  |
| 1,000   | Thousandfold error |

Unlike percentage error, Q-error treats reciprocal overestimation and underestimation symmetrically.

## **18.2 Worked examples**

| Estimated | Actual    | Direction     | Q-error |
| --------- | --------- | ------------- | ------- |
| 100       | 100       | Exact         | 1       |
| 100       | 200       | Underestimate | 2       |
| 200       | 100       | Overestimate  | 2       |
| 300       | 150,000   | Underestimate | 500     |
| 1,000,000 | 10,000    | Overestimate  | 100     |
| 500       | 2,500,000 | Underestimate | 5,000   |

Q-error does not indicate direction by itself.

Retain the signed relationship separately:

\\[ \text{Actual-to-estimated ratio}=A/E \\]

A ratio greater than one means underestimation.

A ratio less than one means overestimation.

## **18.3 Zero-cardinality cases**

Consider:

```
Estimate: 100
Actual: 0
```

The unmodified ratio-based formula is undefined.

For diagnostic dashboards, one possible explicitly stated convention is:

\\[ Q_1= \max\left( \frac{\max(E,1)}{\max(A,1)}, \frac{\max(A,1)}{\max(E,1)} \right) \\]

Under this convention:

```
Estimate 100, actual 0 → Q-error 100
Estimate 0, actual 0   → Q-error 1
```

However, a node with zero executions must not be confused with a node that executed and produced zero records.

## **18.4 Interactive Q-error calculator**

### **Cardinality estimation accuracy calculator**

Estimated rows

Actual rows

Estimated

**300**

Actual

**150,000**

Q-error

# **500×**

Direction

## **Underestimation**

Uses the floor-at-one convention for zero values. Compare estimated and actual cardinality over the same execution scope.

## **18.5 Q-error alone does not measure performance impact**

Compare two operators:

| Operator                  | Estimated | Actual | Q-error |
| ------------------------- | --------- | ------ | ------- |
| Small dimension lookup    | 1         | 100    | 100     |
| Expensive fact-table join | 1M        | 50M    | 50      |

The first operator has the larger Q-error.

The second may have much greater performance impact because tens of millions of unexpected records flow into later operations.

Combine Q-error with:

- Absolute row-count error.
- Operator execution frequency.
- Rows read.
- Row width.
- Downstream cost.
- Memory and temporary-storage activity.

There is no universal Q-error threshold above which every plan is unacceptable.

## **18.6 Compare equivalent execution scopes**

This is a critical lesson when reading actual plans.

PostgreSQL example:

```
Index Scan
  (cost=... rows=4)
  (actual rows=5 loops=150000)
```

Estimated rows per invocation: 4.

Actual average rows per invocation: 5.

Correct per-invocation Q-error:

\\[ 5/4=1.25 \\]

Incorrect comparison:

\\[ 750,000/4=187,500 \\]

The second calculation compares a cumulative actual count against a per-invocation estimate.

The operator may still contribute substantial total work, but its local output estimate is not wrong by 187,500 times.

MySQL iterator `rows` and `loops` also require careful scope normalization.

SQL Server actual-plan properties may expose cumulative output rows, per-execution estimates and execution counts separately.

Always identify which representation you are comparing.

# **19. Cardinality error propagation**

This is where the individual mathematical concepts become important for complex execution plans.

## **19.1 How one early error affects downstream operations**

Return to our e-commerce workload.

Assume:

```
Estimated eligible users:    300
Actual eligible users:   150,000
```

The initial underestimate is:

\\[ 150,000/300=500 \\]

Suppose the optimizer correctly estimates that each eligible user has four qualifying orders on average.

Estimated orders:

\\[ 300\times4=1,200 \\]

Actual orders:

\\[ 150,000\times4=600,000 \\]

The downstream estimate is still wrong by 500× even though the average join fan-out assumption is correct.

## **19.2 Full propagation example**

### **An early estimate error flows through the execution tree**

This model illustrates two separate estimation failures:

1. The users filter introduces a 500× error.
2. The reviews join introduces an additional fourfold fan-out error.

The estimated 36,000 review-joined records become 72 million actual records.

## **19.3 Inherited error versus local error**

Define a simplified single-input transformation:

\\[ E\_{\text{out}}=E\_{\text{in}}\widehat f \\]

\\[ A\_{\text{out}}=A\_{\text{in}}f \\]

Then:

\\[ \frac{A\_{\text{out}}}{E\_{\text{out}}} = \frac{A\_{\text{in}}}{E\_{\text{in}}} \times \frac{f}{\widehat f} \\]

Where \\(f\\) is the actual transformation factor and \\(\widehat f\\) is its estimated equivalent.

This helps separate inherited errors from new selectivity or fan-out errors.

For joins, other inputs and their estimation errors can also influence the local transformation factor.

## **19.4 Worked investigation**

| Stage            | Estimated fan-out | Actual fan-out | Local ratio        |
| ---------------- | ----------------- | -------------- | ------------------ |
| Users filter     | —                 | —              | 500× initial error |
| Orders join      | 4                 | 4              | 1×                 |
| Order items join | 3                 | 3              | 1×                 |
| Reviews join     | 10                | 40             | 4×                 |

Overall joined-row underestimation:

\\[ 500\times1\times1\times4=2000 \\]

This is more informative than merely saying that the final join has a 2,000× error.

You know where to investigate.

## **19.5 Cardinality error cancellation**

Not all errors grow in the same direction.

Suppose:

```
Initial underestimate: 100×
Later fan-out overestimate: 100×
```

The final cardinality could appear accurate:

\\[ 100\times0.01=1 \\]

However, the intermediate estimates remain incorrect and can still cause poor physical choices.

A query whose root estimate is accurate is not necessarily well estimated internally.

## **19.6 Interactive error propagation calculator**

### **Cardinality error propagation**

Initial actual/estimated ratio

**500×**

Orders local fan-out ratio

**1.0×**

Items local fan-out ratio

**1.0×**

Reviews local fan-out ratio

**4.0×**

Users

**500×**

Orders join

**500×**

Items join

**500×**

Reviews join

**2,000×**

Logarithmic error-magnitude bars. Values greater than one indicate underestimation; values below one indicate overestimation. This is a simplified multiplicative pipeline.

The professional diagnostic technique is to identify the first meaningful cardinality divergence and then find any additional local errors.

Do not simply tune the final operator with the largest estimated cost.

# **20. Cost models and optimizer search space**

A cardinality estimate is an input to the cost model.

The cost model then influences physical plan selection.

## **20.1 Join ordering**

For a query involving three relations:

```
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
JOIN order_items oi
    ON oi.order_id = o.order_id
```

Possible logical join trees include:

**Join users first**

```
    JOIN
   /    \
 JOIN   items
/   \
users orders
```

Useful when users predicates are restrictive.

**Join orders and items first**

```
    JOIN
   /    \
 users  JOIN
       /    \
    orders items
```

Potentially useful when order predicates or access paths dominate.

The optimizer can compare many alternatives, subject to legal transformations and search limits.

For six relations, there are:

\\[ 6!=720 \\]

possible linear orderings before accounting for alternative tree shapes, physical join algorithms and access methods.

For ten relations:

\\[ 10!=3,628,800 \\]

This is why optimizers cannot always enumerate every conceivable physical plan.

## **20.2 Left-deep, right-deep and bushy trees**

Different tree shapes allow different combinations of intermediate work.

Outer joins and other semantic dependencies can restrict valid reorderings.

## **20.3 SQL Server optimizer internals**

SQL Server uses a sophisticated transformation-based, cost-based optimizer with bounded search.

Conceptually:

```
Logical expression
       |
Transformation rules
       |
Equivalent alternatives
       |
Physical implementations
       |
Estimated costs
       |
Selected plan
```

Inspect actual plan XML for applicable properties:

```
<StmtSimple
    StatementOptmLevel="FULL"
    StatementOptmEarlyAbortReason="TimeOut"
    StatementSubTreeCost="42.18"
    ... >
```

Important distinctions:

| Property                          | Meaning                                           |
| --------------------------------- | ------------------------------------------------- |
| StatementOptmLevel                | Optimization level, such as trivial or full       |
| StatementOptmEarlyAbortReason     | Applicable reason optimization search ended early |
| StatementSubTreeCost              | Estimated optimizer cost                          |
| CardinalityEstimationModelVersion | Applicable estimation model                       |

An optimization timeout is not a statement-execution timeout.

It means the optimizer stopped exploring alternatives under its applicable search budget and selected a plan.

That selected plan can still be excellent.

## **20.4 PostgreSQL optimizer search**

PostgreSQL considers access paths and join combinations using its planner mechanisms.

For sufficiently large join problems, it can use the Genetic Query Optimizer (GEQO).

Inspect:

```
SHOW join_collapse_limit;
SHOW from_collapse_limit;
SHOW geqo;
SHOW geqo_threshold;
```

These settings can affect how join relations are flattened, reordered and searched.

For experimentation:

```
BEGIN;

SET LOCAL join_collapse_limit = 1;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT COUNT(*)
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
JOIN order_items oi
    ON oi.order_id = o.order_id;

ROLLBACK;
```

This can restrict explicit join-order flattening in applicable queries.

It does not force every physical join algorithm or guarantee the best plan.

## **20.5 MySQL optimizer search and trace**

Inspect:

```
SHOW VARIABLES LIKE 'optimizer_search_depth';
SHOW VARIABLES LIKE 'optimizer_prune_level';
```

For an applicable join query:

```
SET optimizer_trace = 'enabled=on';

EXPLAIN
SELECT COUNT(*)
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
JOIN order_items oi
    ON oi.order_id = o.order_id
WHERE u.country_code = 'SG';

SELECT TRACE
FROM information_schema.OPTIMIZER_TRACE;

SET optimizer_trace = 'enabled=off';
```

Trace information can show why particular candidate access paths and join orders were considered or rejected.

Available trace sections depend on the optimizer configuration and query.

## **20.6 Cost is not measured execution time**

| Engine     | Cost information                         |
| ---------- | ---------------------------------------- |
| SQL Server | Estimated operator and subtree costs     |
| PostgreSQL | Startup and total costs in planner units |
| MySQL      | Estimated iterator or plan cost          |

These costs are not directly comparable between engines.

A PostgreSQL plan with total cost 100,000 is not necessarily slower than a SQL Server plan with cost 50.

Even within one engine, cost is an estimated comparison mechanism rather than measured wall-clock duration.

# **21. How bad estimates affect physical operators**

Cardinality errors have consequences throughout the execution engine.

## **21.1 Nested Loop versus Hash Join crossover**

Suppose:

```
Average inner lookup: 0.025 ms
Hash build + probe strategy: 3,000 ms
```

Simplified Nested Loop cost:

\\[ C\_{NL}=N\_{\text{outer}}\times0.025 \\]

Crossover:

\\[ N\_{\text{outer}}=3000/0.025=120,000 \\]

If the optimizer estimates 300 outer records, Nested Loop appears inexpensive.

Modeled lookup cost:

\\[ 300\times0.025=7.5\text{ ms} \\]

If the actual cardinality is 500,000:

\\[ 500,000\times0.025=12,500\text{ ms} \\]

The alternative strategy may now be cheaper.

## **21.2 Interactive join-selection cost model**

### **How the wrong estimate changes join choice**

Estimated outer records

**300**

Actual outer records

**500,000**

Inner lookup cost

**0.025 ms**

Modeled Hash Join cost

**3,000 ms**

|                   | Nested Loop | Hash Join |
| ----------------- | ----------- | --------- |
| Estimated cost    | 7.5 ms      | 3,000 ms  |
| Actual-model cost | 12,500 ms   | 3,000 ms  |

Choice using estimate

## **Nested Loop**

Choice using actual cardinality

## **Hash Join**

Teaching model that holds the competing Hash Join cost constant. Actual costs depend on both inputs, ordering, cache behavior, memory, spills and output cardinality.

## **21.3 Index Seek versus Scan crossover**

An Index Seek can be expensive if it returns millions of records and requires repeated base-row lookups.

Suppose:

```
Modeled lookup cost: 0.015 ms per row
Broad scan cost:     4,000 ms
```

Crossover:

\\[ 4000/0.015\approx266,667 \\]

If the optimizer expects 5,000 records but receives 2 million, a lookup-heavy plan may be much more expensive than predicted.

This crossover is not a universal percentage of table size. It depends on access locality, covering indexes, row width, storage and caching.

## **21.4 Sort memory and cardinality**

Suppose:

```
Estimated Sort input:       36,000 rows
Actual Sort input:      72,000,000 rows
Modeled retained width:         96 bytes
```

Estimated payload:

\\[ 36,000\times96=3.456\text{ MB} \\]

Actual payload:

\\[ 72M\times96=6.912\text{ GB} \\]

Estimated Sort payload

**3.456 MB**

Actual modeled payload

**6.912 GB**

2,000× payload discrepancy before additional sorting and storage overhead.

In SQL Server, this can contribute to insufficient memory grants and spills.

In PostgreSQL and MySQL, incorrect estimates can encourage a physical strategy that performs poorly under the applicable workspace limits.

## **21.5 Overestimation can also be expensive**

Suppose:

```
Estimated Hash Join build: 10M rows
Actual build:             100K rows
```

Q-error:

\\[ 10M/100K=100 \\]

Potential consequences:

- Excessive SQL Server memory grants.
- Unnecessary parallel plans.
- Avoidance of an efficient Nested Loop.
- Expensive scan-based access chosen instead of a targeted lookup.
- Larger estimated intermediate workloads.
- Poor concurrent memory availability.

The objective is not simply to increase estimates.

The objective is to improve estimate accuracy where it affects useful plan decisions.

## **21.6 Relationship to Lessons 03–07**

| Earlier lesson          | Impact of cardinality errors                              |
| ----------------------- | --------------------------------------------------------- |
| Physical access         | Wrong scan/seek/lookup strategy                           |
| Join algorithms         | Wrong join order or join implementation                   |
| Sorting and aggregation | Wrong group estimates and workspace decisions             |
| Intermediate results    | Unnecessary or oversized materialization                  |
| Parallelism             | Inappropriate degree, exchange strategy and worker demand |

This is why cardinality estimation sits at the center of database performance engineering.

# **22. Parameter sensitivity**

Statistics can be accurate, yet a cached or generic plan can still be unsuitable for a particular value.

## **22.1 Same SQL, radically different values**

```
SELECT *
FROM orders
WHERE user_id = :user_id;
```

Assume:

| User                 | Matching orders |
| -------------------- | --------------- |
| Ordinary user        | 10              |
| Large corporate user | 10,000          |
| Exceptional user     | 2,000,000       |

0550K1.1M1.6M2.2MOrdinaryCorporateExceptional

There may be no single physical plan that performs optimally for every value.

## **22.2 SQL Server parameter sniffing**

A stored procedure:

```
CREATE OR ALTER PROCEDURE dbo.GetUserOrders
    @user_id BIGINT
AS
BEGIN
    SELECT *
    FROM dbo.orders
    WHERE user_id = @user_id;
END;
```

When the statement is compiled, SQL Server may use information about the applicable parameter value.

That can generate an excellent specialized plan.

A later execution may reuse the plan for a different user whose cardinality is drastically different.

Actual plan XML may expose compiled and runtime parameter values.

Illustrative scenario:

```
Compiled parameter: 1001
Runtime parameter:  999999

Estimated rows:    10
Actual rows:        2,000,000
```

Do not assume the statistics are stale.

The plan may have been compiled for a completely different distribution slice.

## **22.3 SQL Server diagnostic alternatives**

For a controlled experiment:

```
SELECT *
FROM dbo.orders
WHERE user_id = @user_id
OPTION (RECOMPILE);
```

Or:

```
SELECT *
FROM dbo.orders
WHERE user_id = @user_id
OPTION (OPTIMIZE FOR UNKNOWN);
```

| Strategy                              | Trade-off                                                             |
| ------------------------------------- | --------------------------------------------------------------------- |
| Cached parameter-sensitive plan       | Efficient reuse but may be unsuitable for other values                |
| RECOMPILE                             | Value-specific optimization with compilation overhead                 |
| OPTIMIZE FOR UNKNOWN                  | More generalized estimates, potentially unsuitable for extreme values |
| OPTIMIZE FOR a chosen value           | Predictable specialization, dependent on workload representativeness  |
| Parameter Sensitive Plan optimization | Multiple eligible query variants                                      |

SQL Server 2022 and later versions provide eligible Parameter Sensitive Plan optimization with appropriate compatibility settings.

It can use a dispatcher and different plan variants for different cardinality ranges.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **22.4 PostgreSQL custom versus generic plans**

PostgreSQL prepared statements can use custom or generic plans.

```
PREPARE get_user_orders(BIGINT) AS
SELECT *
FROM orders
WHERE user_id = $1;
```

Compare:

```
BEGIN;

SET LOCAL plan_cache_mode = force_custom_plan;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
EXECUTE get_user_orders(1001);

ROLLBACK;
```

With:

```
BEGIN;

SET LOCAL plan_cache_mode = force_generic_plan;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
EXECUTE get_user_orders(1001);

ROLLBACK;
```

Repeat for an unusually frequent user ID.

A custom plan can use the supplied value during planning.

A generic plan is designed for reuse without specializing its estimates to that particular execution value.

The default automatic behavior considers the trade-off between repeated planning cost and generic-plan execution cost.

Cleanup:

```
DEALLOCATE get_user_orders;
```

## **22.5 MySQL prepared statements**

MySQL prepared statements have different preparation, optimization and reprepare behavior.

Do not assume they reuse a SQL Server-style parameter-sniffed physical plan.

Investigate actual behavior using:

```
EXPLAIN ANALYZE
SELECT *
FROM orders
WHERE user_id = 1001;
```

Compare against a known hot user:

```
EXPLAIN ANALYZE
SELECT *
FROM orders
WHERE user_id = 999999;
```

Use the same indexes and session configuration.

Inspect index estimates, histogram applicability and actual row counts.

## **22.6 Different root causes, similar execution-plan symptoms**

| Root cause                          | Diagnostic evidence                                               |
| ----------------------------------- | ----------------------------------------------------------------- |
| Stale statistics                    | Distribution changed since collection                             |
| Insufficient statistical resolution | Important values compressed into broad summaries                  |
| Correlation error                   | Individual estimates accurate but combination estimate inaccurate |
| Parameter sensitivity               | Compiled/generic context differs from actual parameter            |
| Expression estimation               | Statistics do not describe the predicate expression               |
| Join estimation error               | Matching key frequencies or overlap misrepresented                |

All six can produce a Nested Loop with unexpectedly large actual row counts.

Correctly identifying the cause is essential.

# **23. Complete cross-engine before-and-after investigations**

We will now apply the preceding concepts to complete diagnostic examples.

All before-and-after timings and execution-plan numbers below are constructed teaching scenarios. They demonstrate the investigation method, not guaranteed optimizer results.

## **23.1 SQL Server case study — stale statistics causing a bad join**

### **Step 1: Target query**

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
SET STATISTICS XML ON;

SELECT
    o.order_id,
    o.total_amount,
    u.email
FROM dbo.orders o
JOIN dbo.users u
    ON u.user_id = o.user_id
WHERE o.status = 'refunded'
OPTION (RECOMPILE);

SET STATISTICS XML OFF;
SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

Assume the refunded population has increased from 10,000 to 2 million records.

### **Step 2: Before optimization**

```
Nested Loops (Inner Join)
  Estimated Rows: 10000
  Actual Rows: 2000000

  +-- Index Seek: orders
  |     Seek Predicate: status = 'refunded'
  |
  |     Estimated Rows: 10000
  |     Actual Rows: 2000000
  |
  +-- Clustered Index Seek: users
        Estimated Rows per Execution: 1
        Actual Rows per Execution: 1
        Actual Executions: 2000000
```

The users lookup is locally estimated correctly.

It produces one row for each valid user key.

The main problem is that it executes two million times instead of the anticipated ten thousand.

### **Step 3: Calculate the error**

\\[ Q=2,000,000/10,000=200 \\]

The first significant error appears at the orders filter.

### **Step 4: Inspect the relevant statistics**

```
DBCC SHOW_STATISTICS (
    'dbo.orders',
    'ST_orders_status'
)
WITH HISTOGRAM;
```

Illustrative stored frequency:

```
refunded: 10,000 rows
```

Current observed frequency:

```
SELECT COUNT_BIG(*)
FROM dbo.orders
WHERE status = 'refunded';
```

```
2,000,000 rows
```

This establishes a distribution mismatch.

### **Step 5: Refresh relevant statistics**

```
UPDATE STATISTICS dbo.orders
    ST_orders_status
WITH FULLSCAN;
```

Repeat the original query with the same recompilation behavior.

### **Step 6: Potential improved plan**

```
Hash Match (Inner Join)
  Estimated Rows: 1980000
  Actual Rows: 2000000

  +-- Scan: users
  |
  +-- Orders access
        Predicate: status = 'refunded'

        Estimated Rows: 1980000
        Actual Rows: 2000000
```

Q-error:

\\[ 2,000,000/1,980,000\approx1.01 \\]

The optimizer can now evaluate the join using a realistic workload size.

### **Step 7: Compare**

| Metric                      | Before      | After                        |
| --------------------------- | ----------- | ---------------------------- |
| Estimated qualifying orders | 10,000      | 1,980,000                    |
| Actual qualifying orders    | 2M          | 2M                           |
| Q-error                     | 200×        | 1.01×                        |
| Join algorithm              | Nested Loop | Hash Join                    |
| Repeated user seeks         | 2M          | Not used in this alternative |
| Illustrative CPU time       | 18 s        | 4.2 s                        |
| Illustrative elapsed time   | 26 s        | 5.5 s                        |

The optimization addresses the incorrect information that caused the join choice.

It does not merely force Hash Join.

## **23.2 PostgreSQL case study — correlated predicates**

### **Step 1: Target query**

```
EXPLAIN (ANALYZE, BUFFERS, VERBOSE)
SELECT
    u.user_id,
    SUM(o.total_amount) AS total_revenue
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.country_code = 'SG'
  AND u.tier = 'premium'
GROUP BY u.user_id;
```

Assume:

```
Users: 5,000,000

SG users:       250,000
Premium users:  150,000

SG premium users:
150,000
```

Single-column selectivities:

\\[ P(SG)=0.05 \\]

\\[ P(premium)=0.03 \\]

Independence estimate:

\\[ 5M\times0.05\times0.03=7,500 \\]

Actual joint cardinality:

\\[ 150,000 \\]

Q-error:

\\[ 150,000/7,500=20 \\]

### **Step 2: Before optimization**

```
GroupAggregate
  (actual rows=150000 loops=1)

  -> Nested Loop
       (cost=... rows=75000)
       (actual rows=1500000 loops=1)

       -> Index Scan on users
            (cost=... rows=7500)
            (actual rows=150000 loops=1)

            Filter:
              ((country_code = 'SG')
               AND (tier = 'premium'))

       -> Index Scan on orders
            (cost=... rows=10)
            (actual rows=10 loops=150000)
```

The orders access estimate of ten records per user is accurate.

The excessive total work originates from the underestimated users relation.

### **Step 3: Inspect statistics**

```
SELECT
    attname,
    n_distinct,
    most_common_vals,
    most_common_freqs
FROM pg_stats
WHERE schemaname = 'public'
  AND tablename = 'users'
  AND attname IN ('country_code', 'tier');
```

Both individual-column distributions may be accurate.

Running `ANALYZE users` again may not fix the combined estimate because the underlying problem is model information, not freshness.

### **Step 4: Create multivariate statistics**

```
CREATE STATISTICS ST_users_country_tier_mcv
    (mcv, dependencies)
ON country_code, tier
FROM users;

ANALYZE users;
```

### **Step 5: Capture the new plan**

```
HashAggregate
  (cost=... rows=148000)
  (actual rows=150000 loops=1)

  -> Hash Join
       (cost=... rows=1480000)
       (actual rows=1500000 loops=1)

       Hash Cond: (o.user_id = u.user_id)

       -> Seq Scan on orders

       -> Hash
            -> Bitmap Heap Scan on users

                 (cost=... rows=148000)
                 (actual rows=150000 loops=1)
```

This is one possible alternative. PostgreSQL may retain Nested Loop if its actual estimated access costs favor it.

### **Step 6: Compare**

| Metric                    | Before  | After   |
| ------------------------- | ------- | ------- |
| Estimated eligible users  | 7,500   | 148,000 |
| Actual eligible users     | 150,000 | 150,000 |
| Q-error                   | 20×     | 1.014×  |
| Estimated join output     | 75,000  | 1.48M   |
| Actual join output        | 1.5M    | 1.5M    |
| Illustrative elapsed time | 12.8 s  | 3.6 s   |

The extended statistics improve the planner's understanding of the predicate relationship.

No additional index was created by `CREATE STATISTICS`.

## **23.3 MySQL case study — missing histogram information**

### **Step 1: Target query**

```
EXPLAIN ANALYZE
SELECT
    o.order_id,
    u.email,
    o.total_amount
FROM orders o
JOIN users u
    ON u.user_id = o.user_id
WHERE o.total_amount > 5000;
```

Assume:

```
Orders table: 50M rows
Actual qualifying high-value orders: 25,000
No index or histogram on total_amount
```

Actual selectivity:

\\[ 25,000/50M=0.0005=0.05\\% \\]

### **Step 2: Before optimization**

Illustrative plan:

```
-> Nested loop inner join
   (cost=... rows=5000000)
   (actual rows=25000 loops=1)

    -> Filter: (o.total_amount > 5000)

       (cost=... rows=5000000)
       (actual rows=25000 loops=1)

        -> Table scan on o
           (actual rows=50000000 loops=1)

    -> Single-row index lookup on u
       using PRIMARY
       (actual rows=1 loops=25000)
```

Estimated high-value orders:

```
5,000,000
```

Actual:

```
25,000
```

Q-error:

\\[ 5M/25,000=200 \\]

The assumed original estimate is illustrative, not a universal MySQL fallback selectivity.

### **Step 3: Create histogram**

```
ANALYZE TABLE orders
UPDATE HISTOGRAM ON total_amount
WITH 256 BUCKETS;
```

### **Step 4: Inspect histogram**

```
SELECT
    JSON_PRETTY(HISTOGRAM)
FROM information_schema.COLUMN_STATISTICS
WHERE SCHEMA_NAME = DATABASE()
  AND TABLE_NAME = 'orders'
  AND COLUMN_NAME = 'total_amount';
```

### **Step 5: Reevaluate**

Suppose the revised estimated qualifying count is 27,000.

\\[ Q=27,000/25,000=1.08 \\]

The optimizer now has better evidence of the true predicate selectivity.

But notice something important: the query may still scan all 50 million orders because the histogram itself provides no physical access path.

### **Step 6: Introduce suitable access separately**

```
CREATE INDEX idx_orders_amount_user
ON orders (total_amount, user_id);
```

Assuming `order_id` is the InnoDB primary key, this secondary index may also cover the required order-side columns.

Potential new plan:

```
-> Nested loop inner join

    -> Covering index range scan on o
       using idx_orders_amount_user
       over (5000 < total_amount)

       (actual rows=25000 loops=1)

    -> Single-row index lookup on u
       using PRIMARY

       (actual rows=1 loops=25000)
```

### **Step 7: Separate information improvement from access improvement**

| Metric                        | Initial | Histogram only | Histogram + index                  |
| ----------------------------- | ------- | -------------- | ---------------------------------- |
| Estimated qualifying orders   | 5M      | 27K            | 26K                                |
| Actual qualifying orders      | 25K     | 25K            | 25K                                |
| Q-error                       | 200×    | 1.08×          | 1.04×                              |
| Base access                   | Scan    | Scan           | Range scan                         |
| Rows examined by order access | 50M     | 50M            | Approximately 25K matching entries |
| Illustrative elapsed time     | 8.5 s   | 8.3 s          | 120 ms                             |

The histogram and index solve different problems.

**Statistics improve plan-selection information. Indexes provide physical access paths.**

In some cases, creating the index alone also supplies sufficiently accurate estimates through index statistics or dives, making the additional histogram unnecessary.

## **23.4 Cross-engine comparison**

**SQL Server — stale information**

Q-error before

**200×**

Q-error after

**1.01×**

Refresh the relevant distribution and permit a new optimization decision.

**PostgreSQL — missing joint distribution**

Q-error before

**20×**

Q-error after

**1.014×**

Collect multivariate statistics rather than repeatedly refreshing single-column summaries.

**MySQL — missing predicate information**

Q-error before

**200×**

Q-error after histogram

**1.08×**

Improve selectivity estimation, then evaluate whether a new access path is also required.

# **24. Complete six-table anchor-query investigation**

Now we return to the central SQL statement used throughout our database-performance handbook.

## **24.1 Original query — PostgreSQL syntax**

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

GROUP BY
    c.category_id,
    c.name

HAVING AVG(r.rating) > 4.0

ORDER BY total_revenue DESC

LIMIT 5;
```

For SQL Server, use `TOP (5)`, `DATEADD` and the appropriate BIT comparison. For MySQL, use `INTERVAL 90 DAY`.

For repeatable benchmarking, replace the relative time expression with a fixed cutoff shared by every test.

## **24.2 Estimated versus actual row flow**

We will use the earlier anchor-query scenario of 150,000 qualifying users, 600,000 qualifying orders and 1.8 million order items.

| Stage                   | Estimated | Actual     | Q-error |
| ----------------------- | --------- | ---------- | ------- |
| Eligible users          | 300       | 150,000    | 500×    |
| Eligible joined orders  | 1,200     | 600,000    | 500×    |
| Qualifying order items  | 3,600     | 1,800,000  | 500×    |
| Join with reviews       | 36,000    | 72,000,000 | 2,000×  |
| Category groups         | 500       | 3,500      | 7×      |
| Groups surviving HAVING | 150       | 1,240      | 8.27×   |
| Top 5                   | 5         | 5          | 1×      |

### **Cardinality mismatch throughout the anchor query**

**Users**

Estimated

300

Actual

150,000

**Orders**

Estimated

1,200

Actual

600,000

**Order items**

Estimated

3,600

Actual

1,800,000

**Reviews join**

Estimated

36,000

Actual

72,000,000

**Categories**

Estimated

500

Actual

3,500

**HAVING**

Estimated

150

Actual

1,240

**Top**

Estimated

5

Actual

5

Logarithmic row-count scale. The final five-row output is correctly estimated, despite enormous intermediate estimation errors.

## **24.3 Before optimization — illustrative PostgreSQL execution plan**

```
Limit
  (cost=... rows=5)
  (actual rows=5 loops=1)

  -> Sort
       Sort Key: total_revenue DESC
       Sort Method: top-N heapsort

       -> GroupAggregate
            (cost=... rows=150)
            (actual rows=1240 loops=1)

            Filter: (avg(r.rating) > 4.0)

            Rows Removed by Filter: 2260

            -> Sort
                 (cost=... rows=36000)
                 (actual rows=72000000 loops=1)

                 Sort Method: external merge
                 Disk: 6200000kB

                 -> Nested Loop
                      (cost=... rows=36000)
                      (actual rows=72000000 loops=1)

                      -> Qualifying sales subtree
                           (cost=... rows=3600)
                           (actual rows=1800000 loops=1)

                      -> Index Scan on reviews
                           (cost=... rows=10)
                           (actual rows=40 loops=1800000)
```

Within the qualifying-sales subtree:

```
Users filter
  Estimated rows: 300
  Actual rows:   150000

Orders lookup
  Estimated rows per invocation: 4
  Actual average rows per invocation: 4
  Actual loops: 150000
```

## **24.4 Diagnose the first error**

The users filter contains:

```
u.tier IN ('premium', 'enterprise')
AND u.country_code IN ('SG', 'MY')
```

Potential causes:

- Strong correlation between geography and customer tier.
- Missing multicolumn statistics.
- Low statistics resolution.
- Stale user distributions.
- Parameterized execution context.

The assumed initial estimate of 300 does not by itself establish which cause applies.

Inspect the actual user distribution:

```
SELECT
    country_code,
    tier,
    COUNT(*) AS user_count
FROM users
WHERE country_code IN ('SG', 'MY')
   OR tier IN ('premium', 'enterprise')
GROUP BY
    country_code,
    tier
ORDER BY user_count DESC;
```

This targeted investigation supplies joint-distribution evidence.

## **24.5 Diagnose the orders predicate**

```
o.status = 'completed'
AND o.created_at >= :cutoff
```

Possible dependencies:

```
Recent orders → more pending orders
Older orders  → more completed orders
Cancelled/refunded distributions vary over time
```

An independence assumption can overestimate or underestimate the combination.

Investigate conditional status distribution by time period.

PostgreSQL:

```
SELECT
    DATE_TRUNC('month', created_at) AS order_month,
    status,
    COUNT(*) AS order_count
FROM orders
GROUP BY
    DATE_TRUNC('month', created_at),
    status
ORDER BY
    order_month,
    status;
```

SQL Server:

```
SELECT
    DATEFROMPARTS(
        YEAR(created_at),
        MONTH(created_at),
        1
    ) AS order_month,
    status,
    COUNT_BIG(*) AS order_count
FROM dbo.orders
GROUP BY
    DATEFROMPARTS(
        YEAR(created_at),
        MONTH(created_at),
        1
    ),
    status;
```

MySQL:

```
SELECT
    DATE_FORMAT(created_at, '%Y-%m-01') AS order_month,
    status,
    COUNT(*) AS order_count
FROM orders
GROUP BY
    DATE_FORMAT(created_at, '%Y-%m-01'),
    status;
```

These are diagnostic aggregation queries. Their date expressions do not imply that applying the same expressions to indexed columns in filtering predicates is optimal.

## **24.6 Diagnose the reviews join**

The local review-access estimate:

```
Estimated reviews per product: 10
Actual average matching reviews: 40
```

Local error:

\\[ 40/10=4 \\]

This can be related to:

- Skew in review frequency.
- Popular products having more purchases and more reviews.
- Cross-table correlation.
- Selected products not representing the global product distribution.

Inspect:

```
SELECT
    product_id,
    COUNT(*) AS review_count
FROM reviews
GROUP BY product_id
ORDER BY review_count DESC
LIMIT 20;
```

Use `TOP (20)` with corresponding syntax in SQL Server.

But a global distribution of review counts may still fail to describe the actual sold-product population.

## **24.7 Exact fan-out investigation**

PostgreSQL example:

```
WITH item_counts AS (
    SELECT
        oi.product_id,
        COUNT(*) AS item_count
    FROM order_items oi
    JOIN orders o
        ON o.order_id = oi.order_id
    JOIN users u
        ON u.user_id = o.user_id
    JOIN products p
        ON p.product_id = oi.product_id
    WHERE o.status = 'completed'
      AND o.created_at >= NOW() - INTERVAL '90 days'
      AND u.tier IN ('premium', 'enterprise')
      AND u.country_code IN ('SG', 'MY')
      AND p.is_published = TRUE
    GROUP BY oi.product_id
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

    CAST(i.item_count AS NUMERIC)
        * r.review_count
        AS join_pairs

FROM item_counts i
JOIN review_counts r
    ON r.product_id = i.product_id

ORDER BY join_pairs DESC
LIMIT 20;
```

This reveals the products responsible for the greatest join amplification.

It does not need to enumerate every individual item-review pair to calculate their counts.

## **24.8 Apply engine-specific statistics improvements**

### **SQL Server**

```
CREATE STATISTICS ST_users_country_tier
ON dbo.users (country_code, tier)
WITH FULLSCAN;

CREATE STATISTICS ST_orders_status_created
ON dbo.orders (status, created_at)
WITH FULLSCAN;

CREATE STATISTICS ST_completed_order_dates
ON dbo.orders (created_at)
WHERE status = 'completed'
WITH FULLSCAN;
```

These objects provide different statistical information.

Do not expect the two-column density vector alone to fully solve the country/tier relationship.

### **PostgreSQL**

```
CREATE STATISTICS ST_users_country_tier
    (mcv, dependencies, ndistinct)
ON country_code, tier
FROM users;

ALTER TABLE reviews
ALTER COLUMN product_id
SET STATISTICS 1000;

ANALYZE users;
ANALYZE reviews;
```

For the orders relation, investigate statistics that match the important temporal predicates. A high-cardinality timestamp may limit the usefulness of a raw timestamp/status MCV list.

Do not assume that extended statistics can directly solve the review-frequency relationship across tables.

### **MySQL**

```
ANALYZE TABLE users
UPDATE HISTOGRAM ON country_code, tier
WITH 128 BUCKETS;

ANALYZE TABLE orders
UPDATE HISTOGRAM ON status, created_at
WITH 128 BUCKETS;
```

The above creates separate single-column histograms, not joint multicolumn MCV statistics.

A suitable composite index can provide additional prefix information and access paths:

```
CREATE INDEX idx_users_country_tier
ON users (country_code, tier, user_id);
```

Evaluate existing indexes before creating another one.

## **24.9 Improved estimates are not enough to fix excessive relational work**

Even if the reviews-join estimate becomes perfectly accurate:

```
Estimated join rows: 72M
Actual join rows:    72M
Q-error:             1
```

The database still processes 72 million records.

Better estimates can improve join choice, memory allocation and parallelism, but cannot remove logically requested matching pairs.

As established in previous lessons, the original query also multiplies revenue by the number of reviews associated with each sold product.

That is a potential business-definition problem, not merely a performance problem.

## **24.10 Result-preserving factorization**

Preaggregate reviews:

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
    ON u.user_id = o.user_id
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

This retains the original mathematical review weighting, subject to compatible numeric precision, NULL behavior and overflow handling.

Use the same deterministic ordering in the baseline query when comparing results.

Correct the revenue business definition separately, using the independent sales and rating aggregates developed in Lesson 06.

## **24.11 Comparison of optimization stages**

| Strategy                             | Actual expanded join rows | Estimate quality | Illustrative elapsed |
| ------------------------------------ | ------------------------- | ---------------- | -------------------- |
| Original query, poor statistics      | 72M                       | Poor             | 150 s                |
| Original query, improved statistics  | 72M                       | Good             | 48 s                 |
| Factorized query, poor estimates     | 1.8M                      | Poor             | 18 s                 |
| Factorized query, improved estimates | 1.8M                      | Good             | 6 s                  |

0 s40 s80 s120 s160 sOriginalBetter statisticsFactorizedBoth improvements

Modeled combined speedup:

\\[ 150/6=25\times \\]

The strongest result combines two different improvements:

- Better estimates allow the optimizer to select more appropriate operations.
- Better relational design reduces the amount of work those operations must perform.

# **25. Practical laboratories**

These laboratories are designed to help you reproduce cardinality-estimation behavior rather than simply memorize statistical definitions.

There is no knowledge assessment.

Use a disposable database. Statistics operations, table scans, index builds and deliberately inefficient queries can consume substantial resources.

## **25.1 Laboratory environment**

We will create a dedicated one-million-row table that contains:

- Highly skewed categorical values.
- Perfectly dependent columns.
- Uneven value frequencies.
- Unique and nonunique keys.
- A numerical amount distribution.
- A date column for ascending-key experiments.

### **Shared table definition**

```
CREATE TABLE lab_ce (
    id BIGINT NOT NULL PRIMARY KEY,
    country_code CHAR(2) NOT NULL,
    tier VARCHAR(20) NOT NULL,
    status VARCHAR(20) NOT NULL,
    customer_id INT NOT NULL,
    amount DECIMAL(12,2) NOT NULL,
    created_at DATE NOT NULL
);
```

### **PostgreSQL data generator**

```
INSERT INTO lab_ce
SELECT
    n,

    CASE
        WHEN n <= 100000 THEN 'SG'
        ELSE 'MY'
    END,

    CASE
        WHEN n <= 100000 THEN 'premium'
        ELSE 'free'
    END,

    CASE
        WHEN n <= 700000 THEN 'completed'
        WHEN n <= 900000 THEN 'pending'
        WHEN n <= 990000 THEN 'cancelled'
        ELSE 'refunded'
    END,

    CASE
        WHEN n <= 100000 THEN 1
        ELSE 2 + (n % 10000)
    END,

    (n % 10000) / 10.0,

    DATE '2026-01-01' + (n % 300)

FROM generate_series(1, 1000000) AS g(n);

ANALYZE lab_ce;
```

### **SQL Server data generator**

```
;WITH digits AS (
    SELECT n
    FROM (VALUES
        (0),(1),(2),(3),(4),
        (5),(6),(7),(8),(9)
    ) AS d(n)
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
INSERT INTO dbo.lab_ce
SELECT
    n,

    CASE
        WHEN n <= 100000 THEN 'SG'
        ELSE 'MY'
    END,

    CASE
        WHEN n <= 100000 THEN 'premium'
        ELSE 'free'
    END,

    CASE
        WHEN n <= 700000 THEN 'completed'
        WHEN n <= 900000 THEN 'pending'
        WHEN n <= 990000 THEN 'cancelled'
        ELSE 'refunded'
    END,

    CASE
        WHEN n <= 100000 THEN 1
        ELSE 2 + (n % 10000)
    END,

    (n % 10000) / 10.0,

    DATEADD(
        DAY,
        CAST(n % 300 AS INT),
        CAST('2026-01-01' AS DATE)
    )

FROM numbers;

UPDATE STATISTICS dbo.lab_ce;
```

### **MySQL data generator**

```
INSERT INTO lab_ce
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
        WHEN n <= 100000 THEN 'SG'
        ELSE 'MY'
    END,

    CASE
        WHEN n <= 100000 THEN 'premium'
        ELSE 'free'
    END,

    CASE
        WHEN n <= 700000 THEN 'completed'
        WHEN n <= 900000 THEN 'pending'
        WHEN n <= 990000 THEN 'cancelled'
        ELSE 'refunded'
    END,

    CASE
        WHEN n <= 100000 THEN 1
        ELSE 2 + MOD(n, 10000)
    END,

    MOD(n, 10000) / 10.0,

    DATE_ADD(
        '2026-01-01',
        INTERVAL (MOD(n, 300)) DAY
    )

FROM numbers;

ANALYZE TABLE lab_ce;
```

## **25.2 Verify laboratory distribution**

```
SELECT COUNT(*) FROM lab_ce;

SELECT
    country_code,
    tier,
    COUNT(*) AS records
FROM lab_ce
GROUP BY country_code, tier;

SELECT
    status,
    COUNT(*) AS records
FROM lab_ce
GROUP BY status;

SELECT
    COUNT(DISTINCT customer_id)
FROM lab_ce;
```

Expected exact values derived from the generators:

| Attribute                            | Expected value |
| ------------------------------------ | -------------- |
| Total records                        | 1,000,000      |
| SG users                             | 100,000        |
| MY users                             | 900,000        |
| Premium users                        | 100,000        |
| Free users                           | 900,000        |
| SG premium combination               | 100,000        |
| SG free combination                  | 0              |
| Completed                            | 700,000        |
| Pending                              | 200,000        |
| Cancelled                            | 90,000         |
| Refunded                             | 10,000         |
| Hot customer ID 1                    | 100,000        |
| Distinct customer IDs                | 10,001         |
| Records per ordinary customer        | 90             |
| Distinct countries/tier combinations | 2              |
| Distinct amounts                     | 10,000         |

This dataset is intentionally correlated and skewed. It is not intended to simulate a realistic random transaction workload.

## **Laboratory 01 — Single-predicate estimation**

**Objective:** Observe the relationship between actual frequency, statistics and estimated rows.

Run:

```
SELECT *
FROM lab_ce
WHERE status = 'completed';
```

Then:

```
SELECT *
FROM lab_ce
WHERE status = 'refunded';
```

Use:

- SQL Server: actual execution plan and `STATISTICS IO/TIME`.
- PostgreSQL: `EXPLAIN (ANALYZE, BUFFERS)`.
- MySQL: `EXPLAIN ANALYZE`.

Record:

| Predicate    | Estimated rows | Actual rows | Q-error |
| ------------ | -------------- | ----------- | ------- |
| Completed    |                | 700,000     |         |
| Refunded     |                | 10,000      |         |
| Premium      |                | 100,000     |         |
| Customer 1   |                | 100,000     |         |
| Customer 100 |                | 90          |         |

Expected learning outcome: predicate frequency varies dramatically even within the same column.

## **Laboratory 02 — SQL Server histogram interpretation**

Create:

```
CREATE STATISTICS ST_lab_ce_status
ON dbo.lab_ce (status)
WITH FULLSCAN;

CREATE STATISTICS ST_lab_ce_customer
ON dbo.lab_ce (customer_id)
WITH FULLSCAN;
```

Inspect:

```
DBCC SHOW_STATISTICS (
    'dbo.lab_ce',
    'ST_lab_ce_status'
);

DBCC SHOW_STATISTICS (
    'dbo.lab_ce',
    'ST_lab_ce_customer'
);
```

Compare the histogram representation of four status values with more than ten thousand customer IDs.

Look for:

```
Rows
Rows Sampled
Steps
EQ_ROWS
RANGE_ROWS
DISTINCT_RANGE_ROWS
AVG_RANGE_ROWS
All density
```

The hot customer may receive its own boundary frequency, while many ordinary customer IDs are summarized inside ranges.

Expected learning outcome: SQL Server's histogram provides more information than the overall density.

## **Laboratory 03 — SQL Server sampling versus FULLSCAN**

```
UPDATE STATISTICS dbo.lab_ce
    ST_lab_ce_customer
WITH SAMPLE 1 PERCENT;
```

Capture histogram and estimates for:

```
SELECT *
FROM dbo.lab_ce
WHERE customer_id = 1
OPTION (RECOMPILE);
```

Then:

```
UPDATE STATISTICS dbo.lab_ce
    ST_lab_ce_customer
WITH FULLSCAN;
```

Repeat the query and histogram inspection.

| Metric                           | 1% sampling | FULLSCAN |
| -------------------------------- | ----------- | -------- |
| Sampled rows                     |             |          |
| Histogram steps                  |             |          |
| Estimated hot customer rows      |             |          |
| Estimated ordinary customer rows |             |          |
| Actual hot customer rows         | 100,000     | 100,000  |
| Statistics collection duration   |             |          |

The FULLSCAN version may not be materially better for every value. That is a valid experimental outcome.

## **Laboratory 04 — PostgreSQL inspect MCV and NDV**

```
SELECT
    attname,
    null_frac,
    n_distinct,
    most_common_vals,
    most_common_freqs,
    histogram_bounds,
    correlation
FROM pg_stats
WHERE schemaname = 'public'
  AND tablename = 'lab_ce';
```

Calculate the expected ordinary-customer frequency using the non-MCV population.

For this dataset:

```
Hot customer frequency: 10%
Remaining population:   900,000
Ordinary distinct keys: 10,000
```

Expected ordinary frequency:

\\[ 900,000/10,000=90 \\]

Compare the estimate against:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT *
FROM lab_ce
WHERE customer_id = 100;
```

## **Laboratory 05 — PostgreSQL functional dependencies**

Capture the baseline:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT *
FROM lab_ce
WHERE country_code = 'SG'
  AND tier = 'premium';
```

Independence-based expected estimate:

\\[ 1M\times0.1\times0.1=10,000 \\]

Actual:

```
100,000
```

Create dependency statistics:

```
CREATE STATISTICS ST_lab_ce_dependencies
    (dependencies)
ON country_code, tier
FROM lab_ce;

ANALYZE lab_ce;
```

Repeat the plan.

Inspect:

```
SELECT
    statistics_name,
    dependencies
FROM pg_stats_ext
WHERE tablename = 'lab_ce';
```

Also compare:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT *
FROM lab_ce
WHERE country_code = 'SG'
  AND tier = 'free';
```

Actual result: zero.

Observe whether dependency information adequately describes that impossible combination.

## **Laboratory 06 — PostgreSQL multivariate MCV**

Remove the previous experimental object so the effects are easier to isolate:

```
DROP STATISTICS ST_lab_ce_dependencies;
```

Create:

```
CREATE STATISTICS ST_lab_ce_mcv
    (mcv)
ON country_code, tier
FROM lab_ce;

ANALYZE lab_ce;
```

Run both combinations again:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT *
FROM lab_ce
WHERE country_code = 'SG'
  AND tier = 'premium';
```

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT *
FROM lab_ce
WHERE country_code = 'SG'
  AND tier = 'free';
```

Inspect:

```
SELECT
    statistics_name,
    most_common_vals,
    most_common_freqs,
    most_common_base_freqs
FROM pg_stats_ext
WHERE statistics_name = 'st_lab_ce_mcv';
```

Expected relationship:

| Combination | Actual frequency | Independence frequency |
| ----------- | ---------------- | ---------------------- |
| SG/premium  | 10%              | 1%                     |
| MY/free     | 90%              | 81%                    |
| SG/free     | 0%               | 9%                     |
| MY/premium  | 0%               | 9%                     |

The planner may still report a small nonzero estimate for an impossible combination because of estimation safeguards.

## **Laboratory 07 — PostgreSQL multivariate NDV**

Baseline:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT
    country_code,
    tier,
    COUNT(*)
FROM lab_ce
GROUP BY
    country_code,
    tier;
```

Create:

```
CREATE STATISTICS ST_lab_ce_ndv
    (ndistinct)
ON country_code, tier
FROM lab_ce;

ANALYZE lab_ce;
```

Repeat the execution plan.

Expected actual group count: 2.

Compare the estimated groups before and after.

For a more advanced experiment, repeat using a much higher-NDV pair of dependent columns, where the group-estimation difference has greater memory and plan-selection consequences.

## **Laboratory 08 — MySQL histogram creation**

Ensure there is no existing experimental histogram on `status` that would distort the baseline.

```
EXPLAIN
SELECT *
FROM lab_ce
WHERE status = 'refunded';
```

```
EXPLAIN ANALYZE
SELECT *
FROM lab_ce
WHERE status = 'refunded';
```

Create the histogram:

```
ANALYZE TABLE lab_ce
UPDATE HISTOGRAM ON status
WITH 8 BUCKETS;
```

Repeat both plan captures.

Inspect:

```
SELECT
    COLUMN_NAME,
    JSON_PRETTY(HISTOGRAM)
FROM information_schema.COLUMN_STATISTICS
WHERE SCHEMA_NAME = DATABASE()
  AND TABLE_NAME = 'lab_ce';
```

Record:

| Metric                  | Before | After histogram |
| ----------------------- | ------ | --------------- |
| Estimated examined rows |        |                 |
| Filtered percentage     |        |                 |
| Estimated output        |        |                 |
| Actual output           | 10,000 | 10,000          |
| Access path             |        |                 |
| Elapsed time            |        |                 |

The scan may remain unchanged. That does not mean the histogram failed to improve estimation.

## **Laboratory 09 — MySQL singleton versus equi-height**

Create histograms on two very different columns:

```
ANALYZE TABLE lab_ce
UPDATE HISTOGRAM ON status, amount
WITH 32 BUCKETS;
```

Inspect:

```
SELECT
    COLUMN_NAME,

    JSON_UNQUOTE(
        JSON_EXTRACT(
            HISTOGRAM,
            '$."histogram-type"'
        )
    ) AS histogram_type,

    JSON_LENGTH(
        JSON_EXTRACT(HISTOGRAM, '$.buckets')
    ) AS bucket_count

FROM information_schema.COLUMN_STATISTICS

WHERE SCHEMA_NAME = DATABASE()
  AND TABLE_NAME = 'lab_ce';
```

Expected general outcome:

| Column | NDV    | Likely representation |
| ------ | ------ | --------------------- |
| status | 4      | Singleton             |
| amount | 10,000 | Equi-height           |

Compare estimates for equality predicates and numerical ranges.

Then experiment with 16, 128 and 256 buckets on `amount`.

Do not assume more buckets will materially improve every predicate.

## **Laboratory 10 — Composite index versus statistical object**

Baseline:

```
SELECT *
FROM lab_ce
WHERE country_code = 'SG'
  AND tier = 'premium';
```

Create:

```
CREATE INDEX idx_lab_ce_country_tier
ON lab_ce (country_code, tier);
```

Refresh applicable statistics and repeat the actual plan.

Compare:

```
Original access path
New access path
Original estimated rows
New estimated rows
Actual rows
Rows read
CPU and elapsed time
```

On SQL Server, also inspect the index's statistics object.

On PostgreSQL, compare the existing extended statistics and index statistics.

On MySQL, inspect composite prefix cardinality and applicable range estimates.

Expected learning outcome: an index can simultaneously provide a physical access path and additional optimization information, but those benefits should be analyzed separately.

## **Laboratory 11 — Reproduce stale statistics**

This experiment changes the original dataset.

Run it after the previous laboratories, or use an independent copy of `lab_ce`.

Create and collect statistics before the modification.

Then:

```
UPDATE lab_ce
SET status = 'refunded'
WHERE id <= 300000;
```

The refunded population becomes:

```
Previously refunded:  10,000
Newly refunded:      300,000
Total:               310,000
```

Immediately inspect:

```
SELECT *
FROM lab_ce
WHERE status = 'refunded';
```

The engine may automatically refresh its statistics, especially after such a large modification.

To deliberately preserve old statistics for a controlled test, use only a dedicated laboratory relation:

| Engine     | Experimental control                                                                               |
| ---------- | -------------------------------------------------------------------------------------------------- |
| SQL Server | `NORECOMPUTE` on the chosen statistics object                                                      |
| PostgreSQL | Temporarily disable autovacuum for the disposable relation                                         |
| MySQL      | Disable applicable index-statistics automatic recalculation and avoid AUTO UPDATE on the histogram |

Remember that other statistical information or index dives can still influence estimates.

### **Refresh after modification**

SQL Server:

```
UPDATE STATISTICS dbo.lab_ce
WITH FULLSCAN;
```

PostgreSQL:

```
ANALYZE lab_ce;
```

MySQL:

```
ANALYZE TABLE lab_ce;

ANALYZE TABLE lab_ce
UPDATE HISTOGRAM ON status
WITH 16 BUCKETS;
```

Record the changed distribution and plan before and after refresh.

Restore all modified maintenance settings.

Restore the original data if continuing to reuse the table:

```
UPDATE lab_ce
SET status = 'completed'
WHERE id <= 300000;
```

Refresh statistics again.

## **Laboratory 12 — Ascending-key estimation**

Create a suitable date index:

```
CREATE INDEX idx_lab_ce_created_at
ON lab_ce (created_at);
```

Collect statistics and inspect the date distribution.

Then insert records beyond the original maximum date.

The original generator produces dates no later than October 27, 2026.

For a small portable demonstration:

```
INSERT INTO lab_ce (
    id,
    country_code,
    tier,
    status,
    customer_id,
    amount,
    created_at
)
VALUES
    (1000001, 'SG', 'premium',
     'completed', 1, 100.00, '2026-12-01'),

    (1000002, 'SG', 'premium',
     'completed', 1, 200.00, '2026-12-02'),

    (1000003, 'SG', 'premium',
     'pending', 1, 300.00, '2026-12-03');
```

Capture:

```
SELECT *
FROM lab_ce
WHERE created_at >= '2026-12-01';
```

Actual rows: 3.

To demonstrate a more significant estimation problem, extend the experiment with a larger batch of distinct IDs and new dates.

Refresh statistics and repeat.

Compare:

- Maximum known statistical value.
- Actual maximum value.
- Estimated recent rows.
- Actual recent rows.
- Whether an index-range estimate compensates for stale histogram boundaries.

## **Laboratory 13 — Join frequency and fan-out**

Create two small relations:

```
CREATE TABLE lab_join_r (
    id INT PRIMARY KEY,
    join_key INT NOT NULL
);

CREATE TABLE lab_join_s (
    id INT PRIMARY KEY,
    join_key INT NOT NULL
);
```

Populate:

```
INSERT INTO lab_join_r VALUES
    (1, 1),
    (2, 1),
    (3, 1),
    (4, 2),
    (5, 2),
    (6, 3);

INSERT INTO lab_join_s VALUES
    (1, 1),
    (2, 1),
    (3, 1),
    (4, 1),
    (5, 2),
    (6, 4),
    (7, 4),
    (8, 4);
```

Run:

```
SELECT *
FROM lab_join_r r
JOIN lab_join_s s
    ON r.join_key = s.join_key;
```

Expected output:

\\[ 3\times4+2\times1=14 \\]

Calculate the join cardinality without expanding it:

```
WITH r_counts AS (
    SELECT
        join_key,
        COUNT(*) AS n
    FROM lab_join_r
    GROUP BY join_key
),
s_counts AS (
    SELECT
        join_key,
        COUNT(*) AS n
    FROM lab_join_s
    GROUP BY join_key
)
SELECT SUM(r.n * s.n) AS total_join_pairs
FROM r_counts r
JOIN s_counts s
    ON s.join_key = r.join_key;
```

Expected result: 14.

Then scale the frequency of one shared key in a disposable dataset.

Observe how join output grows multiplicatively rather than additively.

## **Laboratory 14 — Parameter-sensitive plans**

Create:

```
CREATE INDEX idx_lab_ce_customer
ON lab_ce (customer_id);
```

### **SQL Server**

```
CREATE OR ALTER PROCEDURE dbo.GetLabCustomer
    @customer_id INT
AS
BEGIN
    SELECT *
    FROM dbo.lab_ce
    WHERE customer_id = @customer_id;
END;
```

Execute:

```
EXEC dbo.GetLabCustomer
    @customer_id = 100;

EXEC dbo.GetLabCustomer
    @customer_id = 1;
```

Inspect plan reuse, compiled/runtime parameter values and estimates.

For a separate compilation baseline:

```
EXEC dbo.GetLabCustomer
    @customer_id = 1
WITH RECOMPILE;
```

Do not clear the complete server plan cache.

### **PostgreSQL**

```
PREPARE lab_customer(INT) AS
SELECT *
FROM lab_ce
WHERE customer_id = $1;
```

Compare:

```
BEGIN;

SET LOCAL plan_cache_mode = force_generic_plan;

EXPLAIN (ANALYZE, BUFFERS)
EXECUTE lab_customer(1);

ROLLBACK;
```

With:

```
BEGIN;

SET LOCAL plan_cache_mode = force_custom_plan;

EXPLAIN (ANALYZE, BUFFERS)
EXECUTE lab_customer(1);

ROLLBACK;
```

Repeat for customer 100.

Cleanup:

```
DEALLOCATE lab_customer;
```

### **MySQL**

```
EXPLAIN ANALYZE
SELECT *
FROM lab_ce
WHERE customer_id = 100;
```

Compare with:

```
EXPLAIN ANALYZE
SELECT *
FROM lab_ce
WHERE customer_id = 1;
```

Inspect how the optimizer estimates different index ranges.

| Parameter | Expected actual rows |
| --------- | -------------------- |
| 100       | 90                   |
| 1         | 100,000              |

These counts assume the original dataset has been restored after modification laboratories.

## **Laboratory 15 — Complete anchor-query estimation investigation**

Use the full six-table database.

Capture actual plans for:

| Variant | Description                                          |
| ------- | ---------------------------------------------------- |
| A       | Original query and existing statistics               |
| B       | Original query and refreshed statistics              |
| C       | Original query and targeted statistical improvements |
| D       | Factorized query and existing access paths           |
| E       | Factorized query and improved statistics             |

For every major operator, record:

```
Operator ID
Physical operator
Logical operation
Estimated rows
Actual rows
Estimated executions
Actual executions
Estimated row width
Q-error
Error direction
Local fan-out
Actual CPU where available
Actual elapsed timing
Memory and temporary activity
```

Determine:

- The earliest material estimation divergence.
- Which downstream errors are inherited.
- Which operators introduce additional local estimation errors.
- Whether improved estimates change the selected plan.
- Whether the query still performs unnecessary logical work.
- Whether the optimized query preserves the intended result.

Use a fixed time cutoff and comparable session settings.

## **Laboratory progress tracker**

### **Lesson 08 practical laboratories**

0 / 15 completed

01 — Single-predicate estimation

02 — SQL Server histogram inspection

03 — SQL Server sampling versus FULLSCAN

04 — PostgreSQL MCV and NDV

05 — PostgreSQL functional dependencies

06 — PostgreSQL multivariate MCV

07 — PostgreSQL multivariate NDV

08 — MySQL histogram creation

09 — MySQL histogram types

10 — Composite indexes and statistics

11 — Stale statistics

12 — Ascending-key problem

13 — Join frequency and fan-out

14 — Parameter-sensitive plans

15 — Six-table cardinality investigation

&#x20;Copy progress checklist

# **26. Production troubleshooting framework**

## **26.1 Universal cardinality-estimation investigation**

**1**

**Capture the actual execution plan**

Collect the representative query, parameter values, runtime counters and environment.

**2**

**Normalize estimated and actual rows**

Ensure that execution counts and per-invocation averages are compared correctly.

**3**

**Locate the earliest meaningful error**

Trace from data-access operators toward joins and aggregation.

**4**

**Identify local versus inherited errors**

Calculate the actual and estimated fan-out at each stage.

**5**

**Inspect statistics and metadata**

Check freshness, sampling, histograms, MCV, NDV and constraints.

**6**

**Investigate data relationships**

Measure column dependencies, key skew and filtered join populations.

**7**

**Investigate compilation context**

Check cached plans, generic plans, parameter values and CE settings.

**8**

**Choose the targeted correction**

Refresh statistics, add relevant statistical information, improve access or rewrite SQL.

**9**

**Capture the alternative actual plan**

Verify whether estimates, operators and resource usage improve.

**10**

**Validate workload behavior**

Compare representative parameters, concurrency, CPU, latency and result correctness.

## **26.2 Cardinality root-cause decision matrix**

| Observation                                       | Likely investigation                        | Candidate correction                             |
| ------------------------------------------------- | ------------------------------------------- | ------------------------------------------------ |
| Incorrect base-table size                         | Outdated table metadata                     | Refresh applicable statistics                    |
| Incorrect equality estimate for hot key           | Missing or compressed frequency information | Improve histogram/MCV resolution                 |
| Individual predicates accurate, AND inaccurate    | Column dependency                           | Extended, filtered or composite statistics       |
| Range estimate inaccurate                         | Histogram interpolation or stale bounds     | Refresh or improve statistical resolution        |
| Latest-date queries underestimated                | Ascending-key behavior                      | Targeted statistics maintenance                  |
| Expression predicate underestimated               | Missing expression information              | Expression statistics or sargable rewrite        |
| Filtered join underestimated                      | Key overlap or cross-table correlation      | Investigate actual joined distributions          |
| GROUP BY output underestimated                    | Incorrect NDV                               | Multicolumn distinct statistics                  |
| All downstream estimates too small                | Inherited early error                       | Fix the first divergent operation                |
| Same query varies by parameter                    | Parameter sensitivity                       | Appropriate compilation or variant strategy      |
| Estimate accurate but runtime poor                | Physical access or execution bottleneck     | Investigate I/O, CPU, spills and waits           |
| Final output accurate but intermediate rows wrong | Error cancellation or output limit          | Inspect complete plan tree                       |
| Very high memory grant                            | Potential overestimation                    | Check grant usage and actual cardinality         |
| Hash/Sort spills                                  | Estimate or workspace mismatch              | Fix input/group estimates and investigate memory |

## **26.3 Statistics maintenance anti-patterns**

| Anti-pattern                                            | Why it is problematic                                                |
| ------------------------------------------------------- | -------------------------------------------------------------------- |
| Refreshing every statistic every hour                   | Excessive maintenance without targeted evidence                      |
| FULLSCAN for all tables                                 | Unnecessary resource consumption                                     |
| Increasing every PostgreSQL statistics target           | Higher collection and planning overhead                              |
| Creating hundreds of MySQL histogram buckets everywhere | Unnecessary collection and metadata costs                            |
| Assuming fresh statistics are perfect                   | Correlation and model errors may remain                              |
| Treating all Q-errors above 10 as equally serious       | Performance impact depends on actual workload                        |
| Forcing Hash Join to hide estimation errors             | Fixes a symptom for one plan shape                                   |
| Changing database compatibility globally for one query  | Can regress unrelated workloads                                      |
| Disabling automatic statistics maintenance              | Can create widespread freshness problems                             |
| Clearing the entire plan cache                          | Disrupts unrelated workloads and compilation behavior                |
| Ignoring parameter values                               | Can misdiagnose plan reuse as stale statistics                       |
| Creating an index merely to obtain statistics           | Unnecessary storage and write overhead when statistics alone suffice |

# **27. Build a cardinality-estimation monitoring worksheet**

When reviewing an actual execution plan, maintain a structured worksheet.

## **27.1 Example operator report**

| Node | Operator     | Estimated | Actual | Q-error | Root cause candidate  |
| ---- | ------------ | --------- | ------ | ------- | --------------------- |
| 1    | Users filter | 300       | 150K   | 500×    | Correlated predicates |
| 2    | Orders join  | 1,200     | 600K   | 500×    | Inherited error       |
| 3    | Items join   | 3,600     | 1.8M   | 500×    | Inherited error       |
| 4    | Reviews join | 36K       | 72M    | 2,000×  | Additional fan-out    |
| 5    | Aggregate    | 500       | 3,500  | 7×      | Group estimate        |
| 6    | HAVING       | 150       | 1,240  | 8.27×   | Aggregate selectivity |
| 7    | Top          | 5         | 5      | 1×      | Output cap            |

## **27.2 Interactive plan cardinality analyzer**

Enter the estimated and actual row counts from any execution plan.

### **Execution-plan cardinality analyzer**

Enter comparable total or per-invocation row counts. Order the nodes from upstream to downstream for a single execution path.

Estimated rows

Actual rows

Underestimated

Q-error: 500×

Estimated rows

Actual rows

Underestimated

Q-error: 500×

Estimated rows

Actual rows

Underestimated

Q-error: 500×

Estimated rows

Actual rows

Underestimated

Q-error: 2,000×

Estimated rows

Actual rows

Underestimated

Q-error: 7×

&#x20;Add operator

Maximum Q-error

# **2,000×**

First node with Q-error ≥ 10

### **Users filter**

&#x20;Copy results as CSVUses the floor-at-one Q-error convention. The first node exceeding the illustrative threshold is a diagnostic starting point, not an automatically identified root cause.

This tool is particularly useful when working with large SQL Server XML plans, PostgreSQL EXPLAIN output or MySQL iterator profiles.

# **28. Advanced production engineering considerations**

## **28.1 Statistics and financial transaction workloads**

In banking and payment systems, common estimation challenges include:

| Workload              | Estimation challenge                                |
| --------------------- | --------------------------------------------------- |
| Payment processing    | Status changes throughout the day                   |
| Financial ledger      | Rapidly ascending transaction timestamps            |
| Corporate accounts    | Extremely skewed transactions per account           |
| Fraud detection       | Rare classifications and correlated risk attributes |
| Reconciliation        | Large filtered joins across settlement periods      |
| Multi-tenancy         | Significant differences in tenant sizes             |
| Regulatory reports    | Broad historical aggregations                       |
| End-of-day processing | Large temporary distribution changes                |

Statistics strategies should reflect actual business events and workload patterns.

For example, a payment-processing system may require special attention to recent pending transactions because those transactions are both time-sensitive and unevenly distributed.

## **28.2 Workload-aware statistics maintenance**

A production maintenance strategy should consider:

| Factor                  | Decision                                |
| ----------------------- | --------------------------------------- |
| Table size              | Collection resource cost                |
| Change rate             | Required refresh responsiveness         |
| Distribution volatility | Likelihood of estimate degradation      |
| Query importance        | Impact of bad plans                     |
| Statistical resolution  | Required target/sample/bucket detail    |
| Workload window         | When maintenance can run safely         |
| Plan stability          | Potential recompilation or plan changes |
| Resource headroom       | Available CPU, I/O and memory           |

Do not use table size alone to decide maintenance frequency.

A small but rapidly changing critical queue table can require more responsive statistics than a large immutable historical table.

## **28.3 Statistics improvement and tail latency**

Consider an illustrative workload where most parameters are ordinary, but a small percentage encounter severe skew and inappropriate plan selection.

| Percentile | Before    | After targeted improvements |
| ---------- | --------- | --------------------------- |
| p50        | 12 ms     | 11 ms                       |
| p75        | 30 ms     | 24 ms                       |
| p95        | 850 ms    | 95 ms                       |
| p99        | 18,000 ms | 450 ms                      |

Before

After

0 ms5K ms10K ms15K ms20K msp50p75p95p99

The median improves only slightly.

The major benefit comes from avoiding exceptional bad plans.

This is one reason database-performance engineering must measure tail latency and representative parameter distributions rather than only average execution time.

# **29. Lesson 08 reference cheat sheet**

## **29.1 Cross-engine statistics comparison**

| Capability                     | SQL Server                    | PostgreSQL 18                  | MySQL 8.4                               |
| ------------------------------ | ----------------------------- | ------------------------------ | --------------------------------------- |
| Statistics inspection          | DBCC SHOW_STATISTICS          | pg_stats                       | COLUMN_STATISTICS, index statistics     |
| Histogram representation       | Maximum 200 steps             | Configurable statistics target | Singleton/equi-height buckets           |
| Individual frequent values     | Boundary equality frequencies | MCV list                       | Singleton or bucket information         |
| Distinct information           | Density vector                | n_distinct                     | Index-prefix cardinality                |
| Composite distinct estimates   | Yes                           | Extended ndistinct             | Composite index prefixes                |
| Multivariate MCV               | No direct equivalent          | Yes                            | No direct equivalent                    |
| Dependency statistics          | Different CE models           | Yes                            | No direct equivalent                    |
| Filtered statistics            | Yes                           | No direct general equivalent   | No direct general equivalent            |
| Expression information         | Applicable computed columns   | Expression statistics          | Applicable generated columns            |
| Manual statistics refresh      | UPDATE STATISTICS             | ANALYZE                        | ANALYZE TABLE                           |
| Sampling control               | SAMPLE/FULLSCAN               | Statistics target              | Index sample pages/histogram mechanisms |
| Actual plan                    | SSMS / XML                    | EXPLAIN ANALYZE                | EXPLAIN ANALYZE                         |
| Optimizer decision diagnostics | Showplan, applicable events   | EXPLAIN, planner settings      | Optimizer Trace                         |

## **29.2 Essential formulas**

| Concept                          | Formula                                  |
| -------------------------------- | ---------------------------------------- |
| Selectivity                      | Qualifying rows / input rows             |
| Estimated rows                   | Input rows × estimated selectivity       |
| Uniform equality selectivity     | 1 / NDV                                  |
| Average frequency                | Non-null population / NDV                |
| Independent AND                  | P(A) × P(B)                              |
| General OR                       | P(A) + P(B) − P(A∩B)                     |
| Conditional AND                  | P(A) × P(B given A)                      |
| Joint-frequency lift             | P(A∩B) / (P(A) × P(B))                   |
| Residual MCV frequency           | Remaining non-null mass / remaining NDV  |
| SQL Server interior step average | RANGE_ROWS / DISTINCT_RANGE_ROWS         |
| MySQL bucket frequency           | Current cumulative − previous cumulative |
| Exact equijoin output            | Sum of matching key-frequency products   |
| Simplified uniform join estimate | Rows R × rows S / maximum NDV            |
| Expected surviving groups        | NDV × (1 − (1 − selectivity)^frequency)  |
| Q-error                          | Maximum of E/A and A/E                   |
| Error propagation                | Inherited ratio × local fan-out ratio    |
| Modeled hash payload             | Group count × retained state width       |
| Modeled Sort payload             | Input records × retained row width       |

## **29.3 Essential diagnostic SQL**

### **SQL Server**

```
DBCC SHOW_STATISTICS (
    'dbo.orders',
    'statistics_name'
);
```

```
SELECT *
FROM sys.dm_db_stats_properties(
    OBJECT_ID(N'dbo.orders'),
    1
);
```

```
SELECT *
FROM sys.dm_db_stats_histogram(
    OBJECT_ID(N'dbo.orders'),
    1
);
```

Replace the statistics ID with the relevant object ID from `sys.stats`.

### **PostgreSQL**

```
SELECT *
FROM pg_stats
WHERE tablename = 'orders';
```

```
SELECT *
FROM pg_stats_ext
WHERE tablename = 'orders';
```

```
SELECT *
FROM pg_stat_user_tables
WHERE relname = 'orders';
```

### **MySQL**

```
SHOW INDEX FROM orders;
```

```
SELECT *
FROM mysql.innodb_index_stats
WHERE database_name = DATABASE()
  AND table_name = 'orders';
```

```
SELECT *
FROM information_schema.COLUMN_STATISTICS
WHERE SCHEMA_NAME = DATABASE()
  AND TABLE_NAME = 'orders';
```

## **29.4 The most important questions to ask**

**Cardinality**

How many rows did the optimizer expect, how many were actually produced, and are those measurements over the same execution scope?

**Selectivity**

Does the optimizer understand the true frequency of the predicate values?

**Statistics**

Is the statistical information fresh, sufficiently detailed and relevant to this predicate?

**Correlation**

Are two predicates being estimated independently despite a meaningful relationship?

**Join fan-out**

Do matching key frequencies and filtered value-set overlap explain the actual number of joined records?

**Compilation**

Was the plan optimized for the current value, another value or a generalized distribution?

**Impact**

Did the estimate actually change the physical plan, memory requirements, repeated work or parallelism?

# **30. Official technical references**

## **SQL Server**

| Documentation                                                                                                                                                                                 | Subject                                 |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------- |
| [Statistics](https://learn.microsoft.com/en-us/sql/relational-databases/statistics/statistics?utm_source=chatgpt.com)                                                                         | Statistics architecture and maintenance |
| [Cardinality estimation](https://learn.microsoft.com/en-us/sql/relational-databases/performance/cardinality-estimation-sql-server?utm_source=chatgpt.com)                                     | Estimation models                       |
| [DBCC SHOW_STATISTICS](https://learn.microsoft.com/en-us/sql/t-sql/database-console-commands/dbcc-show-statistics-transact-sql?utm_source=chatgpt.com)                                        | Header, density vector and histogram    |
| [sys.dm_db_stats_histogram](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-db-stats-histogram-transact-sql?utm_source=chatgpt.com)         | Programmatic histogram inspection       |
| [Update statistics](https://learn.microsoft.com/en-us/sql/relational-databases/statistics/update-statistics?utm_source=chatgpt.com)                                                           | Statistics refresh                      |
| [Cardinality Estimation Feedback](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing-cardinality-estimation-feedback?utm_source=chatgpt.com) | Adaptive estimation assumptions         |
| [Parameter Sensitive Plan optimization](https://learn.microsoft.com/en-us/sql/relational-databases/performance/parameter-sensitive-plan-optimization?utm_source=chatgpt.com)                  | Parameter-dependent plan variants       |

## **PostgreSQL**

| Documentation                                                                                                                       | Subject                               |
| ----------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------- |
| [Statistics Used by the Planner](https://www.postgresql.org/docs/18/planner-stats.html?utm_source=chatgpt.com)                      | Statistical representations           |
| [Row Estimation Examples](https://www.postgresql.org/docs/18/row-estimation-examples.html?utm_source=chatgpt.com)                   | Worked selectivity and join estimates |
| [Multivariate Statistics Examples](https://www.postgresql.org/docs/18/multivariate-statistics-examples.html?utm_source=chatgpt.com) | Dependencies, MCV and NDV             |
| [CREATE STATISTICS](https://www.postgresql.org/docs/18/sql-createstatistics.html?utm_source=chatgpt.com)                            | Extended statistics                   |
| [ANALYZE](https://www.postgresql.org/docs/18/sql-analyze.html?utm_source=chatgpt.com)                                               | Statistics collection                 |
| [Routine Vacuuming](https://www.postgresql.org/docs/18/routine-vacuuming.html?utm_source=chatgpt.com)                               | Automatic ANALYZE maintenance         |
| [Query Planning](https://www.postgresql.org/docs/18/runtime-config-query.html?utm_source=chatgpt.com)                               | Planner and optimizer controls        |

## **MySQL**

| Documentation                                                                                                                       | Subject                              |
| ----------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------ |
| [Optimizer Statistics](https://dev.mysql.com/doc/refman/8.4/en/optimizer-statistics.html?utm_source=chatgpt.com)                    | Histogram representation             |
| [InnoDB Persistent Statistics](https://dev.mysql.com/doc/refman/8.4/en/innodb-persistent-stats.html?utm_source=chatgpt.com)         | Index and table statistics           |
| [ANALYZE TABLE](https://dev.mysql.com/doc/refman/8.4/en/analyze-table.html?utm_source=chatgpt.com)                                  | Statistics and histogram maintenance |
| [Condition Filtering](https://dev.mysql.com/doc/refman/8.4/en/condition-filtering.html?utm_source=chatgpt.com)                      | Filtering and fan-out estimates      |
| [Range Optimization](https://dev.mysql.com/doc/refman/8.4/en/range-optimization.html?utm_source=chatgpt.com)                        | Range access and index dives         |
| [COLUMN_STATISTICS](https://dev.mysql.com/doc/refman/8.4/en/information-schema-column-statistics-table.html?utm_source=chatgpt.com) | Histogram JSON inspection            |
| [Controlling the Optimizer](https://dev.mysql.com/doc/refman/8.4/en/controlling-optimizer.html?utm_source=chatgpt.com)              | Optimizer controls                   |

**Validation scope:** Version-specific statistical mechanisms were researched using official technical documentation. The execution plans, benchmark timings and mathematical simulators are educational constructions. The laboratory dataset counts were derived from the generator logic, but the scripts have not been executed against live SQL Server, PostgreSQL or MySQL instances. Actual optimizer choices, sampling results and performance improvements must be verified in your environment.

# **31. What you must remember from Lesson 08**

Cardinality estimation connects the logical query with its physical execution strategy.

Runtime feedback can influence subsequent optimization in engines and configurations that support applicable feedback mechanisms.

| Fundamental principle                             | Meaning                                                              |
| ------------------------------------------------- | -------------------------------------------------------------------- |
| Statistics are summaries                          | They cannot retain every detail of the underlying data               |
| NDV does not describe skew                        | Equal distinct counts can hide very different frequencies            |
| Histograms have finite resolution                 | FULLSCAN does not guarantee exact estimates                          |
| Column correlation matters                        | Accurate individual estimates may produce inaccurate joint estimates |
| Join multiplicity matters                         | Hot keys can create massive intermediate results                     |
| Cardinality errors propagate                      | Fix the first important divergence                                   |
| Q-error is diagnostic                             | It does not directly measure runtime impact                          |
| Parameter sensitivity is different from staleness | Accurate statistics can still accompany a poor reused plan           |
| Accurate estimates are not sufficient             | The optimizer can accurately predict an inherently expensive query   |
| Correct relational design comes first             | Avoid unnecessary work before tuning its execution                   |

The most important professional skill from this lesson is learning to answer:

**Why did the optimizer believe this execution plan would be inexpensive, and what information was missing or inaccurate when it made that decision?**

Once you can answer that question, you are no longer simply reading execution plans. You are investigating optimizer behavior.

# **Next lesson — Lesson 09**

## **Cost-Based Optimization, Join Ordering, Plan Search & Query Transformations**

Lesson 08 explained how the optimizer predicts the amount of work.

Lesson 09 will investigate how it uses those predictions to discover and select a physical execution plan.

**Cost-based selection**

Compare alternative physical plans.

**Join ordering**

Explore left-deep, right-deep and bushy trees.

**Query transformations**

Predicate pushdown, simplification and decorrelation.

**Optimizer search space**

Understand memoization, pruning and search limits.

## **Lesson 09 roadmap**

| Topic                                | Deep-dive focus                                    |
| ------------------------------------ | -------------------------------------------------- |
| Cost-based optimizer                 | How candidate plans are compared                   |
| Rule-based transformations           | Equivalent logical expressions                     |
| Relational algebra                   | Selection, projection, joins and aggregation       |
| Logical versus physical properties   | Ordering, distribution and uniqueness              |
| Join commutativity and associativity | Legal join reorderings                             |
| Left-deep and bushy trees            | Intermediate-result trade-offs                     |
| Transformation-based optimization    | Memo structures and equivalent alternatives        |
| Dynamic programming                  | Join-subset enumeration                            |
| Search pruning                       | Eliminate expensive alternatives                   |
| Interesting orders                   | Preserve useful ordering                           |
| Access-path costing                  | Seek, scan and lookup comparisons                  |
| Startup versus total cost            | Fast-first-row versus full-result strategies       |
| Row goals                            | TOP, LIMIT, EXISTS and early termination           |
| SQL Server optimizer internals       | Trivial plans, full optimization and search limits |
| PostgreSQL planner internals         | Paths, join relations and GEQO                     |
| MySQL optimizer internals            | Range optimization, join enumeration and tracing   |
| Predicate pushdown                   | Reduce rows before expensive processing            |
| Projection pruning                   | Reduce retained record width                       |
| Join elimination                     | Remove logically unnecessary joins                 |
| Subquery unnesting                   | Transform repeated correlated work                 |
| Aggregate pushdown                   | Reduce intermediate cardinality                    |
| Sargability                          | Enable effective indexed access                    |
| Query hints                          | Controlled diagnostic experiments                  |
| Six-table anchor query               | Complete plan-search investigation                 |
| Practical laboratories               | Compare optimizer alternatives                     |

Start Lesson 09 — Cost-Based Optimization & Optimizer Internals&#x20;
