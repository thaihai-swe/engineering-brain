---
status: learning
tags: [databases, query-profiler, runtime-and-storage]
updated: 2026-12
---

# **Lesson 12 — CPU Architecture, SQLOS Scheduling, Wait Statistics, Blocking & Runtime Performance Diagnostics**

Phase 4 — Database Runtime Internals & Resource Performance Engineering

In Lesson 11, we investigated memory architecture, buffer pools, execution workspaces, resource semaphores, temporary storage and disk spills.

Now we will investigate how database engines actually schedule and execute work, coordinate concurrent transactions and wait for resources.

Consider five queries that each take 30 seconds to complete.

| Query | CPU time    | Elapsed time | Actual bottleneck        |
| ----- | ----------- | ------------ | ------------------------ |
| A     | 29 seconds  | 30 seconds   | CPU-intensive processing |
| B     | 0.2 seconds | 30 seconds   | Transaction blocking     |
| C     | 2 seconds   | 30 seconds   | Storage I/O              |
| D     | 0.1 seconds | 30 seconds   | Memory admission         |
| E     | 100 seconds | 30 seconds   | Parallel execution       |

All five queries have identical elapsed times, yet they require completely different investigations and optimization strategies.

An execution plan tells us **how a query processes data**.

Runtime profiling and wait statistics tell us **where the execution spends its time and what prevents it from progressing**.

A professional database performance engineer needs to understand both.

## **Lesson roadmap**

| Section | Topic                                                 |
| ------- | ----------------------------------------------------- |
| 01      | CPU hardware and execution architecture               |
| 02      | Processes, threads, tasks and workers                 |
| 03      | SQL Server SQLOS architecture                         |
| 04      | Cooperative scheduling and worker states              |
| 05      | Runnable queues and scheduler pressure                |
| 06      | PostgreSQL backend execution architecture             |
| 07      | MySQL thread execution architecture                   |
| 08      | CPU versus elapsed time                               |
| 09      | Wait statistics and wait lifecycle                    |
| 10      | Signal waits versus resource waits                    |
| 11      | Wait-statistics collection and interpretation         |
| 12      | SOS_SCHEDULER_YIELD                                   |
| 13      | THREADPOOL and worker starvation                      |
| 14      | CXPACKET, CXCONSUMER and parallel waits               |
| 15      | PAGEIOLATCH versus PAGELATCH                          |
| 16      | WRITELOG, WAL and redo-log waits                      |
| 17      | RESOURCE_SEMAPHORE and memory admission               |
| 18      | Transaction locking internals                         |
| 19      | Lock compatibility and lock escalation                |
| 20      | Blocking chains and head blockers                     |
| 21      | Latches and spinlocks                                 |
| 22      | Deadlock detection and victim selection               |
| 23      | MVCC and row-versioning internals                     |
| 24      | PostgreSQL wait events and locking diagnostics        |
| 25      | MySQL Performance Schema and InnoDB lock diagnostics  |
| 26      | CPU saturation versus resource contention             |
| 27      | Live and historical performance profiling             |
| 28      | Complete before-and-after optimization investigations |
| 29      | Six-table anchor-query runtime analysis               |
| 30      | Practical laboratories                                |
| 31      | Production incident troubleshooting framework         |
| 32      | Reference cheat sheet                                 |

Our reference platforms remain SQL Server 2022/2025, PostgreSQL 18 and MySQL 8.4 InnoDB.

We will continue using our established e-commerce database with 5 million users, 50 million orders, 150 million order items, 500,000 products, 20 million reviews and 5,000 categories.

All constructed execution plans, timing measurements and resource calculations are illustrative unless explicitly identified as measured results.

# **1. CPU hardware and execution architecture**

## **1.1 Physical CPUs, cores and logical processors**

Before studying database scheduling, we need to understand the hardware on which the database engine runs.

| Component             | Meaning                                                     |
| --------------------- | ----------------------------------------------------------- |
| CPU socket            | Physical processor package                                  |
| Physical core         | Hardware execution core                                     |
| Logical processor     | Hardware execution context visible to the operating system  |
| SMT / Hyper-Threading | Multiple logical execution contexts sharing a physical core |
| CPU cache             | Fast memory located close to execution cores                |
| NUMA node             | Group of processors associated with local memory resources  |

Consider a server with:

```
CPU sockets:               2
Physical cores per socket: 16
Logical threads per core:  2

Total physical cores:      32
Total logical processors:  64
```

The operating system may expose 64 logical processors.

However, 64 logical processors do not necessarily provide the same throughput as 64 independent physical cores.

SMT execution contexts share applicable physical-core resources.

## **1.2 CPU and NUMA architecture**

Illustrative two-node hardware topology. LP denotes a logical processor. Actual cache sharing and NUMA configuration depend on the hardware.

## **1.3 CPU cache hierarchy**

Database operations do not access every memory location at the same cost.

| Memory layer       | Relative access speed | Typical responsibility                           |
| ------------------ | --------------------- | ------------------------------------------------ |
| CPU registers      | Fastest               | Active instruction operands                      |
| L1 cache           | Very fast             | Immediate instruction/data working set           |
| L2 cache           | Fast                  | Larger core-local working set                    |
| L3 cache           | Slower than L1/L2     | Larger, often shared working set                 |
| Main memory        | Slower                | Buffer pools, hash tables and engine allocations |
| Persistent storage | Generally much slower | Database files, logs and temporary files         |

A query can be CPU-intensive even when every required database page is already in the buffer pool.

Examples include hashing, comparing, sorting, decompressing, evaluating expressions, traversing indexes and checking row visibility.

The CPU must still process the cached data.

## **1.4 Why sequential and random memory access differ**

Consider two execution strategies:

```
Strategy A:

Read record 1
Read record 2
Read record 3
Read record 4
...

Strategy B:

Follow pointer to record 127
Follow pointer to record 9821
Follow pointer to record 411
Follow pointer to record 6783
...
```

The sequential strategy may benefit from cache locality, hardware prefetching and efficient processing of adjacent records.

The pointer-driven strategy may encounter more CPU-cache misses and memory-access latency.

This is one reason a sequential scan can outperform millions of random index lookups, even when both strategies operate entirely in memory.

## **1.5 CPU capacity calculation**

Suppose a database server has 16 logical processors.

A workload executes:

```
Requests per second: 2,000
Average CPU per request: 4 ms
```

Modeled CPU demand:

\\[ 2000\times4=8000\text{ CPU-ms/s} \\]

Equivalent to eight fully utilized logical-processor seconds per second under a simplified capacity model.

Modeled utilization:

\\[ \frac{8}{16}\times100=50\\% \\]

Now increase the CPU cost per request to 12 ms:

\\[ 2000\times12=24000\text{ CPU-ms/s} \\]

The workload requires 24 CPU-equivalents, exceeding the nominal capacity of 16 logical processors.

The system must queue work, reduce throughput or otherwise constrain demand.

Actual hardware capacity also depends on SMT, frequency scaling, cache behavior, NUMA, virtualization and operating system overhead.

## **1.6 Interactive CPU capacity calculator**

### **Database CPU capacity model**

Logical processors

**16**

Requests per second

**2,000**

Average CPU time per request

**4 ms**

CPU-equivalent demand

# **8.00**

Modeled utilization

# **50.0%**

Theoretical CPU-limited throughput at 100% utilization

# **4,000 requests/sec**

Simplified linear-capacity model. Real throughput and safe operating utilization must be measured.

# **2. Processes, threads, tasks and workers**

These terms are often used interchangeably, but they describe different layers of execution.

## **2.1 Execution terminology**

| Term      | Responsibility                                                    |
| --------- | ----------------------------------------------------------------- |
| Process   | Operating system execution environment with its own address space |
| Thread    | Operating system schedulable execution context                    |
| Session   | Logical database connection or interaction context                |
| Request   | Submitted batch, statement or applicable execution request        |
| Task      | Unit of work that needs execution                                 |
| Worker    | Engine execution resource assigned to a task                      |
| Scheduler | Mechanism coordinating when execution resources run               |

A database session is not necessarily equivalent to a worker thread.

An idle connection can exist without continuously occupying an active execution worker.

Conversely, one parallel query can require multiple workers.

## **2.2 Session-to-CPU execution hierarchy**

SQL Server-oriented conceptual execution hierarchy. Parallel requests can create multiple tasks and worker assignments.

## **2.3 Compare database execution architectures**

| Architecture                  | SQL Server                                 | PostgreSQL                                | MySQL                                                  |
| ----------------------------- | ------------------------------------------ | ----------------------------------------- | ------------------------------------------------------ |
| Main execution environment    | Multithreaded engine process               | Multiple backend and background processes | Multithreaded server process                           |
| Ordinary connection execution | Worker assignment                          | Backend process                           | Typically connection thread                            |
| CPU scheduling                | SQLOS plus operating system                | Operating system                          | Operating system                                       |
| Parallel queries              | Multiple workers and exchange operators    | Leader and parallel worker processes      | Different, more limited general InnoDB execution model |
| Admission constraints         | Workers, memory grants and other resources | Connection/process and worker limits      | Connection/thread and applicable resource limits       |

This architectural difference explains why SQL Server's `THREADPOOL` wait does not have an exact PostgreSQL or MySQL equivalent.

# **3. SQL Server SQLOS architecture**

SQLOS is SQL Server's internal infrastructure for resource management, worker scheduling, synchronization and other operating-system-related engine services.

It operates on top of the host operating system.

## **3.1 SQLOS scheduling layers**

Ordinary visible SQLOS schedulers coordinate workers associated with available logical processors. Specialized and hidden schedulers are omitted.

## **3.2 SOS schedulers**

An ordinary SQLOS scheduler generally coordinates cooperative execution associated with a logical processor.

Multiple workers can be associated with one scheduler, but ordinary cooperative execution allows one worker at a time to hold that scheduler's execution entitlement.

The host operating system still schedules the underlying operating system threads.

Therefore, SQL Server scheduling and operating system scheduling are related but distinct.

Microsoft's thread and task architecture guide describes the relationship between requests, tasks, workers, schedulers and parallel execution.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **3.3 Inspect SQL Server CPU topology**

```
SELECT
    cpu_count,
    scheduler_count,
    scheduler_total_count,
    hyperthread_ratio,
    socket_count,
    cores_per_socket,
    numa_node_count,
    max_workers_count
FROM sys.dm_os_sys_info;
```

These fields are useful for identifying SQL Server's view of available processing resources.

On virtualized or constrained environments, that view may differ from the complete underlying physical server.

## **3.4 Inspect visible online schedulers**

```
SELECT
    scheduler_id,
    cpu_id,
    parent_node_id,
    status,

    current_tasks_count,
    runnable_tasks_count,

    current_workers_count,
    active_workers_count,

    work_queue_count,
    pending_disk_io_count,

    load_factor

FROM sys.dm_os_schedulers

WHERE status = 'VISIBLE ONLINE'

ORDER BY scheduler_id;
```

Important fields:

| Field                 | Interpretation                                                 |
| --------------------- | -------------------------------------------------------------- |
| current_tasks_count   | Tasks associated with the scheduler                            |
| runnable_tasks_count  | Workers with tasks ready to execute but waiting for scheduling |
| current_workers_count | Workers associated with the scheduler                          |
| active_workers_count  | Applicable active workers                                      |
| work_queue_count      | Work waiting for worker assignment                             |
| pending_disk_io_count | Applicable pending disk I/O                                    |
| load_factor           | Internal scheduling load indicator                             |

Distinguish `runnable_tasks_count` from `work_queue_count`.

The first concerns work that is ready for CPU scheduling.

The second concerns work that still needs a worker.

This distinction is central to separating CPU pressure from worker starvation.

# **4. Cooperative scheduling and worker states**

## **4.1 Cooperative versus preemptive scheduling**

In ordinary cooperative SQL Server execution, a worker periodically yields execution to allow other runnable workers to proceed.

A worker can yield when:

- It needs an unavailable resource.
- It reaches an applicable cooperative scheduling point.
- Its execution quantum has been consumed.
- It completes the relevant task.

Certain external or operating-system operations can involve preemptive execution paths.

The ordinary cooperative quantum is commonly described as approximately four milliseconds, but it is not an externally guaranteed hard preemption deadline for every internal operation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **4.2 The three fundamental worker states**

| State     | Meaning                                                                      |
| --------- | ---------------------------------------------------------------------------- |
| RUNNING   | Worker is scheduled to perform its task                                      |
| RUNNABLE  | Worker can proceed but is waiting for scheduler execution                    |
| SUSPENDED | Worker cannot proceed because an applicable resource or event is unavailable |

There are additional task and worker states. For example, a pending task may not yet have a worker assigned.

Also, a worker marked running by SQLOS is not necessarily continuously executing hardware instructions if the operating system has temporarily descheduled its thread.

## **4.3 Inspect task states**

```
SELECT
    t.session_id,
    t.request_id,
    t.exec_context_id,

    t.task_state,
    t.scheduler_id,
    t.worker_address,

    t.context_switches_count,
    t.pending_io_count

FROM sys.dm_os_tasks t

WHERE t.session_id > 50

ORDER BY
    t.session_id,
    t.request_id,
    t.exec_context_id;
```

A parallel request may expose multiple execution contexts.

The coordinator normally has execution context ID zero, with additional contexts representing child execution work.

## **4.4 Inspect workers**

```
SELECT
    worker_address,
    status,
    state,
    is_preemptive,
    last_wait_type,
    task_address,
    scheduler_address
FROM sys.dm_os_workers;
```

These are live diagnostic snapshots.

Workers and tasks can change state between observations, so separate DMV queries are not necessarily perfectly synchronized.

## **4.5 Worked scheduling timeline**

Suppose three workers share a scheduler.

Running

Runnable

Suspended

Worker A executes for four milliseconds, waits six milliseconds for a resource, waits another two milliseconds for scheduling and then executes for four milliseconds.

Its illustrated accounting is:

```
CPU execution:      8 ms
Resource waiting:  6 ms
Scheduler waiting: 2 ms
Elapsed:           16 ms
```

The six-millisecond resource wait is not CPU consumption.

The two-millisecond scheduler wait is also not CPU consumption, even though the worker is ready to execute.

# **5. Runnable queues and scheduler pressure**

## **5.1 What happens when CPU demand exceeds capacity?**

Suppose eight schedulers each have one running worker and five additional runnable workers.

### **Illustrative scheduler snapshot**

SOS 0

CPU

W1

W2

W3

W4

W5

SOS 1

CPU

W1

W2

W3

W4

W5

SOS 2

CPU

W1

W2

W3

W4

W5

SOS 3

CPU

W1

W2

W3

W4

W5

SOS 4

CPU

W1

W2

W3

W4

W5

SOS 5

CPU

W1

W2

W3

W4

W5

SOS 6

CPU

W1

W2

W3

W4

W5

SOS 7

CPU

W1

W2

W3

W4

W5

Eight running workers and forty runnable workers awaiting cooperative scheduling in this simplified snapshot.

A query may have no storage or lock waits yet still experience high elapsed time because its worker spends substantial time waiting to run.

## **5.2 Aggregate scheduler pressure**

```
SELECT
    COUNT(*) AS visible_schedulers,

    SUM(runnable_tasks_count)
        AS total_runnable,

    AVG(CAST(runnable_tasks_count AS DECIMAL(18,2)))
        AS avg_runnable_per_scheduler,

    MAX(runnable_tasks_count)
        AS max_runnable_on_one_scheduler,

    SUM(work_queue_count)
        AS pending_worker_assignments,

    SUM(active_workers_count)
        AS active_workers

FROM sys.dm_os_schedulers

WHERE status = 'VISIBLE ONLINE';
```

Illustrative snapshots:

| Time  | CPU utilization | Average runnable | Maximum runnable |
| ----- | --------------- | ---------------- | ---------------- |
| 10:00 | 30%             | 0.1              | 1                |
| 10:05 | 65%             | 0.8              | 3                |
| 10:10 | 95%             | 5.2              | 12               |
| 10:15 | 98%             | 9.5              | 20               |

Sustained runnable queues alongside high CPU usage provide stronger evidence of CPU scheduling pressure than either measurement alone.

## **5.3 Queue imbalance**

Consider a server with eight schedulers:

```
Scheduler 0:  0 runnable
Scheduler 1:  0 runnable
Scheduler 2:  1 runnable
Scheduler 3: 18 runnable
Scheduler 4:  0 runnable
Scheduler 5:  0 runnable
Scheduler 6:  0 runnable
Scheduler 7:  1 runnable
```

Average runnable tasks:

\\[ 20/8=2.5 \\]

The average conceals severe pressure on scheduler 3.

Investigate:

- Parallel worker placement and imbalance.
- CPU affinity.
- NUMA topology.
- Resource-pool constraints.
- Localized execution demand.
- Operating system or virtualization scheduling.

Do not immediately change CPU affinity based on one snapshot.

## **5.4 CPU saturation and nonlinear latency**

As utilization approaches capacity, additional requests can encounter disproportionate increases in waiting time.

A simple single-server M/M/1 teaching model illustrates this:

\\[ W=\frac{S}{1-\rho} \\]

Where \\(S\\) is average service time and \\(\rho\\) is utilization.

For a modeled service time of five milliseconds:

0 ms150 ms300 ms450 ms600 ms20%50%70%80%90%95%99%

This model is not a simulation of SQLOS or a multicore database server.

It demonstrates why leaving operating headroom can be important for predictable tail latency.

# **6. PostgreSQL backend execution architecture**

PostgreSQL follows a process-oriented architecture rather than SQL Server's ordinary shared worker-thread scheduling architecture.

## **6.1 Connection lifecycle**

```
Client connection
       |
PostgreSQL server accepts connection
       |
Dedicated backend process
       |
Parse → Plan → Execute
       |
Operating system schedules backend
       |
Return result to client
```

A typical PostgreSQL connection has its own backend process.

That process has private memory, maintains session state and accesses PostgreSQL's shared resources.

Parallel query execution can introduce additional worker processes.

## **6.2 PostgreSQL process architecture**

## **6.3 Inspect active PostgreSQL processes**

```
SELECT
    pid,
    leader_pid,
    backend_type,
    application_name,

    state,
    wait_event_type,
    wait_event,

    backend_start,
    xact_start,
    query_start,

    query

FROM pg_stat_activity

WHERE pid <> pg_backend_pid()

ORDER BY query_start NULLS LAST;
```

Important fields:

| Field           | Interpretation                                                     |
| --------------- | ------------------------------------------------------------------ |
| pid             | Operating system process ID                                        |
| leader_pid      | Applicable parallel-group leader PID                               |
| backend_type    | Client backend, parallel worker, autovacuum worker and other types |
| state           | Backend's SQL activity state                                       |
| wait_event_type | Category of current instrumented wait                              |
| wait_event      | Specific current wait                                              |
| xact_start      | Current transaction start                                          |
| query_start     | Current or most recent query start                                 |

## **6.4 PostgreSQL activity states**

| State                         | Meaning                                                 |
| ----------------------------- | ------------------------------------------------------- |
| active                        | Executing a query                                       |
| idle                          | Waiting for a new client command                        |
| idle in transaction           | Transaction remains open while awaiting another command |
| idle in transaction (aborted) | Transaction is open but has encountered an error        |
| disabled                      | Activity tracking is disabled for that backend          |

A backend can be `active` while waiting for a transaction lock.

It can also be `active` while waiting for storage, communication or another internal resource.

The activity state and wait-event columns are independent diagnostic dimensions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **6.5 Active does not mean running on CPU**

Consider:

```
state:           active
wait_event_type: Lock
wait_event:      transactionid
```

The query is active from PostgreSQL's perspective, but it is waiting for a conflicting transaction.

Now consider:

```
state:           active
wait_event_type: NULL
wait_event:      NULL
```

The backend is not reporting an instrumented wait at that instant.

It might be running on CPU, waiting in the operating system's run queue or performing work outside the instrumented wait mechanisms.

A NULL wait event is not conclusive proof that the backend is currently executing hardware instructions.

## **6.6 PostgreSQL CPU diagnostics**

On Linux, correlate a backend PID with operating system evidence.

```
top -H
```

If the `sysstat` package is installed:

```
pidstat -u -p 12345 1
```

Replace `12345` with the actual backend PID.

Other useful diagnostics:

```
vmstat 1
mpstat -P ALL 1
```

Investigate:

```
Per-process CPU usage
Run-queue length
Per-core utilization
Context switching
I/O wait
CPU steal time
Container CPU throttling
```

PostgreSQL does not expose an exact equivalent of SQL Server's per-SQLOS-scheduler runnable queue DMV.

The operating system is a particularly important part of PostgreSQL CPU investigations.

# **7. MySQL thread execution architecture**

## **7.1 Conventional connection-thread model**

MySQL normally uses a multithreaded server architecture, with connection-handling threads and background storage-engine threads.

The ordinary connection execution model differs from PostgreSQL's dedicated backend processes.

Depending on edition, distribution and configuration, alternative thread-pool scheduling mechanisms may be available.

Do not assume the SQL Server `THREADPOOL` wait type applies directly to MySQL.

## **7.2 Inspect MySQL threads**

```
SELECT
    THREAD_ID,
    THREAD_OS_ID,
    NAME,
    TYPE,

    PROCESSLIST_ID,
    PROCESSLIST_USER,
    PROCESSLIST_DB,
    PROCESSLIST_COMMAND,
    PROCESSLIST_TIME,
    PROCESSLIST_STATE,
    PROCESSLIST_INFO

FROM performance_schema.threads

WHERE TYPE = 'FOREGROUND'

ORDER BY PROCESSLIST_TIME DESC;
```

Important distinction:

```
THREAD_ID:
    Performance Schema internal thread identifier.

PROCESSLIST_ID:
    MySQL connection identifier.

THREAD_OS_ID:
    Applicable operating system thread identifier.
```

These identifiers are not interchangeable.

For example, a MySQL connection cancellation command uses the applicable connection ID, not an arbitrary Performance Schema thread identifier.

## **7.3 Connection and activity counters**

```
SHOW GLOBAL STATUS
WHERE Variable_name IN (
    'Threads_connected',
    'Threads_running',
    'Threads_cached',
    'Threads_created',
    'Max_used_connections'
);
```

| Counter              | Meaning                                |
| -------------------- | -------------------------------------- |
| Threads_connected    | Current open connections               |
| Threads_running      | Threads that are not sleeping          |
| Threads_cached       | Applicable cached threads              |
| Threads_created      | Threads created to handle connections  |
| Max_used_connections | Historical peak concurrent connections |

`Threads_running` is not a count of threads physically executing on CPUs at that exact instant.

It can include threads waiting for relevant resources.

## **7.4 Connection concurrency example**

Suppose:

```
Connected sessions: 1,000
Active non-sleeping sessions: 200
Logical processors: 16
```

