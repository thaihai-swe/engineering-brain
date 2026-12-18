# Query Profiler & Database Internals Deep Dive

A 7-phase, 18-lesson deep dive into SQL execution plans, query optimizers, runtime internals, physical design, transactions, observability, and distributed scalability.

- [Overview — SQL Execution Plans & Query Profiling](lesson-020-execution-plan-forensics.md)

## Phases

### Phase 01 — Execution Plan Fundamentals
- [01 — Understanding Execution Plans and Query Profilers](lesson-001-execution-plan-fundamentals.md)
- [02 — How to Read Any Execution Plan Tree](lesson-002-reading-execution-plan-trees.md)

### Phase 02 — Physical Operator Mastery
- [03 — Physical Access Operators: Scan, Seek, Lookup & Bitmap](lesson-003-access-operators.md)
- [04 — Join Algorithms: Nested Loop, Hash Join & Merge Join](lesson-004-join-algorithms.md)
- [05 — Sort, Aggregate, DISTINCT & Window Function Operators](lesson-005-sort-aggregate-window-operators.md)
- [06 — Spool, Materialize, Memoize & Intermediate Results](lesson-006-spool-materialize-memoize.md)
- [07 — Parallelism, Exchange Operators & Execution Engines](lesson-007-parallelism-and-exchange.md)

### Phase 03 — Query Optimizer & Cardinality Estimation
- [08 — Cardinality Estimation, Statistics & Histograms](lesson-008-cardinality-estimation.md)
- [09 — Cost-Based Optimization, Join Ordering & Plan Search](lesson-009-cost-based-optimization.md)
- [10 — Plan Caching, Parameter Sensitivity & Sniffing](lesson-010-plan-caching-and-adaptive-queries.md)

### Phase 04 — Runtime Internals & Storage
- [11 — Memory Architecture, Buffer Pool, Grants & TempDB](lesson-011-memory-and-buffer-pool.md)
- [12 — CPU Architecture, SQLOS Scheduling, Waits & Blocking](lesson-012-cpu-waits-and-blocking.md)
- [13 — Storage Engine Internals, Disk I/O, WAL & Recovery](lesson-013-storage-wal-and-recovery.md)

### Phase 05 — Physical Design & Query Rewriting
- [14 — Advanced Index Engineering & Physical Design](lesson-014-advanced-index-engineering.md)
- [15 — Advanced SQL Query Rewriting & Anti-Patterns](lesson-015-query-rewriting-anti-patterns.md)

### Phase 06 — Transactions & Concurrency
- [16 — Transaction Processing, Concurrency, Isolation & MVCC](lesson-016-transactions-isolation-mvcc.md)

### Phase 07 — Reliability, Observability & Scalability
- [17 — Database Observability, Workload Profiling & Troubleshooting](lesson-017-database-observability.md)
- [18 — Scalability, Partitioning, Sharding & Distributed Queries](lesson-018-scalability-and-sharding.md)

### Phase 08 — Analytical Query Processing & HTAP
- [19 — Analytical Query Processing, Columnar Storage, OLAP & HTAP Architecture](lesson-019-analytical-and-htap.md)
