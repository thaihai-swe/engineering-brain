---
status: learning
tags: [databases, query-profiler]
updated: 2026-12
---

# SQL Execution Plans & Query Profiling — Deep Dive

**Database Engineering Handbook | Advanced diagnostics | Cross-engine edition**

Scope: SQL Server/Azure SQL, PostgreSQL, MySQL/InnoDB, MariaDB, Oracle and SQLite, with distributed SQL extensions. Intended for mid-to-senior engineers. The goal is not to memorize operator names; it is to identify the work performed, discover why the work was chosen, distinguish resource consumption from elapsed latency, and establish causal evidence for an improvement.

Examples use PostgreSQL 18, MySQL 8.4, SQL Server 2019+ (newer capabilities explicitly qualified), Oracle 19c and recent SQLite builds as reference points. Exact fields, feature availability, permissions and defaults depend on version, edition, deployment and driver. All plan excerpts and production-sized measurements are constructed teaching examples unless explicitly marked as measured. They are not benchmark claims. SQL examples assume appropriate types, permissions, and existing tables; only the SQLite appendix is executed in this environment.

## Learning map

| Chapter | What you will be able to do | Practical evidence |
|---|---|---|
| 01 | Capture the right plan and understand its lifecycle | Estimated vs actual vs live vs historical |
| 02 | Read any operator tree and quantify work | Annotated row-flow worksheet |
| 03 | Diagnose access methods and predicate efficiency | Seek, scan, residual, lookup |
| 04 | Diagnose joins, aggregates, sorts and materialization | Work amplification and spill evidence |
| 05 | Investigate cardinality and optimizer decisions | Estimate errors, skew, parameters |
| 06 | Interpret CPU, IO, memory and execution time | Resource fingerprint |
| 07 | Diagnose waits, locking and concurrency | Blocking-chain lab |
| 08 | Read SQL Server plans and profiler output | Actual XML, Query Store, DMVs, XE |
| 09 | Read PostgreSQL EXPLAIN ANALYZE | Buffers, loops, workers, activity |
| 10 | Read MySQL and MariaDB profiles | TREE, JSON, Performance Schema |
| 11 | Read Oracle and SQLite profiles | Actual cursor, scanstats |
| 12 | Diagnose parallel and distributed execution | Worker skew and exchanges |
| 13 | Debug regressions in production | Evidence-driven runbook |
| 14 | Work a six-table query end to end | Fan-out, correctness, rewrites |
| 15 | Practice with progressively harder labs | Reproducible scenarios |
| 16 | Use the cross-engine reference and assessment | Cheat sheet, mastery checklist |

---

## 01 — The plan lifecycle and the evidence hierarchy

A SQL statement is a declarative request, not an execution recipe. The engine parses text, resolves names and types, applies legal transformations, explores physical strategies and chooses a plan using estimated work. Execution operators consume and produce rows, allocate memory, acquire locks or visibility information, and access local or remote data. The selected plan is an explanation of strategy; instrumentation is an explanation of observed execution.

```text
SQL text + parameter types/values + session settings
        |
        v
Parser -> binding -> logical expression -> optimization
                                            ^
                                 statistics + indexes + cost model
                                            |
                                            v
                                   chosen physical plan
                                            |
                                            v
              cache / storage / memory / workers / locks / network
                                            |
                                            v
                                measured runtime and results
```

A cached plan may have been compiled using earlier parameter values. Some engines adapt the plan during execution; some choose custom or generic prepared plans. A plan from a separate EXPLAIN may not match the application's executed plan because parameter types, session settings, schema, permissions, statistics, or plan cache state differ. Always identify the actual statement and bind values first, taking care not to expose sensitive data.

| Evidence | Tells you | Does not establish |
|---|---|---|
| Estimated plan | predicted access, join, cardinalities, costs | actual duration, waits or rows |
| Actual plan | runtime rows, starts, some time/resource counters | end-to-end application latency or every wait |
| Live profiler | current activity, progress, resource waits | final elapsed time of unfinished execution |
| Historical statistics | frequency, resource totals, changes by interval | exact per-run distribution unless raw samples retained |
| Server telemetry | system CPU, disk, pressure, competing workloads | causal query attribution without correlation |
| Application tracing | request latency, pooling, fetch, network, retries | exact operator cost without engine evidence |

**Capture safety:** Estimated explain does not execute the statement but may still acquire metadata locks or consume optimization resources. Actual explain executes the statement; SELECT can be expensive or invoke side effects. DML can change data, fire triggers, increment nontransactional sequences, send external effects, lock rows and write logs. A rollback does not neutralize all side effects or load. Use bounded representative data, isolated sessions and approved timeouts; avoid cache flushes, global trace changes and production-wide profiling by default. Redact plans and SQL text before sharing: literals, names and parameters can expose private data.

### Reference schema and query

Continue with the same six tables from the Database Internals handbook:

| Table | Rows in production model | Columns |
|---|---:|---|
| users | 5,000,000 | user_id, email, country_code, tier, created_at, is_active |
| products | 500,000 | product_id, category_id, name, price, stock, is_published |
| orders | 50,000,000 | order_id, user_id, status, total_amount, created_at, shipped_at |
| order_items | 150,000,000 | item_id, order_id, product_id, quantity, unit_price |
| reviews | 20,000,000 | review_id, product_id, user_id, rating, created_at |
| categories | 5,000 | category_id, name, parent_id |

Assume identifiers are primary keys, referenced IDs use compatible types, monetary amounts are exact decimals and timestamps use a documented timezone policy. Averages of 3 items/order and 40 reviews/product do not imply uniform distributions. A popular product may have many more of both.

Original PostgreSQL-form anchor (unchanged):

```sql
SELECT
    c.name                              AS category_name,
    COUNT(DISTINCT o.user_id)           AS unique_buyers,
    SUM(oi.quantity * oi.unit_price)    AS total_revenue,
    AVG(r.rating)                       AS avg_rating,
    COUNT(DISTINCT oi.product_id)       AS products_sold
FROM
    order_items     oi
    JOIN orders     o   ON oi.order_id   = o.order_id
    JOIN users      u   ON o.user_id     = u.user_id
    JOIN products   p   ON oi.product_id = p.product_id
    JOIN categories c   ON p.category_id = c.category_id
    JOIN reviews    r   ON r.product_id  = oi.product_id
WHERE
    o.status           = 'completed'
    AND o.created_at  >= NOW() - INTERVAL '90 days'
    AND u.tier         IN ('premium', 'enterprise')
    AND u.country_code IN ('SG', 'MY')
    AND p.is_published  = TRUE
GROUP BY
    c.category_id, c.name
HAVING
    AVG(r.rating)      > 4.0
ORDER BY
    total_revenue       DESC
LIMIT 5;
```

Use a fixed cutoff in experiments, rather than NOW changing between runs. SQL Server uses `DATEADD(day,-90,SYSUTCDATETIME())` for UTC datetime values, `p.is_published = 1` for bit, and `SELECT TOP (5)` instead of LIMIT. MySQL uses `NOW() - INTERVAL 90 DAY`; Oracle uses a compatible timestamp expression and `FETCH FIRST 5 ROWS ONLY` (numeric flag if stored as number); SQLite uses a compatible ISO timestamp string, e.g. `datetime('now','-90 days')`, and integer flag. Add a deterministic tie-breaker such as `c.category_id` when comparing a business requirement for top five; this changes unspecified tie behavior, so record it as a choice. Validate data types, timezones and AVG numeric behavior (SQL Server AVG(int) returns int; cast to decimal when fractional rating semantics are required).

**Latency connection:** Compilation contributes to first-use latency; reused plans may reduce p50 while poorly suited cached plans increase p99. Actual instrumentation can itself add latency.

## 02 — The universal plan-reading algorithm

Start from the root to identify the requested result, then walk toward leaves to identify inputs and follow row flow toward the root. A tree is not a chronological trace: many operators pipeline; others block until consuming input. Parallel branches can overlap. Shared subplans, spools and recursion complicate a strict tree model.

```text
                    LIMIT 5                    output 5
                       ^
                    TOP-N SORT                input 1,240
                       ^
                    AGGREGATE + HAVING         groups 3,500 -> 1,240
                       ^
                    JOIN reviews               72,000,000 rows
                   /            \
         qualifying items       reviews scan    20,000,000
            1,800,000
```

Read each node using six questions:

1. What is the physical operation, logical operation and input dependency?
2. How many rows were estimated, returned, visited, filtered or read? At what scope (per loop, all loops, per worker)?
3. How often was it executed? Is work repeated because of outer inputs?
4. Which predicates define access bounds and which merely reject rows afterward?
5. Is time inclusive, exclusive, CPU, wall clock or a cost estimate? What resource evidence supports it?
6. Is this node the cause or downstream victim of an earlier cardinality error, blocking, fan-out or memory pressure?

### A normalized node worksheet

| Node | E rows/start | A rows/start | Starts | A rows total | Input/read rows | Evidence |
|---|---:|---:|---:|---:|---:|---|
| users filtered | 300 | 150,000 | 1 | 150,000 | 5,000,000 | 500x underestimate |
| orders inner seek | 4 | 4 | 150,000 | 600,000 | 1,500,000 | repeated lookup |
| order_items seek | 3 | 3 | 600,000 | 1,800,000 | 1,800,000 | large total |
| reviews lookup | 40 | 40 | 1,800,000 | 72,000,000 | 72,000,000 | join fan-out |

Numbers are illustrative and assume the qualifying orders/items also pass publication filters. A node with accurate local estimates can still execute hundreds of times more than expected because its parent underestimated starts. Separate local error from inherited error.

Useful calculations:

- Actual total rows = average rows per start × starts, if the engine reports averages. If actual is already cumulative, do not multiply again.
- Q-error = max(A/E,E/A), for positive comparable values. Record direction separately. If E=0,A>0 or vice versa, report a zero mismatch explicitly; do not divide by zero.
- Read amplification = input rows visited / output rows, where both are available and comparable. Handle zero outputs separately.
- Join expansion = join output / chosen preserved input size; a many-to-many expansion may be valid, not automatically a defect.
- Rate = executions × mean resource per execution / observation interval. For example 5,000 calls × 12 ms CPU = 60 CPU-seconds of demand.