If many of those active sessions are CPU-bound, a significant CPU queue can develop.

If most are blocked by one transaction, CPU utilization may remain relatively low.

The same connection count can therefore describe very different performance conditions.

## **7.5 Why connection pooling matters**

Excessive active concurrency can cause:

- More memory allocations.
- More operating system scheduling overhead.
- More lock and synchronization contention.
- More cache interference.
- More simultaneous storage requests.
- Longer response times.

A connection pool can help control admitted workload concurrency.

However, distinguish the maximum number of open connections from the number of actively executing requests.

An application may maintain many idle connections while admitting relatively little concurrent database work.

# **8. CPU versus elapsed time**

This is one of the most important concepts in database runtime profiling.

## **8.1 Serial execution**

For a simplified serial request:

\\[ T\_{\text{elapsed}}\approx T\_{\text{CPU}}+T\_{\text{non-CPU}} \\]

Non-CPU time can include resource waits, scheduler delays, client interaction and other unaccounted intervals.

Example:

```
CPU time:      2,000 ms
Elapsed time: 10,000 ms
```

Approximate non-CPU time:

\\[ 10000-2000=8000\text{ ms} \\]

The query spends approximately 80% of its elapsed time outside measured CPU execution.

This does not establish which wait caused those eight seconds.

## **8.2 Parallel execution**

For a parallel request:

\\[ CPU\_{\text{total}}=\sum_i CPU_i \\]

Suppose four workers execute for eight seconds each during an elapsed interval of ten seconds.

\\[ CPU\_{\text{total}}=4\times8=32\text{ seconds} \\]

CPU time exceeds elapsed time.

That is normal for parallel execution.

### **Parallel CPU accumulation**

Worker 1

8 seconds CPU

Worker 2

8 seconds CPU

Worker 3

8 seconds CPU

Worker 4

8 seconds CPU

Accumulated CPU time

# **32 s**

Wall-clock elapsed time

# **10 s**

Average effective CPU consumption is 3.2 CPU-equivalents during the observed interval.

Do not calculate:

```
Wait time = elapsed − total parallel CPU
```

In this example, that would produce negative 22 seconds.

The formula is inappropriate for accumulated parallel-worker CPU time.

## **8.3 Average effective CPU usage per request**

A useful diagnostic ratio is:

\\[ C\_{\text{effective}}= \frac{CPU\_{\text{total}}}{T\_{\text{elapsed}}} \\]

| CPU   | Elapsed | Average CPU-equivalents |
| ----- | ------- | ----------------------- |
| 2 s   | 10 s    | 0.2                     |
| 9 s   | 10 s    | 0.9                     |
| 32 s  | 10 s    | 3.2                     |
| 120 s | 20 s    | 6.0                     |

This does not identify the query's actual DOP.

It measures average accumulated CPU consumption relative to wall-clock duration.

## **8.4 SQL Server measurement**

```
SET STATISTICS TIME ON;

SELECT
    user_id,
    SUM(total_amount)
FROM dbo.orders
WHERE status = 'completed'
GROUP BY user_id;

SET STATISTICS TIME OFF;
```

Illustrative output:

```
SQL Server parse and compile time:
   CPU time = 15 ms
   elapsed time = 18 ms

SQL Server Execution Times:
   CPU time = 12000 ms
   elapsed time = 3500 ms
```

Effective CPU-equivalents:

\\[ 12000/3500\approx3.43 \\]

This is consistent with substantial parallel execution.

## **8.5 PostgreSQL measurement**

```
EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    user_id,
    SUM(total_amount)
FROM orders
WHERE status = 'completed'
GROUP BY user_id;
```

PostgreSQL reports planning and execution duration, operator timings and applicable resource counters.

Ordinary EXPLAIN ANALYZE does not provide an exact SQL Server-style total query CPU-time field.

For CPU attribution, correlate:

```
Backend PID
Parallel worker PIDs
Operating system process CPU measurements
Appropriate profiling instrumentation
```

Also remember that `pg_stat_statements.total_exec_time` is accumulated execution duration, not accumulated CPU time.

## **8.6 MySQL measurement**

MySQL Performance Schema statement-event tables can expose statement timing and applicable CPU-time instrumentation on supported versions and platforms.

```
SELECT
    THREAD_ID,
    EVENT_ID,
    SQL_TEXT,

    TIMER_WAIT / 1000000000.0
        AS elapsed_ms,

    CPU_TIME / 1000000000.0
        AS cpu_ms,

    LOCK_TIME / 1000000000.0
        AS lock_time_ms,

    ROWS_EXAMINED,
    ROWS_SENT

FROM performance_schema.events_statements_history_long

ORDER BY TIMER_START DESC

LIMIT 20;
```

Check whether the relevant history consumer is enabled and CPU-time instrumentation is supported in your environment.

A zero or unavailable CPU measurement should not be interpreted as proof that the statement performed no computation.

`LOCK_TIME` is not a complete measurement of all transaction-row-lock waiting.

## **8.7 Performance improvement must consider both dimensions**

| Strategy       | CPU  | Elapsed |
| -------------- | ---- | ------- |
| Serial         | 8 s  | 9 s     |
| Parallel DOP 4 | 10 s | 3 s     |
| Parallel DOP 8 | 16 s | 2.5 s   |

DOP 8 gives the fastest isolated execution.

But it doubles CPU consumption compared with the serial strategy.

For a busy shared transactional platform, DOP 4 or another strategy may provide better overall throughput and latency stability.

# **9. Wait statistics and the wait lifecycle**

## **9.1 What is a database wait?**

A wait represents an interval during which a task cannot immediately continue along an instrumented execution path.

Waiting is a normal part of database operation.

A request may wait for a lock, memory grant, page read, log flush, worker, communication buffer or another execution participant.

The engineering objective is not to eliminate every wait. It is to eliminate unnecessary or excessive waiting that harms workload objectives.

## **9.2 Example — reading a missing page**

```
Worker executes an Index Seek
             |
Required leaf page is missing
             |
Initiate or join an I/O request
             |
Worker suspends
             |
I/O completes
             |
Worker becomes runnable
             |
Scheduler selects worker
             |
Index Seek continues
```

Notice that the resource becoming available does not guarantee immediate execution.

The worker may still need to wait for CPU scheduling.

## **9.3 Wait instrumentation hierarchy**

| Scope            | Typical use                                                  |
| ---------------- | ------------------------------------------------------------ |
| Instance         | Identify dominant accumulated resource pressures             |
| Session          | Analyze work associated with one connection                  |
| Request          | Inspect a currently executing request                        |
| Task             | Investigate individual parallel execution contexts           |
| Operator         | Attribute applicable runtime evidence to physical operations |
| Historical query | Correlate repeated executions and plan changes               |

Each scope answers a different question.

An instance dominated by `WRITELOG` waits does not establish that a particular slow reporting query was waiting for a log flush.

Similarly, a single request waiting on a lock does not prove that transaction blocking dominates the entire database workload.

# **10. Signal waits versus resource waits**

This is a particularly important SQL Server diagnostic distinction.

## **10.1 Wait accounting**

For SQL Server's accumulated wait-statistics fields:

\\[ T\_{\text{resource}}=T\_{\text{wait}}-T\_{\text{signal}} \\]

The signal component describes the interval after the waiting worker has been signaled but before it resumes execution.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **10.2 Worked example**

Suppose a wait type has:

```
Total wait time:   120,000 ms
Signal wait time:   20,000 ms
Waiting tasks:       2,000
```

Resource wait:

\\[ 120000-20000=100000\text{ ms} \\]

Average total wait:

\\[ 120000/2000=60\text{ ms} \\]

Average resource wait:

\\[ 100000/2000=50\text{ ms} \\]

Average signal wait:

\\[ 20000/2000=10\text{ ms} \\]

Signal fraction:

\\[ 20000/120000=16.67\\% \\]

The resource itself dominates the accumulated wait duration, but there is also measurable scheduling delay.

## **10.3 Why a signal-wait percentage is not sufficient**

A server could have:

```
Total relevant waits: 100 ms
Signal waits:          90 ms
Signal percentage:     90%
```

Another server could have:

```
Total relevant waits: 10,000,000 ms
Signal waits:          1,000,000 ms
Signal percentage:     10%
```

The second server has a much lower signal percentage but far more accumulated scheduling delay.

Evaluate absolute wait time, observation duration, workload volume, CPU usage and runnable queues together.

# **11. Wait-statistics collection and interpretation**

## **11.1 SQL Server instance-level wait statistics**

```
SELECT TOP (30)
    wait_type,

    waiting_tasks_count,

    wait_time_ms / 1000.0
        AS total_wait_seconds,

    signal_wait_time_ms / 1000.0
        AS signal_wait_seconds,

    (wait_time_ms - signal_wait_time_ms)
        / 1000.0 AS resource_wait_seconds,

    wait_time_ms * 1.0
        / NULLIF(waiting_tasks_count, 0)
        AS avg_wait_ms

FROM sys.dm_os_wait_stats

WHERE waiting_tasks_count > 0

ORDER BY wait_time_ms DESC;
```

This describes cumulative completed wait activity across the instance.

It does not necessarily describe current active waits.

It includes normal background waits, so a raw top-wait list requires interpretation rather than automatic remediation.

## **11.2 Take interval deltas**

Historical cumulative totals may be dominated by workloads that ran long before the current incident.

The following samples a controlled ten-second observation interval without resetting instance counters.

```
SELECT
    wait_type,
    waiting_tasks_count,
    wait_time_ms,
    signal_wait_time_ms
INTO #wait_before
FROM sys.dm_os_wait_stats;

DECLARE @sample_start DATETIME2 = SYSDATETIME();

WAITFOR DELAY '00:00:10';

DECLARE @seconds DECIMAL(18,3) =
    DATEDIFF_BIG(
        MILLISECOND,
        @sample_start,
        SYSDATETIME()
    ) / 1000.0;

WITH delta AS
(
    SELECT
        w.wait_type,

        w.waiting_tasks_count
          - ISNULL(b.waiting_tasks_count, 0)
            AS wait_count,

        w.wait_time_ms
          - ISNULL(b.wait_time_ms, 0)
            AS wait_ms,

        w.signal_wait_time_ms
          - ISNULL(b.signal_wait_time_ms, 0)
            AS signal_ms

    FROM sys.dm_os_wait_stats w

    LEFT JOIN #wait_before b
        ON b.wait_type = w.wait_type
)
SELECT TOP (30)
    wait_type,
    wait_count,
    wait_ms,

    wait_ms - signal_ms
        AS resource_wait_ms,

    signal_ms,

    wait_ms / NULLIF(@seconds, 0)
        AS wait_ms_per_second,

    wait_ms * 1.0
        / NULLIF(wait_count, 0)
        AS approx_avg_wait_ms

FROM delta

WHERE wait_ms > 0
  AND wait_count >= 0
  AND signal_ms >= 0

ORDER BY wait_ms DESC;

DROP TABLE #wait_before;
```

This example assumes no wait-stat reset during sampling. Negative or inconsistent deltas indicate that the baseline may be invalid.

An interval can also cut across wait lifetimes. Completed waits may include time accumulated before the interval, so the calculated average is an approximation.

Avoid indiscriminately executing:

```
DBCC SQLPERF('sys.dm_os_wait_stats', CLEAR);
```

Clearing shared counters destroys potentially valuable historical evidence for other monitoring systems.

## **11.3 Why accumulated waits exceed wall-clock time**

Suppose the observation interval is ten seconds.

Twenty tasks each spend five seconds waiting.

Accumulated wait time:

\\[ 20\times5=100\text{ seconds} \\]

That is ten times the observation interval.

A useful normalization is:

\\[ \text{Average waiting tasks} \approx \frac{\text{accumulated wait seconds}} {\text{observation seconds}} \\]

\\[ 100/10=10 \\]

Approximately ten concurrently waiting-task equivalents.

This is a workload-level model, not the percentage of one query's elapsed time.

## **11.4 SQL Server current waiting tasks**

```
SELECT
    wt.session_id,
    wt.exec_context_id,

    wt.wait_type,
    wt.wait_duration_ms,

    wt.blocking_session_id,
    wt.resource_description,

    r.status,
    r.command,
    r.cpu_time,
    r.total_elapsed_time

FROM sys.dm_os_waiting_tasks wt

LEFT JOIN sys.dm_exec_requests r
    ON r.session_id = wt.session_id

WHERE wt.session_id > 50

ORDER BY wt.wait_duration_ms DESC;
```

This simplified join is suitable for ordinary sessions with one active request. Under Multiple Active Result Sets or multiple request contexts, use task addresses and request IDs to establish the exact association.

## **11.5 Session-level waits**

```
SELECT
    wait_type,

    waiting_tasks_count,
    wait_time_ms,
    signal_wait_time_ms

FROM sys.dm_exec_session_wait_stats

WHERE session_id = 57

ORDER BY wait_time_ms DESC;
```

Replace `57` with the target session.

Capture before-and-after snapshots around a controlled execution when you need to isolate a particular statement on that session.

## **11.6 Historical Query Store waits**

SQL Server Query Store stores applicable wait categories aggregated by plan and runtime interval.

```
SELECT
    p.query_id,
    w.plan_id,
    w.wait_category_desc,

    SUM(w.total_query_wait_time_ms)
        AS accumulated_wait_ms

FROM sys.query_store_wait_stats w

JOIN sys.query_store_plan p
    ON p.plan_id = w.plan_id

JOIN sys.query_store_runtime_stats_interval i
    ON i.runtime_stats_interval_id =
       w.runtime_stats_interval_id

WHERE i.end_time >
      DATEADD(HOUR, -1, SYSDATETIMEOFFSET())

  AND w.execution_type = 0

GROUP BY
    p.query_id,
    w.plan_id,
    w.wait_category_desc

ORDER BY accumulated_wait_ms DESC;
```

This requires appropriate Query Store configuration and captures intersecting aggregation intervals.

It is useful for associating historical resource pressure with particular plans, although it does not preserve a complete per-execution wait timeline.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **11.7 Wait-statistics prioritization example**

0 s150 s300 s450 sLCK_M_XPAGEIOLATCH_SHSOS_SCHEDULER_YIELDWRITELOGRESOURCE_SEMAPHORE

Illustrative 60-second observation window across many concurrent tasks.

The total displayed wait duration is 800 seconds.

That corresponds to approximately 13.33 waiting-task equivalents across the interval.

The largest category is lock waiting, so identify the blocking chains before deciding that faster storage or more CPU is the primary correction.

# **12. SOS_SCHEDULER_YIELD — CPU scheduling diagnostics**

## **12.1 What it means**

`SOS_SCHEDULER_YIELD` commonly occurs when a SQL Server worker voluntarily yields the scheduler and waits for another opportunity to execute.

It often appears in workloads performing substantial CPU-intensive processing.

Examples:

```
Large in-memory table scans
Repeated index lookups
Large Hash or Sort operations
Expensive scalar expressions
Compression/decompression
Excessive compilation or execution work
```

The wait is not inherently an error.

Cooperative yielding is a normal scheduling behavior.

## **12.2 When it becomes a concern**

Correlate four dimensions:

| Evidence                               | Interpretation                                  |
| -------------------------------------- | ----------------------------------------------- |
| High CPU utilization                   | Processor capacity is being consumed            |
| Sustained runnable queues              | Ready workers are experiencing scheduling delay |
| Significant SOS_SCHEDULER_YIELD deltas | Applicable cooperative scheduling pressure      |
| Increased CPU per transaction          | Workload has become less efficient              |

Microsoft's high-CPU troubleshooting guidance emphasizes locating expensive query execution, excessive logical reads and other CPU-intensive engine behavior.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **12.3 Find CPU-intensive cached statements**

```
SELECT TOP (30)
    qs.query_hash,
    qs.query_plan_hash,

    qs.execution_count,

    qs.total_worker_time / 1000000.0
        AS total_cpu_seconds,

    qs.total_worker_time * 1.0
        / NULLIF(qs.execution_count, 0)
        / 1000.0 AS avg_cpu_ms,

    qs.total_logical_reads,

    qs.total_logical_reads * 1.0
        / NULLIF(qs.execution_count, 0)
        AS avg_logical_reads,

    qs.last_execution_time,

    SUBSTRING(
        st.text,
        qs.statement_start_offset / 2 + 1,
        (
            CASE qs.statement_end_offset
                WHEN -1 THEN DATALENGTH(st.text)
                ELSE qs.statement_end_offset
            END - qs.statement_start_offset
        ) / 2 + 1
    ) AS statement_text

FROM sys.dm_exec_query_stats qs

CROSS APPLY
    sys.dm_exec_sql_text(qs.sql_handle) st

ORDER BY qs.total_worker_time DESC;
```

This identifies cached statement statistics, not a permanent history of all CPU activity.

For incident-window attribution, compare snapshots or Query Store intervals.

## **12.4 Expensive individual query versus expensive query family**

Consider:

| Query    | Executions/minute | CPU/execution | Total CPU/minute |
| -------- | ----------------- | ------------- | ---------------- |
| Report A | 1                 | 30,000 ms     | 30,000 ms        |
| Lookup B | 100,000           | 0.8 ms        | 80,000 ms        |
| Search C | 2,000             | 25 ms         | 50,000 ms        |

Lookup B has the lowest individual CPU cost but the largest cumulative CPU demand.

Optimizing high-frequency queries can be more valuable than optimizing the single most expensive execution.

## **12.5 Before and after — remove a nonsargable predicate**

Original:

```
SELECT
    COUNT_BIG(*)
FROM dbo.orders
WHERE YEAR(created_at) = 2026;
```

Potential plan:

```
Index Scan
    Predicate: YEAR(created_at) = 2026
    Rows examined: 50,000,000
```

Rewrite:

```
SELECT
    COUNT_BIG(*)
FROM dbo.orders
WHERE created_at >= '20260101'
  AND created_at <  '20270101';
```

Candidate index:

```
CREATE INDEX IX_orders_created_at
ON dbo.orders(created_at);
```

A suitable range access path can reduce the number of examined records, particularly when the selected period is relatively selective.

| Metric                     | Before   | Illustrative after |
| -------------------------- | -------- | ------------------ |
| Logical page reads         | 600,000  | 12,000             |
| CPU time                   | 4,200 ms | 150 ms             |
| Elapsed time               | 5,000 ms | 180 ms             |
| Cooperative yield activity | High     | Lower              |

The important correction is not suppressing the wait.

It is reducing the CPU-intensive work that causes the worker to yield repeatedly.

# **13. THREADPOOL and worker starvation**

## **13.1 What THREADPOOL means**

A SQL Server request needs an available worker to execute its applicable task.

`THREADPOOL` indicates waiting for worker availability.

It differs from waiting for CPU scheduling:

```
THREADPOOL:
    A task needs a worker.

Runnable queue:
    A worker already exists and needs execution time.
```

A server can experience worker starvation while CPU utilization remains relatively low.

## **13.2 Worker exhaustion diagram**

Fixed-size teaching model. Actual SQL Server worker allocation and parallel reservations are more complex.

Most workers in the diagram are blocked, not executing.

Adding CPU capacity alone may not resolve this incident.

## **13.3 Blocking can cause worker starvation**

Consider:

```
Session A:
    Holds an exclusive lock.

Sessions B–Z:
    Wait for conflicting access.

More requests arrive:
    Existing workers remain occupied.

Eventually:
    New tasks cannot acquire workers.
```

The dominant visible symptom may become `THREADPOOL`.

The underlying cause may still be a long-running or abandoned transaction.

In extreme situations, worker starvation can even participate in deadlocks when a transaction holding necessary locks needs a worker to finish.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **13.4 Inspect worker capacity**

```
SELECT
    max_workers_count
FROM sys.dm_os_sys_info;
```

```
SELECT
    SUM(current_workers_count)
        AS associated_workers,

    SUM(active_workers_count)
        AS active_workers,

    SUM(work_queue_count)
        AS pending_worker_work,

    SUM(runnable_tasks_count)
        AS runnable_workers

FROM sys.dm_os_schedulers
WHERE status = 'VISIBLE ONLINE';
```

The visible scheduler totals do not necessarily account for every internal worker or specialized scheduler.

Use them as diagnostic evidence rather than an exact reconciliation of all worker-pool limits.

## **13.5 Parallel worker demand calculation**

Suppose a reporting query has two concurrently active parallel execution regions, each using DOP 8.

A simplified illustrative worker requirement is:

\\[ 2\times8+1=17 \\]

The additional one represents coordinator work in this teaching model.

Twenty concurrent requests with this requirement would consume:

\\[ 20\times17=340 \\]

worker slots.

Actual reservations, concurrently active regions and worker reuse depend on the physical plan.

This is why DOP is not synonymous with the total number of workers required by a request.

## **13.6 Mitigation hierarchy**

| Root cause                   | Candidate correction                        |
| ---------------------------- | ------------------------------------------- |
| Long blocking chain          | Resolve head blocker and transaction design |
| Too many active requests     | Admission control and connection pooling    |
| Large parallel worker demand | Improve query work and evaluate MAXDOP      |
| Slow client consumption      | Correct result-fetching behavior            |
| Slow storage                 | Reduce I/O or address storage latency       |
| Excessive query duration     | Improve physical and logical execution      |

Do not automatically raise `max worker threads`.

The default automatic sizing is appropriate for many environments, and increasing worker capacity may simply allow more resource-consuming requests to accumulate.

When ordinary connections cannot obtain service, an authorized DBA may use SQL Server's Dedicated Administrator Connection, subject to deployment configuration, to investigate and restore service.

# **14. CXPACKET, CXCONSUMER and parallel execution waits**

Lesson 07 established that parallel plans exchange records between execution regions.

Now we will investigate the runtime waits associated with those exchanges.

## **14.1 Exchange architecture**

Producers generate records. Consumers retrieve and process them.

If consumers need more records, they can wait.

If producers cannot deliver more records because the exchange's applicable buffers are full, they may also wait.

## **14.2 Version-specific parallel wait types**

SQL Server 2022 and later distinguish several exchange-related waits more explicitly.

| Wait            | General interpretation                                        |
| --------------- | ------------------------------------------------------------- |
| CXPACKET        | Applicable waits associated with producer-side row production |
| CXCONSUMER      | Consumers waiting for available records                       |
| CXSYNC_PORT     | Applicable exchange-port synchronization                      |
| CXSYNC_CONSUMER | Applicable consumer synchronization                           |

Older SQL Server versions grouped more exchange coordination under `CXPACKET`.

Always interpret the wait definitions for the target version.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **14.3 Parallel waiting is not automatically bad**

A well-performing parallel query can produce substantial accumulated coordination waits.

Consider:

```
Elapsed time:             2 seconds
Accumulated worker CPU:   7 seconds
Accumulated exchange wait: 3 seconds
```

These measurements can coexist because several workers execute and wait concurrently.

High `CXCONSUMER` by itself does not justify setting MAXDOP to one.

