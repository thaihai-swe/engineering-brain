# **Lesson 78 — Azure PostgreSQL Engineering**

## **Phase 06 — Cloud Data Platform Engineering**

Azure Database for PostgreSQL engineering requires considerably more than deploying a managed PostgreSQL instance.

A production database engineer must understand the interactions between the PostgreSQL storage engine, process architecture, MVCC, query optimizer, transaction log, connection management, Azure infrastructure, replication, high availability and application workload.

For an enterprise banking platform, the objective is not simply to maximize database throughput. It is to sustain predictable performance while preserving financial correctness, durability, availability and recoverability.

# **1. Fundamental concepts and engineering objectives**

## **1.1 Azure Database for PostgreSQL**

Azure Database for PostgreSQL Flexible Server is a managed relational database service based on PostgreSQL.

Microsoft manages significant parts of the underlying infrastructure, including operating-system maintenance, platform patching, automated backups and configured high-availability infrastructure. The database engine remains PostgreSQL, with its own concurrency control, query execution, memory management and storage architecture.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



Managed infrastructure does not eliminate the need for database performance engineering.

| Responsibility            | Azure platform         | Database engineering team                |
| ------------------------- | ---------------------- | ---------------------------------------- |
| Physical infrastructure   | Managed                | Capacity selection                       |
| Operating-system patching | Managed                | Maintenance coordination                 |
| PostgreSQL maintenance    | Managed service        | Version and compatibility planning       |
| Automated backups         | Managed mechanism      | Retention and restore validation         |
| Query optimization        | Engine capabilities    | Query and index design                   |
| Autovacuum                | Provided               | Workload-specific tuning                 |
| Connection management     | Pooler capabilities    | Connection budgets and application pools |
| Transaction correctness   | ACID mechanisms        | Business invariants and isolation        |
| Security                  | Platform controls      | Identity, permissions and configuration  |
| Disaster recovery         | Supported capabilities | Architecture and recovery exercises      |

## **1.2 Engineering objectives**

This lesson covers six interacting engineering systems:

**Compute and memory**

vCores, backend processes, shared buffers and query working memory.

**Storage and WAL**

IOPS, bandwidth, durable commits and checkpoint processing.

**Concurrency and MVCC**

Snapshots, tuple versions, locks and transaction visibility.

**Database maintenance**

Autovacuum, statistics, freezing and space reclamation.

**Distributed reliability**

Replication, HA, failover, backup and recovery.

**Performance engineering**

Execution plans, waits, metrics and controlled experiments.

## **1.3 Core engineering principle**

A PostgreSQL server may simultaneously experience:

- Low CPU utilization.
- Exhausted database connections.
- Excessive transaction-log generation.
- High replica replay lag.
- Increasing numbers of dead tuples.
- Large temporary-file writes.
- High payment API p99 latency.

These are different forms of resource pressure. Increasing vCores alone may resolve none of them.

# **2. Azure PostgreSQL Flexible Server architecture**

## **2.1 Physical and logical architecture**

**Banking applications**

Payment APIs · Settlement workers · Reporting services

**Private networking and connection management**

TLS · DNS · Application pools · Optional PgBouncer

### **PostgreSQL primary server**

Backend processes

Query execution engine

Shared buffers

WAL buffers

Checkpointer · WAL writer · Autovacuum

**Azure storage**

Data files and WAL

WAL replication ↓

**HA standby**

Configured synchronous HA

Automated backups · Monitoring · Platform control plane

Flexible Server provides separately managed compute and storage resources. The PostgreSQL engine runs on managed Linux compute, while persistent database storage resides on Azure storage.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



The diagram is a simplified engineering representation, not an exact disclosure of Microsoft's internal infrastructure.

## **2.2 Compute tiers**

| Characteristic        | Burstable           | General Purpose            | Memory Optimized               |
| --------------------- | ------------------- | -------------------------- | ------------------------------ |
| CPU behavior          | Credit-based        | Sustained compute          | Sustained compute              |
| Memory capacity       | Relatively limited  | Balanced                   | Higher memory-to-CPU ratio     |
| Development databases | Suitable            | Suitable                   | Usually unnecessary            |
| Production OLTP       | Conditional         | Recommended starting point | Suitable for memory-heavy OLTP |
| Large working sets    | Limited suitability | Moderate                   | Strong suitability             |
| Built-in PgBouncer    | Not supported       | Supported                  | Supported                      |

Actual hardware families, storage capabilities and supported sizes vary across regions and service configurations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+2



### **Burstable CPU credits**

Conceptually, if a server earns CPU capacity at rate \\(b\\) and consumes CPU capacity at rate \\(u\\):

\\[ C\_{t+1}=\max(0,C_t+(b-u)\Delta t) \\]

Where \\(C_t\\) is its credit balance.

If sustained consumption exceeds the baseline, the credit balance decreases. A workload that benchmarks well while credits are available can behave very differently once those credits are depleted.

For a predictable, continuously operating payment-processing platform, sustained compute capacity is generally preferable to relying on CPU bursts.

## **2.3 Storage architecture**

Provisioned storage must accommodate:

- Heap and index relations.
- TOAST data.
- Transaction log files.
- Temporary query files.
- Server logs.
- Dead tuple accumulation.
- Replication-related WAL retention.

Azure storage performance is governed by storage type, provisioned capacity, configured performance and compute-instance limits. Scaling capacity does not necessarily remove all performance ceilings.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **Storage performance ceilings**

\\[ IOPS\_{\text{effective}} \leq \min(IOPS\_{\text{storage}},IOPS\_{\text{compute}}) \\]

\\[ BW\_{\text{effective}} \leq \min(BW\_{\text{storage}},BW\_{\text{compute}}) \\]

A storage configuration capable of high throughput cannot deliver that throughput if the server's compute-side storage bandwidth is lower.

# **3. PostgreSQL internal process and memory architecture**

## **3.1 Process-based execution model**

PostgreSQL traditionally uses a separate backend process for each established database session.

```plaintext
                  PostgreSQL server process
                             |
       +---------------------+---------------------+
       |                     |                     |
  Backend A            Backend B            Backend C
  Payments             Settlement           Reporting
       |                     |                     |
       +---------------------+---------------------+
                             |
                    Shared memory region
           +-----------------+-----------------+
           |                 |                 |
      Shared buffers     WAL buffers      Lock structures
           |                 |                 |
           +-----------------+-----------------+
                             |
           Checkpointer / WAL writer / BG writer
                             |
                    Persistent storage
```

Unlike SQL Server's SQLOS scheduler and worker architecture, PostgreSQL's process model relies substantially on operating-system scheduling.

Every additional backend has associated memory and scheduling costs.

### **Backend responsibilities**

A typical backend performs:

1. Client protocol processing.
2. Parsing and semantic analysis.
3. Query rewriting.
4. Cost-based planning.
5. Executor initialization.
6. Access method operations.
7. Lock acquisition.
8. Transaction visibility checks.
9. WAL generation for applicable changes.
10. Result serialization and delivery.

### **Auxiliary processes**

| Process             | Responsibility                                     |
| ------------------- | -------------------------------------------------- |
| Postmaster          | Server lifecycle and connection/process management |
| Checkpointer        | Database checkpoints                               |
| Background writer   | Proactive dirty-buffer writing                     |
| WAL writer          | Background WAL writing and flushing                |
| Autovacuum launcher | Schedules maintenance work                         |
| Autovacuum workers  | Vacuuming and analyzing relations                  |
| WAL sender          | Sends WAL to replication clients                   |
| WAL receiver        | Receives streamed WAL on a standby                 |
| Startup process     | Recovery and standby WAL replay                    |
| Parallel workers    | Participate in parallel query execution            |

The exact process set depends on configuration, version and deployment.

## **3.2 PostgreSQL memory topology**

```plaintext
Server RAM
|
+-- PostgreSQL shared memory
|   +-- shared_buffers
|   +-- WAL buffers
|   +-- lock tables
|   +-- shared transaction state
|
+-- Backend process memory
|   +-- memory contexts
|   +-- parser and planner allocations
|   +-- executor state
|   +-- sort/hash working memory
|   +-- temporary buffers
|
+-- Maintenance process memory
|   +-- vacuum
|   +-- index builds
|
+-- Operating-system memory
|   +-- filesystem page cache
|   +-- networking buffers
|   +-- kernel structures
|
+-- Managed platform processes and overhead
```

## **3.3 Important memory parameters**

| Parameter              | Purpose                                                   |
| ---------------------- | --------------------------------------------------------- |
| `shared_buffers`       | Shared database page cache                                |
| `work_mem`             | Baseline memory allowance for individual query operations |
| `hash_mem_multiplier`  | Additional allowance for hash-based operations            |
| `maintenance_work_mem` | Memory for maintenance operations                         |
| `autovacuum_work_mem`  | Memory allowance for autovacuum workers                   |
| `temp_buffers`         | Session-level temporary table buffers                     |
| `effective_cache_size` | Planner estimate of available caching                     |
| `wal_buffers`          | Shared staging area for WAL records                       |
| `max_connections`      | Maximum database connections, subject to reservations     |

`effective_cache_size` is not a memory allocation.

Similarly, `work_mem` is not a maximum memory limit for an entire query or PostgreSQL process. Multiple executor operators and parallel participants may consume working memory concurrently.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

postgresql.org



## **3.4 Shared buffers and filesystem caching**

For an ordinary cached heap access, the simplified path is:

```plaintext
Executor
   |
Buffer manager
   |
   +-- Shared buffer hit --> Read cached page
   |
   +-- Buffer miss
          |
          +-- OS page cache hit
          |
          +-- Storage access
```

A PostgreSQL buffer miss does not necessarily mean a physical Azure disk operation. The requested block may already reside in the operating-system page cache.

Consequently:

- `shared_blks_read` is not an exact disk-operation counter.
- Buffer hit ratio is not an end-to-end performance measure.
- Sequential reads may remain efficient despite a modest hit ratio.
- A high hit ratio does not eliminate excessive logical reads or CPU overhead.

## **3.5 Comparison with previously studied engines**

| Internal concern     | PostgreSQL                          | SQL Server                                        | MySQL InnoDB                             |
| -------------------- | ----------------------------------- | ------------------------------------------------- | ---------------------------------------- |
| Page caching         | Shared buffers                      | Buffer pool                                       | InnoDB buffer pool                       |
| MVCC history         | Heap tuple versions                 | Version-store mechanisms, configuration dependent | Undo records                             |
| WAL mechanism        | PostgreSQL WAL                      | Transaction log                                   | Redo log                                 |
| Old-version cleanup  | Vacuum                              | Version cleanup and related mechanisms            | Purge                                    |
| Query memory         | Operator-based working memory       | Execution memory grants                           | Operator and session buffers             |
| Execution scheduling | Backend processes and OS scheduling | SQLOS workers and schedulers                      | Server threads and optional thread pools |

These differences explain why SQL Server tuning practices cannot be transferred directly to PostgreSQL.

# **4. MVCC, heap storage and transaction visibility**

## **4.1 Multiversion concurrency control**

PostgreSQL generally does not overwrite the existing logical row version during an `UPDATE`.

Instead, it creates a replacement tuple and updates metadata describing the previous version.