An estimate of 300 versus an actual of 150,000 is 500x underestimation. If an inner seek has per-start runtime 0.020 ms and executes 150,000 times, its cumulative inclusive time is roughly 3,000 ms in the reported scope, not necessarily 3 seconds of wall-clock critical path. Rounding, caching, parallelism and inclusive child time matter.

### Startup versus completion and pipeline behavior

A streaming index scan can emit rows quickly. A blocking sort usually needs all relevant input before returning its first row. A hash join normally builds a hash table before probing. A LIMIT can stop a streaming child early; an ORDER BY with no suitable input order still needs to inspect all eligible rows even with top-N memory optimization. Thus a small output does not imply small work, and a low actual row count below LIMIT does not prove an estimator was wrong.

**Latency connection:** First-row latency, last-row latency and request completion are separate measurements. A streaming query can have a good time-to-first-row yet a slow full fetch.

## 03 — Access path diagnostics

| Operator family | Good use | Suspicious evidence | Candidate experiment |
|---|---|---|---|
| Table/seq scan | broad selection, cheap small table, batch analytics | few rows survive huge scan, high reads | sargable predicate or selective index |
| Index seek/range | constrained key ranges | wide range, residual discards, repeated starts | improve key order or coverage |
| Index scan | ordered or narrow covering access | scans most keys for tiny result | matching leading key |
| Key/RID/table lookup | few rows, noncovered columns | many lookups and random access | selective covering index or scan |
| Index-only/covering | needed columns available in index | heap fetches in PostgreSQL or huge index size | vacuum/visibility review or narrower projection |
| Bitmap/index combination | moderate selectivity across predicates | lossy bitmap/rechecks, costly merge | appropriate composite index |
| Partition pruning | explicit predicate on partition key | many unneeded partitions | sargable range, aligned types |
| Columnstore/vector scan | broad analytic scans | poor segment elimination or row-mode fallback | ordering, segment health, batch-friendly rewrite |

Example: a SQL Server Index Seek on `orders(status, created_at)` may use `status='completed'` and `created_at>=@cutoff` as seek predicates yet still inspect millions of keys to filter on `user_id`. Actual Rows Read vs Actual Rows reveals the difference. In PostgreSQL the analogous distinction is Index Cond versus Filter (and Recheck Cond for certain bitmap paths). MySQL `key` and `used_key_parts` do not guarantee the entire predicate was applied as a search bound.

```sql
-- Less portable; function on indexed column may require evaluating each row.
-- PostgreSQL example
SELECT order_id FROM orders WHERE created_at::date = DATE '2026-11-01';

-- Sargable range, assuming the intended day is in the timestamp's timezone.
SELECT order_id FROM orders
WHERE created_at >= TIMESTAMP '2026-11-01 00:00:00'
  AND created_at <  TIMESTAMP '2026-11-02 00:00:00';
```

Expression/computed-column indexes can make a function predicate searchable; it is not always inherently bad. Verify time-zone semantics for timestamp-with-time-zone. Avoid implicit casts of indexed columns by matching bind types; the effect depends on type precedence and engine rules. Inspect collation conversions too.

Index design is a hypothesis, not an automatic response to a scan. A candidate on `orders(status,created_at)` can help a globally selective range; a candidate on `orders(user_id,status,created_at)` fits user-driven joins. A wide index containing every column increases write amplification, cache footprint and maintenance cost. Measure workload-level impact.

**Latency connection:** Repeated random reads and large residual filtering can amplify p95/p99 under memory pressure. A scan may be faster and more predictable for high selectivity (large qualifying fraction).

## 04 — Physical operator deep dive

### Nested loops

```text
for each row from filtered users:
    for each matching order from inner access path:
        emit joined row
```

Without efficient inner access, the worst case approaches outer × inner rows. With an index the cost is approximately outer × seek/probe cost plus output; cached lookup pages can reduce IO, not eliminate CPU. SQL Server may use optimized loops or prefetch; PostgreSQL may use Memoize; Oracle and MySQL can batch some key access. A loop itself is not a red flag. A loop with large unexpected outer rows and expensive inner starts is.

### Hash join

```text
build hash table from chosen input by join key
for each row from probe input:
    find matching hash bucket and verify equality
    emit each qualifying match
```

Expected work is proportional to build + probe + output for well-distributed keys. Many-to-many output can dominate even if matching is efficient. Underestimated build size or limited memory can trigger partitioning and temporary IO. PostgreSQL `Batches > 1` indicates multi-batch hashing; SQL Server spill warnings can report spilled data and levels; inspect runtime rather than guessing memory from total table size. Hash joins primarily support equality conditions, with additional residual predicates possible.

### Merge join

Advance through inputs ordered by compatible join keys. Sorting costs and duplicate runs matter. With preordered inputs and few duplicates, traversal can be efficient. SQL Server many-to-many merge can use worktables to handle duplicates. MySQL 8.4 does not expose a general sort-merge join operator; SQLite uses nested scans. Don't demand identical operator choices from engines.

### Aggregates, sorts, windows and materialization

- Stream/group aggregate requires appropriate grouping order and accumulates per group; it can avoid a separate hash table. Hash aggregation stores group states; memory scales with groups and aggregate state, not just input rows. DISTINCT can need separate deduplication structures or sort.
- Full sort consumes inputs, uses roughly O(n log n) comparisons and may spill sorted runs. Top-N often retains only k best rows, but still examines inputs without useful order.
- Window functions may need sorted partitions, buffering or repeated computation. Inspect partition sizes, sort keys, framing, and spill metrics.
- Spool, Materialize, temporary table and CTE materialization can avoid repeated expensive work or support correctness. They can also consume temp storage. CTE semantics differ: a SQL Server CTE is not a guaranteed materialized result, PostgreSQL may inline or materialize, MySQL may merge or materialize.
- Semi join tests existence without multiplying matches; anti join finds no match. NOT IN and NOT EXISTS are not equivalent when NULL is possible. Rewrite only with verified semantics.
- Scalar functions, Compute Scalar, expression evaluation, filters and conversions can be CPU-heavy even without large IO. Some engines defer expression evaluation or inline functions; cost percentages may conceal their impact.

### Fan-out trap in the anchor

A row from order_items is repeated once for every matching review. Two items each worth 10 and 20 with three reviews for their product give a joined revenue of 90 instead of 30. COUNT(DISTINCT) hides duplicates for buyers and products, but SUM does not. AVG is weighted by item counts; products with no reviews disappear entirely because the join is inner. No index can repair wrong semantics. Chapter 14 shows a result-preserving reduction and a separate corrected-metrics design.

**Latency connection:** A single popular product can dominate intermediate rows and memory. Sort/hash spills, repeated materialization and large duplicate runs often appear as tail-latency spikes.

## 05 — Cardinality, statistics and optimizer behavior

The cost model predicts work, using row counts, distinct counts, distributions, index structure, CPU/IO parameters and configuration. Cost units are model units, not milliseconds, and cannot be compared across engines. SQL Server's relative operator percentages are estimated even on an actual plan. They do not identify the slowest operator.

For the users filter, suppose P(tier premium) = 0.08 and P(country SG) = 0.02. Independence predicts 5M × .08 × .02 = 8,000. If observed combined rows are 60,000, the error is 7.5x. If premium customers concentrate in Singapore, single-column stats cannot fully describe this joint distribution. Check the real predicate combination rather than immediately assuming stats are stale.

| Root cause | Evidence | Possible correction |
|---|---|---|
| Stale stats | recently changed distributions, outdated metadata | targeted ANALYZE/UPDATE STATISTICS |
| Skew | common and rare values produce different row counts | histograms, parameter-sensitive strategies |
| Correlation | individual estimates accurate, combination wrong | multivariate stats where supported, better query shape |
| Expression | opaque function or cast | sargability, expression statistics/index |
| Unknown parameter | generic estimate inappropriate for values | custom/recompile strategy where justified |
| Join correlation | estimate worsens at join with individually accurate scans | investigate constraints, preaggregation, materialization |
| Row goal | optimizer favors startup and nested loops | test full consumption and alternative shape |
| Missing constraints | cardinality assumptions do not reflect true uniqueness | validate and declare constraints when correct |

SQL Server histograms are primarily on the leading statistics key; multi-column density information is not a complete multidimensional histogram. PostgreSQL supports extended dependencies, ndistinct and MCV statistics for supported intra-table cases, not a universal cure for join estimation. MySQL offers persistent InnoDB index statistics and single-column histograms. Oracle supports extended column group statistics; SQLite STAT4 is compile-dependent.

```sql
-- PostgreSQL: targeted hypothesis about country/tier correlation
CREATE STATISTICS users_country_tier_stats (dependencies, mcv)
ON country_code, tier FROM users;
ANALYZE users;
```

```sql
-- SQL Server: inspect/update targeted statistics in a suitable lab
DBCC SHOW_STATISTICS ('dbo.users', 'IX_users_country_tier');
UPDATE STATISTICS dbo.users IX_users_country_tier;
```

```sql
-- MySQL 8.4: inspect optimizer statistics after targeted analysis
ANALYZE TABLE users;
ANALYZE TABLE users UPDATE HISTOGRAM ON country_code, tier WITH 128 BUCKETS;
```

Compare the first node where estimates diverge materially, not only the final row count. 1–2x can be acceptable; 10x warrants attention on a meaningful node; 100x or 1000x can radically change strategy. These are investigation heuristics, not automatic tuning thresholds. A 1000x error on a single unexecuted branch may matter less than a 3x error on a multi-million-row hash build.

Parameter-sensitive plans: test at least rare, common and typical values. SQL Server parameter sniffing is normally beneficial; SQL Server 2022+ PSP can handle eligible cases at supported compatibility settings. PostgreSQL prepared statements can choose generic or custom plans; test `EXPLAIN EXECUTE` and controlled `plan_cache_mode`. Oracle bind peeking/adaptive cursor sharing can produce multiple child cursors. MySQL behavior differs; avoid importing SQL Server terminology as if it described every optimizer. Do not force a plan globally on evidence from one input.

**Latency connection:** Data skew can make median performance excellent and a minority of parameter values terrible. Measure the distribution by parameter class.

## 06 — Runtime resource accounting: time, CPU, IO and memory

A useful resource fingerprint for a query contains: elapsed time, CPU time, rows returned, rows touched, logical and physical reads, temporary reads/writes, memory requested/granted/used (where available), worker count, waits, compilation time and execution count. Record units, counter scope, source and collection time. Missing is not zero.

### Time is not cost, and CPU is not elapsed

