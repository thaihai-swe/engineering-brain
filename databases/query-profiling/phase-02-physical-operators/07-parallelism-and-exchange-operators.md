---
status: learning
tags: [databases, query-profiler, physical-operators]
updated: 2026-12
---

# **Lesson 07 — Parallelism, Exchange Operators & Execution Engine Internals**

Phase 2 — Physical Operator Mastery · Database Performance Engineering

In Lessons 01–06, we learned how databases compile queries, retrieve records, combine relations, sort, aggregate, cache and reuse intermediate results.

Now we will investigate how databases distribute those operations across multiple execution workers and CPU cores.

This lesson is particularly important for enterprise database engineering because increasing parallelism can produce very different outcomes:

- A 60-second analytical query becomes a 10-second query.
- A query becomes faster but consumes substantially more CPU.
- Eight workers are allocated, but one performs most of the work.
- A query spends more time synchronizing workers than processing records.
- Parallel sorting and hashing create substantial memory pressure.
- A reporting query causes latency regressions for transactional applications.
- Worker exhaustion prevents otherwise inexpensive queries from executing promptly.

**Parallel execution is not simply about using more CPU cores. It is about distributing work efficiently while controlling synchronization, data movement, memory consumption and concurrency.**

We will continue using SQL Server, PostgreSQL and MySQL with our established e-commerce database.

## **Lesson roadmap**

| Section | Topic                                             |
| ------- | ------------------------------------------------- |
| 01      | Serial versus parallel execution                  |
| 02      | Processes, threads, workers, tasks and schedulers |
| 03      | Degree of Parallelism and MAXDOP                  |
| 04      | How optimisers select parallel plans              |
| 05      | SQL Server Distribute Streams                     |
| 06      | SQL Server Repartition Streams                    |
| 07      | SQL Server Gather Streams                         |
| 08      | Exchange buffering and backpressure               |
| 09      | PostgreSQL Gather and Gather Merge                |
| 10      | Parallel scans                                    |
| 11      | Parallel join algorithms                          |
| 12      | Parallel aggregation                              |
| 13      | Row mode versus batch mode                        |
| 14      | CPU time versus elapsed time                      |
| 15      | Amdahl's Law and parallel speedup                 |
| 16      | Parallel skew                                     |
| 17      | Parallel waits and worker exhaustion              |
| 18      | NUMA and memory locality                          |
| 19      | Parallel memory consumption and spills            |
| 20      | SQL Server complete investigation                 |
| 21      | PostgreSQL complete investigation                 |
| 22      | MySQL execution model and profiling               |
| 23      | Six-table anchor-query investigation              |
| 24      | Before-and-after optimization strategies          |
| 25      | Practical laboratories                            |
| 26      | Production troubleshooting                        |
| 27      | Reference cheat sheet                             |

We will use modern SQL Server, PostgreSQL 18 and MySQL 8.4 InnoDB as our reference platforms. The execution plans and numerical benchmarks are illustrative teaching examples, not captured production measurements.

# **1. Serial versus parallel execution**

## **1.1 What is serial execution?**

In serial query execution, the principal execution pipeline performs its work through a single execution participant.

Consider:

```
SELECT
    status,
    SUM(total_amount) AS total_revenue
FROM orders
GROUP BY status;
```

Our production-scale database contains:

| Table       | Records     |
| ----------- | ----------- |
| users       | 5,000,000   |
| orders      | 50,000,000  |
| order_items | 150,000,000 |
| products    | 500,000     |
| reviews     | 20,000,000  |
| categories  | 5,000       |

A serial implementation may use one execution participant to scan 50 million orders and calculate the aggregate states.

## **1.2 What is parallel execution?**

Parallel execution divides eligible work among multiple participants.

Instead of one worker processing 50 million records, four cooperating workers might each process approximately 12.5 million records.

### **Serial execution versus parallel execution**

Conceptual balanced four-participant execution. Actual work allocation depends on the engine and plan.

The combined results must be logically equivalent to the serial query.

Parallel execution cannot simply run four identical copies of the entire query and concatenate the results. That would produce duplicate or incorrect results.

Each cooperating execution participant must perform an appropriate portion of the work.

## **1.3 Ideal versus actual speedup**

Suppose a serial query requires 40 seconds.

| Execution participants | Ideal elapsed time | Illustrative actual time |
| ---------------------- | ------------------ | ------------------------ |
| 1                      | 40 s               | 40 s                     |
| 2                      | 20 s               | 22 s                     |
| 4                      | 10 s               | 13 s                     |
| 8                      | 5 s                | 8 s                      |
| 16                     | 2.5 s              | 7.5 s                    |
| 32                     | 1.25 s             | 10 s                     |

Ideal executionIllustrative execution

0 s15 s30 s45 s12481632

The actual execution time does not decrease proportionally because parallelism introduces additional work:

- Worker startup and scheduling.
- Data distribution.
- Inter-worker communication.
- Synchronization.
- Memory coordination.
- Serial processing stages.
- CPU cache and memory-bandwidth contention.

At sufficiently high parallelism, these additional costs can outweigh the benefits.

# **2. Processes, threads, workers, tasks and schedulers**

Before learning exchange operators, we must distinguish the different execution resources.

## **2.1 Terminology**

| Term          | Meaning                                                    |
| ------------- | ---------------------------------------------------------- |
| Session       | Logical client connection or execution context             |
| Request       | SQL statement or batch currently executing                 |
| Task          | Unit of execution work                                     |
| Worker        | Execution resource assigned to perform a task              |
| Thread        | Operating-system execution thread                          |
| Process       | Operating-system process with its own execution context    |
| Scheduler     | Mechanism responsible for scheduling runnable work         |
| Logical CPU   | Hardware execution context visible to the operating system |
| Physical core | Physical processor execution core                          |

These concepts are related but not interchangeable.

## **2.2 SQL Server execution architecture**

SQL Server uses SQLOS to manage important aspects of execution scheduling and resource coordination.

Simplified task and worker architecture; not a permanent one-to-one hardware assignment.

A parallel request can create several tasks for different portions of its execution plan.

Each task requires an appropriate worker.

A coordinating participant manages aspects of the parallel execution.

Microsoft distinguishes the degree of parallelism from the total number of workers used by a request.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **2.3 PostgreSQL execution architecture**

PostgreSQL uses a process-oriented architecture.

A client connection normally has a backend process. For eligible parallel queries, PostgreSQL can launch additional background worker processes.

```
Client
   |
Leader backend process
   |
   +-- Parallel worker 0
   |
   +-- Parallel worker 1
   |
   +-- Parallel worker 2
   |
   +-- Parallel worker 3
```

The leader is responsible for receiving worker output and executing applicable upper-plan operations.

It can also participate in the parallel portion of the plan.

Consequently:

```
Workers Launched: 4
```

can correspond to as many as five participating processes, including the leader.

The leader's actual contribution depends on its other responsibilities.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **2.4 MySQL execution architecture**

Standard MySQL 8.4 InnoDB has a different execution model.

It supports concurrent client requests, background storage-engine threads and specialized parallel operations.

However, ordinary SELECT queries do not generally expose arbitrary intra-query exchange-based execution plans equivalent to SQL Server and PostgreSQL.

**SQL Server**

Parallel worker tasks.

**PostgreSQL**

Cooperating processes.

**MySQL**

Concurrent requests and specialized engine parallelism.

We will investigate the MySQL-specific capabilities in detail later rather than inventing equivalents of SQL Server's exchange operators.

# **3. Degree of Parallelism — DOP and MAXDOP**

## **3.1 What is Degree of Parallelism?**

Degree of Parallelism, commonly abbreviated DOP, describes the degree to which an execution plan performs eligible work in parallel.

In SQL Server, a plan executing at DOP 4 can have four cooperating workers in a parallel branch.

However, **DOP 4 does not mean that the entire query uses exactly four worker threads.**

A complex plan can contain multiple parallel branches.

## **3.2 DOP versus total worker allocation**

Consider a simplified row-mode execution plan with three concurrently active parallel branches.

### **DOP 4 with multiple parallel branches**

Conceptual worker-allocation example. Actual reservations depend on plan branches, execution mode and which branches can execute concurrently.

A simplified worker model is:

\\[ W\_{\text{branch}}=DOP\times B \\]

Where \\(B\\) is the number of concurrently active worker groups of that size.

For this example:

\\[ 4\times3=12 \\]

There may also be a coordinating worker.

This explains why a workload with many parallel requests can exhaust the worker pool much sooner than expected.

Inspect actual worker allocation rather than estimating it solely from MAXDOP.

## **3.3 SQL Server MAXDOP configuration**

Inspect the current configuration:

```
SELECT
    name,
    value AS configured_value,
    value_in_use
FROM sys.configurations
WHERE name IN (
    'max degree of parallelism',
    'cost threshold for parallelism',
    'max worker threads'
);
```

Example output:

| Configuration                  | Value in use |
| ------------------------------ | ------------ |
| max degree of parallelism      | 8            |
| cost threshold for parallelism | 50           |
| max worker threads             | 0            |

A `max worker threads` value of zero allows automatic configuration. It does not mean zero workers are available.

### **MAXDOP meanings**

| Value | Interpretation                                                      |
| ----- | ------------------------------------------------------------------- |
| 0     | Allows SQL Server to determine parallelism within applicable limits |
| 1     | Disables ordinary intra-query parallel execution                    |
| 2     | Permits eligible execution up to DOP 2                              |
| 4     | Permits eligible execution up to DOP 4                              |
| 8     | Permits eligible execution up to DOP 8                              |
| 16    | Permits eligible execution up to DOP 16                             |

These are limits, not guarantees that the optimiser selects a parallel plan or that the requested degree is available at runtime.

## **3.4 Configuration scopes**

SQL Server supports parallelism controls at several levels.

| Scope           | Mechanism                                   |
| --------------- | ------------------------------------------- |
| Instance        | Server MAXDOP configuration                 |
| Database        | Database-scoped MAXDOP configuration        |
| Query           | `OPTION (MAXDOP n)`                         |
| Index operation | Index operation MAXDOP option               |
| Workload group  | Resource Governor controls, where supported |
| Query feedback  | Eligible DOP feedback mechanisms            |

Inspect database-scoped settings:

```
SELECT
    name,
    value
FROM sys.database_scoped_configurations
WHERE name = 'MAXDOP';
```

A query-level experiment:

```
SELECT
    status,
    SUM(total_amount) AS total_revenue
FROM dbo.orders
GROUP BY status
OPTION (MAXDOP 4);
```

Repeat with:

```
OPTION (MAXDOP 1);
```

And:

```
OPTION (MAXDOP 8);
```

Replace the final OPTION clause in each execution.

For laboratory experiments, prefer query-level controls rather than modifying the entire server.

## **3.5 PostgreSQL parallel worker configuration**

```
SHOW max_worker_processes;
SHOW max_parallel_workers;
SHOW max_parallel_workers_per_gather;
SHOW parallel_leader_participation;
```

| Setting                          | Purpose                                                      |
| -------------------------------- | ------------------------------------------------------------ |
| max_worker_processes             | Upper limit for applicable background worker processes       |
| max_parallel_workers             | Worker pool limit for parallel operations                    |
| max_parallel_workers_per_gather  | Maximum additional workers for an individual Gather boundary |
| parallel_leader_participation    | Whether the leader can participate in the parallel subtree   |
| max_parallel_maintenance_workers | Worker limit for eligible maintenance operations             |

Example configuration:

```
max_worker_processes:               16
max_parallel_workers:                8
max_parallel_workers_per_gather:     4
parallel_leader_participation:      on
```

One Gather operation can request up to four additional workers under these settings, subject to other restrictions and resource availability.

If several queries request workers simultaneously, some may receive fewer workers than planned.

For a controlled test:

```
BEGIN;

SET LOCAL max_parallel_workers_per_gather = 4;

EXPLAIN (ANALYZE, BUFFERS, VERBOSE, SETTINGS)
SELECT
    status,
    SUM(total_amount)
FROM orders
GROUP BY status;

ROLLBACK;
```

To compare serial execution:

```
SET LOCAL max_parallel_workers_per_gather = 0;
```

PostgreSQL's worker limits interact with one another; increasing only the per-Gather limit may not make more workers available.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **3.6 SQL Server and PostgreSQL are not numerically identical**

| Configuration                        | Meaning                                                    |
| ------------------------------------ | ---------------------------------------------------------- |
| SQL Server MAXDOP 4                  | Up to degree 4 in eligible parallel execution              |
| PostgreSQL workers per Gather 4      | Up to four additional workers, potentially plus the leader |
| MySQL innodb_parallel_read_threads 4 | Specialized storage-engine parallel-read control           |

Do not compare these settings as though they represent identical execution resources.

# **4. How the optimiser selects a parallel execution plan**

## **4.1 Parallelism is a cost-based decision**

The optimiser must compare potential serial and parallel strategies.

A simplified model:

\\[ C\_{\text{parallel}}= C\_{\text{serial portion}} +\frac{C\_{\text{parallelizable portion}}}{P} +C\_{\text{startup}} +C\_{\text{exchange}} +C\_{\text{coordination}} \\]

Where \\(P\\) represents effective execution participants.

Real optimiser cost models are more complicated and do not directly predict elapsed time.

## **4.2 SQL Server cost threshold for parallelism**

The cost threshold for parallelism is a configuration used during plan selection.

Suppose:

```
Cost threshold for parallelism: 50

Candidate serial plan cost:     120
Candidate parallel plan cost:    42
```

SQL Server may consider and select the parallel alternative.

Another query might have:

```
Candidate serial plan cost:      8
```

For that query, parallel alternatives might not be considered under ordinary cost-threshold behavior.

The threshold is based on estimated optimiser cost, not measured seconds or milliseconds. Furthermore, optimisation can sometimes consider parallel plans whose final displayed serial-related cost is below the configured threshold.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **4.3 Parallel-plan selection process**

Simplified SQL Server decision model, not the complete internal optimisation search algorithm.

A parallel plan may not be selected because the query is inexpensive, because an operation restricts parallelism, or because a competing serial strategy has lower estimated cost.

A compiled parallel plan may also execute with fewer workers than expected when resources are unavailable.

## **4.4 PostgreSQL parallel costing**

Relevant settings:

```
SHOW parallel_setup_cost;
SHOW parallel_tuple_cost;
SHOW min_parallel_table_scan_size;
SHOW min_parallel_index_scan_size;
```

| Setting                      | General purpose                                                                     |
| ---------------------------- | ----------------------------------------------------------------------------------- |
| parallel_setup_cost          | Estimated worker startup overhead                                                   |
| parallel_tuple_cost          | Estimated inter-process tuple-transfer overhead                                     |
| min_parallel_table_scan_size | Minimum estimated table data scanned for considering applicable parallel scan paths |
| min_parallel_index_scan_size | Minimum estimated index data scanned for applicable parallel index paths            |

These settings affect planner decisions rather than directly allocating workers.

For experimentation:

```
BEGIN;

SET LOCAL max_parallel_workers_per_gather = 4;
SET LOCAL parallel_setup_cost = 0;
SET LOCAL parallel_tuple_cost = 0;
SET LOCAL min_parallel_table_scan_size = 0;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT SUM(total_amount)
FROM orders;

ROLLBACK;
```

Reducing these costs encourages applicable parallel plans, but does not override parallel-safety restrictions or guarantee that the planner selects the desired plan.

The default costs should not be globally reduced merely because a single query fails to use parallelism.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **4.5 Parallel-safe, restricted and unsafe operations**

PostgreSQL classifies operations according to their ability to participate in parallel execution.

| Classification      | Meaning                                           |
| ------------------- | ------------------------------------------------- |
| Parallel safe       | Can execute within the parallel portion           |
| Parallel restricted | Must execute outside the worker portion           |
| Parallel unsafe     | Prevents parallel query execution when applicable |