Consider the following banking record:

```sql
CREATE TABLE account (
    account_id BIGINT PRIMARY KEY,
    balance_cents BIGINT NOT NULL
);
```

Initial balance:

```plaintext
Account 1001: 100,000 cents
```

A payment reduces the balance by 20,000 cents.

```plaintext
Heap tuple version V1
----------------------------------
account_id = 1001
balance    = 100000
xmin       = 100
xmax       = 110
                |
                | Updated by transaction 110
                v
Heap tuple version V2
----------------------------------
account_id = 1001
balance    = 80000
xmin       = 110
xmax       = Invalid
```

The actual tuple headers contain more information than these simplified fields, and `xmax` can also represent locking-related state.

## **4.2 Tuple visibility**

The visibility system considers:

- The inserting transaction.
- The transaction invalidating or replacing the version.
- Transaction commit or abort status.
- Snapshot boundaries.
- Transactions active when the snapshot was acquired.
- Command ordering within a transaction.
- Tuple status flags and freezing.

It is incorrect to implement visibility using only:

```plaintext
xmin < current_transaction_id
```

Transaction identifiers indicate ordering but do not independently establish whether a transaction committed or was visible to a particular snapshot.

A full PostgreSQL visibility decision also considers transaction status and snapshot state.

## **4.3 Concurrent reader and writer**

**Reader A**

Repeatable Read transaction starts.

Reads 100,000 cents.

**Writer B**

Debits 20,000 cents.

Commits new tuple.

Old snapshot

# **100,000**

Reader A still sees V1

New snapshot

# **80,000**

New transactions see V2

The old tuple must remain available while it is potentially visible to the old snapshot.

At `READ COMMITTED`, PostgreSQL usually acquires a fresh statement snapshot for each statement. At `REPEATABLE READ`, a transaction operates against a stable transaction snapshot.

### **Isolation levels**

| Level            | PostgreSQL behavior                                                  |
| ---------------- | -------------------------------------------------------------------- |
| Read Uncommitted | Behaves as Read Committed                                            |
| Read Committed   | Statement-level snapshots                                            |
| Repeatable Read  | Stable transaction snapshot, with snapshot-isolation characteristics |
| Serializable     | Serializable Snapshot Isolation with possible serialization failures |

PostgreSQL Serializable isolation can reject transactions to preserve serializability. Applications must handle those failures through carefully bounded retries.

## **4.4 HOT updates**

Heap-Only Tuple updates can avoid some index-maintenance work.

Conceptually:

```plaintext
B-tree index
     |
     v
Heap page
+----------------------------------+
| Original tuple -> Replacement 1  |
|                -> Replacement 2  |
+----------------------------------+
```

A HOT update is possible when conditions such as sufficient free space on the existing heap page and restrictions on modified indexed columns are satisfied. Some index-type details vary by PostgreSQL version.

Advantages include:

- Lower index write amplification.
- Reduced index bloat pressure.
- Less index-maintenance work.
- Improved efficiency for frequently updated rows.

### **Banking example**

Consider an account table whose indexed columns are:

```plaintext
account_id
customer_id
account_type
```

Updating only `balance_cents` may be eligible for HOT.

However, adding frequently modified columns to additional indexes can make updates more expensive.

A useful metric is:

\\[ HOT\ ratio = \frac{n\_{\text{tup\\\_hot\\\_upd}}}{n\_{\text{tup\\\_upd}}} \\]

```sql
SELECT
    relname,
    n_tup_upd,
    n_tup_hot_upd,
    ROUND(
        100.0 * n_tup_hot_upd /
        NULLIF(n_tup_upd, 0),
        2
    ) AS hot_update_pct
FROM pg_stat_user_tables
ORDER BY n_tup_upd DESC;
```

Interpret this using interval deltas rather than relying exclusively on lifetime cumulative counters.

## **4.5 Visibility Map and Free Space Map**

PostgreSQL uses auxiliary relation forks for storage metadata.

| Structure            | Purpose                                                          |
| -------------------- | ---------------------------------------------------------------- |
| Visibility Map (VM)  | Identifies all-visible and all-frozen heap pages                 |
| Free Space Map (FSM) | Tracks available space for tuple placement                       |
| TOAST                | Supports compression and out-of-line storage of large attributes |

Visibility Map coverage enables an index-only scan to avoid heap visibility checks where sufficient information is already known. Modifying relevant heap pages can remove that optimization until visibility information is restored.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

postgresql.org



This creates an important relationship:

```plaintext
Frequent updates
      ↓
Visibility information invalidated
      ↓
More heap fetches during index-only scans
      ↓
Higher buffer and CPU demand
      ↓
Potential query latency regression
```

# **5. WAL, checkpoints and durable transaction processing**

## **5.1 Write-Ahead Logging**

The WAL principle states that recovery information must be made durable before corresponding modified data pages can be made durable.

```plaintext
Transaction modifies row
          |
          +--> Dirty data page in shared buffers
          |
          +--> WAL record in WAL buffers
                         |
                         v
                    WAL write
                         |
                         v
                    WAL flush
                         |
                         v
                Commit acknowledgment
```

Modified data pages can be written later.

The WAL record provides the information needed for recovery.

## **5.2 Payment transaction sequence**

1\. Validate transfer and acquire locks

2\. Create new account tuple versions and transfer record

Dirty heap and index pages

Generate WAL records

3\. WAL durability and configured synchronous replication

4\. Acknowledge successful commit

Dirty data-page persistence can occur later; WAL durability is governed by the effective configuration.

## **5.3 WAL generation rate**

Let:

- \\(\lambda_w\\) = write transactions per second.
- \\(B_w\\) = mean WAL bytes generated per transaction.

Then:

\\[ R\_{\text{WAL}}=\lambda_w B_w \\]

For a theoretical banking workload:

\\[ \lambda_w=5000\ transactions/s \\]

\\[ B_w=4096\ bytes/transaction \\]

\\[ R\_{\text{WAL}}=20{,}480{,}000\ bytes/s \\]

This equals approximately 19.53 MiB/s.

Over an hour:

\\[ 20{,}480{,}000 \times 3600 \approx 68.66\ GiB \\]

This is generated WAL traffic, not necessarily permanently retained WAL storage.

## **5.4 Group commit**

Multiple transactions may share a durable WAL flush.

If one flush takes 2 ms and covers an average of 16 transactions:

\\[ TPS\_{\text{flush bound}} \approx \frac{16}{0.002} =8000 \\]

This is an idealized single-flush-stream ceiling.

Actual throughput also depends on:

- CPU processing.
- WAL record insertion.
- Storage latency and throughput.
- Transaction contention.
- Group formation.
- Synchronous replication.
- Commit concurrency.

## **5.5 Checkpoints**

A checkpoint establishes a recovery boundary and coordinates writing modified database pages.

Relevant settings include:

- `checkpoint_timeout`
- `max_wal_size`
- `min_wal_size`
- `checkpoint_completion_target`
- `wal_buffers`
- `wal_compression`
- `full_page_writes`

PostgreSQL normally attempts to distribute checkpoint write activity rather than writing every dirty page in one instantaneous burst. WAL and checkpoint settings interact with recovery requirements and storage demand.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

postgresql.org



### **Dirty-page lifecycle**

\\[ D\_{t+1}=\max(0,D_t+G_t-F_t) \\]

Where:

- \\(D_t\\) = dirty pages.
- \\(G_t\\) = newly dirtied pages.
- \\(F_t\\) = pages flushed.

If the workload dirties pages faster than storage can persist them, the system accumulates dirty-page pressure.

### **Full-page images**

After a checkpoint, the first applicable modification of a data page may generate a full-page image in WAL.

This protects recovery against partial-page writes.

Frequent checkpoints can increase WAL amplification when pages are repeatedly modified across checkpoint boundaries.

**Banking guidance:** Do not disable durability-related mechanisms simply to obtain an attractive benchmark. An improvement that compromises recoverability is not a valid production optimization.

# **6. Autovacuum, bloat and transaction ID lifecycle**

## **6.1 Why vacuum exists**

MVCC generates old tuple versions that eventually become unnecessary.

Vacuum performs essential maintenance, including:

- Reclaiming reusable tuple space.
- Removing eligible obsolete index references.
- Updating visibility information.
- Freezing transaction metadata.
- Preventing transaction ID wraparound problems.

Autovacuum also coordinates automatic statistics maintenance through `ANALYZE`.

## **6.2 Dead tuple accumulation**

```plaintext
Initial                  After repeated updates
+-----------+            +-----------+
| Live V1   |            | Dead V1   |
|           |            | Dead V2   |
|           |            | Dead V3   |
| Free space|            | Live V4   |
+-----------+            +-----------+

             After eligible VACUUM
             +-------------------+
             | Reusable space    |
             | Reusable space    |
             | Reusable space    |
             | Live V4           |
             +-------------------+
```

Ordinary vacuum generally makes space available for reuse within the relation. It does not necessarily reduce the relation's allocated file size.

`VACUUM FULL` rewrites the relation and has substantially different locking, storage and operational implications.

## **6.3 Autovacuum threshold**

A common conceptual trigger is:

\\[ T_v=T\_{\text{base}}+ s_v N\_{\text{estimated}} \\]

For versions and configurations that provide a maximum threshold, additional capping may apply.

Suppose:

- Estimated relation size: 100 million tuples.
- Base threshold: 50.
- Scale factor: 0.2.

\\[ T_v=50+0.2(100{,}000{,}000) \\]

\\[ T_v=20{,}000{,}050 \\]

A large, heavily updated relation could accumulate millions of dead tuples before reaching that simplified threshold.

The actual rules also account for insert-triggered vacuum, anti-wraparound maintenance, per-table configuration and version-specific behavior.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

postgresql.org



### **Autovacuum threshold calculator**

Simplified planning model, excluding version-specific caps and other triggers.

Estimated table tuples

## **100,000,000**

Vacuum scale factor

**20.0%**

Dead tuples generated/s

**5,000**

Estimated vacuum threshold

# **20,000,050**

Dead tuples

Time to reach threshold

# **66.67 min**

Assuming no reclamation

## **6.4 Vacuum stability**

Let:

- \\(g\\) = dead tuple generation rate.
- \\(v\\) = effective eligible tuple reclamation rate.

Then:

\\[ D\_{t+\Delta t} =\max(0,D_t+(g-v)\Delta t) \\]

For long-term stability:

\\[ v\_{\text{average}}\geq g\_{\text{average}} \\]

However, matching average rates is not sufficient to guarantee stable operation.

Vacuum capacity must also handle:

- Peak write periods.
- Long-running transactions.
- Replication-related visibility horizons.
- Maintenance delays.
- Relation-level scheduling.
- Storage contention.

### **Important distinction**

A vacuum worker may be active while being unable to reclaim particular obsolete tuples because their versions remain necessary to an older snapshot.

Adding more workers does not solve a pinned visibility horizon.

## **6.5 Transaction ID wraparound**

Ordinary PostgreSQL transaction IDs are bounded and use wraparound-aware ordering.

Vacuum freezing ensures sufficiently old tuples remain correctly visible without depending indefinitely on the original transaction ID.