| Run | Elapsed | CPU | Interpretation to test |
|---|---:|---:|---|
| A | 8 s | 7.8 s | CPU-intensive serial work, subject to wait evidence |
| B | 8 s | 0.08 s | likely waiting, blocking, IO or slow client |
| C | 8 s | 28 s | parallel CPU across workers (or overlapping accounting) |
| D | 8 s | 2 s | mixed CPU and waits; identify wait categories |

These are diagnostic hints. Do not subtract CPU from elapsed and call the result exact wait time for a parallel query. Query-level wall-clock timing and sums of worker CPU have different scopes. Similarly, a parent's inclusive runtime includes child calls. Adding every node's elapsed time double counts. For a simple serial non-overlapping operator, parent inclusive minus children inclusive can approximate exclusive time; never use this formula blindly for parallel, async, rescans or shared nodes.

### IO accounting

Logical read normally means a page access through database caching, not a distinct page or device IO. Physical read means an engine-level cache miss/read, which may still be served by OS/storage caches. Read-ahead anticipates access; do not naively add it to all other counters as if scopes are identical. A billion cached logical reads can be an expensive CPU workload.

Illustrative PostgreSQL root buffers: `shared hit=900000 read=100000`, so shared-buffer hit fraction for these accesses is 90%. That does not mean exactly 100,000 device reads; read timing needs `track_io_timing` and system telemetry. The counters are inclusive of descendants, so do not add all plan nodes. With a default 8 KiB PostgreSQL block, 100,000 blocks represent roughly 781 MiB of counted read volume, not necessarily unique bytes. SQL Server data pages are 8 KiB; other engines may use other page sizes.

### Memory and spills

```text
estimated build/sort size -> planned memory -> grant / allocation
                                      |               |
                                wait for memory       v
                                             actual rows + width
                                                  /       \
                                             fits          spills to temp
```

SQL Server has query memory grants for operations such as sort/hash; excessive grants reduce concurrency even if the query does not spill. Insufficient grants can cause tempdb IO; `RESOURCE_SEMAPHORE` is a grant wait. PostgreSQL `work_mem` is a per-operation budget, potentially multiplied by plan nodes, workers and concurrent queries; hash operations can use `hash_mem_multiplier`. MySQL per-session buffers, internal temp tables and hash join memory have different limits. Oracle workareas may run optimal, one-pass or multipass. Never increase global memory simply because one plan spilled.

For the anchor, reduce the 72M-row fan-out before adjusting memory. If a 72M-row sort carries 40 bytes of payload per row, raw payload alone is about 2.88 GB before headers, pointers and allocator overhead. A small number of final groups does not guarantee cheap DISTINCT operations. Test narrower intermediate projections, preaggregation and correct cardinality, then consider controlled memory adjustments.

**Latency connection:** Under concurrency, oversized grants cause queuing while spills contend for temp IO. Test p95/p99 with concurrent sessions, not only a single warm-cache execution.

## 07 — Waits, blocking, locks and concurrency

A plan explains work; waits explain why work is not progressing. An efficient query can be delayed by another query's transaction, resource contention or client fetch. A wait is a symptom, not a complete root cause. Database-wide cumulative waits may be dominated by unrelated or idle tasks; collect deltas or session/query-scoped waits over the relevant interval.

| Symptom | SQL Server examples | PostgreSQL examples | What to investigate |
|---|---|---|---|
| Lock wait | LCK_M_* | Lock wait_event_type | blocker, transaction age, access order |
| Data IO | PAGEIOLATCH_* | IO events e.g. DataFileRead | logical work, latency, cache pressure |
| CPU scheduling | SOS_SCHEDULER_YIELD | active with no wait event may be runnable/CPU | host CPU, runnable tasks, work per query |
| Memory grant | RESOURCE_SEMAPHORE | no direct general equivalent | grants/allocations, concurrent hashes and sorts |
| Log flush | WRITELOG | WAL-related IO events | commit latency, log device, transaction size |
| Client/network | ASYNC_NETWORK_IO | ClientWrite | slow consumer, result volume, network |
| Parallel coordination | CXPACKET/CXCONSUMER | IPC events | skew, exchanges, scheduling; not inherently bad |

MySQL Performance Schema can expose statement, stage, wait and lock events; Oracle exposes session wait events and SQL monitoring where licensed. Match event definitions to the exact version. A PostgreSQL active backend with null wait event is not proof it is on CPU, and SQL Server wait categories vary by version.

### Blocking chain example

```text
Session 51: UPDATE orders ... ; transaction remains open
         |
         +-- holds conflicting lock on order_id = 42
                  |
                  +-- Session 63: query waits 25 s
                           |
                           +-- application pool queues more requests
```

On SQL Server under locking READ COMMITTED, a SELECT may wait on a writer; read-committed snapshot changes this behavior, not all locks. PostgreSQL ordinary MVCC SELECT generally does not wait for a row update to commit, but UPDATE/SELECT FOR UPDATE or conflicting DDL can block. MySQL InnoDB consistent reads likewise differ from locking reads. Reproduce with an appropriate operation per engine, not a false cross-engine equivalence.

Always locate the head blocker and its transaction age before taking action. An idle session can hold an open transaction even when there is no current statement. Do not terminate sessions without ownership and operational approval; rolling back a large transaction can also take substantial time. Fix transaction scope, access patterns and contention before considering isolation changes; validate correctness and version-store/MVCC costs.

**Latency connection:** Blocking and queueing often affect only a minority of requests, so average duration may remain modest while p99 grows by orders of magnitude.

## 08 — SQL Server / Azure SQL: actual plans and query profiling

### 8.1 Capture methods and tool choices

In SSMS, Ctrl+L displays estimated plan; Ctrl+M enables actual plan for the next execution. Enable Live Query Statistics separately when real-time node progress is needed. The `.sqlplan` XML is more useful for reproducible analysis than a screenshot. SQL Server Profiler (legacy SQL Trace UI) is not the recommended default for new tracing; use Extended Events with targeted filters. An actual plan includes estimated properties and runtime counters, not a re-optimization using actual data after the run.

```sql
-- Estimated: separate batches, does not execute the SELECT.
SET SHOWPLAN_XML ON;
GO
SELECT order_id, total_amount FROM dbo.orders
WHERE status = 'completed' AND created_at >= '2026-09-05';
GO
SET SHOWPLAN_XML OFF;
GO

-- Actual: run only within a controlled environment.
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
SET STATISTICS XML ON;
SELECT order_id, total_amount FROM dbo.orders
WHERE status = 'completed' AND created_at >= '2026-09-05';
SET STATISTICS XML OFF;
SET STATISTICS TIME OFF;
SET STATISTICS IO OFF;
```

`GO` is a client batch separator (SSMS/sqlcmd), not T-SQL. If using STATISTICS XML, avoid duplicating graphical actual-plan collection in the UI. Permissions such as SHOWPLAN are required for referenced databases. Cloud service editions and compatibility levels affect access and available DMVs.

### 8.2 Annotated plan properties

Illustrative serial subtree for a selective users filter and orders lookup:

```text
Nested Loops (Inner Join)                  E=1,200 A=600,000
  Index Seek IX_users_country_tier         E=300 A=150,000
  Index Seek IX_orders_user_status         E=4/start A=600,000 total
     Actual Executions = 150,000
     Actual Rows Read = 1,500,000 total
     Seek Predicates: user_id = u.user_id; status='completed'
     Predicate: created_at >= @cutoff   [illustrative residual]
```

The example assumes an index keyed on `(user_id,status)` with created_at available for residual filtering. With `(user_id,status,created_at)` and a usable range, created_at can instead be a seek bound. A residual can arise from conversions or other shape constraints. Normalize XML runtime counters across threads and executions before comparing to the estimate. In SSMS versions, properties may include Actual Number of Rows for All Executions, Actual Rows Read, Estimated Number of Rows Per Execution, Actual Executions, Actual Rebinds/Rewinds, actual CPU/elapsed time and per-thread details. A rebind changes correlated parameters; rewind reuses the same ones where the operator supports it. Not all fields are populated on every operator/version.

| SQL Server operator | What to inspect |
|---|---|
| Clustered/Nonclustered Index Seek | Seek Predicates, Predicate, Actual Rows Read, ordered property |
| Key Lookup / RID Lookup | outer references, number of executions, projected columns |
| Nested Loops | actual outer rows, prefetch, inner starts |
| Hash Match | build/probe keys, residual, spill warnings, hash recursion |
| Merge Join | ordered inputs, many-to-many flag, residual predicate |
| Stream Aggregate / Hash Match Aggregate | group keys, input rows, memory and sorts |
| Sort / Top N Sort | requested order, spill level, input size |
| Table/Index Spool | rebinds, rewinds, tempdb work, purpose |
| Parallelism (Distribute/Repartition/Gather Streams) | partition keys, per-thread rows, exchanges |
| Columnstore Index Scan | batch mode, segment elimination, rows read |
| Compute Scalar / Filter | scalar expression, residual, deferred evaluation |

Plan root properties: compile-time parameters versus runtime parameter values (when captured), cardinality estimation model version, optimizer early-abort reason, DOP, MemoryGrantInfo, WaitStats and QueryTimeStats. `StatementOptmEarlyAbortReason=TimeOut` indicates search budget exhausted, not necessarily a bad plan or application timeout. Missing index recommendations are hypotheses; they ignore much workload-level tradeoff and may overlap existing indexes.

### 8.3 Read STATISTICS IO and TIME together

Illustrative messages:

```text
Table 'users'. Scan count 1, logical reads 8200, physical reads 0, read-ahead reads 0.
Table 'orders'. Scan count 150000, logical reads 610000, physical reads 400, read-ahead reads 0.
Table 'Worktable'. Scan count 0, logical reads 21000, physical reads 0, read-ahead reads 0.
SQL Server Execution Times:
   CPU time = 4700 ms, elapsed time = 6100 ms.
```

Scan count is engine-defined count of certain scan/seek starts, not simply number of table scans. A unique point lookup can report zero in some cases. Worktable/Workfile counters can reflect internal work but alone do not prove spills; inspect plan warnings and tempdb usage. STATISTICS IO is per table across operators, not exact per-node attribution. Separate parse/compile time from execution time. Compare logical reads per execution at equivalent result sizes and inputs.

### 8.4 Live requests, blocking and cached workload