User-defined functions, temporary-table access and certain other operations can restrict parallel execution.

For example, a PostgreSQL user-defined function should not be marked `PARALLEL SAFE` merely to obtain a faster plan. Its implementation must genuinely satisfy the relevant safety requirements.

SQL Server also has operations and plan conditions that can require serial execution.

Some restrictions have changed in modern versions. For example, eligible scalar UDF inlining can remove an obstacle to parallel execution.

# **5. SQL Server exchange operators**

Exchange operators are the fundamental communication boundaries in traditional SQL Server parallel execution plans.

In graphical plans, they commonly appear as `Parallelism` operators with one of three logical operations.

| Exchange operator   | Stream transformation                    |
| ------------------- | ---------------------------------------- |
| Distribute Streams  | One stream → multiple streams            |
| Repartition Streams | Multiple streams → redistributed streams |
| Gather Streams      | Multiple streams → one stream            |

These are not ordinary joins.

They transport and coordinate data between execution participants.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **5.1 Understand the parallel region**

A simplified parallel SQL Server execution plan:

```
SELECT
  |
Gather Streams
  |
Global Aggregate
  |
Repartition Streams
  |
Local Aggregate
  |
Parallel Index Scan
```

Reading from the bottom:

1. Eligible data-access work is divided among workers.
2. Workers perform applicable local calculations.
3. Repartitioning can bring related keys together.
4. Final results are gathered into a consumer stream.

Not every parallel plan contains all three exchange types.

The structure depends on the required distribution, ordering, execution mode and relational operations.

# **6. Distribute Streams — deep dive**

## **6.1 What Distribute Streams does**

Distribute Streams receives a single input stream and distributes its records across multiple output streams.

In this example, eight records are distributed to four workers.

Different exchange strategies can distribute records according to different requirements.

## **6.2 Common distribution concepts**

| Distribution | Conceptual behavior                                                  |
| ------------ | -------------------------------------------------------------------- |
| Round robin  | Spread records across destinations                                   |
| Hash         | Use a hash of partition keys to determine a destination              |
| Broadcast    | Replicate each input record to all applicable destinations           |
| Demand-based | Route work according to available consumers or applicable demand     |
| Range        | Route ordered-key ranges to appropriate destinations where supported |

Not every distribution type is available for every exchange operator or engine.

Inspect the actual plan's partitioning properties rather than assuming all exchanges use round robin.

## **6.3 Broadcast distribution**

Suppose a dimension relation contains only 5,000 categories.

Broadcasting those rows to four participants would produce:

\\[ 5,000\times4=20,000 \\]

delivered row copies.

That additional data movement might be cheaper than redistributing a 50-million-row fact relation.

However, broadcasting a large relation can create significant duplication of memory and communication work.

Do not assume that a broadcast of a small input is inherently harmful.

The complete join architecture determines whether it is beneficial.

# **7. Repartition Streams — deep dive**

Repartition Streams is particularly important for parallel Hash Join and grouped aggregation.

## **7.1 Why repartitioning is needed**

Suppose four workers have scanned orders independently.

Orders belonging to user 101 might appear on several different workers.

For a partitioned user-level join or aggregate, the engine may need to ensure that all records with the same relevant key reach the appropriate destination worker.

Conceptually:

\\[ \text{Destination}=h(\text{user\\\_id})\bmod P \\]

The actual engine's hash and partitioning mechanisms are more sophisticated.

## **7.2 Internal repartitioning diagram**

### **Redistributing rows by user_id**

All records associated with user 101 reach the same destination.

That makes it possible for that destination to perform applicable matching or grouping operations without consulting every other worker.

## **7.3 Interactive hash repartition simulator**

### **Hash repartitioning by user_id**

2 workers4 workers8 workers

Introduce a frequently repeated user ID

Input keys

101

102

103

104

105

106

107

108

109

110

111

112

Destination = user_id modulo worker count

Worker 1

3 rows

Worker 2

3 rows

Worker 3

3 rows

Worker 4

3 rows

Largest partition

# **3 rows**

Maximum / average load

# **1.00×**

Educational modulo-hash model. Real SQL Server partitioning is not implemented by this simple formula.

Notice what happens when the input contains many copies of user 101.

Increasing the number of workers does not automatically split that hot key across more destinations.

This is the fundamental cause of many hash-repartition skew problems.

## **7.4 Reading Repartition Streams in a plan**

Illustrative SQL Server properties:

```
Physical Operation:
    Parallelism

Logical Operation:
    Repartition Streams

Partitioning Type:
    Hash

Partition Columns:
    orders.user_id

Actual Number of Rows:
    35000000

Degree of Parallelism:
    4
```

Inspect the applicable per-thread runtime statistics.

For example:

| Worker | Records received |
| ------ | ---------------- |
| 1      | 8,700,000        |
| 2      | 8,900,000        |
| 3      | 8,650,000        |
| 4      | 8,750,000        |

This is reasonably balanced.

Now compare:

| Worker | Records received |
| ------ | ---------------- |
| 1      | 2,000,000        |
| 2      | 2,500,000        |
| 3      | 28,000,000       |
| 4      | 2,500,000        |

This is severe distribution skew.

The second plan has the same total cardinality, but the parallel work is much less evenly distributed.

## **7.5 Calculate exchange data volume**

Assume:

```
Records crossing exchange:   72,000,000
Retained row payload:        64 bytes
```

Modeled payload:

\\[ 72,000,000\times64 =4,608,000,000\text{ bytes} \\]

Approximately 4.61 GB.

This is not necessarily physical disk I/O or network traffic. In an ordinary single-instance SQL Server execution, it represents a model of local inter-worker data movement.

The actual exchange representation, buffer management, row copying and protocol overhead differ from this simplified payload calculation.

Reducing upstream cardinality or retained width can substantially reduce exchange pressure.

# **8. Gather Streams — deep dive**

## **8.1 What Gather Streams does**

Gather Streams consumes multiple input streams and produces a single output stream.

The Gather boundary can introduce a serial consumer bottleneck.

Imagine eight workers producing records faster than one consumer can accept them.

Adding even more upstream workers may not improve the overall query.

## **8.2 Ordered versus unordered gathering**

Some SQL Server Gather Streams operations preserve required ordering.

Others do not.

An ordered gather must coordinate the incoming streams according to the applicable ordering requirements.

This may introduce additional synchronization costs.

Do not assume that every Gather Streams preserves the order of an earlier Index Scan.

Also remember that the final SQL result is not guaranteed to have a specific order without an appropriate `ORDER BY`.

## **8.3 Why Gather Streams can dominate a plan**

Suppose:

```
Workers: 8
Total producer rate: 8 million rows/second

Consumer capacity:
1 million rows/second
```

The consumer cannot sustain the aggregate producer rate.

Even if upstream work is fast, overall pipeline throughput becomes constrained by the slower consumer.

This is an example of **backpressure**.

# **9. Exchange buffering, producer-consumer coordination and backpressure**

## **9.1 Internal communication model**

An exchange connects producers and consumers through execution communication mechanisms.

### **Conceptual exchange buffering**

The producer can be forced to wait when its consumer is unable to keep up.

Conversely, the consumer can wait when there are no available records.

This communication behavior explains why parallel synchronization waits are not automatically evidence of a database fault.

## **9.2 Bottleneck propagation**

Consider this pipeline:

```
Parallel Scan
    |
Parallel Hash Join
    |
Gather Streams
    |
Serial Sort
    |
Client
```

Suppose the serial Sort is processing a very large result and is unable to consume more input promptly.

The Gather consumer slows down.

The upstream Hash Join workers may then be delayed because their output cannot be transferred efficiently.

A wait observed at the exchange might therefore be caused by the downstream Sort.

The exchange wait is the observed symptom, not necessarily the origin of the problem.

## **9.3 Interactive pipeline throughput model**

### **Parallel producer versus serial consumer**

Producer workers

**8**

Per-worker production rate

**1.0M rows/s**

Consumer capacity

**2.0M rows/s**

Total rows

**50M**

Producer capacity

# **8.0M/s**

Effective pipeline capacity

# **2.0M/s**

Modeled minimum duration

# **25.0 s**

Limiting stage

## **Consumer**

Steady-state throughput model. Excludes startup, finite-buffer effects, blocking operators and changing production rates.

Try increasing the number of producers while keeping the consumer capacity fixed.

Once the consumer becomes the bottleneck, additional producers no longer improve the modeled execution duration.

# **10. PostgreSQL Gather and Gather Merge**

PostgreSQL uses a different parallel execution architecture from SQL Server.

Instead of exposing general-purpose Distribute Streams and Repartition Streams operators, PostgreSQL represents parallel execution through parallel-aware subtrees and Gather boundaries.

## **10.1 Gather**

Consider:

```
EXPLAIN (ANALYZE, BUFFERS, VERBOSE)
SELECT
    order_id,
    user_id,
    total_amount
FROM orders
WHERE total_amount > 1000;
```

Illustrative plan:

```
Gather
  (cost=1000.00..650000.00 rows=1000000 width=24)
  (actual time=0.850..2400.000 rows=1200000 loops=1)

  Workers Planned: 4
  Workers Launched: 4

  -> Parallel Seq Scan on orders
       (cost=0.00..549000.00 rows=250000 width=24)
       (actual time=0.030..1800.000
        rows=240000 loops=5)

       Filter: (total_amount > 1000)
       Rows Removed by Filter: 9760000
```

The Gather node receives qualifying records from the parallel subtree.

## **10.2 Reading the worker counters correctly**

| Property            | Meaning                                            |
| ------------------- | -------------------------------------------------- |
| Workers Planned     | Number of additional workers requested by the plan |
| Workers Launched    | Number of additional workers actually launched     |
| loops=5             | Five recorded invocations of this parallel scan    |
| rows=240000         | Average output rows per invocation                 |
| Gather rows=1200000 | Total output from the Gather                       |

Normalize the child output:

\\[ 240,000\times5=1,200,000 \\]

Normalize rejected rows:

\\[ 9,760,000\times5=48,800,000 \\]

Approximate examined rows:

\\[ 48,800,000+1,200,000=50,000,000 \\]

The five invocations are consistent with four additional workers and leader participation in this example.

**The loops value is not evidence that PostgreSQL scanned the complete 50-million-row table five times.**

The cooperating processes divide the scan work.

For parallel nodes, always distinguish the number of invocations from the amount of work performed by each invocation.

## **10.3 Gather does not guarantee ordering**

Suppose four workers produce independently ordered records:

```
Worker 0: 1, 5, 9
Worker 1: 2, 6, 10
Worker 2: 3, 7, 11
Worker 3: 4, 8, 12
```

Ordinary Gather can return records according to their availability.

A possible sequence is:

```
1, 5, 2, 3, 7, 6, 4, 8, 9, 10, 11, 12
```

The individual streams might be ordered, but their combined stream is not necessarily globally ordered.

## **10.4 Gather Merge**

Gather Merge combines multiple ordered streams while preserving their required ordering.

```
EXPLAIN (ANALYZE, BUFFERS, VERBOSE)
SELECT
    order_id,
    total_amount
FROM orders
WHERE status = 'completed'
ORDER BY total_amount DESC, order_id;
```

Illustrative execution plan:

```
Gather Merge
  (actual time=8200..24000
   rows=35000000 loops=1)

  Workers Planned: 4
  Workers Launched: 4

  -> Sort
       (actual time=8100..14000
        rows=7000000 loops=5)

       Sort Key:
         total_amount DESC, order_id

       Sort Method: external merge
       Disk: 400000kB

       Worker 0:
         Sort Method: external merge
         Disk: 390000kB

       Worker 1:
         Sort Method: external merge
         Disk: 410000kB

       -> Parallel Seq Scan on orders
            Filter: (status = 'completed')
```

Each participating process sorts its own input, and the leader combines those ordered streams.

This differs from collecting arbitrary records first and sorting the entire result centrally.

## **10.5 Interactive Gather Merge simulation**

### **How Gather Merge combines ordered streams**

Globally ordered rows emitted

**4 / 12**

The next output value is **5**, supplied by worker 0.

Previous

ResetNext row

Conceptual ascending-order merge. Actual executor implementation includes buffering and worker synchronization.

## **10.6 Gather versus Gather Merge**

| Property                       | Gather                        | Gather Merge                           |
| ------------------------------ | ----------------------------- | -------------------------------------- |
| Combines worker output         | Yes                           | Yes                                    |
| Requires ordered input streams | No                            | Yes                                    |
| Preserves global ordering      | No                            | Yes                                    |
| May require worker-local Sort  | Not inherently                | If ordering is unavailable             |
| Leader coordination overhead   | Present                       | Additional ordered merging             |
| Typical use                    | Unordered parallel processing | Ordered results or ordered aggregation |

PostgreSQL's Gather architecture also explains why the leader can become occupied primarily with receiving and processing worker output rather than contributing much scan work.

# **11. Parallel access operators**

## **11.1 Parallel Sequential Scan**

A parallel sequential scan divides table-access work among cooperating processes.

Conceptually:

```
Table blocks:

B1 B2 B3 B4 B5 B6 B7 B8
B9 B10 B11 B12 ...

Shared scan coordination
         |
         +-- Worker 0 claims available blocks
         +-- Worker 1 claims available blocks
         +-- Worker 2 claims available blocks
         +-- Worker 3 claims available blocks
```

Workers do not necessarily receive permanently assigned, equally sized table regions. Work can be coordinated dynamically.

This helps accommodate differences in processing speed.

### **Dividing table-block access**

## **11.2 PostgreSQL parallel scan types**

| Operator                  | Parallel work                                                      |
| ------------------------- | ------------------------------------------------------------------ |
| Parallel Seq Scan         | Coordinated table-block scanning                                   |
| Parallel Index Scan       | Supported parallel index traversal                                 |
| Parallel Index Only Scan  | Eligible index-based retrieval with visibility requirements        |
| Parallel Bitmap Heap Scan | Cooperating processes visit the heap blocks identified by a bitmap |
| Parallel Append           | Distributes eligible child-plan execution                          |

In Parallel Bitmap Heap Scan, bitmap construction itself is not necessarily performed in parallel. Workers can divide subsequent heap-block access.

PostgreSQL supports parallel B-tree index scans and several additional parallel-aware access strategies.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **11.3 SQL Server parallel access**

SQL Server may use parallel:

- Clustered Index Scan.
- Nonclustered Index Scan.
- Table Scan.
- Columnstore Index Scan.
- Eligible index-seek strategies.

Inspect properties such as:

```
Actual Execution Mode
Actual Number of Rows
Actual Number of Rows Read
Actual Number of Rows for All Executions
Actual Number of Executions
Actual Number of Batches
RunTimeCountersPerThread
```

Not every property is available for every operator.

### **Example**

```
Clustered Index Scan
  Actual Rows Read: 50000000
  Actual Rows:      35000000

  Worker 1: 8750000 output rows
  Worker 2: 8700000 output rows
  Worker 3: 8800000 output rows
  Worker 4: 8750000 output rows
```

The four workers collectively produce 35 million completed-order records.

This is a reasonably balanced output distribution.

## **11.4 Parallel scans and storage throughput**

Assume a scan must retrieve 100 GiB of table data.

A single worker can process approximately 0.5 GiB/s, while the storage subsystem can supply at most 2 GiB/s.

| Workers | Modeled scan throughput | Minimum scan duration |
| ------- | ----------------------- | --------------------- |
| 1       | 0.5 GiB/s               | 200 s                 |
| 2       | 1.0 GiB/s               | 100 s                 |
| 4       | 2.0 GiB/s               | 50 s                  |
| 8       | 2.0 GiB/s               | 50 s                  |
| 16      | 2.0 GiB/s               | 50 s                  |

Once storage throughput is saturated, adding workers cannot increase the rate at which data becomes available.