```sql
SELECT
    datname,
    age(datfrozenxid) AS xid_age
FROM pg_database
ORDER BY xid_age DESC;
```

Engineers should monitor:

- Database and relation transaction ID age.
- Freeze-related thresholds.
- Autovacuum progress.
- Long-running transactions.
- MultiXact age where relevant.

Transaction ID maintenance is a correctness requirement, not merely a storage optimization.

# **7. Query optimizer and execution-plan engineering**

## **7.1 Query processing architecture**

SQL statementParserSemantic analysisQuery rewritePlanner and optimizerCatalog statisticsIndexes and physicalpropertiesPhysical execution planExecutorBuffer manager and accessmethodsResults

PostgreSQL's planner evaluates physical access and execution alternatives using estimated data distribution and cost information.

## **7.2 Physical access paths**

| Operator          | Typical engineering use                                         |
| ----------------- | --------------------------------------------------------------- |
| Sequential Scan   | Large fractions of a relation                                   |
| Index Scan        | Selective access requiring heap tuples                          |
| Index Only Scan   | Queries covered by indexes with suitable visibility information |
| Bitmap Index Scan | Produces candidate tuple locations                              |
| Bitmap Heap Scan  | Visits selected heap pages                                      |
| Parallel Seq Scan | Large scans that benefit from parallel participation            |
| Nested Loop       | Selective outer input and efficient inner access                |
| Hash Join         | Equi-joins with suitable hash build input                       |
| Merge Join        | Sorted or efficiently orderable join inputs                     |

A sequential scan is not automatically a bad plan.

For a query that accesses most rows of a table, sequential access may outperform millions of random index-driven heap accesses.

## **7.3 Banking data skew**

Suppose a transaction table has 100 million records:

| Account category            | Rows       | Share |
| --------------------------- | ---------- | ----- |
| Settlement clearing account | 40,000,000 | 40%   |
| Other accounts              | 60,000,000 | 60%   |

A uniform-distribution estimate can substantially underestimate the clearing account's cardinality.

For an estimated 100 rows and an actual 40 million rows:

\\[ QError=\max\left( \frac{Actual}{Estimated}, \frac{Estimated}{Actual} \right) \\]

\\[ QError=400{,}000 \\]

A cardinality error of this magnitude can lead to inappropriate joins, repeated lookups and memory-spill regressions.

## **7.4 Statistics**

PostgreSQL maintains information such as:

- Estimated distinct values.
- Most common values and frequencies.
- Histograms.
- Null fractions.
- Correlation between column values and physical ordering.

Extended statistics can capture selected cross-column relationships.

```sql
CREATE STATISTICS payment_status_currency_stats
    (dependencies, mcv, ndistinct)
ON payment_status, currency
FROM payments;

ANALYZE payments;
```

Extended statistics are not a universal solution to every join cardinality problem. Their applicability depends on the estimate being performed.

## **7.5 Execution-plan correlation**

```sql
EXPLAIN (
    ANALYZE,
    BUFFERS,
    WAL,
    SETTINGS
)
SELECT
    account_id,
    SUM(amount_cents)
FROM payments
WHERE booked_at >= DATE '2026-12-01'
GROUP BY account_id;
```

`EXPLAIN ANALYZE` executes the statement. Use particular care with modifying statements, locks, side effects and production workloads.

### **Illustrative plan before optimization**

```plaintext
HashAggregate
  Group Key: account_id
  Batches: 16
  Disk Usage: 220 MB

  -> Seq Scan on payments
       Filter: booked_at >= ...
       Rows Removed by Filter: ...
       Buffers: shared hit=..., read=...
```

The clues are:

- A potentially large scanned input.
- Hash aggregation spilling to disk.
- Possible cardinality-estimation errors.
- High temporary storage demand.

### **Possible optimized plan**

```plaintext
GroupAggregate
  Group Key: account_id

  -> Index Only Scan using payments_reporting_idx
       Index Cond: ...
       Heap Fetches: ...
```

These plans are illustrative, not captured from a running PostgreSQL server in this lesson.

Whether the second approach is superior depends on selectivity, visibility, index ordering, data distribution, update amplification and actual measurements.

## **7.6 Sort and hash spilling**

When working memory is insufficient, sort and hash operations may create temporary storage activity.

A simplified hash memory allowance is:

\\[ M\_{\text{hash}} =work\\\_mem \times hash\\\_mem\\\_multiplier \\]

With:

```plaintext
work_mem = 32 MiB
hash_mem_multiplier = 2
```

The modeled allowance for a hash operation is 64 MiB, not necessarily the memory consumption of the entire query.

For large concurrent reporting workloads, PostgreSQL memory must be evaluated across all active execution operations and parallel participants.

# **8. Networking, connection pooling and asynchronous data access**

## **8.1 Private connectivity**

Two important Azure networking approaches are:

- Private access through virtual network integration.
- Private endpoint connectivity through supported Private Link configurations.

These are distinct deployment models. Verify supported topology, subnet requirements and DNS behavior rather than assuming they are interchangeable.

**Application virtual network**

Payment APIs · Settlement microservices

Private DNS resolution

Approved routing and network security policy

Private PostgreSQL connectivity

TLS and database authentication

PostgreSQL Flexible Server

Private networking designs must accommodate DNS resolution, required platform connectivity and replication topology.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **8.2 Microsoft Entra authentication**

A production application can use an approved managed identity to obtain a Microsoft Entra access token and authenticate to PostgreSQL.

The application must still manage:

- Token acquisition and refresh.
- New physical connection authentication.
- Least-privilege database roles.
- TLS certificate and hostname verification.
- Connection lifecycle during failover.
- Identity-service dependencies.

Entra authentication does not automatically grant a workload unrestricted database permissions. Use separately provisioned application roles rather than administrative identities.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **8.3 Connection amplification**

Suppose a bank deploys:

| Application        | Replicas | Maximum pool per replica |
| ------------------ | -------- | ------------------------ |
| Payment API        | 30       | 100                      |
| Settlement service | 10       | 50                       |
| Reporting service  | 5        | 20                       |

Total potential physical connections:

\\[ C=(30\times100)+(10\times50)+(5\times20) \\]

\\[ C=3600 \\]

A client-side connection pool reduces connection creation overhead, but it does not automatically coordinate its connection budget with other application instances.

## **8.4 PgBouncer architecture**

Conceptual comparison: 12 clients, 3 pooled database connections

**PgBouncer**

Connection admission · Reuse · Queueing

Backend 1

Backend 2

Backend 3

Azure Flexible Server offers a built-in PgBouncer option for supported tiers, normally accessed through port 6432 when enabled. Its primary benefit is multiplexing client activity onto fewer PostgreSQL connections.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



### **Pooling modes**

| Mode        | Server connection assigned for | Trade-off                                                  |
| ----------- | ------------------------------ | ---------------------------------------------------------- |
| Session     | Client session lifetime        | Strong session compatibility, weaker multiplexing          |
| Transaction | Transaction lifetime           | Efficient sharing, restrictions on session-affine behavior |
| Statement   | Individual statement           | Restrictive, unsuitable for many transactional workflows   |

Transaction pooling requires compatibility checks for:

- Session-level state.
- Temporary tables.
- Session advisory locks.
- `LISTEN` behavior.
- Prepared statements.
- Session-level parameters.

Prepared statement support depends on PgBouncer version, protocol and configuration. Do not assume every prepared-statement mechanism behaves identically.

## **8.5 Npgsql engineering**

Npgsql provides a data-source abstraction that encapsulates connectivity and connection pooling. Modern applications should normally reuse a long-lived `NpgsqlDataSource` rather than recreating it per request.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.npgsql.org\&sz=32)

Npgsql Documentation



```csharp
var cs =
    "Host=bank-db.example.internal;" +
    "Database=banking;" +
    "Username=payment_service;" +
    "SSL Mode=VerifyFull;" +
    "Maximum Pool Size=32;" +
    "Timeout=5;" +
    "Command Timeout=10;";

await using var source = NpgsqlDataSource.Create(cs);
```

Authentication material is intentionally omitted. Supply it through an approved identity or credential mechanism.

A production payment API should additionally enforce admission control rather than allowing thousands of asynchronous tasks to wait indefinitely for a database connection.

# **9. High availability, replication and disaster recovery**

## **9.1 Three distinct reliability mechanisms**

Do not confuse:

1. High availability — recovery from infrastructure failures.
2. Read replication — read scaling and additional recovery options.
3. Backups — recovery from data loss, corruption or operational mistakes.

A highly available database can still replicate an incorrect financial update to its standby. Backups and point-in-time recovery remain necessary.

## **9.2 Synchronous HA architecture**

**Banking application cluster**

Database endpoint

**Availability Zone A**

Primary

Read/write transactions

**Availability Zone B**

Standby

Synchronous HA replica

Primary → WAL replication → Standby

Standby → Durability acknowledgment → Primary

Conceptual synchronous HA architecture. Provider-managed quorum and orchestration components are omitted.

Azure PostgreSQL supports managed primary and standby configurations for same-zone or zone-redundant high availability, subject to configuration and regional support. A synchronous HA configuration is designed to preserve acknowledged transactions through supported failure scenarios.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



This does not mean that every imaginable regional failure, disaster or application error has zero data loss.

## **9.3 Synchronous commit latency**

A simplified latency model is:

\\[ T\_{\text{commit}} \approx T\_{\text{engine}} +\max(T\_{\text{local durability}}, T\_{\text{remote durability}}) +T\_{\text{coordination}} \\]

Suppose:

| Component              | Illustrative latency |
| ---------------------- | -------------------- |
| Transaction processing | 0.5 ms               |
| Local WAL durability   | 1.2 ms               |
| Remote durability      | 2.8 ms               |
| Coordination overhead  | 0.3 ms               |

Then:

\\[ T\_{\text{commit}} \approx0.5+\max(1.2,2.8)+0.3 \\]

\\[ T\_{\text{commit}}\approx3.6\ ms \\]

This model assumes local and remote durability work can overlap.

Actual Azure commit paths are provider-specific and must be measured. These values are hypothetical.

## **9.4 Asynchronous read replicas**

```plaintext
Primary PostgreSQL
        |
        +---- WAL stream ----> Read replica A
        |                        Reporting
        |
        +---- WAL stream ----> Read replica B
                                 Analytics
```

Azure read replicas use asynchronous physical replication. Consequently, replicas may temporarily contain an older version of the primary's data. They can support read-heavy workloads and selected disaster recovery architectures.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **HA standby versus read replica**

| Characteristic                    | HA standby                    | Read replica                           |
| --------------------------------- | ----------------------------- | -------------------------------------- |
| Primary objective                 | Availability                  | Read scaling and recovery options      |
| Replication                       | Synchronous HA mechanism      | Asynchronous                           |
| Ordinary application read traffic | Not its purpose               | Supported                              |
| Data freshness                    | Designed around HA durability | Subject to replay delay                |
| Promotion                         | Managed HA procedure          | Explicit supported promotion procedure |
| Financial balance queries         | Primary                       | Only with approved consistency design  |

## **9.5 Replication pipeline**

Physical replication involves several separate stages:

```plaintext
Primary WAL generation
         |
       Sent LSN
         |
         v
Standby WAL reception
         |
       Write LSN
         |
       Flush LSN
         |
       Replay LSN
         |
         v
Changes visible to standby queries
```

These positions may differ.

The fact that WAL has been received or flushed does not necessarily mean all its changes are visible to read-replica queries.

### **Replication lag mathematics**

Let:

- \\(W_t\\) = generated WAL during interval.
- \\(R_t\\) = WAL replayed during interval.
- \\(L_t\\) = current replay backlog.

\\[ L\_{t+1}=\max(0,L_t+W_t-R_t) \\]

Suppose:

\\[ W=40\ MiB/s \\]

\\[ R=25\ MiB/s \\]

Backlog grows by:

\\[ 40-25=15\ MiB/s \\]

After 10 minutes:

\\[ 15\times600=9000\ MiB \\]

Approximately 8.79 GiB of replay backlog accumulates.

0 GiB3 GiB6 GiB9 GiB12 GiB012345678910

If the primary later generates only 10 MiB/s while the replica can apply 40 MiB/s:

\\[ T\_{\text{catchup}} =\frac{9000}{40-10} =300\ seconds \\]

The theoretical catch-up time is five minutes.

## **9.6 Replication slots**

A replication slot helps prevent WAL required by a replication consumer from being recycled prematurely.

The benefit is reliable continuation for replication consumers. The risk is retained WAL accumulating when the consumer stops advancing.

```sql
SELECT
    slot_name,
    slot_type,
    active,
    restart_lsn,
    confirmed_flush_lsn,
    pg_wal_lsn_diff(
        pg_current_wal_lsn(),
        restart_lsn
    ) AS retained_lsn_distance_bytes
FROM pg_replication_slots;
```

Run this primary-oriented diagnostic with appropriate privileges.

The LSN distance is a useful retention indicator, not a direct measurement of the exact disk size occupied by WAL files.

### **Physical versus logical replication**

| Feature             | Physical                     | Logical                                  |
| ------------------- | ---------------------------- | ---------------------------------------- |
| Replication unit    | WAL-based physical changes   | Decoded logical changes                  |
| Database scope      | Cluster-level physical state | Selected publications and tables         |
| Primary purpose     | Standby and recovery         | CDC, integration and migration           |
| Schema handling     | Physical replication         | Requires schema compatibility management |
| Processing overhead | Physical WAL replay          | Decoding and applying logical changes    |

Logical slots may retain WAL as well as visibility-related information required for decoding.

## **9.7 Read-after-write consistency**

Consider a customer who transfers SGD 500.

```plaintext
1. Payment API posts transfer to primary.
2. Primary commits.
3. Customer refreshes account page.
4. API reads from asynchronous replica.
5. Replica has not replayed the transfer.
6. Customer sees an outdated balance.
```

This is not necessarily an ACID violation on the primary. It is a consistency property of the distributed read architecture.

Engineering options include:

- Route authoritative balance reads to the primary.
- Maintain session consistency by routing recent writers to the primary.
- Use an appropriately designed replication-position barrier.
- Expose explicitly stale reporting views.
- Apply business-specific freshness requirements.

Authoritative financial balances should not silently depend on eventual consistency.

## **9.8 Backup and point-in-time recovery**

The recovery architecture must distinguish:

| Recovery requirement        | Appropriate mechanism                       |
| --------------------------- | ------------------------------------------- |
| Primary compute failure     | HA                                          |
| Read workload isolation     | Read replica                                |
| Accidental deletion         | Point-in-time restore                       |
| Incorrect schema deployment | PITR or controlled rollback                 |
| Regional disaster           | Approved cross-region recovery architecture |
| Long-term retention         | Approved long-term backup strategy          |

Azure provides automated backup and point-in-time restoration capabilities. Separate Azure Backup options can support longer retention, with eligibility and feature differences depending on the supported backup mechanism.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



A restore procedure must also restore the operational environment:

- Networking.
- DNS.
- Authentication.
- Database permissions.
- Server parameters.
- Monitoring.
- Application connection configuration.
- Financial reconciliation.

A successfully restored database is not automatically a successfully recovered banking service.

# **10. Mathematical performance and capacity engineering**

## **10.1 Multi-resource capacity model**

Database throughput is bounded by its most restrictive resource.

\\[ X\leq\min( X\_{\text{CPU}}, X\_{\text{memory}}, X\_{\text{connection}}, X\_{\text{IOPS}}, X\_{\text{bandwidth}}, X\_{\text{WAL}}, X\_{\text{contention}} ) \\]

Increasing the capacity of a resource that is not currently limiting throughput may yield little improvement.

## **10.2 CPU service demand**

Let \\(c\\) represent effective CPU cores and \\(D\_{\text{CPU}}\\) represent CPU service seconds per transaction.

\\[ X\_{\text{CPU}}\leq\frac{c}{D\_{\text{CPU}}} \\]

For eight cores and 2 ms of CPU work per transaction:

\\[ X\_{\text{CPU}}\leq\frac{8}{0.002} =4000\ TPS \\]

At a planning utilization target of 70%:

\\[ X\_{\text{target}} =\frac{8\times0.7}{0.002} =2800\ TPS \\]

The 70% target is illustrative. Production headroom should reflect the workload's variability and latency SLO.

## **10.3 Memory accounting**

A conservative planning model is:

\\[ M\_{\text{total}}\approx M\_{\text{shared}}+ M\_{\text{backend-private}}+ M\_{\text{query}}+ M\_{\text{maintenance}}+ M\_{\text{OS}}+ M\_{\text{platform}} \\]

Backend memory:

\\[ M\_{\text{backend-private}} \approx C_bm_b \\]

Where \\(C_b\\) is the number of established PostgreSQL backends.

Query memory:

\\[ M\_{\text{query}} \approx N_a \sum\_{i=1}^{k}m_i p_i \\]

Where:

- \\(N_a\\) = active queries.
- \\(m_i\\) = memory for operation \\(i\\).
- \\(p_i\\) = participating processes for that operation.

This is an upper-envelope approximation, not an exact PostgreSQL memory allocator model.

Shared memory must not be counted repeatedly merely because it appears in multiple process RSS measurements.

### **PostgreSQL memory capacity calculator**

Illustrative assumptions: 8 MiB private memory per backend, two sort-like operations per query and 40% of RAM reserved for shared memory, maintenance, OS and platform overhead.

Server RAM

## **16 GiB**

Established PostgreSQL backends

**200**

Active queries

**32**

Work memory per operation

**32 MiB**

Participants per query

**2**

Modeled memory demand

# **11.96 GiB**

Within budget

Reserved and shared

6.40 GiB

Backend private memory

1.56 GiB

Query working memory

4.00 GiB

Planning estimate only. Actual memory contexts, hash limits, parallel execution and operation lifetimes can differ materially.

## **10.4 Connection occupancy and Little's Law**

For a stable system:

\\[ L=\lambda W \\]

Suppose the banking database holds a connection for 40 ms per transaction and processes 3,000 TPS.

\\[ L=3000\times0.04=120 \\]

The average connection occupancy is 120.

This does not mean that exactly 120 connections will always be sufficient. Arrival variance, slow queries and transaction duration variability create additional queueing.

If the same application unnecessarily holds its connection during an external API call for 200 ms:

\\[ L=3000\times0.2=600 \\]

Connection demand increases fivefold.

**Lesson 68 correlation:** Reducing connection hold time may be more effective than increasing the maximum connection pool size.

## **10.5 Storage read amplification**

If a query returns \\(R\\) rows but reads \\(P\\) database pages:

\\[ A\_{\text{page}} =\frac{P}{R} \\]

If a query returns ten rows while reading 50,000 pages:

\\[ A\_{\text{page}}=5000 \\]

With 8 KiB pages:

\\[ 50{,}000\times8192 =409{,}600{,}000\ bytes \\]

The corresponding logical page-access volume is approximately 390.63 MiB.

Actual physical I/O may be lower due to caching.

## **10.6 Resource-governance example**

Assume the following fictional server and workload:

| Resource           | Effective capacity | Demand per transaction | TPS ceiling |
| ------------------ | ------------------ | ---------------------- | ----------- |
| CPU                | 8,000 CPU-ms/s     | 2 ms                   | 4,000       |
| Storage IOPS       | 6,000              | 3 I/Os                 | 2,000       |
| Storage bandwidth  | 200 MiB/s          | 24 KiB                 | 8,533       |
| WAL throughput     | 32 MiB/s           | 8 KiB                  | 4,096       |
| Active connections | 128                | 50 ms occupancy        | 2,560       |

02.5K5K7.5K10KCPUStorage IOPSBandwidthWALConnections

The predicted bottleneck is storage IOPS.

\\[ X\_{\max}\approx2000\ TPS \\]

Doubling CPU might leave throughput essentially unchanged.

Reducing storage demand from three I/Os to 1.5 I/Os per transaction changes the IOPS ceiling:

\\[ 6000/1.5=4000\ TPS \\]

The connection ceiling of 2,560 TPS would then become the next theoretical bottleneck.

This is the same bottleneck migration principle introduced in Lesson 59.

## **10.7 Queueing and tail latency**

For an idealized M/M/1 system:

\\[ \rho=\frac{\lambda}{\mu} \\]

\\[ W=\frac{1}{\mu-\lambda} \\]

Suppose service capacity is 1,000 requests per second.

| Offered traffic | Utilization | Modeled mean response time |
| --------------- | ----------- | -------------------------- |
| 500/s           | 50%         | 2 ms                       |
| 800/s           | 80%         | 5 ms                       |
| 900/s           | 90%         | 10 ms                      |
| 950/s           | 95%         | 20 ms                      |
| 990/s           | 99%         | 100 ms                     |

0 ms30 ms60 ms90 ms120 ms5065809599

Real PostgreSQL workloads are multi-resource systems with non-exponential arrivals, locks, checkpoints and complex service-time distributions. The M/M/1 model demonstrates nonlinear saturation, rather than accurately predicting production latency.

## **10.8 Storage capacity planning**

\\[ S\_{\text{required}}= S\_{\text{relations}}+ S\_{\text{indexes}}+ S\_{\text{WAL}}+ S\_{\text{temp}}+ S\_{\text{logs}}+ S\_{\text{maintenance}}+ S\_{\text{headroom}} \\]

Time to exhaustion:

\\[ T\_{\text{full}}= \frac{S\_{\text{free}}}{R\_{\text{net growth}}} \\]

For 40 GiB free and retained WAL growing by 15 MiB/s:

\\[ T\_{\text{full}} =\frac{40\times1024}{15} \approx2731\ seconds \\]

Approximately 45.5 minutes.

This estimate assumes a constant growth rate and no concurrent reclaimed space or storage expansion.

## **10.9 Cost engineering**

A useful business-level measure is:

\\[ Cost\_{\text{million}}= \frac{Total\ workload\ cost} {Successful\ business\ transactions} \times10^6 \\]

The denominator should represent successful, financially valid business operations rather than:

- HTTP requests.
- SQL statements.
- Retried payments.
- Failed transactions.
- Duplicate submissions.

A system that processes more SQL statements while producing fewer valid payments can have worse business-level efficiency.