## **14.4 Parallel skew**

Suppose a Hash Repartition distributes ten million rows across four consumers.

| Worker | Actual rows | Processing time |
| ------ | ----------- | --------------- |
| 1      | 7,000,000   | 14 s            |
| 2      | 1,000,000   | 2 s             |
| 3      | 1,000,000   | 2 s             |
| 4      | 1,000,000   | 2 s             |

### **Parallel execution skew**

Worker 1

**14 s**

Worker 2

**2 s**

Worker 3

**2 s**

Worker 4

**2 s**

Processing

Potential idle/coordination interval

Idealized equal-start timeline. Actual workers can perform other operator work rather than waiting throughout the displayed interval.

Skew ratio:

\\[ \frac{7M}{10M/4}=2.8 \\]

The busiest worker processes 2.8 times its ideal equal share.

The critical execution path is determined by that worker rather than the average worker.

## **14.5 Diagnose the actual plan**

Look for applicable per-thread runtime counters:

```
<RunTimeInformation>
    <RunTimeCountersPerThread
        Thread="1"
        ActualRows="7000000" />

    <RunTimeCountersPerThread
        Thread="2"
        ActualRows="1000000" />

    <RunTimeCountersPerThread
        Thread="3"
        ActualRows="1000000" />

    <RunTimeCountersPerThread
        Thread="4"
        ActualRows="1000000" />
</RunTimeInformation>
```

This is abbreviated illustrative Showplan XML.

Compare the same operator's worker populations, timing, spills and execution counts.

Do not infer whole-query worker imbalance from one counter without establishing the relevant execution region.

## **14.6 Correct the source of skew**

Potential approaches include:

- Filter before repartitioning.
- Preaggregate at the correct relational grain.
- Eliminate unnecessary many-to-many expansion.
- Improve statistics on skewed join keys.
- Evaluate a different join order.
- Reduce retained row width.
- Test alternative DOP settings.
- Use eligible DOP Feedback from Lesson 10.

Lowering MAXDOP can reduce some coordination costs, but it does not make a heavy-hitter join key more uniformly distributed.

# **15. PAGEIOLATCH versus PAGELATCH**

These are two of the most frequently confused SQL Server wait families.

Understanding their difference is essential for diagnosing storage and concurrency problems.

## **15.1 Core distinction**

**PAGEIOLATCH**

Waiting for applicable database-page I/O completion.

**PAGELATCH**

Waiting for synchronization access to a page already managed in memory.

| Wait family    | Main investigation                                   |
| -------------- | ---------------------------------------------------- |
| PAGEIOLATCH_SH | Applicable page-read I/O                             |
| PAGEIOLATCH_EX | Applicable page I/O requiring exclusive latch access |
| PAGELATCH_SH   | In-memory shared latch access                        |
| PAGELATCH_UP   | In-memory update latch access                        |
| PAGELATCH_EX   | In-memory exclusive latch access                     |

The suffix describes the applicable latch mode.

Do not interpret `PAGEIOLATCH_EX` as necessarily meaning a physical disk write.

## **15.2 PAGEIOLATCH: excessive I/O versus slow I/O**

There are two fundamentally different scenarios.

| Measurement                      | Scenario A | Scenario B |
| -------------------------------- | ---------- | ---------- |
| Page-read operations             | 100,000    | 1,000      |
| Average observed I/O latency     | 0.5 ms     | 50 ms      |
| Modeled accumulated service time | 50 s       | 50 s       |

Both scenarios produce equivalent modeled accumulated service time.

But the appropriate corrections differ.

Scenario A may require fewer page reads through better access paths, filtering or cache efficiency.

Scenario B may require investigation of storage latency, queueing, device saturation or infrastructure problems.

Actual page waits and physical I/O operations are not necessarily one-to-one. The calculation is a teaching model.

## **15.3 Inspect SQL Server file I/O**

```
SELECT
    DB_NAME(v.database_id) AS database_name,

    mf.name AS logical_file_name,
    mf.type_desc,

    v.num_of_reads,
    v.num_of_writes,

    v.num_of_bytes_read / 1048576.0
        AS read_mib,

    v.num_of_bytes_written / 1048576.0
        AS written_mib,

    v.io_stall_read_ms * 1.0
        / NULLIF(v.num_of_reads, 0)
        AS avg_read_ms,

    v.io_stall_write_ms * 1.0
        / NULLIF(v.num_of_writes, 0)
        AS avg_write_ms

FROM sys.dm_io_virtual_file_stats(NULL, NULL) v

JOIN sys.master_files mf
    ON mf.database_id = v.database_id
   AND mf.file_id = v.file_id

ORDER BY
    v.io_stall_read_ms + v.io_stall_write_ms DESC;
```

Use interval deltas for an active incident.

Suppose two samples produce:

```
Additional reads:          20,000
Additional read stall:    240,000 ms
Observation duration:          60 s
Additional bytes read:          4 GiB
```

Then:

\\[ \text{Average read latency}=240000/20000=12\text{ ms} \\]

\\[ IOPS=20000/60=333.33 \\]

\\[ Throughput=4096/60=68.27\text{ MiB/s} \\]

These three metrics describe different properties of the I/O workload.

High latency can coexist with relatively low throughput, especially for small random operations.

## **15.4 PAGELATCH: last-page insert contention**

Suppose a high-throughput transactional table uses an increasing identity value as its clustered index key.

```
CREATE TABLE dbo.PaymentEvents
(
    event_id BIGINT IDENTITY(1,1) PRIMARY KEY,
    payment_id BIGINT NOT NULL,
    created_at DATETIME2 NOT NULL
        DEFAULT SYSUTCDATETIME()
);
```

Most new records enter the rightmost part of the B-tree.

Although sessions may insert different logical rows, they can contend for exclusive access to the same physical index page.

This is not necessarily transaction-lock blocking.

Microsoft documents this as last-page or trailing-page insert contention.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **15.5 SQL Server OPTIMIZE_FOR_SEQUENTIAL_KEY**

SQL Server 2019 and later provide an index option intended to improve throughput for eligible high-concurrency sequential-key insertion workloads.

```
-- Replace the index name with the actual index name.
ALTER INDEX PK_PaymentEvents
ON dbo.PaymentEvents

SET (
    OPTIMIZE_FOR_SEQUENTIAL_KEY = ON
);
```

For the automatically named primary key in the previous example, obtain its real name first:

```
SELECT
    name,
    optimize_for_sequential_key

FROM sys.indexes

WHERE object_id =
      OBJECT_ID('dbo.PaymentEvents');
```

The option uses applicable insertion flow control.

You may observe `BTREE_INSERT_FLOW_CONTROL` waits after enabling it. That does not automatically mean performance became worse.

Evaluate sustained insert throughput and latency.

The feature does not eliminate the underlying requirement to synchronize modifications to B-tree pages.

## **15.6 Other PAGELATCH sources**

| Hot structure                      | Typical workload                                  |
| ---------------------------------- | ------------------------------------------------- |
| Last B-tree leaf page              | Sequential concurrent inserts                     |
| Allocation-management page         | High allocation/deallocation activity             |
| Tempdb metadata or allocation page | Temporary-object-heavy workload                   |
| Shared data page                   | Concentrated modifications to records on one page |

Identify the actual page and object before changing index design or tempdb configuration.

Replacing every increasing primary key with random GUIDs can introduce fragmentation, poorer cache locality, wider indexes and additional write amplification.

It is not a universal latch-contention solution.

# **16. WRITELOG, WAL and redo-log waits**

Transaction durability introduces another major source of runtime latency.

## **16.1 Write-ahead logging principle**

Recall Lesson 11.

A transaction can modify data pages in memory while recording recovery information in a transaction log.

Under normal durable-commit settings, the required log records must become durable before the engine acknowledges a successful commit.

A commit-latency problem is not necessarily a data-page-cache problem.

## **16.2 SQL Server WRITELOG**

`WRITELOG` generally indicates waiting for an applicable transaction-log flush.

Possible contributing factors include:

| Cause                       | Investigation                                 |
| --------------------------- | --------------------------------------------- |
| Slow log storage            | Log-file I/O latency                          |
| Excessive commits           | Transaction rate and average transaction size |
| Large modification workload | Log bytes generated and flush throughput      |
| Storage contention          | Concurrent workloads sharing infrastructure   |
| Transaction design          | Excessively granular transaction boundaries   |

Inspect log-related counters:

```
SELECT
    object_name,
    instance_name,
    counter_name,
    cntr_value,
    cntr_type

FROM sys.dm_os_performance_counters

WHERE object_name LIKE '%Databases%'

  AND counter_name IN (
      'Log Flushes/sec',
      'Log Bytes Flushed/sec',
      'Log Flush Waits/sec',
      'Log Flush Wait Time'
  );
```

Use appropriate rate calculations based on counter type.

For physical log-file I/O, use the file-statistics query from Section 15 and filter:

```
mf.type_desc = 'LOG'
```

## **16.3 Log latency versus log volume**

Suppose a transaction generates only 2 KiB of recovery information.

If it requires an independent durable flush that takes four milliseconds, the latency may be dominated by the flush rather than the amount of data.

The transaction log can be far from bandwidth saturation while commit latency remains high.

Conversely, large sequential modifications may saturate log throughput even when individual writes remain reasonably fast.

## **16.4 Group commit**

Database engines can combine durability work for multiple concurrent transactions.

Group commit reduces the need for a separate physical synchronization operation for every logical commit.

Its effectiveness depends on concurrency, transaction timing and engine implementation.

## **16.5 Commit batching calculation**

Suppose an ingestion workload writes 10,000 records.

Under a deliberately simplified sequential model:

```
Individual commit flush latency: 4 ms
Group commit overlap: none
```

One transaction per record:

\\[ 10000\times4=40000\text{ ms} \\]

Forty seconds of modeled commit-flush latency.

If the business operation safely permits 100 records per transaction:

\\[ 10000/100=100\text{ commits} \\]

\\[ 100\times4=400\text{ ms} \\]

A substantial reduction in modeled commit overhead.

Actual results will also depend on transaction work, group commit, log-buffer behavior, locking and storage.

Larger transactions can increase lock duration, rollback cost and log occupancy. Transaction boundaries must preserve business atomicity.

## **16.6 PostgreSQL WAL diagnostics**

Inspect:

```
SHOW synchronous_commit;

SHOW wal_sync_method;

SHOW track_wal_io_timing;
```

```
SELECT *
FROM pg_stat_wal;
```

For PostgreSQL 18, inspect WAL-related I/O rows:

```
SELECT
    backend_type,
    object,
    context,

    writes,
    write_bytes,
    write_time,

    fsyncs,
    fsync_time

FROM pg_stat_io

WHERE object = 'wal';
```

Relevant wait events can include WAL write and synchronization operations, WAL-related lightweight locks and synchronous replication waits.

PostgreSQL 18 incorporates WAL I/O accounting into its applicable `pg_stat_io` architecture. Older versions expose some related metrics differently.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



Statement-level WAL generation can be investigated with:

```
SELECT
    queryid,
    calls,
    total_exec_time,
    wal_records,
    wal_fpi,
    wal_bytes,
    query

FROM pg_stat_statements

ORDER BY wal_bytes DESC

LIMIT 20;
```

The extension must be enabled.

## **16.7 MySQL InnoDB redo and binary log**

Inspect:

```
SHOW VARIABLES
WHERE Variable_name IN (
    'innodb_flush_log_at_trx_commit',
    'sync_binlog',
    'innodb_redo_log_capacity'
);
```

```
SHOW GLOBAL STATUS
LIKE 'Innodb_log%';
```

Also:

```
SHOW ENGINE INNODB STATUS;
```

MySQL commit behavior can involve coordination between InnoDB redo logging and binary logging when the latter is enabled.

Use Performance Schema file-event summaries:

```
SELECT
    EVENT_NAME,
    COUNT_STAR,

    SUM_TIMER_WAIT / 1000000000000.0
        AS total_wait_seconds,

    AVG_TIMER_WAIT / 1000000000.0
        AS avg_wait_ms

FROM performance_schema
    .file_summary_by_event_name

WHERE EVENT_NAME LIKE '%log%'
   OR EVENT_NAME LIKE '%binlog%'

ORDER BY SUM_TIMER_WAIT DESC;
```

The exact instrument names vary by version and configuration.

## **16.8 Durability is a business requirement**

Settings that relax log synchronization can improve observed latency but also change failure and data-loss behavior.

For a financial ledger, payment platform or other durability-sensitive workload, do not reduce durability merely to improve a benchmark.

First investigate:

```
Log storage
Commit frequency
Group commit
Transaction structure
Replication requirements
Actual recovery objectives
```

Any durability-policy change requires explicit architectural and business approval.

# **17. RESOURCE_SEMAPHORE and memory admission**

Lesson 11 covered memory grants in depth.

Here we examine them as part of the runtime wait architecture.

## **17.1 Distinguish admission delay from execution spill**

Consider two queries:

| Metric               | Query A | Query B |
| -------------------- | ------- | ------- |
| Memory-grant waiting | 20 s    | 0 s     |
| CPU                  | 1 s     | 15 s    |
| Temporary spill      | None    | 8 GiB   |
| Total elapsed        | 21 s    | 30 s    |

Query A waits before acquiring its execution workspace.

Query B begins execution promptly but suffers substantial temporary processing.

Increasing memory for Query B might reduce spills. It might also make Query A wait even longer if they compete for shared workspace.

## **17.2 Inspect active memory requests**

```
SELECT
    session_id,
    request_id,
    request_time,
    grant_time,

    requested_memory_kb / 1024.0
        AS requested_mib,

    granted_memory_kb / 1024.0
        AS granted_mib,

    max_used_memory_kb / 1024.0
        AS max_used_mib,

    wait_time_ms,
    dop,
    pool_id

FROM sys.dm_exec_query_memory_grants

ORDER BY
    CASE WHEN grant_time IS NULL THEN 0 ELSE 1 END,
    requested_memory_kb DESC;
```

A request with a NULL `grant_time` is still awaiting an applicable grant.

Then inspect:

```
SELECT *
FROM sys.dm_exec_query_resource_semaphores;
```

## **17.3 Wait relationships**

```
Bad cardinality estimate
           |
Oversized memory reservation
           |
Less workspace available to other queries
           |
RESOURCE_SEMAPHORE waits
           |
Increased query response time
```

Or:

```
Undersized memory grant
           |
Sort / Hash spill
           |
Additional temporary I/O and CPU
           |
Longer execution
           |
Grant retained for longer
           |
More admission pressure
```

Both excessive and insufficient memory can harm concurrency.

## **17.4 RESOURCE_SEMAPHORE_QUERY_COMPILE**

This is a different wait associated with obtaining resources for query optimization and compilation.

Possible contributors include:

- Excessive ad hoc compilation.
- Compilation storms following broad invalidation.
- Very complex optimization problems.
- Many concurrent expensive compilations.
- Internal memory pressure.

The first investigation should include the plan-cache and compilation techniques from Lesson 10.

It is not sufficient to increase execution memory grants.

# **18. Transaction locking internals**

Locking protects transactional correctness when concurrent sessions access shared logical data.

The objective is not merely to prevent simultaneous access.

The objective is to preserve the semantics promised by the transaction isolation level and the engine's concurrency-control implementation.

## **18.1 The lost-update problem**

Suppose an account balance is initially $100.

Two application requests each attempt to withdraw $10.

| Time | Transaction A | Transaction B | Balance |
| ---- | ------------- | ------------- | ------- |
| T1   | Read 100      |               | 100     |
| T2   |               | Read 100      | 100     |
| T3   | Calculate 90  |               | 100     |
| T4   |               | Calculate 90  | 100     |
| T5   | Write 90      |               | 90      |
| T6   |               | Write 90      | 90      |

Incorrect application-level read-modify-write sequence. The expected final balance is 80, but the illustrated sequence produces 90.

An application that reads a value, performs a calculation outside the database and later writes an absolute replacement value must account for concurrent modifications.

A safer atomic statement for this example is:

```
UPDATE accounts
SET balance = balance - 10
WHERE account_id = 1001
  AND balance >= 10;
```

The application must check whether the required row was updated.

The engine's concurrency mechanisms coordinate the conflicting modifications. Depending on isolation and engine behavior, the second operation may wait, proceed or receive a concurrency error that requires appropriate handling.

A complete financial system also needs idempotency, auditability, ledger semantics and appropriate transaction boundaries.

## **18.2 Lock manager architecture**

Conceptual SQL Server-style lock-management example. A versioned reader may not require the illustrated shared data lock.

## **18.3 SQL Server lock resources**

| Resource type | General meaning                                              |
| ------------- | ------------------------------------------------------------ |
| KEY           | Key in a B-tree index                                        |
| RID           | Row identifier in a heap                                     |
| PAGE          | Database page                                                |
| HOBT          | Heap or B-tree resource                                      |
| OBJECT        | Database object, such as a table                             |
| DATABASE      | Database-level resource                                      |
| METADATA      | Applicable metadata resource                                 |
| XACT          | Transaction resource, including applicable optimized locking |

The physical access path can influence which lock resources are acquired.

For example, updating a row may require modifications to multiple indexes associated with that row.

An application may logically update one order while the engine coordinates multiple physical structures.

## **18.4 Lock duration**

Lock duration depends on several factors:

| Factor               | Effect                                                  |
| -------------------- | ------------------------------------------------------- |
| Isolation level      | Influences read-lock and predicate-protection semantics |
| Statement type       | Reads and writes have different requirements            |
| Physical plan        | Changes access order and resources touched              |
| Transaction duration | Can determine how long locks remain relevant            |
| Engine/version       | Different concurrency-control implementations           |
| Optimized locking    | Can substantially change SQL Server lock retention      |

An index can improve concurrency by reducing the number of examined records and shortening execution.

However, adding indexes can also increase the work required by modifications.

## **18.5 Two-phase locking concept**

Classical two-phase locking has:

```
Growing phase:
    Acquire locks.

Shrinking phase:
    Release locks without acquiring additional locks.
```

Strict variants retain applicable write locks until transaction completion.

Modern relational databases combine locking with other mechanisms, and their actual implementation is more nuanced than a single textbook locking model.

Use this concept to understand transaction dependencies, not as a complete description of every read and write operation.

# **19. Lock compatibility and lock escalation**

## **19.1 SQL Server common lock modes**

| Mode  | Purpose                                               |
| ----- | ----------------------------------------------------- |
| S     | Shared access                                         |
| U     | Update-intent access, used in applicable update paths |
| X     | Exclusive access                                      |
| IS    | Intention shared                                      |
| IX    | Intention exclusive                                   |
| SIX   | Shared with intention exclusive                       |
| Sch-S | Schema stability                                      |
| Sch-M | Schema modification                                   |

Intention locks communicate that a transaction holds or intends to acquire finer-grained locks within a resource hierarchy.

## **19.2 Simplified lock compatibility matrix**

The following covers six common SQL Server modes on the same lockable resource.

### **SQL Server lock compatibility**

| Held ↓ / Requested → | **IS** | **IX** | **S** | **U** | **SIX** | **X** |
| -------------------- | ------ | ------ | ----- | ----- | ------- | ----- |
| **IS**               |        |        |       |       |         |       |
| **IX**               |        |        |       |       |         |       |
| **S**                |        |        |       |       |         |       |
| **U**                |        |        |       |       |         |       |
| **SIX**              |        |        |       |       |         |       |
| **X**                |        |        |       |       |         |       |

Existing lockS

Requested lockX

**Conflicting lock modes**

The second transaction cannot immediately acquire this requested mode while the conflicting lock is held.

Simplified compatibility model for separate transactions on one resource. Other holders, queued requests, conversions, schema locks, key-range locks and resource hierarchies are not modeled.

An important example:

Two transactions can both acquire shared locks.

But an exclusive lock generally conflicts with another transaction's shared lock on the same resource.

An update lock can reduce particular shared-to-exclusive conversion deadlock patterns by restricting concurrent update-intent access.

## **19.3 Inspect SQL Server lock requests**

```
SELECT
    request_session_id,
    resource_type,
    resource_database_id,
    resource_associated_entity_id,
    resource_description,

    request_mode,
    request_status,
    request_owner_type

FROM sys.dm_tran_locks

WHERE resource_database_id = DB_ID()

ORDER BY
    request_session_id,
    resource_type;
```

Typical statuses include granted, waiting and converting requests.

A converting request already holds an applicable lock and seeks another mode.

The associated entity identifier must be interpreted according to the resource type; it is not always a table object ID.

## **19.4 Intention-lock hierarchy**

Conceptual granularity hierarchy. Actual SQL Server lock acquisition depends on the access path and configuration.

Intention locks help the lock manager determine whether coarse-grained requests conflict with finer-grained activity.

## **19.5 SQL Server lock escalation**

Lock escalation can replace numerous fine-grained locks with a coarser-grained table or applicable partition-level lock.

This reduces lock-management overhead but can reduce concurrency.

For traditional locking, SQL Server considers escalation based on applicable lock-count and memory-pressure conditions. The commonly discussed 5,000-lock threshold applies to a particular statement/table reference context, not a universal limit of 5,000 rows per transaction.

Escalation is not guaranteed merely because that threshold is reached. Existing incompatible locks and other conditions can prevent it.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **19.6 Why batching can help**

Original:

```
DELETE FROM dbo.orders
WHERE status = 'cancelled'
  AND created_at < '20230101';
```

If a large number of rows qualify, the statement can retain substantial locks, generate significant log activity and require a long transaction.

A bounded batch strategy:

```
-- Illustrative maintenance job.
-- Run without an enclosing transaction that retains every batch.

DECLARE @rows INT = 1;

WHILE @rows > 0
BEGIN
    DELETE TOP (500)
    FROM dbo.orders

    WHERE status = 'cancelled'
      AND created_at < '20230101';

    SET @rows = @@ROWCOUNT;
END;
```

Under ordinary autocommit behavior, each DELETE is a separate transaction.

This can reduce the duration and scope of locks retained by each batch.

However, it changes the atomicity of the overall maintenance operation.

If the entire deletion must succeed or fail as one transaction, batching is not automatically equivalent.

A production maintenance job should also have execution bounds, appropriate indexing, progress tracking and retry behavior.

## **19.7 SQL Server 2025 optimized locking**

SQL Server 2025 introduces optimized locking for eligible database configurations, complementing earlier availability in applicable Azure SQL platforms.

Its major components include:

- Transaction ID locking (TID).
- Lock after qualification (LAQ).

With the applicable optimized-locking behavior, many row and page write locks need not remain held for the entire transaction; transaction-level protection can preserve required semantics with reduced lock retention.

LAQ can evaluate applicable predicates before acquiring certain modification locks when its prerequisites are met.

These mechanisms reduce lock memory consumption and escalation opportunities.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Inspect:

