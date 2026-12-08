---
status: learning
tags: [databases, query-profiler, runtime-and-storage]
updated: 2026-12
---

# **Lesson 11 — Memory Architecture, Buffer Pool, Memory Grants, TempDB & Disk Spill Internals**

Phase 4 — Database Runtime Internals & Resource Performance Engineering

In Lessons 01–10, we learned how database engines construct execution plans, select physical operators, estimate cardinalities, enumerate join orders, reuse plans and adapt execution strategies.

Now we will move deeper into the execution engine itself.

Consider three production queries:

| Query   | CPU time  | Elapsed time | Primary problem              |
| ------- | --------- | ------------ | ---------------------------- |
| Query A | 2 seconds | 45 seconds   | Waiting for execution memory |
| Query B | 8 seconds | 60 seconds   | Sort and Hash Join spills    |
| Query C | 1 second  | 30 seconds   | Physical page reads          |

All three queries are slow, but each has a fundamentally different resource bottleneck.

Creating another index, forcing a Hash Join or updating statistics without understanding the resource problem may not solve any of them.

The central question of this lesson is:

**How do database engines allocate, consume, reuse and release memory, and what happens when the workload requires more memory than is available?**

We will investigate this from the perspective of a database engine developer, DBA, performance engineer and enterprise database architect.

## **Lesson roadmap**

| Section | Topic                                                |
| ------- | ---------------------------------------------------- |
| 01      | Database memory architecture                         |
| 02      | Memory ownership and allocation lifetimes            |
| 03      | SQL Server memory architecture and memory clerks     |
| 04      | Buffer pool internals                                |
| 05      | Page lifecycle, dirty pages and eviction             |
| 06      | Lazy Writer and Checkpoint                           |
| 07      | PostgreSQL shared_buffers and operating system cache |
| 08      | PostgreSQL memory contexts                           |
| 09      | InnoDB buffer pool internals                         |
| 10      | Logical reads, physical reads and read-ahead         |
| 11      | Working sets and cache efficiency                    |
| 12      | SQL Server query memory grants                       |
| 13      | Resource semaphores and query admission              |
| 14      | PostgreSQL work_mem and hash_mem_multiplier          |
| 15      | MySQL Sort and Join buffers                          |
| 16      | Parallel execution memory consumption                |
| 17      | In-memory and external sorting                       |
| 18      | Hash Join and Hash Aggregate spills                  |
| 19      | SQL Server tempdb architecture                       |
| 20      | Tempdb allocation contention and diagnostics         |
| 21      | PostgreSQL temporary files and temporary tables      |
| 22      | MySQL internal temporary tables and TempTable        |
| 23      | Internal and external memory pressure                |
| 24      | Memory Grant Feedback and adaptive sizing            |
| 25      | Resource Governor and workload isolation             |
| 26      | Memory capacity and concurrency calculations         |
| 27      | Cross-engine execution-plan investigations           |
| 28      | Before-and-after optimization scenarios              |
| 29      | Complete six-table anchor-query investigation        |
| 30      | Practical laboratories                               |
| 31      | Production troubleshooting framework                 |
| 32      | Reference cheat sheet                                |

Our reference platforms are SQL Server 2022/2025, PostgreSQL 18 and MySQL 8.4 InnoDB.

We will continue using our established production-scale e-commerce database:

| Table       | Rows        |
| ----------- | ----------- |
| users       | 5 million   |
| orders      | 50 million  |
| order_items | 150 million |
| products    | 500,000     |
| reviews     | 20 million  |
| categories  | 5,000       |

Execution-plan excerpts, memory calculations and benchmark figures are illustrative unless explicitly described as measured results.

# **1. Database memory architecture**

## **1.1 Memory is not a single resource pool**

When a database server has 128 GiB of RAM, it does not simply allocate all 128 GiB to query execution.

Different database components need memory for different purposes.

| Memory category         | Responsibility                               |
| ----------------------- | -------------------------------------------- |
| Data page cache         | Retain table and index pages                 |
| Plan cache              | Retain applicable compiled plans             |
| Execution workspace     | Sorts, hashes and other operators            |
| Session memory          | Connection state and session-specific data   |
| Transaction memory      | Transaction and locking structures           |
| Metadata cache          | Object definitions, catalogs and descriptors |
| Compilation memory      | Parsing, optimization and plan construction  |
| Log buffers             | Buffer transaction-log or redo-log records   |
| Background processing   | Maintenance, flushing and recovery           |
| Operating system memory | Kernel, filesystem cache and other processes |

These categories can compete for physical memory.

## **1.2 General database memory architecture**

Conceptual memory ownership, not a fixed partitioning scheme. Actual memory management differs across SQL Server, PostgreSQL and MySQL.

## **1.3 Shared memory versus private memory**

There are three especially important memory scopes.

**Shared**

Used by multiple sessions or engine components.

Example: data page cache.

**Session**

Associated with a particular connection or backend.

Example: prepared-statement state.

**Execution**

Allocated for particular query operations.

Example: a Sort workspace.

A 1 GiB shared cache is not multiplied by the number of sessions.

A 1 GiB private allocation potentially can be.

This distinction becomes extremely important when calculating production memory requirements.

## **1.4 Database memory allocation is not physical memory usage**

These concepts must be distinguished:

| Concept                        | Meaning                                                  |
| ------------------------------ | -------------------------------------------------------- |
| Reserved virtual address space | Address ranges reserved for possible use                 |
| Committed memory               | Memory backed by applicable operating system commitments |
| Resident memory                | Pages currently resident in physical RAM                 |
| Allocated engine memory        | Memory attributed to engine allocations                  |
| Granted query memory           | Workspace reservation available to an execution          |
| Used query memory              | Workspace actually consumed                              |
| Cached memory                  | Memory retaining reusable information                    |

For example, a query granted 1 GiB of workspace does not necessarily touch every byte of that grant.

Likewise, a process can reserve a large virtual address range without consuming an equivalent amount of physical RAM.

Do not add memory metrics from different accounting layers without first understanding whether they overlap.

# **2. Memory ownership and allocation lifetimes**

Database engines manage memory using ownership structures and lifetimes.

The key engineering question is not merely:

> How much memory is allocated?

It is:

> Which component owns this memory, how long must it remain allocated, and when can it safely be released or reused?

## **2.1 Memory lifetime hierarchy**

Schematic allocation lifetimes. Actual ownership hierarchies are engine-specific and do not always nest exactly as illustrated.

A database page may remain cached for hours.

A compiled plan may remain available across thousands of executions.

A Hash Join workspace may survive only for one query execution.

A temporary expression value may survive only until the next record is processed.

## **2.2 Peak memory versus cumulative allocation**

Suppose a query processes one million records.

For each record, it allocates and releases 1 KiB of temporary expression memory.

Cumulative allocation:

\\[ 1,000,000\times1024 =1,024,000,000\text{ bytes} \\]

Approximately 977 MiB.

But if each allocation is released before the next record is processed, peak simultaneous memory may be close to 1 KiB, excluding allocator overhead and other retained state.

This is why cumulative memory allocation cannot be treated as peak working memory.

## **2.3 Blocking versus streaming operators**

Recall Lessons 03–06.

| Operator            | Typical memory characteristic                 |
| ------------------- | --------------------------------------------- |
| Index Seek          | Relatively small active state                 |
| Filter              | Usually streams records                       |
| Nested Loop         | Can operate with relatively little workspace  |
| Hash Join           | Retains a build-side hash structure           |
| Sort                | Retains records or sorted runs                |
| Hash Aggregate      | Retains per-group state                       |
| Stream Aggregate    | Retains current-group state                   |
| Materialize / Spool | Retains intermediate records                  |
| Window processing   | May retain partitions or additional workspace |

The exact memory footprint depends on implementation, input cardinality, row width and execution strategy.

## **2.4 Memory and query lifetime**

Consider:

```
Scan A
   |
Hash Aggregate
   |
Sort
   |
Return result
```

The peak memory of this query is not automatically the sum of every operator's maximum possible allocation.

Some allocations may overlap.

Others may be released before a downstream operator reaches peak usage.

The optimizer and execution engine must account for the applicable operator lifetimes and concurrency.

This is particularly important for SQL Server memory-grant calculations and PostgreSQL per-operation workspace sizing.

# **3. SQL Server memory architecture and memory clerks**

SQL Server uses its internal SQLOS infrastructure to coordinate many aspects of memory management, scheduling and resource ownership.

Understanding SQL Server memory requires going beyond the buffer pool.

## **3.1 Conceptual allocation architecture**

Simplified ownership and allocation model. Memory nodes are associated with applicable NUMA topology, while clerks account for memory consumed by engine components.

## **3.2 What is a memory clerk?**

A memory clerk is an internal accounting and allocation mechanism associated with a SQL Server component.

Memory clerks help explain where SQL Server memory has been allocated.

They are not necessarily independent fixed-size memory pools.

Examples include:

| Clerk or cache type           | General responsibility              |
| ----------------------------- | ----------------------------------- |
| MEMORYCLERK_SQLBUFFERPOOL     | Buffer pool allocations             |
| MEMORYCLERK_SQLQUERYEXEC      | Query execution allocations         |
| MEMORYCLERK_SQLQERESERVATIONS | Query execution memory reservations |
| MEMORYCLERK_SQLOPTIMIZER      | Optimizer allocations               |
| MEMORYCLERK_LOCK_MANAGER      | Lock management                     |
| CACHESTORE_SQLCP              | Ad hoc and prepared plan cache      |
| CACHESTORE_OBJCP              | Object-related plan cache           |
| USERSTORE_SCHEMAMGR           | Applicable schema-management cache  |

Exact memory ownership depends on the SQL Server version and component.

Microsoft exposes memory-clerk accounting through `sys.dm_os_memory_clerks`.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **3.3 Inspect memory clerks**

```
SELECT TOP (30)
    type,

    SUM(pages_kb) / 1024.0
        AS allocated_pages_mb,

    SUM(virtual_memory_reserved_kb) / 1024.0
        AS virtual_reserved_mb,

    SUM(virtual_memory_committed_kb) / 1024.0
        AS virtual_committed_mb,

    SUM(awe_allocated_kb) / 1024.0
        AS awe_allocated_mb

FROM sys.dm_os_memory_clerks

GROUP BY type

ORDER BY allocated_pages_mb DESC;
```

Important:

Do not blindly add every displayed column to obtain a total physical memory figure. These fields describe different allocation mechanisms and accounting categories.

Illustrative page-allocation report:

### **Example SQL Server memory-clerk snapshot**

SQLBUFFERPOOL

**64.0 GiB**

SQLQERESERVATIONS

**8.0 GiB**

SQLCP

**4.0 GiB**

OBJCP

**2.0 GiB**

LOCK_MANAGER

**1.0 GiB**

SQLOPTIMIZER

**0.5 GiB**

Selected hypothetical accounting categories. This is not a complete process-memory reconciliation.

## **3.4 Memory nodes and NUMA**

On larger servers, physical memory may be distributed across NUMA nodes.

```
NUMA node 0
    CPUs 0–15
    Local memory

NUMA node 1
    CPUs 16–31
    Local memory
```

Accessing memory local to a processor can be less expensive than accessing remote memory through the system interconnect.

Inspect:

```
SELECT
    memory_node_id,

    SUM(pages_kb) / 1024.0
        AS allocated_pages_mb

FROM sys.dm_os_memory_clerks

GROUP BY memory_node_id

ORDER BY memory_node_id;
```

Also inspect:

```
SELECT *
FROM sys.dm_os_memory_nodes;
```

The relationship between hardware NUMA, soft-NUMA, schedulers and memory nodes requires careful interpretation.

Uneven memory accounting alone does not prove a NUMA bottleneck.

## **3.5 SQL Server max server memory**

Inspect:

```
SELECT
    name,
    value,
    value_in_use

FROM sys.configurations

WHERE name IN (
    'min server memory (MB)',
    'max server memory (MB)'
);
```

`max server memory` controls much of SQL Server's managed memory, including major caches and execution-related allocations.

It is not a strict limit on every byte consumed by the SQL Server process. Some allocations remain outside its scope.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



For example, consider a hypothetical dedicated server:

```
Physical memory:                 128 GiB
Managed SQL Server memory target: 100 GiB
Remaining physical capacity:       28 GiB
```

The remaining capacity must accommodate the operating system, allocations outside the managed limit, monitoring, backup software and other services.

The appropriate configuration depends on measured workload behavior.

Do not use a universal percentage as a substitute for capacity analysis.

## **3.6 Inspect operating system and process memory**

```
SELECT
    total_physical_memory_kb / 1024.0
        AS total_physical_mb,

    available_physical_memory_kb / 1024.0
        AS available_physical_mb,

    system_memory_state_desc

FROM sys.dm_os_sys_memory;
```

```
SELECT
    physical_memory_in_use_kb / 1024.0
        AS process_physical_mb,

    locked_page_allocations_kb / 1024.0
        AS locked_pages_mb,

    virtual_address_space_committed_kb / 1024.0
        AS committed_virtual_mb,

    process_physical_memory_low,
    process_virtual_memory_low

FROM sys.dm_os_process_memory;
```

These views answer different questions.

The first describes system-level memory availability.

The second describes SQL Server process-level memory information and applicable pressure indicators.

# **4. Buffer pool internals**

The buffer pool is one of the most important performance components in a row-oriented relational database.

Its main purpose is to reduce expensive storage access by retaining frequently needed database pages in memory.

## **4.1 Database pages**

A database does not ordinarily perform storage I/O independently for each logical row.

Rows and index entries are organized into pages or blocks.

| Database engine     | Common/default page size |
| ------------------- | ------------------------ |
| SQL Server rowstore | 8 KiB                    |
| PostgreSQL          | 8 KiB in standard builds |
| MySQL InnoDB        | 16 KiB by default        |

PostgreSQL block size is a build-time choice. InnoDB supports other page-size configurations with initialization-time restrictions.

We will use the standard/default sizes throughout the calculations.

## **4.2 Calculate records per page**

Suppose a simplified SQL Server table contains records with an effective physical width of 200 bytes.

Ignoring detailed slot-array, header and fragmentation effects:

\\[ 8192/200\approx40 \\]

Approximately 40 records could fit per page.

For ten million records:

\\[ 10,000,000/40=250,000\text{ pages} \\]

Approximate allocated page volume:

\\[ 250,000\times8192 =2,048,000,000\text{ bytes} \\]

Approximately 1.91 GiB.

The real size depends on page headers, fill factor, nullable and variable-length columns, row-versioning overhead, compression and fragmentation.

## **4.3 Buffer pool structure**

Conceptual buffer management: page identity lookup, cached frames, dirty state and storage I/O.

## **4.4 Buffer hit**

Suppose the execution engine needs page 1078.

If the page is already cached:

```
Request page 1078
        |
Find existing buffer frame
        |
Acquire applicable access protection
        |
Read required record
        |
Release applicable protection
```

The query performs a logical page access without needing to fetch that page from database storage again.

However, a cache hit is not free.

It can still consume CPU for buffer lookup, latching, visibility checks and record processing.

## **4.5 Buffer miss**

If the page is not cached:

```
Request page 1078
        |
Page not present
        |
Find or obtain a usable buffer frame
        |
Issue page read
        |
Populate the buffer
        |
Process the required record
```

The storage read introduces additional latency.

Concurrent sessions requesting the same page may also need to coordinate around the in-progress read.

## **4.6 SQL Server buffer descriptors**

Inspect cached data pages by database:

```
SELECT
    database_id,

    DB_NAME(database_id) AS database_name,

    COUNT_BIG(*) AS cached_pages,

    COUNT_BIG(*) * 8 / 1024.0
        AS cached_mb,

    SUM(CASE
        WHEN is_modified = 1
        THEN CAST(1 AS BIGINT)
        ELSE 0
    END) * 8 / 1024.0
        AS dirty_cached_mb

FROM sys.dm_os_buffer_descriptors

GROUP BY database_id

ORDER BY cached_pages DESC;
```

Example:

| Database  | Cached pages | Cached size |
| --------- | ------------ | ----------- |
| Ecommerce | 4,194,304    | 32 GiB      |
| Reporting | 1,048,576    | 8 GiB       |
| tempdb    | 262,144      | 2 GiB       |

These are cached-page measurements at the time of observation, not the total sizes of those databases.

Scanning this DMV can itself be expensive on servers with very large buffer pools. Use it deliberately rather than polling it at very high frequency.

## **4.7 Inspect cached page types**

```
SELECT
    page_type,

    COUNT_BIG(*) AS cached_pages,

    COUNT_BIG(*) * 8 / 1024.0
        AS cached_mb

FROM sys.dm_os_buffer_descriptors

WHERE database_id = DB_ID()

GROUP BY page_type

ORDER BY cached_pages DESC;
```

This can help investigate whether cached space is associated with data pages, index pages or other applicable page types.

# **5. Page lifecycle, dirty pages and eviction**

## **5.1 Clean and dirty pages**

A clean cached page has no pending modifications that require its current version to be written back to its database file.

A dirty page contains modifications that have not yet been flushed to that file.

## **5.2 Write-ahead logging**

A fundamental recovery principle is write-ahead logging, or WAL.

Before a modified data page is persisted, the recovery information required to reconstruct that modification must be made durable according to the engine's logging rules.

```
Transaction modifies row
          |
Generate transaction-log / WAL / redo record
          |
Modify cached data page
          |
Required log durability before page write
          |
Data page can be flushed
```

A transaction commit does not necessarily require every modified data page to be written immediately.

Under normal durable commit settings, transaction-log durability can allow data pages to be flushed later.

SQL Server, PostgreSQL and InnoDB all use logging and recovery mechanisms, but their detailed implementations and durability settings differ.

## **5.3 Pinning, latching and locking**

These concepts solve different problems.

| Mechanism                            | General purpose                                                |
| ------------------------------------ | -------------------------------------------------------------- |
| Pin or buffer reference              | Prevent inappropriate reuse or eviction while a page is needed |
| Latch or lightweight synchronization | Protect internal structures during access                      |
| Transaction lock                     | Enforce applicable concurrency and isolation semantics         |
| I/O coordination                     | Coordinate reading or writing pages                            |

An in-memory page can still be a performance bottleneck if many sessions contend for its internal access protection.

For example:

```
Physical reads: 0
Logical reads: 10 million
Elapsed time: 15 seconds
```

The workload could be CPU-bound or experiencing latch contention despite having no storage-read bottleneck.

## **5.4 Eviction**

A cached page eventually may need to be replaced.

Common considerations include:

- Recent access history.
- Access frequency.
- Current references and page usage.
- Dirty state.
- Available memory.
- Read-ahead or sequential-scan behavior.
- Engine-specific replacement policies.

A clean, unreferenced page can generally be reused more easily than a dirty page requiring a write.

Modern engines use different approximations of cache replacement rather than one universal textbook LRU algorithm.

## **5.5 Dirty page pressure**

Suppose an engine modifies data pages at a rate equivalent to:

```
Dirty-page generation: 500 MiB/s
Sustainable flush rate: 300 MiB/s
```

Ignoring repeated modifications of already-dirty pages:

\\[ 500-300=200\text{ MiB/s} \\]

After 30 seconds, the modeled backlog grows by:

\\[ 200\times30=6000\text{ MiB} \\]

Approximately 5.86 GiB.

The system cannot sustain this imbalance indefinitely.

Background flushing, foreground waits, workload throttling or other mechanisms must eventually constrain the workload.

This is why write-heavy workloads can become storage-limited even when the initial writes appear to occur in memory.

# **6. SQL Server Lazy Writer and Checkpoint**

## **6.1 Different objectives**

| Mechanism        | Primary objective                                                       |
| ---------------- | ----------------------------------------------------------------------- |
| Lazy Writer      | Maintain available buffer resources and reclaim applicable cached pages |
| Checkpoint       | Flush applicable dirty pages and support recovery objectives            |
| Resource Monitor | Detect applicable memory-pressure conditions and coordinate responses   |
| Log Writer       | Manage applicable transaction-log buffer flushing                       |

These mechanisms cooperate, but they are not identical.

## **6.2 Lazy Writer**

Conceptually:

```
Available buffer resources decrease
              |
Inspect eligible cached pages
              |
Identify reclaimable buffers
              |
Flush dirty pages when required
              |
Make buffer resources available
```

High Lazy Writer activity can indicate pressure to reclaim memory.

It does not independently prove that the server requires more RAM.

The workload might be generating large scans, excessive data access or transient changes in its working set.

## **6.3 Checkpoint**

A checkpoint helps constrain recovery work by establishing progress in persisting database state.

SQL Server supports different checkpoint behaviors, including applicable automatic, indirect, manual and internal checkpoints.

Checkpoint processing can write dirty pages while allowing them to remain cached.

**Flushing a dirty page is not the same as evicting it from the buffer pool.**

## **6.4 Flush versus eviction diagram**

**Checkpoint-style flushing**

Cached page can remain available.

**Buffer reclamation**

Frame becomes available for reuse.

## **6.5 Monitor buffer-manager activity**

```
SELECT
    object_name,
    counter_name,
    instance_name,
    cntr_value,
    cntr_type

FROM sys.dm_os_performance_counters

WHERE object_name LIKE '%Buffer Manager%'

  AND counter_name IN (
    'Page life expectancy',
    'Page reads/sec',
    'Page writes/sec',
    'Lazy writes/sec',
    'Checkpoint pages/sec',
    'Free list stalls/sec'
  );
```

For rate counters represented by cumulative values, calculate sample differences divided by elapsed sampling time.

Page Life Expectancy (PLE), on the other hand, is a point-in-time indicator expressed in seconds.

## **6.6 Page Life Expectancy**

PLE is useful for investigating cache turnover.

However, the old practice of treating 300 seconds as a universal acceptable threshold is inadequate for modern large-memory systems.

Consider:

| Scenario | PLE behavior                       | Other evidence                                   |
| -------- | ---------------------------------- | ------------------------------------------------ |
| Server A | Stable at 600 s                    | Low physical reads, healthy latency              |
| Server B | Falls from 20,000 s to 300 s       | Large physical-read and free-list-stall increase |
| Server C | Temporarily low during maintenance | Returns to normal after workload finishes        |

The trend and associated workload behavior matter more than an isolated fixed threshold.

On NUMA systems, inspect applicable per-buffer-node counters as well.

# **7. PostgreSQL shared_buffers and operating system cache**

PostgreSQL has a substantially different process and memory architecture from SQL Server.

Ordinary client connections are served by backend processes. These processes have private allocations but also access shared memory structures.

## **7.1 PostgreSQL memory architecture**

Typical PostgreSQL buffered-I/O architecture. Backend-private memory and shared memory have different ownership and concurrency implications.