```sql
-- Active requests (server/database scope and permissions vary)
SELECT r.session_id, r.status, r.command, r.cpu_time,
       r.total_elapsed_time, r.logical_reads, r.reads, r.writes,
       r.wait_type, r.wait_time, r.blocking_session_id,
       SUBSTRING(t.text, r.statement_start_offset / 2 + 1,
         ((CASE r.statement_end_offset WHEN -1 THEN DATALENGTH(t.text)
              ELSE r.statement_end_offset END - r.statement_start_offset)/2)+1) AS statement_text
FROM sys.dm_exec_requests AS r
CROSS APPLY sys.dm_exec_sql_text(r.sql_handle) AS t
WHERE r.session_id <> @@SPID;

-- Memory grant queue and usage; values in KB where named _kb.
SELECT session_id, request_id, requested_memory_kb, granted_memory_kb,
       used_memory_kb, max_used_memory_kb, wait_time_ms, dop
FROM sys.dm_exec_query_memory_grants;

-- Cached statement resource totals, reset by eviction/recompile/restart.
-- Time columns here are microseconds (precision can be coarser).
SELECT TOP (20) qs.execution_count,
       qs.total_worker_time / 1000.0 AS total_cpu_ms,
       qs.total_elapsed_time / 1000.0 AS total_elapsed_ms,
       qs.total_logical_reads,
       qs.total_logical_reads * 1.0 / NULLIF(qs.execution_count,0) AS reads_per_exec,
       t.text
FROM sys.dm_exec_query_stats AS qs
CROSS APPLY sys.dm_exec_sql_text(qs.sql_handle) AS t
ORDER BY qs.total_worker_time DESC;
```

Look at `sys.dm_os_waiting_tasks` for task-level waits; `sys.dm_tran_locks` for lock resources; join sessions/connections and transaction metadata to find a sleeping head blocker. `sys.dm_exec_query_profiles` can expose live operator counters when profiling is enabled; `sys.dm_exec_query_statistics_xml` can provide in-flight XML where supported. `sys.dm_exec_query_plan_stats` provides last known actual plan for eligible cached plans when opted in on supported SQL Server versions, not a historical trace of all executions. Avoid collecting large XML for every request during an incident.

### 8.5 Query Store and regression analysis

Query Store keeps query text, plans and aggregated runtime statistics by interval. It can show plan changes, frequency, CPU, duration, reads and, on supported versions, query wait categories. Query Store can be disabled, read-only, cleaned up, or affected by capture policy. Check before relying on completeness. Its plan XML is generally compiled plan data, not per-execution actual row counters.

```sql
-- Read-only status and collection configuration
SELECT actual_state_desc, desired_state_desc, readonly_reason,
       current_storage_size_mb, max_storage_size_mb,
       query_capture_mode_desc, interval_length_minutes
FROM sys.database_query_store_options;

-- Weighted averages by plan for recent intervals; runtime durations are microseconds.
SELECT TOP (30) q.query_id, p.plan_id,
       SUM(CONVERT(bigint, rs.count_executions)) AS executions,
       SUM(rs.avg_duration * rs.count_executions) /
           NULLIF(SUM(CONVERT(bigint,rs.count_executions)),0) / 1000.0 AS avg_duration_ms,
       SUM(rs.avg_cpu_time * rs.count_executions) / 1000.0 AS total_cpu_ms,
       MAX(rs.max_duration)/1000.0 AS max_duration_ms
FROM sys.query_store_query AS q
JOIN sys.query_store_plan AS p ON p.query_id=q.query_id
JOIN sys.query_store_runtime_stats AS rs ON rs.plan_id=p.plan_id
JOIN sys.query_store_runtime_stats_interval AS i
  ON i.runtime_stats_interval_id=rs.runtime_stats_interval_id
WHERE i.end_time > DATEADD(hour,-24,SYSUTCDATETIME())
  AND rs.execution_type=0
GROUP BY q.query_id,p.plan_id
ORDER BY total_cpu_ms DESC;
```

The interval filter includes overlapping intervals, not a perfectly exact rolling window. Don't average averages unweighted. Query Store aggregated statistics do not give exact p95/p99. Use raw request durations from approved telemetry. If a new plan regressed, plan forcing or Query Store hints may mitigate while you investigate; validate parameter classes and monitor forcing failures. Revert temporary intervention after fixing the underlying issue.

### 8.6 Extended Events and profiler strategy

Choose targeted `rpc_completed` / `sql_batch_completed` or statement-level events if necessary, with database, duration and workload filters. Capture only required fields (duration, CPU, reads, writes, row count, identifiers). Confirm event units in metadata; avoid assuming every event uses the same units. Use bounded event-file targets, access controls and retention. Post-execution showplan events can be expensive; lightweight plan profile events are version dependent. Prefer Query Store for broad history, use XE for specific sampled executions and blocking/deadlock evidence, and actual XML for deep operator inspection. Do not run a broad SQL Trace/Profiler UI in production by default.

**Latency connection:** Parameter-sensitive plan changes, memory grant waits, thread scheduling, and blocking can produce regressions without any SQL text change. Query Store helps isolate when the change began.

## 09 — PostgreSQL: EXPLAIN ANALYZE deep dive

### 9.1 Capture commands

```sql
EXPLAIN (VERBOSE, SETTINGS, FORMAT TEXT)
SELECT order_id FROM orders WHERE status='completed'
  AND created_at >= TIMESTAMP '2026-09-05';

EXPLAIN (ANALYZE, BUFFERS, VERBOSE, SETTINGS, SUMMARY)
SELECT order_id FROM orders WHERE status='completed'
  AND created_at >= TIMESTAMP '2026-09-05';

-- Lower per-node timing overhead; actual rows and buffers still available.
EXPLAIN (ANALYZE, BUFFERS, TIMING OFF, FORMAT JSON)
SELECT order_id FROM orders WHERE status='completed'
  AND created_at >= TIMESTAMP '2026-09-05';
```

Other supported options include WAL for write activity and, on versions supporting them, MEMORY (planner memory, not full executor memory) and SERIALIZE (output conversion measurement, not network delivery). Check version documentation. Enable IO timing only after evaluating overhead and permissions; it affects observed read/write timing. EXPLAIN ANALYZE suppresses ordinary result delivery to the client and therefore omits normal network/fetch costs.

### 9.2 Annotated example

```text
Nested Loop  (cost=1.00..2000.00 rows=1200 width=16)
             (actual time=0.100..6200.000 rows=600000 loops=1)
  Buffers: shared hit=620000 read=3000
  -> Bitmap Heap Scan on users u
       (cost=0.50..400.00 rows=300 width=8)
       (actual time=0.050..500.000 rows=150000 loops=1)
       Recheck Cond: (country_code = 'SG')
       Filter: (tier = 'premium')
       Rows Removed by Filter: 50000
       Heap Blocks: exact=8000
       -> Bitmap Index Scan on ix_users_country
            (actual time=0.030..20.000 rows=200000 loops=1)
            Index Cond: (country_code = 'SG')
  -> Index Scan using ix_orders_user on orders o
       (cost=0.50..5.00 rows=4 width=16)
       (actual time=0.010..0.030 rows=4 loops=150000)
       Index Cond: (user_id = u.user_id)
       Filter: ((status = 'completed') AND (created_at >= '2026-09-05'))
       Rows Removed by Filter: 6
Planning Time: 1.5 ms
Execution Time: 6230.0 ms
```

Illustrative simplified subtree; not an engine-generated full plan. `cost=startup..total` assumes completion and uses planner units. `rows` in cost section is estimated outputs per execution, `width` estimated average bytes. `actual time=first..last` and actual rows are per-loop averages in common PostgreSQL text plans. `loops` is number of executions. Actual inner total output = 600,000. Approximately 900,000 inner rows rejected by residual (6 × 150,000, subject to rounding). Inclusive cumulative inner time ≈ 4,500 ms; root wall time ≈ 6,200 ms. Do not sum these values. Root buffers already include descendant accesses.

### 9.3 Fields and special operators

| Field | Interpretation and caution |
|---|---|
| Index Cond | index access predicate; inspect actual outputs and filters |
| Filter | rejection after access; may be fine when few rows visited |
| Rows Removed by Filter | average per loop; rounding can hide small values |
| Recheck Cond / Rows Removed by Index Recheck | bitmap recheck candidates; lossy pages can add work |
| Heap Fetches | index-only scan needed heap visibility checks; not all heap visits are disk reads |
| Buffers shared hit/read/dirtied/written | database buffer activity, inclusive, not unique pages |
| Buffers local | local relation buffers (e.g. temp tables) |
| Buffers temp read/written | temporary execution-file block IO |
| Sort Method: quicksort | in-memory full sort, inspect memory |
| Sort Method: top-N heapsort | bounded retained rows, may still consume all input |
| Sort Method: external merge Disk | external sort, temp-file footprint |
| Hash Buckets/Batches/Memory Usage | hash structure, batches > 1 indicate multi-batch operation |
| HashAggregate Batches/Disk Usage | aggregate spill evidence where reported |
| Memoize Hits/Misses/Evictions/Overflows | repeated parameter lookups; high hit rate can make loops attractive |
| Workers Planned/Launched | unavailable workers can change execution performance |
| Gather/Gather Merge | collects worker output, optionally preserving order |
| JIT | compilation overhead vs expression-processing benefit |
| Planning Time / Execution Time | separate phases, not entire application request |

For parallel plans examine per-worker details with VERBOSE/JSON. A parallel scan with `rows=100000 loops=3` often represents an average across three participating processes; the Gather output may total 300,000. Some nodes have different participation and early termination. Use actual scopes, not a universal multiply-by-DOP rule. PostgreSQL runtime estimates under parallel operators also reflect the chosen worker model.

### 9.4 Activity, workload and automatic plan capture

```sql
-- Active and waiting sessions; avoid exposing query text to unauthorized users.
SELECT pid, state, wait_event_type, wait_event,
       clock_timestamp()-query_start AS query_age,
       clock_timestamp()-xact_start AS transaction_age,
       pg_blocking_pids(pid) AS blockers, query
FROM pg_stat_activity
WHERE pid <> pg_backend_pid() AND state <> 'idle';

-- Requires pg_stat_statements preloaded/configured and installed in the DB.
SELECT queryid, calls, total_exec_time, mean_exec_time,
       shared_blks_hit, shared_blks_read, temp_blks_written, rows, query
FROM pg_stat_statements
ORDER BY total_exec_time DESC LIMIT 20;
```