```
SELECT
    name,
    is_accelerated_database_recovery_on,
    is_read_committed_snapshot_on

FROM sys.databases

WHERE database_id = DB_ID();
```

On supported versions:

```
SELECT DATABASEPROPERTYEX(
    DB_NAME(),
    'IsOptimizedLockingOn'
) AS optimized_locking_enabled;
```

Do not expect SQL Server 2022 and SQL Server 2025 with optimized locking enabled to exhibit identical lock retention, lock counts or deadlock resources.

## **19.8 PostgreSQL locking differences**

PostgreSQL supports table locks and several row-lock modes.

| Row-lock mode     | General use                                             |
| ----------------- | ------------------------------------------------------- |
| FOR UPDATE        | Strong row-level protection against conflicting changes |
| FOR NO KEY UPDATE | Applicable non-key-changing update protection           |
| FOR SHARE         | Shared row-level protection                             |
| FOR KEY SHARE     | Protection against applicable key-changing operations   |

PostgreSQL does not implement SQL Server's conventional row-to-table lock escalation mechanism.

Large transactions can still create substantial locking, version retention and concurrency problems.

PostgreSQL's row-lock and table-lock modes have their own compatibility rules.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **19.9 MySQL InnoDB locking differences**

InnoDB uses several important lock types.

| Lock type             | Responsibility                                   |
| --------------------- | ------------------------------------------------ |
| Record lock           | Protects an index record                         |
| Gap lock              | Protects an applicable gap between index records |
| Next-key lock         | Combines record and preceding-gap protection     |
| Insert intention lock | Coordinates applicable insert operations in gaps |
| Intention lock        | Supports multigranularity locking                |
| AUTO-INC lock         | Applicable auto-increment allocation behavior    |

InnoDB record locks are associated with index records, not simply an abstract logical row.

The access path and isolation level can therefore affect the lock footprint.

A poorly indexed modification can encounter and lock more index records than a selective indexed access path.

InnoDB's next-key and gap-locking behavior is especially relevant when diagnosing range modifications under `REPEATABLE READ`.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



# **20. Blocking chains and head blockers**

Blocking occurs when one transaction or task cannot proceed because another holds an incompatible resource.

Short-lived blocking is normal.

Long-lived blocking that violates service objectives requires investigation.

## **20.1 Blocking chain anatomy**

The top session is the head of the illustrated lock-blocking chain. It could itself be waiting for a different resource, such as client input or storage.

Optimizing each waiting query individually may be ineffective.

The root cause can be a single transaction that has stopped making progress while retaining locks.

## **20.2 Inspect active blocking in SQL Server**

```
SELECT
    r.session_id,
    r.request_id,

    r.blocking_session_id,
    r.wait_type,
    r.wait_time,
    r.wait_resource,

    r.status,
    r.command,

    r.cpu_time,
    r.total_elapsed_time,
    r.logical_reads,

    s.open_transaction_count,
    s.program_name,
    s.host_name,

    st.text AS batch_text

FROM sys.dm_exec_requests r

JOIN sys.dm_exec_sessions s
    ON s.session_id = r.session_id

OUTER APPLY
    sys.dm_exec_sql_text(r.sql_handle) st

WHERE r.blocking_session_id <> 0

ORDER BY r.wait_time DESC;
```

Some negative `blocking_session_id` values represent special engine conditions rather than an ordinary user-session ID.

Investigate their documented meanings instead of treating them as normal killable sessions.

## **20.3 Find sleeping sessions with open transactions**

This is especially important.

A head blocker can be absent from `sys.dm_exec_requests` because it is not currently executing a request.

It may still have an open transaction.

```
SELECT
    s.session_id,
    s.status,

    s.open_transaction_count,
    s.last_request_start_time,
    s.last_request_end_time,

    s.program_name,
    s.host_name,
    s.login_name,

    st.text AS most_recent_batch

FROM sys.dm_exec_sessions s

LEFT JOIN sys.dm_exec_connections c
    ON c.session_id = s.session_id

OUTER APPLY
    sys.dm_exec_sql_text(
        c.most_recent_sql_handle
    ) st

WHERE s.is_user_process = 1
  AND s.open_transaction_count > 0

ORDER BY s.last_request_end_time;
```

The most recent batch is not necessarily the exact statement that originally acquired the blocking lock.

Use transaction information, captured execution history and application evidence to reconstruct the sequence.

## **20.4 Find head-blocker candidates**

```
SELECT
    r.blocking_session_id AS candidate_head_blocker,

    COUNT(DISTINCT r.session_id)
        AS directly_blocked_sessions,

    MAX(r.wait_time)
        AS max_current_wait_ms

FROM sys.dm_exec_requests r

WHERE r.blocking_session_id > 0

  AND NOT EXISTS
  (
      SELECT 1
      FROM sys.dm_exec_requests b

      WHERE b.session_id =
            r.blocking_session_id

        AND b.blocking_session_id > 0
  )

GROUP BY r.blocking_session_id

ORDER BY directly_blocked_sessions DESC;
```

This identifies candidates that block other sessions without themselves showing a positive session blocker in the sampled request set.

The result is not necessarily a complete dependency graph, especially with parallel execution, multiple requests or rapidly changing conditions.

## **20.5 Why sleeping blockers occur**

Consider application code:

```
BEGIN TRANSACTION

UPDATE orders ...

Call external payment service

Wait for HTTP response

Send another SQL statement

COMMIT
```

During the external service call, the database connection may appear idle.

However, the transaction remains open and can retain resources.

If the HTTP service takes 30 seconds, the database may experience 30 seconds of unnecessary lock retention.

An improved architecture might use:

```
Validate and prepare operation

BEGIN TRANSACTION
    Persist required state
    Persist transactional outbox event
COMMIT

Perform external integration
through a reliable asynchronous workflow
```

This changes application architecture, so it must preserve the required business guarantees, idempotency and transaction semantics.

The key principle is to avoid holding database transactions open unnecessarily while waiting for unrelated external operations.

## **20.6 Quantify blocking amplification**

Suppose one transaction retains a hot exclusive resource for 30 seconds.

Forty concurrent requests arrive and each waits an average of 15 seconds.

Accumulated waiting:

\\[ 40\times15=600\text{ seconds} \\]

Ten minutes of total request waiting caused by one 30-second blocking episode.

If additional requests arrive, the chain can also increase worker usage, connection-pool occupancy and application timeouts.

## **20.7 Safe incident containment**

Before terminating a session:

1. Identify the actual transaction and responsible application.
2. Determine whether it is making progress.
3. Assess business and operational impact.
4. Consider transaction rollback duration and retained locks.
5. Coordinate with the responsible operator or application owner.
6. Use authorized cancellation or termination only when justified.

A killed transaction may need to roll back a substantial amount of work.

Stopping the connection does not guarantee immediate release of every affected resource.

Microsoft's blocking guidance emphasizes identifying the head blocker and the transaction or application behavior responsible for prolonged lock retention.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



# **21. Latches and spinlocks — low-level synchronization**

We have discussed transaction locks. Now we need to distinguish them from internal synchronization mechanisms.

This distinction is particularly important when diagnosing high-concurrency database workloads.

## **21.1 Locks versus latches versus spinlocks**

| Characteristic                        | Transaction lock                   | Latch                             | Spinlock                             |
| ------------------------------------- | ---------------------------------- | --------------------------------- | ------------------------------------ |
| Main purpose                          | Transactional correctness          | Internal structure consistency    | Protect very short critical sections |
| Typical resource                      | Row, key, table or transaction     | Page or internal memory structure | Small shared internal structure      |
| Typical lifetime                      | Statement or transaction dependent | Usually short                     | Usually very short                   |
| Contention behavior                   | Wait for conflicting owner         | Wait or suspend as applicable     | Spin, retry and potentially back off |
| Controlled by isolation level         | Often                              | No                                | No                                   |
| Directly requested by application SQL | Sometimes                          | Generally no                      | No                                   |

A query can acquire a transaction lock and then separately need a latch to access the physical page containing the record.

## **21.2 Three synchronization layers**

Conceptual synchronization layers. This is not a mandatory acquisition sequence for every database operation.

## **21.3 Latch contention**

SQL Server can expose page-related latches through `PAGELATCH_*` and other internal latch contention through applicable `LATCH_*` waits.

Inspect cumulative latch statistics:

```
SELECT TOP (30)
    latch_class,
    waiting_requests_count,
    wait_time_ms,
    max_wait_time_ms,

    wait_time_ms * 1.0
        / NULLIF(waiting_requests_count, 0)
        AS avg_wait_ms

FROM sys.dm_os_latch_stats

ORDER BY wait_time_ms DESC;
```

Use interval differences for a specific incident.

For page-level contention, identify the database, file, page and associated object instead of relying solely on aggregated latch-class totals.

## **21.4 Spinlock behavior**

A spinlock is designed for critical sections expected to be held very briefly.

Conceptually:

```
/* Conceptual synchronization pseudocode. */

while (!try_acquire_lock()) {

    spin_briefly();

    if (should_back_off())
        back_off();
}

/* Very short protected operation. */

release_lock();
```

The advantage is that spinning can avoid the overhead of suspending and rescheduling a worker when the protected resource will become available almost immediately.

The disadvantage is that repeated unsuccessful attempts consume CPU without completing useful database work.

## **21.5 Why spinlock contention becomes expensive**

Suppose eight workers need access to one shared internal structure.

```
Worker A:
    Acquires the structure.

Workers B–H:
    Repeatedly attempt to acquire it.
```

With sufficient contention, CPU consumption can increase while useful transaction throughput stops increasing.

Relative throughput indexCPU utilization (%)

0306090120148163264

Constructed example of synchronization scalability collapse. Throughput is normalized to 100 at its illustrated peak, not a measured transaction rate.

The important symptom is the divergence between CPU consumption and completed business work.

## **21.6 Inspect SQL Server spinlock statistics**

```
SELECT TOP (30)
    name,
    collisions,
    spins,
    spins_per_collision,
    sleep_time,
    backoffs

FROM sys.dm_os_spinlock_stats

ORDER BY backoffs DESC;
```

| Counter             | General interpretation                           |
| ------------------- | ------------------------------------------------ |
| collisions          | Acquisition attempts that encountered contention |
| spins               | Applicable retry-loop activity                   |
| spins_per_collision | Average spinning relative to collisions          |
| backoffs            | Applicable backoff activity                      |

These counters are cumulative.

Compare interval deltas and normalize by completed workload volume.

For example:

```
Before:
    10,000 backoffs/sec
    20,000 transactions/sec

After:
    30,000 backoffs/sec
    10,000 transactions/sec
```

Normalized backoffs per completed transaction:

\\[ 10000/20000=0.5 \\]

\\[ 30000/10000=3 \\]

The normalized contention increased sixfold.

SQL Server 2025 also introduces applicable `SPINLOCK_EXT` wait instrumentation. Older versions require greater reliance on spinlock counters and targeted diagnostic evidence.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **21.7 PostgreSQL equivalent concepts**

PostgreSQL uses several internal synchronization mechanisms:

| Mechanism                   | Purpose                                       |
| --------------------------- | --------------------------------------------- |
| Heavyweight locks           | SQL-level and other lock-manager dependencies |
| Lightweight locks (LWLocks) | Protect shared-memory structures              |
| Spinlocks                   | Very short internal synchronization           |
| Buffer pins                 | Protect buffers from inappropriate reuse      |
| Latches                     | Process notification and wake-up mechanisms   |

An important terminology warning: a PostgreSQL latch is not necessarily equivalent to what SQL Server calls a page latch.

Inspect PostgreSQL wait events:

```
SELECT
    pid,
    backend_type,
    wait_event_type,
    wait_event,
    query
FROM pg_stat_activity
WHERE wait_event_type IN (
    'LWLock',
    'BufferPin'
);
```

A high frequency of one LWLock event can identify a contended shared structure, but it does not automatically establish the responsible query or correction.

## **21.8 MySQL equivalent concepts**

MySQL and InnoDB use mutexes, read-write locks and other internal synchronization structures.

Inspect instrumented synchronization waits:

```
SELECT
    EVENT_NAME,
    COUNT_STAR,

    SUM_TIMER_WAIT / 1000000000000.0
        AS total_wait_seconds,

    AVG_TIMER_WAIT / 1000000000.0
        AS avg_wait_ms

FROM performance_schema
    .events_waits_summary_global_by_event_name

WHERE EVENT_NAME LIKE 'wait/synch/%'

ORDER BY SUM_TIMER_WAIT DESC

LIMIT 30;
```

This requires relevant enabled and timed instruments.

Use the resulting event names to investigate the corresponding InnoDB or SQL-layer structures.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



# **22. Deadlock detection and victim selection**

## **22.1 Blocking versus deadlock**

Blocking is an ordinary dependency:

```
Transaction B waits for Transaction A.

Transaction A can finish.
```

A deadlock contains a cycle:

```
Transaction A waits for Transaction B.

Transaction B waits for Transaction A.
```

Neither can finish without breaking the cycle.

## **22.2 Deadlock graph**

Ownership

Waiting dependency

The wait-for graph is:

```
A → B
B → A
```

A directed cycle indicates a deadlock in this example.

Real deadlocks can involve more transactions and more resource types than two row locks.

## **22.3 Classic account-transfer deadlock**

Transaction A:

```
BEGIN TRANSACTION;

UPDATE accounts
SET balance = balance - 10
WHERE account_id = 1;

UPDATE accounts
SET balance = balance + 10
WHERE account_id = 2;

COMMIT;
```

Transaction B:

```
BEGIN TRANSACTION;

UPDATE accounts
SET balance = balance - 20
WHERE account_id = 2;

UPDATE accounts
SET balance = balance + 20
WHERE account_id = 1;

COMMIT;
```

If the first UPDATE in each transaction completes before either attempts its second UPDATE, a circular dependency can arise.

These are intentionally simplified teaching statements, not complete financial transfer implementations.

## **22.4 Cross-engine deadlock behavior**

| Engine       | Common error               | Detection and recovery                                                       |
| ------------ | -------------------------- | ---------------------------------------------------------------------------- |
| SQL Server   | Error 1205                 | Deadlock monitor selects an applicable victim and rolls back its transaction |
| PostgreSQL   | SQLSTATE 40P01             | Detects cycle and aborts a participant's transaction work                    |
| MySQL InnoDB | Error 1213, SQLSTATE 40001 | Normally detects cycle and rolls back a victim transaction                   |

PostgreSQL's explicit transaction enters an aborted state after such an error unless appropriate savepoint recovery applies.

MySQL lock-wait timeout behavior is different from deadlock behavior; a timeout ordinarily rolls back the failed statement rather than necessarily the complete transaction, depending on configuration.

Application error handling should explicitly establish the transaction's final state.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone+2



## **22.5 SQL Server victim selection**

SQL Server considers applicable deadlock priority and rollback cost.

For example:

```
SET DEADLOCK_PRIORITY LOW;
```

This can make a session more likely to be selected as the victim when it participates in a deadlock with higher-priority sessions.

It does not prevent the deadlock itself.

When priorities are equal, the engine generally prefers the participant it estimates to be less costly to roll back.

A system should not rely on a particular transaction always winning.

## **22.6 Retrieve SQL Server deadlock reports**

SQL Server's `system_health` Extended Events session normally captures deadlock XML automatically.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



An example for an on-premises laboratory:

```
;WITH health AS
(
    SELECT
        CAST(t.target_data AS XML) AS target_xml

    FROM sys.dm_xe_sessions s

    JOIN sys.dm_xe_session_targets t
        ON t.event_session_address = s.address

    WHERE s.name = 'system_health'
      AND t.target_name = 'ring_buffer'
)
SELECT
    e.node.value(
        '@timestamp',
        'datetime2'
    ) AS event_time_utc,

    e.node.query('.') AS deadlock_event

FROM health

CROSS APPLY target_xml.nodes(
    '/RingBufferTarget/event[@name="xml_deadlock_report"]'
) AS e(node)

ORDER BY event_time_utc DESC;
```

The ring buffer has finite retention and can truncate its XML representation. For historical investigations, the applicable event-file target is often preferable.

A deadlock report contains important evidence such as:

| XML section    | Responsibility                              |
| -------------- | ------------------------------------------- |
| victim-list    | Identifies the chosen victim                |
| process-list   | Participants and execution context          |
| resource-list  | Ownership and waiting relationships         |
| executionStack | Applicable statements and stack information |
| inputbuf       | Input batch information                     |

The resource graph may include keys, pages, transactions, exchanges or other resources.

## **22.7 PostgreSQL deadlock diagnostics**

Inspect:

```
SHOW deadlock_timeout;
SHOW log_lock_waits;
```

`deadlock_timeout` influences how long a lock wait lasts before PostgreSQL performs the applicable deadlock check.

It is not the maximum duration that an ordinary blocked statement may wait.

For ordinary lock-wait bounds:

```
SET lock_timeout = '5s';
```

For statement duration bounds:

```
SET statement_timeout = '30s';
```

These settings govern different conditions.

A deadlock investigation should examine the server error log, transaction SQL and current blocking dependencies.

## **22.8 MySQL deadlock diagnostics**

```
SHOW ENGINE INNODB STATUS;
```

Look for the section:

```
LATEST DETECTED DEADLOCK
```

It contains the participants, relevant SQL, held/requested locks and chosen rollback victim for the most recently recorded applicable deadlock.

If authorized and needed for historical analysis, inspect the configuration:

```
SHOW GLOBAL VARIABLES
LIKE 'innodb_print_all_deadlocks';
```

Enabling this setting can add deadlock reports to the server error log.

Evaluate logging volume and information-exposure requirements.

## **22.9 Prevent deadlocks through consistent access order**

A general correction is to acquire contested resources in a consistent order.

For the account example:

```
Both transactions:
    1. Lock the smaller account ID.
    2. Lock the larger account ID.
    3. Apply the required debit and credit.
    4. Commit.
```

Now the competing transactions follow the same resource order.

This removes the particular circular-ordering pattern illustrated above.

In PostgreSQL and MySQL, explicit locking reads can support this approach:

```
-- Use the appropriate transaction-start syntax.

SELECT account_id, balance
FROM accounts
WHERE account_id = 1
FOR UPDATE;

SELECT account_id, balance
FROM accounts
WHERE account_id = 2
FOR UPDATE;
```

For SQL Server, an applicable implementation can use explicit `UPDLOCK` acquisition through separate appropriately indexed point lookups.

Do not assume a multirow statement's `ORDER BY` necessarily guarantees the physical lock-acquisition order required by your design.

Consistent ordering reduces particular deadlock classes. Triggers, foreign keys, indexes and other shared resources can still introduce different dependency cycles.

## **22.10 Retry at the transaction boundary**

A robust application should treat deadlock handling as a normal concurrency-control requirement.

```
Begin complete business transaction

Attempt operations

If successful:
    Commit

If retryable deadlock or serialization failure:
    Ensure transaction cleanup
    Wait with bounded randomized backoff
    Retry the complete transaction

If retry limit exceeded:
    Return controlled failure
```

Use idempotency keys and appropriate transaction design where operations can be retried.

Do not retry just the final SQL statement if the database has rolled back the entire transaction.

# **23. MVCC and row-versioning internals**

Multi-Version Concurrency Control allows transactions to access appropriate versions of records rather than requiring every reader to wait for every writer.

## **23.1 The fundamental versioning idea**

Suppose an order amount changes from 100 to 150.

A transaction with an earlier snapshot may need to continue seeing 100.

A later transaction may see 150 once the relevant visibility conditions are satisfied.

General visibility concept. The physical location and reconstruction of old versions differ across engines.

## **23.2 Cross-engine version storage**

| Engine       | Typical versioning architecture                                                    |
| ------------ | ---------------------------------------------------------------------------------- |
| SQL Server   | Applicable version-store structures under row-versioning and ADR mechanisms        |
| PostgreSQL   | Multiple tuple versions within heap storage, managed through visibility and vacuum |
| MySQL InnoDB | Current records plus undo information used to reconstruct earlier visible versions |

These architectures achieve related concurrency goals using different physical representations.

## **23.3 SQL Server isolation levels**

| Isolation        | General behavior                                                            |
| ---------------- | --------------------------------------------------------------------------- |
| READ UNCOMMITTED | Allows dirty reads in applicable circumstances                              |
| READ COMMITTED   | Locking reads or statement-level versioning, depending on RCSI              |
| REPEATABLE READ  | Stronger retention of applicable read locks                                 |
| SERIALIZABLE     | Additional predicate/range protection                                       |
| SNAPSHOT         | Transaction-level versioned reads, with applicable update-conflict handling |

Inspect:

```
SELECT
    name,
    is_read_committed_snapshot_on,
    snapshot_isolation_state_desc,
    is_accelerated_database_recovery_on

FROM sys.databases

WHERE database_id = DB_ID();
```

`READ_COMMITTED_SNAPSHOT` and `ALLOW_SNAPSHOT_ISOLATION` are related but separate database configuration options.

RCSI changes the implementation of ordinary READ COMMITTED reads. Explicit SNAPSHOT isolation provides different transaction-level visibility semantics.

## **23.4 PostgreSQL isolation levels**

| Requested isolation | PostgreSQL behavior                                           |
| ------------------- | ------------------------------------------------------------- |
| READ UNCOMMITTED    | Behaves like READ COMMITTED                                   |
| READ COMMITTED      | Applicable statement-level snapshots                          |
| REPEATABLE READ     | Transaction-level snapshot semantics                          |
| SERIALIZABLE        | Serializable Snapshot Isolation, including conflict detection |

PostgreSQL's ordinary SELECT reads generally do not conflict with ordinary row writes in the same way as SQL Server locking READ COMMITTED.

However, PostgreSQL still has transaction locks, row-write conflicts, schema locks and serialization failures.

Its SERIALIZABLE implementation tracks applicable read/write dependencies and can abort a transaction to preserve serializability.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **23.5 InnoDB isolation levels**

InnoDB typically defaults to `REPEATABLE READ`.

Inspect:

```
SELECT @@SESSION.transaction_isolation;
```

| Isolation        | General consistent-read behavior                                         |
| ---------------- | ------------------------------------------------------------------------ |
| READ UNCOMMITTED | May expose uncommitted changes                                           |
| READ COMMITTED   | Applicable consistent reads establish fresh snapshots                    |
| REPEATABLE READ  | Applicable consistent reads reuse the transaction's established snapshot |
| SERIALIZABLE     | Stronger locking behavior under applicable conditions                    |

Locking reads such as `SELECT ... FOR UPDATE` behave differently from ordinary consistent reads.

A transaction can therefore have both versioned reads and locking operations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **23.6 Reader-writer versus writer-writer contention**

MVCC can substantially reduce reader-writer blocking.

But it cannot eliminate the fundamental conflict between two transactions attempting to modify the same logical record incompatibly.