## **7.2 shared_buffers**

Inspect:

```
SHOW shared_buffers;
```

Or:

```
SELECT
    name,
    setting,
    unit,
    context,
    pending_restart
FROM pg_settings
WHERE name = 'shared_buffers';
```

Suppose:

```
shared_buffers = 32 GiB
Standard block size = 8 KiB
```

Number of data buffer frames:

\\[ 32\times1024^3/8192 =4,194,304 \\]

Approximately 4.19 million buffer frames, excluding associated metadata and other shared-memory requirements.

## **7.3 PostgreSQL uses two relevant caching layers**

A page missing from `shared_buffers` may still be present in the operating system filesystem cache.

Therefore, the request can have three outcomes:

**Shared-buffer hit**

PostgreSQL finds the required block in its own shared buffers.

**Shared-buffer miss, OS cache hit**

PostgreSQL reads the block through the filesystem, but storage-device access may be unnecessary.

**Shared-buffer miss, OS cache miss**

The request may require actual storage-device I/O.

This is an important cross-engine distinction.

A PostgreSQL execution plan displaying:

```
Buffers: shared read=100000
```

does not prove that all 100,000 blocks were physically retrieved from an SSD or HDD.

It reports reads into the applicable PostgreSQL buffer layer.

The operating system may satisfy some or all of those reads from its own cache.

## **7.4 effective_cache_size**

```
SHOW effective_cache_size;
```

This setting does not allocate memory.

It influences planner assumptions about the amount of caching available for relevant data access.

| Setting              | Actual allocation?                      | Main purpose                                 |
| -------------------- | --------------------------------------- | -------------------------------------------- |
| shared_buffers       | Yes, shared-buffer allocation           | Cache database blocks                        |
| effective_cache_size | No                                      | Planner estimate of available caching        |
| work_mem             | On-demand applicable workspace          | Sort/hash and related operations             |
| maintenance_work_mem | On-demand applicable maintenance memory | VACUUM, index creation and other maintenance |

Increasing `effective_cache_size` can influence access-path costing.

It does not increase the amount of physical RAM available.

## **7.5 Configuring shared_buffers**

PostgreSQL documentation suggests approximately 25% of system memory as a reasonable starting point for a dedicated server with sufficient RAM, while emphasizing the importance of the operating system cache.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



For a hypothetical 128 GiB server:

```
32 GiB shared_buffers
Remaining capacity for:
    Operating system cache
    Backend processes
    Sort and Hash operations
    Maintenance operations
    Other shared memory
    Services and safety headroom
```

This is an initial sizing example, not a final production recommendation.

Measure the working set, physical storage behavior, memory-intensive query concurrency and operating system memory pressure.

## **7.6 Clock-sweep buffer replacement**

PostgreSQL uses a clock-sweep-style mechanism to identify reusable shared buffers.

A simplified representation is:

Teaching representation of usage-count-based replacement. Buffer references, access strategies and synchronization add important implementation details.

Large sequential scans and maintenance operations can use specialized buffer access strategies to limit the degree to which they disturb the ordinary cached working set.

## **7.7 PostgreSQL background writer and checkpointer**

| Component          | General responsibility                                     |
| ------------------ | ---------------------------------------------------------- |
| Background writer  | Helps prepare reusable clean buffers                       |
| Checkpointer       | Performs checkpoint-related write and synchronization work |
| WAL writer         | Handles applicable WAL buffer writing                      |
| Backend            | May perform necessary reads and writes itself              |
| Autovacuum workers | Vacuum/analyze relations and associated maintenance work   |

Inspect PostgreSQL 18:

```
SELECT *
FROM pg_stat_bgwriter;
```

```
SELECT *
FROM pg_stat_checkpointer;
```

```
SELECT *
FROM pg_stat_io;
```

The available statistics and column names vary across PostgreSQL versions.

Interpret these as cumulative or snapshot statistics according to the particular view.

For meaningful rate measurements, calculate changes across a controlled observation interval.

## **7.8 Inspect PostgreSQL cached blocks**

The `pg_buffercache` extension can expose information about shared-buffer contents.

In an authorized laboratory:

```
CREATE EXTENSION IF NOT EXISTS pg_buffercache;
```

```
SELECT
    COUNT(*) AS used_buffers,

    COUNT(*) FILTER (
        WHERE isdirty
    ) AS dirty_buffers,

    COUNT(*) FILTER (
        WHERE pinning_backends > 0
    ) AS pinned_buffers

FROM pg_buffercache

WHERE relfilenode IS NOT NULL;
```

Inspect the usage-count distribution:

```
SELECT
    usagecount,
    COUNT(*) AS buffers
FROM pg_buffercache
WHERE relfilenode IS NOT NULL
GROUP BY usagecount
ORDER BY usagecount;
```

This helps investigate how the cache is populated.

It is not a complete measure of operating system filesystem-cache contents.

# **8. PostgreSQL memory contexts — deep dive**

PostgreSQL memory contexts are especially important for understanding memory allocation from a database engine development perspective.

## **8.1 The problem with independent allocations**

Suppose an executor allocates memory for:

```
Query state
Tuple descriptors
Expression evaluation
Hash entries
Sort records
Intermediate values
```

If every allocation required an independent explicit release, error handling and complex execution paths would become difficult to manage.

Memory contexts allow allocations to be associated with logical lifetimes.

## **8.2 Internal memory-context hierarchy**

Conceptual context tree. Names and parent-child relationships in a real backend depend on its execution state and PostgreSQL implementation.

## **8.3 palloc and memory contexts**

From a simplified C-level perspective:

```
/* Conceptual PostgreSQL-style allocation lifecycle */

MemoryContext old_context;

old_context = MemoryContextSwitchTo(query_context);

void *state = palloc(1024);

/* Use query-owned state. */

MemoryContextSwitchTo(old_context);

/* Later, reclaim applicable query allocations. */

MemoryContextReset(query_context);
```

This is an explanatory fragment, not a standalone PostgreSQL extension.

The important principle is that `palloc()` associates an allocation with the current memory context.

The context can then manage allocations according to its lifetime.

## **8.4 Memory-context implementation types**

Modern PostgreSQL source contains multiple memory-context allocation strategies.

| Type       | General design                                                         |
| ---------- | ---------------------------------------------------------------------- |
| AllocSet   | General-purpose allocation using blocks and reusable chunks            |
| Generation | Allocation patterns involving groups of objects with related lifetimes |
| Slab       | Efficient management of fixed-size allocations                         |
| Bump       | Low-overhead sequential allocation for suitable lifetime patterns      |

These are allocator implementations, not configurable query-wide memory budgets.

PostgreSQL 18 exposes the context type in applicable memory-context diagnostics.

## **8.5 Allocated versus used bytes**

Inspect:

```
SELECT
    name,
    ident,
    level,
    type,

    total_bytes,
    free_bytes,
    used_bytes,

    total_nblocks,
    free_chunks

FROM pg_backend_memory_contexts

ORDER BY total_bytes DESC

LIMIT 30;
```

Illustrative output:

| Context                   | Total allocated | Free  | Used   |
| ------------------------- | --------------- | ----- | ------ |
| ExecutorState             | 16 MiB          | 3 MiB | 13 MiB |
| CacheMemoryContext        | 8 MiB           | 1 MiB | 7 MiB  |
| TupleSort-related context | 64 MiB          | 4 MiB | 60 MiB |

The view describes memory contexts for the current backend.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



Free space within a context can remain available to its allocator even after individual objects are no longer needed.

Therefore:

```
Used bytes decrease
```

does not always immediately imply:

```
Backend resident memory decreases by the same amount
```

## **8.6 Inspect another backend's contexts**

In an authorized monitoring session:

```
SELECT
    pid,
    application_name,
    state,
    wait_event_type,
    wait_event,
    query

FROM pg_stat_activity

WHERE pid <> pg_backend_pid();
```

For an appropriate target backend:

```
SELECT pg_log_backend_memory_contexts(12345);
```

Replace `12345` with the actual backend PID.

This requests memory-context information to be written to the server log. It does not return the complete context tree directly as the SQL result.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



Avoid excessive use because detailed logging itself introduces overhead and may expose diagnostic information.

## **8.7 PostgreSQL EXPLAIN MEMORY**

PostgreSQL 18 supports:

```
EXPLAIN (MEMORY, VERBOSE)
SELECT
    u.country_code,
    SUM(o.total_amount)
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
GROUP BY u.country_code;
```

The `MEMORY` option reports applicable memory consumption during query planning.

It is not a universal measure of the executor's complete peak memory usage.

To investigate execution memory, examine individual Sort and Hash operators, relevant runtime instrumentation and backend memory measurements.

## **8.8 Memory contexts versus SQL Server memory clerks**

| SQL Server                                             | PostgreSQL                                                        |
| ------------------------------------------------------ | ----------------------------------------------------------------- |
| Memory clerks account for engine-component allocations | Memory contexts associate allocations with ownership and lifetime |
| Server-wide clerk diagnostics                          | Backend-local context diagnostics                                 |
| Shared compiled-plan infrastructure                    | Generally backend-local prepared-plan state                       |
| Query-level workspace admission                        | Per-operation workspace settings                                  |

The concepts are related but not equivalent.

A PostgreSQL memory context is not simply a SQL Server memory clerk with a different name.

# **9. InnoDB buffer pool internals**

MySQL InnoDB uses a large buffer pool to retain frequently accessed database pages.

## **9.1 InnoDB memory architecture**

SQL-layer query workspaces and the InnoDB page cache have different allocation behavior.

## **9.2 Inspect buffer-pool configuration**

```
SHOW VARIABLES LIKE 'innodb_buffer_pool_size';

SHOW VARIABLES LIKE 'innodb_page_size';

SHOW VARIABLES LIKE 'innodb_buffer_pool_instances';

SHOW VARIABLES LIKE 'innodb_buffer_pool_chunk_size';
```

Suppose:

```
Buffer pool size: 64 GiB
InnoDB page size: 16 KiB
```

Modeled number of page frames:

\\[ 64\times1024^3/16384 =4,194,304 \\]

Approximately 4.19 million frames.

Actual usable page counts and allocated memory include implementation overhead and applicable page representations.

## **9.3 Why ordinary LRU is insufficient**

A textbook least-recently-used cache might insert every newly accessed page at the most-recently-used position.

A large one-time sequential scan could then displace frequently accessed pages.

This is known as cache pollution or scan pollution.

Consider:

```
Frequently accessed OLTP working set: 20 GiB
Buffer pool:                          32 GiB
One-time analytical scan:             80 GiB
```

Without appropriate replacement behavior, the analytical scan could evict much of the frequently used OLTP working set.

The analytical query finishes, but subsequent transactional requests become slower because their pages must be loaded again.

## **9.4 InnoDB midpoint insertion**

InnoDB divides its LRU list into young/new and old portions.

Newly read pages generally enter near the boundary between these regions rather than automatically entering the very front of the young region.

### **InnoDB LRU list — conceptual midpoint insertion**

Most recently used

Eviction end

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

11

12

13

14

15

16

**Young / new region**

Frequently used pages

**Old region**

Replacement candidates

Default old-region proportion is approximately 37%, subject to configuration. Repeated applicable access can promote pages toward the young region.

This design improves resistance to one-time scans.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com+1



## **9.5 Inspect scan-resistance settings**

```
SHOW VARIABLES LIKE 'innodb_old_blocks_pct';

SHOW VARIABLES LIKE 'innodb_old_blocks_time';
```

These settings influence the old region and applicable promotion timing.

Do not alter them based solely on a single buffer-pool hit-rate measurement.

Evaluate actual transactional latency before, during and after large scans.

## **9.6 InnoDB page flushing**

InnoDB maintains mechanisms for identifying dirty pages and performing background flushing.

Conceptually:

```
Cached pages
    |
Transaction modifies page
    |
Dirty page tracking
    |
Page cleaner / applicable flushing
    |
Persistent tablespace
```

Dirty-page pressure, checkpoint progress and redo-log capacity interact.

Inspect:

```
SHOW ENGINE INNODB STATUS;
```

Relevant sections can include:

```
BUFFER POOL AND MEMORY
LOG
FILE I/O
```

Also inspect:

```
SHOW GLOBAL STATUS LIKE 'Innodb_buffer_pool%';
```

## **9.7 Important buffer-pool metrics**

| Metric                           | General meaning                          |
| -------------------------------- | ---------------------------------------- |
| Innodb_buffer_pool_pages_total   | Total buffer-pool pages                  |
| Innodb_buffer_pool_pages_data    | Pages containing data                    |
| Innodb_buffer_pool_pages_dirty   | Dirty pages                              |
| Innodb_buffer_pool_pages_free    | Available free pages                     |
| Innodb_buffer_pool_read_requests | Logical read requests                    |
| Innodb_buffer_pool_reads         | Reads not satisfied by the buffer pool   |
| Innodb_buffer_pool_wait_free     | Applicable waits for usable buffer pages |

Use changes in cumulative counters over a representative workload interval.

A large cumulative counter since server startup may say little about the current incident.

## **9.8 Inspect buffer-pool statistics by instance**

```
SELECT
    POOL_ID,
    POOL_SIZE,
    FREE_BUFFERS,
    DATABASE_PAGES,
    OLD_DATABASE_PAGES,
    MODIFIED_DATABASE_PAGES,
    PENDING_READS

FROM information_schema.INNODB_BUFFER_POOL_STATS;
```

This provides a useful summary without requiring a complete inventory of every cached page.

## **9.9 Buffer-pool warmup**

After a restart, the engine may need to reload frequently used pages.

InnoDB supports saving information about cached pages and loading corresponding pages during startup or through applicable administrative controls.

Inspect:

```
SHOW VARIABLES LIKE 'innodb_buffer_pool_dump%';

SHOW VARIABLES LIKE 'innodb_buffer_pool_load%';
```

The saved information helps identify pages to reload. It does not mean the entire previous RAM image is persisted as a complete memory snapshot.

# **10. Logical reads, physical reads and read-ahead**

This section is essential for correctly interpreting execution plans and query-profiler output.

## **10.1 Three kinds of page-access activity**

| Access type   | Meaning                                                 |
| ------------- | ------------------------------------------------------- |
| Logical read  | An applicable request to access a database page         |
| Physical read | A page retrieved through the engine's storage-read path |
| Read-ahead    | Prefetching pages in anticipation of future consumption |

The exact counter definitions vary across database engines.

A logical read is not necessarily a unique page.

The same page can be accessed repeatedly and contribute multiple logical reads.

## **10.2 SQL Server STATISTICS IO**

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT
    SUM(total_amount)
FROM dbo.orders
WHERE user_id = 1001;

SET STATISTICS TIME OFF;
SET STATISTICS IO OFF;
```

Illustrative output:

```
Table 'orders'.

Scan count 1,
logical reads 120000,
physical reads 1000,
read-ahead reads 8000.
```

The query performed 120,000 logical page accesses.

At 8 KiB per page:

\\[ 120,000\times8192 =983,040,000\text{ bytes} \\]

Equivalent logical access volume:

\\[ 937.5\text{ MiB} \\]

This does not mean that 937.5 MiB of distinct data was retrieved from storage.

It describes the page-access count converted into an equivalent byte volume.

## **10.3 Read-ahead internals**

Suppose an index traversal indicates that the next relevant pages are likely to be needed.

Instead of waiting until each page is requested, the engine can issue applicable reads in advance.

### **Demand reads versus read-ahead**

Read-ahead can improve throughput and reduce the time the execution pipeline spends waiting for individual reads.

Its usefulness depends on the access pattern, storage behavior and whether prefetched pages are actually consumed.

## **10.4 PostgreSQL BUFFERS**

```
EXPLAIN (
    ANALYZE,
    BUFFERS,
    SETTINGS
)
SELECT SUM(total_amount)
FROM orders
WHERE user_id = 1001;
```

Illustrative output:

```
Aggregate
  Buffers: shared hit=90000 read=10000

  -> Index Scan on orders
       Buffers: shared hit=90000 read=10000
```

The shared-buffer hit fraction for the displayed access counts is:

\\[ \frac{90000}{90000+10000}=90\\% \\]

Equivalent volume of blocks read into PostgreSQL's buffer layer:

\\[ 10000\times8192=78.125\text{ MiB} \\]

Do not add the Aggregate and Index Scan buffer counters together in this example.

Parent-node counters include applicable child-node activity. Adding them would double-count the underlying accesses.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **10.5 PostgreSQL I/O timing**

Inspect:

```
SHOW track_io_timing;
```

When appropriately enabled, execution plans can expose I/O timing information:

```
Buffers: shared hit=90000 read=10000
I/O Timings: shared read=850.000
```

This helps distinguish buffer-cache misses from the observed time spent on relevant I/O operations.

I/O timing instrumentation can introduce overhead, depending on the platform.

Also remember that accumulated I/O durations, particularly in parallel processing, do not always equal wall-clock execution time.

## **10.6 MySQL buffer-pool hit rate**

Collect two samples of:

```
SHOW GLOBAL STATUS LIKE 'Innodb_buffer_pool_read%';
```

Suppose the counter differences over one minute are:

```
Innodb_buffer_pool_read_requests: 20,000,000
Innodb_buffer_pool_reads:            100,000
```

Modeled buffer-pool hit fraction:

\\[ 1-\frac{100000}{20000000}=99.5\\% \\]

Average buffer-pool read misses per second:

\\[ 100000/60=1666.67 \\]

A hit rate of 99.5% sounds excellent.

But approximately 1,667 buffer-pool misses per second can still be a significant workload.

Additional read-ahead and other I/O activity can also affect storage metrics.

## **10.7 Cross-engine interpretation**

| Evidence              | SQL Server                               | PostgreSQL                       | MySQL                                                     |
| --------------------- | ---------------------------------------- | -------------------------------- | --------------------------------------------------------- |
| Cached page access    | Logical reads                            | shared hit                       | Buffer-pool read requests, interpreted with miss counters |
| Demand read miss      | Physical reads                           | shared read                      | Buffer-pool reads                                         |
| Prefetch              | Read-ahead reads                         | Relevant prefetch/I/O statistics | InnoDB read-ahead metrics                                 |
| Temporary access      | Worktables/workfiles, tempdb diagnostics | temp read/written                | Sort files and temporary-table instrumentation            |
| Actual device latency | File/OS I/O metrics                      | I/O timings and OS metrics       | Performance Schema file I/O and OS metrics                |

The counters are not perfectly interchangeable.

A fair cross-engine comparison should evaluate equivalent business work, measured latency, CPU usage and storage activity rather than compare unrelated counter definitions.

# **11. Working sets and cache efficiency**

## **11.1 What is a working set?**

The working set is the subset of data and index pages frequently needed by a workload over a relevant time interval.

A database can be 10 TiB in size while its frequently accessed OLTP working set is only 100 GiB.

It does not necessarily need 10 TiB of RAM to provide good transactional performance.

## **11.2 Different workloads have different working sets**

| Workload             | Typical access characteristics                                        |
| -------------------- | --------------------------------------------------------------------- |
| Payment processing   | Frequently accessed accounts, payment indexes and recent transactions |
| Financial ledger     | Recent posting ranges and account-specific access                     |
| Historical reporting | Broad date ranges and large sequential scans                          |
| Fraud detection      | Recent transactions and selected historical patterns                  |
| Reconciliation       | Periodic access to large settlement populations                       |
| Multi-tenant SaaS    | Multiple tenant-specific working sets with uneven frequency           |

The effective working set can change throughout the day.

An overnight reporting process may have a very different memory footprint from a daytime transactional workload.

## **11.3 Cache capacity and page density**

Suppose a frequently accessed relation contains ten million records.

Compare two modeled physical representations:

| Representation | Effective bytes per record | Approximate payload |
| -------------- | -------------------------- | ------------------- |
| Wide           | 240 bytes                  | 2.4 GB              |
| Narrow         | 48 bytes                   | 480 MB              |

Reduction:

\\[ 240/48=5\times \\]

A narrower covering index may allow a larger proportion of the relevant working set to remain cached.

The benefit can come from both fewer page accesses and improved cache residency.

## **11.4 Interactive cache-miss model**

### **Buffer-cache workload calculator**

Logical page requests

**1,000,000**

Cache hit rate

**99.0%**

Page size

8 KiB16 KiB

Average modeled miss latency

**0.5 ms**

Cache misses

# **10,000**

Modeled miss volume

# **78.13 MiB**

Accumulated modeled miss-service time

# **5.00 seconds**

Simplified one-request/one-page model. Storage caching, prefetch, request coalescing and concurrent I/O can substantially change actual wall-clock latency.

Notice the effect of changing the hit rate from 99% to 99.9%.

For one million logical requests:

```
99.0% hit rate: 10,000 misses
99.9% hit rate:  1,000 misses
```

Only a 0.9-percentage-point increase in hit rate produces a tenfold reduction in modeled misses.

## **11.5 Why a high hit rate is insufficient**

Consider two hypothetical queries:

| Metric           | Query A | Query B |
| ---------------- | ------- | ------- |
| Logical requests | 1,000   | 100M    |
| Cache hit rate   | 90%     | 99.9%   |
| Cache misses     | 100     | 100,000 |

Query B has a much higher hit rate but a thousand times as many misses.

It also performs dramatically more CPU-intensive cached-page access.

Optimize absolute resource consumption, not just percentages.

# **12. SQL Server query memory grants — deep dive**

In Lesson 10, we studied Memory Grant Feedback.

Now we will investigate the underlying memory-grant architecture.

## **12.1 Why query execution needs grants**

Some physical operators must retain intermediate data.

Examples:

```
Sort:
    Retain sortable records or keys.

Hash Join:
    Retain a hash table for matching.

Hash Aggregate:
    Retain group keys and aggregate state.

Other operators:
    Retain applicable execution structures.