Azure cost estimates must be based on verified regional pricing, storage, backup, replica and network requirements. No current Azure price is assumed in this lesson.

# **11. Observability and PostgreSQL source-code engineering**

## **11.1 Observability architecture**

Banking applicationApplication traces andmetricsPostgreSQL workloadEngine statisticsAzure MonitorMonitoring and incidentcorrelationPerformance diagnosisMeasured remediation

## **11.2 PostgreSQL diagnostic views**

| View                            | Primary diagnostic purpose                |
| ------------------------------- | ----------------------------------------- |
| `pg_stat_activity`              | Session activity and waits                |
| `pg_stat_statements`            | Aggregated statement performance          |
| `pg_stat_database`              | Database counters                         |
| `pg_stat_user_tables`           | Table activity and maintenance indicators |
| `pg_stat_user_indexes`          | Index usage                               |
| `pg_statio_user_tables`         | Relation buffer-access statistics         |
| `pg_stat_io`                    | Categorized I/O activity                  |
| `pg_stat_wal`                   | WAL generation and activity               |
| `pg_stat_checkpointer`          | Checkpoint activity                       |
| `pg_stat_replication`           | Primary-side replication statistics       |
| `pg_replication_slots`          | Slot state and retention indicators       |
| `pg_stat_progress_vacuum`       | Vacuum progress                           |
| `pg_stat_progress_create_index` | Index-build progress                      |

Version considerations include:

- `pg_stat_wal`: PostgreSQL 14 and later.
- `pg_stat_io`: PostgreSQL 16 and later.
- `pg_stat_checkpointer`: PostgreSQL 17 and later.

Columns and semantics can change between major versions. The PostgreSQL statistics documentation for the deployed version is authoritative.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

postgresql.org



## **11.3 Wait-event analysis**

```sql
SELECT
    wait_event_type,
    wait_event,
    COUNT(*) AS sessions
FROM pg_stat_activity
WHERE state = 'active'
GROUP BY
    wait_event_type,
    wait_event
ORDER BY sessions DESC;
```

Typical interpretation categories:

| Wait evidence          | Investigate                                     |
| ---------------------- | ----------------------------------------------- |
| WAL-related I/O        | Commit latency and WAL storage                  |
| Data file reads        | Access paths, cache misses, storage             |
| Lock waits             | Blocking and transaction duration               |
| Lightweight lock waits | Internal shared-resource contention             |
| Client writes          | Slow result consumption or network backpressure |
| Client reads           | Client behavior or idle sessions                |

A null wait event does not prove that a backend is actively consuming CPU. Operating-system scheduling may also be involved.

## **11.4 Identifying blocking transactions**

```sql
SELECT
    blocked.pid AS blocked_pid,
    blocker.pid AS blocker_pid,
    blocked.wait_event_type,
    blocked.wait_event,
    blocker.xact_start AS blocker_xact_start
FROM pg_stat_activity AS blocked
CROSS JOIN LATERAL
    unnest(pg_blocking_pids(blocked.pid))
    AS blockers(pid)
JOIN pg_stat_activity AS blocker
    ON blocker.pid = blockers.pid;
```

Investigate the transaction's business purpose before canceling or terminating its session.

Terminating a settlement or payment-related session can create unknown outcomes that require reconciliation.

## **11.5 Long-running transactions**

```sql
SELECT
    pid,
    application_name,
    state,
    backend_xmin,
    xact_start,
    clock_timestamp() - xact_start AS transaction_age
FROM pg_stat_activity
WHERE xact_start IS NOT NULL
ORDER BY transaction_age DESC;
```

Particularly important:

```plaintext
idle in transaction
```

An application can have no active SQL execution while still retaining a transaction snapshot or locks.

## **11.6 Query resource consumption**

With the `pg_stat_statements` extension appropriately enabled:

```sql
SELECT
    queryid,
    calls,
    total_exec_time,
    mean_exec_time,
    shared_blks_hit,
    shared_blks_read,
    temp_blks_written
FROM pg_stat_statements
ORDER BY total_exec_time DESC
LIMIT 20;
```

Prioritize queries according to total workload impact, not just maximum individual duration.

A 10 ms query executed 10 million times consumes:

\\[ 10{,}000{,}000\times0.01 =100{,}000\ seconds \\]

A 30-second query executed once consumes only 30 elapsed execution seconds.

## **11.7 Azure Monitor and Query Store**

Azure's PostgreSQL Query Store capability provides historical query-performance information. PostgreSQL engine statistics, Azure metrics and application tracing should be correlated instead of treating any one of them as a complete diagnosis.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



| Monitoring layer   | Signals                                           |
| ------------------ | ------------------------------------------------- |
| Application        | Request rate, latency histograms, errors          |
| Npgsql             | Connection acquisition and command duration       |
| PostgreSQL         | Waits, plans, transactions, buffers               |
| Azure compute      | CPU and available memory-related metrics          |
| Azure storage      | I/O consumption and capacity-related metrics      |
| Replication        | Lag, replica health, retained WAL                 |
| Financial platform | Valid payment goodput, duplicates, reconciliation |

## **11.8 Counter delta analysis**

For a cumulative counter \\(C\\):

\\[ Rate= \frac{C(t_2)-C(t_1)} {t_2-t_1} \\]

WAL generation rate can be derived from interval changes in WAL-byte counters.

Handle:

- Counter resets.
- Server restarts.
- Statistics resets.
- Missing samples.
- Failovers.
- Different server identities.
- Delayed statistics publication.

PostgreSQL cumulative statistics are not all updated instantaneously, and statistics visibility can depend on transaction boundaries.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

postgresql.org



## **11.9 Internal source-code investigation**

Useful source locations in PostgreSQL's open-source repository include:

| Source file                                   | Engineering investigation                                |
| --------------------------------------------- | -------------------------------------------------------- |
| `src/backend/tcop/postgres.c`                 | Backend query-processing lifecycle                       |
| `src/backend/optimizer/path/costsize.c`       | Physical operator cost calculations                      |
| `src/backend/executor/execMain.c`             | Executor lifecycle                                       |
| `src/backend/executor/nodeHashjoin.c`         | Hash join execution                                      |
| `src/backend/utils/sort/tuplesort.c`          | Sorting and external sort                                |
| `src/backend/storage/buffer/bufmgr.c`         | Shared buffer management                                 |
| `src/backend/access/heap/heapam.c`            | Heap access and tuple modification                       |
| `src/backend/access/heap/heapam_visibility.c` | Tuple visibility evaluation                              |
| `src/backend/storage/ipc/procarray.c`         | Shared transaction state and snapshot-related operations |
| `src/backend/access/transam/xlog.c`           | WAL and recovery mechanisms                              |
| `src/backend/postmaster/autovacuum.c`         | Autovacuum orchestration                                 |
| `src/backend/access/heap/vacuumlazy.c`        | Heap vacuum processing                                   |
| `src/backend/replication/walsender.c`         | WAL sender processing                                    |
| `src/backend/replication/slot.c`              | Replication-slot lifecycle                               |

Representative routines to investigate include:

```c
HeapTupleSatisfiesMVCC(...)
ReadBufferExtended(...)
XLogInsert(...)
XLogFlush(...)
```

Pin your investigation to the major version and source revision deployed in your environment.

**Evidence limitation:** I verified PostgreSQL behavior against official documentation, but direct retrieval of the selected GitHub source files was unavailable. The table provides a source-navigation roadmap, not a claim of a completed line-by-line source audit.

# **12. BankCloud v0.3 → v0.4 implementation**

## **12.1 Actual inherited package inspection**

The implementation uses your actual BankCloud v0.3 archive, not a reconstructed replacement.

The source archive contained 44 files.

All 44 inherited files were preserved byte-for-byte, including the previous BankCloud implementations, regression evidence, reports and embedded project archives.

| Embedded project | Archived files | Integrity verified |
| ---------------- | -------------- | ------------------ |
| BankDBRE v1.0    | 26             | Yes                |
| BankDDS v1.0     | 57             | Yes                |
| BankPerf v1.0    | 210            | Yes                |

The embedded archive checksums were compared against the inherited manifest.

### **Baseline regression**

Before implementing the new PostgreSQL laboratory:

BankCloud v0.3 baseline

# **45/45**

Inherited tests passed

Embedded projects baseline

# **505/505**

Inherited tests passed

## **12.2 BankCloud architecture evolution**

```plaintext
BankCloud v0.4
|
+-- Existing v0.1 cloud service models
|
+-- Existing v0.2 Azure SQL governance
|
+-- Existing v0.3 MI and VM capacity models
|
+-- New PostgreSQL model
|   +-- Backend connection accounting
|   +-- Query memory accounting
|   +-- Connection admission
|   +-- CPU capacity
|   +-- IOPS and bandwidth
|   +-- Temporary spill estimation
|   +-- Dirty-page accumulation
|   +-- Checkpoint flushing
|   +-- Dead tuples and reclamation
|   +-- Snapshot retention
|   +-- WAL generation and retention
|   +-- Asynchronous replica backlog
|   +-- Storage capacity
|
+-- SQL and C# reference laboratories
|
+-- Complete regression evidence
```

## **12.3 PostgreSQL resource-governance model**

The new Python module is `postgres_lab.py`.

Its default configuration for the non-spilling scenarios uses:

| Model input                  | Value       |
| ---------------------------- | ----------- |
| CPU cores                    | 4           |
| Server RAM                   | 2,048 MiB   |
| Shared memory                | 512 MiB     |
| Other reserved memory        | 256 MiB     |
| Potential clients            | 200         |
| Pooled backend connections   | 32          |
| Maximum PostgreSQL backends  | 100         |
| Active concurrency cap       | 16          |
| CPU demand per operation     | 5 ms        |
| Connection hold time         | 50 ms       |
| WAL generation per operation | 4 KiB       |
| Replica replay capacity      | 1,500 KiB/s |
| Transaction queue capacity   | 1,000       |

These are synthetic model inputs, not the limits of a particular Azure SKU.

### **Memory admission**

The implemented model calculates the backend population and limits active query concurrency by available working memory.

Simplified excerpt:

```python
sessions = min(
    c.clients,
    c.pool or c.clients,
    c.max_backends
)

fixed = c.shared_mib + c.other_mib

backends = min(
    sessions,
    (c.ram_mib - fixed) // c.backend_mib
)

free = (
    c.ram_mib
    - fixed
    - backends * c.backend_mib
)

per_query = (
    min(c.query_mib, c.work_mib)
    * c.operators
    * c.parallel_participants
)

active = min(
    backends,
    c.active_cap,
    free // per_query
)
```

This is an explicit admission model for engineering analysis, not a reproduction of PostgreSQL's actual memory-governance implementation.

### **Execution capacity**

```python
capacity = min(
    cpu_capacity,
    connection_capacity,
    storage_iops_capacity,
    bandwidth_capacity,
    wal_capacity,
    dirty_page_capacity,
    queued_transactions
)
```

Storage admission then conservatively checks whether the potential new tuple versions and WAL will fit.

## **12.4 MVCC and vacuum modeling**

The simulator produces one obsolete tuple per completed synthetic write transaction.

\\[ Completed=Dead\_{\text{remaining}}+ Dead\_{\text{reclaimed}} \\]