`pg_stat_statements` metrics aggregate normalized statements (with query identifier semantics and scope depending on release), measured in ms for execution-time columns. Collect deltas rather than treating lifetime counters as current rate; reset/eviction can distort deltas. Planning statistics require appropriate configuration. It does not store exact per-query plans or percentile distributions. `pg_stat_activity` reveals state/waits, not an operator progress tree for arbitrary SELECT. `pg_locks` and `pg_blocking_pids` help investigate blocking; `pg_stat_io` is useful system-level IO context on supported versions.

`auto_explain` can log plans of slow statements automatically. Configure only with authorization, sample rate, duration threshold and controlled logging volume; ANALYZE logging may instrument even statements that ultimately do not reach the threshold, so timing overhead matters. Consider disabling per-node timing while preserving rows. `log_min_duration_statement` can capture slow statements without actual plan; avoid exposing sensitive bind values.

**Latency connection:** Compare plans at representative bind values and cache states. Temp blocks, worker shortages, JIT overhead, MVCC visibility and locks can explain tails even when the plan shape is unchanged.

## 10 — MySQL and MariaDB: EXPLAIN, ANALYZE and Performance Schema

### 10.1 MySQL 8.4 capture

```sql
EXPLAIN SELECT order_id FROM orders
WHERE status='completed' AND created_at >= '2026-09-05';
EXPLAIN FORMAT=JSON SELECT order_id FROM orders
WHERE status='completed' AND created_at >= '2026-09-05';
EXPLAIN FORMAT=TREE SELECT order_id FROM orders
WHERE status='completed' AND created_at >= '2026-09-05';
EXPLAIN ANALYZE SELECT order_id FROM orders
WHERE status='completed' AND created_at >= '2026-09-05';
```

MySQL 8.0.18 introduced EXPLAIN ANALYZE; 8.4 uses TREE output for it. Do not assume JSON actual-plan support in every MySQL release. MariaDB syntax and fields differ.

Classic EXPLAIN illustrative output for simplified users/orders join:

```text
id select_type table type  possible_keys            key               rows filtered Extra
1  SIMPLE      u     range ix_users_country         ix_users_country  200000 0.15     Using where
1  SIMPLE      o     ref   ix_orders_user           ix_orders_user    10     40.00    Using where
```

`id` identifies query blocks; `select_type` describes SIMPLE/PRIMARY/SUBQUERY/DERIVED and related categories. `type` is access strategy, not a guaranteed performance ranking. `possible_keys` candidates, `key` chosen, `key_len` bytes of key used including representation overhead, `ref` equality comparison source. `rows` approximate rows examined per scan; `filtered` percentage surviving table conditions. For u: 200,000 × .15/100 = 300 estimated survivors. For o: 10 × .40 = 4 estimated survivors per outer row. Estimated result ≈ 1,200. JSON includes details such as used key parts, attached conditions and cost information; fields are estimates, not runtime observations.

| Access type | Typical meaning |
|---|---|
| system / const | at most one row or constant access |
| eq_ref | unique key lookup for each preceding row combination |
| ref | nonunique equality lookup |
| range | index ranges |
| index_merge | combine index access paths |
| index | full index scan |
| ALL | full table scan |

Other types exist (e.g. fulltext, ref_or_null, unique_subquery). A scan can beat many index probes. Extra: `Using index` often covering; `Using index condition` index condition pushdown, not the same as covering; `Using where` filtering; `Using filesort` extra sorting operation, not proof it wrote files; `Using temporary` internal temporary table, not proof of on-disk temp. `Using join buffer` inspect strategy/version. Use runtime and counters.

```text
-> Nested loop inner join (cost=2100 rows=1200)
   (actual time=0.100..6200 rows=600000 loops=1)
    -> Filter: (u.tier = 'premium') (cost=500 rows=300)
       (actual time=0.050..500 rows=150000 loops=1)
        -> Index range scan on u using ix_users_country
           (actual time=0.020..320 rows=200000 loops=1)
    -> Filter: ((o.status = 'completed') and (o.created_at >= '2026-09-05'))
       (cost=5 rows=4) (actual time=0.010..0.030 rows=4 loops=150000)
        -> Index lookup on o using ix_orders_user (user_id=u.user_id)
           (actual time=0.005..0.020 rows=10 loops=150000)
```

Constructed teaching excerpt. Iterator times and rows with multiple loops are interpreted per loop as appropriate; cumulative estimates are not standalone wall-clock totals. Inspect engine docs for version-specific iterator accounting. InnoDB secondary indexes contain clustered primary keys, so noncovered access can trigger clustered lookup even when the plan does not show a separate Key Lookup operator.

### 10.2 Performance Schema replaces legacy SHOW PROFILE

`SHOW PROFILE` / `SHOW PROFILES` are deprecated in MySQL 8.4. Use Performance Schema for current statement, stage and wait data. Consumers and instruments must be enabled appropriately; history buffers are finite, instrumentation overhead depends on configuration. Verify privileges and configuration first.

```sql
-- Statement digests: picosecond timers / 1e9 = milliseconds.
SELECT DIGEST_TEXT, COUNT_STAR,
       SUM_TIMER_WAIT / 1000000000 AS total_ms,
       AVG_TIMER_WAIT / 1000000000 AS avg_ms,
       SUM_ROWS_EXAMINED, SUM_ROWS_SENT,
       SUM_CREATED_TMP_DISK_TABLES, SUM_NO_INDEX_USED
FROM performance_schema.events_statements_summary_by_digest
WHERE DIGEST IS NOT NULL
ORDER BY SUM_TIMER_WAIT DESC LIMIT 20;

-- Recent completed statements if history_long is enabled.
SELECT THREAD_ID, EVENT_ID, SQL_TEXT,
       TIMER_WAIT/1000000000 AS duration_ms,
       LOCK_TIME/1000000000 AS lock_ms,
       ROWS_EXAMINED, ROWS_SENT, CREATED_TMP_DISK_TABLES
FROM performance_schema.events_statements_history_long
WHERE SQL_TEXT IS NOT NULL
ORDER BY TIMER_START DESC LIMIT 20;

-- Stages nested under a specific statement event (replace IDs).
SELECT EVENT_NAME, TIMER_WAIT/1000000000 AS duration_ms
FROM performance_schema.events_stages_history_long
WHERE THREAD_ID=123 AND NESTING_EVENT_ID=456
  AND NESTING_EVENT_TYPE='STATEMENT'
ORDER BY EVENT_ID;

-- Current row-lock dependency information
SELECT * FROM performance_schema.data_lock_waits;
```

`LOCK_TIME` alone is not a complete measure of all lock waiting. Join `data_lock_waits` to `data_locks` and thread/session metadata for row locks; inspect `metadata_locks` for metadata locking. Stage names such as executing or sending data are broad, not a precise network attribution. Performance Schema file/table IO summary counters are aggregated; correlate to a thread and interval where possible. The `sys` schema supplies convenience views including statement analysis and lock waits. Slow-query log gives statement duration and rows examined but not full operator execution counters.

### 10.3 Optimizer Trace

```sql
-- Session-scoped diagnostic, bounded lab query.
SET optimizer_trace='enabled=on';
SELECT order_id FROM orders WHERE status='completed'
AND created_at >= '2026-09-05' LIMIT 10;
SELECT TRACE, MISSING_BYTES_BEYOND_MAX_MEM_SIZE
FROM information_schema.OPTIMIZER_TRACE;
SET optimizer_trace='enabled=off';
```

Inspect alternative access paths, considered join orders, estimates and rejected choices. Trace explains optimizer reasoning, not actual wait or IO measurements. The LIMIT changes optimization; use the exact query shape for the production investigation in a safe environment. Trace can truncate; check missing bytes. Do not enable broadly.

### 10.4 MariaDB differences

```sql
ANALYZE FORMAT=JSON
SELECT order_id FROM orders WHERE status='completed'
AND created_at >= '2026-09-05';
```

MariaDB `ANALYZE` executes the statement and augments explain with runtime values. `r_rows` is actual average read per execution for relevant nodes, `r_filtered` actual filtered percentage, `r_loops` execution count, `r_total_time_ms` total measured time for the relevant node; do not multiply an already-total value by loops. Exact fields and InnoDB engine statistics depend on version. MariaDB is not interchangeable with MySQL for optimizer syntax, join algorithms, instrumentation and statistics.

**Latency connection:** Rows examined vs rows sent and temp-disk counts help detect amplification in digests. Compare interval deltas and sampled actual plans; don't infer exact p99 from averages.

## 11 — Oracle and SQLite: the same principles, different interfaces

### 11.1 Oracle: estimated plan versus actual cursor

```sql
EXPLAIN PLAN FOR
SELECT order_id FROM orders WHERE status='completed'
AND created_at >= DATE '2026-09-05';
SELECT * FROM TABLE(DBMS_XPLAN.DISPLAY());

-- Execute and fully fetch the target statement in the same session.
SELECT /*+ gather_plan_statistics */ order_id FROM orders
WHERE status='completed' AND created_at >= DATE '2026-09-05';
SELECT * FROM TABLE(DBMS_XPLAN.DISPLAY_CURSOR(NULL,NULL,
    'ALLSTATS LAST +PREDICATE +ALIAS +PEEKED_BINDS'));
```

Use the explicit SQL_ID and child cursor number when the client executes intervening statements or multiple child cursors exist. Runtime rows require collected plan statistics (`gather_plan_statistics` or appropriate session `statistics_level`); `EXPLAIN PLAN` writes plan information to a plan table and may not reproduce a previously executed child cursor. Partial fetch changes observed rows. The plan hash is useful but not a complete identity of all predicates/settings. Required catalog privileges differ by deployment.

```text
Id Operation                      Starts E-Rows A-Rows  A-Time       Buffers
 0 SELECT STATEMENT                     1         600K  00:00:06.20   620K
 1  NESTED LOOPS                        1   1200  600K  00:00:06.20   620K
 2   TABLE ACCESS BY INDEX ROWID        1    300  150K  00:00:00.50   8200
 3    INDEX RANGE SCAN                  1   200K  200K  00:00:00.32   1100
 4   TABLE ACCESS BY INDEX ROWID   150000      4  600K  00:00:04.50   611K
 5    INDEX RANGE SCAN             150000     10 1500K  00:00:03.00   450K
```