| Situation                           | Can still block or fail under MVCC?           |
| ----------------------------------- | --------------------------------------------- |
| Ordinary reader versus row writer   | Often avoided with applicable versioned reads |
| Writer versus writer on same row    | Yes                                           |
| Schema change versus active query   | Yes                                           |
| Explicit locking read versus writer | Yes                                           |
| Serializable dependency conflict    | Yes, including possible transaction abort     |
| Unique-key enforcement              | Yes                                           |

Therefore, enabling MVCC-related behavior is not equivalent to removing all concurrency restrictions.

## **23.7 Version retention is a resource problem**

Suppose a long-lived snapshot remains active while the database generates old row versions at a modeled rate of 10 MiB per second.

Over one hour:

\\[ 10\times3600=36000\text{ MiB} \\]

Approximately 35.16 GiB of additional version payload could become relevant under this simplified model if none is reclaimable.

Actual retained space depends on modification patterns, compression, version representation and cleanup eligibility.

Versioned reads exchange some blocking risk for additional storage, CPU and cleanup requirements.

## **23.8 PostgreSQL visibility and vacuum**

PostgreSQL tuple versions contain transactional metadata such as `xmin` and `xmax`.

These participate in determining whether a tuple version is visible to a snapshot.

The actual visibility decision also involves transaction status, tuple flags, snapshot boundaries and other implementation details.

Inspect table statistics:

```
SELECT
    schemaname,
    relname,

    n_live_tup,
    n_dead_tup,

    last_vacuum,
    last_autovacuum,
    last_analyze,
    last_autoanalyze

FROM pg_stat_user_tables

ORDER BY n_dead_tup DESC

LIMIT 30;
```

These are estimates and maintenance statistics, not exact instantaneous counts of every visible tuple.

Inspect old transactions and snapshots:

```
SELECT
    pid,
    application_name,
    state,

    now() - xact_start
        AS transaction_age,

    backend_xid,
    backend_xmin,

    age(backend_xmin)
        AS snapshot_xid_age,

    wait_event_type,
    wait_event,
    query

FROM pg_stat_activity

WHERE xact_start IS NOT NULL

ORDER BY xact_start;
```

Old snapshots can delay reclamation of obsolete tuple versions. Regular vacuuming and transaction-lifetime management are essential for sustained PostgreSQL performance.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **23.9 InnoDB undo retention and purge**

InnoDB can reconstruct an earlier visible row version from applicable undo information.

Undo records cannot be discarded while an active read view still requires them.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



Inspect:

```
SELECT
    trx_id,
    trx_state,
    trx_started,
    trx_mysql_thread_id,

    trx_rows_locked,
    trx_rows_modified,
    trx_query

FROM information_schema.INNODB_TRX

ORDER BY trx_started;
```

Also inspect:

```
SHOW ENGINE INNODB STATUS;
```

A useful metric is the history list length, which reflects applicable unpurged undo-log history.

It is not a direct byte count of retained row versions.

A growing history list length combined with old transactions and sustained modification activity deserves investigation.

## **23.10 NOLOCK is not a general solution**

SQL Server users sometimes attempt to eliminate blocking with:

```
SELECT *
FROM dbo.orders WITH (NOLOCK);
```

This can allow inconsistent reads.

Depending on concurrent activity, the query may observe uncommitted data, miss records or encounter duplicate-read and other consistency anomalies.

`NOLOCK` also does not eliminate every lock, including applicable schema-stability requirements.

For financial reports, balances, payment reconciliation and other correctness-sensitive workloads, relaxing consistency merely to avoid blocking can be unacceptable.

Use an isolation strategy that preserves the required business semantics.

# **24. PostgreSQL wait events and locking diagnostics**

PostgreSQL core provides current wait-event information through `pg_stat_activity`, along with cumulative statistics for several resource categories.

It does not provide a direct core equivalent of SQL Server's complete cumulative `sys.dm_os_wait_stats` architecture.

## **24.1 Important wait-event categories**

| Wait event type | General investigation                            |
| --------------- | ------------------------------------------------ |
| Activity        | Background process activity or main-loop waiting |
| BufferPin       | Buffer-reference dependencies                    |
| Client          | Communication with the client                    |
| Extension       | Extension-specific wait                          |
| IO              | Instrumented I/O operations                      |
| IPC             | Interprocess communication or coordination       |
| Lock            | Heavyweight lock dependency                      |
| LWLock          | Internal shared-memory synchronization           |
| Timeout         | Applicable intentional timeout                   |
| InjectionPoint  | Applicable internal testing instrumentation      |

The exact wait-event inventory depends on PostgreSQL version and implementation.

PostgreSQL 18 exposes detailed wait-event definitions in its monitoring documentation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **24.2 Inspect current active waits**

```
SELECT
    pid,
    leader_pid,
    application_name,
    backend_type,

    state,
    wait_event_type,
    wait_event,

    clock_timestamp() - query_start
        AS query_age,

    query

FROM pg_stat_activity

WHERE state = 'active'
  AND pid <> pg_backend_pid()

ORDER BY query_start;
```

`query_age` is the duration since the query began, not necessarily the duration of its current wait event.

That distinction matters when interpreting a long-running statement that has only recently become blocked.

## **24.3 Find direct blockers**

```
SELECT
    a.pid AS blocked_pid,

    b.pid AS blocking_pid,

    a.wait_event_type,
    a.wait_event,

    a.query AS blocked_query,
    b.query AS blocker_current_or_last_query,

    clock_timestamp() - b.xact_start
        AS blocker_transaction_age,

    b.state AS blocker_state

FROM pg_stat_activity a

CROSS JOIN LATERAL
    unnest(pg_blocking_pids(a.pid)) AS x(blocking_pid)

LEFT JOIN pg_stat_activity b
    ON b.pid = x.blocking_pid

WHERE a.pid <> pg_backend_pid();
```

`pg_blocking_pids()` helps identify lock-blocking dependencies, including applicable wait-queue relationships.

A returned blocking PID can have special meaning, such as a prepared transaction represented by zero, so not every result necessarily corresponds to an ordinary active backend.

## **24.4 Inspect detailed lock information**

```
SELECT
    pid,
    locktype,

    database,
    relation::regclass AS relation_name,

    page,
    tuple,

    virtualxid,
    transactionid,

    mode,
    granted,
    waitstart

FROM pg_locks

WHERE NOT granted

ORDER BY waitstart NULLS LAST;
```

One important PostgreSQL behavior is that a row-level conflict can appear as waiting on the transaction ID of the transaction holding the conflicting row lock.

You should not expect every row-level conflict to appear as a straightforward pair of tuple-lock rows in `pg_locks`.

## **24.5 Metadata and schema-change blocking**

Suppose:

```
Session A:
    BEGIN;
    SELECT ... FROM orders;
    Remains idle inside transaction.

Session B:
    ALTER TABLE orders ...
    Requires an incompatible table lock.

Session C:
    SELECT ... FROM orders;
```

Depending on the lock modes and wait queue, Session C may become blocked behind the pending schema change, even though its read would otherwise be compatible with Session A.

This is an example of how an apparently harmless idle transaction can amplify a deployment-related blocking incident.

Inspect both the granted locks and pending requests.

## **24.6 Sampling PostgreSQL wait events**

If you collect one observation per second for each active backend, a useful approximate distribution is:

```
Active backend samples: 10,000

Lock samples:        3,500
IO samples:          2,000
LWLock samples:        500
No reported wait:   4,000
```

IO

LWLock

Lock

No reported wait

This suggests approximately 35% of the sampled active-backend observations involved lock waiting.

It is not an exact integrated wait-time measurement. Short waits may be missed, repeated samples can be correlated, and NULL wait events do not prove CPU execution.

External monitoring systems and optional extensions such as `pg_wait_sampling` can support richer sampling-based analysis when available.

Avoid excessive polling, particularly of expensive diagnostic functions.

## **24.7 PostgreSQL query-level historical resource evidence**

With `pg_stat_statements` installed and configured:

```
SELECT
    queryid,
    calls,

    total_exec_time,
    mean_exec_time,
    max_exec_time,
    stddev_exec_time,

    rows,

    shared_blks_hit,
    shared_blks_read,

    temp_blks_read,
    temp_blks_written,

    wal_bytes,
    query

FROM pg_stat_statements

ORDER BY total_exec_time DESC

LIMIT 30;
```

Use this to identify expensive statement families.

Then combine:

```
Actual execution plan
Current and sampled wait events
Operating system CPU
I/O latency and throughput
Transaction and blocking information
```

`pg_stat_statements` does not itself preserve every historical plan or a complete wait timeline for every individual execution.

## **24.8 Authorized cancellation versus termination**

PostgreSQL supports:

```
SELECT pg_cancel_backend(12345);
```

And:

```
SELECT pg_terminate_backend(12345);
```

Cancellation attempts to stop the current query.

Termination ends the backend session, subject to permissions and applicable behavior.

Cancellation does not necessarily resolve every open transaction or retained session resource.

Always verify the target PID and transaction context. In laboratories, releasing the blocking transaction with `ROLLBACK` is preferable to terminating unrelated sessions.

# **25. MySQL Performance Schema and InnoDB diagnostics**

Performance Schema is one of the most valuable tools for understanding MySQL's runtime behavior.

## **25.1 Instrumentation hierarchy**

Conceptual Performance Schema event nesting. Instrumentation settings determine which events are actually collected.

An instrument identifies an operation that can be observed.

A consumer controls whether applicable collected information is retained or exposed through particular event destinations.

These are separate configuration dimensions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **25.2 Inspect enabled consumers**

```
SELECT
    NAME,
    ENABLED

FROM performance_schema.setup_consumers

ORDER BY NAME;
```

Look for:

```
events_waits_current
events_waits_history
events_waits_history_long

events_stages_current
events_stages_history

events_statements_current
events_statements_history_long

events_transactions_current
events_statements_cpu
```

Not every consumer is enabled by default.

## **25.3 Inspect relevant instruments**

```
SELECT
    NAME,
    ENABLED,
    TIMED

FROM performance_schema.setup_instruments

WHERE NAME LIKE 'wait/io/file/innodb/%'
   OR NAME LIKE 'wait/synch/%/innodb/%'

ORDER BY NAME;
```

An enabled instrument with timing disabled can behave differently from an enabled and timed instrument.

When additional instrumentation is necessary, enable only the relevant scope, record existing settings and restore them after the experiment.

Broad instrumentation changes can have instance-wide effects and introduce measurement overhead.

## **25.4 Current statement profiling**

```
SELECT
    t.PROCESSLIST_ID,
    s.THREAD_ID,
    s.EVENT_ID,

    s.SQL_TEXT,

    s.TIMER_WAIT / 1000000000.0
        AS elapsed_ms,

    s.CPU_TIME / 1000000000.0
        AS cpu_ms,

    s.ROWS_EXAMINED,
    s.ROWS_SENT,

    s.CREATED_TMP_DISK_TABLES,
    s.SORT_MERGE_PASSES

FROM performance_schema.events_statements_current s

JOIN performance_schema.threads t
    ON t.THREAD_ID = s.THREAD_ID

WHERE s.END_EVENT_ID IS NULL
  AND s.SQL_TEXT IS NOT NULL

ORDER BY s.TIMER_WAIT DESC;
```

The CPU field is applicable to the instrumented current thread and requires suitable instrumentation. It is not a universal accounting of all background and storage-engine activity caused by a statement.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **25.5 Current wait profiling**

```
SELECT
    t.PROCESSLIST_ID,
    w.THREAD_ID,

    w.EVENT_NAME,
    w.OPERATION,

    w.OBJECT_SCHEMA,
    w.OBJECT_NAME,

    w.TIMER_WAIT / 1000000000.0
        AS current_wait_ms

FROM performance_schema.events_waits_current w

JOIN performance_schema.threads t
    ON t.THREAD_ID = w.THREAD_ID

WHERE w.END_EVENT_ID IS NULL

ORDER BY w.TIMER_WAIT DESC;
```

An important limitation is that the current-waits table can also contain the most recent event for a thread. Filtering incomplete events helps identify events still in progress.

Inspect statement and stage context separately.

## **25.6 Cumulative wait summaries**

```
SELECT
    EVENT_NAME,
    COUNT_STAR,

    SUM_TIMER_WAIT / 1000000000000.0
        AS total_wait_seconds,

    AVG_TIMER_WAIT / 1000000000.0
        AS avg_wait_ms,

    MAX_TIMER_WAIT / 1000000000.0
        AS max_wait_ms

FROM performance_schema
    .events_waits_summary_global_by_event_name

WHERE COUNT_STAR > 0

ORDER BY SUM_TIMER_WAIT DESC

LIMIT 30;
```

Performance Schema timer fields use normalized picoseconds.

\\[ 1\text{ ms}=10^9\text{ ps} \\]

\\[ 1\text{ second}=10^{12}\text{ ps} \\]

Use interval differences from summary snapshots.

Do not add parent statement, stage and child wait times together as though they were independent, because they can represent nested activity.

## **25.7 Identify InnoDB blocking relationships**

```
SELECT
    rt.PROCESSLIST_ID AS waiting_connection,
    bt.PROCESSLIST_ID AS blocking_connection,

    rl.OBJECT_SCHEMA,
    rl.OBJECT_NAME,
    rl.INDEX_NAME,

    rl.LOCK_TYPE AS waiting_lock_type,
    rl.LOCK_MODE AS waiting_lock_mode,

    bl.LOCK_MODE AS blocking_lock_mode,

    rl.LOCK_DATA

FROM performance_schema.data_lock_waits w

JOIN performance_schema.data_locks rl
    ON rl.ENGINE = w.ENGINE
   AND rl.ENGINE_LOCK_ID =
       w.REQUESTING_ENGINE_LOCK_ID

JOIN performance_schema.data_locks bl
    ON bl.ENGINE = w.ENGINE
   AND bl.ENGINE_LOCK_ID =
       w.BLOCKING_ENGINE_LOCK_ID

LEFT JOIN performance_schema.threads rt
    ON rt.THREAD_ID = w.REQUESTING_THREAD_ID

LEFT JOIN performance_schema.threads bt
    ON bt.THREAD_ID = w.BLOCKING_THREAD_ID;
```

This connects requesting and blocking InnoDB lock records to their corresponding connection identities.

The lock tables can expose the relevant table, index, lock mode and applicable lock data.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



The lock state can change while the diagnostic query executes, so rows can disappear between observations.

## **25.8 Convenient sys schema diagnostics**

When available:

```
SELECT *
FROM sys.innodb_lock_waits;
```

For metadata-lock dependencies:

```
SELECT *
FROM sys.schema_table_lock_waits;
```

These views can simplify common investigations.

Use the underlying Performance Schema tables when more detailed resource or event information is required.

## **25.9 Metadata lock investigation**

```
SELECT
    t.PROCESSLIST_ID,

    m.OBJECT_TYPE,
    m.OBJECT_SCHEMA,
    m.OBJECT_NAME,

    m.LOCK_TYPE,
    m.LOCK_DURATION,
    m.LOCK_STATUS

FROM performance_schema.metadata_locks m

LEFT JOIN performance_schema.threads t
    ON t.THREAD_ID = m.OWNER_THREAD_ID

WHERE m.OBJECT_SCHEMA = DATABASE()

ORDER BY
    m.OBJECT_NAME,
    m.LOCK_STATUS;
```

A pending metadata lock can explain why an `ALTER TABLE` or subsequent statements are waiting even when no obvious InnoDB row-lock conflict appears.

Metadata locks and InnoDB data locks are distinct diagnostic layers.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **25.10 Statement-digest profiling**

```
SELECT
    DIGEST_TEXT,
    COUNT_STAR,

    SUM_TIMER_WAIT / 1000000000000.0
        AS total_elapsed_seconds,

    AVG_TIMER_WAIT / 1000000000.0
        AS avg_elapsed_ms,

    SUM_CPU_TIME / 1000000000000.0
        AS total_cpu_seconds,

    SUM_ROWS_EXAMINED,
    SUM_ROWS_SENT,

    SUM_CREATED_TMP_DISK_TABLES,
    SUM_SORT_MERGE_PASSES

FROM performance_schema
    .events_statements_summary_by_digest

ORDER BY SUM_TIMER_WAIT DESC

LIMIT 30;
```

Applicable CPU measurements require support and configuration.

A statement with low CPU but high accumulated duration might be waiting on locks, storage, client communication or other resources.

Capture direct evidence before assigning a root cause.

# **26. CPU saturation versus resource contention**

Now we can combine all three execution architectures into a practical classification framework.

## **26.1 Four major runtime profiles**

**CPU saturation**

CPU utilization

Relative throughput index

High CPU and sustained runnable work.

**Transaction blocking**

CPU utilization

Relative throughput index

Many requests waiting behind conflicting transactions.

**Storage bottleneck**

CPU utilization

Relative throughput index

Queries repeatedly wait for data or log I/O.

**Synchronization collapse**

CPU utilization

Relative throughput index

CPU remains busy while useful work declines.

Illustrative profiles only. Real production incidents can contain several bottleneck types simultaneously.

## **26.2 Diagnostic comparison**

| Bottleneck           | CPU                            | Runnable queue       | Key evidence                               |
| -------------------- | ------------------------------ | -------------------- | ------------------------------------------ |
| CPU saturation       | High                           | Sustained            | High query CPU, scheduler pressure         |
| Transaction blocking | Often low/moderate             | Possibly low         | Lock waits and blocking chains             |
| Worker starvation    | Can be low                     | Not necessarily high | Pending worker assignments                 |
| Storage I/O          | Variable                       | Variable             | I/O waits and measured storage latency     |
| Memory admission     | Variable                       | Not necessarily high | Grant waiters and workspace pressure       |
| Spinlock contention  | Often high                     | Variable             | Contention activity and falling throughput |
| Parallel skew        | May be uneven                  | Variable             | Per-worker row and timing imbalance        |
| Client backpressure  | Often low for affected request | Low                  | Client/network consumption waits           |

## **26.3 Network and client waits**

A query can finish much of its server-side processing quickly but then wait for its consumer.

Examples include:

| Engine     | Relevant evidence                                     |
| ---------- | ----------------------------------------------------- |
| SQL Server | ASYNC_NETWORK_IO                                      |
| PostgreSQL | ClientWrite or applicable client communication waits  |
| MySQL      | Applicable client socket waits and statement behavior |

Suppose a query returns one million records.

The application consumes only 10,000 records per second.

Modeled result-consumption duration:

\\[ 1,000,000/10,000=100\text{ seconds} \\]

The database may retain execution resources while waiting for the application to accept further records.

This can affect transaction duration, grant occupancy and concurrent throughput.

Before investigating network hardware, check:

- Excessive result-set size.
- Slow application processing.
- Row-by-row external operations during result consumption.
- Client driver buffering and fetch behavior.
- Actual network throughput and latency.

A fast database query with a slow consumer can still produce an unacceptable end-to-end response time.

## **26.4 Normalize by completed business work**

Suppose:

| Metric           | Before          | After           |
| ---------------- | --------------- | --------------- |
| Transactions/sec | 10,000          | 5,000           |
| CPU utilization  | 60%             | 95%             |
| CPU capacity     | 16 logical CPUs | 16 logical CPUs |

Before CPU-equivalent demand:

\\[ 16\times0.60=9.6 \\]

CPU cost per completed transaction:

\\[ 9.6/10000\times1000=0.96\text{ ms} \\]

After:

\\[ 16\times0.95=15.2 \\]

\\[ 15.2/5000\times1000=3.04\text{ ms} \\]

CPU cost per completed transaction increased approximately 3.17 times.

This may indicate excessive query work, retries, compilation, synchronization contention or changed workload composition.

Do not attribute it to a particular mechanism without further evidence.

## **26.5 Operating system metrics**

On Linux:

```
vmstat 1
mpstat -P ALL 1
pidstat -u -w 1
iostat -xz 1
```

The last three commands generally require the applicable `sysstat` tools.

Investigate:

| Metric           | Meaning                                                |
| ---------------- | ------------------------------------------------------ |
| CPU user time    | Application and user-space execution                   |
| CPU system time  | Kernel-related execution                               |
| Run queue        | Runnable operating system work                         |
| I/O wait         | OS CPU-accounting category associated with pending I/O |
| Steal time       | Virtualized CPU capacity used elsewhere                |
| Context switches | Scheduling transitions                                 |
| Device latency   | Observed storage request duration                      |
| CPU throttling   | Work constrained by configured CPU quota               |

Operating system I/O-wait percentage is not the same as accumulated database I/O wait time.

A cloud database instance can also experience resource quotas, storage limits, burst-credit exhaustion or CPU entitlement differences.

# **27. Live and historical performance profiling**

A reliable investigation connects current execution state, historical behavior, physical plans and operating system evidence.

## **27.1 SQL Server live diagnostic query**

```
SELECT
    r.session_id,
    r.request_id,

    DB_NAME(r.database_id)
        AS database_name,

    r.status,
    r.command,

    r.cpu_time AS cpu_ms,
    r.total_elapsed_time AS elapsed_ms,

    r.logical_reads,
    r.reads,
    r.writes,

    r.dop,
    r.parallel_worker_count,

    r.wait_type,
    r.wait_time AS current_wait_ms,
    r.last_wait_type,
    r.wait_resource,

    r.blocking_session_id,

    s.open_transaction_count,
    s.program_name,
    s.host_name,

    r.plan_handle,

    SUBSTRING(
        st.text,
        r.statement_start_offset / 2 + 1,
        (
            CASE r.statement_end_offset
                WHEN -1 THEN DATALENGTH(st.text)
                ELSE r.statement_end_offset
            END - r.statement_start_offset
        ) / 2 + 1
    ) AS statement_text

FROM sys.dm_exec_requests r

JOIN sys.dm_exec_sessions s
    ON s.session_id = r.session_id

OUTER APPLY
    sys.dm_exec_sql_text(r.sql_handle) st

WHERE r.session_id <> @@SPID
  AND s.is_user_process = 1

ORDER BY r.total_elapsed_time DESC;
```

This is a strong starting point for a live incident.

However, request-level wait fields do not necessarily describe every parallel worker's current wait. Inspect task-level information for exact parallel dependencies.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **27.2 Read an actual execution plan's wait information**

An abbreviated illustrative Showplan excerpt:

```
<QueryTimeStats
    CpuTime="85"
    ElapsedTime="30120" />

<WaitStats>
    <Wait
        WaitType="LCK_M_S"
        WaitTimeMs="29980"
        WaitCount="1" />
</WaitStats>
```

This indicates:

```
CPU time:                85 ms
Elapsed time:        30,120 ms
Recorded shared-lock wait: 29,980 ms
```

For this constructed serial example, blocking dominates the response time.

The underlying physical plan might be:

```
Index Seek
    Estimated rows: 1
    Actual rows:    1
    Logical reads:  3
```

There is no obvious access-path inefficiency.