Actual performance may degrade due to additional coordination and contention.

For memory-resident scans, memory bandwidth, CPU caches and predicate-processing costs may instead become the limiting factors.

# **12. Parallel join algorithms**

We studied join algorithms in Lesson 04. Now we will examine their parallel forms.

## **12.1 SQL Server parallel Hash Join**

For an equality join between orders and users:

```
SELECT
    u.country_code,
    SUM(o.total_amount)
FROM dbo.orders o
JOIN dbo.users u
    ON u.user_id = o.user_id
WHERE o.status = 'completed'
GROUP BY u.country_code;
```

One possible row-mode strategy repartitions both inputs according to the same join key.

### **Partitioned parallel Hash Join**

Each destination receives compatible build and probe key partitions.

This enables the join to process matching records locally within each partition.

### **Illustrative SQL Server plan**

```
Gather Streams
  |
Hash Match (Inner Join)
  |
  +-- Repartition Streams
  |     Partitioning: Hash
  |     Partition Column: users.user_id
  |     |
  |     Parallel Scan: users
  |
  +-- Repartition Streams
        Partitioning: Hash
        Partition Column: orders.user_id
        |
        Parallel Scan: orders
```

Important diagnostic questions include:

| Evidence               | Question                                         |
| ---------------------- | ------------------------------------------------ |
| Build-side worker rows | Is the hash input balanced?                      |
| Probe-side worker rows | Is the probe input balanced?                     |
| Join output per worker | Does join fan-out introduce new skew?            |
| Memory grant           | Is sufficient query workspace available?         |
| Spilled threads        | Are particular partitions experiencing pressure? |
| Repartition rows       | How much data crosses communication boundaries?  |

A plan can have balanced input scans but severely skewed join output.

## **12.2 PostgreSQL ordinary Hash Join inside a parallel plan**

This is an important distinction.

Consider:

```
Gather
  -> Hash Join
       -> Parallel Seq Scan on orders
       -> Hash
            -> Seq Scan on users
```

The presence of Gather does not mean the hash table is shared.

For this type of plan, cooperating processes can execute the inner input independently and construct their own hash tables.

### **Separate hash tables**

This can be appropriate for a relatively small build input.

It becomes less attractive when building the inner relation is expensive or when every process retains a large private hash table.

## **12.3 PostgreSQL Parallel Hash Join**

A shared parallel-aware strategy can instead expose:

```
Gather
  -> Parallel Hash Join
       Hash Cond: (o.user_id = u.user_id)

       -> Parallel Seq Scan on orders o

       -> Parallel Hash
            -> Parallel Seq Scan on users u
```

### **Shared Parallel Hash architecture**

Cooperating processes build and probe a shared hash structure. The actual implementation also coordinates synchronization, memory and batching.

This avoids independently constructing identical hash tables in the same way as the previous strategy.

However, shared hash execution introduces its own coordination and synchronization requirements.

PostgreSQL explicitly distinguishes ordinary Hash Join inside a parallel subtree from Parallel Hash Join.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **12.4 Reading the actual PostgreSQL plan**

```
Gather
  (actual rows=35000000 loops=1)

  Workers Planned: 4
  Workers Launched: 4

  -> Parallel Hash Join
       (actual rows=7000000 loops=5)

       Hash Cond: (o.user_id = u.user_id)

       -> Parallel Seq Scan on orders o
            (actual rows=7000000 loops=5)

       -> Parallel Hash
            Buckets: 1048576
            Batches: 8
            Memory Usage: 65536kB

            -> Parallel Seq Scan on users u
                 (actual rows=1000000 loops=5)
```

Calculate:

```
Total build rows:
1,000,000 × 5 = 5,000,000

Total probe rows:
7,000,000 × 5 = 35,000,000

Total join output:
7,000,000 × 5 = 35,000,000
```

The eight batches indicate multi-batch hash processing.

Do not automatically multiply the reported Parallel Hash memory usage by five. A shared hash structure has different memory-accounting behavior from independently allocated private hash tables.

Investigate the applicable temporary-buffer counters.

## **12.5 Parallel Nested Loop**

A parallel Nested Loop can divide the outer input among cooperating processes, while each participant performs inner accesses for its assigned outer records.

```
Parallel outer scan
    |
    +-- Worker 1 → inner index lookups
    +-- Worker 2 → inner index lookups
    +-- Worker 3 → inner index lookups
    +-- Worker 4 → inner index lookups
```

Suppose:

```
Outer rows:                1,000,000
Parallel workers:                  4
Average inner lookup cost:    0.02 ms
```

Total modeled lookup work:

\\[ 1,000,000\times0.02=20,000\text{ ms} \\]

Ideal balanced elapsed contribution:

\\[ 20,000\div4=5,000\text{ ms} \\]

Parallel execution can reduce elapsed time, but it does not eliminate the one million underlying lookups.

A better index, Memoize or a different join strategy might reduce total work more effectively.

## **12.6 Parallel Merge Join**

PostgreSQL can execute a Merge Join inside a parallel plan, but each cooperating process may execute the non-parallel inner side independently.

If the inner side requires a large Sort, that work can be duplicated.

SQL Server can also use parallel Merge Join strategies, subject to appropriate distribution and ordering.

When diagnosing parallel Merge Join, examine both ordering requirements and the actual number of times each input subtree executes.

Parallelism does not make repeated expensive sorting free.

# **13. Parallel aggregation**

Parallel aggregation is one of the most effective techniques for reducing inter-worker data movement.

## **13.1 Local and global aggregation**

Consider:

```
SELECT
    status,
    COUNT(*) AS total_orders,
    SUM(total_amount) AS total_revenue
FROM orders
GROUP BY status;
```

Suppose four statuses exist.

Without partial aggregation, workers may need to transfer a large number of source records to another stage.

With partial aggregation, each worker calculates local results.

### **Aggregate before moving data**

Reduction in transferred record count in this idealized example:

\\[ \frac{50,000,000}{16}=3,125,000\times \\]

The aggregate still processes all 50 million source rows.

The major benefit is that downstream communication and final-stage processing can operate on a very small number of partial states.

## **13.2 PostgreSQL execution plan**

```
EXPLAIN (ANALYZE, BUFFERS, VERBOSE)
SELECT
    status,
    COUNT(*),
    SUM(total_amount)
FROM orders
GROUP BY status;
```

Illustrative plan:

```
Finalize GroupAggregate
  (actual rows=4 loops=1)

  Group Key: status

  -> Gather Merge
       (actual rows=20 loops=1)

       Workers Planned: 4
       Workers Launched: 4

       -> Sort
            (actual rows=4 loops=5)

            Sort Key: status
            Sort Method: quicksort
            Memory: 25kB

            -> Partial HashAggregate
                 (actual rows=4 loops=5)

                 Group Key: status
                 Batches: 1

                 -> Parallel Seq Scan on orders
                      (actual rows=10000000 loops=5)
```

Interpretation:

| Stage                   | Total records or states |
| ----------------------- | ----------------------- |
| Parallel scan           | 50,000,000              |
| Partial aggregation     | 20                      |
| Gather Merge            | 20                      |
| Finalize GroupAggregate | 4                       |

Notice that this plan contains a Sort, but it only sorts four partial groups per participating process.

It is unlikely to be the dominant performance problem.

This is why operator names must always be interpreted together with actual cardinality.

## **13.3 High-cardinality aggregation**

Now change the grouping key:

```
SELECT
    user_id,
    SUM(total_amount)
FROM orders
GROUP BY user_id;
```

Assume five million distinct users.

Each user may have orders distributed across multiple workers.

In an extreme case, four workers could each produce partial states for nearly five million users.

That would produce approximately 20 million partial states.

| Grouping key | Distinct groups | Potential partial-state volume |
| ------------ | --------------- | ------------------------------ |
| status       | 4               | Very small                     |
| country_code | 200             | Small                          |
| user_id      | 5,000,000       | Potentially large              |
| order_id     | 50,000,000      | Little or no reduction         |

The effectiveness of partial aggregation depends strongly on group cardinality and how groups are distributed across participants.

## **13.4 SQL Server local/global aggregate strategies**

A possible SQL Server plan:

```
Gather Streams
  |
Hash Match (Global Aggregate)
  |
Repartition Streams
  Partition Columns: user_id
  |
Hash Match (Partial Aggregate)
  |
Parallel Index Scan
```

The partial stage reduces repeated grouping keys before repartitioning.

The global stage completes the aggregate after compatible grouping keys reach the same destination.

Inspect the output cardinality of the local aggregate.

If it reduces 50 million input rows to only 49 million partial states, the communication savings are limited.

## **13.5 DISTINCT and parallel aggregation restrictions**

Our anchor query contains:

```
COUNT(DISTINCT o.user_id)
COUNT(DISTINCT oi.product_id)
```

Exact distinct counts cannot generally be obtained by simply adding independently calculated worker counts.

The engine must prevent double-counting keys that appear in different worker inputs.

In PostgreSQL 18, aggregate calls containing DISTINCT or aggregate-specific ordering restrict ordinary partial aggregation.

SQL Server can use additional deduplication, repartitioning and aggregate stages for eligible distinct-processing plans.

This explains why a query containing `SUM()` may parallelize much more efficiently than an otherwise similar query containing multiple exact distinct calculations.

# **14. Row mode versus batch mode**

Parallelism and batch processing are separate concepts.

A query can be:

- Serial and row mode.
- Parallel and row mode.
- Serial and batch mode.
- Parallel and batch mode.

## **14.1 Row-mode execution**

Traditional row-mode processing conceptually passes individual records between operators.

```
while True:    row = child.get_next()    if row is None:        break    if row.total_amount > 100:        output(row)
```

For a large analytical workload, per-row execution can introduce repeated iterator calls, branching and other overhead.

## **14.2 Batch-mode execution**

Batch-oriented execution processes groups of records together.

Conceptually:

```
while True:    batch = child.get_next_batch()    if batch is None:        break    mask = batch.total_amount > 100    output(batch.filtered(mask))
```

This can improve CPU efficiency by amortizing execution overhead and enabling more efficient processing of data and expressions.

**Row mode**

Individual-row processing.

**Batch mode**

Multiple records processed together.

## **14.3 Calculate conceptual iterator overhead**

Assume:

```
Records:                50,000,000
Modeled batch capacity:        900 records
```

Row-at-a-time requests:

\\[ 50,000,000 \\]

Batch requests in the ideal fully populated model:

\\[ \left\lceil\frac{50,000,000}{900}\right\rceil =55,556 \\]

That is approximately 900 times fewer conceptual request boundaries.

This does **not** imply a 900× speedup. The engine must still evaluate predicates, read data, perform joins and maintain aggregate states.

Actual batch sizes and execution mechanics vary.

## **14.4 SQL Server batch mode**

SQL Server supports batch-oriented processing for eligible analytical queries.

Starting with SQL Server 2019 and appropriate database compatibility settings, eligible rowstore workloads can also use batch mode without requiring a columnstore index.

Inspect:

```
Estimated Execution Mode: Batch
Actual Execution Mode: Batch
Actual Number of Batches: 55556
```

A single plan can contain operators using different execution modes.

Microsoft's batch-mode-on-rowstore feature specifically targets eligible analytical workloads that can benefit from more CPU-efficient processing.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **14.5 Batch mode versus columnstore**

These are also separate concepts.

| Concept     | Meaning                                      |
| ----------- | -------------------------------------------- |
| Rowstore    | Stores records using row-oriented structures |
| Columnstore | Stores data using column-oriented structures |
| Row mode    | Individual-row-oriented execution            |
| Batch mode  | Batch-oriented execution                     |

Columnstore storage can reduce unnecessary column access and improve compression for analytical workloads.

Batch mode improves applicable execution processing.

A query may benefit from one or both.

## **14.6 Compare batch mode in SQL Server**

Baseline:

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT
    user_id,
    SUM(total_amount) AS total_revenue
FROM dbo.orders
WHERE status = 'completed'
GROUP BY user_id
OPTION (MAXDOP 4);
```

Compare with:

```
SELECT
    user_id,
    SUM(total_amount) AS total_revenue
FROM dbo.orders
WHERE status = 'completed'
GROUP BY user_id
OPTION (
    MAXDOP 4,
    USE HINT('DISALLOW_BATCH_MODE')
);
```

Use a supported SQL Server version.

Possible comparison:

| Metric        | Parallel row mode | Parallel batch mode |
| ------------- | ----------------- | ------------------- |
| DOP           | 4                 | 4                   |
| Input rows    | 35M               | 35M                 |
| CPU time      | 32 s              | 8 s                 |
| Elapsed time  | 12 s              | 3.5 s               |
| Output groups | 4M                | 4M                  |

These illustrative figures demonstrate that reducing CPU work per record can be more important than simply adding execution workers.

## **14.7 PostgreSQL and MySQL comparison**

Standard PostgreSQL 18 uses a primarily tuple-oriented executor, with optional JIT compilation for eligible operations.

JIT can accelerate applicable expression evaluation and tuple processing, but it is not the same feature as SQL Server's general batch-mode execution.

MySQL InnoDB also has storage-engine batching and specialized optimizations, such as Batched Key Access.

Batched Key Access should not be confused with a general SQL Server-style vectorized executor.

Specialized analytical engines and extensions may provide different execution architectures.

# **15. CPU time versus elapsed time**

This is one of the most important runtime interpretation skills in the entire course.

## **15.1 Elapsed time**

Elapsed time measures wall-clock duration.

```
Query starts:  10:00:00
Query ends:    10:00:08

Elapsed time: 8 seconds
```

It includes time spent executing, waiting and coordinating.

## **15.2 CPU time**

CPU time measures the accumulated processor time consumed by the applicable execution participants.

Suppose four workers consume:

| Participant    | CPU time |
| -------------- | -------- |
| Worker 1       | 6.0 s    |
| Worker 2       | 5.8 s    |
| Worker 3       | 6.2 s    |
| Worker 4       | 5.5 s    |
| Coordinator    | 0.5 s    |
| Total CPU time | 24.0 s   |

The query can complete in eight seconds while consuming 24 seconds of CPU.

This is possible because different participants execute concurrently.

### **CPU consumption across an eight-second execution**

## **15.3 Average CPU-core equivalents**

A useful derived metric is:

\\[ \text{Average CPU equivalents} =\frac{\text{Total CPU time}}{\text{Elapsed time}} \\]

For the previous example:

\\[ 24\div8=3 \\]

The request consumed an average of approximately three logical CPU-equivalents during its measured execution interval.

This is not proof that exactly three cores were allocated continuously.

It is an averaged resource-consumption ratio.

## **15.4 Reading SQL Server STATISTICS TIME**

```
SET STATISTICS TIME ON;

SELECT
    status,
    SUM(total_amount)
FROM dbo.orders
GROUP BY status;

SET STATISTICS TIME OFF;
```

Illustrative output:

```
SQL Server Execution Times:

   CPU time = 24000 ms,
   elapsed time = 8000 ms.