Illustrative rows and times, not exact output from Oracle. Starts = number of invocations; E-Rows is usually per start and A-Rows cumulative, so compare `E-Rows × Starts` to A-Rows when appropriate. A-Time is cumulative measured time, not per-start time. Buffers are logical accesses, not unique pages. Access predicates define search access; filter predicates reject rows. For sort/hash workareas, inspect memory columns (e.g. OMem, 1Mem, Used-Mem where available) and temp indicators. `V$SQL_WORKAREA` and active workareas help investigate spills.

```sql
-- Requires appropriate dynamic performance view privileges.
SELECT sql_id, child_number, plan_hash_value, executions,
       elapsed_time/1000 AS elapsed_ms_total,
       cpu_time/1000 AS cpu_ms_total, buffer_gets, disk_reads,
       rows_processed
FROM v$sql
WHERE executions > 0
ORDER BY elapsed_time DESC FETCH FIRST 20 ROWS ONLY;

SELECT sid, serial#, sql_id, event, wait_class, state,
       blocking_session, seconds_in_wait
FROM v$session WHERE type='USER' AND status='ACTIVE';
```

V$SQL is shared pool history, not durable full history. For RAC consider instance-specific scope and GV$ views. Real-Time SQL Monitor gives detailed long-running/parallel activity with required privileges and licensing. AWR/ASH and SQL tuning features have edition and management-pack licensing restrictions; verify your entitlement before use. Do not enable licensed features just to run a lab. Inspect bind peeking, child cursors and adaptive cursor sharing when the same SQL ID has multiple performance profiles.

### 11.2 SQLite: query plan, bytecode and scan statistics

```sql
EXPLAIN QUERY PLAN
SELECT order_id FROM orders WHERE status='completed'
AND created_at >= '2026-09-05';

EXPLAIN
SELECT order_id FROM orders WHERE status='completed'
AND created_at >= '2026-09-05';
```

EQP is a high-level access strategy, EXPLAIN exposes virtual-machine bytecode; neither executes the ordinary query to collect actual node timing. In the CLI, `.eqp on` displays plan with query execution; `.timer on` reports elapsed/CPU time; `.scanstats on` or `.scanstats est` is available in builds with statement scan-status support. `.stats on` can display VM steps, cache and memory counters. APIs such as `sqlite3_stmt_scanstatus_v2` and `sqlite3_stmt_status` expose supported runtime counters; `sqlite3_trace_v2` with SQLITE_TRACE_PROFILE can report statement timing. Output formatting is not a stable programmatic contract across releases.

```text
SCAN orders                                    -- full scan
SEARCH orders USING INDEX ix_orders_status_date (status=? AND created_at>?)
SEARCH orders USING COVERING INDEX ...          -- table row not needed
USE TEMP B-TREE FOR ORDER BY                    -- extra ordering structure
```

SQLite joins are nested scans; outer loops appear before inner loops in EQP. Automatic indexes can be helpful but indicate a recurring need worth evaluating for persistent indexes. Scanstatus reports cycles, loops, visited/output metrics depending on build and output mode; inspect scope before multiplying. SQLite `ANALYZE` collects optimizer stats; `PRAGMA optimize` may selectively update statistics, with behavior depending on release. WAL mode can improve reader/writer coexistence but SQLite still permits only one writer at a time per database; busy/lock timeouts and transactions may dominate latency. No server Query Store equivalent exists: capture application traces and statement metrics.

**Latency connection:** Oracle cursor variability, workarea sizing and concurrent waits can matter more than operator names. SQLite file locking, journal mode and large transactions can dominate tails even with efficient plans.

## 12 — Parallel, batch and distributed execution

```text
             coordinator / Gather
                  ^      ^      ^
               worker1 worker2 worker3
                  ^      ^      ^
                partitioned scan / exchange / repartition
```

Parallel execution reduces wall time only if CPU, IO and work distribution permit it. CPU summed across workers may exceed elapsed time. Worker count (DOP) is not a multiplier you can apply to every counter. Examine planned versus launched workers, maximum per-worker rows versus mean, exchange keys, blocking and memory. Example: 8 workers process [1M,1M,1M,1M,1M,1M,1M,9M] rows. Total 16M, mean 2M, max/mean 4.5. Completion may be dominated by the hot partition, even if total work is reasonable. A popular product in the reviews join can create skew when repartitioned on product_id.

SQL Server batch mode processes vectors of rows and may reduce CPU per row; it is not equivalent to parallelism. Columnstore segment elimination can reduce reads, but inspect rowgroups and actual execution mode. PostgreSQL parallel-aware operators divide work and Gather combines it. MySQL standard InnoDB query parallelism does not match the SQL Server or PostgreSQL worker model for arbitrary queries. Oracle PX distribution and coordinator operations require interpreting per-process statistics.

Distributed SQL adds network, remote reads, locality, scheduling, shuffles and retries. A local index seek may be a remote RPC, and nested loops can cause repeated RPCs. Use engine-specific distributed explain/profile (e.g. CockroachDB EXPLAIN ANALYZE variants) plus tracing. Identify scan bytes, rows sent across nodes, exchange partition keys, remote execution, retries and critical-path stages. Avoid comparing local page counters to network bytes. In a distributed hash join, broadcasting a genuinely small dimension (categories) may be cheaper than shuffling both large facts; broadcasting a misestimated large relation can be disastrous. Exact choices depend on engine and distribution.

**Latency connection:** The slowest worker or remote node can determine query tail. More workers may increase contention and p99 when the workload is already saturated.

## 13 — Production regression investigation and verification

### 13.1 Runbook

```text
1 Capture symptom, interval, query identity and parameter classes
2 Decide: one query slow, entire system slow, or both?
3 Capture estimated/actual plan safely; collect live waits and workload history
4 Normalize rows/starts/units; trace cardinality and resource hotspots
5 Classify root cause and state a falsifiable hypothesis
6 Test one change at a time with equivalent inputs/results
7 Compare repeated measurements under representative concurrency
8 Roll out gradually, monitor, and keep rollback available
```

Start with user impact. A 200 ms query running 100,000 times/day can consume more capacity than a 60-second query running once. Separate high total CPU/IO from high individual latency and high-frequency small queries. Historical plan IDs, query hashes/digests and deployment times help detect changes; identity is not necessarily stable across engines or environments. Correlate server telemetry with application traces; pool acquisition and retry delay are invisible in many SQL profiles.

| Finding | Hypothesis | Falsification / experiment |
|---|---|---|
| E rows small, A rows huge | wrong cardinality chose loops | target stats or custom bind plan; compare starts and IO |
| Accurate estimates, huge join output | actual many-to-many work | check grain; preaggregate preserving semantics |
| Slow elapsed, small CPU/reads | wait or client bottleneck | observe same-session waits and fetch times |
| High CPU, small physical reads | cached excessive work/expression | reduce reads/rows; inspect CPU profile |
| Spills despite same shape | grant or data volume issue | compare actual rows, grant, temp metrics, concurrency |
| Same query varies by bind | skew / plan sensitivity | compare rare, typical, common values |
| Good isolated run, bad load | resource contention/queueing | controlled concurrent replay and wait deltas |
| Many remote reads | data locality / shuffle | inspect distributed plan exchange sizes |

### 13.2 Measurement protocol

Freeze data snapshot, query parameters, timezone, isolation, projected columns and result semantics. Record engine/version, configuration, indexes and stats. Warm up if that is representative; separately measure cold-ish runs in an isolated environment without flushing production caches. Randomize or alternate baseline/candidate order if practical. Measure non-instrumented runtime as well as instrumented plans. Repeat enough times for the desired confidence and use representative load. Report count, median, p95, p99, throughput, errors, CPU, IO, memory and temp usage. Tail metrics need sufficient samples: with 10 runs, a p99 is effectively the max or an interpolation, not robust evidence. Never average percentiles from independent intervals without the underlying distributions.

Example acceptance criteria (illustrative business target, not universal): p95 < 1.5 s, p99 < 3 s at 30 concurrent readers, 0 result differences for semantics-preserving changes, 0 additional errors, no material regression in write throughput and no increase in resource queuing. Compare absolute and relative values, confidence and side effects. Keep a revert script for schema/index/setting changes; a forced plan is a mitigation, not proof of root cause.

### 13.3 Incident evidence template

```text
Incident / query identity:
Engine version / DB / compatibility / plan identifier:
Time range / timezone / sample count / parameter classes:
Expected business semantics and result validation:
Observed baseline p50 / p95 / p99 / throughput:
Estimated and actual plan artifacts (redacted):
First important estimate divergence / row-amplification node:
Resource evidence (CPU / reads / temp / grant / workers):
Wait evidence / blocking chain / client fetch:
Hypothesis and alternate explanations:
Change / test conditions / rollback:
After metrics / correctness / write-workload impact:
Decision / owner / monitoring window:
```

**Latency connection:** Diagnose the cause of slow tails, not just lower the average. A faster query that exhausts memory under production concurrency is not an improvement.

## 14 — Full worked investigation: the six-table anchor

All numbers below are synthetic, designed to demonstrate consistent row counts rather than benchmark any engine. Assume the 150,000 selected users own 600,000 qualifying orders, all of whose 1.8M items pass publication and category matches. Assume those items have a weighted average of 40 reviews per item's product. In real data, measure each stage and account for absent reviews and skew.

### 14.1 Baseline plan and row funnel

```text
Limit (5)
  Top-N Sort (1,240 candidates)
    Group aggregate + HAVING (72M input -> 3,500 groups -> 1,240)
      Sort for grouping/distinct (72M input; possible spill)
        Hash Join on product_id (72M)
          Hash Join on category_id (1.8M)
            Hash Join on product_id (1.8M)
              Nested Loop on order_id (1.8M)
                Nested Loop on user_id (600K)
                  Filtered users (E=300, A=150K)
                  orders lookup (A=4/start, starts=150K)
                order_items lookup (A=3/start, starts=600K)
              published products (400K assumed)
            categories (5K)
          reviews (20M)
```

This is a pedagogical physical tree, not literal output from a specific engine. An optimizer might reorder or aggregate differently. The five joins have distinct potential issues: users→orders (underestimated starts), orders→items (600K repeated probes), items→products (hash build/filter), products→categories (small dimension), items→reviews (massive fan-out). Output rows and actual algorithm must be captured, not predicted from SQL text.

### 14.2 Evidence and competing hypotheses