```

If every executing query could allocate an unlimited amount of workspace independently, a relatively small number of expensive analytical requests could exhaust server memory.

SQL Server coordinates applicable workspace through memory requests and grants.

## **12.2 Memory grant lifecycle**

## **12.3 Required, desired, requested and granted memory**

| Field                | General meaning                                         |
| -------------------- | ------------------------------------------------------- |
| SerialRequiredMemory | Applicable minimum workspace for the serial strategy    |
| SerialDesiredMemory  | Estimated desirable workspace for the serial strategy   |
| RequiredMemory       | Applicable minimum requirement for the chosen strategy  |
| DesiredMemory        | Estimated desirable workspace for the chosen strategy   |
| RequestedMemory      | Workspace requested after applicable sizing constraints |
| GrantedMemory        | Workspace reservation actually granted                  |
| MaxUsedMemory        | Maximum recorded workspace usage                        |

These values can differ substantially.

Consider:

```
Required memory:  8 MiB
Desired memory: 512 MiB
Requested:      384 MiB
Granted:        256 MiB
Maximum used:   250 MiB
```

The query received enough memory to execute.

It did not necessarily receive enough to process all intermediate data entirely in memory.

Whether it spills depends on its actual operators and requirements.

## **12.4 Grant calculation inputs**

A simplified memory-sizing model might include:

\\[ M\_{\text{payload}} = N\_{\text{estimated}}\times W\_{\text{retained}} \\]

Where:

- \\(N\_{\text{estimated}}\\) is the estimated number of retained records.
- \\(W\_{\text{retained}}\\) is their effective retained width.

Real memory-grant calculations also consider operator structures, per-group state, hash buckets, parallelism, memory fractions, minimum requirements and additional overhead.

## **12.5 Worked Sort memory example**

Suppose a Sort expects:

```
Estimated records: 1,000,000
Effective retained width: 80 bytes
Modeled overhead per record: 24 bytes
```

Modeled memory requirement:

\\[ 1M(80+24)=104,000,000\text{ bytes} \\]

Approximately 99.18 MiB.

If the actual input is ten million records:

\\[ 10M(80+24)=1,040,000,000\text{ bytes} \\]

Approximately 991.82 MiB.

The modeled workspace demand is ten times greater than initially expected.

A spill becomes likely if available workspace is close to the smaller estimate.

## **12.6 Worked Hash Aggregate memory example**

For Hash Aggregate, the number of distinct groups can be more important than the total number of input records.

Suppose:

```
Input rows: 50 million
Estimated groups: 10,000
Actual groups: 4 million
Effective state per group: 96 bytes
```

Estimated state payload:

\\[ 10000\times96=960,000\text{ bytes} \\]

Actual state payload:

\\[ 4M\times96=384,000,000\text{ bytes} \\]

The group-count estimate is wrong by 400 times.

Even if the input cardinality is estimated correctly, group cardinality can produce a major workspace-sizing error.

This directly connects back to Lesson 08's NDV and multivariate statistics.

## **12.7 Memory grants are query-level, not simply one grant per operator**

Consider this plan:

```
Sort
  |
Hash Aggregate
  |
Hash Join
 /      \
R        S
```

These operators may have different workspace requirements and lifetimes.

SQL Server can coordinate their memory consumption within a query-level grant.

Applicable Showplan information includes `MemoryFractions`, which describes relative memory considerations for operator phases.

Do not assume:

```
Query grant = Sort estimate + Hash Aggregate estimate
              + Hash Join estimate
```

The actual grant calculation accounts for applicable overlap and reuse considerations.

## **12.8 Inspect active memory grants**

```
SELECT
    mg.session_id,
    mg.request_id,
    mg.dop,

    mg.request_time,
    mg.grant_time,
    mg.wait_time_ms,

    mg.required_memory_kb / 1024.0
        AS required_mib,

    mg.requested_memory_kb / 1024.0
        AS requested_mib,

    mg.granted_memory_kb / 1024.0
        AS granted_mib,

    mg.used_memory_kb / 1024.0
        AS used_mib,

    mg.max_used_memory_kb / 1024.0
        AS max_used_mib,

    mg.pool_id,
    mg.resource_semaphore_id,

    st.text

FROM sys.dm_exec_query_memory_grants mg

OUTER APPLY
    sys.dm_exec_sql_text(mg.sql_handle) st

ORDER BY mg.requested_memory_kb DESC;
```

Pay special attention to requests with:

```
grant_time IS NULL
```

These are relevant candidates for memory-admission investigation.

Microsoft's memory-grant troubleshooting guidance describes the relationship between workspace reservation, query concurrency and memory waits.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **12.9 Diagnose overgrant and undergrant**

| Observation                                     | Possible interpretation                         |
| ----------------------------------------------- | ----------------------------------------------- |
| Grant 2 GiB, maximum used 32 MiB                | Substantial overgrant                           |
| Grant 64 MiB, maximum used 64 MiB, large spills | Possible undergrant                             |
| Grant 512 MiB, maximum used 500 MiB, no spill   | Reasonable utilization                          |
| Grant wait 20 seconds, execution 500 ms         | Memory admission dominates latency              |
| No grant wait, heavy tempdb writes              | Workspace spill or unrelated temporary activity |
| Large grant and poor cardinality estimates      | Investigate estimation and retained width       |

An operator can spill even when some overall query-grant capacity appears unused because memory distribution, execution phases and operator-specific requirements also matter.

# **13. Resource semaphores and query admission**

## **13.1 The concurrency problem**

Suppose SQL Server has a simplified available execution-workspace budget of 8 GiB.

Five queries each request 2 GiB.

Total requested memory:

\\[ 5\times2=10\text{ GiB} \\]

The engine cannot satisfy all five full requests simultaneously under this fixed-budget model.

Some requests must wait, receive a permitted alternative grant or encounter another applicable outcome.

## **13.2 Internal admission-control diagram**

### **Workspace admission example**

Fixed-budget teaching model. Actual SQL Server admission also considers required versus requested memory, resource pools, queue behavior and applicable memory limits.

## **13.3 RESOURCE_SEMAPHORE waits**

This wait type is particularly important.

It generally indicates that a query is waiting to acquire applicable execution-workspace memory.

It is different from:

| Wait                             | General investigation                  |
| -------------------------------- | -------------------------------------- |
| RESOURCE_SEMAPHORE               | Query execution memory admission       |
| RESOURCE_SEMAPHORE_QUERY_COMPILE | Optimizer compilation memory admission |
| PAGEIOLATCH\_\*                  | Page I/O completion                    |
| PAGELATCH\_\*                    | In-memory page synchronization         |
| WRITELOG                         | Transaction-log flush completion       |
| THREADPOOL                       | Worker-thread availability             |
| LCK_M\_\*                        | Transaction lock waits                 |

These waits may coexist, but they represent different bottlenecks.

## **13.4 Inspect resource semaphores**

```
SELECT
    pool_id,
    resource_semaphore_id,

    target_memory_kb / 1024.0
        AS target_mib,

    available_memory_kb / 1024.0
        AS available_mib,

    granted_memory_kb / 1024.0
        AS granted_mib,

    used_memory_kb / 1024.0
        AS used_mib,

    grantee_count,
    waiter_count,

    timeout_error_count,
    forced_grant_count

FROM sys.dm_exec_query_resource_semaphores;
```

The DMV exposes applicable regular and small-query semaphore information, including resource-pool context.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Illustrative result:

| Semaphore   | Target  | Available | Granted  | Waiting |
| ----------- | ------- | --------- | -------- | ------- |
| Regular     | 8 GiB   | 32 MiB    | 7.97 GiB | 12      |
| Small-query | 512 MiB | 200 MiB   | 312 MiB  | 0       |

This suggests substantial pressure in the regular-query workspace admission path.

## **13.5 Find the queries consuming grants**

```
SELECT
    mg.session_id,
    mg.request_id,
    mg.granted_memory_kb,
    mg.max_used_memory_kb,

    r.cpu_time,
    r.total_elapsed_time,
    r.wait_type,
    r.blocking_session_id,

    st.text

FROM sys.dm_exec_query_memory_grants mg

LEFT JOIN sys.dm_exec_requests r
    ON r.session_id = mg.session_id
   AND r.request_id = mg.request_id

OUTER APPLY
    sys.dm_exec_sql_text(mg.sql_handle) st

ORDER BY mg.granted_memory_kb DESC;
```

A query holding a substantial grant might itself be blocked by another transaction or waiting for a slow consumer.

Consequently, resource admission problems can have secondary causes unrelated to the initial memory sizing.

## **13.6 Memory Grants Pending**

```
SELECT
    counter_name,
    cntr_value,
    instance_name

FROM sys.dm_os_performance_counters

WHERE counter_name IN (
    'Memory Grants Pending',
    'Memory Grants Outstanding',
    'Granted Workspace Memory (KB)',
    'Maximum Workspace Memory (KB)'
);
```

A sustained nonzero `Memory Grants Pending` counter combined with relevant waits and slow requests is a strong signal to investigate query admission.

A brief transient increase during an expected analytical burst may not justify a configuration change.

## **13.7 Why large grants can harm unrelated queries**

Imagine a reporting query reserves 4 GiB but uses only 100 MiB.

That unused reservation can prevent several otherwise inexpensive workspace-consuming queries from being admitted.

This is a workload-level problem.

Optimizing the large report's grant may improve the latency of many unrelated transactions even when the report's own elapsed time barely changes.

# **14. PostgreSQL work_mem and hash_mem_multiplier**

PostgreSQL does not use a direct equivalent of SQL Server's general query-level resource-semaphore grant architecture.

Instead, relevant executor operations allocate workspace under applicable per-operation settings.

This changes how we calculate memory capacity.

## **14.1 work_mem**

Inspect:

```
SHOW work_mem;
```

Suppose:

```
work_mem = 64MB
```

This does not mean that each database connection permanently reserves 64 MiB.

Nor does it mean that a complete query can consume only 64 MiB.

It is a base workspace setting applied to eligible operations, including sorting and hashing, before relevant spill or alternative processing mechanisms become necessary.

## **14.2 hash_mem_multiplier**

```
SHOW hash_mem_multiplier;
```

For applicable hash operations, the memory limit is calculated from:

\\[ M\_{\text{hash limit}} = work\\\_mem\times hash\\\_mem\\\_multiplier \\]

Suppose:

```
work_mem = 64 MiB
hash_mem_multiplier = 2.0
```

Then:

\\[ 64\times2=128\text{ MiB} \\]

The standard PostgreSQL 18 defaults are 4 MiB for `work_mem` and 2.0 for `hash_mem_multiplier`. Actual deployments may override these values.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **14.3 Multiple operators**

Consider:

```
Sort
  |
Hash Join
 /       \
Sort      Hash
```

For a simplified model, suppose two Sort workspaces and one Hash workspace overlap.

```
Sort A:      64 MiB
Sort B:      64 MiB
Hash table: 128 MiB
```

Potential modeled simultaneous workspace:

\\[ 64+64+128=256\text{ MiB} \\]

This is already four times the configured `work_mem`.

## **14.4 Parallel workers**

Consider a query with:

```
Workers launched: 3
Leader participates: yes
Participants: 4

Independent Sort operations per participant: 2
work_mem: 64 MiB
```

A simplified upper-workspace scenario:

\\[ 4\times2\times64=512\text{ MiB} \\]

Now imagine 20 such queries executing concurrently:

\\[ 20\times512=10240\text{ MiB} \\]

Approximately 10 GiB for the modeled Sort workspaces alone.

Shared Parallel Hash structures and other shared execution mechanisms need separate accounting; they are not always independent copies for every worker.

## **14.5 Interactive PostgreSQL workspace calculator**

### **PostgreSQL concurrent workspace model**

work_mem

**64 MiB**

hash_mem_multiplier

**2.0×**

Simultaneously active Sorts per participant

**2**

Independent Hash structures per participant

**1**

Workers, excluding participating leader

**3**

Concurrent identical queries

**20**

Hash limit per modeled operation

# **128 MiB**

Modeled workspace per query

# **1,024 MiB**

Combined modeled workspace

# **20.00 GiB**

Conservative scenario assuming all displayed independent operations reach their modeled limits simultaneously. Excludes shared buffers, backend baseline memory, maintenance, shared Parallel Hash accounting and allocations outside these limits. Not a guaranteed maximum process-memory bound.

The default example reaches 20 GiB of modeled workspace demand.

This demonstrates why globally increasing `work_mem` is potentially dangerous even when a single query benefits.

## **14.6 Session-level and transaction-local settings**

For a specific analytical query:

```
BEGIN;

SET LOCAL work_mem = '128MB';
SET LOCAL hash_mem_multiplier = 2.0;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    user_id,
    SUM(total_amount)
FROM orders
GROUP BY user_id;

ROLLBACK;
```

The transaction-local settings revert when the transaction finishes.

This is a much safer diagnostic approach than globally changing memory settings for all application connections.

## **14.7 Other PostgreSQL memory settings**

| Setting                   | Scope and purpose                                |
| ------------------------- | ------------------------------------------------ |
| temp_buffers              | Session-local buffers for temporary relations    |
| maintenance_work_mem      | Applicable maintenance operations                |
| autovacuum_work_mem       | Applicable memory per autovacuum worker          |
| wal_buffers               | Shared WAL buffering                             |
| shared_buffers            | Shared database-page cache                       |
| logical_decoding_work_mem | Applicable logical decoding workspace            |
| temp_file_limit           | Per-process limit for applicable temporary files |

`temp_buffers` does not control ordinary Sort spill files.

`maintenance_work_mem` does not determine the workspace available to every ordinary SELECT.

Each setting must be connected to the operation it actually governs.

# **15. MySQL Sort and Join buffers**

MySQL's memory architecture combines shared storage-engine resources, connection state and on-demand execution buffers.

## **15.1 Inspect relevant settings**

```
SHOW VARIABLES
WHERE Variable_name IN (
    'innodb_buffer_pool_size',
    'sort_buffer_size',
    'join_buffer_size',
    'read_buffer_size',
    'read_rnd_buffer_size',
    'tmp_table_size',
    'max_heap_table_size',
    'temptable_max_ram',
    'temptable_max_mmap',
    'max_connections'
);
```

## **15.2 Allocation scope**

| Setting                 | Main role                                        |
| ----------------------- | ------------------------------------------------ |
| innodb_buffer_pool_size | Shared InnoDB page cache                         |
| sort_buffer_size        | Applicable per-session Sort workspace            |
| join_buffer_size        | Applicable join buffering and Hash Join memory   |
| read_buffer_size        | Applicable sequential-read buffering             |
| read_rnd_buffer_size    | Applicable read buffering after sorting          |
| tmp_table_size          | Individual internal temporary-table sizing rules |
| temptable_max_ram       | Shared TempTable RAM allocation threshold        |
| temptable_max_mmap      | Applicable memory-mapped temporary-file capacity |

Do not simply multiply every buffer setting by `max_connections` and assume the result is exact memory usage.

Many buffers are allocated on demand, and some operations can allocate multiple buffers.

However, such a calculation can be useful as a deliberately conservative concurrency scenario.

## **15.3 MySQL filesort**

The term `filesort` is commonly misunderstood.

```
Using filesort
```

means that MySQL is using an additional sorting procedure rather than obtaining the complete required ordering directly from an appropriate index.

It does not, by itself, prove that the sort spilled to disk.

A filesort can complete entirely in memory.

Inspect:

```
SHOW SESSION STATUS LIKE 'Sort%';
```

Relevant counters include:

```
Sort_rows
Sort_scan
Sort_range
Sort_merge_passes
```

A positive increase in `Sort_merge_passes` during a controlled execution is useful evidence of merge processing associated with sorting.

It is not a direct byte count of temporary-file I/O.

## **15.4 Controlled Sort memory experiment**

```
SET @old_sort_buffer = @@SESSION.sort_buffer_size;

SET SESSION sort_buffer_size = 262144;

EXPLAIN ANALYZE
SELECT
    order_id,
    total_amount,
    created_at
FROM orders
WHERE status = 'completed'
ORDER BY total_amount, order_id;
```

Capture the relevant Sort counter changes.

Then:

```
SET SESSION sort_buffer_size = 8388608;
```

Repeat exactly the same query.

Restore:

```
SET SESSION sort_buffer_size = @old_sort_buffer;
```

The experiment changes the Sort buffer from 256 KiB to 8 MiB.

Actual performance depends on the amount of sortable data, selected filesort implementation and storage behavior.

## **15.5 MySQL Hash Join memory**

MySQL 8.4 uses `join_buffer_size` to govern applicable Hash Join memory usage.

When a Hash Join requires more workspace than is available under that limit, it can use disk-backed processing.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com



For a laboratory:

```
SET @old_join_buffer = @@SESSION.join_buffer_size;

SET SESSION join_buffer_size = 262144;
```

Execute an eligible equality join without an economical indexed lookup path.

Then repeat with:

```
SET SESSION join_buffer_size = 16777216;
```

Restore:

```
SET SESSION join_buffer_size = @old_join_buffer;
```

Do not infer Hash Join spill volume from `Created_tmp_disk_tables` alone. Hash spill files are not necessarily counted as internal on-disk temporary tables.

## **15.6 Performance Schema memory instrumentation**

```
SELECT
    EVENT_NAME,

    CURRENT_NUMBER_OF_BYTES_USED
        / 1048576.0 AS current_mib,

    HIGH_NUMBER_OF_BYTES_USED
        / 1048576.0 AS high_water_mib,

    SUM_NUMBER_OF_BYTES_ALLOC
        / 1048576.0 AS cumulative_allocated_mib

FROM performance_schema
    .memory_summary_global_by_event_name

ORDER BY CURRENT_NUMBER_OF_BYTES_USED DESC

LIMIT 30;
```

Distinguish:

```
Current allocation
Peak observed allocation
Cumulative allocation activity
```

The available measurements depend on enabled instruments and their coverage.

Performance Schema tracks applicable instrumented memory allocations rather than providing a guaranteed complete reconciliation of all process memory.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com



## **15.7 Per-thread memory investigation**

```
SELECT
    t.PROCESSLIST_ID,
    t.PROCESSLIST_USER,
    m.EVENT_NAME,

    m.CURRENT_NUMBER_OF_BYTES_USED
        / 1048576.0 AS current_mib,

    m.HIGH_NUMBER_OF_BYTES_USED
        / 1048576.0 AS high_water_mib

FROM performance_schema
    .memory_summary_by_thread_by_event_name m

JOIN performance_schema.threads t
    ON t.THREAD_ID = m.THREAD_ID

WHERE t.PROCESSLIST_ID IS NOT NULL
  AND m.CURRENT_NUMBER_OF_BYTES_USED > 0

ORDER BY m.CURRENT_NUMBER_OF_BYTES_USED DESC

LIMIT 50;
```

This is useful when investigating whether a particular application connection is associated with substantial instrumented memory usage.

# **16. Parallel execution memory consumption**

Parallel execution can reduce elapsed time, but it can also introduce additional memory requirements.

## **16.1 Independent versus shared workspaces**

**Independent workspaces**

Each worker retains its own applicable operation state.

**Shared workspace**

Applicable workers cooperate on a shared execution structure.

A memory model must determine which operations are independent and which are shared.

## **16.2 SQL Server parallel grants**

SQL Server's execution-workspace estimate incorporates applicable parallel operator requirements.

It is incorrect to assume:

\\[ M\_{\text{parallel}}=DOP\times M\_{\text{serial}} \\]

for every query.

Some structures may be partitioned, some may be replicated, and some may be shared.

Inspect actual memory grants under multiple controlled MAXDOP settings:

```
SELECT
    user_id,
    SUM(total_amount)
FROM dbo.orders
GROUP BY user_id
OPTION (MAXDOP 1);
```

Repeat with:

```
OPTION (MAXDOP 4);
```

and:

```
OPTION (MAXDOP 8);
```

## **16.3 Illustrative measurements**

| DOP | Granted memory | Max used | CPU    | Elapsed |
| --- | -------------- | -------- | ------ | ------- |
| 1   | 256 MiB        | 230 MiB  | 8.0 s  | 8.5 s   |
| 4   | 512 MiB        | 410 MiB  | 9.2 s  | 2.8 s   |
| 8   | 896 MiB        | 640 MiB  | 13.0 s | 2.1 s   |

DOP 8 is faster for this isolated execution.

But compare workspace occupancy under a hypothetical 8 GiB budget:

| Strategy | Modeled simultaneous grants |
| -------- | --------------------------- |
| DOP 1    | 32                          |
| DOP 4    | 16                          |
| DOP 8    | 9                           |

The fastest individual query may not provide the best total workload throughput.

## **16.4 Parallel skew and spills**

Suppose a parallel hash operation divides ten million records into four partitions.

Ideal distribution:

```
Worker 1: 2.5M
Worker 2: 2.5M
Worker 3: 2.5M
Worker 4: 2.5M
```

Skewed distribution:

```
Worker 1: 7.0M
Worker 2: 1.0M
Worker 3: 1.0M
Worker 4: 1.0M
```

### **Parallel memory pressure caused by key skew**

Worker 1

**7M rows**

Worker 2

**1M rows**

Worker 3

**1M rows**

Worker 4

**1M rows**

Dashed line represents the ideal equal-share input. Actual workspace division depends on the engine and operation.

One worker can encounter a much larger partition than expected.

This can cause uneven execution times or spills even when overall memory capacity appears substantial.

Investigate data distribution and partitioning behavior before simply raising DOP or memory limits.

# **17. In-memory and external Sort internals**

Sort is one of the most important memory-consuming execution operators.

## **17.1 In-memory sorting**

Suppose the query requires:

```
SELECT
    order_id,
    total_amount
FROM orders
ORDER BY total_amount;
```

If the sortable representation fits in workspace, the engine can retain and sort the relevant data in memory.

```
Input records
      |
Construct sortable representation
      |
Perform comparisons and rearrangement
      |
Emit ordered records
```

For a comparison-sort model:

\\[ O(N\log N) \\]

Actual implementations may use different algorithms depending on data types, bounds, execution mode and input properties.

## **17.2 Sort memory is not always complete-row memory**

A Sort might retain:

```
Sort key
Required output payload
Row locator
Tuple metadata
Pointer or offset
```

The exact representation is implementation-specific.

Reducing the required output columns can reduce the retained payload, although optimizers may already prune unused columns.

## **17.3 External merge sorting**

When the input cannot fit in memory, an external Sort can divide it into manageable portions.

Each portion is sorted and written as a run.

The runs are then merged to produce the final ordered stream.

Conceptual external merge Sort. Actual run formation, merge fan-in, buffering and streaming behavior differ between engines.

## **17.4 Initial run count**

Suppose:

```
Sortable input: 8 GiB
Effective run capacity: 256 MiB
```

Ignoring overhead:

\\[ R=\left\lceil8192/256\right\rceil=32 \\]

Approximately 32 initial sorted runs.

If each merge pass can combine up to eight runs:

```
Initial runs: 32
After pass 1:  4
After pass 2:  1 ordered stream
```

The number of modeled merge levels is:

\\[ P=\lceil\log_8(32)\rceil=2 \\]

Actual run capacity is smaller than or otherwise different from nominal workspace in many implementations.

## **17.5 Calculate temporary I/O amplification**

Assume:

- All 8 GiB are written as initial runs.
- An intermediate merge pass reads and rewrites all 8 GiB.
- The final merge reads all 8 GiB and streams the output.

Then:

| Phase              | Temporary reads | Temporary writes |
| ------------------ | --------------- | ---------------- |
| Initial runs       | 0               | 8 GiB            |
| Intermediate merge | 8 GiB           | 8 GiB            |
| Final merge        | 8 GiB           | 0                |
| Total              | 16 GiB          | 16 GiB           |

Total modeled temporary I/O:

\\[ 32\text{ GiB} \\]

Notice the difference:

```
Sortable input:         8 GiB
Temporary I/O volume:  32 GiB
```

Repeated processing of temporary runs amplifies I/O.

Peak temporary-file capacity and cumulative temporary I/O are different measurements.

## **17.6 Interactive external Sort simulator**

### **External merge Sort — run and I/O model**

Sortable input volume

**8 GiB**

Effective memory available for one run

**256 MiB**

Merge fan-in

**8 runs**

Initial modeled runs

# **32**

Merge passes

# **2**

Run generation

**32 runs**

Merge pass 1

**4 runs**

Merge pass 2

**1 run**

Cumulative modeled temporary read + write volume

# **32 GiB**

Full-run-pass model with a streamed final merge. Excludes original input reads and final consumer writes, compression, metadata, caching and partial-run optimizations.

Increasing workspace from 256 MiB to 1 GiB in the default example reduces initial runs from 32 to eight.

Under the modeled eight-way merge, this removes an intermediate pass and reduces cumulative temporary I/O from 32 GiB to 16 GiB.

The benefit comes not merely from retaining more data in memory, but from reducing repeated movement of data between memory and temporary storage.

## **17.7 SQL Server Sort spill evidence**

Illustrative actual plan:

```
Sort