```

Interpretation:

```
Elapsed time:            8 seconds
Cumulative CPU time:    24 seconds
Average CPU equivalents: 3
```

Now compare two plans:

| Metric                  | Plan A | Plan B |
| ----------------------- | ------ | ------ |
| DOP                     | 1      | 8      |
| CPU time                | 20 s   | 40 s   |
| Elapsed time            | 22 s   | 8 s    |
| Average CPU equivalents | 0.91   | 5.00   |

Plan B is faster for the individual request.

But it consumes twice as much CPU.

Whether Plan B is preferable depends on response-time requirements, server capacity and concurrent workload.

## **15.5 Interactive CPU and elapsed-time calculator**

### **Compare latency and resource consumption**

Serial elapsed time (ms)

Serial CPU time (ms)

Parallel elapsed time (ms)

Parallel CPU time (ms)

Parallel degree

**8**

Elapsed-time speedup

# **2.75×**

CPU work multiplier

# **2.00×**

Average parallel CPU equivalents

# **5.00**

Nominal scaling efficiency

# **34.4%**

Nominal efficiency compares elapsed-time speedup with the entered degree. It is not a direct measurement of worker utilization.Reset example

## **15.6 PostgreSQL timing interpretation**

PostgreSQL EXPLAIN ANALYZE provides actual elapsed iterator timing.

It does not ordinarily expose SQL Server-style total statement CPU time for all cooperating processes.

Do not calculate CPU usage by summing every node's actual time.

Node times can include child work, waits, overlapping execution and multiple invocations.

For CPU diagnosis, supplement EXPLAIN with appropriate operating-system process monitoring or suitable installed extensions.

## **15.7 MySQL timing interpretation**

MySQL EXPLAIN ANALYZE reports iterator execution timings.

Performance Schema additionally exposes statement timing and, where supported and collected, thread CPU timing.

Remember that thread-level CPU measurements may exclude work performed by other storage-engine background or helper threads.

# **16. Amdahl's Law — the theoretical limit of parallelism**

## **16.1 Why doubling workers does not double performance**

Suppose a query takes 100 seconds in serial execution.

Its work consists of:

```
Parallelizable portion: 80 seconds
Serial portion:         20 seconds
```

Only the parallelizable portion can benefit directly from additional workers.

With four participants:

\\[ T(4)=20+\frac{80}{4}=40 \\]

Speedup:

\\[ 100\div40=2.5\times \\]

Even with infinitely many workers, the 20-second serial portion remains.

Maximum theoretical speedup:

\\[ 100\div20=5\times \\]

## **16.2 Amdahl's Law formula**

\\[ S(P)=\frac{1}{(1-f)+\frac{f}{P}} \\]

Where:

| Variable | Meaning                                   |
| -------- | ----------------------------------------- |
| S(P)     | Theoretical speedup                       |
| f        | Fraction of work that can be parallelized |
| P        | Number of effective parallel participants |
| 1 − f    | Serial fraction                           |

This classical model assumes fixed total work and no additional parallel execution overhead.

## **16.3 Interactive Amdahl's Law simulator**

### **Parallel speedup and diminishing returns**

Parallelizable fraction

**90%**

Execution participants

**8**

Baseline serial duration

**100 s**

Modeled overhead per additional participant

**0.5 s**

Classical Amdahl speedup

# **4.71×**

Speedup including modeled overhead

# **4.04×**

Predicted execution duration

# **24.75 s**

Infinite-worker theoretical limit

# **10.0×**

Amdahl duration

Duration with modeled overhead

The added linear overhead is an educational extension, not part of classical Amdahl's Law or an actual database cost model.

Try changing the serial fraction from 10% to 30%.

You will observe that eliminating serial bottlenecks can be much more valuable than increasing the worker count.

## **16.4 Parallel speedup comparison**

| Participants | 50% parallelizable | 90% parallelizable | 99% parallelizable |
| ------------ | ------------------ | ------------------ | ------------------ |
| 1            | 1.00×              | 1.00×              | 1.00×              |
| 2            | 1.33×              | 1.82×              | 1.98×              |
| 4            | 1.60×              | 3.08×              | 3.88×              |
| 8            | 1.78×              | 4.71×              | 7.48×              |
| 16           | 1.88×              | 6.40×              | 13.91×             |
| 32           | 1.94×              | 7.80×              | 24.43×             |
| Infinite     | 2×                 | 10×                | 100×               |

## **16.5 Database operations that can limit parallel scaling**

| Serial or limited stage                      | Potential effect                 |
| -------------------------------------------- | -------------------------------- |
| Final aggregation                            | Leader or coordinator bottleneck |
| Ordered Gather                               | Ordered-stream synchronization   |
| Scalar function                              | Serial execution restriction     |
| Large final result delivery                  | Client-consumption bottleneck    |
| Non-parallel subquery                        | Repeated serial processing       |
| Single-threaded temporary-index construction | Startup bottleneck               |
| Lock or latch contention                     | Restricted concurrent progress   |
| Storage bandwidth                            | Fixed physical throughput        |

The appropriate solution may be to remove the bottleneck rather than increase DOP.

# **17. Parallel skew — the slowest worker problem**

Parallel skew occurs when execution participants receive significantly different amounts of work.

## **17.1 Balanced execution**

Suppose four workers process ten million records.

```
Worker 1: 2,500,000
Worker 2: 2,500,000
Worker 3: 2,500,000
Worker 4: 2,500,000
```

If each record requires approximately equal processing effort, the workload is balanced.

## **17.2 Skewed execution**

Now suppose:

```
Worker 1:   500,000
Worker 2:   500,000
Worker 3: 8,500,000
Worker 4:   500,000
```

**Balanced parallel execution**

Worker 1

25%

Worker 2

25%

Worker 3

25%

Worker 4

25%

**Severely skewed parallel execution**

Worker 1

5%

Worker 2

5%

Worker 3

85%

Worker 4

5%

Worker 3 performs most of the processing.

The other workers may finish their assigned work much earlier and wait for the remaining execution to complete.

## **17.3 Calculate a skew factor**

A useful diagnostic metric is:

\\[ \text{Skew factor}= \frac{\max(W_i)}{\operatorname{avg}(W_i)} \\]

For the preceding example:

\\[ \text{Average}=10M\div4=2.5M \\]

\\[ \text{Skew factor}=8.5M\div2.5M=3.4 \\]

A factor of 1 represents perfectly equal distribution.

A factor of 3.4 across four workers indicates substantial imbalance.

This is a diagnostic heuristic, not an official optimiser statistic.

## **17.4 Calculate skew-limited speedup**

Assume identical processing cost per record and no additional overhead.

Balanced execution:

\\[ S=\frac{10M}{2.5M}=4\times \\]

Skewed execution:

\\[ S=\frac{10M}{8.5M}\approx1.18\times \\]

Despite using four workers, the modeled processing speedup is only about 1.18×.

## **17.5 Interactive parallel-skew simulator**

### **Hot-key impact on parallel efficiency**

Workers

**8**

Rows belonging to one hot key

**70%**

Total records

**40M**

W01

29.50M

W02

1.50M

W03

1.50M

W04

1.50M

W05

1.50M

W06

1.50M

W07

1.50M

W08

1.50M

Maximum / average load

# **5.90×**

Skew-limited speedup

# **1.36×**

Ideal balanced speedup

# **8×**

Modeled parallel efficiency

# **16.9%**

Assumes all rows for one hot key must reach one worker, while other rows are uniformly distributed. Real execution can have additional sources of imbalance.

Increasing worker count is particularly ineffective when most records share a key that cannot be divided under the selected distribution strategy.

## **17.6 Common causes of parallel skew**

| Cause                           | Example                                                    |
| ------------------------------- | ---------------------------------------------------------- |
| Hot grouping key                | One country represents 80% of transactions                 |
| Hot join key                    | One product has millions of reviews                        |
| Uneven partition sizes          | One monthly partition contains most data                   |
| Uneven predicate selectivity    | Different scanned regions produce different output volumes |
| Many-to-many join amplification | One key creates millions of matching combinations          |
| Unequal row widths              | Some partitions contain much larger records                |
| Different expression costs      | Certain records require expensive calculation              |
| Worker scheduling differences   | Some workers receive less CPU time                         |
| Unequal storage locality        | Workers encounter different I/O costs                      |

Equal row counts do not necessarily mean equal execution cost.

A worker processing one million expensive records can be slower than a worker processing ten million inexpensive records.

## **17.7 Diagnose skew in SQL Server**

Inspect the actual execution plan's per-thread runtime information.

Illustrative XML fragment:

```
<RunTimeInformation>
    <RunTimeCountersPerThread
        Thread="1"
        ActualRows="1000000"
        ActualCPUms="900"
        ActualElapsedms="1300" />

    <RunTimeCountersPerThread
        Thread="2"
        ActualRows="1000000"
        ActualCPUms="950"
        ActualElapsedms="1400" />

    <RunTimeCountersPerThread
        Thread="3"
        ActualRows="32000000"
        ActualCPUms="26000"
        ActualElapsedms="29000" />

    <RunTimeCountersPerThread
        Thread="4"
        ActualRows="1000000"
        ActualCPUms="910"
        ActualElapsedms="1350" />
</RunTimeInformation>
```

Normalize:

```
Total output:       35,000,000
Average per worker:  8,750,000
Maximum worker:     32,000,000
```

Skew factor:

\\[ 32M\div8.75M\approx3.66 \\]

One worker consumes significantly more CPU and elapsed time than the others.

Inspect the preceding exchange partitioning key and the upstream join cardinality.

## **17.8 Diagnose skew in PostgreSQL**

```
EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    FORMAT JSON
)
SELECT
    user_id,
    SUM(total_amount)
FROM orders
GROUP BY user_id;
```

JSON output is useful for programmatically extracting worker statistics.

Text output can also expose worker-specific statistics with VERBOSE.

Compare the worker rows, timings, sort methods and memory information.

The aggregate `actual rows` field is an average across invocations. Per-worker details may exclude the leader's contribution, which must be considered separately.

## **17.9 Correcting a hot-key aggregation with two-stage grouping**

Consider:

```
SELECT
    user_id,
    SUM(total_amount) AS revenue,
    COUNT(*) AS order_count
FROM orders
GROUP BY user_id;
```

An advanced transformation worth investigating is introducing an additional deterministic bucket.

SQL Server/PostgreSQL-style expression:

```
WITH partial_totals AS (
    SELECT
        user_id,
        order_id % 16 AS bucket,
        SUM(total_amount) AS partial_revenue,
        COUNT(*) AS partial_count
    FROM orders
    GROUP BY
        user_id,
        order_id % 16
)
SELECT
    user_id,
    SUM(partial_revenue) AS revenue,
    SUM(partial_count) AS order_count
FROM partial_totals
GROUP BY user_id;
```

For SQL Server at very large cardinalities, use `COUNT_BIG(*)`.

Conceptually, the hot user's records are separated into smaller groups before final consolidation.

```
Hot user 101
     |
     +-- Bucket 0 → partial state
     +-- Bucket 1 → partial state
     +-- Bucket 2 → partial state
     ...
     +-- Bucket 15 → partial state

Combine 16 partial states
             |
Final result for user 101
```

This transformation is sometimes called salting or bucketing.

However:

- The optimizer may already perform effective local aggregation.
- The expression does not guarantee a particular physical worker distribution.
- Additional grouping can introduce new memory and sorting costs.
- Exact DISTINCT cannot generally be combined using simple sums.
- Salting joins requires careful treatment of both inputs to preserve all matching pairs.

Use this only after identifying a genuine skew problem.

# **18. SQL Server waits and worker scheduling**

Understanding waits is essential for separating CPU work from resource delays.

## **18.1 Task states**

A worker can move between different execution states.

| State     | Interpretation                                              |
| --------- | ----------------------------------------------------------- |
| RUNNING   | Currently performing CPU work                               |
| RUNNABLE  | Ready to execute but waiting for scheduler time             |
| SUSPENDED | Waiting for a resource or event                             |
| PENDING   | Waiting for an available execution worker, where applicable |

A query with high elapsed time might spend most of its duration waiting rather than executing instructions.

## **18.2 CXPACKET**

`CXPACKET` is associated with parallel execution coordination and applicable exchange behavior.

Its exact scope has changed across SQL Server versions as additional wait categories were introduced.

High CXPACKET time may accompany:

- Parallel skew.
- Expensive producer operations.
- Exchange coordination.
- Blocking operators.
- Inefficient parallel plan structures.

It is not a universal signal that MAXDOP is too high.

## **18.3 CXCONSUMER**

`CXCONSUMER` represents applicable consumer-side parallel waits.

A consumer might need to wait for additional records from producers.

Such waits can occur during normal, healthy parallel execution.

They become diagnostically relevant when correlated with unexpectedly slow execution, skew, downstream dependencies or other resource constraints.

## **18.4 CXSYNC_PORT and CXSYNC_CONSUMER**

Modern SQL Server versions expose additional parallel synchronization wait categories.

| Wait                | General investigation                                  |
| ------------------- | ------------------------------------------------------ |
| CXPACKET            | Producer and exchange behavior, version-dependent      |
| CXCONSUMER          | Consumer-side row availability                         |
| CXSYNC_PORT         | Exchange-port synchronization                          |
| CXSYNC_CONSUMER     | Applicable consumer synchronization                    |
| HT\*                | Certain batch-mode hash-related synchronization events |
| THREADPOOL          | Worker availability                                    |
| SOS_SCHEDULER_YIELD | CPU scheduling and cooperative yielding                |
| RESOURCE_SEMAPHORE  | Query-execution memory availability                    |

Microsoft has progressively separated different parallel wait categories to improve diagnostic interpretation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Do not interpret historical CXPACKET statistics from an older SQL Server build as though they have exactly the same meaning on a newer release.

## **18.5 Collect live request evidence**

From an appropriately privileged monitoring session:

```
SELECT
    r.session_id,
    r.request_id,
    r.status,
    r.command,

    r.cpu_time AS cpu_ms,
    r.total_elapsed_time AS elapsed_ms,

    r.dop,
    r.parallel_worker_count,

    r.wait_type,
    r.wait_time,
    r.last_wait_type,

    r.logical_reads,
    r.reads,
    r.writes,

    r.granted_query_memory,

    t.text AS sql_text

FROM sys.dm_exec_requests r

OUTER APPLY sys.dm_exec_sql_text(
    r.sql_handle
) t

WHERE r.session_id <> @@SPID

ORDER BY r.total_elapsed_time DESC;
```

The `parallel_worker_count` field represents applicable reserved parallel workers, not necessarily the number simultaneously running on CPUs.

`granted_query_memory` in this DMV is expressed in 8 KiB pages. The memory-grant DMV provides more convenient KB-based grant fields.

## **18.6 Inspect individual execution tasks**

```
DECLARE @session_id INT = 57;

SELECT
    session_id,
    request_id,
    exec_context_id,
    task_state,
    scheduler_id,
    context_switches_count,
    pending_io_count,
    worker_address

FROM sys.dm_os_tasks

WHERE session_id = @session_id

ORDER BY
    request_id,
    exec_context_id;
```

Multiple rows for one request can indicate parallel execution tasks.

Do not infer the complete worker count from one snapshot; tasks may start, finish or change state during execution.

## **18.7 Inspect current waits**

```
SELECT
    session_id,
    exec_context_id,
    wait_duration_ms,
    wait_type,
    blocking_session_id,
    resource_description

FROM sys.dm_os_waiting_tasks

WHERE session_id = 57

ORDER BY wait_duration_ms DESC;
```

Illustrative snapshot:

| Execution context | Wait           | Duration |
| ----------------- | -------------- | -------- |
| 1                 | CXCONSUMER     | 5,800 ms |
| 2                 | CXCONSUMER     | 5,900 ms |
| 3                 | PAGEIOLATCH_SH | 120 ms   |
| 4                 | CXCONSUMER     | 5,700 ms |

This might indicate that several participants are waiting for work associated with context 3.

However, a single snapshot is insufficient to establish causation.

Inspect per-worker actual rows, repeated snapshots, storage latency and execution-plan dependencies.

## **18.8 Why accumulated waits can exceed elapsed time**

Suppose seven workers each wait five seconds while an eighth worker finishes processing.

Accumulated wait time:

\\[ 7\times5=35\text{ worker-seconds} \\]

Wall-clock duration of that waiting interval:

```
5 seconds
```

This is another form of overlapping execution accounting.

You cannot generally calculate query elapsed time by simply adding every parallel task's wait time to total CPU time.

# **19. THREADPOOL and worker exhaustion**

## **19.1 What is worker exhaustion?**

Worker exhaustion occurs when requests or tasks cannot obtain execution workers promptly.

It can happen even when total CPU utilization is not particularly high.

For example, many workers may be retained by blocked requests.

## **19.2 Interactive worker-capacity model**

### **Concurrent worker demand simulator**

Concurrent parallel requests

**40**

Degree of parallelism

**8**

Concurrent worker groups per request

**3**

Hypothetical available worker capacity

**1024**

Modeled worker demand

# **1,000**

Capacity consumption

# **97.7%**

Simplified capacity scenario assuming separate simultaneously active worker groups and one coordinator per request. SQL Server's actual reservations depend on the plan and execution mode.

If 40 queries each require 24 branch workers and one coordinator:

\\[ 40\times25=1,000 \\]

A hypothetical available pool of 1,024 workers would be nearly consumed before accounting for other requests and applicable system work.

## **19.3 Diagnose scheduler pressure**

```
SELECT
    scheduler_id,
    cpu_id,
    status,

    current_tasks_count,
    runnable_tasks_count,
    current_workers_count,
    active_workers_count,
    work_queue_count,

    pending_disk_io_count