| Stage | Estimate | Actual | Interpretation |
|---|---:|---:|---|
| users after filter | 300 | 150K | 500x underestimate |
| users-orders | 1,200 | 600K | inherited error |
| joined items before reviews | 3,600 | 1.8M | inherited error |
| reviews output | 144K | 72M | large actual fan-out; 500x inherited |
| groups before HAVING | 1,000 | 3,500 | group estimate error smaller than row-work error |

Baseline symptoms might include nested-loop repetition, temp spill and high CPU. If a live request waits on a lock, however, these plan issues do not prove current elapsed time is dominated by them. Capture waits first during the incident.

Step A: validate filtered user population, compare single and combined predicate selectivity, inspect stats dates. Update targeted stats where appropriate. Test whether optimizer selects a cheaper join strategy; do not force hash joins as the default solution. Step B: compare residual filtering and inner reads; evaluate `(user_id,status,created_at)` orders index and `(order_id,product_id)` items coverage. Step C: establish intended business grain before reducing fan-out. The review join duplicates item revenue by review count, and weights AVG by purchased item count. Separate result-preserving optimization from correction.

### 14.3 Result-preserving rewrite (PostgreSQL example)

Preaggregate reviews per product, retaining `COUNT(*)` for the revenue multiplier, `COUNT(rating)` and `SUM(rating)` for the weighted mean. Reviews with NULL ratings still multiply revenue but don't contribute to AVG denominator. Products with no reviews remain excluded by the inner join. Use exact numeric arithmetic and adequate precision. For approximate floating ratings, compare tolerances; rearranged arithmetic can round differently.

```sql
WITH review_totals AS (
    SELECT product_id, COUNT(*) AS n_reviews,
           COUNT(rating) AS n_ratings,
           SUM(rating::numeric) AS rating_sum
    FROM reviews GROUP BY product_id
)
SELECT c.name AS category_name,
       COUNT(DISTINCT o.user_id) AS unique_buyers,
       SUM(oi.quantity::numeric * oi.unit_price * rt.n_reviews) AS total_revenue,
       SUM(rt.rating_sum) / NULLIF(SUM(rt.n_ratings),0) AS avg_rating,
       COUNT(DISTINCT oi.product_id) AS products_sold
FROM order_items oi
JOIN orders o ON oi.order_id=o.order_id
JOIN users u ON o.user_id=u.user_id
JOIN products p ON oi.product_id=p.product_id
JOIN categories c ON p.category_id=c.category_id
JOIN review_totals rt ON rt.product_id=oi.product_id
WHERE o.status='completed'
  AND o.created_at >= TIMESTAMP '2026-09-05'
  AND u.tier IN ('premium','enterprise')
  AND u.country_code IN ('SG','MY')
  AND p.is_published=TRUE
GROUP BY c.category_id,c.name
HAVING SUM(rt.rating_sum)/NULLIF(SUM(rt.n_ratings),0)>4.0
ORDER BY total_revenue DESC LIMIT 5;
```

Compare against baseline with the SAME fixed cutoff and appropriate arithmetic types. This preserves mathematical metrics, including inflated revenue, not necessarily overflow behavior, tie ordering or floating-point rounding. Review aggregation may scan all 20M reviews; restrict it to relevant distinct products if selective and measure the extra work. The final join now emits at most 1.8M rows if review_totals is unique per product; distinct aggregates still have cost. This is an algebraic improvement hypothesis, not a guaranteed elapsed-time speedup.

```text
BEFORE: 1.8M qualifying items x weighted 40 reviews = 72M join rows
AFTER:  20M reviews -> <=500K product aggregates
        1.8M qualifying items join <=500K unique products -> <=1.8M rows
```

### 14.4 Corrected business metrics (different semantics)

Define sales at item grain, ratings at review grain for eligible sold products, including sales of products without reviews in sales totals. Category average is review-weighted across eligible products, not item-weighted. A category with no non-null rating fails the original >4 condition. If business wants product-weighted averages, use a different explicit definition. This is one proposed metric contract, requiring stakeholder approval.

```sql
WITH sales_items AS (
    SELECT p.category_id, oi.product_id, o.user_id,
           oi.quantity::numeric * oi.unit_price AS revenue
    FROM order_items oi
    JOIN orders o ON o.order_id=oi.order_id
    JOIN users u ON u.user_id=o.user_id
    JOIN products p ON p.product_id=oi.product_id
    WHERE o.status='completed'
      AND o.created_at >= TIMESTAMP '2026-09-05'
      AND u.tier IN ('premium','enterprise')
      AND u.country_code IN ('SG','MY') AND p.is_published=TRUE
), sales AS (
    SELECT category_id, COUNT(DISTINCT user_id) AS unique_buyers,
           SUM(revenue) AS total_revenue,
           COUNT(DISTINCT product_id) AS products_sold
    FROM sales_items GROUP BY category_id
), sold_products AS (
    SELECT DISTINCT category_id, product_id FROM sales_items
), ratings AS (
    SELECT sp.category_id, AVG(r.rating::numeric) AS avg_rating
    FROM sold_products sp JOIN reviews r ON r.product_id=sp.product_id
    GROUP BY sp.category_id
)
SELECT c.name AS category_name, s.unique_buyers, s.total_revenue,
       r.avg_rating, s.products_sold
FROM sales s JOIN categories c ON c.category_id=s.category_id
JOIN ratings r ON r.category_id=s.category_id
WHERE r.avg_rating>4.0
ORDER BY s.total_revenue DESC, c.category_id LIMIT 5;
```

A materialized sales_items intermediate may be useful or expensive; inspect actual plan. For the correctness-changing version validate independently against item-level totals and review-level averages, not equality to the flawed original. Include products with no reviews, null ratings, repeated items, multiple products in a category, ties and multiple buyers in tests.

### 14.5 Candidate index experiments

PostgreSQL example (do not blindly create all candidates):

```sql
CREATE INDEX ix_users_country_tier ON users(country_code,tier) INCLUDE(user_id);
CREATE INDEX ix_orders_user_status_date ON orders(user_id,status,created_at) INCLUDE(order_id);
CREATE INDEX ix_items_order_product ON order_items(order_id,product_id) INCLUDE(quantity,unit_price);
CREATE INDEX ix_reviews_product ON reviews(product_id) INCLUDE(rating);
```

For SQL Server use analogous INCLUDE syntax with schema qualification and account for implicit clustering keys. For MySQL, use composite keys with needed payload columns only when appropriate; no SQL Server-style INCLUDE. PostgreSQL partial index for completed orders may help if that status is sufficiently selective and predicate implication is recognized. Index-only scans depend on visibility maps in PostgreSQL. Broad review preaggregation may prefer a sequential scan. Measure write overhead and deployment locking before rollout.

### 14.6 Validation table (hypothetical values)

| Metric | Baseline | Stats/access correction | Result-preserving preaggregation |
|---|---:|---:|---:|
| peak join output | 72M | 72M | 1.8M |
| execution p50 | 40 s | 29 s | 5 s |
| execution p95 | 65 s | 45 s | 9 s |
| execution p99 | 100 s | 76 s | 15 s |
| temp IO | large | large | lower; measure |
| result equivalence | reference | required | required |

These numbers are invented only to demonstrate reporting and are not measured performance or promises. Actual plans may differ substantially. Verify the entire result set before LIMIT with deterministic order and exact arithmetic when possible. `EXCEPT ALL` in PostgreSQL or a multiset-aware comparison of grouped rows can detect differences (not universally supported in all engines). Then retest application latency and production-sized concurrency. The business-corrected query needs a separate acceptance test and baseline because results intentionally differ.

**Latency connection:** Reducing intermediate rows can reduce CPU, memory and temp pressure simultaneously. Correctness is the first acceptance criterion; elapsed time alone is insufficient.

## 15 — Hands-on laboratories and study sequence

Use isolated databases, matching engine versions and controlled limits. The production row counts are a mental model, not a requirement to load hundreds of millions of rows. For synthetic labs preserve distributions, correlations and selectivity; smaller data can change plan choices. The SQLite appendix contains one runnable measured example. Other labs are procedures, not claims of execution in this environment.

| Lab | Reproduction | Inspect | Success criterion |
|---|---|---|---|
| 1. Capture | run selective orders query with estimated and actual commands | estimated vs runtime rows | explain what actually ran |
| 2. Access amplification | omit then add appropriate date/status index | scan/seek, rows read, IO | compare equivalent result sets |
| 3. Residual predicate | use `(user_id)` only vs user/status/date index | inner rows read/output | quantify residual cost |
| 4. Covering | project order_id, total_amount with and without coverage | lookup/heap fetch, reads | demonstrate when cover matters |
| 5. Correlation | concentrate premium users in SG | independent estimate vs joint actual | identify first divergence |
| 6. Skew | compare rare and common user_id/status | plans, starts, reads | explain why one strategy may not fit both |
| 7. Join algorithms | vary filtered user population | loops/hash/merge where available | quantify build/probe/output cost |
| 8. Spill | controlled memory/session and large distinct aggregate | temp IO, grant/batches | prove spill, test row reduction first |
| 9. Blocking | two sessions with open transaction and competing update | wait type, blocker ID | locate head blocker, rollback both |
| 10. Parallel skew | uneven popular products and parallel group/join | worker output distribution | calculate max/mean skew |
| 11. Regression | alter data distribution or remove candidate index in lab | historical plan/runtime delta | identify cause, reversible change |
| 12. Full anchor | compare baseline and two rewritten forms | grain, row funnel, runtime | validate correct metric definitions |

### Lab 9 — Two-session blocking, concrete SQL

SQL Server session A:
```sql
BEGIN TRAN;
UPDATE dbo.orders SET status='completed' WHERE order_id=42;
-- Keep open briefly in lab only; then ROLLBACK in this session.
```
SQL Server session B:
```sql
SET LOCK_TIMEOUT 5000;
BEGIN TRAN;
UPDATE dbo.orders SET status='completed' WHERE order_id=42;
IF @@TRANCOUNT > 0 ROLLBACK;
SET LOCK_TIMEOUT -1;
```
Observe `sys.dm_exec_requests` from a third connection before timeout. Ensure order 42 exists; use disposable data and rollback session A promptly. Session B could succeed if A releases early; use explicit transaction and rollback if preserving data. For PostgreSQL use `BEGIN; SET LOCAL lock_timeout='5s'; UPDATE ...; ROLLBACK;` in the competing session and `pg_blocking_pids` in observer. A timeout aborts the PostgreSQL transaction until rollback. MySQL uses `innodb_lock_wait_timeout` for InnoDB row locks (restore prior session value), and an explicit rollback on both connections. The statement can be blocked despite an ideal indexed access path.