An artificially pinned snapshot prevents modeled reclamation for a specified number of simulation ticks.

After that snapshot is released, vacuum can resume eligible reclamation.

Relation space is modeled using a high-water allocation. Reclaiming dead tuples allows reuse but does not automatically shrink the modeled relation.

## **12.5 WAL and replication modeling**

The simulator implements:

\\[ WAL\_{\text{generated}} =WAL\_{\text{replayed}}+ WAL\_{\text{backlog}} \\]

A disconnected replica stops replaying for specified intervals.

The model retains the outstanding WAL backlog and resumes replay when the simulated outage ends.

Its WAL retention estimate deliberately simplifies actual slot restart positions, segment recycling, archiving and checkpoint behavior.

## **12.6 Financial correctness reference implementation**

The package contains a PostgreSQL laboratory implementing:

- Integer monetary amounts.
- Positive transfer amount validation.
- Unique idempotency keys.
- Source and destination account validation.
- Consistent row-lock acquisition order.
- Atomic debit and credit.
- Duplicate submission detection.
- Reconciliation assertions.

The key concurrency rule is consistent account-lock ordering:

```sql
PERFORM id
FROM banklab.account
WHERE id IN (p_src, p_dst)
ORDER BY id
FOR NO KEY UPDATE;
```

Once the applicable locks are held, the operation inserts a uniquely identified transfer and updates both account balances within the same transaction.

The intended invariant is:

\\[ \sum Balance\_{\text{before}} = \sum Balance\_{\text{after}} \\]

For the supplied synthetic fixture:

```plaintext
Total before transfer: 10,000,000 cents
Transfer amount:                500 cents
Total after transfer:  10,000,000 cents
```

A repeat submission with the same request identifier should not debit the account again. Reusing that identifier with different transfer details is rejected.

The SQL implementation is supplied as reproducible reference source. It has not been executed against a PostgreSQL server in this environment.

## **12.7 C# transaction ownership**

The included `PostgresTransfer.cs` reference implements:

- Reusable `NpgsqlDataSource`.
- Bounded concurrent database access.
- Linked cancellation tokens.
- Explicit transaction ownership.
- Typed SQL parameters.
- A controlled command deadline.
- Asynchronous resource disposal.
- Unknown-commit outcome handling.

Conceptually:

```csharp
await gate.WaitAsync(token);

try
{
    await using var connection =
        await data.OpenConnectionAsync(token);

    await using var transaction =
        await connection.BeginTransactionAsync(
            IsolationLevel.ReadCommitted,
            token);

    // Execute idempotent financial operation.

    await transaction.CommitAsync(token);
}
finally
{
    gate.Release();
}
```

Failure during commit is especially important.

A connection failure or timeout does not always establish whether the database committed the transaction.

The application must reconcile the original request ID and payload against the authoritative primary. It must not blindly generate a new payment identifier and retry.

## **12.8 Actual execution capability detection**

The environment was inspected before performing experiments.

| Capability                   | Actual availability |
| ---------------------------- | ------------------- |
| Python execution             | Available           |
| SQLite                       | Available           |
| PostgreSQL server executable | Unavailable         |
| `psql`                       | Unavailable         |
| `pgbench`                    | Unavailable         |
| PostgreSQL Python drivers    | Unavailable         |
| Docker / Podman              | Unavailable         |
| .NET SDK                     | Unavailable         |
| Azure CLI                    | Unavailable         |
| Bicep                        | Unavailable         |
| Terraform                    | Unavailable         |

Consequently:

- No Azure server was provisioned.
- No PostgreSQL benchmark results were fabricated.
- No actual PostgreSQL execution plans are claimed.
- The C# reference was not compiled.
- The previous BankPerf managed runtime validation limitation remains unresolved.
- The infrastructure addition is a design checklist, not validated deployable infrastructure code.

## **12.9 Complete regression results**

All regression suites passed

Actual execution

## **572 / 572**

BankCloud v0.4

67/67

BankPerf v1.0

176/176

BankDDS v1.0

207/207

BankDBRE v1.0

122/122

BankCloud new tests

**22**

Inherited outer files modified

**0**

Final archive files

**68**

The BankCloud tests cover configuration bounds, workload limits, pooling, memory accounting, spilling, transaction conservation, snapshot retention, vacuum reclamation, WAL backlog, replication catch-up, storage pressure, deterministic output and measured SQLite correctness.

The embedded BankPerf and BankDBRE suites were also rerun with ResourceWarning reporting explicitly enabled and allocation tracing.

No ResourceWarning was emitted in those reruns. Previously observed SQLite warnings could not be reproduced here, so their historical root cause remains unconfirmed.

### **Source package and reproducibility**

bankcloud_v04.zip

The verified ZIP contains the implementation, inherited projects, SQL and C# reference source, structured experiment report, regression transcripts, validation manifest and operating instructions.

SHA-256:

```plaintext
dc4b27f6e02241bdb1eb5229b018085f002c38fca5690bb0d4aec5b5d11e809a
```

Run from the extracted directory:

```bash
python -m unittest discover -v

python postgres_lab.py > local-postgres-report.json
```

The Python laboratory requires only the standard library.

# **13. Controlled performance experiments and practical laboratories**

## **13.1 Experiment methodology**

All new simulator cases present the same 5,000 synthetic transactions over 30 modeled seconds.

```plaintext
Seconds 1–20: 250 transactions offered each second
Seconds 21–30: No additional arrivals
```

The final ten seconds permit workload and replication backlogs to drain where resources allow.

A finite transaction queue prevents unbounded accumulation.

## **13.2 Actual executed simulation results**

| Scenario                    | Completed | Rejected | Pending | Modeled TPS |
| --------------------------- | --------- | -------- | ------- | ----------- |
| Pooled                      | 5,000     | 0        | 0       | 166.67      |
| Unpooled                    | 5,000     | 0        | 0       | 166.67      |
| Memory-constrained pooled   | 5,000     | 0        | 0       | 166.67      |
| Memory-constrained unpooled | 1,200     | 3,240    | 560     | 40.00       |
| Pinned snapshot             | 5,000     | 0        | 0       | 166.67      |
| Slow vacuum                 | 5,000     | 0        | 0       | 166.67      |
| Replica outage              | 5,000     | 0        | 0       | 166.67      |
| Moderate spill              | 90        | 3,943    | 967     | 3.00        |
| Large spill                 | 0         | 4,000    | 1,000   | 0.00        |
| Storage pressure            | 3,808     | 1,192    | 0       | 126.93      |

Completed

Rejected

Pending

01.5K3K4.5K6KPooledTight RAM,unpooledModerate spillLarge spillStorage pressure

These are actual outputs from executing the Python model. They are not measured PostgreSQL or Azure throughput.

## **Laboratory 1 — Connection pooling and memory pressure**

Compare the pooled and unpooled scenarios.

| Metric                        | Pooled    | Unpooled  |
| ----------------------------- | --------- | --------- |
| PostgreSQL backend population | 32        | 100       |
| Modeled memory consumption    | 1,280 MiB | 1,824 MiB |
| Active query cap              | 16        | 16        |
| Completed transactions        | 5,000     | 5,000     |

The unpooled case consumes an additional:

\\[ 1824-1280=544\ MiB \\]

Both scenarios complete the full workload because the original memory budget is sufficient.

When RAM is reduced to 1,600 MiB:

| Metric                   | Pooled    | Unpooled  |
| ------------------------ | --------- | --------- |
| Modeled memory demand    | 1,280 MiB | 1,600 MiB |
| Active query concurrency | 16        | 2         |
| Completed transactions   | 5,000     | 1,200     |

Pooled

Unpooled

01.5K3K4.5K6K2,048 MiB RAM1,600 MiB RAM

**Engineering interpretation:** Pooling can appear unnecessary until memory pressure increases. Preserving working memory for active database operations is one reason to limit idle physical sessions.

Actual PostgreSQL does not necessarily enforce the simulator's query admission rules; a real system may instead suffer memory pressure or out-of-memory failures.

## **Laboratory 2 — Long-running transactions and vacuum starvation**

Actual simulation results:

| Scenario                       | Completed updates | Remaining dead tuples |
| ------------------------------ | ----------------- | --------------------- |
| Normal vacuum                  | 5,000             | 0                     |
| Snapshot pinned for 20 seconds | 5,000             | 3,200                 |
| Slow vacuum                    | 5,000             | 3,840                 |

01.5K3K4.5KNormalPinned snapshotSlow vacuum

Both problematic scenarios sustain the nominal workload throughput.

The degradation initially appears in a different dimension: accumulated obsolete versions and increased relation space.

This demonstrates why monitoring throughput without maintenance debt is insufficient.

### **Reproduce against a real isolated PostgreSQL server**

Session A:

```sql
BEGIN ISOLATION LEVEL REPEATABLE READ;

SELECT cents
FROM banklab.account
WHERE id = 1;
```

Session B:

```sql
SELECT banklab.post_transfer(
    '00000000-0000-0000-0000-000000000002',
    1,
    2,
    100
);

VACUUM (VERBOSE) banklab.account;
```

Repeat the read in Session A, inspect visibility behavior, then commit Session A.

Run vacuum again in Session B and compare:

- Visible row values.
- Vacuum output.
- Dead tuple estimates.
- Relation size.
- HOT update statistics.
- Visibility-related state.

This procedure is supplied for later PostgreSQL execution; it was not executed here.

## **Laboratory 3 — Replica outage and WAL retention**

The simulated replica is unavailable for the first 15 seconds.

| Result                           | Value      |
| -------------------------------- | ---------- |
| Completed synthetic transactions | 5,000      |
| Peak end-of-tick replica backlog | 14,800 KiB |
| Final replica backlog            | 0 KiB      |
| Peak end-of-tick disk accounting | 30,076 KiB |

The replica catches up after service returns, but the primary temporarily experiences additional retained WAL pressure.

When the model's storage capacity is restricted to 22,000 KiB:

| Metric                     | Result     |
| -------------------------- | ---------- |
| Completed transactions     | 3,808      |
| Rejected transactions      | 1,192      |
| Ending queued transactions | 0          |
| Peak modeled disk usage    | 21,998 KiB |

The simulator deliberately stops admitting work that would exceed its modeled storage limit. A real PostgreSQL server's disk-full behavior is not necessarily equivalent to this clean admission-control policy.

## **Laboratory 4 — Query memory and temporary storage**

The model compares an operator demand within `work_mem` against demands requiring temporary-file traffic.

The moderate-spill case completes only 90 operations; the large-spill case completes none.

The second result reveals an intentional limitation of the implementation:

**Every modeled transaction must fit inside the resource budget of a single simulation tick.**

A real PostgreSQL query that needs more than one second of I/O does not automatically have zero execution capacity. It continues across time, potentially spilling and consuming resources over multiple seconds.

Therefore, these results demonstrate pressure on modeled admission capacity, not literal PostgreSQL query-execution performance.

### **Reproduce on PostgreSQL**

The package contains a deterministic synthetic reporting fixture with 100,000 rows.

The supplied plan laboratory compares:

- Selective account queries.
- Queries against a highly frequent account.
- Index-assisted execution.
- Index-only scan candidates.
- Sorting under different memory settings.