Estimated Number of Rows: 100,000
Actual Number of Rows: 5,000,000

Warnings:
    Operator used tempdb to spill data

Memory Grant:
    Insufficient for actual sortable data
```

Inspect applicable properties:

```
SpillLevel
SpilledThreadCount
SortSpillDetails
GrantedMemoryKb
UsedMemoryKb
WritesToTempDb
ReadsFromTempDb
```

Exact properties depend on SQL Server version and execution mode.

Do not interpret spill level as the number of spilled rows or total spill bytes.

## **17.8 PostgreSQL Sort spill evidence**

Illustrative actual plan:

```
Sort
  Sort Key: total_amount, order_id

  Sort Method: external merge
  Disk: 524288kB

  Buffers:
    shared hit=12000 read=80000
    temp read=131072 written=131300
```

Disk space reported by the Sort:

\\[ 524288/1024=512\text{ MiB} \\]

Temporary blocks read:

\\[ 131072\times8192=1\text{ GiB} \\]

Temporary blocks written:

\\[ 131300\times8192\approx1025.78\text{ MiB} \\]

The temporary I/O counters exceed the displayed Sort disk footprint because they measure different things.

PostgreSQL documents Sort method, memory/disk reporting and temporary-buffer counters in EXPLAIN.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



## **17.9 MySQL Sort evidence**

Investigate:

```
EXPLAIN FORMAT=JSON
SELECT order_id, total_amount
FROM orders
ORDER BY total_amount;
```

And:

```
EXPLAIN ANALYZE
SELECT order_id, total_amount
FROM orders
ORDER BY total_amount;
```

Collect applicable session Sort-counter deltas and Optimizer Trace filesort information.

The trace can expose filesort-related details such as peak memory and initial spilled chunks when available.

Do not expect every MySQL actual iterator to report the same explicit spill properties as SQL Server or PostgreSQL.

## **17.10 Eliminate a Sort through physical ordering**

Original:

```
SELECT
    order_id,
    user_id,
    total_amount
FROM orders
WHERE status = 'completed'
ORDER BY created_at, order_id;
```

Candidate index:

```
CREATE INDEX idx_orders_status_date_id
ON orders (status, created_at, order_id);
```

Cover it where appropriate.

SQL Server and PostgreSQL:

```
CREATE INDEX idx_orders_status_date_cover
ON orders (status, created_at, order_id)
INCLUDE (user_id, total_amount);
```

MySQL:

```
CREATE INDEX idx_orders_status_date_cover
ON orders (
    status,
    created_at,
    order_id,
    user_id,
    total_amount
);
```

If the optimizer selects ordered access through this index, a separate Sort may become unnecessary.

Eliminating a large Sort is often more effective than merely increasing its available memory.

Create alternative indexes selectively; the examples above are competing designs, not instructions to retain both.

# **18. Hash Join and Hash Aggregate spill internals**

## **18.1 In-memory Hash Join**

Recall Lesson 04.

```
Build relation
      |
Hash join keys
      |
Construct hash table
      |
Probe relation
      |
Find matching candidates
      |
Produce joined rows
```

The build-side representation can include:

| Structure           | Example                            |
| ------------------- | ---------------------------------- |
| Hash buckets        | Locate candidate entries           |
| Key values          | product_id                         |
| Payload             | Required projected columns         |
| Entry metadata      | Links, hashes and other state      |
| Allocation overhead | Alignment and allocator structures |

## **18.2 Calculate modeled hash memory**

Suppose:

```
Build input: 5 million rows
Retained record payload: 48 bytes
Entry overhead: 24 bytes
Modeled bucket pointer size: 8 bytes
Modeled load factor: 0.75
```

Entry payload:

\\[ 5M(48+24)=360\text{ MB} \\]

Estimated bucket count:

\\[ 5M/0.75\approx6.67M \\]

Bucket payload:

\\[ 6.67M\times8\approx53.33\text{ MB} \\]

Combined teaching estimate:

\\[ 360+53.33=413.33\text{ MB} \\]

Approximately 394.19 MiB.

This is a generic hash-table representation, not the exact memory formula for any of the three database engines.

## **18.3 Grace-style partitioned Hash Join**

If the build relation cannot fit in memory, the join can partition its input using a hash function.

Corresponding build and probe partitions contain records that may match each other.

The partitions can then be processed separately.

Conceptual partitioned hash processing. Actual engines can retain some partitions in memory, use hybrid strategies and perform additional repartitioning.

## **18.4 Partition count calculation**

Suppose:

```
Build payload: 2 GiB
Available effective hash capacity: 256 MiB
```

Minimum idealized equal-size partition count:

\\[ \lceil2048/256\rceil=8 \\]

However, eight partitions are only sufficient if the retained data and overhead fit after partitioning.

The engine may require additional partitions because of skew, memory overhead and other structures.

## **18.5 Temporary I/O model**

Suppose:

```
Build input volume: 2 GiB
Probe input volume: 8 GiB
```

If both inputs are completely written to temporary partitions and later read once:

\\[ I/O=2(2+8)=20\text{ GiB} \\]

This excludes the original input reads and joined-result processing.

Keeping some partitions in memory can reduce the temporary I/O.

Repartitioning spilled partitions can increase it.

## **18.6 Recursive partitioning**

Suppose one partition remains too large:

```
Expected partition size: 256 MiB
Actual largest partition: 1.4 GiB
```

The engine may need additional partitioning or another applicable fallback mechanism.

But there is an important limitation.

If most records have exactly the same join key, hashing that key differently does not necessarily distribute those equal-key records across independent join partitions.

This is the heavy-hitter problem.

Simply creating more hash buckets does not guarantee that a highly skewed equality join becomes evenly distributed.

## **18.7 PostgreSQL Hash Join batches**

Illustrative plan:

```
Hash Join
  Hash Cond: (oi.product_id = p.product_id)

  -> Seq Scan on order_items oi

  -> Hash
       Buckets: 262144
       Batches: 16
       Memory Usage: 32768kB

       -> Seq Scan on products p
```

Interpretation:

| Property               | Meaning                                                            |
| ---------------------- | ------------------------------------------------------------------ |
| Buckets                | Current hash lookup structure sizing                               |
| Batches                | Applicable partitioned processing count                            |
| Memory Usage           | Reported hash-operation memory                                     |
| Batches greater than 1 | Evidence that ordinary processing is divided into multiple batches |

PostgreSQL can adjust bucket or batch counts during execution.

A plan may show original and final values when those counts change.

Do not interpret 16 batches as necessarily 16 full additional passes over the original table.

## **18.8 PostgreSQL Hash Aggregate spill**

Illustrative plan:

```
HashAggregate

Group Key: user_id

Batches: 33
Memory Usage: 65536kB
Disk Usage: 786432kB
```

This indicates disk-backed processing for aggregation.

Investigate:

```
Actual number of groups
Estimated number of groups
Retained aggregate state
work_mem
hash_mem_multiplier
Input width
Skew
```

A Hash Aggregate spill may be caused by inaccurate distinct-group estimation even when the total input-row estimate is reasonable.

## **18.9 SQL Server Hash spill**

Illustrative actual plan:

```
Hash Match
Logical Operation: Inner Join

Warnings:
    Spill to tempdb
```

Inspect the available spill details, estimate mismatch, actual build-side rows, memory grant and parallel partition behavior.

Relevant SQL Server Extended Events can include `hash_spill_details`, `hash_warning` and `sort_warning`, depending on the version.

Discover available events before configuring a monitoring session:

```
SELECT
    name,
    description
FROM sys.dm_xe_objects
WHERE object_type = 'event'
  AND name IN (
      'hash_spill_details',
      'hash_warning',
      'sort_warning'
  );
```

## **18.10 Three different Hash Join problems**

| Problem                          | Evidence                                     | Candidate correction                                            |
| -------------------------------- | -------------------------------------------- | --------------------------------------------------------------- |
| Incorrect build-side cardinality | Estimated 10K, actual 5M                     | Improve estimation or plan specialization                       |
| Wide retained payload            | Large row width                              | Projection pruning or better relational design                  |
| Inherently large build relation  | Accurate estimate but insufficient workspace | Reduce input, change join strategy or adjust workload resources |

A fourth problem is key skew, which may remain even when overall row counts and average partition sizes appear reasonable.

Memory tuning should follow root-cause identification.

# **19. SQL Server tempdb architecture**

`tempdb` is not merely a location for explicitly created temporary tables.

It supports several important internal database-engine mechanisms.

## **19.1 What uses tempdb?**

Shared instance resource containing user objects, internal objects and applicable row-versioning structures. Four data files are illustrated for clarity, not as a universal configuration.

## **19.2 Three main space categories**

| Category         | Examples                                                         |
| ---------------- | ---------------------------------------------------------------- |
| User objects     | `#temp` tables, applicable table-variable storage                |
| Internal objects | Worktables, workfiles, internal query and maintenance structures |
| Version stores   | Applicable row-versioning storage                                |

Row-versioning location depends on SQL Server version and Accelerated Database Recovery configuration.

In particular, SQL Server 2025 supports ADR in tempdb, which can introduce a separate persistent version store within tempdb in addition to traditional version-store requirements. User-database ADR can also place applicable versions in the corresponding user database instead of traditional tempdb version storage.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **19.3 tempdb is recreated at startup**

Unlike a normal user database whose contents must survive server restarts, tempdb is recreated when SQL Server starts.

Its temporary nature changes certain logging and recovery requirements.

However:

**Temporary does not mean unlogged.**

Tempdb still uses logging required for applicable transaction consistency and rollback.

It also uses actual memory, data files, log files and storage resources.

## **19.4 Allocation units, pages and extents**

SQL Server rowstore page size is 8 KiB.

An extent contains eight pages:

\\[ 8\times8\text{ KiB}=64\text{ KiB} \\]

Temporary objects require applicable page and extent allocation.

Allocation-management structures help track available space.

| Structure | General purpose                               |
| --------- | --------------------------------------------- |
| PFS       | Page allocation and free-space information    |
| GAM       | Extent allocation information                 |
| SGAM      | Applicable mixed extents with available pages |
| IAM       | Extents belonging to an allocation unit       |

Modern SQL Server allocation behavior differs from earlier versions, so older mixed-extent contention remedies should not be applied blindly.

## **19.5 Inspect tempdb data-file space**

```
USE tempdb;
GO

SELECT
    file_id,

    total_page_count * 8 / 1024.0
        AS total_mib,

    unallocated_extent_page_count * 8 / 1024.0
        AS unallocated_mib,

    user_object_reserved_page_count * 8 / 1024.0
        AS user_objects_mib,

    internal_object_reserved_page_count * 8 / 1024.0
        AS internal_objects_mib,

    version_store_reserved_page_count * 8 / 1024.0
        AS version_store_mib

FROM sys.dm_db_file_space_usage

ORDER BY file_id;
```

Illustrative output:

| Category            | Reserved size |
| ------------------- | ------------- |
| User objects        | 24 GiB        |
| Internal objects    | 38 GiB        |
| Version store       | 15 GiB        |
| Unallocated extents | 43 GiB        |

A tempdb growth incident cannot be diagnosed without determining which category is responsible.

A large version store has a different root cause from a spilling Sort.

## **19.6 Inspect session-level allocations**

```
SELECT
    session_id,

    user_objects_alloc_page_count * 8 / 1024.0
        AS user_allocated_mib,

    user_objects_dealloc_page_count * 8 / 1024.0
        AS user_deallocated_mib,

    internal_objects_alloc_page_count * 8 / 1024.0
        AS internal_allocated_mib,

    internal_objects_dealloc_page_count * 8 / 1024.0
        AS internal_deallocated_mib

FROM tempdb.sys.dm_db_session_space_usage

ORDER BY
    internal_objects_alloc_page_count
    - internal_objects_dealloc_page_count DESC;
```

These counters are session-level allocation/deallocation accounting. They are not necessarily a complete instantaneous physical-file occupancy measurement.

For actively executing requests, inspect task-level allocation.

## **19.7 Find active requests using tempdb**

```
SELECT
    t.session_id,
    t.request_id,

    SUM(
        t.user_objects_alloc_page_count
        - t.user_objects_dealloc_page_count
    ) * 8 / 1024.0 AS net_user_mib,

    SUM(
        t.internal_objects_alloc_page_count
        - t.internal_objects_dealloc_page_count
    ) * 8 / 1024.0 AS net_internal_mib,

    r.cpu_time,
    r.total_elapsed_time,
    r.wait_type,
    st.text

FROM tempdb.sys.dm_db_task_space_usage t

JOIN sys.dm_exec_requests r
    ON r.session_id = t.session_id
   AND r.request_id = t.request_id

OUTER APPLY
    sys.dm_exec_sql_text(r.sql_handle) st

GROUP BY
    t.session_id,
    t.request_id,
    r.cpu_time,
    r.total_elapsed_time,
    r.wait_type,
    st.text

ORDER BY net_internal_mib DESC;
```

Task-level statistics are particularly useful for tracking allocations associated with a currently active parallel request.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



A parallel query may have several tasks contributing to the same request.

## **19.8 Version-store pressure**

Inspect:

```
SELECT
    database_id,
    DB_NAME(database_id) AS database_name,

    reserved_page_count,

    reserved_space_kb / 1024.0
        AS reserved_mib

FROM sys.dm_tran_version_store_space_usage

ORDER BY reserved_space_kb DESC;
```

For relevant traditional snapshot transactions:

```
SELECT
    session_id,
    elapsed_time_seconds,
    transaction_sequence_num,
    first_snapshot_sequence_num,
    max_version_chain_traversed,
    average_version_chain_traversed

FROM sys.dm_tran_active_snapshot_database_transactions

ORDER BY elapsed_time_seconds DESC;
```

Long-running transactions can prevent cleanup of row versions still needed under the applicable isolation and versioning mechanism.

The correct response may involve investigating transaction lifetimes, not granting more memory to a Sort.

# **20. Tempdb allocation contention and storage diagnostics**

## **20.1 Two fundamentally different bottlenecks**

Suppose tempdb activity is high.

The bottleneck might be:

```
A. In-memory allocation-page contention

B. Slow physical I/O
```

They require different corrective actions.

**Allocation contention**

Multiple sessions contend for an in-memory synchronization resource.

**Physical I/O bottleneck**

Requests wait for storage operations or applicable I/O completion.

Adding more data files can reduce certain allocation-contention patterns.

It does not automatically make the underlying storage device faster.

## **20.2 Inspect current tempdb page-latch waits**

On supported SQL Server versions:

```
SELECT
    r.session_id,
    r.request_id,
    r.wait_type,
    r.wait_time,
    r.wait_resource,

    p.db_id,
    p.file_id,
    p.page_id

FROM sys.dm_exec_requests r

CROSS APPLY
    sys.fn_PageResCracker(r.page_resource) p

WHERE p.db_id = 2
  AND r.wait_type LIKE 'PAGELATCH[_]%';
```

Determine whether the resource is an allocation-management page, a metadata page or another hot page.

You can use supported page-information interfaces such as `sys.dm_db_page_info` to inspect relevant page types.

Do not assume that every tempdb `PAGELATCH_UP` wait is necessarily a PFS issue.

## **20.3 Configure tempdb data files**

Microsoft's general starting guidance is one data file per logical processor up to eight files.

For servers with more than eight logical processors, eight files is an initial configuration rather than a guaranteed optimum.

Additional files can be considered if measured allocation contention persists.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



Important principles:

- Maintain appropriate and generally equal data-file sizes.
- Use compatible growth settings.
- Pre-size files for expected workload demand.
- Measure actual allocation contention.
- Maintain sufficient storage capacity.
- Avoid adding files indiscriminately.

## **20.4 Inspect file configuration**

```
SELECT
    file_id,
    name,
    type_desc,
    physical_name,

    size * 8 / 1024.0
        AS size_mib,

    growth,
    is_percent_growth,
    max_size

FROM tempdb.sys.database_files

ORDER BY file_id;
```

For fixed-size growth, SQL Server stores applicable file-growth values in pages.

For percentage-based growth, the growth value represents a percentage.

Interpret the two configurations differently.

## **20.5 Why excessive autogrowth is undesirable**

Suppose internal objects cause tempdb to grow by 24 GiB during an analytical workload.

If each effective growth increment is 256 MiB:

\\[ 24\times1024/256=96 \\]

The system may require the equivalent of 96 growth increments.

Actual growth events depend on the number of files and configured coordinated growth behavior.

Frequent growth can introduce latency and storage-management overhead.

Pre-sizing tempdb to an evidence-based expected operating capacity reduces reliance on emergency growth.

## **20.6 Memory-optimized tempdb metadata**

SQL Server 2019 introduced memory-optimized tempdb metadata for applicable metadata-contention workloads.

Inspect:

```
SELECT SERVERPROPERTY(
    'IsTempdbMetadataMemoryOptimized'
) AS metadata_memory_optimized;
```

On a supported SQL Server instance, the configuration is:

```
ALTER SERVER CONFIGURATION
SET MEMORY_OPTIMIZED TEMPDB_METADATA = ON;
```

A restart is required for the change to take effect.

This is a server-level operational decision and is not appropriate as a casual query-level experiment.

The feature addresses applicable metadata bottlenecks. It does not eliminate all allocation-page contention or all disk spill activity.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **20.7 Inspect tempdb file I/O**

```
SELECT
    f.file_id,
    f.name,
    f.type_desc,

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

FROM sys.dm_io_virtual_file_stats(2, NULL) v

JOIN tempdb.sys.database_files f
    ON f.file_id = v.file_id

ORDER BY v.io_stall_read_ms
       + v.io_stall_write_ms DESC;
```

These cumulative averages can conceal a recent storage incident.

For incident analysis, take two snapshots and calculate:

\\[ \text{Interval average latency} = \frac{\Delta\text{stall milliseconds}} {\Delta\text{I/O operations}} \\]

## **20.8 Tempdb incident decision matrix**

| Symptom                           | First investigation                                    |
| --------------------------------- | ------------------------------------------------------ |
| Large internal-object allocations | Sort, Hash, Spool and maintenance operations           |
| Large user-object allocations     | Explicit temporary tables and application staging      |
| Large version store               | Long-running version-dependent transactions            |
| Allocation-page latch waits       | Page types, file configuration and allocation patterns |
| High file I/O latency             | Storage queues, bandwidth and shared-device activity   |
| Frequent file growth              | Pre-sizing and workload capacity                       |
| Log space pressure                | Active tempdb transactions and log reuse conditions    |

# **21. PostgreSQL temporary files and temporary tables**

PostgreSQL has several different forms of temporary storage.

## **21.1 Do not confuse these mechanisms**

| Mechanism                | Purpose                                       |
| ------------------------ | --------------------------------------------- |
| Temporary relation       | Explicit `CREATE TEMP TABLE`                  |
| Executor temporary files | Sort, Hash and other intermediate processing  |
| Local buffers            | Cached pages belonging to temporary relations |
| Shared buffers           | Shared database-page cache                    |
| WAL files                | Transaction recovery information              |

Unlike SQL Server, PostgreSQL does not expose a single general-purpose system database named tempdb that centralizes all these categories.

## **21.2 Temporary relation example**

```
CREATE TEMP TABLE eligible_users AS
SELECT user_id
FROM users
WHERE country_code IN ('SG', 'MY')
  AND tier IN ('premium', 'enterprise');

CREATE INDEX ON eligible_users (user_id);

ANALYZE eligible_users;
```

The temporary table can be accessed within the applicable session.

Its pages use local-buffer management rather than ordinary shared-buffer access for permanent relations.

The relevant setting is:

```
SHOW temp_buffers;
```

For this session, configure `temp_buffers` before accessing temporary tables if an adjustment is needed.

## **21.3 Temporary files from Sort and Hash operations**

```
BEGIN;

SET LOCAL work_mem = '4MB';

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    order_id,
    total_amount
FROM orders
ORDER BY total_amount, order_id;

ROLLBACK;
```

Possible runtime evidence:

```
Sort Method: external merge
Disk: 786432kB

Buffers:
    temp read=196608
    temp written=197120
```

This is executor spill activity.

It is not evidence that the query explicitly created a temporary relation.

## **21.4 Temporary-file logging**

Inspect:

```
SHOW log_temp_files;
```

For an authorized controlled diagnostic session:

```
SET log_temp_files = '10MB';
```

Applicable temporary files meeting the threshold are reported in server logs when removed.

A value of zero logs all applicable temporary-file sizes; a negative value disables this logging.

Choose thresholds appropriate to the workload to avoid excessive logging.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **21.5 Monitor database-level temporary activity**

```
SELECT
    datname,
    temp_files,

    pg_size_pretty(temp_bytes)
        AS temp_bytes_written,

    stats_reset

FROM pg_stat_database

ORDER BY temp_bytes DESC;
```

These statistics are cumulative.

A database reporting several terabytes of historical temporary activity may have accumulated that volume over months.

Compare counter differences during the actual incident.

## **21.6 Identify temporary-I/O-intensive statements**

With `pg_stat_statements` installed:

```
SELECT
    queryid,
    calls,

    total_exec_time,

    temp_blks_read,
    temp_blks_written,

    pg_size_pretty(
        temp_blks_written
        * current_setting('block_size')::bigint
    ) AS modeled_temp_write_volume,

    query

FROM pg_stat_statements

ORDER BY temp_blks_written DESC

LIMIT 30;
```

