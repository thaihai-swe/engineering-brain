---
status: learning
tags: [databases, sql, execution-plan]
updated: 2026-12
---

# SQL Execution Plans

An execution plan is the detailed sequence of steps that the DBMS follows to execute a SQL query, translating declarative SQL into concrete physical operations.

## 1. Definition and Purpose

- **Definition**: An execution plan is a roadmap that the DBMS uses to execute a query, outlining how data is accessed, joined, filtered, sorted, and returned.
- **Purpose**: Provide an optimal execution strategy that minimizes resource usage (CPU, disk I/O, memory) and response time.

## 2. Components of an Execution Plan

- **Access Methods**: Specifies how to access data from tables or indexes:
  - **Table Scan (Seq Scan)**: Reads the entire table sequentially; typically used when no selective index is available or a large portion of rows match.
  - **Index Scan**: Uses an index to locate rows (including **Index-Only Scan** when all requested columns are covered by the index).
  - **Index Seek**: Navigates the B-tree directly to matching keys, often far cheaper than a full scan.
- **Join Algorithms**:
  - **Nested-Loop Join**: Iterates over each row of one table and probes the other; simple and effective for small/indexed inputs, inefficient for large unindexed tables.
  - **Merge Join**: Requires both inputs sorted on the join key; merges them in linear time.
  - **Hash Join**: Builds a hash table on the smaller input and probes with the larger; effective for large unsorted datasets.
- **Sorting and Aggregation**: Operations such as `ORDER BY`, `GROUP BY`, `DISTINCT`, and aggregates (`COUNT`, `SUM`).
- **Filter Conditions**: Applies predicates to prune rows as early as possible.
- **Data Retrieval**: Assembles and returns the final result set.

## 3. Generating an Execution Plan

- **Cost Estimation**: Estimates CPU, disk I/O, and memory cost for candidate plans using table/column statistics.
- **Plan Selection**: The query optimizer compares candidate plans and picks the one with the lowest estimated cost.

## 4. Analyzing an Execution Plan (`EXPLAIN ANALYZE`)

`EXPLAIN ANALYZE` executes the query and reports both estimated and actual execution metrics:

- **Cost**: Estimated startup cost (time to first row) and total cost (time to last row).
- **Rows**: Number of rows the DBMS estimates (and actually scans) at each operator.
- **Width**: Average byte width of all selected columns per row.

### Selectivity Example: Table Scan vs. Index Scan

```sql
EXPLAIN ANALYZE SELECT * FROM ENGINEER WHERE COUNTRY_ID >= 100;
```

![](assets/execution-plan-01.png)

- Uses a **Sequential Scan** (table scan) because `COUNTRY_ID >= 100` matches too many rows; looking up each row via an index would cost more random I/O than scanning the table sequentially.

```sql
EXPLAIN ANALYZE SELECT * FROM ENGINEER WHERE COUNTRY_ID >= 150;
```

![](assets/execution-plan-02.png)

- With a more selective predicate (`COUNTRY_ID >= 150`), the optimizer switches to an index scan, reducing execution time by ~30%.

## 5. Optimization & Monitoring

- **Query Rewriting**: Restructure queries so predicates remain SARGable and avoid unnecessary work.
- **Index Tuning**: Add or refine composite/covering indexes to match workload predicates and sort orders.
- **Database Statistics**: Keep statistics fresh so cardinality estimates remain accurate as data distributions evolve.
- **Ongoing Monitoring**: Continuously inspect slow queries and plan regressions as data volumes change.