An index-tuning exercise would be misdirected.

Investigate the transaction holding the conflicting resource.

SQL Server exposes applicable query wait evidence in actual-plan properties.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **27.3 SQL Server current and last-known actual plans**

A cached compiled plan:

```
SELECT query_plan
FROM sys.dm_exec_query_plan(@plan_handle);
```

Here `@plan_handle` must contain the actual handle captured from a relevant DMV.

For a currently executing request, supported versions and profiling configurations can expose live execution statistics:

```
SELECT *
FROM sys.dm_exec_query_statistics_xml(57);
```

Replace `57` with the target session ID.

For supported last-known actual-plan collection:

```
SELECT
    qs.plan_handle,
    ps.query_plan

FROM sys.dm_exec_query_stats qs

CROSS APPLY
    sys.dm_exec_query_plan_stats(qs.plan_handle) ps;
```

This requires applicable profiling configuration and retained plan state.

It is not a guaranteed historical repository of every actual execution.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



Target these queries to the relevant statement rather than retrieving every large plan on a busy server.

## **27.4 Historical SQL Server investigation**

Use the following evidence sources together:

| Source                         | Purpose                                           |
| ------------------------------ | ------------------------------------------------- |
| Query Store runtime statistics | Historical CPU, elapsed and I/O metrics           |
| Query Store plans              | Identify compiled-plan changes                    |
| Query Store wait statistics    | Historical wait-category distribution             |
| Extended Events                | Applicable detailed events and incident timelines |
| system_health                  | Selected engine-health events and deadlocks       |
| Operating system telemetry     | CPU, memory, storage and network context          |

Query Store does not eliminate the need for live blocking diagnostics.

A historical lock-wait category may identify the affected statement without preserving the exact blocking transaction's full history.

## **27.5 PostgreSQL actual-plan timing**

For a relatively lightweight read-only query:

```
EXPLAIN (
    ANALYZE,
    BUFFERS,
    SETTINGS,
    TIMING OFF
)
SELECT
    user_id,
    SUM(total_amount)
FROM orders
WHERE status = 'completed'
GROUP BY user_id;
```

`TIMING OFF` can reduce per-node timing overhead while retaining actual row counts and overall execution duration.

Use node timing when it materially helps attribute execution behavior.

PostgreSQL supports WAL instrumentation as well:

```
EXPLAIN (
    ANALYZE,
    BUFFERS,
    WAL
)
SELECT *
FROM orders
WHERE order_id = 1001;
```

For modifications, remember that EXPLAIN ANALYZE actually executes the statement.

A rollback can undo applicable transactional data changes, but it does not undo every possible external or nontransactional side effect. Use disposable data for write profiling.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **27.6 MySQL actual plans and wait correlation**

```
EXPLAIN ANALYZE
SELECT
    user_id,
    SUM(total_amount)
FROM orders
WHERE status = 'completed'
GROUP BY user_id;
```

An illustrative iterator:

```
-> Table scan on orders
   (actual time=0.2..8000 rows=50000000 loops=1)
```

This indicates substantial elapsed processing in the iterator.

It does not automatically establish whether those eight seconds were primarily CPU work, data-page I/O or another dependency.

Correlate the statement with:

```
Performance Schema statement timing
Current and historical wait events
Rows examined
Storage-engine counters
Operating system thread CPU
Temporary I/O evidence
```

## **27.7 Timing and counting pitfalls**

| Measurement                      | Common mistake                                      |
| -------------------------------- | --------------------------------------------------- |
| Parent operator elapsed          | Adding it to all descendant times                   |
| PostgreSQL actual time and loops | Forgetting applicable per-loop averaging            |
| MySQL iterator timing            | Treating it as exclusive CPU time                   |
| SQL Server parallel CPU          | Subtracting it directly from elapsed time           |
| Accumulated waits                | Treating them as one wall-clock duration            |
| Current wait duration            | Treating it as total request waiting                |
| Query Store averages             | Averaging interval averages without weighting       |
| Performance Schema event nesting | Double-counting statement, stage and wait durations |

Correct interpretation is as important as collecting the measurement.

# **28. Complete before-and-after optimization investigations**

The following investigations demonstrate how the same symptom can result from fundamentally different mechanisms.

All timings are illustrative.

## **28.1 Case A — CPU-intensive access amplification**

Original:

```
SELECT
    SUM(total_amount)
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Suppose the existing index contains only `user_id`.

```
Index access:
    Candidate rows: 100,000

Residual processing:
    Rejected rows:   99,000

Final qualifying rows:
                     1,000
```

A noncovering access path might additionally require substantial base-row retrieval.

### **Before**

```
Index Seek / Index Scan
           |
Repeated base-row access
           |
Residual filtering
           |
Aggregate
```

Evidence:

| Metric                | Before                               |
| --------------------- | ------------------------------------ |
| Candidate records     | 100,000                              |
| Qualifying records    | 1,000                                |
| Logical page accesses | 300,000                              |
| CPU                   | 900 ms                               |
| Elapsed               | 1,200 ms                             |
| Primary issue         | Excessive record and page processing |

Candidate index designs:

**SQL Server and PostgreSQL**

```
CREATE INDEX ix_orders_user_status
ON orders(user_id, status)
INCLUDE (total_amount);
```

**MySQL**

```
CREATE INDEX ix_orders_user_status
ON orders(user_id, status, total_amount);
```

These are alternative implementations for the respective engines, not three indexes to create in one database.

### **Potential after**

```
Covering targeted index access
             |
Aggregate
```

| Metric                | Before   | After |
| --------------------- | -------- | ----- |
| Candidate records     | 100,000  | 1,000 |
| Logical page accesses | 300,000  | 15    |
| CPU                   | 900 ms   | 8 ms  |
| Elapsed               | 1,200 ms | 10 ms |

The primary benefit is reduced required work.

Lower scheduler pressure is a downstream result of that optimization.

## **28.2 Case B — efficient query blocked by an abandoned transaction**

Query:

```
SELECT *
FROM orders
WHERE order_id = 1001;
```

Suppose SQL Server's locking READ COMMITTED isolation is active and the row is protected by another transaction.

Actual plan:

```
Clustered Index Seek

Estimated rows: 1
Actual rows:    1
Logical reads:  3
```

Runtime evidence:

| Metric    | Before             |
| --------- | ------------------ |
| CPU       | 1 ms               |
| Elapsed   | 30,005 ms          |
| Lock wait | Approximately 30 s |

The head blocker is an application transaction waiting for an external service call.

The correction is to redesign the transaction boundary while preserving business consistency.

| Metric        | Before    | After |
| ------------- | --------- | ----- |
| Logical reads | 3         | 3     |
| CPU           | 1 ms      | 1 ms  |
| Elapsed       | 30,005 ms | 5 ms  |

Notice that the physical plan does not change.

This is a runtime-concurrency optimization, not an optimizer-plan improvement.

## **28.3 Case C — excessive commit frequency**

A reconciliation ingestion job writes 50,000 independent staging records.

Original architecture:

```
INSERT one record
COMMIT

INSERT one record
COMMIT

Repeat 50,000 times
```

If the observed independent commit-flush cost is modeled as two milliseconds:

\\[ 50000\times2=100000\text{ ms} \\]

One hundred seconds of simplified serial commit latency.

If safe transaction boundaries permit batches of 100 records:

\\[ 50000/100=500\text{ transactions} \\]

\\[ 500\times2=1000\text{ ms} \\]

A reduction from 100 seconds to one second in the simplified flush-latency component.

Do not apply this transformation across independent financial operations unless the changed atomicity, failure recovery and idempotency behavior are explicitly acceptable.

## **28.4 Case D — parallel skew**

Before:

```
Repartition Streams
     |
Hash Match
```

Worker distribution:

```
W1: 7M rows
W2: 1M rows
W3: 1M rows
W4: 1M rows
```

Suppose a relational transformation permits earlier aggregation and reduces the repartitioned population to one million records.

Potential after:

```
Partial aggregation
     |
Repartition Streams
     |
Final join / aggregation
```

Illustrative distribution:

```
W1: 300K rows
W2: 250K rows
W3: 250K rows
W4: 200K rows
```

| Metric              | Before | After |
| ------------------- | ------ | ----- |
| Repartition input   | 10M    | 1M    |
| Maximum worker rows | 7M     | 300K  |
| Skew ratio          | 2.8    | 1.2   |
| CPU                 | 20 s   | 3 s   |
| Elapsed             | 15 s   | 1.5 s |

This demonstrates the potential benefit of reducing work before exchange processing.

The aggregation transformation must be mathematically valid for the required result.

## **28.5 Case E — worker starvation caused by blocking**

Suppose:

```
CPU utilization:             25%
Available ordinary workers:   Very few
THREADPOOL waits:             Increasing
LCK_M_X waits:                Increasing
Open transactions:            Many
```

The head blocker retains a resource required by a large population of requests.

The correct sequence is:

```
Identify dependency chain
       |
Resolve responsible transaction safely
       |
Allow waiting tasks to make progress
       |
Reduce occupied workers
       |
Restore ordinary admission
```

Increasing worker capacity without resolving the lock dependency could allow even more blocked requests to accumulate.

## **28.6 Case F — memory feedback versus structural improvement**

Suppose a report has:

```
Actual rows before Sort: 10M
Estimated rows:          100K

Grant:                   64 MiB
Temporary I/O:           8 GiB
Elapsed:                 40 s
```

Memory Grant Feedback may improve future execution workspace.

But suppose the query also contains an unnecessary materialized duplicate expansion.

Removing that expansion reduces actual Sort input to 500,000 rows.

| Strategy              | Grant  | Temporary I/O | Elapsed |
| --------------------- | ------ | ------------- | ------- |
| Original              | 64 MiB | 8 GiB         | 40 s    |
| Workspace correction  | 1 GiB  | 0.5 GiB       | 12 s    |
| Structural correction | 96 MiB | 0             | 2 s     |

The structural correction has the potential to improve latency while consuming much less shared workspace.

# **29. Complete six-table anchor-query runtime investigation**

We now integrate the full course using the established e-commerce reporting query.

## **29.1 Original query**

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

Use the appropriate `TOP (5)`, Boolean and decimal AVG adaptations for SQL Server, and the applicable MySQL syntax.

The fixed cutoff makes comparison reproducible.

As discussed in earlier lessons, the review join multiplies sales revenue by review count. The original mathematics and the intended business metrics must be investigated separately.

## **29.2 Established intermediate cardinalities**

| Stage                | Estimated rows | Actual rows |
| -------------------- | -------------- | ----------- |
| Eligible users       | 300            | 150,000     |
| Eligible orders      | 1,200          | 600,000     |
| Eligible items       | 3,600          | 1,800,000   |
| Review-expanded rows | 36,000         | 72,000,000  |
| Category groups      | 500            | 3,500       |
| HAVING output        | 150            | 1,240       |
| Final categories     | 5              | 5           |

The review join's estimation error is:

\\[ 72,000,000/36,000=2,000 \\]

A 2,000-fold underestimate in this constructed plan.

## **29.3 SQL Server runtime scenario**

Suppose the actual plan contains:

```
Top
 └─ Sort
     └─ Aggregate / DISTINCT processing
         └─ Sort — spill warning
             └─ Repartition Streams
                 └─ Nested Loops
                     ├─ Eligible sales subtree
                     └─ Reviews index access