### Lab 8 — Spill experiment, PostgreSQL

```sql
BEGIN;
SET LOCAL work_mem='1MB';
EXPLAIN (ANALYZE,BUFFERS)
SELECT product_id, COUNT(DISTINCT order_id)
FROM order_items GROUP BY product_id;
ROLLBACK;
```
Repeat with a carefully chosen higher session-local budget on bounded data. Sorting may be avoided by an existing index; if no spill occurs, report that result rather than forcing an artificial conclusion. Compare with a narrower or preaggregated equivalent where valid. For SQL Server inspect `MemoryGrantInfo` and actual spill warnings on the equivalent query; do not arbitrarily lower system memory. MySQL inspect temp counters and actual plans rather than reading `Using filesort` as proof of a spill.

### Self-assessment (answer key)

1. Estimated 10 rows, actual 1,000 rows, loops 2,000 in PostgreSQL. How many actual output rows? **2,000,000 total; local Q-error 100x.**
2. Oracle Starts=2,000, E-Rows=10, A-Rows=20,000. Estimate error? **Approximately 1x if E-Rows is per start. Do not multiply A-Rows.**
3. SQL Server seek returns 100 rows but reads 1M. What next? **Inspect seek versus residual predicates and data types; 10,000x read amplification.**
4. 20 s elapsed, 0.1 s CPU, lock wait for 19 s. First fix? **Investigate blocking transaction, not join tuning.**
5. PostgreSQL Hash Batches=16. Does it prove the query is slow? **It indicates multi-batch hash processing; quantify temp IO, elapsed and memory, then investigate cause.**
6. MySQL Using filesort. Is there a disk spill? **Not established.**
7. Query Store shows higher max duration. Can it give exact p99? **Not from aggregate statistics alone.**
8. Root cost is 20,000. Is that 20 s? **No, optimizer units are not elapsed time.**
9. A plan is 80% estimated cost at a scan, but a repeated inner lookup consumes most measured work. Which matters? **Actual evidence; estimated percentage is not measured time.**
10. Adding an index speeds one query 3x but slows writes 20%. Ship it? **Assess workload objectives and tradeoffs; no universal answer.**
11. The review preaggregation returns the same inflated revenue. Is it correct? **It preserves baseline semantics; business correctness requires separate metric definition.**
12. Parallel CPU = 16s, elapsed = 4s. Contradiction? **No; CPU summed across workers.**

**Study order:** Master chapters 1–7 first. Choose SQL Server as your first deep practical engine if that is your main environment, then PostgreSQL to reinforce loop and buffer semantics, then MySQL/MariaDB, Oracle and SQLite. Complete each lab with a written evidence sheet before proceeding to production diagnostics. Do not learn by memorizing green/red operator icons.

## 16 — Reference sheet: translate the concepts, not the numbers

| Concept | SQL Server | PostgreSQL | MySQL/MariaDB | Oracle | SQLite |
|---|---|---|---|---|---|
| estimated plan | SHOWPLAN_XML | EXPLAIN | EXPLAIN | EXPLAIN PLAN | EQP |
| observed execution | STATISTICS XML | EXPLAIN ANALYZE | EXPLAIN ANALYZE / ANALYZE JSON | DISPLAY_CURSOR ALLSTATS LAST | scanstats if built |
| rows per invocation | estimated rows per execution | rows with loops | iterator rows/loops / r_rows | E-Rows | scanstatus est (where supported) |
| repeat count | Actual Executions | loops | loops / r_loops | Starts | loops |
| rows touched | Actual Rows Read | output+filter/recheck where available | rows examined / iterator inputs | row source A-Rows, child counters | rows visited |
| buffer/IO | STATISTICS IO | BUFFERS | Performance Schema | Buffers/Reads | .stats / APIs |
| spill | actual warnings | external sort, hash batches, temp | temp counters, runtime instrumentation | workarea stats/temp | temp B-tree + runtime IO |
| historical | Query Store | pg_stat_statements | digest summaries | V$SQL / licensed historical features | application metrics |
| waits | DMVs, Query Store | pg_stat_activity | Performance Schema | V$SESSION | app/locking telemetry |

### Red flags and green flags

| Red flag | Check before acting |
|---|---|
| 100x+ estimate mismatch | compare comparable per-start/total scopes |
| high-loop inner lookup | total reads and row counts, cache behavior |
| high read/output ratio | selectivity, residual, result size |
| spill | actual rows, width, grants, memory and concurrency |
| huge intermediate result | legitimate many-to-many or grain error? |
| high elapsed/low CPU | waits, locks, network, client fetch |
| plan changed after deployment | stats, parameter values, schema/settings |
| high estimated cost % | replace with runtime evidence |

Green flags: stable result semantics; bounded input and output; accurate estimates at strategy-critical nodes; low unnecessary read/repeated work; reasonable memory and temp usage for workload; balanced workers; predictable latency under concurrent representative load. None is mandatory in isolation.

**Ten-minute investigation:** capture query and bind values → compare plan/history → inspect active waits → normalize rows and starts → trace first divergence and fan-out → identify expensive resource work → propose one change → test results and runtime → monitor tail and write impact → document and rollback if needed.

### Official documentation for further study

- PostgreSQL 18: [EXPLAIN](https://www.postgresql.org/docs/18/sql-explain.html), [Using EXPLAIN](https://www.postgresql.org/docs/18/using-explain.html), [Monitoring statistics](https://www.postgresql.org/docs/18/monitoring-stats.html), [pg_stat_statements](https://www.postgresql.org/docs/18/pgstatstatements.html), [auto_explain](https://www.postgresql.org/docs/18/auto-explain.html).
- Microsoft: [STATISTICS XML](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-statistics-xml-transact-sql), [SHOWPLAN_XML](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-showplan-xml-transact-sql), [Query profiling infrastructure](https://learn.microsoft.com/en-us/sql/relational-databases/performance/query-profiling-infrastructure), [Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store), [Memory grants](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/troubleshoot-memory-grant-issues), [Slow queries](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/troubleshoot-slow-running-queries).
- MySQL 8.4: [EXPLAIN](https://dev.mysql.com/doc/refman/8.4/en/explain.html), [Output fields](https://dev.mysql.com/doc/refman/8.4/en/explain-output.html), [Performance Schema](https://dev.mysql.com/doc/refman/8.4/en/performance-schema.html), [Query profiling](https://dev.mysql.com/doc/refman/8.4/en/performance-schema-query-profiling.html), [SHOW PROFILE deprecation](https://dev.mysql.com/doc/refman/8.4/en/show-profile.html).
- MariaDB: [ANALYZE FORMAT=JSON](https://mariadb.com/docs/server/reference/sql-statements/administrative-sql-statements/analyze-and-explain-statements/analyze-format-json).
- Oracle 19c: [DBMS_XPLAN](https://docs.oracle.com/en/database/oracle/oracle-database/19/arpls/DBMS_XPLAN.html), [SQL Monitor licensing context](https://docs.oracle.com/en/database/oracle/oracle-database/18/tgsql/monitoring-database-operations.html) (consult applicable licensing guide for your deployment).
- SQLite: [EXPLAIN](https://www.sqlite.org/lang_explain.html), [Query profiling](https://www2.sqlite.org/profile.html), [ANALYZE](https://sqlite.org/lang_analyze.html).

Read the documentation matching the installed version, not merely the latest version. The above official references support tool behavior; the illustrative scenarios and proposed investigation methods are original teaching examples.


## Appendix A — Executed SQLite access-path lab

The following small lab was actually executed using Python's SQLite 3.46.1 in an in-memory database. It uses the orders table from the reference schema. This is an isolated warm-cache microbenchmark, not a disk, concurrency or production benchmark. Twenty measured executions per configuration after one warm-up, sequential baseline then indexed variant, result count asserted identical. Index build and ANALYZE time excluded. The intentionally selective synthetic distribution is not intended to represent production.

```python
import sqlite3, time, statistics
c = sqlite3.connect(':memory:')
c.execute('CREATE TABLE orders(order_id INTEGER PRIMARY KEY,user_id INTEGER,status TEXT,total_amount NUMERIC,created_at TEXT,shipped_at TEXT)')
c.executemany('INSERT INTO orders VALUES(?,?,?,?,?,?)', (
    (i, i % 20000, 'completed' if i % 20 == 0 else 'pending',
     i % 1000, '2026-11-01' if i % 101 == 0 else '2025-01-01', None)
    for i in range(1, 200001)))
c.commit()
q = "SELECT COUNT(*) FROM orders WHERE status='completed' AND created_at >= '2026-09-05'"
def measure():
    plan = c.execute('EXPLAIN QUERY PLAN ' + q).fetchall()
    expected = c.execute(q).fetchone()[0]
    times = []
    for _ in range(20):
        start = time.perf_counter()
        result = c.execute(q).fetchone()[0]
        times.append((time.perf_counter() - start) * 1000)
        assert result == expected
    return plan, expected, statistics.median(times), min(times), max(times)
a = measure()
c.execute('CREATE INDEX ix_orders_status_date ON orders(status,created_at)')
c.execute('ANALYZE')
b = measure()
assert a[1] == b[1]
print(a, b)
```

Observed plan before:

```text
[(3, 0, 0, 'SCAN orders')]
```

Observed plan after:

```text
[(3, 0, 0, 'SEARCH orders USING COVERING INDEX ix_orders_status_date (status=? AND created_at>?)')]
```

| Actual observation | Before | After |
|---|---:|---:|
| result count | 99 | 99 |
| median wall time (ms) | 7.0786 | 0.0045 |
| min (ms) | 6.9519 | 0.0044 |
| max (ms) | 8.7909 | 0.0064 |

The plan changed from scanning orders to searching a covering composite index with status equality and created_at range. COUNT(*) requires no additional payload. This establishes the access path and measured difference for this fixture, not the precise number of engine page reads or the impact on a concurrent write workload. Run `.scanstats on` in a suitable SQLite CLI build to add operator visit counts; Python's standard sqlite3 module does not expose that instrumentation directly. Repeat on SQL Server, PostgreSQL and MySQL with their capture commands from chapters 8–10 to compare counter semantics, not raw timings across engines.