FROM sys.dm_os_schedulers

WHERE status = 'VISIBLE ONLINE'

ORDER BY scheduler_id;
```

Interpretation:

| Metric                | Investigation                                   |
| --------------------- | ----------------------------------------------- |
| runnable_tasks_count  | Ready work waiting for CPU scheduling           |
| work_queue_count      | Pending work that may need workers              |
| active_workers_count  | Workers associated with active tasks            |
| current_workers_count | Allocated workers associated with the scheduler |
| pending_disk_io_count | Outstanding applicable I/O activity             |

Look for sustained patterns rather than treating one transient nonzero value as evidence of a bottleneck.

## **19.4 What not to do**

Do not immediately increase `max worker threads` because THREADPOOL appears.

First investigate:

- Blocking chains.
- Excessive concurrent expensive queries.
- Inappropriate parallelism for small OLTP requests.
- Long transactions.
- Missing indexes.
- Large memory-grant waits.
- Server CPU and storage capacity.

More workers do not create additional CPU or storage bandwidth.

# **20. PostgreSQL parallel waits and worker availability**

## **20.1 Workers Planned versus Workers Launched**

Consider:

```
Gather
  Workers Planned: 8
  Workers Launched: 2

  -> Parallel Seq Scan on orders
       (actual rows=16666667 loops=3)
```

The optimiser planned for eight additional workers but obtained only two.

Assuming leader participation, three processes perform the scan.

Worker fulfillment ratio:

\\[ 2\div8=25\\% \\]

The actual query may perform much worse than the optimiser anticipated.

This can occur when the parallel-worker pool is constrained by other concurrent operations.

## **20.2 Monitor cooperating processes**

```
SELECT
    pid,
    leader_pid,
    backend_type,
    state,
    wait_event_type,
    wait_event,

    clock_timestamp() - query_start
        AS query_duration,

    LEFT(query, 200) AS query_text

FROM pg_stat_activity

WHERE backend_type = 'parallel worker'
   OR state = 'active'

ORDER BY
    COALESCE(leader_pid, pid),
    pid;
```

For a specific leader PID:

```
SELECT
    pid,
    leader_pid,
    backend_type,
    state,
    wait_event_type,
    wait_event
FROM pg_stat_activity
WHERE pid = 12345
   OR leader_pid = 12345;
```

Replace `12345` with the target backend PID.

## **20.3 Relevant wait events**

| Wait event                 | General meaning                                  |
| -------------------------- | ------------------------------------------------ |
| MessageQueueSend           | Waiting to transfer data through a shared queue  |
| MessageQueueReceive        | Waiting to receive queued data                   |
| ParallelFinish             | Waiting for applicable parallel-query completion |
| HashBuild\*                | Parallel hash-building coordination              |
| HashGrowBatchesRepartition | Parallel hash repartition coordination           |
| DataFileRead               | Waiting for applicable relation-file reads       |
| ClientWrite                | Waiting to deliver data to the client            |

Available wait events differ by PostgreSQL version.

PostgreSQL exposes parallel-process relationships and applicable wait events through its monitoring system.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **20.4 Historical parallel execution evidence**

In PostgreSQL 18, an appropriately configured `pg_stat_statements` extension can expose planned and launched worker totals.

```
SELECT
    queryid,
    calls,
    mean_exec_time,

    parallel_workers_to_launch,
    parallel_workers_launched,

    ROUND(
        100.0 * parallel_workers_launched
        / NULLIF(parallel_workers_to_launch, 0),
        2
    ) AS worker_fulfillment_pct,

    temp_blks_read,
    temp_blks_written,

    LEFT(query, 200) AS query_text

FROM pg_stat_statements

WHERE parallel_workers_to_launch > 0

ORDER BY total_exec_time DESC

LIMIT 20;
```

This ratio describes cumulative recorded worker requests and launches.

It is not a per-execution latency percentile or proof that every execution experienced the same shortage.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



# **21. NUMA, CPU caches and memory locality**

## **21.1 What is NUMA?**

NUMA stands for Non-Uniform Memory Access.

In a multi-node system, processors can access memory associated with their local hardware node and memory associated with other nodes.

Remote memory access can have different latency and bandwidth characteristics.

### **Simplified two-node NUMA architecture**

## **21.2 Why NUMA matters for database queries**

Large parallel database operations repeatedly access:

- Buffer-pool pages.
- Hash tables.
- Sort workspaces.
- Exchange buffers.
- Intermediate records.
- Memory-management structures.

Poor memory locality can reduce performance even when CPU utilization appears acceptable.

Increasing the number of workers across more hardware nodes may increase remote-access and synchronization costs.

## **21.3 SQL Server soft-NUMA**

SQL Server supports software-defined NUMA groupings that help manage scheduling and certain resource structures.

Soft-NUMA nodes should not be interpreted as necessarily separate physical memory domains.

Microsoft's MAXDOP configuration recommendations consider applicable NUMA and soft-NUMA topology.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **21.4 Inspect SQL Server topology**

```
SELECT
    node_id,
    node_state_desc,
    memory_node_id,
    online_scheduler_count,
    active_worker_count

FROM sys.dm_os_nodes

WHERE node_state_desc LIKE '%ONLINE%'

ORDER BY node_id;
```

Also inspect:

```
SELECT
    cpu_count,
    hyperthread_ratio,
    scheduler_count,
    numa_node_count,
    softnuma_configuration_desc
FROM sys.dm_os_sys_info;
```

The available fields depend on SQL Server version.

For PostgreSQL and MySQL, supplement database metrics with operating-system and infrastructure monitoring where NUMA topology and memory locality are relevant.

## **21.5 Practical MAXDOP guidance**

Do not choose MAXDOP merely because a server has 64 logical CPUs.

Consider:

| Factor                             | Why it matters                                                   |
| ---------------------------------- | ---------------------------------------------------------------- |
| NUMA topology                      | Memory and scheduling locality                                   |
| Physical cores versus logical CPUs | Execution capacity is not strictly proportional to logical count |
| OLTP concurrency                   | Many inexpensive requests may compete for workers                |
| Analytical workload                | Large scans and joins may benefit from parallel processing       |
| Available memory                   | Parallel operations can increase workspace demand                |
| Storage throughput                 | Additional workers may saturate storage                          |
| Query-specific skew                | Higher DOP might not distribute hot keys                         |

A server-wide value is a workload policy, not a universal optimum for every SQL statement.

# **22. Parallel memory consumption and disk spills**

Parallelism changes not only CPU behavior but also memory allocation and temporary storage.

## **22.1 Independent worker workspaces**

Suppose four PostgreSQL workers and one participating leader each perform a Sort using a 64 MiB allowance.

Simplified potential sort workspace:

\\[ 5\times64=320\text{ MiB} \\]

Now assume each participant also performs an independently allocated hash operation with:

```
work_mem = 64 MiB
hash_mem_multiplier = 2
```

Modeled hash allowance per participant:

\\[ 64\times2=128\text{ MiB} \\]

If all those allocations overlap:

\\[ 5\times(64+128)=960\text{ MiB} \\]

This does not mean every query with these settings will use 960 MiB.

Actual memory depends on operator lifetimes, allocations, shared versus private structures and input sizes.

## **22.2 Interactive parallel workspace calculator**

### **Independent parallel workspace capacity model**

Concurrent requests

**20**

Allocating participants per request

**5**

Simultaneous Sort operators per participant

**1**

Simultaneous private Hash operators

**1**

work_mem

**64 MiB**

hash_mem_multiplier

**2.0**

Modeled workspace per request

# **960 MiB**

Modeled concurrent workspace

# **18.75 GiB**

PostgreSQL-style educational model for independently allocated operations assumed to reach their allowances simultaneously. Excludes shared Parallel Hash behavior, buffer caches and other memory overhead. Not a strict upper bound.

## **22.3 SQL Server parallel memory grants**

SQL Server generally manages applicable execution workspace through query-level memory grants.

A parallel plan can require a different grant from a serial plan because its operator implementation, estimated distribution and workspace requirements differ.

However:

```
Parallel query memory ≠ Serial grant × DOP
```

That simplistic formula is not reliable.

Inspect:

```
SELECT
    session_id,
    request_id,
    dop,

    requested_memory_kb,
    granted_memory_kb,
    required_memory_kb,

    used_memory_kb,
    max_used_memory_kb,

    wait_time_ms

FROM sys.dm_exec_query_memory_grants

ORDER BY granted_memory_kb DESC;
```

## **22.4 Parallel skew and localized spills**

Suppose a partitioned Hash Join has a conceptual total workspace of 400 MiB distributed across four workers.

An equal distribution would provide approximately 100 MiB per worker in this simplified example.

Actual build demands:

| Worker | Modeled requirement |
| ------ | ------------------- |
| 1      | 30 MiB              |
| 2      | 40 MiB              |
| 3      | 250 MiB             |
| 4      | 30 MiB              |
| Total  | 350 MiB             |

Total modeled demand is below 400 MiB.

Yet worker 3 may still experience a shortage if workspace cannot be redistributed sufficiently.

This demonstrates why total query memory alone may fail to explain a localized spill.

Actual SQL Server memory sharing and partition allocations are more complex than this equal-share model.

Inspect spill details, per-thread rows and applicable memory-grant evidence.

## **22.5 Parallel Sort spill example in PostgreSQL**

```
Gather Merge
  Workers Planned: 4
  Workers Launched: 4

  -> Sort

       Sort Method: quicksort
       Memory: 48000kB

       Worker 0:
         Sort Method: quicksort
         Memory: 49000kB

       Worker 1:
         Sort Method: external merge
         Disk: 500000kB

       Worker 2:
         Sort Method: quicksort
         Memory: 45000kB

       Worker 3:
         Sort Method: quicksort
         Memory: 47000kB
```

Only one worker spills.

Possible explanations include uneven row counts, larger retained records, differing processing requirements or other allocation behavior.

Increasing memory for every participant may be less effective than addressing why one worker receives disproportionately expensive work.

# **23. Complete SQL Server execution-plan investigation**

Now we will apply the preceding concepts to a worked example.

## **23.1 Target query**

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
SET STATISTICS XML ON;

SELECT
    u.country_code,
    COUNT_BIG(*) AS total_orders,
    SUM(o.total_amount) AS total_revenue

FROM dbo.orders o

JOIN dbo.users u
    ON u.user_id = o.user_id

WHERE o.status = 'completed'

GROUP BY u.country_code

OPTION (MAXDOP 8);

SET STATISTICS XML OFF;
SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

Assume:

```
Orders scanned:            50 million
Qualifying orders:         35 million
Users:                      5 million
Actual country groups:            200
```

## **23.2 Before optimization**

Illustrative plan:

```
SELECT
  |
Stream Aggregate
  Actual Rows: 200
  |
Gather Streams
  Actual Rows: 35000000
  |
Sort
  Sort Key: country_code
  Warning: Spill to tempdb
  |
Hash Match (Inner Join)
  Actual Rows: 35000000
  |
  +-- Repartition Streams
  |     Partition Columns: user_id
  |     |
  |     Clustered Index Scan: users
  |
  +-- Repartition Streams
        Partition Columns: user_id
        |
        Clustered Index Scan: orders
          Predicate: status = 'completed'
```

This constructed plan performs a broad join, sorts a large result and gathers the records for final processing.

## **23.3 Runtime evidence**

```
Actual DOP:                   8

CPU time:                64,000 ms
Elapsed time:            18,000 ms

Granted memory:             512 MiB
Maximum grant usage:        490 MiB

Orders logical reads:   1,100,000
Users logical reads:      100,000

Sort spill:                 Present
```

Average CPU-core equivalents:

\\[ 64,000\div18,000\approx3.56 \\]

The query uses an average of approximately 3.56 CPU-equivalents across its duration.

This does not prove that the other workers were idle throughout execution, but it suggests that the observed scaling deserves investigation.

## **23.4 Inspect worker distribution**

Assume an expensive parallel subtree has the following row output:

05M10M15M20MW1W2W3W4W5W6W7W8

Total: 35 million records.

Average:

\\[ 35M\div8=4.375M \\]

Maximum worker:

\\[ 18M \\]

Skew factor:

\\[ 18M\div4.375M\approx4.11 \\]

One worker receives more than four times the average output volume.

That worker accounts for approximately 51.4% of the total output.

## **23.5 Optimization A — reduce source access cost**

A candidate covering index:

```
CREATE INDEX idx_orders_status_user_amount
ON dbo.orders (
    status,
    user_id
)
INCLUDE (total_amount);
```

Because 70% of orders qualify, a broad scan may remain appropriate.

The benefit can instead come from accessing a narrower covering structure.

An Index Seek covering 35 million qualifying entries is still a large operation.

## **23.6 Optimization B — aggregate before transferring results**

An alternative plan could perform local aggregation before a final exchange.

```
Finalize Aggregate
  |
Gather Streams
  |
Partial Aggregate
  |
Parallel Hash Join
  |
Parallel access
```

If each of eight workers produces at most 200 partial country states:

\\[ 8\times200=1,600 \\]

Potential exchange-record reduction:

\\[ 35,000,000\div1,600=21,875\times \\]

The optimizer may discover this transformation automatically.

## **23.7 Optimization C — aggregate orders by user first**

If the grouping and join semantics permit, test:

```
;WITH user_order_totals AS (
    SELECT
        user_id,
        COUNT_BIG(*) AS total_orders,
        SUM(total_amount) AS total_revenue
    FROM dbo.orders
    WHERE status = 'completed'
    GROUP BY user_id
)
SELECT
    u.country_code,
    SUM(t.total_orders) AS total_orders,
    SUM(t.total_revenue) AS total_revenue
FROM user_order_totals t
JOIN dbo.users u
    ON u.user_id = t.user_id
GROUP BY u.country_code
OPTION (MAXDOP 4);
```

This assumes that `users.user_id` is unique and that numeric precision and overflow behavior remain compatible.

The join may now process four million user-level summaries instead of 35 million individual order records.

The additional user-level aggregation has a cost, so the transformation must be benchmarked.

## **23.8 Compare MAXDOP values after correcting the query**

Illustrative results:

| MAXDOP | CPU time | Elapsed time | Peak grant | Spill |
| ------ | -------- | ------------ | ---------- | ----- |
| 1      | 14 s     | 16 s         | 128 MiB    | No    |
| 2      | 15 s     | 8.5 s        | 160 MiB    | No    |
| 4      | 17 s     | 5.0 s        | 192 MiB    | No    |
| 8      | 25 s     | 4.6 s        | 320 MiB    | No    |
| 16     | 42 s     | 5.4 s        | 512 MiB    | No    |

Elapsed timeTotal CPU time

0 s15 s30 s45 s124816

DOP 8 produces the fastest isolated execution in this example.

But compared with DOP 4:

```
Elapsed improvement: 0.4 seconds
Additional CPU:      8 seconds
Additional grant:    128 MiB
```

DOP 4 may be a more attractive workload-level choice if five seconds meets the response-time requirement.

## **23.9 SQL Server DOP feedback**

SQL Server 2022 and later support Degree of Parallelism feedback for eligible repeating queries under appropriate configuration.

The feature can use previous execution behavior to identify less efficient parallelism choices.

Inspect:

```
SELECT
    name,
    value