The statement text may represent a normalized query shape rather than a single exact parameter execution.

This is useful for identifying resource-intensive statement families.

Capture actual plans with representative parameters to identify the responsible operators.

## **21.7 temp_file_limit**

```
SHOW temp_file_limit;
```

This setting limits applicable temporary-file space used by an individual PostgreSQL process at a given time.

It is not a limit on total database temporary storage, and it does not include all space occupied by explicitly created temporary tables.

Parallel workers can also affect the total resource exposure of a request.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



For an authorized disposable session:

```
BEGIN;

SET LOCAL temp_file_limit = '2GB';

-- Run a controlled analytical statement.

ROLLBACK;
```

This is a protective boundary, not a performance optimization.

An operation that exceeds its applicable limit can fail.

## **21.8 Temporary tablespaces**

Inspect:

```
SHOW temp_tablespaces;
```

An administrator can assign appropriate temporary storage locations through tablespace configuration.

Moving temporary files to a different storage device may help when measured temporary I/O is the bottleneck.

It will not correct an unnecessary many-to-many join or a radically incorrect memory estimate.

# **22. MySQL internal temporary tables and TempTable**

## **22.1 Why MySQL creates internal temporary tables**

Applicable operations include:

| Operation                     | Reason                                      |
| ----------------------------- | ------------------------------------------- |
| GROUP BY                      | Retain grouping or aggregation state        |
| DISTINCT                      | Deduplicate records                         |
| Derived-table materialization | Retain an intermediate relation             |
| CTE materialization           | Reuse an intermediate result                |
| UNION processing              | Combine and potentially deduplicate records |
| Window processing             | Retain applicable intermediate rows         |
| Other query transformations   | Support temporary relational state          |

Not every query containing these constructs requires an internal temporary table.

## **22.2 TempTable lifecycle**

## **22.3 Important MySQL 8.4 limits**

| Setting                         | Meaning                                                              |
| ------------------------------- | -------------------------------------------------------------------- |
| internal_tmp_mem_storage_engine | Selects the applicable in-memory internal temporary-table engine     |
| tmp_table_size                  | Limits an individual internal temporary table under applicable rules |
| temptable_max_ram               | Shared allocation threshold for TempTable RAM                        |
| temptable_max_mmap              | Applicable additional mapped-file capacity                           |
| max_heap_table_size             | Relevant to MEMORY-engine sizing                                     |

For the ordinary TempTable path, `tmp_table_size` and `temptable_max_ram` control different scopes.

The first relates to individual internal-table sizing.

The second relates to aggregate TempTable RAM allocation.

MySQL 8.4 uses InnoDB for on-disk internal temporary tables. Mapped-file behavior depends on configuration, and the TempTable RAM threshold does not account for every associated thread-local allocation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com



## **22.4 Why temporary-table conversion can be expensive**

Suppose an internal relation grows beyond its applicable in-memory threshold.

The engine may need to convert it to a disk-backed representation.

Potential work includes:

```
Create on-disk structure
Copy existing intermediate records
Maintain applicable indexes
Continue processing additional records
Read back the temporary result
```

This is different from an external Sort writing sorted runs.

Both can use temporary storage, but their internal representations and diagnostics differ.

## **22.5 Explicit MEMORY tables**

Consider:

```
CREATE TEMPORARY TABLE lab_mem
(
    id INT PRIMARY KEY,
    amount DECIMAL(14,2)
)
ENGINE = MEMORY;
```

This is an explicitly created MEMORY-engine table.

It does not automatically convert into an on-disk InnoDB table merely because it exceeds its applicable size limit.

That behavior must be distinguished from the server's internal temporary-table conversion mechanisms.

## **22.6 Inspect temporary-table counters**

```
SHOW SESSION STATUS LIKE 'Created_tmp%';
```

Relevant metrics include:

```
Created_tmp_tables
Created_tmp_disk_tables
Created_tmp_files
```

For an isolated experiment, compare before-and-after counter values.

There are limitations: some temporary storage, including applicable memory-mapped temporary files, is not fully represented by `Created_tmp_disk_tables`.

Consequently, a zero disk-temporary-table counter does not prove that no temporary storage was used.

## **22.7 Statement-digest investigation**

```
SELECT
    DIGEST_TEXT,
    COUNT_STAR,

    SUM_CREATED_TMP_TABLES,
    SUM_CREATED_TMP_DISK_TABLES,

    SUM_SORT_ROWS,
    SUM_SORT_MERGE_PASSES,

    SUM_ROWS_EXAMINED,

    SUM_TIMER_WAIT / 1000000000000.0
        AS accumulated_seconds

FROM performance_schema
    .events_statements_summary_by_digest

ORDER BY SUM_CREATED_TMP_DISK_TABLES DESC

LIMIT 30;
```

Performance Schema timer values use normalized picosecond units.

Divide by \\(10^{12}\\) to obtain seconds.

The statement summaries can help identify temporary-table-heavy and Sort-heavy query families.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com



## **22.8 Cross-engine temporary storage comparison**

| Capability                | SQL Server                    | PostgreSQL                       | MySQL 8.4                                        |
| ------------------------- | ----------------------------- | -------------------------------- | ------------------------------------------------ |
| Explicit temporary tables | tempdb                        | Session temporary relations      | Session temporary tables                         |
| Sort spill                | tempdb worktables             | Temporary files                  | Filesort-related files                           |
| Hash spill                | tempdb workfiles              | Temporary files/batches          | Hash Join disk files                             |
| Internal materialization  | Applicable tempdb objects     | Tuplestores and applicable files | Internal temporary tables                        |
| Shared temporary database | tempdb                        | No direct equivalent             | No direct equivalent                             |
| Main spill diagnostics    | Actual-plan warnings and DMVs | EXPLAIN BUFFERS                  | Iterator, counters, trace and Performance Schema |

# **23. Internal and external memory pressure**

Memory pressure is not simply the condition in which a server has very little free RAM.

Database engines deliberately use available memory to retain useful cached information.

A database server using 90% of its physical memory may be healthy.

A database server using only 60% may still have an execution-memory admission bottleneck.

## **23.1 Different kinds of pressure**

| Pressure type                     | Explanation                                                        |
| --------------------------------- | ------------------------------------------------------------------ |
| External physical memory pressure | The operating system or other processes need memory                |
| Internal cache pressure           | Engine memory consumers compete for managed memory                 |
| Execution workspace pressure      | Sort/Hash operations compete for workspace                         |
| Compilation memory pressure       | Concurrent optimizations require substantial memory                |
| Backend/session pressure          | Private allocations across connections become excessive            |
| NUMA-local pressure               | Applicable memory-node resources become imbalanced                 |
| Temporary storage pressure        | Disk-backed intermediate processing exhausts capacity or bandwidth |

## **23.2 SQL Server pressure investigation**

A useful conceptual sequence is:

```
Physical or managed memory pressure
          |
Resource monitoring
          |
Applicable cache or memory reclamation
          |
Data pages and plans may be displaced
          |
Additional reads or recompilations
          |
Higher CPU, I/O and latency
```

A workload can enter a reinforcing degradation cycle.

Possible reinforcing cycle, not an inevitable response to every memory grant.

## **23.3 Total Server Memory versus Target Server Memory**

```
SELECT
    counter_name,
    cntr_value

FROM sys.dm_os_performance_counters

WHERE counter_name IN (
    'Total Server Memory (KB)',
    'Target Server Memory (KB)',
    'Memory Grants Pending',
    'Granted Workspace Memory (KB)'
);
```

Interpret Total and Target together with operating system memory state, cache behavior and current workload demand.

Examples:

| Observation                     | Possible interpretation                                         |
| ------------------------------- | --------------------------------------------------------------- |
| Total below Target              | Normal startup growth, low demand or another limiting condition |
| Total near Target               | Managed memory has approached its current target                |
| Target falling                  | Memory-management response or changed resource conditions       |
| High pending grants             | Workspace admission pressure                                    |
| Low PLE and high physical reads | Potential cache-turnover problem                                |

None of these observations independently identifies a complete root cause.

## **23.4 PostgreSQL private memory pressure**

Consider:

```
Shared buffers:           32 GiB
Connection baseline:       8 GiB
Concurrent query memory:  30 GiB
Maintenance:               8 GiB
Other OS requirements:    20 GiB
```

Combined modeled consumption:

\\[ 32+8+30+8+20=98\text{ GiB} \\]

A server with 96 GiB of available effective memory capacity could encounter pressure even though no single query appears particularly large.

PostgreSQL's operating-system process architecture means that summing every backend's RSS can overcount shared mappings.

On Linux, PSS measurements or other appropriately deduplicated process-memory accounting can provide a better view of aggregate resident consumption.

Also inspect actual container or cgroup memory limits when applicable.

## **23.5 MySQL connection-driven memory pressure**

Suppose:

```
Shared engine allocations: 60 GiB
Active memory-heavy connections: 250
Modeled additional workspace per connection: 128 MiB
```

Additional concurrent workspace:

\\[ 250\times128=32000\text{ MiB} \\]

Approximately 31.25 GiB.

Combined modeled allocations:

\\[ 60+31.25=91.25\text{ GiB} \\]

This excludes other process and operating system memory.

A large InnoDB buffer pool that performs well under low concurrency may leave insufficient headroom under a high-concurrency reporting workload.

## **23.6 Operating system swapping**

When memory pressure becomes severe, the operating system may move applicable memory contents to swap or page files.

For a latency-sensitive database workload, sustained paging can cause severe performance degradation.

On Linux, useful read-only diagnostics include:

```
free -h
vmstat 1
cat /proc/meminfo
```

If installed:

```
iostat -xz 1
pidstat -r 1
```

Investigate active swap-in/swap-out rates and memory pressure rather than interpreting the mere presence of allocated swap as proof of a current incident.

For containerized databases, inspect the applicable memory limit, current usage, throttling and OOM events.

Host RAM size alone is not the effective database capacity.

## **23.7 SQL Server memory allocation errors**

Relevant failure patterns can include:

| Evidence                         | Investigation                                  |
| -------------------------------- | ---------------------------------------------- |
| Error 701                        | Insufficient memory for applicable engine work |
| Error 8645                       | Timeout waiting for execution-memory resources |
| RESOURCE_SEMAPHORE               | Workspace admission pressure                   |
| RESOURCE_SEMAPHORE_QUERY_COMPILE | Compilation memory pressure                    |

An error number is a starting point, not proof of a specific root cause.

Collect the relevant error-log information, memory-clerk snapshots, active requests and operating system state before modifying server configuration.

# **24. Memory Grant Feedback and adaptive sizing**

Lesson 10 introduced Memory Grant Feedback as part of Intelligent Query Processing.

Here we connect it with the underlying resource architecture.

## **24.1 Feedback is not extra physical memory**

Suppose:

```
Available workspace: 8 GiB

Current query grant: 64 MiB
Observed requirement: 400 MiB
```

Memory Grant Feedback may increase the applicable grant for future executions.

But the workspace budget remains constrained by the server's actual memory resources.

Increasing one query's grant can reduce the capacity available to other requests.

## **24.2 Undergrant correction**

Illustrative repeated execution:

| Run | Grant   | Peak used | Temporary I/O | Duration |
| --- | ------- | --------- | ------------- | -------- |
| 1   | 32 MiB  | 32 MiB    | 4.0 GiB       | 18 s     |
| 2   | 192 MiB | 190 MiB   | 1.5 GiB       | 8 s      |
| 3   | 512 MiB | 400 MiB   | 0             | 3 s      |
| 4   | 512 MiB | 398 MiB   | 0             | 3 s      |

GrantPeak usage

0 MiB150 MiB300 MiB450 MiB600 MiB1234

This sequence is illustrative. Real feedback adjustment schedules and limits depend on the SQL Server version, plan eligibility, grant availability and workload stability.

## **24.3 Overgrant correction**

Suppose a query repeatedly receives 2 GiB and uses only 100 MiB.

If a future grant is reduced to 192 MiB, its own duration might remain nearly unchanged.

But the reduction in reservation is:

\\[ 2048-192=1856\text{ MiB} \\]

This releases approximately 1.81 GiB of modeled workspace capacity for other requests.

For concurrent workloads, overgrant correction can be as important as spill reduction.

## **24.4 Investigate plan feedback**

```
SELECT
    pf.plan_id,
    pf.feature_desc,
    pf.state_desc,
    pf.feedback_data,
    pf.create_time,
    pf.last_updated_time,

    p.query_id,
    qt.query_sql_text

FROM sys.query_store_plan_feedback pf

JOIN sys.query_store_plan p
    ON p.plan_id = pf.plan_id

JOIN sys.query_store_query q
    ON q.query_id = p.query_id

JOIN sys.query_store_query_text qt
    ON qt.query_text_id = q.query_text_id

ORDER BY pf.last_updated_time DESC;
```

This is applicable to supported SQL Server versions and Query Store configurations.

Use actual execution-plan grant and feedback properties alongside historical records.

## **24.5 When feedback is insufficient**

| Situation                            | Why feedback may not solve it                            |
| ------------------------------------ | -------------------------------------------------------- |
| Query executes only once             | No repeated-execution learning opportunity               |
| Frequent recompilation               | Ordinary reusable-plan feedback may not accumulate       |
| Rapidly alternating workload sizes   | Memory requirements are unstable                         |
| Extremely large logical intermediate | Even an accurate grant may be expensive                  |
| Memory unavailable                   | Increased request cannot create additional RAM           |
| Severe partition skew                | A larger overall grant may not resolve uneven processing |
| Excessive concurrency                | Many individually reasonable grants still compete        |

The structural solution is often to reduce cardinality or retained row width before relying on adaptive sizing.

# **25. Resource Governor and workload isolation**

Enterprise systems frequently run workloads with conflicting resource requirements.

For example:

```
OLTP payment processing:
    Low latency, high concurrency, small transactions.

End-of-day reporting:
    Large scans, Sorts, Hash operations and substantial workspace.

Reconciliation:
    Long-running, high-volume analytical processing.
```

Allowing all requests to compete without appropriate workload controls can create unstable response times.

## **25.1 SQL Server Resource Governor architecture**

Conceptual Resource Governor classification and resource-pool architecture. Availability depends on edition, version and deployment.

## **25.2 Resource pools and workload groups**

A resource pool controls applicable resource allocation policy.

A workload group controls applicable behavior for requests assigned to that group.

Relevant settings include:

| Setting                          | General purpose                                             |
| -------------------------------- | ----------------------------------------------------------- |
| MIN_MEMORY_PERCENT               | Applicable minimum pool workspace allocation policy         |
| MAX_MEMORY_PERCENT               | Applicable maximum pool workspace policy                    |
| REQUEST_MAX_MEMORY_GRANT_PERCENT | Maximum per-request grant policy relative to pool workspace |
| GROUP_MAX_REQUESTS               | Applicable group request concurrency control                |
| MAX_DOP                          | Applicable workload-group parallelism constraint            |
| REQUEST_MEMORY_GRANT_TIMEOUT_SEC | Applicable grant-wait timeout policy                        |

Resource Governor memory percentages do not simply partition every byte of physical server RAM. They govern relevant query-execution memory resources.

## **25.3 Inspect existing configuration**

```
SELECT
    pool_id,
    name,
    min_cpu_percent,
    max_cpu_percent,
    min_memory_percent,
    max_memory_percent
FROM sys.resource_governor_resource_pools;
```

```
SELECT
    group_id,
    name,
    pool_id,
    request_max_memory_grant_percent,
    request_memory_grant_timeout_sec,
    group_max_requests,
    max_dop
FROM sys.resource_governor_workload_groups;
```

For supported modern versions, `request_max_memory_grant_percent_numeric` exposes the more precise numeric grant-percentage setting.

## **25.4 Illustrative laboratory configuration**

The following creates policy objects but does not route application sessions into them automatically.

Run only on an appropriately supported, disposable instance.

```
CREATE RESOURCE POOL lab_reporting_pool
WITH
(
    MAX_CPU_PERCENT = 50,
    MAX_MEMORY_PERCENT = 30
);
```

```
CREATE WORKLOAD GROUP lab_reporting_group
WITH
(
    REQUEST_MAX_MEMORY_GRANT_PERCENT = 10,
    GROUP_MAX_REQUESTS = 4,
    MAX_DOP = 4
)
USING lab_reporting_pool;
```

```
ALTER RESOURCE GOVERNOR RECONFIGURE;
```

A complete production deployment also needs appropriate session classification, connection handling, workload validation and change-control procedures.

Do not overwrite an existing production classifier merely to experiment with these objects.

Cleanup for unused laboratory objects:

```
DROP WORKLOAD GROUP lab_reporting_group;

DROP RESOURCE POOL lab_reporting_pool;

ALTER RESOURCE GOVERNOR RECONFIGURE;
```

Remove any associated experimental classifier references and ensure the objects are not in active use before cleanup.

## **25.5 Query-level grant limits**

SQL Server also provides applicable query hints:

```
SELECT
    user_id,
    SUM(total_amount)
FROM dbo.orders
GROUP BY user_id
OPTION (MAX_GRANT_PERCENT = 5);
```

Another applicable hint:

```
OPTION (MIN_GRANT_PERCENT = 2);
```

These percentages relate to the applicable memory-grant context, not directly to total server RAM.

Their effects are also subject to minimum required memory and resource-governance rules.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



A low maximum grant may improve concurrency but increase spills.

A high minimum grant may improve one query while delaying others.

Use these hints only after measuring the corresponding trade-off.

## **25.6 PostgreSQL workload isolation**

Core PostgreSQL 18 has no direct equivalent to SQL Server's Resource Governor workspace-admission system.

Workload isolation commonly combines role-level settings, connection-pool limits, session-specific memory settings and external resource management.

For example:

```
ALTER ROLE reporting_user
SET work_mem = '64MB';
```

```
ALTER ROLE reporting_user
SET max_parallel_workers_per_gather = 2;
```

These apply to the appropriate future role sessions and do not establish an aggregate memory reservation for every reporting query.

A reporting connection pool limited to four active analytical requests can provide stronger concurrency control than merely assigning a higher `work_mem`.

## **25.7 MySQL workload isolation**

MySQL resource groups can manage applicable thread scheduling and CPU placement or priority, depending on operating system support and deployment.

They are not a direct equivalent to SQL Server Resource Governor memory pools.

For memory isolation, consider application admission control, separate connection pools, appropriate session settings and workload-specific infrastructure.

In a high-criticality banking system, reporting on a separate database instance or suitable reporting replica may be preferable to allowing unrestricted analytical demand against the primary transactional server.

That choice must account for replication lag, reporting consistency and operational cost.

# **26. Memory capacity and concurrency calculations**

Capacity planning is one of the most valuable practical applications of this lesson.

## **26.1 General memory-budget model**

A simplified model is:

\\[ M\_{\text{total}} = M\_{\text{shared}} +M\_{\text{baseline sessions}} +M\_{\text{active workspaces}} +M\_{\text{maintenance}} +M\_{\text{other}} +M\_{\text{headroom}} \\]

The categories must be mutually exclusive within the chosen accounting model.

For example, do not add SQL Server's managed-memory total to its buffer-pool total if that managed-memory total already includes the buffer pool.

## **26.2 Example — PostgreSQL server**

Assume an effective memory limit of 128 GiB.

| Category                     | Modeled budget |
| ---------------------------- | -------------- |
| shared_buffers               | 32 GiB         |
| Backend baseline allocations | 8 GiB          |
| Active executor workspaces   | 24 GiB         |
| Maintenance                  | 8 GiB          |
| Other engine allocations     | 4 GiB          |
| OS cache and system use      | 36 GiB         |
| Additional headroom          | 16 GiB         |
| Total                        | 128 GiB        |

This is a planning scenario, not a recommended configuration for every PostgreSQL server.

OS page-cache memory is reclaimable to an extent, and actual allocations vary dynamically.

## **26.3 Concurrent workload classes**

Suppose the modeled available executor workspace is 16 GiB.

| Workload       | Concurrency | Average active workspace | Combined   |
| -------------- | ----------- | ------------------------ | ---------- |
| OLTP           | 100         | 4 MiB                    | 400 MiB    |
| Reporting      | 8           | 1 GiB                    | 8,192 MiB  |
| Reconciliation | 4           | 512 MiB                  | 2,048 MiB  |
| Total          | 112         | —                        | 10,640 MiB |

Approximately:

\\[ 10640/1024=10.39\text{ GiB} \\]

Remaining modeled capacity:

\\[ 16-10.39=5.61\text{ GiB} \\]

Average memory usage alone is not sufficient for safe sizing.

Peak overlap, memory-demand distribution and workload bursts must also be evaluated.

## **26.4 Interactive enterprise memory budget**

### **Concurrent database memory budget**

Effective server memory limit

**128 GiB**

Shared cache and fixed engine allocations

**64 GiB**

Connection baseline allocations

**8 GiB**

OS and safety reserve

**16 GiB**

Maintenance and other nonoverlapping allocations

**8 GiB**

Active OLTP requests

**100**

Workspace per OLTP request

**8 MiB**

Active reporting requests

**8**

Workspace per reporting request

**1024 MiB**

Shared cache / fixed engine

64.00 GiB

Connection baseline

8.00 GiB

OS and safety reserve

16.00 GiB

Maintenance

8.00 GiB

OLTP workspace

0.78 GiB

Reporting workspace

8.00 GiB

Combined modeled budget

# **104.78 GiB**

Unassigned headroom

# **23.22 GiB**

Scenario calculator, not an engine-specific hard memory bound. Enter nonoverlapping allocations and a conservative estimate of simultaneous active workspace demand.

## **26.5 Little's Law and grant occupancy**

Memory pressure depends not only on the amount of memory per query but also on how long each query retains it.

Under stable workload assumptions, Little's Law states:

\\[ L=\lambda W \\]

Where:

- \\(L\\) is average concurrency.
- \\(\lambda\\) is the arrival rate.
- \\(W\\) is average residence time.

For execution-workspace capacity, use the applicable grant-holding duration rather than necessarily the complete application response time.

Suppose:

```
Reporting arrival rate: 2 requests per second
Average grant-holding duration: 10 seconds
Workspace per request: 512 MiB
```

Average modeled grant holders:

\\[ L=2\times10=20 \\]

Average modeled reserved workspace:

\\[ 20\times512=10240\text{ MiB} \\]

10 GiB.

Now suppose query optimization reduces grant-holding duration to two seconds:

\\[ L=2\times2=4 \\]

\\[ 4\times512=2048\text{ MiB} \\]

The individual grant size is unchanged, but average workspace occupancy falls from 10 GiB to 2 GiB.

This demonstrates an important engineering principle:

**Reducing execution duration can reduce memory pressure even when the amount of memory granted per request remains identical.**

## **26.6 Interactive grant occupancy model**

### **Little's Law — workspace occupancy**

Request arrival rate

**2 / second**

Original grant-holding duration

**10 s**

Optimized grant-holding duration

**2 s**

Grant per request

**512 MiB**

Before

**10.00 GiB**

Average modeled grant holders: 20.0

After

**2.00 GiB**

Average modeled grant holders: 4.0Steady-state teaching model with identical grants and no admission limitation. Real admission queues and workload variation can change realized concurrency and residence time.

# **27. Cross-engine execution-plan investigation**

We will now combine memory, cardinality and temporary-storage evidence.

## **27.1 SQL Server plan investigation**

Query:

```
SELECT
    o.user_id,
    SUM(oi.quantity * oi.unit_price) AS revenue

FROM dbo.orders o

JOIN dbo.order_items oi
    ON oi.order_id = o.order_id

WHERE o.status = 'completed'

GROUP BY o.user_id

ORDER BY revenue DESC;
```

Illustrative plan:

```
Sort
    Actual rows: 4,000,000
    Estimated rows: 100,000
    Spill warning

  └─ Hash Match (Aggregate)
       Actual groups: 4,000,000
       Estimated groups: 100,000
       Spill warning

       └─ Hash Match (Inner Join)
            Actual rows: 105,000,000

            ├─ Orders access
            └─ Order Items access
```

Query-level memory information:

```
RequestedMemory: 131072 KB
GrantedMemory:   131072 KB
MaxUsedMemory:   130048 KB
```

Resource evidence:

```
CPU:                  95 seconds
Elapsed:             120 seconds
Logical reads:         8 million
Grant wait:            0 seconds
Temporary processing: substantial
```

Diagnosis:

The query was admitted immediately, so memory-grant waiting is not the main initial bottleneck.

It encountered large memory-consuming operators, substantial estimate errors and spill activity after execution began.

## **27.2 PostgreSQL plan investigation**

Equivalent logical query:

```
EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    o.user_id,
    SUM(oi.quantity * oi.unit_price) AS revenue

FROM orders o

JOIN order_items oi
    ON oi.order_id = o.order_id

WHERE o.status = 'completed'

GROUP BY o.user_id

ORDER BY revenue DESC;
```

Illustrative plan:

```
Sort
  Sort Key: (sum(...)) DESC
  Sort Method: external merge
  Disk: 262144kB

  -> HashAggregate
       Group Key: o.user_id
       Batches: 65
       Memory Usage: 65536kB
       Disk Usage: 4194304kB

       -> Hash Join
            Hash Cond: (oi.order_id = o.order_id)

            -> Seq Scan on order_items oi

            -> Hash
                 Batches: 128
                 Memory Usage: 65536kB

                 -> Seq Scan on orders o
```

This query contains multiple memory-intensive operations.

Increasing `work_mem` might benefit several nodes at once.

That is precisely why the change must be evaluated under representative concurrency rather than judged only by one execution.

## **27.3 MySQL plan investigation**

```
EXPLAIN ANALYZE
SELECT
    o.user_id,
    SUM(oi.quantity * oi.unit_price) AS revenue

FROM orders o

JOIN order_items oi
    ON oi.order_id = o.order_id

WHERE o.status = 'completed'

GROUP BY o.user_id

ORDER BY revenue DESC;
```

Illustrative tree:

```
-> Sort: revenue DESC

    -> Table scan on <temporary>

        -> Aggregate using temporary table

            -> Inner hash join

                -> Table scan on order_items

                -> Hash
                    -> Filter: status = 'completed'
                        -> Table scan on orders
```

The plan identifies relevant Sort, aggregation and Hash Join processing.

To establish disk use and memory consumption, correlate it with applicable:

```
Sort_merge_passes
Created_tmp_disk_tables
Performance Schema memory events
Statement-level temporary statistics
File I/O
Optimizer Trace filesort details
```

Do not assign exact spill byte counts to individual MySQL iterators without supporting instrumentation.

## **27.4 Cross-engine diagnostic workflow**

| Question                                        | Evidence                                                |
| ----------------------------------------------- | ------------------------------------------------------- |
| Is the query waiting to begin?                  | Admission, worker and current wait information          |
| Which operation retains data?                   | Physical execution-plan tree                            |
| How large is the retained population?           | Actual rows/groups and execution counts                 |
| Was memory sizing based on incorrect estimates? | Estimated versus actual cardinality                     |
| Is temporary processing occurring?              | Spill warnings, batches, counters and files             |
| Is temporary storage itself slow?               | File and OS I/O latency                                 |
| Would reducing row width help?                  | Output lists and actual retained columns                |
| Would removing an operation help more?          | Ordering, preaggregation and relational transformations |

# **28. Before-and-after memory optimization scenarios**

The following examples demonstrate different approaches to reducing memory consumption.

All performance figures are constructed examples rather than measured cross-engine benchmarks.

## **28.1 Scenario A — eliminate a large Sort**

Original query:

```
SELECT
    order_id,
    user_id,
    total_amount,
    created_at
FROM orders
WHERE status = 'completed'
ORDER BY created_at DESC, order_id DESC;
```

Assume 35 million orders qualify.

The baseline uses:

```
Scan
  |
Filter
  |
Sort
  |
Return rows
```

If the retained Sort representation is 64 bytes per record:

\\[ 35M\times64=2.24\text{ GB} \\]

Approximately 2.09 GiB of modeled raw Sort payload.

### **Structural correction**

SQL Server:

```
CREATE INDEX IX_orders_status_created
ON dbo.orders (
    status,
    created_at DESC,
    order_id DESC
)
INCLUDE (user_id, total_amount);
```

PostgreSQL:

```
CREATE INDEX ix_orders_status_created
ON orders (
    status,
    created_at DESC,
    order_id DESC
)
INCLUDE (user_id, total_amount);
```

MySQL:

```
CREATE INDEX idx_orders_status_created
ON orders (
    status,
    created_at DESC,
    order_id DESC,
    user_id,
    total_amount
);
```

Potential after-plan:

```
Ordered covering access
        |
Return rows
```

**Before**

Broad scan

Filter

External Sort

Output

Large Sort workspace and possible temporary I/O.

**After**

Ordered index access

Output

Potentially eliminates the separate Sort operation.

| Metric               | Before      | Potential after               |
| -------------------- | ----------- | ----------------------------- |
| Explicit Sort input  | 35M         | 0                             |
| Sort grant/workspace | Substantial | Not required for removed Sort |
| Sort temporary I/O   | 9 GiB       | 0                             |
| Illustrative elapsed | 90 s        | 32 s                          |

The query still returns 35 million records.

Network transfer and client result handling can remain major costs.

The new index also consumes storage and introduces write-maintenance overhead.

## **28.2 Scenario B — reduce retained row width**

Original query intentionally materializes wide order data:

```
WITH selected_orders AS MATERIALIZED
(
    SELECT *
    FROM orders
    WHERE status = 'completed'
)
SELECT
    user_id,
    SUM(total_amount)
FROM selected_orders
GROUP BY user_id;
```

The above uses PostgreSQL syntax.

The materialization boundary can retain columns that the final aggregation does not need.

Rewrite:

```
WITH selected_orders AS MATERIALIZED
(
    SELECT
        user_id,
        total_amount
    FROM orders
    WHERE status = 'completed'
)
SELECT
    user_id,
    SUM(total_amount)
FROM selected_orders
GROUP BY user_id;
```

Alternatively, remove the materialization boundary if it is not needed:

```
SELECT
    user_id,
    SUM(total_amount)
FROM orders
WHERE status = 'completed'
GROUP BY user_id;
```

Assume:

```
Original retained width: 240 bytes
Narrow retained width:    32 bytes
Intermediate rows:        35 million
```

Original payload:

\\[ 35M\times240=8.4\text{ GB} \\]

Narrow payload:

\\[ 35M\times32=1.12\text{ GB} \\]

Reduction:

\\[ 1-\frac{1.12}{8.4}=86.67\\% \\]

SQL Server and MySQL can benefit from similar projection-pruning principles when using actual materialized intermediates.

But merely replacing `SELECT *` inside a mergeable derived table may not change the plan if the optimizer already prunes the unused columns.

## **28.3 Scenario C — correct Hash Aggregate group estimation**

Suppose:

```
Estimated groups: 100,000
Actual groups:  4,000,000
Effective retained state: 96 bytes per group
```

Estimated state payload:

\\[ 100000\times96=9.6\text{ MB} \\]

Actual state payload:

\\[ 4M\times96=384\text{ MB} \\]

Q-error:

\\[ 4M/100000=40 \\]

Possible corrections:

| Engine     | Candidate investigation                                          |
| ---------- | ---------------------------------------------------------------- |
| SQL Server | Statistics, density, grouping expressions, parameter sensitivity |
| PostgreSQL | NDV statistics, applicable extended ndistinct statistics         |
| MySQL      | Composite index-prefix cardinalities and relevant statistics     |

For PostgreSQL, consider a query grouping by two dependent columns:

```
SELECT
    country_code,
    tier,
    COUNT(*)
FROM users
GROUP BY country_code, tier;
```

Applicable extended statistics:

```
CREATE STATISTICS st_users_country_tier
    (ndistinct)
ON country_code, tier
FROM users;

ANALYZE users;
```

Better group-count estimation can influence the selected aggregation strategy.

It does not guarantee that every memory-intensive aggregate becomes spill-free.

## **28.4 Scenario D — avoid excessive concurrent grants**

Suppose SQL Server has 8 GiB of modeled workspace capacity.

Ten reporting queries each request 2 GiB.

Maximum simultaneous full grants under the simple model:

\\[ 8192/2048=4 \\]

Six requests cannot receive their full grants simultaneously.

If an appropriate rewrite reduces each grant to 256 MiB:

\\[ 8192/256=32 \\]

All ten requests could fit under the simplified budget.

| Metric                            | Before | After      |
| --------------------------------- | ------ | ---------- |
| Query grant                       | 2 GiB  | 256 MiB    |
| Ten requests combined             | 20 GiB | 2.5 GiB    |
| Modeled capacity for these grants | 4      | 32         |
| Admission pressure                | High   | Much lower |

This improvement may primarily affect queued requests rather than the isolated runtime of one query.

## **28.5 Scenario E — choose targeted PostgreSQL workspace**

A monthly analytical report shows:

```
Sort Method: external merge
Disk: 1.2 GiB
Execution Time: 30 s
```

Baseline:

```
BEGIN;

SET LOCAL work_mem = '4MB';

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    user_id,
    SUM(total_amount) AS revenue
FROM orders
GROUP BY user_id
ORDER BY revenue DESC;

ROLLBACK;
```

Alternative:

```
BEGIN;

SET LOCAL work_mem = '128MB';

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    user_id,
    SUM(total_amount) AS revenue
FROM orders
GROUP BY user_id
ORDER BY revenue DESC;

ROLLBACK;
```

Potential result:

| Measurement             | 4 MiB | 128 MiB |
| ----------------------- | ----- | ------- |
| Hash Aggregate batches  | 129   | 9       |
| Sort temporary activity | High  | Reduced |
| Illustrative elapsed    | 30 s  | 9 s     |

This may be an acceptable improvement for a report that runs with controlled concurrency.

It does not establish that 128 MiB should become the global `work_mem` for every application connection.

## **28.6 Scenario F — MySQL temporary-table reduction**

Original:

```
SELECT
    p.category_id,
    COUNT(DISTINCT oi.product_id)
FROM order_items oi
JOIN products p
    ON p.product_id = oi.product_id
GROUP BY p.category_id;
```

An alternative is to reduce the sold-product population before joining:

```
WITH sold_products AS
(
    SELECT DISTINCT product_id
    FROM order_items
)
SELECT
    p.category_id,
    COUNT(*) AS products_sold
FROM sold_products sp
JOIN products p
    ON p.product_id = sp.product_id
GROUP BY p.category_id;
```

Assuming `products.product_id` is unique, the two queries can produce equivalent category-level distinct-product counts.

If order_items contains 150 million rows but only 500,000 distinct sold products:

\\[ 150M/500000=300 \\]

The transformed downstream join can receive up to 300 times fewer records.

The initial deduplication still requires work. A suitable ordered index on `order_items(product_id)` may make that work substantially more economical.

This is an example of reducing the memory problem through relational grain rather than increasing a buffer limit.

# **29. Complete six-table anchor-query memory investigation**

We will now combine the complete sequence of concepts from Lessons 01–11.

## **29.1 Original anchor query**

PostgreSQL syntax:

```
SELECT
    c.name AS category_name,

    COUNT(DISTINCT o.user_id)
        AS unique_buyers,

    SUM(oi.quantity * oi.unit_price)
        AS total_revenue,

    AVG(r.rating)
        AS avg_rating,

    COUNT(DISTINCT oi.product_id)
        AS products_sold

FROM order_items oi

JOIN orders o
    ON o.order_id = oi.order_id

JOIN users u
    ON u.user_id = o.user_id

JOIN products p
    ON p.product_id = oi.product_id

JOIN categories c
    ON c.category_id = p.category_id

JOIN reviews r
    ON r.product_id = oi.product_id

WHERE o.status = 'completed'
  AND o.created_at >= TIMESTAMP '2026-09-06 00:00:00'
  AND u.tier IN ('premium', 'enterprise')
  AND u.country_code IN ('SG', 'MY')
  AND p.is_published = TRUE

GROUP BY c.category_id, c.name

HAVING AVG(r.rating) > 4.0

ORDER BY total_revenue DESC, c.category_id

LIMIT 5;
```

We use a fixed cutoff for reproducible comparisons.

For SQL Server, use the corresponding `TOP (5)` syntax and `p.is_published = 1`. If `rating` is an integer, cast it to an appropriate decimal type before AVG to preserve the intended fractional-rating semantics.

MySQL can use `LIMIT 5` and its applicable temporal literal and Boolean comparison syntax.

## **29.2 Established row flow**

| Stage                | Estimated rows | Actual rows |
| -------------------- | -------------- | ----------- |
| Eligible users       | 300            | 150,000     |
| Eligible orders      | 1,200          | 600,000     |
| Eligible order items | 3,600          | 1,800,000   |
| Review join          | 36,000         | 72,000,000  |
| Category groups      | 500            | 3,500       |
| HAVING output        | 150            | 1,240       |
| Final result         | 5              | 5           |

The review-join cardinality error is:

\\[ 72M/36000=2000\times \\]

The final five-row result conceals a much larger memory and resource-processing problem.

## **29.3 Identify memory-consuming operators**

Potential operators include:

```
Hash Join:
    Build hash tables for filtered dimensions or facts.

Distinct processing:
    Deduplicate buyer and product identities.

Sort:
    Establish grouping or distinct-related ordering.

Hash Aggregate:
    Retain category and distinct aggregation state.

Top-N Sort:
    Rank final qualifying category groups.
```

The final top-five selection is likely much smaller than the preceding join and distinct-processing workload.

## **29.4 Raw intermediate payload**

Suppose the review-expanded relation retains an effective width of 96 bytes.

Estimated payload:

\\[ 36000\times96=3,456,000\text{ bytes} \\]

Approximately 3.30 MiB.

Actual payload:

\\[ 72M\times96=6,912,000,000\text{ bytes} \\]

Approximately 6.44 GiB.

This is a raw retained-record model, not a guaranteed Sort or Hash grant calculation.

Nevertheless, it demonstrates the magnitude of the workload mismatch.

## **29.5 External Sort consequences**

Assume a relevant Sort must process the complete review-expanded payload and has an effective run capacity of 256 MiB.

Number of modeled initial runs:

\\[ \left\lceil \frac{6,912,000,000}{256\times1024^2} \right\rceil=26 \\]

With a modeled merge fan-in of eight:

```
26 initial runs
   |
Merge pass 1
   |
4 runs
   |
Final merge
   |
Ordered output
```

Under the full-run-pass model:

\\[ 4\times6.44\approx25.75\text{ GiB} \\]

of cumulative temporary I/O.

The final result still contains just five categories.

## **29.6 Why exact DISTINCT is memory-intensive**

The query computes:

```
COUNT(DISTINCT o.user_id)
```

and:

```
COUNT(DISTINCT oi.product_id)
```

These are distinct within category grain.

A category may have many matching buyers and sold products.

The engine may need to sort, hash or otherwise deduplicate combinations such as:

```
(category_id, user_id)

(category_id, product_id)
```

The number of distinct states may differ dramatically from the number of final category groups.

Therefore:

```
3,500 final groups
```

does not imply that aggregation needs to retain only 3,500 small state records.

## **29.7 Mathematical factorization of review multiplicity**

The original query multiplies item revenue by the number of matching reviews.

It also weights average ratings according to the number of qualifying item rows per product.

As established in Lesson 09, we can factorize the original mathematics without generating every item-review pair.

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
    ON o.order_id = oi.order_id

JOIN users u
    ON u.user_id = o.user_id

JOIN products p
    ON p.product_id = oi.product_id

JOIN categories c
    ON c.category_id = p.category_id

JOIN review_stats rs
    ON rs.product_id = oi.product_id

WHERE o.status = 'completed'
  AND o.created_at >= TIMESTAMP '2026-09-06 00:00:00'
  AND u.tier IN ('premium', 'enterprise')
  AND u.country_code IN ('SG', 'MY')
  AND p.is_published = TRUE

GROUP BY c.category_id, c.name

HAVING
    SUM(rs.rating_sum)
        / NULLIF(SUM(rs.rating_count), 0) > 4.0

ORDER BY total_revenue DESC, c.category_id

LIMIT 5;
```

This is PostgreSQL-compatible teaching SQL. Adapt temporal syntax, count return types and decimal precision/scale to the target engine.

Validate overflow behavior, NULL handling and numerical equivalence before production deployment.

The factorized query intentionally retains the original's review-weighted mathematics, including the original INNER JOIN exclusion of products without reviews.

## **29.8 Compare intermediate data movement**

### **Original versus factorized memory workload**

Original item-review join

**72M rows**

Join to review summaries

**1.8M rows**

Original modeled payload at 96 bytes

# **6.44 GiB**

Factorized modeled payload at 112 bytes

# **192.26 MiB**

The factorized row is modeled as slightly wider to carry review-summary state, yet the downstream payload is substantially smaller. Review aggregation has its own additional resource cost.

Factorized payload:

\\[ 1.8M\times112=201,600,000\text{ bytes} \\]

Approximately 192.26 MiB.

Payload reduction factor:

\\[ \frac{72M\times96}{1.8M\times112} \approx34.29 \\]

The row-count reduction is 40 times, while the modeled byte reduction is approximately 34.29 times.

This illustrates why both cardinality and retained width matter.

## **29.9 Impact on external sorting**

With a hypothetical effective run capacity of 256 MiB:

| Representation | Sortable payload | Modeled initial runs |
| -------------- | ---------------- | -------------------- |
| Original       | 6.44 GiB         | 26                   |
| Factorized     | 192.26 MiB       | 1                    |

Under the simplified model, the factorized downstream Sort may fit entirely in memory.

Actual workspace requirements include additional structures, and exact DISTINCT processing may use more than one operation.

The review-summary construction can also spill if it is itself memory-intensive.

The critical point is that we have removed a major source of downstream amplification rather than simply granted more memory to the original workload.

## **29.10 Correct the business semantics separately**

For an actual business report, revenue generally should not be multiplied by review count.

A business-corrected architecture should aggregate independently:

```
Eligible sales
    ├─ Category revenue
    ├─ Distinct category buyers
    └─ Distinct sold products

Reviews for the intended sold-product population
    └─ Category rating metric

Combine category-level results
```

The precise rating definition matters.

Review-weighted average, product-weighted average and sales-weighted average are different metrics.

Do not silently replace one with another.

## **29.11 Complete optimization progression**

| Variant | Primary change                 | Illustrative elapsed | Illustrative temporary I/O |
| ------- | ------------------------------ | -------------------- | -------------------------- |
| A       | Original, poor estimates       | 180 s                | 48 GiB                     |
| B       | Improved cardinality estimates | 70 s                 | 20 GiB                     |
| C       | Improved workspace sizing      | 48 s                 | 8 GiB                      |
| D       | Review factorization           | 15 s                 | 2 GiB                      |
| E       | Combined structural tuning     | 6 s                  | 0.3 GiB                    |

Elapsed duration

0 s50 s100 s150 s200 sABCDE

Temporary I/O

0 GiB15 GiB30 GiB45 GiB60 GiBABCDE

Constructed optimization progression, not measured database execution results. Variants A–E are intended to retain the same original mathematical result.

The modeled runtime improvement is 30 times.

The more important lesson is that the workload becomes less demanding on shared resources.

That can improve concurrent transactions, reduce temporary-storage requirements and make the overall database platform more stable.

# **30. Practical laboratories**

These laboratories are designed to reproduce memory-management behavior using SQL Server, PostgreSQL and MySQL.

There is no knowledge assessment.

Use disposable databases with sufficient storage and conservative concurrency. Start with smaller datasets when using a laptop or container. The laboratories deliberately create inefficient operations, large intermediates and potential temporary-file activity.

## **30.1 Dedicated laboratory dataset**

We will create one million records with a wide payload, many distinct keys and deliberately uneven key distributions.

```
CREATE TABLE lab_memory_orders
(
    order_id BIGINT NOT NULL PRIMARY KEY,
    customer_id INT NOT NULL,
    status VARCHAR(20) NOT NULL,
    amount DECIMAL(14,2) NOT NULL,
    created_at DATE NOT NULL,
    payload VARCHAR(200) NOT NULL
);
```

Expected distribution:

| Attribute            | Value          |
| -------------------- | -------------- |
| Total records        | 1,000,000      |
| Distinct customers   | 100,000        |
| Records per customer | 10             |
| Completed orders     | 700,000        |
| Pending orders       | 300,000        |
| Distinct amounts     | 10,000         |
| Payload length       | 200 characters |

Because customer and status values are both generated from modular arithmetic, they are correlated. This is intentional for selected estimation experiments.

### **PostgreSQL generator**

```
INSERT INTO lab_memory_orders
SELECT
    n,

    1 + (n % 100000),

    CASE
        WHEN n % 10 < 7
        THEN 'completed'
        ELSE 'pending'
    END,

    (n % 10000) / 10.0,

    DATE '2026-01-01' + (n % 300),

    REPEAT(MD5(n::text), 6) || 'abcdefgh'

FROM generate_series(1, 1000000) AS g(n);