```

Measured-style illustrative evidence:

| Metric                        | Value   |
| ----------------------------- | ------- |
| Elapsed time                  | 180 s   |
| Accumulated CPU               | 420 s   |
| Logical reads                 | 18M     |
| Review index executions       | 1.8M    |
| Review-expanded records       | 72M     |
| Query workspace grant         | 256 MiB |
| Temporary read/write activity | 48 GiB  |
| Actual DOP                    | 8       |

Effective CPU-equivalents:

\\[ 420/180=2.33 \\]

The query averages approximately 2.33 CPUs' worth of measured execution during its three-minute lifetime.

That ratio does not prove it is efficiently using all eight possible parallel participants.

## **29.4 Illustrative accumulated worker waits**

0 s85 s170 s255 s340 sPAGEIOLATCH_SHCXCONSUMERSOS_SCHEDULER_YIELDCXPACKETIO_COMPLETIONRESOURCE_SEMAPHORE

Total illustrated accumulated waits:

\\[ 310+220+140+110+80+20=880\text{ seconds} \\]

Do not add 880 seconds of accumulated waits to 420 seconds of CPU and describe the query as having 1,300 seconds of wall-clock execution.

Parallel tasks overlap in time.

Also, the memory-admission wait does not necessarily overlap with the same phases as worker execution waits.

## **29.5 Root-cause chain**

The top wait is an observed consequence. The underlying cause includes cardinality error and unnecessary logical expansion.

Tuning only `PAGEIOLATCH_SH`, MAXDOP or the memory grant could leave the largest source of required work unchanged.

## **29.6 Factorize the review expansion**

We can aggregate reviews by product before combining them with eligible sales.

```
WITH review_stats AS
(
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
    c.category_id,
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

GROUP BY c.category_id, c.name

HAVING
    SUM(rs.rating_sum)
        / NULLIF(SUM(rs.rating_count), 0) > 4.0

ORDER BY
    total_revenue DESC,
    c.category_id

LIMIT 5;
```

The transformed query preserves the original review-weighted mathematical structure under appropriate numeric and NULL-handling assumptions.

It intentionally does not correct the inflated revenue definition.

Check numeric types, precision, overflow and result equivalence when adapting this SQL to SQL Server or MySQL.

The affected downstream row population can fall from 72 million to 1.8 million, while constructing the review summaries requires its own additional processing.

## **29.7 Combined optimization evidence**

Suppose the final equivalent-result variant produces:

| Metric                          | Before  | After   | Reduction factor |
| ------------------------------- | ------- | ------- | ---------------- |
| Review-expanded downstream rows | 72M     | 1.8M    | 40×              |
| Logical reads                   | 18M     | 1.2M    | 15×              |
| CPU                             | 420 s   | 18 s    | 23.33×           |
| Elapsed                         | 180 s   | 6 s     | 30×              |
| Temporary I/O                   | 48 GiB  | 0.3 GiB | 160×             |
| Workspace grant                 | 256 MiB | 128 MiB | 2×               |

These are constructed measurements demonstrating combined improvements, not actual engine benchmarks.

### **Relative resource consumption after optimization**

Intermediate rows

**2.50%**

Logical reads

**6.67%**

CPU time

**4.29%**

Elapsed time

**3.33%**

Temporary I/O

**0.63%**

Workspace grant

**50.00%**

Original resource consumption is normalized to 100% separately for each metric.

## **29.8 Workload-level impact**

Suppose one such report arrives every 30 seconds.

Original execution duration:

\\[ 180\text{ seconds} \\]

Under a stable unconstrained arrival model:

\\[ L=\frac{1}{30}\times180=6 \\]

An average of six concurrent reports.

Optimized duration:

\\[ 6\text{ seconds} \\]

\\[ L=\frac{1}{30}\times6=0.2 \\]

Average modeled report concurrency falls thirtyfold.

This can reduce worker occupancy, memory-grant pressure and temporary I/O competition experienced by transactional requests.

The report becomes less disruptive to the rest of the platform.

## **29.9 Separate business correction**

The intended revenue calculation should generally aggregate eligible sales without multiplying by the review count.

The correct architecture is:

```
Eligible sales
    |
Aggregate revenue by category

Eligible sales
    |
Deduplicate category and buyer

Eligible sales
    |
Deduplicate category and product

Appropriate review population
    |
Calculate agreed category rating metric

Combine category-level results
```

Before implementing the business correction, define whether average rating is review-weighted, product-weighted or sales-weighted.

Do not compare a corrected business query to an inflated-revenue query and call them equivalent merely because the new query runs faster.

# **30. Practical laboratories**

These laboratories teach runtime diagnosis across SQL Server, PostgreSQL and MySQL through controlled execution, blocking, deadlocks, I/O and concurrency experiments.

Use disposable databases. Do not intentionally exhaust worker threads, memory, storage or CPU on a shared production server.

There is no knowledge assessment.

## **30.1 Common laboratory schema**

Create a small account table for locking experiments:

```
CREATE TABLE lab_runtime_accounts
(
    account_id INT NOT NULL PRIMARY KEY,
    balance DECIMAL(14,2) NOT NULL,
    account_status VARCHAR(20) NOT NULL
);
```

```
INSERT INTO lab_runtime_accounts
    (account_id, balance, account_status)
VALUES
    (1, 1000.00, 'active'),
    (2, 2000.00, 'active'),
    (3, 3000.00, 'active');
```

For MySQL, ensure that the table uses InnoDB.

For SQL Server, the examples assume the `dbo` schema unless stated otherwise.

Create a second table for execution profiling:

```
CREATE TABLE lab_runtime_orders
(
    order_id BIGINT NOT NULL PRIMARY KEY,
    user_id INT NOT NULL,
    status VARCHAR(20) NOT NULL,
    amount DECIMAL(14,2) NOT NULL,
    created_at DATE NOT NULL,
    payload VARCHAR(200) NOT NULL
);
```

### **SQL Server data generator**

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
INSERT INTO dbo.lab_runtime_orders
SELECT
    n,

    1 + (n % 100000),

    CASE
        WHEN n % 10 < 7
        THEN 'completed'
        ELSE 'pending'
    END,

    (n % 10000) / 10.0,

    DATEADD(
        DAY,
        CAST(n % 730 AS INT),
        CAST('2025-01-01' AS DATE)
    ),

    REPLICATE('X', 200)

FROM numbers;

UPDATE STATISTICS dbo.lab_runtime_orders
WITH FULLSCAN;
```

### **PostgreSQL data generator**

```
INSERT INTO lab_runtime_orders
SELECT
    n,

    1 + (n % 100000),

    CASE
        WHEN n % 10 < 7
        THEN 'completed'
        ELSE 'pending'
    END,

    (n % 10000) / 10.0,

    DATE '2025-01-01' + (n % 730),

    REPEAT('X', 200)

FROM generate_series(1, 1000000) AS g(n);

ANALYZE lab_runtime_orders;
```

### **MySQL data generator**

```
INSERT INTO lab_runtime_orders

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

    1 + MOD(n, 100000),

    CASE
        WHEN MOD(n, 10) < 7
        THEN 'completed'
        ELSE 'pending'
    END,

    MOD(n, 10000) / 10.0,

    DATE_ADD(
        '2025-01-01',
        INTERVAL (MOD(n, 730)) DAY
    ),

    REPEAT('X', 200)

FROM numbers;

ANALYZE TABLE lab_runtime_orders;
```

Expected generator-derived results:

| Measurement      | Expected       |
| ---------------- | -------------- |
| Orders           | 1,000,000      |
| Distinct users   | 100,000        |
| Orders per user  | 10             |
| Completed orders | 700,000        |
| Pending orders   | 300,000        |
| SUM(amount)      | 499,950,000.00 |

The data deliberately contains correlations between user ID, status and amount.

Verify these counts before beginning performance comparisons.

## **Laboratory 01 — SQL Server scheduler inventory**

**Objective:** Understand how available CPU resources are represented by SQLOS.

Execute:

```
SELECT
    cpu_count,
    scheduler_count,
    socket_count,
    cores_per_socket,
    numa_node_count,
    max_workers_count
FROM sys.dm_os_sys_info;
```

Then:

```
SELECT
    scheduler_id,
    cpu_id,
    parent_node_id,

    current_tasks_count,
    runnable_tasks_count,
    current_workers_count,
    active_workers_count,
    work_queue_count

FROM sys.dm_os_schedulers

WHERE status = 'VISIBLE ONLINE'

ORDER BY scheduler_id;
```

Capture several snapshots while the instance is idle and while a controlled analytical query executes.

Expected learning outcome: distinguish logical CPUs, schedulers, associated workers, runnable workers and pending worker assignments.

## **Laboratory 02 — Compare CPU-intensive and waiting requests**

SQL Server CPU-oriented query:

```
SET STATISTICS TIME ON;

SELECT
    SUM(
        CAST(
            ABS(CHECKSUM(payload, order_id))
            AS BIGINT
        )
    )
FROM dbo.lab_runtime_orders
OPTION (MAXDOP 1);

SET STATISTICS TIME OFF;
```

`ABS()` on the minimum possible signed integer can overflow. For a more robust expression, cast before applying `ABS`:

```
SELECT
    SUM(
        ABS(
            CAST(CHECKSUM(payload, order_id)
                 AS BIGINT)
        )
    )
FROM dbo.lab_runtime_orders
OPTION (MAXDOP 1);
```

Use the second statement for the main experiment.

Compare with a deliberately waiting statement:

```
WAITFOR DELAY '00:00:05';
```

Inspect elapsed and CPU measurements.

PostgreSQL waiting statement:

```
SELECT pg_sleep(5);
```

MySQL waiting statement:

```
SELECT SLEEP(5);
```

For an expression-intensive read in PostgreSQL:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT
    SUM(LENGTH(MD5(payload || order_id::text)))
FROM lab_runtime_orders;
```

MySQL:

```
EXPLAIN ANALYZE
SELECT
    SUM(LENGTH(MD5(CONCAT(payload, order_id))))
FROM lab_runtime_orders;
```

These expressions are deliberately different implementation-specific CPU workloads. They are not intended as a cross-engine hashing benchmark.

Expected learning outcome: a five-second wait and five seconds of CPU execution consume different resources.

## **Laboratory 03 — SQL Server wait-statistics interval**

Use the interval-sampling script from Section 11.

From another session, execute a representative analytical query while the sample is being collected.

Compare:

| Wait type            | Count delta | Total wait delta | Signal delta | Resource delta |
| -------------------- | ----------- | ---------------- | ------------ | -------------- |
| SOS_SCHEDULER_YIELD  |             |                  |              |                |
| PAGEIOLATCH_SH       |             |                  |              |                |
| CXPACKET             |             |                  |              |                |
| CXCONSUMER           |             |                  |              |                |
| Other relevant waits |             |                  |              |                |

The sampling session's own `WAITFOR` activity is expected and should not be mistaken for a workload bottleneck.

Do not clear global counters.

## **Laboratory 04 — Reproduce SQL Server transaction blocking**

Open three separate database sessions.

### **Three-session blocking experiment**

**Session A**

Hold update transaction

**Session B**

Request conflicting update

**Session C**

Observe blocking

Session A:

```
BEGIN TRANSACTION;

UPDATE dbo.lab_runtime_accounts
SET balance = balance - 10
WHERE account_id = 1;

-- Leave this transaction open temporarily.
```

Session B:

```
SET LOCK_TIMEOUT 15000;

UPDATE dbo.lab_runtime_accounts
SET balance = balance + 20
WHERE account_id = 1;
```

Session C:

```
SELECT
    session_id,
    blocking_session_id,
    wait_type,
    wait_time,
    wait_resource,
    cpu_time,
    total_elapsed_time

FROM sys.dm_exec_requests

WHERE blocking_session_id <> 0;
```

Expected: Session B waits for Session A's conflicting modification.

Complete observation before the 15-second timeout.

Session A cleanup:

```
ROLLBACK;
```

If Session B completes after the rollback, it may persist its own update under autocommit. Restore the laboratory balance before the next experiment.

Session B:

```
SET LOCK_TIMEOUT -1;
```

## **Laboratory 05 — Identify a sleeping head blocker**

Session A:

```
BEGIN TRANSACTION;

UPDATE dbo.lab_runtime_accounts
SET balance = balance + 1
WHERE account_id = 2;
```

After this batch completes, do not submit another command yet.

Session B:

```
SET LOCK_TIMEOUT 15000;

UPDATE dbo.lab_runtime_accounts
SET balance = balance + 1
WHERE account_id = 2;
```

Session C:

```
SELECT
    session_id,
    status,
    open_transaction_count,
    last_request_end_time,
    program_name

FROM sys.dm_exec_sessions

WHERE open_transaction_count > 0;
```

Observe that Session A can be sleeping while retaining its transaction.

Its absence from the active-request list does not prove that it holds no locks.

Cleanup:

```
-- Session A
ROLLBACK;
```

Restore changed laboratory balances and Session B's lock timeout afterward.

## **Laboratory 06 — Reproduce PostgreSQL blocking**

Session A:

```
BEGIN;

UPDATE lab_runtime_accounts
SET balance = balance - 10
WHERE account_id = 1;
```

Session B:

```
BEGIN;

SET LOCAL lock_timeout = '15s';

UPDATE lab_runtime_accounts
SET balance = balance + 20
WHERE account_id = 1;
```

Session C:

```
SELECT
    pid,
    state,
    wait_event_type,
    wait_event,

    pg_blocking_pids(pid)
        AS blocking_pids,

    query

FROM pg_stat_activity

WHERE wait_event_type = 'Lock';
```

Possible evidence:

```
wait_event_type = Lock
wait_event      = transactionid
```

Cleanup:

```
-- Session A
ROLLBACK;
```

Then, after Session B finishes or reports a timeout:

```
-- Session B
ROLLBACK;
```

Expected learning outcome: an active PostgreSQL backend can spend most of its lifetime waiting on another transaction.

## **Laboratory 07 — Reproduce MySQL InnoDB blocking**

Session A:

```
START TRANSACTION;

UPDATE lab_runtime_accounts
SET balance = balance - 10
WHERE account_id = 1;
```

Session B:

```
SET @old_lock_timeout =
    @@SESSION.innodb_lock_wait_timeout;

SET SESSION innodb_lock_wait_timeout = 15;

START TRANSACTION;

UPDATE lab_runtime_accounts
SET balance = balance + 20
WHERE account_id = 1;
```

Session C:

```
SELECT *
FROM sys.innodb_lock_waits;
```

Alternatively, use the detailed `data_lock_waits` join from Section 25.

Cleanup:

```
-- Session A
ROLLBACK;
```

Then:

```
-- Session B
ROLLBACK;

SET SESSION innodb_lock_wait_timeout =
    @old_lock_timeout;
```

Inspect the blocking index, requested lock mode and connection IDs.

## **Laboratory 08 — Compare ordinary reads and conflicting writes**

Repeat the blocking setup using Session A's uncommitted UPDATE.

From Session B, execute:

```
SELECT balance
FROM lab_runtime_accounts
WHERE account_id = 1;
```

Expected behavior depends on the engine and configuration:

| Environment                       | Possible ordinary-read behavior          |
| --------------------------------- | ---------------------------------------- |
| SQL Server locking READ COMMITTED | Wait for conflicting modification        |
| SQL Server RCSI                   | Read appropriate committed version       |
| PostgreSQL READ COMMITTED         | Read appropriate visible committed tuple |
| MySQL InnoDB consistent read      | Read appropriate snapshot version        |

Then test a conflicting UPDATE or applicable explicit locking read.

Observe that versioned reads do not eliminate writer-writer contention.

Release all open laboratory transactions.

Do not alter a production database's isolation settings merely to reproduce this experiment.

## **Laboratory 09 — Reproduce a controlled deadlock across all three engines**

Use two sessions and execute the following statements individually in the indicated order.

| Step | Session A                | Session B                |
| ---- | ------------------------ | ------------------------ |
| 1    | Begin transaction        | Begin transaction        |
| 2    | Update account 1         |                          |
| 3    |                          | Update account 2         |
| 4    | Update account 2 — waits |                          |
| 5    |                          | Update account 1 — cycle |

Both initial updates must complete before the conflicting second updates are submitted.

Use the relevant transaction syntax:

```
-- SQL Server
BEGIN TRANSACTION;

-- PostgreSQL
BEGIN;

-- MySQL
START TRANSACTION;
```

The UPDATE statements are portable:

```
UPDATE lab_runtime_accounts
SET balance = balance + 1
WHERE account_id = 1;
```

```
UPDATE lab_runtime_accounts
SET balance = balance + 1
WHERE account_id = 2;
```

Expected outcome: the engine detects an applicable deadlock and aborts a participant.

Use reasonable client or statement timeouts and default deadlock detection.

Cleanup both sessions. If the surviving transaction remains open, roll it back.

Then retrieve:

| Engine     | Diagnostic evidence          |
| ---------- | ---------------------------- |
| SQL Server | system_health deadlock XML   |
| PostgreSQL | Error details and server log |
| MySQL      | LATEST DETECTED DEADLOCK     |

Identify the cycle, granted resources, requested resources and selected victim.

## **Laboratory 10 — Prevent the illustrated deadlock with consistent ordering**

Repeat Laboratory 09, but have both sessions acquire account 1 before account 2.

Do not allow either transaction to acquire account 2 first.

Expected behavior:

```
Session A locks account 1.

Session B waits for account 1.

Session A locks account 2 and finishes.

Session B obtains account 1 and continues.
```

Ordinary blocking may still occur, but the particular two-resource cycle is removed.

Use `ROLLBACK` to restore the laboratory data.

This demonstrates why deadlock prevention and blocking elimination are different objectives.

## **Laboratory 11 — PostgreSQL snapshot retention**

Session A:

```
BEGIN ISOLATION LEVEL REPEATABLE READ;

SELECT balance
FROM lab_runtime_accounts
WHERE account_id = 1;
```

Session B:

```
UPDATE lab_runtime_accounts
SET balance = balance + 100
WHERE account_id = 1;
```

Assume Session B runs under autocommit or explicitly commits.

Session A repeats:

```
SELECT balance
FROM lab_runtime_accounts
WHERE account_id = 1;
```

It should continue observing the appropriate earlier snapshot value.

From Session C:

```
SELECT
    pid,
    state,
    xact_start,
    backend_xmin,
    age(backend_xmin)
FROM pg_stat_activity
WHERE xact_start IS NOT NULL;
```

Then commit or roll back Session A.

Restore the original balance after the experiment.

Expected learning outcome: a transaction can retain an old visibility horizon even while its individual SELECT operations are fast.

## **Laboratory 12 — MySQL consistent-read visibility**

Session A:

```
SET TRANSACTION ISOLATION LEVEL REPEATABLE READ;

START TRANSACTION;

SELECT balance
FROM lab_runtime_accounts
WHERE account_id = 1;
```

Session B updates and commits:

```
START TRANSACTION;

UPDATE lab_runtime_accounts
SET balance = balance + 100
WHERE account_id = 1;

COMMIT;
```

Session A repeats the ordinary SELECT.

Compare with a new transaction after Session A commits.

Inspect:

```
SELECT
    trx_id,
    trx_started,
    trx_state,
    trx_mysql_thread_id
FROM information_schema.INNODB_TRX;
```

Restore the original data.

This experiment demonstrates snapshot visibility. A three-row table will not reproduce substantial production undo-retention pressure.

## **Laboratory 13 — SQL Server versioned-read comparison**

Use two separate disposable SQL Server databases if possible:

```
Database A:
    Locking READ COMMITTED.

Database B:
    READ_COMMITTED_SNAPSHOT enabled.
```

An authorized administrator can configure RCSI for the dedicated test database:

```
ALTER DATABASE YourVersioningLab
SET READ_COMMITTED_SNAPSHOT ON;
```

The configuration change requires the appropriate database access conditions. Do not forcibly disconnect unrelated users.

Repeat an uncommitted UPDATE in one session and ordinary SELECT in another.

Capture:

```
Read result
Elapsed time
Lock waiting
Applicable version-store activity
Transaction behavior
```

Version-store requirements depend on ADR and the SQL Server version.

Restore the original database configuration if the database is to be reused.

## **Laboratory 14 — Observe transaction locks versus page latches**

SQL Server:

```
SELECT
    request_session_id,
    resource_type,
    request_mode,
    request_status
FROM sys.dm_tran_locks
WHERE resource_database_id = DB_ID();
```

Compare with:

```
SELECT
    session_id,
    wait_type,
    resource_description,
    wait_duration_ms
FROM sys.dm_os_waiting_tasks
WHERE wait_type LIKE 'PAGELATCH[_]%'
   OR wait_type LIKE 'PAGEIOLATCH[_]%';
```

While Laboratory 04 is running, observe the transaction-lock evidence.

It is entirely valid for no page-latch contention to appear.

This experiment teaches the diagnostic distinction rather than artificially forcing a hot-page incident.

## **Laboratory 15 — SQL Server sequential-key insert contention**

Create a dedicated table:

```
CREATE TABLE dbo.lab_insert_events
(
    event_id BIGINT IDENTITY(1,1) NOT NULL,
    payload VARCHAR(100) NOT NULL,

    CONSTRAINT PK_lab_insert_events
        PRIMARY KEY CLUSTERED (event_id)
);
```

From two controlled concurrent sessions:

```
DECLARE @i INT = 0;

WHILE @i < 1000
BEGIN
    INSERT INTO dbo.lab_insert_events(payload)
    VALUES (REPLICATE('X', 100));

    SET @i += 1;
END;
```

Record elapsed time, insert throughput, log waits and page-latch evidence.

Then test:

```
ALTER INDEX PK_lab_insert_events
ON dbo.lab_insert_events
SET (OPTIMIZE_FOR_SEQUENTIAL_KEY = ON);
```

Repeat under comparable conditions.

Do not assume a two-session workload will produce significant last-page contention.

If `WRITELOG` dominates, that may conceal the intended latch behavior.

Do not increase concurrency without confirming resource headroom.

## **Laboratory 16 — Compare parallel and serial execution**

SQL Server:

```
SET STATISTICS TIME ON;

SELECT
    user_id,
    SUM(amount)
FROM dbo.lab_runtime_orders
GROUP BY user_id
OPTION (MAXDOP 1);

SELECT
    user_id,
    SUM(amount)
FROM dbo.lab_runtime_orders
GROUP BY user_id
OPTION (MAXDOP 4);

SET STATISTICS TIME OFF;
```

Capture actual plans for each execution.

PostgreSQL:

```
BEGIN;

SET LOCAL max_parallel_workers_per_gather = 0;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    user_id,
    SUM(amount)
FROM lab_runtime_orders
GROUP BY user_id;

ROLLBACK;
```

Repeat with:

```
SET LOCAL max_parallel_workers_per_gather = 4;
```

Place the second execution inside a separate transaction.

Record:

| Metric                | Serial | Parallel candidate |
| --------------------- | ------ | ------------------ |
| Actual workers        |        |                    |
| CPU, where measured   |        |                    |
| Elapsed               |        |                    |
| Logical reads/buffers |        |                    |
| Temporary I/O         |        |                    |
| Worker skew           |        |                    |

Neither MAXDOP 4 nor PostgreSQL's worker limit guarantees that the optimizer chooses a parallel plan.

## **Laboratory 17 — Commit frequency comparison**

Use a separate staging table:

```
CREATE TABLE lab_commit_events
(
    event_id INT NOT NULL PRIMARY KEY,
    amount DECIMAL(14,2) NOT NULL
);
```

Compare two application-side loops that each insert 1,000 distinct records.

Strategy A:

```
For each record:
    Begin transaction
    Insert
    Commit
```

Strategy B:

```
For each batch of 100 records:
    Begin transaction
    Insert 100 records
    Commit
```

Keep the payload, indexes, durability settings and client execution environment comparable.

Clear or recreate the staging table between experiments.

Capture:

| Engine     | Relevant evidence                                    |
| ---------- | ---------------------------------------------------- |
| SQL Server | WRITELOG deltas, log-file latency, commit throughput |
| PostgreSQL | WAL statistics and applicable WAL I/O evidence       |
| MySQL      | Redo/binary-log activity, relevant file waits        |

This experiment changes transaction atomicity. Use only independent staging records for which batching is acceptable.

## **Laboratory 18 — CPU-intensive predicate optimization**

Before creating a date index, capture:

**SQL Server**

```
SELECT SUM(amount)
FROM dbo.lab_runtime_orders
WHERE YEAR(created_at) = 2025;
```

**PostgreSQL**

```
SELECT SUM(amount)
FROM lab_runtime_orders
WHERE EXTRACT(YEAR FROM created_at) = 2025;
```

**MySQL**

```
SELECT SUM(amount)
FROM lab_runtime_orders
WHERE YEAR(created_at) = 2025;
```

Rewrite for all three engines:

```
SELECT SUM(amount)
FROM lab_runtime_orders
WHERE created_at >= '2025-01-01'
  AND created_at <  '2026-01-01';
```

Candidate covering index:

SQL Server and PostgreSQL:

```
CREATE INDEX ix_lab_runtime_date
ON lab_runtime_orders(created_at)
INCLUDE (amount);
```

MySQL:

```
CREATE INDEX ix_lab_runtime_date
ON lab_runtime_orders(created_at, amount);
```

Compare the original predicate, rewritten predicate and indexed alternative.

The generated date distribution means the year predicate selects a substantial fraction of the table. A scan can remain economically appropriate.

Repeat with a narrow fixed date range to investigate a more selective access pattern.

## **Laboratory 19 — Client result-consumption behavior**

Execute:

```
SELECT
    order_id,
    user_id,
    amount,
    payload
FROM lab_runtime_orders
WHERE order_id <= 100000;
```

Using an application driver that supports incremental fetching, compare:

```
Variant A:
    Fetch and consume the result promptly.

Variant B:
    Introduce a small controlled delay between fetch batches.
```

Capture server-side statement duration, client-side elapsed time and applicable client/network waits.

Some drivers buffer complete results, so slowing application iteration may not create server-side backpressure.

Verify the actual driver's fetch mode.

Do not hold a production transaction open for this experiment.

## **Laboratory 20 — Performance Schema wait profiling**

MySQL:

```
SELECT *
FROM performance_schema.setup_consumers
WHERE NAME LIKE 'events_waits%';
```

Inspect relevant instruments:

```
SELECT NAME, ENABLED, TIMED
FROM performance_schema.setup_instruments
WHERE NAME LIKE 'wait/io/file/innodb/%';
```

Capture wait-summary counters.

Execute an analytical query.

Capture counters again and calculate deltas.

Expected learning outcome: distinguish enabled instrumentation, current events, historical events and cumulative summaries.

Enable additional consumers only in an authorized environment and restore their previous configuration afterward.

## **Laboratory 21 — PostgreSQL wait-event sampling**

While Laboratory 06 is running, use Session C:

```
SELECT
    clock_timestamp() AS sampled_at,
    pid,
    state,
    wait_event_type,
    wait_event,
    pg_blocking_pids(pid)
FROM pg_stat_activity
WHERE state = 'active'
  AND pid <> pg_backend_pid();
```

Repeat several times during the controlled blocking interval.

Then release the blocker and repeat.

Observe that the wait event can disappear immediately after the dependency is resolved.

For production-quality sampling, use an external collector with bounded sampling frequency and appropriate historical retention.

## **Laboratory 22 — Worker starvation without exhausting the server**

This is a conceptual and observation-based exercise.

Use only two or four controlled blocked sessions against the laboratory account table.

Observe:

```
SELECT
    scheduler_id,
    current_workers_count,
    active_workers_count,
    runnable_tasks_count,
    work_queue_count
FROM sys.dm_os_schedulers
WHERE status = 'VISIBLE ONLINE';
```

Then release the blocking transaction.

The experiment may produce no `THREADPOOL` waits, which is desirable.

The goal is to observe how blocked work can retain execution resources, not to make the database unresponsive.

## **Laboratory 23 — PostgreSQL schema-lock blocking**

Session A:

```
BEGIN;

SELECT *
FROM lab_runtime_accounts;
```

Session B:

```
BEGIN;

SET LOCAL lock_timeout = '10s';

ALTER TABLE lab_runtime_accounts
ADD COLUMN lab_note INT;
```

Session C:

```
SELECT
    pid,
    locktype,
    relation::regclass,
    mode,
    granted,
    waitstart
FROM pg_locks
WHERE relation =
      'lab_runtime_accounts'::regclass;
```

Observe incompatible table-lock requirements.

Cleanup:

```
-- Session A
ROLLBACK;
```

After Session B completes or times out:

```
-- Session B
ROLLBACK;
```

PostgreSQL transactional DDL makes the rollback suitable for this specific laboratory operation.

## **Laboratory 24 — MySQL metadata-lock blocking**

Session A:

```
START TRANSACTION;

SELECT *
FROM lab_runtime_accounts;
```

Session B:

```
SET @old_mdl_timeout =
    @@SESSION.lock_wait_timeout;

SET SESSION lock_wait_timeout = 10;

ALTER TABLE lab_runtime_accounts
ADD COLUMN lab_note INT NULL;
```

Session C:

```
SELECT *
FROM sys.schema_table_lock_waits;
```

Observe the metadata lock rather than an ordinary InnoDB row-lock conflict.

After observation, release Session A.

MySQL DDL can implicitly commit and the column may be added once the blocker releases. If the ALTER succeeds, clean up explicitly:

```
ALTER TABLE lab_runtime_accounts
DROP COLUMN lab_note;
```

Restore Session B's timeout.

This demonstrates a significant cross-engine difference in transactional DDL behavior.

## **Laboratory 25 — Full six-table runtime investigation**

Run the established anchor query under a controlled workload.

Capture:

```
Actual execution plan
Estimated and actual cardinality
Accumulated CPU
Wall-clock elapsed
Logical and physical read evidence
Memory grants or operation workspace
Sort and Hash spills
Parallel worker statistics
Current and historical waits
Blocking dependencies
Temporary I/O
Result correctness
```

Compare the original query with:

| Variant | Primary change                          |
| ------- | --------------------------------------- |
| A       | Original physical and logical design    |
| B       | Improved selective access paths         |
| C       | Improved cardinality information        |
| D       | Appropriate plan specialization         |
| E       | Workspace correction                    |
| F       | Parallel-strategy correction            |
| G       | Review multiplicity factorization       |
| H       | Combined equivalent-result optimization |

Measure the effect on other concurrent requests, not just the reporting query.

## **Laboratory completion tracker**

### **Lesson 12 laboratory progress**

0 / 25 completed

01 — SQL Server scheduler inventory

02 — CPU versus waiting requests

03 — SQL Server wait interval

04 — SQL Server blocking

05 — Sleeping head blocker

06 — PostgreSQL blocking

07 — MySQL InnoDB blocking

08 — Versioned reads versus writers

09 — Cross-engine deadlock

10 — Consistent lock ordering

11 — PostgreSQL snapshot retention

12 — MySQL consistent reads

13 — SQL Server versioned reads

14 — Locks versus latches

15 — Sequential-key inserts

16 — Parallel versus serial execution

17 — Commit frequency

18 — Predicate CPU optimization

19 — Client result consumption

20 — Performance Schema profiling

21 — PostgreSQL wait sampling

22 — Worker occupancy

23 — PostgreSQL schema locks

24 — MySQL metadata locks

25 — Six-table runtime investigation

&#x20;Copy laboratory checklist

# **31. Production incident troubleshooting framework**

Imagine that you are responsible for a mission-critical payment database.

At 10:00, the application team reports:

```
Payment authorization latency:
    Previously: 80 ms
    Currently:  15 seconds

Application connection pool:
    Nearly exhausted

Database CPU:
    35%

Storage:
    No obvious infrastructure failure
```

The database is slow, but CPU utilization does not indicate conventional CPU saturation.

How should you investigate?

## **31.1 Production diagnostic sequence**

**1**

**Establish incident scope**

Identify affected applications, databases, statement families and the beginning of the regression.

**2**

**Measure workload behavior**

Capture throughput, error rates, latency percentiles, active requests and connection occupancy.

**3**

**Check host resource conditions**

Inspect CPU, scheduling, memory pressure, storage latency and infrastructure limits.

**4**

**Identify dominant current waits**

Collect request/task waits, PostgreSQL activity events or Performance Schema waits.

**5**

**Find dependency chains**

Identify head blockers, long transactions, metadata locks and resource holders.

**6**

**Compare historical evidence**

Look for plan changes, deployments, statistics updates, workload shifts or resource changes.

**7**

**Inspect actual execution plans**

Locate unnecessary processing, cardinality errors, spills and worker imbalance.

**8**

**Contain the incident safely**

Use the least disruptive validated intervention while protecting transactional correctness.

**9**

**Correct the root cause**

Improve query design, indexing, transaction boundaries, resource admission or infrastructure.

**10**

**Validate and monitor**

Confirm recovery across representative parameters, concurrency, throughput and tail latency.

## **31.2 Runtime troubleshooting decision tree**

## **31.3 Root-cause decision matrix**

| Observation                              | Likely investigation                         | Candidate correction                             |
| ---------------------------------------- | -------------------------------------------- | ------------------------------------------------ |
| High CPU, high logical reads             | Excessive execution work                     | Index, rewrite or better cardinality estimates   |
| High CPU, low throughput                 | Synchronization, retries or changed workload | Identify hot structures and CPU consumers        |
| SOS_SCHEDULER_YIELD with runnable queues | CPU scheduling pressure                      | Reduce CPU work and active concurrency           |
| THREADPOOL with low CPU                  | Worker starvation                            | Investigate blocking and long resource occupancy |
| CXPACKET/CXCONSUMER                      | Parallel coordination                        | Inspect skew, exchange behavior and DOP          |
| PAGEIOLATCH_SH with high read volume     | Access amplification or cache misses         | Reduce page retrieval                            |
| PAGEIOLATCH_SH with high file latency    | Storage bottleneck                           | Investigate storage queues and capacity          |
| PAGELATCH_EX on rightmost leaf           | Last-page insert contention                  | Appropriate index and concurrency design         |
| PAGELATCH on tempdb allocation pages     | Allocation contention                        | Identify page type and review tempdb design      |
| WRITELOG with excessive commits          | Commit-frequency overhead                    | Safe transaction batching                        |
| WRITELOG with high flush latency         | Log storage                                  | Investigate durability I/O path                  |
| RESOURCE_SEMAPHORE                       | Workspace admission                          | Reduce grants, concurrency or execution work     |
| LCK_M\_\*                                | Transaction dependency                       | Find head blocker and transaction scope          |
| PostgreSQL Lock/transactionid            | Conflicting transaction                      | Investigate `pg_blocking_pids()`                 |
| PostgreSQL LWLock                        | Shared internal synchronization              | Identify corresponding internal structure        |
| MySQL data_lock_waits                    | InnoDB data-lock dependency                  | Investigate transaction and index access         |
| MySQL metadata lock pending              | Schema/metadata dependency                   | Resolve transaction or deployment contention     |
| Growing version store or undo history    | Old visibility requirements                  | Investigate transaction lifetimes                |
| Client communication waits               | Slow result consumption                      | Reduce result size or improve fetch behavior     |
| Repeated deadlocks                       | Circular dependencies                        | Consistent access order and bounded retries      |

## **31.4 Quantifying workload impact through Little's Law**

Suppose a payment system processes 500 requests per second.

Normal response time:

\\[ W=0.08\text{ seconds} \\]

Average in-flight requests:

\\[ L=500\times0.08=40 \\]

Now a blocking incident increases average response time to 15 seconds.

At the same admitted throughput under stable assumptions:

\\[ L=500\times15=7500 \\]

The system would require an average of 7,500 in-flight requests.

If the application connection pool allows only 200 active database requests, that workload cannot continue under the same assumptions. Requests must queue elsewhere, time out, be rejected or complete at a lower throughput.

This is how one database blocking incident can propagate into application connection exhaustion and cascading latency.

## **31.5 Interactive workload saturation model**

### **Database latency and application connection occupancy**

Incoming requests per second

**500**

Normal connection-holding duration

**80 ms**

Incident connection-holding duration

**15.0 s**

Available active database connections

**200**

Normal modeled occupancy

# **40.0**

Incident required occupancy

# **7,500**

Normal workload

**20.0% of pool**

Incident workload

**3750.0% of pool**

Modeled connection-limited completion capacity during incident

# **13.3 requests/sec**

&#x20;Incoming demand cannot be sustained by this connection capacity under the modeled holding duration.

Little's Law teaching model assuming one database connection is occupied throughout each specified holding interval. Real pools, retries and admission queues change realized throughput.

This explains why increasing an application's connection-pool limit is not automatically a solution.

It may simply transfer the queue into the database, where more workers, transactions and other resources become occupied.

## **31.6 Production anti-patterns**

| Anti-pattern                                            | Why it is problematic                                        |
| ------------------------------------------------------- | ------------------------------------------------------------ |
| Treat every slow query as a bad execution plan          | Runtime dependencies may dominate                            |
| Restart SQL Server to clear waits                       | Loses evidence and may introduce additional disruption       |
| Clear global wait counters during an incident           | Destroys monitoring baselines                                |
| Force MAXDOP 1 because CXPACKET is high                 | May sacrifice beneficial parallelism                         |
| Increase max worker threads immediately                 | Can amplify existing resource contention                     |
| Add CPU to resolve ordinary lock blocking               | Does not remove the dependency                               |
| Upgrade storage for PAGELATCH contention                | In-memory synchronization may be the actual problem          |
| Use NOLOCK everywhere                                   | Can violate result correctness                               |
| Kill every blocking session                             | Can disrupt critical operations and trigger rollback work    |
| Disable deadlock detection casually                     | Can convert detected cycles into prolonged timeout incidents |
| Remove all indexes to improve writes                    | Can worsen access paths and lock footprints                  |
| Relax durability to hide WRITELOG waits                 | Changes data-loss and recovery behavior                      |
| Increase application connection pools indiscriminately  | Can amplify database concurrency pressure                    |
| Treat PostgreSQL active state as CPU usage              | Active queries can be waiting                                |
| Treat MySQL Threads_running as hardware-running threads | Includes applicable non-sleeping waiting work                |
| Compare cumulative waits across unequal intervals       | Produces misleading workload comparisons                     |

# **32. Runtime performance reference cheat sheet**

## **32.1 Cross-engine diagnostic comparison**

| Capability                   | SQL Server                        | PostgreSQL 18                | MySQL 8.4                    |
| ---------------------------- | --------------------------------- | ---------------------------- | ---------------------------- |
| Execution model              | SQLOS workers                     | Backend processes            | Server threads               |
| Current SQL activity         | dm_exec_requests                  | pg_stat_activity             | events_statements_current    |
| Worker diagnostics           | dm_os_workers / tasks             | Backend and worker PIDs      | Performance Schema threads   |
| Runnable queues              | dm_os_schedulers                  | Operating system             | Operating system             |
| Global cumulative waits      | dm_os_wait_stats                  | No direct core equivalent    | Performance Schema summaries |
| Current task waits           | dm_os_waiting_tasks               | wait_event columns           | events_waits_current         |
| Historical statement metrics | Query Store                       | pg_stat_statements           | Statement digest summaries   |
| Blocking graph               | Request/task and transaction DMVs | pg_blocking_pids             | data_lock_waits              |
| Lock inventory               | dm_tran_locks                     | pg_locks                     | data_locks                   |
| Metadata locking             | Applicable schema locks           | Relation lock modes          | metadata_locks               |
| Deadlock evidence            | Extended Events                   | Error and server logs        | InnoDB status/error log      |
| Internal synchronization     | Latches and spinlocks             | LWLocks and other primitives | Mutexes and rwlocks          |
| Version cleanup              | Applicable version stores         | Vacuum                       | Purge                        |
| Workspace control            | Memory grants                     | work_mem                     | Operation-specific buffers   |

## **32.2 SQL Server wait-type cheat sheet**

| Wait                             | First question to investigate                                  |
| -------------------------------- | -------------------------------------------------------------- |
| SOS_SCHEDULER_YIELD              | Is there excessive CPU work or sustained scheduling delay?     |
| THREADPOOL                       | What is occupying the workers?                                 |
| CXPACKET                         | What is limiting applicable producer-side parallel progress?   |
| CXCONSUMER                       | Are producers slow or is the waiting normal?                   |
| CXSYNC_PORT                      | What exchange synchronization is occurring?                    |
| CXSYNC_CONSUMER                  | What consumer synchronization is occurring?                    |
| PAGEIOLATCH_SH                   | Are we reading too many pages, or are the reads slow?          |
| PAGELATCH_EX                     | Which in-memory database page is contended?                    |
| LATCH_EX                         | Which internal latch class or structure is contended?          |
| SPINLOCK_EXT                     | Is applicable SQL Server 2025 spinlock waiting significant?    |
| WRITELOG                         | Is log-flush latency or volume limiting commit progress?       |
| RESOURCE_SEMAPHORE               | Which queries hold and request execution workspace?            |
| RESOURCE_SEMAPHORE_QUERY_COMPILE | Is optimization memory constrained?                            |
| LCK_M_S                          | Which conflicting lock prevents shared access?                 |
| LCK_M_X                          | Which conflicting resource prevents exclusive access?          |
| LCK_M_U                          | Which resource prevents update-lock acquisition?               |
| ASYNC_NETWORK_IO                 | Is the client consuming results slowly?                        |
| HADR_SYNC_COMMIT                 | Is synchronous replica acknowledgement delaying commit?        |
| IO_COMPLETION                    | Which applicable I/O operation is pending?                     |
| BTREE_INSERT_FLOW_CONTROL        | Is sequential-key insertion flow control improving throughput? |

## **32.3 Essential mathematical formulas**

| Measurement                          | Formula                                            |
| ------------------------------------ | -------------------------------------------------- |
| CPU-equivalent demand                | Requests/sec × CPU milliseconds/request / 1000     |
| Modeled CPU utilization              | CPU-equivalent demand / available CPU-equivalents  |
| Approximate serial non-CPU time      | Elapsed − CPU                                      |
| Effective parallel CPU-equivalents   | Accumulated CPU / elapsed                          |
| SQL Server resource wait             | Total recorded wait − signal wait                  |
| Signal-wait fraction                 | Signal wait / total recorded wait                  |
| Average wait                         | Accumulated wait / wait count                      |
| Approximate waiting-task equivalents | Accumulated wait seconds / observation seconds     |
| Parallel skew ratio                  | Maximum worker rows / ideal average worker rows    |
| I/O operations per second            | Change in I/O count / interval seconds             |
| Average file I/O latency             | Change in stall milliseconds / change in I/O count |
| Storage throughput                   | Change in transferred bytes / interval duration    |
| CPU per completed transaction        | Accumulated CPU / completed transactions           |
| Modeled concurrent requests          | Arrival rate × residence duration                  |
| Speedup                              | Original elapsed / improved elapsed                |
| Approximate serialized commit cost   | Commit count × average independent flush latency   |

The formulas require consistent measurement scope and units.

In particular, serial CPU subtraction and accumulated parallel wait accounting must not be mixed.

# **33. Interactive runtime performance investigation worksheet**

The following worksheet can be used when analyzing actual production measurements.

It compares CPU, elapsed, I/O, memory, lock waiting and other runtime evidence without automatically assuming that the largest counter identifies the root cause.

### **Query runtime evidence analyzer**

Wall-clock elapsed (ms)

Accumulated CPU (ms)

Parallel execution or overlapping worker accounting

Average CPU-equivalents

# **0.07**

Accumulated recorded waits

# **27,500 ms**

Approximate serial non-CPU duration

# **28,000 ms**



**Wait categories**

&#x20;Add wait category

**Share of entered accumulated wait time**

Transaction locks

**72.7%**

Data page I/O

**18.2%**

Scheduling

**3.6%**

Memory admission

**3.6%**

Other recorded waits

**1.8%**

&#x20;Copy runtime evidence as CSVEnter measurements from the same request or comparable observation interval. Wait shares are percentages of entered accumulated waits, not necessarily percentages of query elapsed time.

## **33.1 Production incident evidence record**

For every significant database-performance incident, preserve the following:

| Evidence category    | Information                                                |
| -------------------- | ---------------------------------------------------------- |
| Incident identity    | Start/end time, affected service and severity              |
| Database environment | Engine, version, edition and resource limits               |
| Workload             | Arrival rate, throughput, active requests                  |
| Application impact   | Latency percentiles, timeouts and errors                   |
| CPU                  | Host, database and statement-level usage                   |
| Scheduling           | Runnable queues, worker availability, OS limits            |
| Current waits        | Request/task/backend/thread evidence                       |
| Historical waits     | Comparable interval deltas                                 |
| Blocking             | Head blocker, dependency chain and transaction age         |
| Execution plan       | Actual rows, operators, estimates and resource consumption |
| Memory               | Grants, workspace and spills                               |
| Storage              | Read/write latency, volume and IOPS                        |
| Transaction log      | Flush activity and durability dependencies                 |
| Version retention    | Old snapshots, version stores or undo history              |
| Resolution           | Containment and root-cause correction                      |
| Verification         | Result correctness, throughput and latency recovery        |

This creates a reproducible engineering record rather than an undocumented collection of tuning changes.

# **34. Official technical references**

## **SQL Server**

| Documentation                                                                                                                                                                             | Deep-dive subject                                 |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------- |
| [Thread and Task Architecture Guide](https://learn.microsoft.com/en-us/sql/relational-databases/thread-and-task-architecture-guide?utm_source=chatgpt.com)                                | Workers, tasks, schedulers and parallel execution |
| [sys.dm_os_schedulers](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-schedulers-transact-sql?utm_source=chatgpt.com)               | Scheduler diagnostics                             |
| [sys.dm_os_wait_stats](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-wait-stats-transact-sql?utm_source=chatgpt.com)               | Wait definitions and accounting                   |
| [sys.dm_exec_requests](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-exec-requests-transact-sql?utm_source=chatgpt.com)               | Active execution diagnostics                      |
| [Troubleshoot High CPU Usage](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/troubleshoot-high-cpu-usage-issues?utm_source=chatgpt.com)                   | CPU investigation                                 |
| [Troubleshoot Slow-Running Queries](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/troubleshoot-slow-running-queries?utm_source=chatgpt.com)              | Runtime analysis                                  |
| [Understand and Resolve Blocking](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/understand-resolve-blocking?utm_source=chatgpt.com)                      | Blocking and transaction dependencies             |
| [Transaction Locking and Row Versioning Guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide?utm_source=chatgpt.com) | Concurrency architecture                          |
| [Optimized Locking](https://learn.microsoft.com/en-us/sql/relational-databases/performance/optimized-locking?utm_source=chatgpt.com)                                                      | Transaction ID locking and LAQ                    |
| [SQL Server Deadlocks Guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-deadlocks-guide?utm_source=chatgpt.com)                                                | Detection, reporting and prevention               |
| [Diagnose and Resolve Latch Contention](https://learn.microsoft.com/en-us/sql/relational-databases/diagnose-resolve-latch-contention?utm_source=chatgpt.com)                              | Internal page synchronization                     |
| [Diagnose and Resolve Spinlock Contention](https://learn.microsoft.com/en-us/sql/relational-databases/diagnose-resolve-spinlock-contention?utm_source=chatgpt.com)                        | Low-level synchronization                         |
| [Resolve Last-Page Insert Contention](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/resolve-pagelatch-ex-contention?utm_source=chatgpt.com)              | Sequential index contention                       |

## **PostgreSQL**

| Documentation                                                                                                   | Deep-dive subject                   |
| --------------------------------------------------------------------------------------------------------------- | ----------------------------------- |
| [Concurrency Control](https://www.postgresql.org/docs/18/mvcc.html?utm_source=chatgpt.com)                      | MVCC and concurrency                |
| [Transaction Isolation](https://www.postgresql.org/docs/18/transaction-iso.html?utm_source=chatgpt.com)         | Snapshot and serializable behavior  |
| [Explicit Locking](https://www.postgresql.org/docs/18/explicit-locking.html?utm_source=chatgpt.com)             | Lock modes and deadlocks            |
| [Monitoring Database Activity](https://www.postgresql.org/docs/18/monitoring-stats.html?utm_source=chatgpt.com) | Wait events and activity statistics |
| [Viewing Locks](https://www.postgresql.org/docs/18/monitoring-locks.html?utm_source=chatgpt.com)                | Lock investigation                  |
| [pg_locks](https://www.postgresql.org/docs/18/view-pg-locks.html?utm_source=chatgpt.com)                        | Lock inventory                      |
| [pg_stat_statements](https://www.postgresql.org/docs/18/pgstatstatements.html?utm_source=chatgpt.com)           | Statement history                   |
| [Routine Vacuuming](https://www.postgresql.org/docs/18/routine-vacuuming.html?utm_source=chatgpt.com)           | Version cleanup                     |
| [WAL Internals](https://www.postgresql.org/docs/18/wal-internals.html?utm_source=chatgpt.com)                   | Transaction logging                 |
| [EXPLAIN](https://www.postgresql.org/docs/18/sql-explain.html?utm_source=chatgpt.com)                           | Actual execution instrumentation    |

## **MySQL**

| Documentation                                                                                                                                      | Deep-dive subject                    |
| -------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------ |
| [InnoDB Locking and Transaction Model](https://dev.mysql.com/doc/refman/8.4/en/innodb-locking-transaction-model.html?utm_source=chatgpt.com)       | Concurrency architecture             |
| [InnoDB Locking](https://dev.mysql.com/doc/refman/8.4/en/innodb-locking.html?utm_source=chatgpt.com)                                               | Record, gap and next-key locks       |
| [Transaction Isolation Levels](https://dev.mysql.com/doc/refman/8.4/en/innodb-transaction-isolation-levels.html?utm_source=chatgpt.com)            | Isolation behavior                   |
| [InnoDB Multi-Versioning](https://dev.mysql.com/doc/refman/8.4/en/innodb-multi-versioning.html?utm_source=chatgpt.com)                             | Undo and version reconstruction      |
| [Deadlocks in InnoDB](https://dev.mysql.com/doc/refman/8.4/en/innodb-deadlocks.html?utm_source=chatgpt.com)                                        | Deadlock handling                    |
| [Performance Schema](https://dev.mysql.com/doc/refman/8.4/en/performance-schema.html?utm_source=chatgpt.com)                                       | Instrumentation architecture         |
| [Wait Event Tables](https://dev.mysql.com/doc/refman/8.4/en/performance-schema-wait-tables.html?utm_source=chatgpt.com)                            | Current and historical waits         |
| [Statement Event Tables](https://dev.mysql.com/doc/refman/8.4/en/performance-schema-statement-tables.html?utm_source=chatgpt.com)                  | SQL execution evidence               |
| [data_locks](https://dev.mysql.com/doc/refman/8.4/en/performance-schema-data-locks-table.html?utm_source=chatgpt.com)                              | Data-lock inventory                  |
| [data_lock_waits](https://dev.mysql.com/doc/refman/8.4/en/performance-schema-data-lock-waits-table.html?utm_source=chatgpt.com)                    | Blocking relationships               |
| [metadata_locks](https://dev.mysql.com/doc/refman/8.4/en/performance-schema-metadata-locks-table.html?utm_source=chatgpt.com)                      | Metadata dependencies                |
| [Monitoring InnoDB Mutex Waits](https://dev.mysql.com/doc/refman/8.4/en/monitor-innodb-mutex-waits-performance-schema.html?utm_source=chatgpt.com) | Internal synchronization diagnostics |

**Validation scope:** Engine-specific mechanisms were researched using official Microsoft, PostgreSQL and MySQL documentation. I selected SQL Server 2022/2025, PostgreSQL 18 and MySQL 8.4 to maintain consistency with our earlier lessons. The diagrams are conceptual, and execution plans, benchmark measurements and resource models are illustrative. The laboratory SQL has not been executed against live database instances. Exact plans, instrumentation availability, permissions, configuration prerequisites and performance results need to be verified in your laboratory environment.

# **35. What you must remember from Lesson 12**

The complete runtime-performance architecture can now be understood as a chain of dependencies.

| Fundamental principle                           | Meaning                                                              |
| ----------------------------------------------- | -------------------------------------------------------------------- |
| CPU time differs from elapsed time              | A slow query may perform very little CPU work                        |
| Running differs from runnable                   | A ready worker may still wait for scheduling                         |
| Workers differ from CPUs                        | Worker starvation can occur without CPU saturation                   |
| Resource waits differ from signal waits         | Resource availability and scheduling are separate                    |
| Parallel waits are not automatically harmful    | Inspect actual worker progress and skew                              |
| PAGEIOLATCH differs from PAGELATCH              | Storage I/O and in-memory synchronization need different corrections |
| WRITELOG reflects durability work               | Preserve required transaction guarantees                             |
| RESOURCE_SEMAPHORE reflects workspace admission | Memory reservation affects other requests                            |
| Blocking is not necessarily a deadlock          | A dependency can resolve without aborting a participant              |
| Locks differ from latches and spinlocks         | Logical correctness and physical synchronization are different       |
| MVCC does not eliminate all blocking            | Writers, metadata and other dependencies remain                      |
| Long snapshots consume resources                | Version retention and cleanup affect sustained performance           |
| Historical counters require context             | Use comparable observation intervals                                 |
| The largest wait is not always the root cause   | Trace the underlying dependency                                      |
| Throughput matters alongside latency            | Optimize the complete concurrent workload                            |

The most important professional principle of this lesson is:

**When a query is slow, do not immediately ask which index is missing. First determine whether the query is performing useful CPU work, waiting to be scheduled, waiting for a resource, blocked by another transaction or constrained by an inefficient execution strategy.**

Once you identify the mechanism limiting progress, you can select the appropriate correction.

# **Learning progress — Lessons 01–12**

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

12 lessons covered. Practical laboratory completion is separate.

You now have a substantial foundation across four major areas of database performance engineering.

**Physical execution**

Scans, seeks, joins, sorting, aggregation, materialization and parallel exchanges.

Lessons 01–07

**Optimizer internals**

Statistics, cardinality, plan search, costing and transformations.

Lessons 08–09

**Adaptive execution**

Plan reuse, parameter sensitivity, PSP, OPPO and execution feedback.

Lesson 10

**Runtime resources**

Memory, buffers, spills, CPU, scheduling, waits and concurrency.

Lessons 11–12

# **Next lesson — Lesson 13**

## **Storage Engine Internals, Disk I/O, Transaction Logs, WAL, Checkpoints & Recovery**

Lesson 11 investigated memory and temporary storage.

Lesson 12 investigated execution scheduling and runtime dependencies.

Lesson 13 will follow a database operation all the way from its logical execution plan to the physical storage engine.

We will investigate how a database reads, modifies, logs, flushes and recovers its records.

**Physical storage**

Pages, extents, tuple layouts, allocation and fragmentation.

**Transaction logging**

SQL Server log, PostgreSQL WAL and InnoDB redo/undo.

**Checkpoint and recovery**

Dirty-page flushing, crash consistency and recovery work.

**I/O performance**

Latency, IOPS, throughput, queue depth and write amplification.

## **Lesson 13 roadmap**

| Topic                         | Deep-dive focus                                            |
| ----------------------------- | ---------------------------------------------------------- |
| Storage hierarchy             | RAM, SSD, NVMe and persistent media                        |
| Physical row formats          | SQL Server records, PostgreSQL tuples, InnoDB records      |
| Page architecture             | Page headers, slots, free space and allocation             |
| B-tree modifications          | Page splits, fill factor and fragmentation                 |
| Storage I/O                   | Random versus sequential access                            |
| Asynchronous I/O              | Queue depth, read-ahead and prefetch                       |
| IOPS and throughput           | Storage performance calculations                           |
| Write amplification           | Data, index, log and maintenance writes                    |
| SQL Server transaction log    | Log records, LSNs and virtual log files                    |
| PostgreSQL WAL                | WAL records, segments and full-page images                 |
| InnoDB redo log               | Redo generation and checkpoint capacity                    |
| Undo storage                  | Rollback, MVCC and purge                                   |
| WAL durability                | Log-before-data consistency                                |
| Group commit                  | Commit scheduling and flush optimization                   |
| Checkpoint internals          | Dirty-page flushing and recovery distance                  |
| Crash recovery                | Analysis, redo and undo concepts                           |
| ARIES architecture            | Recovery principles and implementation distinctions        |
| Accelerated Database Recovery | SQL Server persistent versioning and rollback              |
| PostgreSQL recovery           | WAL replay and recovery behavior                           |
| InnoDB recovery               | Redo replay, undo and doublewrite                          |
| Log growth and retention      | Truncation, recycling and reuse dependencies               |
| Storage diagnostics           | DMVs, pg_stat_io and Performance Schema                    |
| Before-and-after tuning       | Reduce I/O and log amplification                           |
| Practical laboratories        | Observe logging, page access and recovery-related behavior |

Start Lesson 13 — Storage Engine, Logging & Recovery Internals&#x20;