FROM sys.database_scoped_configurations
WHERE name = 'DOP_FEEDBACK';
```

Where supported:

```
SELECT
    plan_id,
    feature_desc,
    state_desc,
    feedback_data
FROM sys.query_store_plan_feedback;
```

DOP feedback requires applicable compatibility and Query Store prerequisites.

It is not a replacement for correct indexes, cardinality estimates or efficient relational query design.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



# **24. Complete PostgreSQL parallel execution investigation**

## **24.1 Capture the plan**

```
EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS
)
SELECT
    u.country_code,
    COUNT(*) AS total_orders,
    SUM(o.total_amount) AS total_revenue
FROM orders o
JOIN users u
    ON u.user_id = o.user_id
WHERE o.status = 'completed'
GROUP BY u.country_code;
```

## **24.2 Before optimization**

Illustrative plan:

```
Finalize GroupAggregate
  (actual time=14500..14510 rows=200 loops=1)

  Group Key: u.country_code

  -> Gather Merge
       (actual rows=600 loops=1)

       Workers Planned: 6
       Workers Launched: 2

       -> Sort
            (actual rows=200 loops=3)
            Sort Key: u.country_code

            -> Partial HashAggregate
                 (actual rows=200 loops=3)

                 Group Key: u.country_code
                 Batches: 1

                 -> Parallel Hash Join
                      (actual rows=11666667 loops=3)

                      Hash Cond:
                        (o.user_id = u.user_id)

                      Buffers:
                        temp read=210000
                        written=210000

                      -> Parallel Seq Scan on orders o

                           (actual rows=11666667 loops=3)

                           Filter:
                             (status = 'completed')

                      -> Parallel Hash
                           Buckets: 524288
                           Batches: 16
                           Memory Usage: 32768kB

                           -> Parallel Seq Scan on users u
                                (actual rows=1666667 loops=3)
```

## **24.3 Normalize actual rows**

| Operator          | Rows per invocation | Loops | Approximate total |
| ----------------- | ------------------- | ----- | ----------------- |
| Users scan        | 1,666,667           | 3     | 5,000,001         |
| Orders scan       | 11,666,667          | 3     | 35,000,001        |
| Hash Join         | 11,666,667          | 3     | 35,000,001        |
| Partial aggregate | 200                 | 3     | 600               |
| Final aggregate   | 200                 | 1     | 200               |

The small one-row differences arise from rounded displayed averages.

## **24.4 Identify the actual problems**

Problem 1: worker shortage.

\\[ 2\div6=33.3\\% \\]

Only one-third of requested additional workers were launched.

Problem 2: hash batching.

```
Batches: 16
```

The hash operation performs multi-batch processing.

Problem 3: temporary activity.

Assuming 8 KiB blocks:

\\[ (210,000+210,000)\times8192 =3,440,640,000\text{ bytes} \\]

Approximately 3.44 GB of reported temporary block-access volume.

The partial aggregation itself is very effective: 35 million joined records become only 600 partial states.

Do not optimize the small Sort immediately above it merely because the plan contains a Sort node.

## **24.5 Controlled alternative**

```
BEGIN;

SET LOCAL max_parallel_workers_per_gather = 2;
SET LOCAL work_mem = '128MB';
SET LOCAL hash_mem_multiplier = 2.0;

EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS
)
SELECT
    u.country_code,
    COUNT(*),
    SUM(o.total_amount)
FROM orders o
JOIN users u
    ON u.user_id = o.user_id
WHERE o.status = 'completed'
GROUP BY u.country_code;

ROLLBACK;
```

This tests a more attainable worker request and increased hash workspace.

Apply changes independently in a rigorous experiment so the benefit of each change can be identified.

Possible comparison:

| Metric                      | Original | Modified |
| --------------------------- | -------- | -------- |
| Additional workers planned  | 6        | 2        |
| Additional workers launched | 2        | 2        |
| Hash batches                | 16       | 2        |
| Temporary block accesses    | 420,000  | 80,000   |
| Final groups                | 200      | 200      |
| Illustrative elapsed time   | 14.5 s   | 6.8 s    |

A lower requested worker count, combined with appropriate memory, can outperform an overoptimistic parallel strategy.

But increasing `work_mem` globally could harm concurrent workload capacity.

# **25. MySQL parallel execution and profiling**

This section is important because MySQL must not be interpreted as a PostgreSQL or SQL Server clone.

## **25.1 What standard MySQL 8.4 supports**

MySQL supports several forms of concurrent and parallel activity.

| Capability                                        | MySQL 8.4 InnoDB                                 |
| ------------------------------------------------- | ------------------------------------------------ |
| Multiple client statements executing concurrently | Yes                                              |
| Background read/write I/O threads                 | Yes                                              |
| Specialized parallel clustered-index reads        | Yes                                              |
| Parallel online DDL operations                    | Yes, where eligible                              |
| General SQL Server-style exchange operators       | No                                               |
| PostgreSQL-style Gather/Gather Merge plans        | No                                               |
| Arbitrary query-level MAXDOP control              | No direct equivalent                             |
| General partial/final worker aggregate trees      | Not normally exposed for ordinary InnoDB queries |

Specialized MySQL analytical platforms, including HeatWave, use different architectures and should be evaluated separately.

## **25.2 Standard MySQL analytical query**

```
EXPLAIN ANALYZE
SELECT
    u.country_code,
    COUNT(*) AS total_orders,
    SUM(o.total_amount) AS total_revenue
FROM orders o
JOIN users u
    ON u.user_id = o.user_id
WHERE o.status = 'completed'
GROUP BY u.country_code;
```

Illustrative plan:

```
-> Table scan on <temporary>
   (actual rows=200 loops=1)

    -> Aggregate using temporary table

        -> Inner hash join
           (o.user_id = u.user_id)
           (actual rows=35000000 loops=1)

            -> Filter: (o.status = 'completed')

                -> Table scan on o
                   (actual rows=50000000 loops=1)

            -> Hash

                -> Table scan on u
                   (actual rows=5000000 loops=1)
```

This plan does not provide evidence of arbitrary intra-query exchange-based execution.

Do not interpret its `loops=1` counters as proof that every storage-engine activity occurred on one operating-system thread.

They describe the recorded iterator invocations.

## **25.3 Specialized InnoDB parallel-read controls**

Inspect:

```
SHOW VARIABLES LIKE 'innodb_parallel_read_threads';
SHOW VARIABLES LIKE 'innodb_read_io_threads';
SHOW VARIABLES LIKE 'innodb_write_io_threads';
```

These settings have different purposes.

`innodb_parallel_read_threads` applies to eligible parallel clustered-index read operations. It is not a general SELECT-query parallelism hint.

MySQL documents these capabilities for operations such as applicable `CHECK TABLE` processing and online DDL scanning.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone+1



## **25.4 Parallel index construction**

In a disposable database, inspect:

```
SHOW VARIABLES LIKE 'innodb_ddl_threads';
SHOW VARIABLES LIKE 'innodb_ddl_buffer_size';
```

An eligible index operation:

```
ALTER TABLE lab_orders
ADD INDEX idx_lab_parallel_ddl (
    user_id,
    total_amount
),
ALGORITHM = INPLACE,
LOCK = NONE;
```

Depending on the operation, server release and table characteristics, the storage engine can use parallel scanning, sorting or loading mechanisms.

The requested algorithm and lock level may be rejected if the operation cannot support them.

Do not use this as evidence that subsequent ordinary joins use the same DDL worker architecture.

## **25.5 MySQL statement CPU profiling**

Inspect Performance Schema statement history.

```
SELECT
    THREAD_ID,
    EVENT_ID,
    EVENT_NAME,

    TIMER_WAIT / 1000000000
        AS elapsed_ms,

    CPU_TIME / 1000000000
        AS thread_cpu_ms,

    ROWS_EXAMINED,
    ROWS_SENT,

    CREATED_TMP_TABLES,
    CREATED_TMP_DISK_TABLES,

    SORT_ROWS,
    SORT_MERGE_PASSES,

    LEFT(SQL_TEXT, 250) AS sql_text

FROM performance_schema.events_statements_history_long

WHERE SQL_TEXT IS NOT NULL

ORDER BY TIMER_START DESC

LIMIT 20;
```

Performance Schema statement durations are represented in picoseconds.

Dividing by one billion converts them to milliseconds.

`CPU_TIME`, where supported and collected, describes the relevant current-thread CPU measurement, rather than necessarily all helper-thread CPU consumption.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



The history-long consumer must be enabled and appropriately configured for useful retained results.

## **25.6 Investigate MySQL thread and wait activity**

```
SELECT
    THREAD_ID,
    PROCESSLIST_ID,
    NAME,
    TYPE,
    PROCESSLIST_STATE,
    THREAD_OS_ID

FROM performance_schema.threads

WHERE TYPE = 'FOREGROUND';
```

For a particular thread:

```
SELECT
    THREAD_ID,
    EVENT_NAME,
    TIMER_WAIT / 1000000000 AS wait_ms,
    OPERATION

FROM performance_schema.events_waits_current

WHERE THREAD_ID = 123;
```

Replace the thread ID with the relevant Performance Schema identifier.

Collect only the instrumentation needed for the investigation. Comprehensive tracing can add overhead.

## **25.7 Application-level parallel execution**

One approach to accelerating suitable MySQL workloads is to divide the calculation into independent queries executed by multiple connections.

For example, partition a report into disjoint user ID ranges.

```
Connection 1: user_id 1–1000000
Connection 2: user_id 1000001–2000000
Connection 3: user_id 2000001–3000000
Connection 4: user_id 3000001–5000000
```

Each connection calculates partial results.

An application or subsequent database operation combines them.

This is not automatically equivalent to native intra-query parallelism.

You must preserve:

- Disjoint or correctly deduplicated input ranges.
- Consistent data visibility across sessions.
- Correct aggregate combination.
- Cancellation and error handling.
- Resource limits.
- Exact distinct-count semantics.

A shared reporting snapshot can be difficult to establish across independent sessions on a changing database.

Do not parallelize financial reports in this manner without explicitly designing consistency guarantees.

# **26. Six-table anchor-query parallel investigation**

We now return to the original query from our database internals handbook.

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

For SQL Server, adapt the date expression, Boolean comparison and final limit to `DATEADD`, the appropriate BIT comparison and `TOP (5)`.

For MySQL, use `NOW() - INTERVAL 90 DAY`.

## **26.1 Illustrative row flow**

| Stage                              | Actual records |
| ---------------------------------- | -------------- |
| Eligible users                     | 400,000        |
| Recent completed orders            | 10,000,000     |
| Orders belonging to eligible users | 800,000        |
| Matching order items               | 2,400,000      |
| Published-product items            | 1,800,000      |
| Join with reviews                  | 72,000,000     |
| Category groups                    | 4,500          |
| Groups surviving HAVING            | 1,800          |
| Final output                       | 5              |

These are the teaching assumptions used to investigate the anchor query, not measured production distributions.

## **26.2 Potential SQL Server parallel plan**

Conceptual parallel plan. Actual placement of exchanges and distinct-processing operators depends on optimiser transformations and execution mode.

## **26.3 Where the real parallel problem originates**

The original reviews join produces:

\\[ 72M\div1.8M=40\times \\]

more intermediate records.

Parallelism distributes that work but does not eliminate it.

At 64 bytes per transferred record:

\\[ 72M\times64=4.608\text{ GB} \\]

If a particular plan moves that complete relation across two communication boundaries, the modeled total payload movement is:

\\[ 2\times4.608=9.216\text{ GB} \\]

This excludes exchange overhead and does not claim nine gigabytes of physical network or disk I/O.

The fundamental issue remains the expanded relational result.

## **26.4 Review-key skew**

Imagine a popular product has:

```
Qualifying order items:      20,000
Reviews:                     10,000
```

Its join combinations:

\\[ 20,000\times10,000=200,000,000 \\]

This separate hot-key stress scenario alone exceeds the total join size in our ordinary teaching workload.

If the execution strategy assigns that product to one hash partition, a single worker may receive an enormous share of the join work.

Adding more workers does not split that product automatically under ordinary hash-key partitioning.

## **26.5 Reduce fan-out before parallel processing**

As established in Lessons 04–06, we can factor the original mathematics through review summaries.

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

HAVING
    SUM(rs.rating_sum)
    / NULLIF(SUM(rs.rating_count), 0) > 4.0

ORDER BY
    total_revenue DESC,
    c.category_id

LIMIT 5;
```

This intentionally preserves the original review-weighted mathematics, subject to numeric precision, overflow and rounding compatibility.

Apply the same deterministic secondary ordering to the baseline when validating tied categories.

The likely business error in multiplying revenue by review count must be corrected separately using independent sales and rating aggregates.

## **26.6 Parallelism becomes more effective after relational optimization**

### **Intermediate workload before and after factorization**

Original join output

**72M rows**

Factorized join output

**1.8M rows**

Intermediate row reduction

# **97.5%**

Payload reduction at equal width

# **40×**

The review-summary aggregation has its own cost. Only the affected downstream join-output volume is compared here.

Suppose we benchmark the following illustrative alternatives:

| Strategy                  | CPU time | Elapsed time |
| ------------------------- | -------- | ------------ |
| Original serial plan      | 120 s    | 150 s        |
| Original parallel DOP 8   | 180 s    | 45 s         |
| Original parallel DOP 16  | 260 s    | 41 s         |
| Factorized serial plan    | 15 s     | 18 s         |
| Factorized parallel DOP 4 | 18 s     | 6 s          |

CPU time

Elapsed time

0 s70 s140 s210 s280 sOriginal serialOriginal DOP 8Original DOP 16Factorized serialFactorized DOP 4

The factorized serial query is faster than the original DOP 16 query.

This demonstrates the fundamental optimization hierarchy:

**Eliminate unnecessary work before attempting to execute that work in parallel.**

# **27. Advanced parallel execution anti-patterns**

| Anti-pattern                                    | Typical symptom                        | Candidate correction                   |
| ----------------------------------------------- | -------------------------------------- | -------------------------------------- |
| Increasing MAXDOP blindly                       | Higher CPU without lower elapsed time  | Benchmark multiple degrees             |
| Very low parallel cost threshold                | Too many small queries using workers   | Workload-based threshold tuning        |
| High DOP for every OLTP query                   | Worker pressure and poor concurrency   | Selective query-level controls         |
| Ignoring worker availability                    | Workers Launched below Workers Planned | Investigate shared worker capacity     |
| Ignoring hot keys                               | One worker dominates execution         | Correct grain or distribution strategy |
| Broadcasting large inputs                       | Duplicated memory and processing       | Compare partitioned alternatives       |
| Gathering millions of raw records               | Leader/coordinator bottleneck          | Partial aggregation                    |
| Wide exchanged records                          | High communication overhead            | Reduce retained payload                |
| Repeated private hash builds                    | Duplicated memory and work             | Investigate shared hash strategies     |
| Raising work_mem globally                       | Excessive concurrent allocation        | Session-specific experiments           |
| Treating CXPACKET as the root cause             | Unnecessary global DOP changes         | Inspect producer/consumer behavior     |
| Summing parallel operator times                 | Incorrect runtime calculation          | Understand timing scope and overlap    |
| Ignoring execution mode                         | High CPU for analytical workloads      | Evaluate eligible batch execution      |
| Parallelizing incorrect joins                   | Faster production of unnecessary rows  | Correct relational semantics           |
| Benchmarking one isolated request               | Poor real-world throughput             | Concurrent workload testing            |
| Splitting MySQL reports without snapshot design | Inconsistent aggregated results        | Explicit consistency strategy          |