```sql
BEGIN;

SET LOCAL work_mem = '64kB';

EXPLAIN (
    ANALYZE,
    BUFFERS,
    SETTINGS
)
SELECT *
FROM banklab.report_fixture
ORDER BY cents, id;

ROLLBACK;
```

Then:

```sql
BEGIN;

SET LOCAL work_mem = '32MB';

EXPLAIN (
    ANALYZE,
    BUFFERS,
    SETTINGS
)
SELECT *
FROM banklab.report_fixture
ORDER BY cents, id;

ROLLBACK;
```

Compare actual sort method, temporary block activity and elapsed execution time.

Do not change server-wide `work_mem` solely from the results of one isolated query.

## **Laboratory 5 — Actual measured SQLite WAL experiment**

Because PostgreSQL was unavailable, I also executed a bounded local SQLite experiment to demonstrate snapshot retention and checkpoint blocking.

SQLite storage and concurrency internals differ materially from PostgreSQL. This experiment is a conceptual comparison, not a PostgreSQL substitute.

The experiment:

1. Created a disposable SQLite database in WAL mode.
2. Opened a reader transaction.
3. Captured an initial balance.
4. Executed 200 committed writer updates.
5. Verified that the open reader still saw its original snapshot.
6. Attempted a passive checkpoint.
7. Released the reader.
8. Truncated the WAL and verified the final balance.

Three independent trials were performed.

| Measurement                      | Trial 1   | Trial 2   | Trial 3   |
| -------------------------------- | --------- | --------- | --------- |
| Committed updates                | 200       | 200       | 200       |
| Initial value                    | 1,000     | 1,000     | 1,000     |
| Value seen by retained snapshot  | 1,000     | 1,000     | 1,000     |
| Final value after reader release | 1,200     | 1,200     | 1,200     |
| WAL size with retained reader    | 824,032 B | 824,032 B | 824,032 B |
| WAL size after truncation        | 0 B       | 0 B       | 0 B       |
| Writer update elapsed time       | 3.270 ms  | 0.954 ms  | 1.117 ms  |

### **Actual SQLite WAL file size**

Consistent across all three small local trials

Reader snapshot retained

# **804.72 KiB**

Reader released and WAL truncated

Remaining WAL file size

# **0 B**

The observed timing differences between trials are not sufficient for a controlled database throughput conclusion. The workload is tiny and the operating environment is shared.

The validated result is snapshot correctness and the observed WAL retention/truncation behavior of SQLite.

## **Laboratory 6 — PostgreSQL local performance validation**

On an authorized development machine with compatible PostgreSQL tools, create a new disposable database.

After configuring the connection environment for that database:

```bash
psql -X \
  -v ON_ERROR_STOP=1 \
  -f sql/postgres-lab.sql
```

Then:

```bash
psql -X \
  -v ON_ERROR_STOP=1 \
  -f sql/postgres-plan-lab.sql
```

For an independent standard `pgbench` experiment, initialize a separate disposable benchmark database:

```bash
pgbench -i -s 10 bankbench
```

Bounded concurrency tests:

```bash
pgbench -c 4 -j 2 -T 30 -P 5 bankbench
pgbench -c 16 -j 4 -T 30 -P 5 bankbench
pgbench -c 32 -j 4 -T 30 -P 5 bankbench
```

Record:

- Completed transactions.
- TPS.
- Latency.
- Failed operations.
- CPU consumption.
- WAL generation.
- Read and write activity.
- Lock waits.
- Temporary-file demand.

Standard `pgbench` traffic is a performance workload, not a complete production banking application or financial correctness test.

These commands were not executed in the current environment.

# **14. Enterprise banking architecture and production scenarios**

## **14.1 Reference banking architecture**

**Digital banking channels**

Mobile · Internet banking · Corporate payments

Payments API

Ledger service

Settlement

Bounded data access · Npgsql · PgBouncer

**PostgreSQL primary**

Authoritative transactions and balances

**HA standby**

Managed availability

Asynchronous replication ↓

Reporting read replica

CDC and analytics integration

Backup · Disaster recovery · Monitoring · Reconciliation

## **14.2 Scenario A — Month-end settlement overload**

Symptoms:

- Settlement duration rises from 20 to 90 minutes.
- Payment API p99 latency increases.
- CPU remains below its configured alert threshold.
- Temporary storage activity increases.

Possible causes:

- Large aggregation spills.
- Stale statistics.
- Competition for storage bandwidth.
- Excessive parallel query concurrency.
- Long-running settlement transactions.
- Reduced maintenance capacity.

Investigation:

1. Identify expensive normalized queries.
2. Inspect actual execution plans.
3. Compare estimated and actual rows.
4. Measure temporary-file traffic.
5. Inspect PostgreSQL wait events.
6. Correlate Azure storage consumption.
7. Isolate reporting and OLTP workloads where appropriate.
8. Validate settlement totals before accepting any optimization.

## **14.3 Scenario B — Connection exhaustion during horizontal scaling**

Application autoscaling increases service instances from 20 to 100.

Each instance has a maximum connection pool size of 50.

```plaintext
Before: 20 × 50  = 1,000 potential connections
After:  100 × 50 = 5,000 potential connections
```

The number of potential physical connections increases fivefold even if database transaction volume does not.

Remediation options:

- Calculate a platform-wide connection budget.
- Limit per-service concurrency.
- Reduce connection hold times.
- Use appropriate PgBouncer pooling.
- Introduce bounded application admission.
- Prevent retries from amplifying the overload.

This directly correlates with Lessons 65, 68, 71 and 72.

## **14.4 Scenario C — Vacuum cannot keep up**

Symptoms:

- Relation sizes increase continuously.
- Query latency gradually deteriorates.
- Dead tuple counts increase.
- Autovacuum workers remain active.

Potential root causes:

- Generation rate exceeds reclamation rate.
- Long-lived transactions retain snapshots.
- Replication feedback prevents reclamation.
- Large relations monopolize vacuum capacity.
- Scale-factor settings are unsuitable for the update rate.

The correct remediation depends on which mechanism is preventing effective cleanup.

## **14.5 Scenario D — CDC consumer outage**

A logical replication consumer stops processing.

The primary continues generating WAL.

Risks include:

- Retained WAL growth.
- Storage exhaustion.
- Interrupted writes.
- Failed CDC recovery.
- Inconsistent downstream projections.

Do not drop a replication slot solely to free storage before determining how the consumer will recover its required events.

Possible mitigation:

- Restore consumer throughput.
- Temporarily reduce nonessential write traffic.
- Increase supported storage headroom.
- Repair the consumer.
- Rebuild the subscription through an approved reconciliation process if required.

## **14.6 Scenario E — Unknown transfer outcome during failover**

HA StandbyPostgreSQL PrimaryPayment APIHA StandbyPostgreSQL PrimaryPayment APIConnection fails before response reaches APITransfer with request UUIDDebit and creditWAL replicationDurability acknowledgmentMark outcome unknownAfter supported promotion, reconcile original UUIDAuthoritative transfer status

Correct handling requires:

- Stable request identity.
- Durable uniqueness constraints.
- Payload verification.
- Bounded retries.
- Reconciliation against the authoritative database.
- No duplicate debit.

Performance optimization must never compromise these rules.

# **15. Production runbooks, architectural decisions and risk management**

## **15.1 Runbook — Database latency regression**

| Step | Action                      | Evidence                                        |
| ---- | --------------------------- | ----------------------------------------------- |
| 1    | Confirm customer impact     | API p95/p99, errors, valid payment rate         |
| 2    | Identify affected workload  | Query IDs, traces, application versions         |
| 3    | Check connection saturation | Pool wait time, sessions, active backends       |
| 4    | Identify dominant waits     | `pg_stat_activity`                              |
| 5    | Inspect query plans         | Actual rows, buffers, spills                    |
| 6    | Inspect WAL and storage     | WAL rate, checkpoint behavior, storage pressure |
| 7    | Inspect maintenance         | Dead tuples, transaction age, vacuum progress   |
| 8    | Apply bounded mitigation    | Connection limits, workload isolation           |
| 9    | Validate improvement        | Same workload and correctness invariants        |
| 10   | Document root cause         | Incident review and permanent remediation       |

## **15.2 Runbook — Storage pressure**

Measure:

```plaintext
Relation size
+ Index size
+ Retained WAL
+ Temporary files
+ Logs
+ Maintenance workspace
```

Then determine:

- Current free space.
- Growth rate.
- Time to exhaustion.
- Dominant growth component.
- Replica and replication-slot status.
- Running maintenance operations.

Avoid indiscriminate `VACUUM FULL`, index rebuilds or large data-rewrite operations when storage is already constrained. Such operations may require additional space.

## **15.3 Runbook — Planned failover**

### **Before**

- Confirm HA health.
- Check replication status.
- Validate application reconnection behavior.
- Pause or coordinate sensitive batch operations.
- Capture financial reconciliation checkpoints.
- Establish an incident-change communication channel.

### **During**

- Observe endpoint availability.
- Track failed and unknown-outcome transactions.
- Apply bounded connection retries.
- Prevent retry storms.
- Monitor new primary readiness.

### **After**

- Validate authoritative balances.
- Reconcile payment identifiers.
- Check connection-pool recovery.
- Confirm replication topology.
- Verify throughput and tail latency.
- Measure actual recovery time.

## **15.4 Runbook — Autovacuum backlog**

Dead tuples increasingOld snapshots present?Investigate transactionownershipVacuum running?Review thresholds andschedulesReclamation sufficient?Review vacuum capacity andI/O pressureMonitor backlog drainResolve safely and validateYesNoNoYesNoYes

## **15.5 Service-model decision matrix**

| Requirement                           | Azure PostgreSQL            | PostgreSQL on Azure VM   | Azure SQL Database     | Azure SQL MI                    |
| ------------------------------------- | --------------------------- | ------------------------ | ---------------------- | ------------------------------- |
| PostgreSQL application compatibility  | Strong                      | Strong                   | Requires migration     | Requires migration              |
| Managed database infrastructure       | Yes                         | No                       | Yes                    | Yes                             |
| OS-level customization                | Limited                     | Strong                   | Limited                | Limited                         |
| Extension flexibility                 | Supported extensions        | Greater control          | Different ecosystem    | Different ecosystem             |
| Existing SQL Server instance features | Not equivalent              | Not equivalent           | Limited relative to MI | Stronger instance compatibility |
| PostgreSQL internal tuning            | Supported server parameters | Full operational control | Different engine       | Different engine                |
| Operational responsibility            | Lower                       | Higher                   | Lower                  | Lower than SQL Server VM        |

### **Engineering choice**

Use Azure PostgreSQL Flexible Server when:

- PostgreSQL compatibility is a requirement.
- Supported extensions are sufficient.
- A managed operational model is preferred.
- Existing workload requirements align with supported Azure service characteristics.

Use self-managed PostgreSQL on a VM when justified requirements genuinely need additional operating-system, extension, topology or storage control that the managed service cannot provide.

That additional control comes with additional maintenance and reliability obligations.

## **15.6 Architecture decision records**

The following IDs continue the numbering from Lesson 77.