ANALYZE lab_memory_orders;
```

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
INSERT INTO dbo.lab_memory_orders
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
        CAST(n % 300 AS INT),
        CAST('2026-01-01' AS DATE)
    ),

    REPLICATE(
        CONVERT(
            VARCHAR(32),
            HASHBYTES('MD5', CONVERT(VARCHAR(20), n)),
            2
        ),
        6
    ) + 'abcdefgh'

FROM numbers;

UPDATE STATISTICS dbo.lab_memory_orders
WITH FULLSCAN;
```

### **MySQL generator**

```
INSERT INTO lab_memory_orders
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
        '2026-01-01',
        INTERVAL (MOD(n, 300)) DAY
    ),

    CONCAT(
        REPEAT(MD5(CAST(n AS CHAR)), 6),
        'abcdefgh'
    )

FROM numbers;

ANALYZE TABLE lab_memory_orders;
```

The MD5 operation is used only to generate deterministic laboratory payloads, not for password hashing or cryptographic security.

The payload consists of repeated hash text, so compression-enabled environments may still compress it substantially. Measure actual physical size instead of assuming every logical character consumes a separate byte of storage.

## **30.2 Verify the dataset**

```
SELECT COUNT(*) AS total_rows
FROM lab_memory_orders;

SELECT
    COUNT(DISTINCT customer_id)
        AS distinct_customers
FROM lab_memory_orders;

SELECT
    status,
    COUNT(*) AS records
FROM lab_memory_orders
GROUP BY status;

SELECT
    MIN(amount) AS min_amount,
    MAX(amount) AS max_amount,
    SUM(amount) AS total_amount
FROM lab_memory_orders;
```

Expected results:

| Measurement        | Value          |
| ------------------ | -------------- |
| Total rows         | 1,000,000      |
| Distinct customers | 100,000        |
| Completed          | 700,000        |
| Pending            | 300,000        |
| Minimum amount     | 0.00           |
| Maximum amount     | 999.90         |
| Total amount       | 499,950,000.00 |

The counts and amount totals are derived from the generator logic.

## **Laboratory 01 — SQL Server memory-clerk inventory**

**Objective:** Understand major engine memory consumers.

```
SELECT TOP (30)
    type,
    SUM(pages_kb) / 1024.0 AS allocated_mib
FROM sys.dm_os_memory_clerks
GROUP BY type
ORDER BY allocated_mib DESC;
```

Capture the inventory while the instance is relatively idle.

Execute a representative Sort or Hash query and observe the applicable clerk activity from another session.

Record:

| Clerk             | Idle snapshot | Active snapshot | Difference |
| ----------------- | ------------- | --------------- | ---------- |
| SQLBUFFERPOOL     |               |                 |            |
| SQLQUERYEXEC      |               |                 |            |
| SQLQERESERVATIONS |               |                 |            |
| SQLCP             |               |                 |            |
| SQLOPTIMIZER      |               |                 |            |

The query may finish before a manual snapshot is collected. Use a sufficiently long-running but safe laboratory operation or appropriate monitoring instrumentation.

## **Laboratory 02 — SQL Server page-cache behavior**

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT SUM(amount)
FROM dbo.lab_memory_orders;

SELECT SUM(amount)
FROM dbo.lab_memory_orders;

SET STATISTICS TIME OFF;
SET STATISTICS IO OFF;
```

Record:

| Measurement      | First execution | Second execution |
| ---------------- | --------------- | ---------------- |
| Logical reads    |                 |                  |
| Physical reads   |                 |                  |
| Read-ahead reads |                 |                  |
| CPU              |                 |                  |
| Elapsed          |                 |                  |

The second execution may benefit from cache residency.

However, the initial dataset creation may already have populated the buffer pool.

Do not clear the server's data cache simply to manufacture a cold-cache benchmark.

A valid experiment can observe natural cache state without disrupting unrelated workloads.

## **Laboratory 03 — PostgreSQL shared-buffer activity**

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT SUM(amount)
FROM lab_memory_orders;
```

Repeat the same statement.

Compare:

```
Shared hit blocks
Shared read blocks
I/O timings, when enabled
Workers planned and launched
Execution time
```

Then inspect:

```
SELECT
    backend_type,
    object,
    context,
    reads,
    read_bytes,
    hits,
    evictions
FROM pg_stat_io;
```

The example targets PostgreSQL 18.

Use counter deltas rather than cumulative values alone.

Expected learning outcome: a PostgreSQL shared-buffer read does not necessarily imply a storage-device read.

## **Laboratory 04 — PostgreSQL memory contexts**

Inspect:

```
SELECT
    name,
    level,
    type,
    total_bytes,
    free_bytes,
    used_bytes
FROM pg_backend_memory_contexts
ORDER BY total_bytes DESC
LIMIT 20;
```

Prepare a statement:

```
PREPARE lab_context_query(INT) AS
SELECT SUM(amount)
FROM lab_memory_orders
WHERE customer_id = $1;
```

Execute:

```
EXECUTE lab_context_query(100);
```

Inspect memory contexts again.

Then:

```
DEALLOCATE lab_context_query;
```

Observe relevant changes.

For active executor allocations, use a second authorized session and `pg_log_backend_memory_contexts` while a sufficiently long query is running.

The current backend's post-execution context snapshot may not retain the peak Sort or Hash workspace.

## **Laboratory 05 — MySQL InnoDB buffer pool**

Capture:

```
SHOW GLOBAL STATUS
LIKE 'Innodb_buffer_pool_read%';
```

Execute:

```
SELECT SUM(amount)
FROM lab_memory_orders;
```

Repeat the status capture and calculate deltas.

Then repeat the query.

Record:

| Metric               | First execution interval | Second execution interval |
| -------------------- | ------------------------ | ------------------------- |
| Read requests        |                          |                           |
| Buffer-pool reads    |                          |                           |
| Modeled hit fraction |                          |                           |
| Elapsed time         |                          |                           |

Global status counters include other sessions' activity.

Use a quiet laboratory instance when attributing differences to one statement.

## **Laboratory 06 — SQL Server memory grant and Sort spill**

Use a query that requires sorting the wide payload:

```
SET STATISTICS XML ON;
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT
    order_id,
    customer_id,
    amount,
    payload
FROM dbo.lab_memory_orders
ORDER BY amount, order_id
OPTION (MAXDOP 1);

SET STATISTICS TIME OFF;
SET STATISTICS IO OFF;
SET STATISTICS XML OFF;
```

Capture:

```
Estimated rows
Actual rows
Estimated row size
Requested memory
Granted memory
Maximum used memory
Sort warnings
```

Then test a constrained grant in the disposable database:

```
SELECT
    order_id,
    customer_id,
    amount,
    payload
FROM dbo.lab_memory_orders
ORDER BY amount, order_id
OPTION (
    MAXDOP 1,
    MAX_GRANT_PERCENT = 1
);
```

The constrained query may spill, receive its required minimum under applicable rules, or behave differently depending on the available workspace and resource configuration.

Do not assume that 1% represents a particular number of megabytes without inspecting the actual grant.

Use consistent result consumption when comparing durations.

## **Laboratory 07 — PostgreSQL external merge Sort**

First execute with a small workspace:

```
BEGIN;

SET LOCAL max_parallel_workers_per_gather = 0;
SET LOCAL work_mem = '1MB';

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    order_id,
    customer_id,
    amount,
    payload
FROM lab_memory_orders
ORDER BY amount, order_id;

ROLLBACK;
```

Repeat with:

```
SET LOCAL work_mem = '64MB';
```

Then test:

```
SET LOCAL work_mem = '256MB';
```

Place each setting and the same target query inside its own transaction.

Record:

| work_mem | Sort method | Disk footprint | Temp read blocks | Temp written blocks | Elapsed |
| -------- | ----------- | -------------- | ---------------- | ------------------- | ------- |
| 1 MiB    |             |                |                  |                     |         |
| 64 MiB   |             |                |                  |                     |         |
| 256 MiB  |             |                |                  |                     |         |

A wide one-million-row Sort may still spill at 256 MiB because its in-memory representation includes overhead.

That is a valid outcome.

## **Laboratory 08 — MySQL filesort memory**

Save the current setting:

```
SET @old_sort = @@SESSION.sort_buffer_size;

SET SESSION sort_buffer_size = 262144;
```

Capture Sort counters:

```
SHOW SESSION STATUS LIKE 'Sort%';
```

Execute:

```
EXPLAIN ANALYZE
SELECT
    order_id,
    customer_id,
    amount,
    payload
FROM lab_memory_orders
ORDER BY amount, order_id;
```

Capture the counters again.

Repeat with:

```
SET SESSION sort_buffer_size = 16777216;
```

Restore:

```
SET SESSION sort_buffer_size = @old_sort;
```

Compare the change in Sort merge passes and measured execution time.

Use Optimizer Trace where applicable to investigate additional filesort details.

## **Laboratory 09 — Projection width and Sort workspace**

Compare:

```
SELECT
    order_id,
    amount,
    payload
FROM lab_memory_orders
ORDER BY amount, order_id;
```

With:

```
SELECT
    order_id,
    amount
FROM lab_memory_orders
ORDER BY amount, order_id;
```

The second query intentionally returns fewer columns.

Both process the same input population and ordering keys, but they are not identical output contracts.

This experiment isolates the effect of retained projection requirements.

| Measurement         | Wide projection | Narrow projection |
| ------------------- | --------------- | ----------------- |
| Input rows          | 1M              | 1M                |
| Output columns      | 3               | 2                 |
| Estimated row width |                 |                   |
| Sort workspace      |                 |                   |
| Temporary I/O       |                 |                   |
| Elapsed             |                 |                   |

Some engines can use row-locator-based Sort representations that reduce the difference between these cases.

Inspect the actual implementation instead of assuming a proportional memory reduction.

## **Laboratory 10 — Eliminate the Sort with an index**

After completing the Sort-spill experiments, create a suitable ordered index.

SQL Server and PostgreSQL:

```
CREATE INDEX idx_lab_memory_amount_order
ON lab_memory_orders (amount, order_id)
INCLUDE (customer_id);
```

MySQL:

```
CREATE INDEX idx_lab_memory_amount_order
ON lab_memory_orders (
    amount,
    order_id,
    customer_id
);
```

Target:

```
SELECT
    order_id,
    customer_id,
    amount
FROM lab_memory_orders
ORDER BY amount, order_id;
```

Capture the actual plan before and after creating the index.

Expected learning outcome: ordered covering access can avoid explicit sorting, thereby eliminating the removed Sort's memory requirement.

The optimizer is still free to choose a different strategy.

## **Laboratory 11 — Build a controlled Hash Join dataset**

Create a second relation without an index on the join key:

```
CREATE TABLE lab_hash_build
(
    id INT NOT NULL PRIMARY KEY,
    customer_id INT NOT NULL,
    weight DECIMAL(12,2) NOT NULL
);
```

Populate one record per distinct customer:

```
INSERT INTO lab_hash_build
SELECT
    customer_id,
    customer_id,
    CAST(customer_id % 100 AS DECIMAL(12,2))

FROM
(
    SELECT DISTINCT customer_id
    FROM lab_memory_orders
) AS d;
```

Expected build-side population: 100,000 rows.

Refresh statistics using the appropriate engine.

Target:

```
SELECT
    SUM(o.amount * b.weight)

FROM lab_memory_orders o

JOIN lab_hash_build b
    ON b.customer_id = o.customer_id;
```

Expected joined cardinality: one million rows, because the generator creates exactly one matching build record per customer.

The query's final output is one aggregate record.

## **Laboratory 12 — PostgreSQL Hash Join batching**

Use the previous two relations.

```
BEGIN;

SET LOCAL max_parallel_workers_per_gather = 0;
SET LOCAL enable_mergejoin = off;
SET LOCAL enable_nestloop = off;

SET LOCAL work_mem = '1MB';
SET LOCAL hash_mem_multiplier = 1.0;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    SUM(o.amount * b.weight)
FROM lab_memory_orders o
JOIN lab_hash_build b
    ON b.customer_id = o.customer_id;

ROLLBACK;
```

Repeat using 32 MiB of `work_mem`.

Record:

| Metric                   | Small workspace | Larger workspace |
| ------------------------ | --------------- | ---------------- |
| Hash build rows          |                 |                  |
| Buckets                  |                 |                  |
| Batches                  |                 |                  |
| Memory Usage             |                 |                  |
| Temp blocks read/written |                 |                  |
| Elapsed                  |                 |                  |

The planner settings are laboratory controls. Do not disable alternative join algorithms globally.

## **Laboratory 13 — SQL Server Hash Join spill**

```
SET STATISTICS XML ON;
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT
    SUM(o.amount * b.weight)

FROM dbo.lab_memory_orders o

JOIN dbo.lab_hash_build b
    ON b.customer_id = o.customer_id

OPTION (
    HASH JOIN,
    MAXDOP 1
);

SET STATISTICS TIME OFF;
SET STATISTICS IO OFF;
SET STATISTICS XML OFF;
```

Repeat with an applicable constrained memory-grant hint.

Inspect actual build rows, memory grant, spill warnings and tempdb activity.

If the build relation fits within available workspace, enlarge it carefully in a separate laboratory copy rather than consuming uncontrolled amounts of memory.

## **Laboratory 14 — MySQL Hash Join disk processing**

```
SET @old_join = @@SESSION.join_buffer_size;

SET SESSION join_buffer_size = 262144;
```

Run:

```
EXPLAIN ANALYZE
SELECT
    SUM(o.amount * b.weight)
FROM lab_memory_orders o
JOIN lab_hash_build b
    ON b.customer_id = o.customer_id;
```

Confirm that the selected plan actually uses a Hash Join.

Repeat with:

```
SET SESSION join_buffer_size = 16777216;
```

Restore:

```
SET SESSION join_buffer_size = @old_join;
```

Compare actual iterator timing, applicable memory instrumentation and file activity.

If the optimizer selects another join strategy, investigate the available physical access paths rather than claiming the Hash Join experiment succeeded.

## **Laboratory 15 — Hash Aggregate group cardinality**

Compare two aggregation workloads.

Query A:

```
SELECT
    status,
    SUM(amount)
FROM lab_memory_orders
GROUP BY status;
```

Query B:

```
SELECT
    customer_id,
    SUM(amount)
FROM lab_memory_orders
GROUP BY customer_id;
```

Expected group counts:

| Query | Groups  |
| ----- | ------- |
| A     | 2       |
| B     | 100,000 |

Both read the same logical table population.

However, if a Hash Aggregate is selected, Query B must manage far more distinct groups.

Compare:

```
Estimated groups
Actual groups
Aggregation algorithm
Hash workspace
Temporary activity
CPU and elapsed
```

This experiment demonstrates why input cardinality alone is insufficient for memory sizing.

## **Laboratory 16 — SQL Server tempdb user versus internal objects**

Capture tempdb file-space statistics.

Then:

```
SELECT
    order_id,
    customer_id,
    amount,
    payload
INTO #lab_memory_copy
FROM dbo.lab_memory_orders
WHERE order_id <= 100000;
```

Inspect:

```
SELECT *
FROM tempdb.sys.dm_db_session_space_usage
WHERE session_id = @@SPID;
```

Execute an applicable Sort against the temporary table:

```
SELECT
    order_id,
    payload
FROM #lab_memory_copy
ORDER BY payload, order_id;
```

From another session, observe task-level tempdb activity while the Sort is active.

Cleanup:

```
DROP TABLE #lab_memory_copy;
```

Expected learning outcome: explicit temporary-table allocation and internal operator workspace belong to different accounting categories.

## **Laboratory 17 — PostgreSQL temporary relation versus temporary files**

```
CREATE TEMP TABLE lab_local_buffers AS
SELECT *
FROM lab_memory_orders
WHERE order_id <= 100000;

ANALYZE lab_local_buffers;
```

Execute:

```
BEGIN;

SET LOCAL work_mem = '1MB';

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    order_id,
    payload
FROM lab_local_buffers
ORDER BY payload, order_id;

ROLLBACK;
```

Inspect:

```
Buffers: local ...
Buffers: temp ...
Sort Method: ...
```

The local-buffer counters describe applicable temporary-relation page accesses.

The temp counters describe applicable executor temporary-file activity.

Cleanup:

```
DROP TABLE lab_local_buffers;
```

## **Laboratory 18 — MySQL internal temporary-table conversion**

Save:

```
SET @old_tmp_size = @@SESSION.tmp_table_size;

SET SESSION tmp_table_size = 1048576;
```

Use a derived aggregation that requires an applicable materialized result:

```
EXPLAIN ANALYZE
SELECT
    SUM(t.revenue)
FROM
(
    SELECT
        customer_id,
        payload,
        SUM(amount) AS revenue
    FROM lab_memory_orders
    GROUP BY customer_id, payload
) AS t;
```

Capture `Created_tmp_tables` and `Created_tmp_disk_tables` before and after the execution.

Repeat with:

```
SET SESSION tmp_table_size = 33554432;
```

Restore:

```
SET SESSION tmp_table_size = @old_tmp_size;
```

The result size may remain larger than both limits.

A disk-backed temporary table in both experiments is a valid outcome.

The applicable shared TempTable memory configuration also affects the transition.

## **Laboratory 19 — Parallel workspace comparison**

Use the customer-level aggregation:

```
SELECT
    customer_id,
    SUM(amount)
FROM lab_memory_orders
GROUP BY customer_id;
```

For SQL Server, compare:

```
OPTION (MAXDOP 1);
```

and:

```
OPTION (MAXDOP 4);
```

For PostgreSQL, compare transaction-local settings:

```
SET LOCAL max_parallel_workers_per_gather = 0;
```

and:

```
SET LOCAL max_parallel_workers_per_gather = 4;
```

Capture actual worker usage, execution time, available workspace evidence and temporary activity.

MySQL 8.4 ordinary InnoDB query execution does not expose an equivalent general MAXDOP control, so do not fabricate a directly comparable experiment.

## **Laboratory 20 — Controlled concurrent memory demand**

This laboratory is particularly useful for learning the difference between isolated-query performance and concurrent workload performance.

Use only an isolated database environment.

Start with two sessions executing a representative memory-consuming query. Increase to four sessions only if there is adequate memory and temporary-storage headroom.

Use a suitable client timeout or cancellation mechanism to bound each experiment.

Record:

| Metric                           | One session | Two sessions | Four sessions |
| -------------------------------- | ----------- | ------------ | ------------- |
| Per-query elapsed                |             |              |               |
| Completed queries/sec            |             |              |               |
| Active memory grants/workspaces  |             |              |               |
| Grant waiting, where applicable  |             |              |               |
| Temporary I/O                    |             |              |               |
| Operating system memory pressure |             |              |               |

Do not deliberately exhaust server memory.

The goal is to observe how additional concurrency changes admission, workspace and execution efficiency under safe operating conditions.

## **Laboratory 21 — Distinguish tempdb allocation from temporary I/O**

SQL Server:

1. Capture `sys.dm_io_virtual_file_stats` for tempdb.
2. Capture task-space usage and applicable wait information.
3. Execute a controlled spilling Sort.
4. Capture the same metrics again.
5. Compare net allocation, cumulative I/O and latency.

A query can allocate and deallocate many temporary pages without retaining the same peak space for its entire execution.

Similarly, an external Sort can read and rewrite temporary pages repeatedly.

Do not interpret one allocation counter as a complete temporary-I/O measurement.

## **Laboratory 22 — Full anchor-query memory investigation**

Use the established six-table database and fixed reporting cutoff.

Compare:

| Variant | Main change                              |
| ------- | ---------------------------------------- |
| A       | Original query, original physical design |
| B       | Improved cardinality statistics          |
| C       | Parameter-sensitive plan correction      |
| D       | Targeted workspace adjustment            |
| E       | Narrower retained intermediate           |
| F       | Review multiplicity factorization        |
| G       | Combined optimization                    |

For equivalent-result variants, verify the original mathematical output before comparing performance.

Capture a separate business-corrected variant only after defining the required metrics.

For every execution record:

```
Database version and configuration
Actual execution-plan tree
Estimated and actual cardinalities
Actual group counts
Estimated or measured retained width
Sort method and workspace
Hash build-side population
Hash batches or spill warnings
Query grant, where applicable
Maximum used memory
Temporary allocation
Temporary read/write volume
Parallel participants
CPU and elapsed time
Relevant waits
Logical and physical read evidence
Result correctness
```

Run repeated executions and comparable concurrency tests.

This is the complete integration exercise for Lessons 01–11.

## **Laboratory progress tracker**

### **Lesson 11 practical laboratories**

0 / 22 completed

01 — SQL Server memory-clerk inventory

02 — SQL Server page-cache behavior

03 — PostgreSQL shared-buffer activity

04 — PostgreSQL memory contexts

05 — MySQL InnoDB buffer pool

06 — SQL Server Sort and memory grant

07 — PostgreSQL external merge Sort

08 — MySQL filesort

09 — Projection width

10 — Eliminate Sort with ordered index

11 — Build Hash Join dataset

12 — PostgreSQL Hash batching

13 — SQL Server Hash spill

14 — MySQL Hash Join processing

15 — Hash Aggregate group cardinality

16 — SQL Server tempdb object accounting

17 — PostgreSQL local versus temp buffers

18 — MySQL internal temporary tables

19 — Parallel workspace comparison

20 — Controlled concurrent demand

21 — Tempdb allocation versus I/O

22 — Full six-table memory investigation

&#x20;Copy laboratory checklist

# **31. Production memory troubleshooting framework**

## **31.1 Universal memory investigation workflow**

When a production database becomes slow, investigate the resource architecture systematically.

**1**

**Establish the affected workload**

Identify slow queries, parameter distributions, concurrency, time window and service objectives.

**2**

**Check operating system memory**

Inspect available memory, paging, effective container limits and other process consumption.

**3**

**Identify engine memory ownership**

Inspect SQL Server memory clerks, PostgreSQL memory contexts or MySQL instrumented allocations.

**4**

**Distinguish admission from execution**

Determine whether queries are waiting for resources or have already started processing.

**5**

**Capture actual execution plans**

Locate Sorts, Hashes, materialization, distinct processing and other retained intermediates.

**6**

**Investigate cardinality and width**

Compare estimated and actual rows, groups, retained payload and execution counts.

**7**

**Identify temporary-storage activity**

Inspect spill warnings, hash batches, temporary counters, file allocations and I/O.

**8**

**Identify the structural root cause**

Look for excessive joins, incorrect grain, missing ordering, poor access paths or unsuitable cached plans.

**9**

**Apply the targeted correction**

Reduce required work, improve estimates, adjust appropriate workspace or control concurrency.

**10**

**Validate workload-wide behavior**

Measure throughput, latency percentiles, CPU, memory, physical I/O and temporary storage under representative load.

## **31.2 Memory bottleneck decision tree**

## **31.3 Root-cause decision matrix**