# **28. Practical laboratories**

The following laboratories reuse the one-million-order dataset created in Lesson 06.

Use a disposable database. No knowledge assessment is included.

A one-million-row table is sufficient for many introductory experiments, but some parallel plans, spills or scaling effects may require larger datasets and adequate hardware resources.

## **28.1 Laboratory measurement protocol**

Before each experiment, establish:

| Measurement                     | Record |
| ------------------------------- | ------ |
| Database engine and version     |        |
| CPU topology                    |        |
| Available logical CPUs          |        |
| Database memory configuration   |        |
| Table row count                 |        |
| Existing indexes                |        |
| Query text and parameter values |        |
| Concurrent workload             |        |
| Cache condition                 |        |
| Number of repeated executions   |        |

Avoid clearing production buffer caches or globally changing configuration merely to reproduce a laboratory result.

## **Laboratory 01 — SQL Server serial versus parallel execution**

**Objective:** Observe the relationship between DOP, CPU time and elapsed time.

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT
    status,
    COUNT_BIG(*) AS total_orders,
    SUM(total_amount) AS total_revenue
FROM lab_orders
GROUP BY status
OPTION (MAXDOP 1);
```

Repeat with:

```
OPTION (MAXDOP 2);
```

Then:

```
OPTION (MAXDOP 4);
```

And, if hardware permits:

```
OPTION (MAXDOP 8);
```

Replace the existing OPTION clause rather than appending a second clause.

Enable the actual execution plan.

| MAXDOP | Actual DOP | CPU ms | Elapsed ms | Logical reads |
| ------ | ---------- | ------ | ---------- | ------------- |
| 1      |            |        |            |               |
| 2      |            |        |            |               |
| 4      |            |        |            |               |
| 8      |            |        |            |               |

Calculate the speedup and CPU multiplier relative to the serial baseline.

Expected learning outcome: elapsed time and CPU consumption may move in different directions.

## **Laboratory 02 — PostgreSQL serial versus parallel aggregation**

```
BEGIN;

SET LOCAL max_parallel_workers_per_gather = 0;

EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS
)
SELECT
    status,
    COUNT(*),
    SUM(total_amount)
FROM lab_orders
GROUP BY status;

ROLLBACK;
```

Repeat in separate transactions with:

```
SET LOCAL max_parallel_workers_per_gather = 2;
```

And:

```
SET LOCAL max_parallel_workers_per_gather = 4;
```

If the optimizer does not consider a parallel plan on the laboratory dataset, test lower parallel setup and tuple costs locally.

Compare:

| Measurement             | Serial | 2 additional workers | 4 additional workers |
| ----------------------- | ------ | -------------------- | -------------------- |
| Workers planned         |        |                      |                      |
| Workers launched        |        |                      |                      |
| Actual scan invocations |        |                      |                      |
| Partial Aggregate       |        |                      |                      |
| Gather output rows      |        |                      |                      |
| Execution Time          |        |                      |                      |

## **Laboratory 03 — Observe Gather Merge**

PostgreSQL:

```
BEGIN;

SET LOCAL max_parallel_workers_per_gather = 4;
SET LOCAL min_parallel_table_scan_size = 0;
SET LOCAL parallel_setup_cost = 0;
SET LOCAL parallel_tuple_cost = 0;

EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS
)
SELECT
    order_id,
    user_id,
    total_amount
FROM lab_orders
ORDER BY total_amount + order_id;

ROLLBACK;
```

The expression-based ordering reduces the likelihood that an existing ordinary index supplies the requested order.

Inspect:

```
Gather or Gather Merge
Worker-specific Sort
Sort Method
Memory / Disk
Worker actual rows
Startup time
Total execution time
```

The planner may choose a serial Sort above Gather instead of Gather Merge.

Compare the alternatives rather than assuming the desired operator must appear.

## **Laboratory 04 — PostgreSQL ordinary Hash versus Parallel Hash**

```
BEGIN;

SET LOCAL max_parallel_workers_per_gather = 4;
SET LOCAL min_parallel_table_scan_size = 0;
SET LOCAL parallel_setup_cost = 0;
SET LOCAL parallel_tuple_cost = 0;

SET LOCAL enable_nestloop = off;
SET LOCAL enable_mergejoin = off;
SET LOCAL enable_parallel_hash = on;

EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS
)
SELECT COUNT(*)
FROM lab_orders o
JOIN lab_users u
    ON u.user_id = o.user_id;

ROLLBACK;
```

Repeat with:

```
SET LOCAL enable_parallel_hash = off;
```

Compare:

| Measurement                      | Parallel Hash enabled | Parallel Hash disabled |
| -------------------------------- | --------------------- | ---------------------- |
| Selected join operator           |                       |                        |
| Shared or private hash structure |                       |                        |
| Build-side loops                 |                       |                        |
| Build-side rows                  |                       |                        |
| Hash batches                     |                       |                        |
| Temporary activity               |                       |                        |
| Execution Time                   |                       |                        |

A small users relation may make separate private hash builds cheaper.

The experiment is intended to demonstrate cost-based behavior.

## **Laboratory 05 — Partial aggregation effectiveness**

Run two queries.

Low grouping cardinality:

```
SELECT
    status,
    SUM(total_amount)
FROM lab_orders
GROUP BY status;
```

Higher grouping cardinality:

```
SELECT
    user_id,
    SUM(total_amount)
FROM lab_orders
GROUP BY user_id;
```

For SQL Server, use an appropriate MAXDOP query hint.

For PostgreSQL, capture parallel plans with EXPLAIN ANALYZE.

Measure:

```
Source rows
Local groups
Rows transferred through exchange or Gather
Final group count
Memory usage
Temporary storage
Elapsed time
```

Observe the reduction achieved before the communication boundary.

## **Laboratory 06 — Reproduce hot-key skew**

Create a dedicated test relation.

PostgreSQL:

```
CREATE TABLE lab_skew AS
SELECT
    n AS order_id,

    CASE
        WHEN n <= 850000 THEN 1
        ELSE 2 + (n % 10000)
    END AS user_id,

    CAST(10 + n % 100 AS DECIMAL(12,2))
        AS total_amount

FROM generate_series(1, 1000000) AS g(n);

ANALYZE lab_skew;
```

SQL Server, using the existing million-row laboratory orders:

```
SELECT
    order_id,

    CASE
        WHEN order_id <= 850000 THEN 1
        ELSE 2 + (order_id % 10000)
    END AS user_id,

    total_amount

INTO dbo.lab_skew

FROM dbo.lab_orders;
```

MySQL:

```
CREATE TABLE lab_skew AS
SELECT
    order_id,

    CASE
        WHEN order_id <= 850000 THEN 1
        ELSE 2 + MOD(order_id, 10000)
    END AS user_id,

    total_amount

FROM lab_orders;
```

Verify:

```
SELECT
    user_id,
    COUNT(*) AS order_count
FROM lab_skew
GROUP BY user_id
ORDER BY order_count DESC;
```

Expected hot-key count:

```
user_id = 1
850,000 records
```

Then execute:

```
SELECT
    user_id,
    SUM(total_amount)
FROM lab_skew
GROUP BY user_id;
```

On SQL Server, inspect any Repartition Streams and per-thread distribution.

On PostgreSQL, observe whether local partial aggregation reduces the hot-key data before final processing.

A hot input key does not necessarily cause skew at every downstream operator. Effective local aggregation can remove much of the problem.

## **Laboratory 07 — Two-stage aggregation**

Use the `lab_skew` relation.

Baseline:

```
SELECT
    user_id,
    SUM(total_amount) AS revenue
FROM lab_skew
GROUP BY user_id;
```

Alternative:

```
WITH partial_totals AS (
    SELECT
        user_id,
        order_id % 16 AS bucket,
        SUM(total_amount) AS revenue
    FROM lab_skew
    GROUP BY
        user_id,
        order_id % 16
)
SELECT
    user_id,
    SUM(revenue) AS revenue
FROM partial_totals
GROUP BY user_id;
```

Compare:

| Evidence                   | Ordinary grouping | Two-stage grouping |
| -------------------------- | ----------------- | ------------------ |
| Output equivalence         |                   |                    |
| Worker skew                |                   |                    |
| Number of aggregate states |                   |                    |
| Exchange volume            |                   |                    |
| Memory consumption         |                   |                    |
| Elapsed time               |                   |                    |

The alternative may be worse if ordinary partial aggregation already handles the workload efficiently.

## **Laboratory 08 — Row mode versus batch mode in SQL Server**

Use a supported SQL Server instance and an appropriate compatibility level.

```
SELECT
    user_id,
    COUNT_BIG(*) AS order_count,
    SUM(total_amount) AS revenue
FROM lab_orders
GROUP BY user_id
OPTION (MAXDOP 4);
```

Compare with:

```
SELECT
    user_id,
    COUNT_BIG(*) AS order_count,
    SUM(total_amount) AS revenue
FROM lab_orders
GROUP BY user_id
OPTION (
    MAXDOP 4,
    USE HINT('DISALLOW_BATCH_MODE')
);
```

Inspect:

```
Actual Execution Mode
Actual Number of Batches
Actual DOP
Actual CPU time
Elapsed time
Memory grant
Spill warnings
```

Batch mode may not be selected on a small table or unsupported configuration.

## **Laboratory 09 — Parallel workspace pressure**

PostgreSQL:

```
BEGIN;

SET LOCAL max_parallel_workers_per_gather = 4;
SET LOCAL min_parallel_table_scan_size = 0;
SET LOCAL parallel_setup_cost = 0;
SET LOCAL parallel_tuple_cost = 0;
SET LOCAL work_mem = '64kB';

EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS
)
SELECT
    order_id,
    total_amount
FROM lab_orders
ORDER BY total_amount + order_id;

ROLLBACK;
```

Repeat with:

```
SET LOCAL work_mem = '64MB';
```

Observe whether multiple participants spill, whether one participant dominates and how workspace changes affect total execution.

Avoid treating the sum of worker disk-space figures as identical to total temporary read/write traffic.

## **Laboratory 10 — Observe live parallel workers**

Use two database connections.

Connection A runs a sufficiently large controlled analytical query.

Connection B monitors execution.

SQL Server:

```
SELECT
    r.session_id,
    r.dop,
    r.parallel_worker_count,
    r.cpu_time,
    r.total_elapsed_time,
    r.wait_type
FROM sys.dm_exec_requests r
WHERE r.session_id <> @@SPID;
```

Then inspect:

```
SELECT
    session_id,
    exec_context_id,
    task_state,
    scheduler_id
FROM sys.dm_os_tasks
WHERE session_id = 57;
```

PostgreSQL:

```
SELECT
    pid,
    leader_pid,
    backend_type,
    wait_event_type,
    wait_event,
    state
FROM pg_stat_activity
WHERE backend_type = 'parallel worker';
```

Capture several snapshots while the query executes.

Observe how worker and wait information changes over time.

## **Laboratory 11 — MySQL statement CPU and elapsed profiling**

Run:

```
SELECT
    user_id,
    SUM(total_amount) AS revenue
FROM lab_orders
WHERE status = 'completed'
GROUP BY user_id;
```

Find the current Performance Schema thread:

```
SELECT THREAD_ID
FROM performance_schema.threads
WHERE PROCESSLIST_ID = CONNECTION_ID();
```

Then retrieve statement history for that thread.

```
SELECT
    EVENT_ID,
    TIMER_WAIT / 1000000000 AS elapsed_ms,
    CPU_TIME / 1000000000 AS thread_cpu_ms,
    ROWS_EXAMINED,
    ROWS_SENT,
    CREATED_TMP_DISK_TABLES,
    SORT_MERGE_PASSES,
    LEFT(SQL_TEXT, 200) AS sql_text