| ADR       | Decision                                                                                               |
| --------- | ------------------------------------------------------------------------------------------------------ |
| CLOUD-061 | Prefer managed PostgreSQL for compatible banking workloads requiring reduced infrastructure operations |
| CLOUD-062 | Treat authoritative financial reads separately from stale reporting reads                              |
| CLOUD-063 | Enforce explicit business-service and database connection budgets                                      |
| CLOUD-064 | Use workload-specific query-memory configuration                                                       |
| CLOUD-065 | Preserve durable commit semantics                                                                      |
| CLOUD-066 | Monitor replication slots and WAL retention                                                            |
| CLOUD-067 | Treat autovacuum as a first-class capacity consumer                                                    |
| CLOUD-068 | Use idempotency identifiers for uncertain transaction outcomes                                         |
| CLOUD-069 | Validate PITR and failover through recovery exercises                                                  |
| CLOUD-070 | Separate synthetic modeling, local measurements and cloud evidence                                     |

### **ADR example — CLOUD-063**

**Context:** Multiple horizontally scaled banking services establish independent database connection pools.

**Decision:** Apply a platform-wide database connection budget, application concurrency limits and appropriately configured connection pooling.

**Consequences:**

- Lower backend memory amplification.
- More predictable connection admission.
- Potential additional queueing at the pooler.
- Need to validate session and prepared-statement compatibility.
- Need to monitor pooler saturation independently of database saturation.

## **15.7 Risk register**

| Risk                               | Severity | Primary mitigation                              |
| ---------------------------------- | -------- | ----------------------------------------------- |
| Duplicate financial transaction    | Critical | Idempotency and reconciliation                  |
| Stale authoritative balance        | Critical | Primary-consistent read strategy                |
| WAL-related storage exhaustion     | High     | Slot monitoring and storage headroom            |
| Transaction ID maintenance failure | Critical | Freeze and vacuum monitoring                    |
| Connection amplification           | High     | Connection budgeting                            |
| Query-memory exhaustion            | High     | Workload-specific memory and concurrency limits |
| Reporting workload impacts OLTP    | High     | Workload isolation                              |
| Unverified disaster recovery       | Critical | Restore and failover exercises                  |
| Sensitive data in diagnostics      | High     | Restricted telemetry and access                 |
| Excessive cloud cost               | Medium   | Cost per valid business operation               |

## **15.8 Technical debt**

| ID           | Unresolved engineering item                                                         |
| ------------ | ----------------------------------------------------------------------------------- |
| CLOUD-TD-071 | Execute PostgreSQL SQL laboratories on a compatible server                          |
| CLOUD-TD-072 | Capture actual execution plans and WAL statistics                                   |
| CLOUD-TD-073 | Compile and validate the Npgsql reference implementation                            |
| CLOUD-TD-074 | Validate real PgBouncer pooling behavior                                            |
| CLOUD-TD-075 | Collect Azure Monitor performance evidence from an approved test server             |
| CLOUD-TD-076 | Execute managed HA and regional recovery experiments                                |
| CLOUD-TD-077 | Validate PostgreSQL infrastructure configuration through deployable IaC             |
| CLOUD-TD-078 | Extend simulation to support transactions spanning multiple ticks                   |
| CLOUD-TD-079 | Model actual replication-slot restart positions and vacuum horizons more faithfully |
| CLOUD-TD-080 | Resolve historical inherited SQLite ResourceWarning origins if reproduced           |

## **15.9 Explicit implementation limitations**

BankCloud v0.4 is an educational capacity and lifecycle simulator, not a PostgreSQL-compatible database engine or Azure performance emulator.

Its principal modeling decisions are:

- One-second aggregate resource accounting.
- One obsolete tuple per completed synthetic write.
- Simplified fixed-size backend and query memory.
- Conservative snapshot retention.
- Abstract dirty-page flushing and vacuum costs.
- Simplified WAL retention based on replica replay backlog.
- No detailed WAL generation by vacuum.
- No full multi-tick transaction execution.
- No modeled provider billing or exact Azure SKU limits.

These simplifications were selected to isolate engineering relationships and preserve reproducibility.

No PostgreSQL-specific measurement, managed-runtime compatibility, cloud provisioning or historical warning root-cause resolution is claimed without evidence.

# **16. Engineering synthesis and curriculum continuity**

## **16.1 Correlation with previous lessons**

| Previous lesson                 | Relationship to Azure PostgreSQL                  |
| ------------------------------- | ------------------------------------------------- |
| 23 — B-Tree Implementation      | Index structure and access amplification          |
| 24 — Buffer Pool Implementation | Shared-buffer management and dirty pages          |
| 25 — Query Execution Engine     | Scans, joins, sorting and aggregation             |
| 26 — Query Optimizer            | Cost estimation and access-path selection         |
| 27 — Cardinality Estimation     | Statistics, skew and plan selection               |
| 28 — Transaction Manager        | MVCC and isolation                                |
| 29 — Lock Manager               | Contention and transaction blocking               |
| 30 — WAL and Recovery           | Durable commits and crash recovery                |
| 37 — Replication Internals      | WAL streaming and replay                          |
| 39 — Capacity Planning          | Multi-resource throughput ceilings                |
| 40 — Observability              | Waits, metrics and diagnostic correlation         |
| 46 — Consistency Models         | Handling stale replica reads                      |
| 49 — Distributed Transactions   | Unknown outcomes and financial correctness        |
| 55 — Change Data Capture        | Logical replication and retained WAL              |
| 60 — Operating System           | Backend processes and storage behavior            |
| 61 — CPU and Memory             | Memory demand and CPU service cost                |
| 62 — Network Performance        | Database RTT and replication                      |
| 64 — Garbage Collection         | Application allocation and result materialization |
| 65 — Async and Thread Pool      | Bounded asynchronous data access                  |
| 67 — EF Core                    | Query shape and transaction duration              |
| 68 — ADO.NET and Pooling        | Connection acquisition and reuse                  |
| 72 — Kubernetes                 | Scaling-induced connection amplification          |
| 73 — Distributed Tracing        | End-to-end database attribution                   |
| 76 — Azure SQL                  | Managed database resource engineering             |
| 77 — SQL MI and VM              | Service-model and infrastructure trade-offs       |

## **16.2 Principal engineering conclusions**

1. PostgreSQL performance is constrained by multiple interacting resources.
2. Server memory cannot be calculated using `shared_buffers` and `work_mem` alone.
3. Idle connections still consume backend resources.
4. Connection pooling and concurrency limiting solve different problems.
5. MVCC improves concurrency but introduces tuple-version maintenance requirements.
6. Long-running transactions can prevent space reclamation.
7. WAL connects transaction durability, checkpoints, replication, storage and recovery.
8. Read replicas introduce consistency decisions at the application architecture level.
9. A high-availability standby is not a replacement for backups or disaster recovery.
10. Execution plans must be correlated with resource consumption and business workload impact.
11. Performance experiments must distinguish modeled behavior from measured engine behavior.
12. Financial correctness, transaction durability and recoverability are engineering invariants.

## **16.3 Official technical references**

### **Microsoft Azure**

- [Azure Database for PostgreSQL Flexible Server overview](https://learn.microsoft.com/azure/postgresql/flexible-server/overview?utm_source=chatgpt.com)
- [Compute options](https://learn.microsoft.com/en-us/azure/postgresql/flexible-server/concepts-compute-storage?utm_source=chatgpt.com)
- [Storage options](https://learn.microsoft.com/en-us/azure/postgresql/flexible-server/concepts-storage?utm_source=chatgpt.com)
- [High availability](https://learn.microsoft.com/en-us/azure/postgresql/high-availability/concepts-high-availability?utm_source=chatgpt.com)
- [PgBouncer](https://learn.microsoft.com/en-us/azure/postgresql/flexible-server/concepts-pgbouncer?utm_source=chatgpt.com)
- [Read replicas](https://learn.microsoft.com/en-us/azure/postgresql/flexible-server/concepts-read-replicas?utm_source=chatgpt.com)
- [Backup and restore](https://learn.microsoft.com/en-us/azure/postgresql/flexible-server/concepts-backup-restore?utm_source=chatgpt.com)
- [Query Store](https://learn.microsoft.com/en-us/azure/postgresql/monitor/concepts-query-store?utm_source=chatgpt.com)

### **PostgreSQL internals**

- [Concurrency control and MVCC](https://www.postgresql.org/docs/17/mvcc-intro.html?utm_source=chatgpt.com)
- [Resource consumption parameters](https://www.postgresql.org/docs/17/runtime-config-resource.html?utm_source=chatgpt.com)
- [Write-ahead log configuration](https://www.postgresql.org/docs/17/runtime-config-wal.html?utm_source=chatgpt.com)
- [Routine vacuuming](https://www.postgresql.org/docs/current/routine-vacuuming.html?utm_source=chatgpt.com)
- [Visibility Map](https://www.postgresql.org/docs/17/storage-vm.html?utm_source=chatgpt.com)
- [Database activity monitoring](https://www.postgresql.org/docs/17/monitoring-stats.html?utm_source=chatgpt.com)

### **Application engineering**

- [Npgsql basic usage](https://www.npgsql.org/doc/basic-usage.html?utm_source=chatgpt.com)
- [Azure PostgreSQL managed identity authentication](https://learn.microsoft.com/en-us/azure/postgresql/flexible-server/how-to-connect-with-managed-identity?utm_source=chatgpt.com)

## **Curriculum progress**

## **Phase 06 — Cloud Data Platform Engineering**

In progress

Overall curriculum progress

# **75%**

78 of 104 lessons

75 — Cloud Database Architecture & Service Models

76 — Azure SQL Performance Engineering

77 — Azure SQL Managed Instance & SQL Server VM

78 — Azure PostgreSQL Engineering

**79 — Azure Cosmos DB Engineering**

## **Next lesson — Lesson 79: Azure Cosmos DB Engineering**

The next lesson transitions from managed relational database engineering to globally distributed NoSQL database architecture.

It will include:

- Cosmos DB architecture and resource hierarchy.
- Logical and physical partitioning.
- Request Units and resource governance.
- Partition-key selection.
- Hot partitions and partition skew.
- Consistency levels and session tokens.
- Global distribution and multi-region writes.
- Conflict resolution.
- Indexing architecture and indexing policies.
- Composite and spatial indexes.
- Point reads versus queries.
- Cross-partition execution.
- Autoscale and provisioned throughput.
- Change Feed.
- Transactional batches.
- Optimistic concurrency and ETags.
- Retry behavior and HTTP 429 throttling.
- Multi-tenant workload isolation.
- Detailed mathematical capacity and cost models.
- Enterprise banking use cases.
- BankCloud v0.4 to v0.5 implementation.
- Actual inherited regression testing and controlled experiments.

### **Prompt for continuing**

Start Lesson 79 — Azure Cosmos DB Engineering. Follow the complete Lesson 79 prompt from Lesson 78, including BankCloud v0.4 to v0.5 implementation based on the actual previous package, complete regression testing, Request Unit governance, partitioning, consistency, replication, indexing and controlled Cosmos DB experiments where supported. No knowledge assessment. Do not include a separate Lesson deliverables section.

&#x20;Copy prompt