| Observation                                | Likely investigation                            | Candidate correction                                     |
| ------------------------------------------ | ----------------------------------------------- | -------------------------------------------------------- |
| High memory usage, no pressure             | Normal cache residency                          | No immediate change                                      |
| High OS paging activity                    | Physical memory oversubscription                | Reduce consumption or increase capacity                  |
| SQL Server RESOURCE_SEMAPHORE              | Workspace admission                             | Reduce grants, query work or concurrency                 |
| RESOURCE_SEMAPHORE_QUERY_COMPILE           | Compilation resources                           | Improve plan reuse and compilation behavior              |
| Grant much larger than usage               | Overestimation or unsuitable grant              | Statistics, plan variants, feedback                      |
| Grant exhausted with spills                | Undergrant or large actual work                 | Reduce input or improve sizing                           |
| PostgreSQL external merge Sort             | Sort workspace insufficient                     | Remove Sort, narrow input or adjust local work_mem       |
| PostgreSQL Hash Batches increases          | Partitioned hash processing                     | Improve estimates, reduce build size or adjust workspace |
| PostgreSQL many backend allocations        | Private memory concurrency                      | Pooling and targeted memory limits                       |
| MySQL high Sort merge passes               | Filesort workspace pressure                     | Ordered access or controlled buffer tuning               |
| MySQL internal disk temporary tables       | Intermediate relation exceeds applicable limits | Reduce materialization or tune relevant limits           |
| InnoDB buffer-pool misses increase         | Working-set change or access amplification      | Improve physical access and cache sizing                 |
| tempdb internal objects grow               | Sort/Hash/Spool processing                      | Locate responsible execution operators                   |
| tempdb version store grows                 | Version cleanup dependencies                    | Investigate transactions and isolation                   |
| tempdb PAGELATCH waits                     | In-memory synchronization contention            | Identify hot pages and allocation pattern                |
| High temporary I/O latency                 | Storage bottleneck                              | Reduce spills or improve measured storage capacity       |
| Large memory usage with accurate estimates | Inherently expensive relational operation       | Rewrite or preaggregate                                  |
| One query fast, concurrency poor           | Resource occupancy or workload saturation       | Control admission and resource consumption               |

## **31.4 Memory optimization anti-patterns**

| Anti-pattern                                         | Why it is problematic                                      |
| ---------------------------------------------------- | ---------------------------------------------------------- |
| Increase SQL Server max memory to all physical RAM   | Leaves insufficient capacity for other allocations and OS  |
| Treat free memory as the only health metric          | Ignores beneficial cache residency                         |
| Globally increase work_mem for one report            | Multiplies exposure across operations and workers          |
| Increase every MySQL connection buffer               | Can create severe aggregate memory demand                  |
| Treat a 99% cache hit rate as proof of health        | Hides absolute misses and excessive logical work           |
| Treat filesort as proof of disk spilling             | Confuses sorting strategy with actual storage use          |
| Treat PostgreSQL shared read as SSD I/O              | Ignores the operating system page cache                    |
| Add tempdb files without identifying wait resources  | May not address the actual contention                      |
| Shrink tempdb repeatedly                             | Causes avoidable future growth and operational overhead    |
| Flush caches to fix ordinary performance incidents   | Destroys useful state and can trigger additional work      |
| Force every query to avoid Hash Join                 | Can replace efficient bulk processing with repeated access |
| Increase memory grants without concurrency testing   | Can worsen admission pressure                              |
| Assume all parallel workers share the same workspace | Underestimates applicable memory multiplication            |
| Ignore long-running transactions                     | Can prolong version-store retention                        |
| Tune only the final output cardinality               | Ignores enormous intermediate workloads                    |

# **32. Lesson 11 reference cheat sheet**

## **32.1 Cross-engine memory architecture**

| Concept                      | SQL Server                        | PostgreSQL 18                               | MySQL 8.4                                   |
| ---------------------------- | --------------------------------- | ------------------------------------------- | ------------------------------------------- |
| Default/common page size     | 8 KiB                             | 8 KiB                                       | 16 KiB                                      |
| Main data cache              | Buffer pool                       | shared_buffers                              | InnoDB buffer pool                          |
| OS page-cache relationship   | Deployment and I/O-path dependent | Important in typical buffered I/O           | Deployment and flush-method dependent       |
| Memory ownership diagnostics | Memory clerks                     | Memory contexts                             | Performance Schema instruments              |
| Shared plan cache            | Yes                               | No direct equivalent                        | No direct equivalent                        |
| Query workspace admission    | Resource semaphores               | No direct equivalent                        | No direct equivalent                        |
| Sort workspace sizing        | Query memory grant                | work_mem                                    | sort_buffer_size                            |
| Hash workspace sizing        | Query memory grant                | work_mem × hash_mem_multiplier              | Applicable join_buffer_size                 |
| Temporary storage            | tempdb                            | Temp files and relations                    | TempTable, InnoDB and other temporary files |
| Adaptive memory feedback     | Yes, applicable IQP features      | No direct core equivalent                   | No direct equivalent                        |
| Workload memory governance   | Resource Governor                 | Role/session settings and external controls | Session settings and external controls      |
| Spill investigation          | Actual Showplan and DMVs          | EXPLAIN ANALYZE BUFFERS                     | Actual iterators, counters and trace        |

## **32.2 Essential mathematical formulas**

| Concept                               | Formula                                       |
| ------------------------------------- | --------------------------------------------- |
| Approximate records per page          | Usable page bytes / effective record width    |
| Cached page volume                    | Page count × page size                        |
| Logical access equivalent volume      | Logical page requests × page size             |
| Shared-buffer hit fraction            | Hits / (hits + reads)                         |
| InnoDB modeled hit fraction           | 1 − buffer-pool reads / read requests         |
| Raw Sort payload                      | Input rows × retained width                   |
| Raw Hash Join payload                 | Build rows × retained entry width             |
| Hash Aggregate state                  | Distinct groups × state width                 |
| PostgreSQL hash limit                 | work_mem × hash_mem_multiplier                |
| Initial modeled Sort runs             | Ceiling(input bytes / effective run capacity) |
| Modeled merge levels                  | Ceiling(log base fan-in of run count)         |
| Full-pass external Sort temporary I/O | 2 × input volume × merge levels               |
| Full-partition Hash temporary I/O     | 2 × spilled build and probe volume            |
| Memory grant utilization              | Maximum used / granted workspace              |
| Workspace concurrency model           | Available budget / grant per request          |
| Concurrent independent workspace      | Sum of active operation allocations           |
| Average concurrent requests           | Arrival rate × average residence time         |
| Interval average I/O latency          | Change in stall time / change in I/O count    |

These formulas are useful for reasoning and capacity modeling.

They are not complete implementation formulas for the commercial or open-source execution engines.

## **32.3 SQL Server diagnostic interfaces**

| Interface                             | Purpose                                        |
| ------------------------------------- | ---------------------------------------------- |
| sys.dm_os_memory_clerks               | Component memory ownership                     |
| sys.dm_os_sys_memory                  | Operating system memory state                  |
| sys.dm_os_process_memory              | SQL Server process memory                      |
| sys.dm_os_memory_nodes                | Memory-node information                        |
| sys.dm_os_buffer_descriptors          | Cached data-page information                   |
| sys.dm_exec_query_memory_grants       | Active workspace requests                      |
| sys.dm_exec_query_resource_semaphores | Workspace admission                            |
| sys.dm_exec_query_stats               | Cached execution and applicable memory metrics |
| sys.dm_exec_requests                  | Active requests and waits                      |
| sys.dm_os_performance_counters        | Memory and buffer counters                     |
| sys.dm_db_file_space_usage            | Tempdb file-space categories                   |
| sys.dm_db_task_space_usage            | Task-level temporary allocations               |
| sys.dm_db_session_space_usage         | Session-level temporary allocations            |
| sys.dm_io_virtual_file_stats          | File-level cumulative I/O                      |
| sys.dm_tran_version_store_space_usage | Traditional version-store accounting           |
| sys.query_store_plan_feedback         | Applicable feedback records                    |

## **32.4 PostgreSQL diagnostic interfaces**

| Interface                      | Purpose                                       |
| ------------------------------ | --------------------------------------------- |
| pg_settings                    | Effective configuration                       |
| pg_backend_memory_contexts     | Current backend's allocation contexts         |
| pg_log_backend_memory_contexts | Authorized backend-context logging            |
| pg_buffercache                 | Shared-buffer inspection extension            |
| pg_stat_io                     | Applicable I/O statistics                     |
| pg_stat_bgwriter               | Background writer activity                    |
| pg_stat_checkpointer           | Checkpoint activity                           |
| pg_stat_activity               | Current sessions and wait events              |
| pg_stat_database               | Database-level temporary and block statistics |
| pg_stat_statements             | Statement-level resource summaries            |
| EXPLAIN ANALYZE BUFFERS        | Actual operator and buffer activity           |
| EXPLAIN MEMORY                 | Applicable planning memory                    |
| log_temp_files                 | Temporary-file logging                        |

## **32.5 MySQL diagnostic interfaces**

| Interface                              | Purpose                                      |
| -------------------------------------- | -------------------------------------------- |
| SHOW ENGINE INNODB STATUS              | InnoDB operational diagnostics               |
| Innodb_buffer_pool% counters           | Buffer-pool activity                         |
| INNODB_BUFFER_POOL_STATS               | Buffer-pool statistics                       |
| memory_summary_global_by_event_name    | Instrumented global memory                   |
| memory_summary_by_thread_by_event_name | Instrumented thread memory                   |
| events_statements_summary_by_digest    | Query-family resource activity               |
| Created_tmp% counters                  | Applicable temporary-table/file activity     |
| Sort% counters                         | Sort activity                                |
| EXPLAIN ANALYZE                        | Actual iterator evidence                     |
| OPTIMIZER_TRACE                        | Applicable optimization and filesort details |

# **33. Build a memory and spill investigation worksheet**

Use this calculator when investigating an actual plan with Sort, Hash Join, Hash Aggregate or another memory-consuming intermediate.

Enter comparable retained-record estimates and actual counts.

### **Execution operator memory-payload analyzer**

For Sort, use retained records. For Hash Join, use build-side entries. For Hash Aggregate, use groups or applicable retained state counts.

Estimated records

Actual records

Bytes / record

Estimated raw payload

## **3.3 MiB**

Actual raw payload

## **6,591.8 MiB**

Cardinality Q-error (floor-at-one)

**2,000×**

Estimated records

Actual records

Bytes / record

Estimated raw payload

## **192.26 MiB**

Actual raw payload

## **192.26 MiB**

Cardinality Q-error (floor-at-one)

**1×**

Estimated records

Actual records

Bytes / record

Estimated raw payload

## **30.52 MiB**

Actual raw payload

## **30.52 MiB**

Cardinality Q-error (floor-at-one)

**1×**

&#x20;Add operator

**Modeled actual retained payloads**

Review-expanded Sort

**6,591.8 MiB**

Factorized Sort

**192.26 MiB**

Review summary state

**30.52 MiB**

&#x20;Copy results as CSVRaw payload estimates exclude allocator metadata, tuple overhead, hash buckets and execution-specific representations. Do not sum these operators as peak query memory without establishing lifetime overlap.

## **33.1 Investigation worksheet for production incidents**

Maintain the following measurements for each problematic statement.

| Category             | Required evidence                                       |
| -------------------- | ------------------------------------------------------- |
| Statement identity   | Query hash, digest or equivalent identifier             |
| Plan identity        | Plan handle, plan ID or captured plan                   |
| Parameter context    | Representative runtime values                           |
| Cardinality          | Estimated and actual rows/groups                        |
| Execution memory     | Requested/granted/used memory where available           |
| Temporary processing | Spills, batches, disk usage and file counters           |
| Cache behavior       | Applicable logical reads, hits and misses               |
| Concurrency          | Active requests and workers                             |
| Resource admission   | Waiting queries and relevant limits                     |
| Storage behavior     | File latency, throughput and I/O volume                 |
| Runtime              | CPU, elapsed and wait evidence                          |
| Validation           | Equivalent results and representative workload behavior |

# **34. Official technical references**

## **SQL Server**

| Documentation                                                                                                                                                                      | Subject                                        |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------- |
| [Memory Management Architecture Guide](https://learn.microsoft.com/en-us/sql/relational-databases/memory-management-architecture-guide?utm_source=chatgpt.com)                     | SQLOS, memory allocation and buffer management |
| [Server Memory Configuration Options](https://learn.microsoft.com/en-us/sql/database-engine/configure-windows/server-memory-server-configuration-options?utm_source=chatgpt.com)   | Managed memory configuration                   |
| [sys.dm_os_memory_clerks](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-memory-clerks-transact-sql?utm_source=chatgpt.com)  | Memory ownership                               |
| [Troubleshoot Memory Grant Issues](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/troubleshoot-memory-grant-issues?utm_source=chatgpt.com)         | Workspace grants and admission                 |
| [Memory Grant Feedback](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing-memory-grant-feedback?utm_source=chatgpt.com)          | Adaptive workspace sizing                      |
| [Pages and Extents Architecture](https://learn.microsoft.com/en-us/sql/relational-databases/pages-and-extents-architecture-guide?utm_source=chatgpt.com)                           | Physical allocation structures                 |
| [tempdb Database](https://learn.microsoft.com/en-us/sql/relational-databases/databases/tempdb-database?utm_source=chatgpt.com)                                                     | Temporary storage architecture                 |
| [Reduce Allocation Contention](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/recommendations-reduce-allocation-contention?utm_source=chatgpt.com) | Tempdb contention                              |
| [Resource Governor](https://learn.microsoft.com/en-us/sql/relational-databases/resource-governor/resource-governor?utm_source=chatgpt.com)                                         | Workload resource management                   |

## **PostgreSQL**

| Documentation                                                                                                                   | Subject                                 |
| ------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------- |
| [Resource Consumption](https://www.postgresql.org/docs/18/runtime-config-resource.html?utm_source=chatgpt.com)                  | Memory and temporary-file settings      |
| [Using EXPLAIN](https://www.postgresql.org/docs/18/using-explain.html?utm_source=chatgpt.com)                                   | Execution memory and buffer evidence    |
| [EXPLAIN](https://www.postgresql.org/docs/18/sql-explain.html?utm_source=chatgpt.com)                                           | Instrumentation options                 |
| [pg_backend_memory_contexts](https://www.postgresql.org/docs/18/view-pg-backend-memory-contexts.html?utm_source=chatgpt.com)    | Allocation ownership                    |
| [pg_buffercache](https://www.postgresql.org/docs/18/pgbuffercache.html?utm_source=chatgpt.com)                                  | Shared-buffer inspection                |
| [Monitoring Database Activity](https://www.postgresql.org/docs/18/monitoring-stats.html?utm_source=chatgpt.com)                 | I/O and backend statistics              |
| [pg_stat_statements](https://www.postgresql.org/docs/18/pgstatstatements.html?utm_source=chatgpt.com)                           | Historical statement metrics            |
| [Error Reporting and Logging](https://www.postgresql.org/docs/18/runtime-config-logging.html?utm_source=chatgpt.com)            | Temporary-file logging                  |
| [PostgreSQL Source Code](https://github.com/postgres/postgres/tree/REL_18_STABLE/src/backend/utils/mmgr?utm_source=chatgpt.com) | Memory-context allocator implementation |

## **MySQL**

| Documentation                                                                                                                                            | Subject                                |
| -------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------- |
| [How MySQL Uses Memory](https://dev.mysql.com/doc/refman/8.4/en/memory-use.html?utm_source=chatgpt.com)                                                  | Global and connection-level allocation |
| [InnoDB Buffer Pool](https://dev.mysql.com/doc/refman/8.4/en/innodb-buffer-pool.html?utm_source=chatgpt.com)                                             | Page caching and replacement           |
| [Making the Buffer Pool Scan Resistant](https://dev.mysql.com/doc/refman/8.4/en/innodb-performance-midpoint_insertion.html?utm_source=chatgpt.com)       | Midpoint insertion                     |
| [Hash Join Optimization](https://dev.mysql.com/doc/refman/8.4/en/hash-joins.html?utm_source=chatgpt.com)                                                 | Hash workspace and disk processing     |
| [ORDER BY Optimization](https://dev.mysql.com/doc/refman/8.4/en/order-by-optimization.html?utm_source=chatgpt.com)                                       | Filesort and ordered access            |
| [Internal Temporary Tables](https://dev.mysql.com/doc/refman/8.4/en/internal-temporary-tables.html?utm_source=chatgpt.com)                               | TempTable and InnoDB transitions       |
| [Server System Variables](https://dev.mysql.com/doc/refman/8.4/en/server-system-variables.html?utm_source=chatgpt.com)                                   | Memory-related configuration           |
| [Performance Schema Memory Summary Tables](https://dev.mysql.com/doc/refman/8.4/en/performance-schema-memory-summary-tables.html?utm_source=chatgpt.com) | Instrumented memory allocation         |
| [Statement Summary Tables](https://dev.mysql.com/doc/refman/8.4/en/performance-schema-statement-summary-tables.html?utm_source=chatgpt.com)              | Temporary and Sort metrics             |

**Validation scope:** The lesson uses SQL Server 2022/2025, PostgreSQL 18 and MySQL 8.4 as selected reference platforms for consistency with our earlier lessons. Engine-specific mechanisms were researched against official technical documentation. Internal diagrams and numerical memory models are conceptual simplifications. Execution plans and benchmark figures are illustrative. The SQL laboratory scripts have not been executed against live instances, so exact plan choices, spill behavior, permissions and measured performance must be verified in your environment.

# **35. What you must remember from Lesson 11**

The complete memory-performance relationship can be represented as follows.

| Fundamental principle                         | Meaning                                                         |
| --------------------------------------------- | --------------------------------------------------------------- |
| Memory has multiple owners                    | Buffer cache, execution, sessions and compilation differ        |
| Cache usage is beneficial                     | High memory consumption is not automatically pressure           |
| Logical reads are not free                    | Cached accesses still consume CPU and synchronization resources |
| Cache misses are not identical across engines | Interpret each measurement in its storage architecture          |
| Memory grants affect concurrency              | Large reservations can delay unrelated queries                  |
| work_mem is not a query-wide limit            | Multiple operations and workers multiply demand                 |
| MySQL buffers are allocated differently       | Avoid simplistic per-connection sizing assumptions              |
| Sort spills amplify temporary I/O             | Multiple run-merging phases can repeatedly process data         |
| Hash spills depend on build state             | Cardinality, width, groups and skew all matter                  |
| Tempdb is a shared resource                   | Temporary objects, spills and versions can compete              |
| Memory pressure has multiple causes           | Identify whether it is external, internal or workload-specific  |
| Faster execution releases resources sooner    | Grant occupancy matters as much as grant size                   |
| Structural optimization is powerful           | Remove unnecessary work before increasing memory                |

The most important professional optimization hierarchy is:

**1**

**Eliminate unnecessary intermediate records**

Correct joins, relational grain and fan-out.

**2**

**Reduce retained row width**

Keep only the data required by downstream operations.

**3**

**Eliminate unnecessary blocking operators**

Use suitable ordering and valid query transformations.

**4**

**Improve optimizer information**

Fix cardinality, group estimates and parameter sensitivity.

**5**

**Size applicable workspace**

Use grants, feedback and session-level controls.

**6**

**Control concurrent resource demand**

Workload isolation, admission and connection limits.

**7**

**Increase infrastructure capacity when justified**

Use measured RAM, storage and workload requirements.

**Do not ask only how much memory a query needs. Ask why it needs that memory, which operator retains the data, how long the allocation survives, whether the required work can be reduced, and how the allocation affects concurrent workloads.**

That is the mindset of an enterprise database performance engineer.

# **Learning progress — Lessons 01–11**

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

11 lessons covered. Practical laboratory completion is tracked separately.

# **Next lesson — Lesson 12**

## **CPU Architecture, SQLOS Scheduling, Wait Statistics, Blocking & Runtime Performance Diagnostics**

We now understand how a database engine selects execution plans, consumes memory and uses temporary storage.

The next question is:

**When a query takes 30 seconds, what exactly was it doing during those 30 seconds?**

Was it executing on a CPU, waiting for CPU scheduling, waiting for storage, waiting for memory, blocked by another transaction, waiting for parallel workers or waiting for its client to consume records?

**CPU scheduling**

Tasks, workers, schedulers and runnable queues.

**Execution states**

Distinguish CPU consumption from scheduling and resource waits.

**Blocking and waits**

Investigate contention, transaction locks and dependency chains.

**Runtime profiling**

Attribute latency to actual resource consumption and waiting.

## **Lesson 12 roadmap**

| Topic                            | Deep-dive focus                                             |
| -------------------------------- | ----------------------------------------------------------- |
| CPU execution architecture       | Processes, threads, tasks and workers                       |
| SQL Server SQLOS                 | Cooperative scheduling and execution states                 |
| SOS schedulers                   | Runnable queues, scheduler load and worker assignment       |
| PostgreSQL backend execution     | Process scheduling and parallel workers                     |
| MySQL thread architecture        | Connection threads and execution resources                  |
| CPU versus elapsed time          | Active work versus response latency                         |
| Signal versus resource waits     | Waiting for scheduling versus external resources            |
| Wait-statistics internals        | Collection, scope, aggregation and reset behavior           |
| SOS_SCHEDULER_YIELD              | CPU scheduling investigation                                |
| THREADPOOL                       | Worker exhaustion and starvation                            |
| CXPACKET and CXCONSUMER          | Parallel execution coordination                             |
| PAGEIOLATCH and PAGELATCH        | Storage versus in-memory synchronization                    |
| WRITELOG and WAL waits           | Transaction logging and commit latency                      |
| RESOURCE_SEMAPHORE               | Workspace admission investigation                           |
| Locking and blocking             | Transaction dependencies and lock compatibility             |
| Latches and spinlocks            | Low-level engine synchronization                            |
| Deadlocks                        | Dependency cycles and victim selection                      |
| MVCC and row versioning          | Concurrency behavior across engines                         |
| PostgreSQL wait events           | pg_stat_activity and applicable instrumentation             |
| MySQL Performance Schema waits   | Statement, stage, wait and lock diagnostics                 |
| CPU saturation versus contention | Identify the actual limiting resource                       |
| Live production diagnostics      | SQL Server DMVs, PostgreSQL views and MySQL instrumentation |
| Before-and-after optimization    | Reduce runtime waiting and resource consumption             |
| Six-table anchor query           | Complete runtime bottleneck investigation                   |
| Practical laboratories           | Reproduce and diagnose controlled contention                |

Start Lesson 12 — CPU Scheduling, Waits & Runtime Diagnostics&#x20;