FROM performance_schema.events_statements_history
WHERE THREAD_ID = (
    SELECT THREAD_ID
    FROM performance_schema.threads
    WHERE PROCESSLIST_ID = CONNECTION_ID()
)
ORDER BY EVENT_ID DESC;
```

Compare the actual statement with EXPLAIN ANALYZE.

Expected learning outcome: MySQL's useful profiling information comes from iterator statistics and statement/resource instrumentation rather than general exchange-operator worker trees.

## **Laboratory 12 — Latency versus throughput under concurrency**

Run the same analytical query using different concurrency levels.

For example:

```
1 concurrent client
4 concurrent clients
8 concurrent clients
16 concurrent clients
```

For SQL Server, compare MAXDOP 1, 4 and 8.

For PostgreSQL, compare zero, two and four additional workers per Gather.

For MySQL, compare ordinary concurrent session execution using the same SQL and dataset.

Use an appropriate client benchmark harness and consistent transaction settings.

Record:

| Concurrent clients | Parallel setting | Queries/sec | p50 | p95 | p99 | CPU |
| ------------------ | ---------------- | ----------- | --- | --- | --- | --- |
| 1                  |                  |             |     |     |     |     |
| 4                  |                  |             |     |     |     |     |
| 8                  |                  |             |     |     |     |     |
| 16                 |                  |             |     |     |     |     |

The goal is to discover the setting that satisfies workload-level requirements, not merely the setting that makes a single request finish fastest.

## **Laboratory 13 — Complete parallel anchor-query investigation**

Compare the original and factorized six-table queries.

| Variant | Query shape                 | Parallel strategy    |
| ------- | --------------------------- | -------------------- |
| A       | Original                    | Serial               |
| B       | Original                    | Moderate parallelism |
| C       | Original                    | Higher parallelism   |
| D       | Factorized review summaries | Serial               |
| E       | Factorized review summaries | Moderate parallelism |

For SQL Server, use query-level MAXDOP controls.

For PostgreSQL, use session-local parallel-worker settings.

For MySQL, compare the query shapes directly; do not invent equivalent MAXDOP settings.

Capture:

```
Actual output from each join
Rows transferred across communication boundaries
Per-worker row distribution
Estimated versus actual cardinality
Actual execution mode
Hash batches
Sort spills
Temporary-storage activity
CPU time where available
Elapsed time
Complete result equivalence
```

Measure multiple executions with a fixed date cutoff.

The central experiment is to determine whether reducing the total work is more effective than adding execution resources.

## **Laboratory progress tracker**

### **Lesson 07 practical laboratories**

0 / 13 completed

01 — SQL Server serial vs parallel

02 — PostgreSQL serial vs parallel

03 — Gather Merge

04 — Ordinary Hash vs Parallel Hash

05 — Partial aggregation

06 — Hot-key skew

07 — Two-stage aggregation

08 — Row mode vs batch mode

09 — Parallel workspace pressure

10 — Live worker monitoring

11 — MySQL statement profiling

12 — Concurrency and throughput

13 — Six-table anchor query

&#x20;Copy progress checklist

# **29. Production parallel-performance troubleshooting framework**

## **29.1 Universal investigation workflow**

1

**Establish the workload baseline**

Measure elapsed time, CPU, throughput and latency percentiles.

2

**Capture the actual execution plan**

Identify parallel boundaries, execution mode and actual worker count.

3

**Normalize operator counters**

Distinguish per-worker averages, cumulative totals and invocation counts.

4

**Locate large data movement**

Inspect rows and retained width crossing Gather or exchange operators.

5

**Investigate distribution skew**

Compare worker rows, CPU, elapsed time and temporary activity.

6

**Check resource availability**

Worker pool, CPU scheduling, memory grants and storage capacity.

7

**Identify serial bottlenecks**

Final aggregation, sorting, result delivery or nonparallel subtrees.

8

**Reduce unnecessary work**

Correct join fan-out, improve access and aggregate before transferring data.

9

**Benchmark alternative parallel degrees**

Use controlled query-level or session-level experiments.

10

**Validate concurrent workload behavior**

Confirm correctness, throughput, p95/p99 latency and resource stability.

## **29.2 Parallel root-cause decision matrix**

| Observation                                   | First investigation                                 | Potential correction                         |
| --------------------------------------------- | --------------------------------------------------- | -------------------------------------------- |
| CPU much greater than elapsed                 | Normal parallel work or excessive CPU               | Compare CPU efficiency and DOP               |
| Low CPU, high elapsed                         | Blocking, I/O, memory or synchronization waits      | Investigate wait dependencies                |
| One worker processes most records             | Data or join skew                                   | Correct distribution or reduce fan-out       |
| Gather processes enormous output              | Consumer bottleneck                                 | Reduce rows before gathering                 |
| PostgreSQL launches too few workers           | Shared worker capacity                              | Adjust workload or appropriate worker limits |
| SQL Server THREADPOOL                         | Worker exhaustion or blocking                       | Reduce worker demand and resolve blocking    |
| High runnable queues                          | CPU scheduling pressure                             | Reduce unnecessary work or concurrency       |
| One parallel Sort spills                      | Uneven partition size                               | Investigate worker distribution              |
| All workers spill                             | Insufficient effective workspace or excessive input | Reduce input or test memory                  |
| Private hash builds repeated                  | Duplicated build work                               | Compare shared-hash alternatives             |
| Higher DOP produces little benefit            | Serial bottleneck or saturated resource             | Investigate Amdahl's Law constraints         |
| Batch mode sharply reduces CPU                | Execution-mode efficiency                           | Evaluate eligibility and plan stability      |
| Fast isolated query, slow concurrent workload | Resource competition                                | Tune for workload throughput                 |
| MySQL has no Gather operator                  | Different execution architecture                    | Use MySQL-specific profiling                 |

# **30. Parallel execution, throughput and tail latency**

A common production mistake is optimizing every query individually without considering resource sharing.

Suppose a 16-CPU server must support both OLTP requests and analytical reports.

An analytical query at DOP 16 might complete rapidly when executed alone.

But several such queries executing concurrently can consume substantial CPU, workers and workspace.

## **30.1 CPU-capacity model**

Assume:

```
Available CPU capacity: 16 CPU-seconds per second
CPU consumed per report: 20 CPU-seconds
```

Ideal CPU-limited maximum throughput:

\\[ 16\div20=0.8\text{ reports/second} \\]

Now suppose higher DOP reduces isolated elapsed time but increases CPU work to 40 CPU-seconds per report.

\\[ 16\div40=0.4\text{ reports/second} \\]

The individual query may finish sooner, while the theoretical CPU-limited throughput falls by half.

This model assumes CPU is the only bottleneck and ignores other workloads.

## **30.2 Interactive workload throughput model**

### **CPU-limited reporting throughput**

Available logical CPU-equivalents

**16**

CPU-seconds per report

**20 s**

CPU capacity reserved for other work

**25%**

Incoming reporting demand

**1.0/s**

Modeled CPU-limited throughput

# **0.60/s**

CPU demand / capacity

# **167%**

**Demand exceeds modeled CPU capacity.**

Idealized steady-state capacity model. Does not model I/O, locking, worker shortages, memory pressure or scheduling efficiency.

## **30.3 Tail latency comparison**

Illustrative workload benchmark:

| Metric                   | High parallelism policy | Balanced policy |
| ------------------------ | ----------------------- | --------------- |
| Isolated report duration | 4.6 s                   | 5.0 s           |
| OLTP p50                 | 8 ms                    | 7 ms            |
| OLTP p95                 | 280 ms                  | 35 ms           |
| OLTP p99                 | 4,500 ms                | 180 ms          |
| CPU utilization          | 96%                     | 72%             |
| Worker pressure          | High                    | Lower           |

High parallelism

Balanced parallelism

0 ms1.5K ms3K ms4.5K ms6K msp50p95p99

The balanced policy makes the isolated report slightly slower but substantially improves transactional tail latency in this constructed example.

That is often a worthwhile trade-off for mixed enterprise workloads.

For production benchmarking, collect true latency distributions through the application, benchmark harness or suitable monitoring infrastructure. Mean execution time is not a substitute for p95 or p99.

# **31. Lesson 07 — Reference cheat sheet**

## **31.1 Cross-database parallel operator translation**

| Concept                    | SQL Server                     | PostgreSQL                                               | MySQL 8.4                                  |
| -------------------------- | ------------------------------ | -------------------------------------------------------- | ------------------------------------------ |
| Parallel execution control | MAXDOP                         | Workers per Gather                                       | No general equivalent                      |
| Parallel plan eligibility  | Estimated cost and eligibility | Parallel costing and safety                              | Different execution architecture           |
| One-to-many distribution   | Distribute Streams             | Parallel-aware work allocation, different implementation | No direct equivalent                       |
| Key-based redistribution   | Repartition Streams            | No general equivalent exposed exchange operator          | No direct equivalent                       |
| Result gathering           | Gather Streams                 | Gather                                                   | No general equivalent                      |
| Ordered gathering          | Ordered Gather Streams         | Gather Merge                                             | No general equivalent                      |
| Parallel table scan        | Parallel Scan                  | Parallel Seq Scan                                        | Specialized storage-engine operations      |
| Parallel hash processing   | Parallel Hash Match            | Parallel Hash Join                                       | Ordinary Hash Join, different architecture |
| Partial aggregation        | Local/global aggregation       | Partial/Finalize Aggregate                               | No general equivalent worker tree          |
| Batch execution            | Row/Batch Mode                 | Primarily tuple-oriented execution                       | Different iterator/storage mechanisms      |
| Worker diagnostics         | Actual plan and DMVs           | EXPLAIN VERBOSE and activity views                       | Performance Schema threads                 |
| CPU measurement            | STATISTICS TIME and DMVs       | Supplemental monitoring                                  | Statement/thread instrumentation           |
| Historical performance     | Query Store                    | pg_stat_statements                                       | Performance Schema digest summaries        |

## **31.2 Essential calculations**

| Metric                        | Formula                                            |
| ----------------------------- | -------------------------------------------------- |
| Elapsed-time speedup          | Serial elapsed / parallel elapsed                  |
| CPU work multiplier           | Parallel CPU / serial CPU                          |
| Average CPU equivalents       | CPU time / elapsed time                            |
| Nominal parallel efficiency   | Speedup / execution degree                         |
| Amdahl speedup                | 1 / ((1 − f) + f/P)                                |
| Maximum Amdahl speedup        | 1 / serial fraction                                |
| Skew factor                   | Largest worker load / average load                 |
| Skew-limited speedup          | Total load / largest worker load                   |
| Worker fulfillment            | Workers launched / workers planned                 |
| Exchange payload              | Transferred rows × retained width                  |
| Partial aggregation reduction | Input records / partial-state records              |
| Normalized PostgreSQL rows    | Actual rows × loops                                |
| Temporary block-access volume | Temp reads and writes × block size                 |
| Modeled worker demand         | Concurrent requests × workers required per request |
| CPU-limited throughput        | Available CPU capacity / CPU per request           |

## **31.3 What to inspect for every parallel plan**

**Worker availability**

Actual DOP · Workers Planned · Workers Launched · Reserved workers · Scheduler queues

Did the query obtain the execution resources the plan expected?

**Data movement**

Gather rows · Repartition rows · Distribution keys · Retained row width · Communication waits

How much data is being transferred between execution participants?

**Work distribution**

Per-worker records · CPU time · Elapsed time · Build/probe sizes · Spilled partitions

Is the workload genuinely distributed or concentrated on one participant?

**Resource efficiency**

Total CPU · Wall-clock time · Memory grant · Independent workspaces · Temporary I/O

Does the latency improvement justify the additional resources?

**Serial bottlenecks**

Final aggregation · Ordered gathering · Client output · Nonparallel subtrees · Blocking operations

Which stage limits the benefit of additional execution participants?

# **32. Official technical references**

## **SQL Server**

| Documentation                                                                                                                                                                                             | Focus                                |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------ |
| [Query processing architecture guide](https://learn.microsoft.com/en-us/sql/relational-databases/query-processing-architecture-guide?utm_source=chatgpt.com)                                              | Execution engines and parallel plans |
| [Thread and task architecture](https://learn.microsoft.com/en-us/sql/relational-databases/thread-and-task-architecture-guide?utm_source=chatgpt.com)                                                      | Worker allocation and scheduling     |
| [MAXDOP configuration](https://learn.microsoft.com/en-us/sql/database-engine/configure-windows/configure-the-max-degree-of-parallelism-server-configuration-option?utm_source=chatgpt.com)                | Parallel degree controls             |
| [Cost threshold for parallelism](https://learn.microsoft.com/en-us/sql/database-engine/configure-windows/configure-the-cost-threshold-for-parallelism-server-configuration-option?utm_source=chatgpt.com) | Parallel plan eligibility            |
| [Intelligent Query Processing](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing?utm_source=chatgpt.com)                                                | Batch mode and adaptive features     |
| [DOP feedback](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing-degree-parallelism-feedback?utm_source=chatgpt.com)                                    | Adaptive parallelism                 |
| [Wait statistics](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-wait-stats-transact-sql?utm_source=chatgpt.com)                                    | Parallel and resource waits          |
| [Scheduler diagnostics](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-schedulers-transact-sql?utm_source=chatgpt.com)                              | Runnable queues and workers          |

## **PostgreSQL**

| Documentation                                                                                                       | Focus                                 |
| ------------------------------------------------------------------------------------------------------------------- | ------------------------------------- |
| [How Parallel Query Works](https://www.postgresql.org/docs/18/how-parallel-query-works.html?utm_source=chatgpt.com) | Gather and leader participation       |
| [Parallel Plans](https://www.postgresql.org/docs/18/parallel-plans.html?utm_source=chatgpt.com)                     | Parallel scans, joins and aggregation |
| [Parallel Safety](https://www.postgresql.org/docs/18/parallel-safety.html?utm_source=chatgpt.com)                   | Execution eligibility                 |
| [Query Planning Configuration](https://www.postgresql.org/docs/18/runtime-config-query.html?utm_source=chatgpt.com) | Parallel costing                      |
| [Resource Consumption](https://www.postgresql.org/docs/18/runtime-config-resource.html?utm_source=chatgpt.com)      | Worker limits and workspace           |
| [Monitoring Database Activity](https://www.postgresql.org/docs/18/monitoring-stats.html?utm_source=chatgpt.com)     | Wait events and worker monitoring     |
| [pg_stat_statements](https://www.postgresql.org/docs/18/pgstatstatements.html?utm_source=chatgpt.com)               | Historical execution statistics       |

## **MySQL**

| Documentation                                                                                                                       | Focus                              |
| ----------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------- |
| [InnoDB System Variables](https://dev.mysql.com/doc/refman/8.4/en/innodb-parameters.html?utm_source=chatgpt.com)                    | Specialized parallel-read controls |
| [Parallel Online DDL](https://dev.mysql.com/doc/refman/8.4/en/online-ddl-parallel-thread-configuration.html?utm_source=chatgpt.com) | Index-construction parallelism     |
| [EXPLAIN](https://dev.mysql.com/doc/refman/8.4/en/explain.html?utm_source=chatgpt.com)                                              | Iterator execution profiling       |
| [Performance Schema](https://dev.mysql.com/doc/refman/8.4/en/performance-schema.html?utm_source=chatgpt.com)                        | Runtime instrumentation            |
| [Statement Event Tables](https://dev.mysql.com/doc/refman/8.4/en/performance-schema-statement-tables.html?utm_source=chatgpt.com)   | Statement statistics               |
| [Query Profiling](https://dev.mysql.com/doc/refman/8.4/en/performance-schema-query-profiling.html?utm_source=chatgpt.com)           | Statement and stage investigation  |

**Validation scope:** The lesson uses modern SQL Server, PostgreSQL 18 and MySQL 8.4 InnoDB, rather than assuming identical capabilities across all versions and editions. Version-specific mechanisms were checked against official documentation. The plans, worker distributions, benchmark figures and memory models are constructed teaching examples. The laboratories have not been executed on live instances, so actual operator selection and resource consumption must be validated in your environment.

# **33. What you must remember from Lesson 07**

| Principle                                                    | Meaning                                              |
| ------------------------------------------------------------ | ---------------------------------------------------- |
| Parallelism reduces elapsed time, not necessarily total work | More workers may consume additional CPU              |
| DOP is not total worker count                                | Complex plans can require multiple worker groups     |
| Gather is a potential bottleneck                             | One consumer may limit many producers                |
| Repartitioning is not free                                   | Moving large intermediate records consumes resources |
| Skew limits speedup                                          | The slowest worker can determine completion time     |
| Batch mode and parallelism are different                     | Improve processing efficiency independently          |
| Parallel waits are not automatically bad                     | Coordination is inherent in parallel execution       |
| More memory per worker affects concurrency                   | Avoid tuning one query at the expense of the system  |
| MySQL uses a different execution architecture                | Do not invent exchange-operator equivalents          |
| Reducing total work is usually the stronger optimization     | Correct cardinality and relational grain first       |

The most important mental model is:

**1**

**Eliminate unnecessary work**

Correct filters, joins and aggregation grain.

**2**

**Make required work cheaper**

Improve indexes, execution mode and row width.

**3**

**Distribute the remaining work**

Choose appropriate parallel operators and degree.

**4**

**Balance execution participants**

Control skew, communication and memory.

**5**

**Validate the complete workload**

Measure correctness, CPU, throughput and latency.

# **Next lesson — Lesson 08**

## **Cardinality Estimation, Statistics, Histograms & Optimizer Internals**

We have now completed the major physical execution operators.

The next lesson begins the next major stage of our learning roadmap: understanding why the optimiser chooses those operators in the first place.

Cardinality estimation is arguably one of the most important topics in database query-performance engineering.

**Histograms**

Understand value distributions and frequency estimates.

**Cardinality errors**

Find the earliest estimate that causes a bad plan.

**Column correlation**

Why independent-predicate assumptions fail.

**Cost-based selection**

Understand how estimates drive physical plan choices.

## **Lesson 08 roadmap**

| Topic                    | Deep-dive focus                                           |
| ------------------------ | --------------------------------------------------------- |
| Cardinality estimation   | Predicted versus actual rows                              |
| Selectivity              | Predicate filtering mathematics                           |
| Density                  | Value-frequency assumptions                               |
| NDV                      | Number of distinct values                                 |
| Histograms               | Buckets, boundaries and frequencies                       |
| SQL Server statistics    | Histogram, density vector, statistics objects             |
| PostgreSQL statistics    | MCV lists, histograms, n_distinct, correlation            |
| MySQL statistics         | Persistent index statistics and histograms                |
| Sampling                 | Statistics accuracy versus collection cost                |
| Stale statistics         | Data modifications and estimate degradation               |
| Ascending-key problem    | Newly inserted values outside known distributions         |
| Column correlation       | Why multiple predicates are difficult to estimate         |
| Extended statistics      | Dependencies, MCV and multicolumn distinct estimates      |
| Join cardinality         | Frequency distributions and containment assumptions       |
| Group cardinality        | Predicting GROUP BY and DISTINCT output                   |
| Q-error                  | Measuring estimation accuracy                             |
| Error propagation        | How an early estimate error affects the entire tree       |
| Parameter sensitivity    | Different values requiring different execution strategies |
| Memory grants            | How incorrect estimates contribute to spills              |
| Join algorithm selection | Why Nested Loop may be selected incorrectly               |
| Optimizer search space   | Alternatives, pruning and plan selection                  |
| Six-table anchor query   | Complete cardinality-estimation investigation             |
| Practical laboratories   | Reproduce and correct estimation errors                   |

Start Lesson 08 — Cardinality Estimation & Statistics&#x20;
