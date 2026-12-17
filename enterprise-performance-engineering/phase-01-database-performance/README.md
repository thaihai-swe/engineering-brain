# Query Profiler & Database Internals Deep Dive

A 7-phase, 18-lesson deep dive into SQL execution plans, query optimizers, runtime internals, physical design, transactions, observability, and distributed scalability.

- [Overview — SQL Execution Plans & Query Profiling](lesson-020-execution-plan-forensics.md.md)

## Phases

### Phase 01 — Execution Plan Fundamentals
- [01 — Understanding Execution Plans and Query Profilers](phase-01-plan-fundamentals/01-execution-plans-and-profilers.md)
- [02 — How to Read Any Execution Plan Tree](phase-01-plan-fundamentals/02-reading-execution-plan-trees.md)

### Phase 02 — Physical Operator Mastery
- [03 — Physical Access Operators: Scan, Seek, Lookup & Bitmap](phase-02-physical-operators/03-access-operators-scan-seek-lookup.md)
- [04 — Join Algorithms: Nested Loop, Hash Join & Merge Join](phase-02-physical-operators/04-join-algorithms-nested-hash-merge.md)
- [05 — Sort, Aggregate, DISTINCT & Window Function Operators](phase-02-physical-operators/05-sort-aggregate-distinct-window.md)
- [06 — Spool, Materialize, Memoize & Intermediate Results](phase-02-physical-operators/06-spool-materialize-and-memoize.md)
- [07 — Parallelism, Exchange Operators & Execution Engines](phase-02-physical-operators/07-parallelism-and-exchange-operators.md)

### Phase 03 — Query Optimizer & Cardinality Estimation
- [08 — Cardinality Estimation, Statistics & Histograms](phase-03-optimizer-and-cardinality/08-cardinality-estimation-and-stats.md)
- [09 — Cost-Based Optimization, Join Ordering & Plan Search](phase-03-optimizer-and-cardinality/09-cost-based-optimization-and-search.md)
- [10 — Plan Caching, Parameter Sensitivity & Sniffing](phase-03-optimizer-and-cardinality/10-plan-caching-and-parameter-sniffing.md)

### Phase 04 — Runtime Internals & Storage
- [11 — Memory Architecture, Buffer Pool, Grants & TempDB](phase-04-runtime-and-storage/11-memory-buffer-pool-and-tempdb.md)
- [12 — CPU Architecture, SQLOS Scheduling, Waits & Blocking](phase-04-runtime-and-storage/12-cpu-sqlos-waits-and-blocking.md)
- [13 — Storage Engine Internals, Disk I/O, WAL & Recovery](phase-04-runtime-and-storage/13-storage-io-wal-and-recovery.md)

### Phase 05 — Physical Design & Query Rewriting
- [14 — Advanced Index Engineering & Physical Design](phase-05-physical-design-and-rewriting/14-advanced-index-engineering.md)
- [15 — Advanced SQL Query Rewriting & Anti-Patterns](phase-05-physical-design-and-rewriting/15-sql-query-rewriting-anti-patterns.md)

### Phase 06 — Transactions & Concurrency
- [16 — Transaction Processing, Concurrency, Isolation & MVCC](phase-06-transactions-and-concurrency/16-transactions-isolation-and-mvcc.md)

### Phase 07 — Reliability, Observability & Scalability
- [17 — Database Observability, Workload Profiling & Troubleshooting](phase-07-reliability-and-scalability/17-observability-and-troubleshooting.md)
- [18 — Scalability, Partitioning, Sharding & Distributed Queries](phase-07-reliability-and-scalability/18-scalability-partitioning-and-sharding.md)

### Phase 08 — Analytical Query Processing & HTAP
- [19 — Analytical Query Processing, Columnar Storage, OLAP & HTAP Architecture](phase-08-analytical-and-htap/19-analytical-query-processing-columnar-storage-and-htap.md)
