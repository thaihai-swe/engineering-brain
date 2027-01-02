# **Lesson 76 — Azure SQL Performance Engineering**

# **Phase 06 — Cloud Data Platform Engineering**

## **1. Azure SQL Database fundamentals**

### **1.1 From SQL Server performance to Azure SQL performance**

Azure SQL Database combines the SQL Server relational database engine with a managed cloud infrastructure and service-specific resource-governance architecture.

The database performance principles established in Lessons 01–32 remain applicable:

- Cost-based query optimization and cardinality estimation.
- Execution plans and physical operators.
- B-tree indexes and columnstore indexes.
- Buffer management and memory grants.
- Transaction logging and recovery.
- Locking, blocking and row versioning.
- Parallel execution and worker scheduling.
- Query Store and execution-plan regression analysis.

However, Azure SQL introduces additional performance boundaries that must be understood independently of the database engine.

**Application performance**

ASP.NET Core, EF Core, ADO.NET, connection pools

**Connectivity architecture**

DNS, TLS, authentication, gateway and routing

**SQL execution engine**

Optimizer, operators, transactions and scheduling

**Resource governance**

CPU, memory, workers, sessions, IOPS and log rate

**Service-tier architecture**

General Purpose, Business Critical and Hyperscale

**Azure infrastructure**

Compute, storage, networking and availability

A query can have an efficient execution plan and still experience poor performance because its database has exhausted a service-level resource budget.

### **1.2 The fundamental Azure SQL performance equation**

We can model application-observed database latency as:

\\[ T\_{total}= T\_{pool} +T\_{connect} +T\_{network} +T\_{queue} +T\_{execute} +T\_{governance} +T\_{commit} +T\_{materialize} \\]

These terms represent conceptual, non-overlapping latency components when measured appropriately.

| Component                | Potential bottleneck                      |
| ------------------------ | ----------------------------------------- |
| Connection pool          | Pool exhaustion                           |
| Connection establishment | Authentication, DNS and TLS               |
| Network                  | Gateway routing and round trips           |
| Queueing                 | Worker or CPU saturation                  |
| Execution                | Inefficient SQL and execution plans       |
| Resource governance      | Service-tier resource limits              |
| Commit                   | Transaction-log and replication latency   |
| Materialization          | Serialization and application allocations |

The objective is not merely to minimize SQL execution time. It is to maximize validated business goodput while satisfying latency, reliability, correctness and cost constraints.

### **1.3 Azure SQL logical architecture**

Azure subscriptionResource groupAzure SQL logical serverStandalone database AStandalone database BElastic poolDatabase CDatabase DDatabase E

An Azure SQL logical server is an administrative and connectivity boundary. It should not be interpreted as a conventional SQL Server instance running on a single customer-controlled virtual machine.

Databases associated with the same logical server do not necessarily share a physical compute host.

### **1.4 Database deployment models**

| Model                      | Resource allocation                      | Suitable workload                           |
| -------------------------- | ---------------------------------------- | ------------------------------------------- |
| Single database            | Individually configured resources        | Dedicated application database              |
| Elastic pool               | Shared pool-level resources              | Multiple databases with variable demand     |
| Serverless single database | Elastic compute within configured limits | Intermittent or variable workload           |
| Hyperscale database        | Disaggregated compute and storage        | Large databases and scalable read workloads |

### **1.5 Performance engineering versus infrastructure scaling**

Consider a payment database generating 100 KiB of transaction-log data per payment.

If its log-processing budget is 20 MiB/s:

\\[ X\_{log}=\frac{20\times1024}{100} =204.8\ payments/s \\]

Doubling CPU capacity does not necessarily improve this limit.

Reducing transaction-log demand to 50 KiB per payment would theoretically double log-limited capacity, assuming no other bottleneck becomes dominant.

This is the fundamental relationship between workload optimization and cloud resource governance.

## **2. Azure SQL purchasing models and service-tier architecture**

### **2.1 DTU versus vCore**

The Database Transaction Unit (DTU) model combines multiple resource dimensions into a bundled capacity abstraction.

The vCore model exposes compute capacity more explicitly, alongside hardware, storage and service-tier choices.

| Dimension             | DTU model                | vCore model                                    |
| --------------------- | ------------------------ | ---------------------------------------------- |
| Compute abstraction   | Bundled DTUs             | Virtual cores                                  |
| Resource transparency | Lower                    | Higher                                         |
| Service tiers         | Basic, Standard, Premium | General Purpose, Business Critical, Hyperscale |
| Serverless            | No                       | Supported tiers                                |
| Capacity planning     | Workload benchmarking    | Resource demand and benchmarking               |
| Licensing options     | Bundled model            | Eligible licensing benefits where applicable   |

There is no universal performance-equivalent DTU-to-vCore conversion. Administrative quota conversion rules should not be confused with workload performance equivalence.

### **2.2 General Purpose architecture**

Application and SQL endpoint

**SQL compute**

Query execution · Buffer pool · Transactions

Remote storage I/O

Data files

Log files

Conceptual General Purpose architecture.

Performance characteristics include dependence on remote storage latency, buffer-cache effectiveness, storage throughput and transaction-log behavior.

Suitable candidates include general transactional applications and workloads without exceptionally demanding storage latency requirements.

### **2.3 Business Critical architecture**

**Primary SQL compute**

Local SSD storage

Replica coordination

Secondary A

Local storage

Secondary B

Local storage

Secondary C

Local storage

Illustrative replica-based architecture; topology depends on service configuration.

Business Critical is designed for workloads requiring high transactional performance, low storage latency and strong availability capabilities.

Local storage reduces some remote page-access costs. It does not eliminate transaction-log flush latency, replication coordination, locking or CPU contention.

### **2.4 Hyperscale architecture**

Primary compute

HA compute

Named read replica

Transaction-log service

Page server 1

Page server 2

Page server N

Durable distributed storage and snapshots

Conceptual component relationships, not the exact proprietary communication protocol.

Hyperscale separates compute, log processing and page-serving infrastructure. Its design enables compute changes without relocating the entire database and supports independently configured read replicas.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



An important consequence is that database size and compute scaling are less tightly coupled than in conventional database architectures.

### **2.5 Service-tier comparison**

| Property                  | General Purpose         | Business Critical        | Hyperscale                     |
| ------------------------- | ----------------------- | ------------------------ | ------------------------------ |
| Data storage architecture | Remote                  | Local replica storage    | Disaggregated                  |
| Read latency sensitivity  | Remote I/O and cache    | Local I/O and cache      | Cache and page-server access   |
| Compute scaling           | Service-managed         | Service-managed          | Disaggregated scaling          |
| Read scaling              | Configuration-dependent | Readable replica options | Named and other replicas       |
| Backup architecture       | Managed backups         | Managed backups          | Snapshot-oriented architecture |
| Typical workload          | General OLTP            | Latency-sensitive OLTP   | Large or growing OLTP/HTAP     |

A service tier is an architectural decision, not merely a performance ranking.

### **2.6 Provisioned versus serverless compute**

Provisioned compute maintains configured capacity. Serverless compute adjusts capacity within a configured range and uses consumption-based compute billing.

Microsoft's current documentation identifies General Purpose and Hyperscale as supporting serverless compute. The retrieved FAQ also identifies Hyperscale auto-pause and auto-resume as preview functionality. Availability and feature status should be rechecked before deployment.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



| Characteristic             | Provisioned       | Serverless                      |
| -------------------------- | ----------------- | ------------------------------- |
| Capacity                   | Configured        | Elastic within bounds           |
| Warm-up exposure           | Generally lower   | Potentially significant         |
| Idle compute consumption   | Persistent        | Can decrease                    |
| Predictability             | Higher            | Workload-dependent              |
| Suitable payment authority | Often appropriate | Requires careful SLO validation |
| Development databases      | Appropriate       | Potentially cost-efficient      |

## **3. Azure SQL connectivity and network performance**

### **3.1 Gateway architecture**

Azure SQL Database applications normally connect using a logical server endpoint:

```plaintext
bank-sql.database.windows.net
```

The service handles routing to the appropriate database compute.

Two important connection policies are proxy and redirect.

**Proxy**

Application

Gateway

Database compute

Gateway remains in the data path.

**Redirect**

Application

Initial routing

Database compute

Subsequent communication uses redirected connectivity.

Redirect can reduce intermediary network overhead. It may require different network rules depending on the connectivity configuration.

Consult the current [Azure SQL connectivity architecture](https://learn.microsoft.com/en-us/azure/azure-sql/database/connectivity-architecture?utm_source=chatgpt.com) before configuring firewall rules.

### **3.2 Connection establishment**

Azure SQL endpointIdentity providerDNSConnection poolApplicationAzure SQL endpointIdentity providerDNSConnection poolApplicationalt[Existing eligible connection][New physical connection]OpenAsyncReused connectionResolve hostnameAcquire authentication token if neededTCP, TLS and TDS loginAuthenticated connectionConnectionExecute parameterized SQLResultDispose logical connection

The sequence is conceptual. Token acquisition, caching, TLS negotiation and routing depend on the client and authentication configuration.

### **3.3 Private endpoint architecture**

A secure banking application should evaluate:

- Private endpoint connectivity.
- Private DNS resolution.
- Public network access restrictions.
- Managed identity authentication.
- Database-level authorization.
- TLS certificate validation.
- Approved network routes.

A private endpoint alone does not establish database authorization or disable public access.

### **3.4 Connection pooling and round-trip amplification**

Suppose an application executes 25 sequential SQL statements over a 3 ms RTT connection.

\\[ T\_{network}\approx25(3)=75ms \\]

Reducing the operation to three round trips reduces this component to:

\\[ T\_{network}\approx3(3)=9ms \\]

The theoretical saving is 66 ms, excluding execution and serialization changes.

This is why the EF Core N+1 problem from Lesson 67 becomes especially important in cloud deployments.

## **4. Azure SQL resource-governance internals**

### **4.1 Hierarchical resource governance**

Azure SQL uses a cloud-specific extension of SQL Server resource-governance mechanisms, with limits applied at several infrastructure and database workload levels.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



**Infrastructure and process boundaries**

Compute, operating system and storage

**Resource pool**

Shared resource allocation

**Workload group**

Database and workload limits

**Session and request**

Execution and admission

**Physical operators**

CPU, memory, I/O and log demand

### **4.2 Independent resource boundaries**

| Resource           | Common cause of saturation          | Potential consequence     |
| ------------------ | ----------------------------------- | ------------------------- |
| CPU                | Expensive operators and compilation | Runnable queue growth     |
| Memory             | Large grants and concurrent queries | Grant waits or spills     |
| Data IOPS          | Scans, lookups and writes           | I/O throttling            |
| Storage throughput | Large scans and bulk operations     | Bandwidth saturation      |
| Transaction log    | Bulk writes and index maintenance   | Reduced write throughput  |
| Workers            | Excessive parallelism and blocking  | Request admission delays  |
| Sessions           | Connection growth                   | Login or session failures |
| Connections        | Application pool configuration      | Application-side waiting  |
| tempdb             | Sorts, hashes and temporary objects | Space or I/O pressure     |
| Database storage   | Data growth                         | Allocation failures       |

The resource limit, actual achievable capacity and observed resource utilization are different quantities.

### **4.3 Transaction-log governance**

INSERT UPDATE DELETEGenerate log recordsLog-rate governanceLog bufferDurable log processingReplication and recoveryCommit acknowledgement

Azure SQL log-rate governance acts on log generation rather than simply limiting physical log-file writes. This distinction matters when interpreting write throughput and wait statistics.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **4.4 Log generation versus log flush latency**

Consider two workloads:

| Metric                        | Workload A | Workload B  |
| ----------------------------- | ---------- | ----------- |
| Transactions/s                | 500        | 500         |
| Log generated per transaction | 4 KiB      | 80 KiB      |
| Log generation                | 1.95 MiB/s | 39.06 MiB/s |

Both workloads have identical TPS but dramatically different log demand.

Workload B can become log-rate limited even when CPU utilization is moderate.

### **4.5 Worker exhaustion**

Workers execute SQL tasks. A parallel request can consume multiple workers, and blocked or waiting requests can retain execution resources.

A simplified model:

\\[ W\_{required}\approx N\_{active}\times W\_{perRequest} \\]

For 100 active requests averaging four workers:

\\[ W\_{required}\approx400 \\]

This is not an exact SQL Server worker reservation formula. Parallel branches, execution stages and scheduling behavior complicate the actual demand.

### **4.6 Memory grants**

A query performing a large hash join or sort can request execution memory.

Query compilationEstimated cardinalityRequested memory grantMemory available?ExecuteWait for grantGrant sufficient?In-memory processingSpill to tempdbYesNoYesNo

An underestimated cardinality can cause spills. An overestimated cardinality can reserve excessive memory and reduce concurrent throughput.

Scaling CPU alone may not resolve either problem.

## **5. Mathematical foundations of Azure SQL capacity**

### **5.1 Multi-resource capacity equation**

Let each operation consume:

- \\(d_c\\): CPU milliseconds.
- \\(d_i\\): physical I/O operations.
- \\(d_s\\): storage transfer in KiB.
- \\(d_l\\): log generation in KiB.
- \\(d_p\\): connection holding time in milliseconds.
- \\(d_w\\): worker-milliseconds.

Then a simplified capacity bound is:

\\[ X\le\min\left( \frac{1000C}{d_c}, \frac{I}{d_i}, \frac{S}{d_s}, \frac{L}{d_l}, \frac{1000P}{d_p}, \frac{1000W}{d_w} \right) \\]

This model assumes steady resource demand and independent resource budgets. Actual Azure SQL performance includes nonlinear contention, scheduling, caching and coordination costs.

### **5.2 Worked banking example**

Use the following hypothetical configuration:

| Resource    | Available budget  | Demand per payment | Capacity |
| ----------- | ----------------- | ------------------ | -------- |
| CPU         | 2 effective cores | 10 ms              | 200/s    |
| IOPS        | 800/s             | 2                  | 400/s    |
| Storage     | 25,600 KiB/s      | 32 KiB             | 800/s    |
| Log         | 2,400 KiB/s       | 4 KiB              | 600/s    |
| Connections | 20                | 40 ms              | 500/s    |
| Workers     | 20                | 40 worker-ms       | 500/s    |

02505007501KCPUIOPSStorageLogConnectionsWorkers

The CPU bottleneck limits modeled capacity to 200 payments/s.

Increasing compute to four cores raises CPU capacity to 400/s. At that point, CPU and IOPS become joint limiting resources.

### **5.3 Interactive resource-governance calculator**

Effective cores2

CPU ms/op10

IOPS800

Log KiB/s2400

Connections20

Workers20

Modeled capacity upper bound

# **200 operations/s**

Limiting resources: CPU

CPU

200

IOPS

400

Storage throughput

800

Transaction log

600

Connections

500

Workers

500

Illustrative budgets, not actual Azure SKU specifications.

### **5.4 Little's Law and connection occupancy**

\\[ N=\lambda T \\]

At 2,000 operations/s with a mean connection holding time of 80 ms:

\\[ N=2000(0.08)=160 \\]

Reducing holding time to 20 ms reduces mean required occupancy to 40 connections.

Connection demand can therefore be reduced without increasing database capacity.

### **5.5 Elastic pool mathematics**

For \\(n\\) databases sharing a resource pool:

\\[ \sum\_{i=1}^{n}X_i d\_{i,r}\le B_r \\]

Where \\(B_r\\) is the shared budget for resource \\(r\\).

Each database can additionally have a local maximum:

\\[ X_i\le X\_{i,max} \\]

A pool-level capacity guarantee does not imply every database can simultaneously consume its individual maximum.

### **5.6 Backlog recovery**

If demand is 350 operations/s and current capacity is 200/s, a one-second scaling delay introduces up to 150 additional queued operations, assuming no rejection.

After scaling to 400/s:

\\[ T\_{drain}=\frac{150}{400-350}=3s \\]

Even after successful scaling, the accumulated queue can continue affecting tail latency.

## **6. Azure SQL query execution and optimization internals**

### **6.1 Query execution pipeline**

T-SQL statementParserBinding and semanticanalysisLogical transformationsCardinality estimationCost-based optimizerPhysical execution planMemory grant and workerallocationExecution engineStorage engineResult or transaction commit

The optimizer determines an execution strategy. Resource governance constrains the resources available to execute that strategy.

These are distinct engineering mechanisms.

### **6.2 Cardinality estimation and cloud resource demand**

Consider a query estimated to return 100 rows but actually returning one million rows.

\\[ CardinalityError=\frac{1000000}{100}=10000 \\]

Potential consequences include:

| Optimizer decision   | Runtime consequence                    |
| -------------------- | -------------------------------------- |
| Nested loops join    | Excessive repeated inner-side accesses |
| Small memory grant   | Hash or sort spill                     |
| Serial execution     | Insufficient CPU parallelism           |
| Key lookup           | Physical or logical read amplification |
| Incorrect join order | Large intermediate results             |

In Azure SQL, these consequences may additionally trigger service-level CPU, IOPS, memory or worker saturation.

### **6.3 Banking transaction-history example**

Consider a table containing historical financial transactions.

```sql
CREATE TABLE dbo.BankTransaction
(
    TransactionId bigint NOT NULL,
    AccountId bigint NOT NULL,
    BookedAt datetime2(3) NOT NULL,
    AmountMinor bigint NOT NULL,
    Status tinyint NOT NULL,

    CONSTRAINT PK_BankTransaction
        PRIMARY KEY CLUSTERED (TransactionId)
);
```

A common inquiry query:

```sql
SELECT
    TransactionId,
    BookedAt,
    AmountMinor,
    Status
FROM dbo.BankTransaction
WHERE AccountId = @AccountId
  AND BookedAt >= @StartDate
  AND BookedAt < @EndDate
ORDER BY BookedAt DESC, TransactionId DESC;
```

A candidate covering index:

```sql
CREATE INDEX IX_BankTransaction_Account_Date
ON dbo.BankTransaction
(
    AccountId,
    BookedAt DESC,
    TransactionId DESC
)
INCLUDE
(
    AmountMinor,
    Status
);
```

Conceptual execution-plan transformation:

**Without suitable index**

SELECT

Sort

Filter

Clustered Index Scan

Potential large read and sort demand

**With covering index**

SELECT

Ordered Index Seek

Potential reduction in read and sort demand

These are expected plan shapes, not captured Azure SQL execution plans.

### **6.4 Read optimization versus write amplification**

Suppose an additional index reduces physical I/O demand per inquiry from 20 operations to two.

With an 8,000 IOPS budget:

\\[ X\_{before}=\frac{8000}{20}=400/s \\]

\\[ X\_{after}=\frac{8000}{2}=4000/s \\]

However, maintaining the index introduces additional write and transaction-log demand.

An index optimization must therefore be evaluated across the entire mixed workload, including payment inserts and settlement updates.

### **6.5 Parameter sensitivity**

Banking workloads frequently contain highly skewed account activity.

| Account category             | Transactions |
| ---------------------------- | ------------ |
| New retail customer          | 10           |
| Active retail customer       | 10,000       |
| Corporate settlement account | 5,000,000    |

A plan compiled for a small account may perform poorly for a settlement account.

Relevant techniques include:

- Parameter Sensitive Plan optimization where supported.
- Appropriate statistics and indexes.
- Query Store plan analysis.
- Selective recompilation.
- Query rewriting.
- Query Store hints where applicable.

Using `OPTION (RECOMPILE)` indiscriminately can increase compilation CPU and reduce plan reuse.

### **6.6 Adaptive query processing**

Azure SQL Database can expose intelligent query-processing features according to compatibility level and feature configuration.

| Mechanism                       | Purpose                                       |
| ------------------------------- | --------------------------------------------- |
| Memory grant feedback           | Adjust execution memory estimates             |
| Adaptive joins                  | Choose between supported join strategies      |
| Parameter-sensitive plans       | Maintain plans for different parameter ranges |
| Batch mode                      | Improve suitable analytical execution         |
| Cardinality estimation feedback | Improve selected estimation behavior          |
| Degree-of-parallelism feedback  | Adjust selected parallelism decisions         |

Inspect the actual database compatibility level:

```sql
SELECT
    name,
    compatibility_level
FROM sys.databases
WHERE database_id = DB_ID();
```

Do not assume that every feature is active simply because the database is hosted in Azure.

### **6.7 Locking and row versioning**

Azure SQL supports familiar SQL Server concurrency-control mechanisms.

Read committed snapshot isolation is commonly relevant to Azure SQL workloads because it can reduce reader-writer blocking.

It does not eliminate:

- Writer-writer conflicts.
- Deadlocks.
- Long-running transactions.
- Schema-lock conflicts.
- Version-retention pressure.
- Financial isolation requirements.

Check the database configuration:

```sql
SELECT
    name,
    is_read_committed_snapshot_on,
    snapshot_isolation_state_desc
FROM sys.databases
WHERE database_id = DB_ID();
```

### **6.8 Transaction duration and resource retention**

Consider a payment transaction that performs a database update and then calls an external fraud service before committing.

Fraud serviceAzure SQLPayment applicationFraud serviceAzure SQLPayment applicationLocks and connection retainedBEGIN TRANSACTIONUpdate accountExternal validationValidation resultCOMMIT

The external call increases transaction holding time and may increase connection occupancy, lock duration and worker demand.

A safer architecture often separates external orchestration from the short authoritative transaction, with appropriate revalidation and durable workflow state.

## **7. Query Store, automatic tuning and execution-plan forensics**

### **7.1 Query Store internal model**

Query text and execution context

Query identity

**Plan A**

Runtime statisticsExecution intervalsWait statistics

**Plan B**

Runtime statisticsExecution intervalsWait statistics

Important Query Store objects include:

| View                                     | Information                       |
| ---------------------------------------- | --------------------------------- |
| `sys.query_store_query_text`             | SQL text                          |
| `sys.query_store_query`                  | Query identity                    |
| `sys.query_store_plan`                   | Stored plans                      |
| `sys.query_store_runtime_stats`          | Aggregated execution measurements |
| `sys.query_store_runtime_stats_interval` | Time windows                      |
| `sys.query_store_wait_stats`             | Aggregated wait information       |
| `sys.database_query_store_options`       | Query Store configuration         |

### **7.2 Weighted execution statistics**

Suppose a query has two runtime-statistics intervals:

| Interval | Executions | Mean duration |
| -------- | ---------- | ------------- |
| A        | 100        | 10 ms         |
| B        | 1,000      | 50 ms         |

An unweighted average produces:

\\[ \frac{10+50}{2}=30ms \\]

The correct execution-weighted mean is:

\\[ \frac{100(10)+1000(50)}{1100} =46.36ms \\]

Averages of averages are frequently misleading in production performance reports.

### **7.3 Query Store diagnostic query**

The following query is included in the BankCloud diagnostic script.

```sql
SELECT TOP (20)
    q.query_id,
    p.plan_id,
    SUM(rs.count_executions) AS executions,

    SUM(
        CONVERT(float, rs.avg_duration)
        * rs.count_executions
    )
    / NULLIF(
        SUM(rs.count_executions), 0
    ) AS weighted_duration_us

FROM sys.query_store_query AS q

JOIN sys.query_store_plan AS p
    ON p.query_id = q.query_id

JOIN sys.query_store_runtime_stats AS rs
    ON rs.plan_id = p.plan_id

JOIN sys.query_store_runtime_stats_interval AS i
    ON i.runtime_stats_interval_id =
       rs.runtime_stats_interval_id

WHERE i.end_time >=
      DATEADD(hour, -1, SYSUTCDATETIME())

  AND rs.execution_type = 0

GROUP BY
    q.query_id,
    p.plan_id

ORDER BY
    weighted_duration_us DESC;
```

The duration is in microseconds. The interval filter can include an interval overlapping the one-hour boundary.

Query Store aggregated statistics cannot generally reconstruct exact per-request p99 latency.

### **7.4 Execution-plan regression example**

0 ms30 ms60 ms90 ms120 ms09:0009:1009:2009:3009:4009:5010:0010:10

Illustrative regression: plan change at 09:30, mitigation at 10:00. Not an actual Azure measurement.

A rigorous investigation correlates plan identity, execution counts, parameter distribution, resource consumption, wait categories and deployment events.

### **7.5 Automatic tuning**

Azure SQL automatic tuning can support automatic plan correction and index recommendations or management where available.

A production banking architecture should distinguish:

| Action                     | Governance consideration              |
| -------------------------- | ------------------------------------- |
| Force a previous plan      | Validate workload-wide behavior       |
| Create an index            | Evaluate write amplification          |
| Drop an index              | Check infrequent but critical queries |
| Apply a query hint         | Document scope and expiry             |
| Change compatibility level | Execute regression testing            |

Inspect automatic tuning configuration:

```sql
SELECT *
FROM sys.database_automatic_tuning_options;
```

Automatic tuning does not replace financial workload regression tests.

## **8. Azure SQL observability and diagnostics**

### **8.1 Observability architecture**

Application tracesCorrelation layerAzure Monitor metricsQuery Store and DMVsAzure activity and diagnosticlogsPerformance incidentanalysisWorkload optimizationCapacity adjustmentApplication resilience

### **8.2 Database resource statistics**

```sql
SELECT TOP (240)
    end_time,
    avg_cpu_percent,
    avg_data_io_percent,
    avg_log_write_percent,
    avg_memory_usage_percent,
    max_worker_percent,
    max_session_percent
FROM sys.dm_db_resource_stats
ORDER BY end_time DESC;
```

This DMV is useful for recent database-level resource utilization. Longer historical analysis can use Azure Monitor or the relevant resource statistics available through the logical server's `master` database.

### **8.3 Resource saturation interpretation**

CPUData I/OLog write

0%30%60%90%120%10:0010:0510:1010:1510:2010:25

Illustrative log-bound workload. CPU remains below saturation while log utilization reaches its modeled limit.

The first response should be to investigate log demand and write throughput rather than automatically increase vCores.

### **8.4 Effective resource-governance limits**

```sql
SELECT *
FROM sys.dm_user_db_resource_governance;
```

Use this view to inspect resource limits applicable to the current database configuration.

The [official resource-governance documentation](https://learn.microsoft.com/azure/azure-sql/database/resource-limits-logical-server?utm_source=chatgpt.com) is especially important because effective limits depend on the purchasing model, hardware, service tier and database or pool configuration.

### **8.5 Database-scoped wait statistics**

```sql
SELECT
    wait_type,
    waiting_tasks_count,
    wait_time_ms,
    signal_wait_time_ms
FROM sys.dm_db_wait_stats
ORDER BY wait_time_ms DESC;
```

| Wait category or example | Investigation                  |
| ------------------------ | ------------------------------ |
| `SOS_SCHEDULER_YIELD`    | CPU-intensive execution        |
| `PAGEIOLATCH_*`          | Data-page I/O                  |
| `WRITELOG`               | Transaction-log flush behavior |
| `LOG_RATE_GOVERNOR`      | Log-generation governance      |
| `RESOURCE_SEMAPHORE`     | Query memory grants            |
| `THREADPOOL`             | Worker availability            |
| `LCK_M_*`                | Lock contention                |
| `ASYNC_NETWORK_IO`       | Client result consumption      |

Wait statistics are cumulative. Use differences between timestamped snapshots to analyze a particular incident interval.

### **8.6 Physical file I/O diagnostics**

```sql
SELECT *
FROM sys.dm_io_virtual_file_stats
(
    DB_ID(),
    NULL
);
```

Average read latency over an interval:

\\[ ReadLatency= \frac{\Delta io\\\_stall\\\_read\\\_ms} {\Delta num\\\_of\\\_reads} \\]

Average write latency:

\\[ WriteLatency= \frac{\Delta io\\\_stall\\\_write\\\_ms} {\Delta num\\\_of\\\_writes} \\]

Guard against zero denominators and counter resets.

### **8.7 Transaction-log diagnostics**

```sql
SELECT *
FROM sys.dm_db_log_space_usage;

SELECT *
FROM sys.dm_db_log_stats(DB_ID());
```

Investigate log usage, truncation conditions, transaction duration, log generation and replication-related pressure.

A full log and a log-rate limit are different failure mechanisms.

### **8.8 Blocking investigation**

```sql
SELECT
    session_id,
    blocking_session_id,
    wait_type,
    wait_time,
    cpu_time,
    total_elapsed_time
FROM sys.dm_exec_requests
WHERE database_id = DB_ID();
```

A blocking chain may involve a sleeping session with an open transaction. Consequently, inspecting active requests alone is not sufficient to identify every head blocker.

Additional investigation should include sessions, transactions and locks.

### **8.9 Azure Monitor and KQL**

Representative Log Analytics query for environments where SQL resource metrics are routed to the `AzureMetrics` table:

```kusto
AzureMetrics
| where TimeGenerated > ago(1h)
| where ResourceProvider =~ "MICROSOFT.SQL"
| where MetricName in (
    "cpu_percent",
    "physical_data_read_percent",
    "log_write_percent"
)
| summarize
    MeanValue = avg(Average),
    PeakValue = max(Maximum)
    by MetricName,
       bin(TimeGenerated, 1m),
       ResourceId
| order by TimeGenerated asc
```

The actual tables, columns and metric availability depend on diagnostic configuration and ingestion mode. This KQL example was not executed against an Azure workspace.

### **8.10 Extended Events**

Azure SQL supports database-scoped Extended Events for detailed execution and incident diagnostics.

Potential capture targets include:

- Long-running statements.
- Deadlocks.
- Errors.
- Query execution events.
- Selected wait events.

Avoid indiscriminate event collection in production because event volume, query text and captured parameters can introduce performance, cost and sensitive-data risks.

### **8.11 Permissions and diagnostic scope**

| Diagnostic area                 | Scope                                |
| ------------------------------- | ------------------------------------ |
| Query Store                     | Target database                      |
| Database resource statistics    | Target database                      |
| Database wait statistics        | Target database                      |
| Resource governance DMV         | Target database configuration        |
| Logical-server resource history | Relevant logical `master` context    |
| Azure Monitor                   | Azure resource authorization         |
| Azure Activity Log              | Azure management-plane authorization |
| Extended Events                 | Database-scoped permissions          |

Exact DMV permissions vary by service tier and SQL feature. Grant the minimum necessary monitoring permissions rather than assuming `sysadmin` access as on self-managed SQL Server.

## **9. BankCloud v0.2 — Actual implementation and resource-governance simulator**

### **9.1 Engineering architecture**

BankCloud v0.2 extends the actual BankCloud v0.1 package from Lesson 75.

The original package was extracted, inspected and tested before adding the Azure SQL resource-governance laboratory.

BankCloud v0.1BankCloud v0.2100 ms resource-budgetsimulatorElastic pool simulatorT-SQL diagnostic scriptsC# connectivity referenceBicep infrastructurereferenceFixed computeDemand-based scalingBottleneck-aware scalingStructured experiment report

### **9.2 Actual inherited package verification**

| Verification                               | Result       |
| ------------------------------------------ | ------------ |
| Original BankCloud v0.1 files              | 14           |
| Original files preserved byte-for-byte     | 14/14        |
| Inherited BankPerf archive SHA-256         | Verified     |
| Inherited BankDDS archive SHA-256          | Verified     |
| Inherited BankDBRE archive SHA-256         | Verified     |
| BankCloud baseline regression              | 15/15 passed |
| Necessary modifications to inherited files | None         |

The inherited archives remain unchanged.

### **9.3 Actual BankCloud v0.2 package**

## **BankCloud v0.2**

Azure SQL resource-governance engineering laboratory

Download BankCloud v0.2

Package files

# **29**

Controlled simulation cases

# **18**

BankCloud regression

# **28/28**

Inherited project regressions

# **505/505**

ZIP integrity and inherited file identity verified.

### **9.4 New implementation structure**

```plaintext
bankcloud_v02/
├── [All 14 original v0.1 files]
├── governance.py
├── test_governance.py
├── governance-report.json
├── baseline-v02.txt
├── regression-v02.txt
├── bankperf-rerun-v02.txt
├── bankperf-exit-v02.txt
├── bankdds-rerun-v02.txt
├── bankdds-exit-v02.txt
├── bankdbre-rerun-v02.txt
├── bankdbre-exit-v02.txt
├── SqlRead.cs
├── README-v02.md
├── sql/
│   └── diagnostics.sql
└── infra/
    └── sql-reference.bicep
```

### **9.5 Improvements over BankCloud v0.1**

| Capability                | v0.1                      | v0.2                                        |
| ------------------------- | ------------------------- | ------------------------------------------- |
| Simulation resolution     | 1 second                  | 100 milliseconds                            |
| CPU budget                | Supported                 | Supported                                   |
| IOPS budget               | Supported                 | Supported                                   |
| Storage throughput        | Not modeled independently | Supported                                   |
| Log throughput            | Supported                 | Supported                                   |
| Connection budget         | Supported                 | Supported                                   |
| Worker budget             | Not modeled               | Supported                                   |
| Bottleneck-aware scaling  | No                        | Yes                                         |
| Shared elastic pool       | No                        | Single-interval model                       |
| Conservation validation   | Python assertion          | Explicit runtime exception in new simulator |
| SQL diagnostics           | Limited                   | Dedicated SQL script                        |
| BankPerf regression rerun | Interrupted               | Completed successfully                      |

The original v0.1 simulator is preserved unchanged. Its assertion-based validation remains in that original implementation.

### **9.6 Actual resource-limit configuration**

```python
from dataclasses import dataclass

@dataclass(frozen=True)
class Limits:
    cores: int = 2
    maximum: int = 4

    iops: int = 800
    kib_s: int = 25600
    log_kib_s: int = 2400

    connections: int = 20
    workers: int = 20

    queue: int = 100
    delay: int = 10
```

The scaling delay is measured in simulation ticks.

With 100 ms ticks:

\\[ 10\times100ms=1000ms \\]

The actual implementation validates configuration types, positive bounds, maximum compute capacity and queue capacity.

### **9.7 Actual operation-demand model**

```python
@dataclass(frozen=True)
class Demand:
    cpu_ms: int = 10
    io: int = 2
    kib: int = 32
    log_kib: int = 4
    hold_ms: int = 40
    worker_ms: int = 40
```

Each abstract operation consumes a fixed amount of each modeled resource.

This makes the experiments deterministic and permits independent calculation of expected bottlenecks.

### **9.8 Actual resource-budget implementation**

```python
def budgets(l, c):
    return (
        c * 100,
        l.iops // 10,
        l.kib_s // 10,
        l.log_kib_s // 10,
        l.connections * 100,
        l.workers * 100
    )
```

Each budget is converted into a 100 ms interval.

For two cores:

\\[ B\_{CPU}=2(100)=200\ CPU\text{-}ms \\]

For 800 IOPS:

\\[ B\_{IOPS}=800/10=80 \\]

The capacity evaluator divides each budget by the corresponding operation demand.

```python
def capacity(l, d, c):
    return dict(
        zip(
            (
                "cpu",
                "io",
                "storage",
                "log",
                "connections",
                "workers"
            ),
            (
                b // v
                for b, v in zip(
                    budgets(l, c),
                    vars(d).values()
                )
            )
        )
    )
```

The result is the maximum modeled operations per tick for each resource.

### **9.9 Default capacity calculation**

| Resource    | Budget per tick     | Demand | Operations/tick |
| ----------- | ------------------- | ------ | --------------- |
| CPU         | 200 CPU-ms          | 10     | 20              |
| IOPS        | 80                  | 2      | 40              |
| Storage     | 2,560 KiB           | 32     | 80              |
| Log         | 240 KiB             | 4      | 60              |
| Connections | 2,000 connection-ms | 40     | 50              |
| Workers     | 2,000 worker-ms     | 40     | 50              |

Therefore:

\\[ X\_{tick}=\min(20,40,80,60,50,50)=20 \\]

\\[ X\_{second}=20(10)=200 \\]

### **9.10 Scaling policies**

The implementation supports three policies.

| Policy  | Behavior                                               |
| ------- | ------------------------------------------------------ |
| `fixed` | Maintain minimum configured compute                    |
| `blind` | Scale according to demand and backlog                  |
| `aware` | Scale according to demand, bounded by non-CPU capacity |

The demand-based controller calculates:

```python
target = max(
    l.cores,
    min(
        l.maximum,
        math.ceil(
            (a + len(q))
            * d.cpu_ms / 100
        )
    )
)
```

The bottleneck-aware controller adds a non-CPU ceiling:

```python
if policy == "aware":
    target = min(
        target,
        max(
            l.cores,
            math.ceil(
                min(
                    v
                    for k, v in caps.items()
                    if k != "cpu"
                )
                * d.cpu_ms / 100
            )
        )
    )
```

### **9.11 Why bottleneck-aware scaling works**

Suppose non-CPU capacity is 100 operations/s.

With 10 ms CPU demand:

\\[ C\_{required}=\frac{100(10)}{1000}=1 \\]

If the minimum compute allocation is already two cores, adding more compute cannot improve modeled throughput.

**Demand-only scaling**

350 operations/s demand

Scale to 4 cores

I/O limit: 100/s

More compute, unchanged capacity.

**Bottleneck-aware scaling**

350 operations/s demand

Retain 2 cores

I/O limit: 100/s

Same capacity, lower compute consumption.

This is a proposed educational controller, not Microsoft's internal autoscaling algorithm.

### **9.12 Explicit conservation validation**

The new simulator checks:

```python
if sum(arrivals) != done + rejected + len(q):
    raise RuntimeError("conservation")
```

Unlike an assertion, this validation remains active when Python is executed with optimization enabled.

The invariant is:

\\[ Offered=Completed+Rejected+Pending \\]

It validates modeled operation accounting, not financial ledger correctness.

### **9.13 Latency boundaries**

The simulator records completion latency using the end of the current tick:

```python
hist[
    (t - q.popleft() + 1) * 100
] += 1
```

For an operation admitted and completed within the same tick, the bucket-end estimate is 100 ms.

This is a finer approximation than the one-second resolution in v0.1, but it remains unsuitable for measuring actual sub-millisecond or millisecond database execution.

The new model does not separately include network latency.

## **10. Controlled Azure SQL resource-governance experiments**

### **10.1 Experimental workload**

The actual simulator executes 500 ticks, representing 50 seconds.

```python
arrivals = (
    [5] * 100
    + [35] * 200
    + [5] * 200
)
```

| Period   | Duration   | Demand | Operations |
| -------- | ---------- | ------ | ---------- |
| Normal   | 10 seconds | 50/s   | 500        |
| Burst    | 20 seconds | 350/s  | 7,000      |
| Recovery | 20 seconds | 50/s   | 1,000      |
| Total    | 50 seconds | —      | 8,500      |

### **10.2 Experimental configurations**

Six resource scenarios are evaluated against all three scaling policies.

| Scenario           | Changed resource      | Modeled maximum at four cores |
| ------------------ | --------------------- | ----------------------------- |
| CPU                | Default configuration | 400/s                         |
| I/O                | 200 IOPS              | 100/s                         |
| Storage throughput | 3,200 KiB/s           | 100/s                         |
| Transaction log    | 400 KiB/s             | 100/s                         |
| Connections        | Four connections      | 100/s                         |
| Workers            | Four workers          | 100/s                         |

The five non-CPU scenarios intentionally share the same effective capacity. This isolates the controller's response to different limiting resource dimensions.

### **10.3 Actual experiment results**

Executed simulation cases

# **18**

Modeled offered operations

# **153,000**

Modeled completions

# **76,260**

Modeled rejections

# **76,740**

Every case finished with zero pending operations. These are deterministic model outputs, not executed Azure SQL transactions.

| Bottleneck  | Fixed completed | Blind completed | Aware completed |
| ----------- | --------------- | --------------- | --------------- |
| CPU         | 5,580           | 8,415           | 8,415           |
| IOPS        | 3,590           | 3,590           | 3,590           |
| Storage     | 3,590           | 3,590           | 3,590           |
| Log         | 3,590           | 3,590           | 3,590           |
| Connections | 3,590           | 3,590           | 3,590           |
| Workers     | 3,590           | 3,590           | 3,590           |

Fixed

Demand-only

Resource-aware

02.5K5K7.5K10KCPUIOPSStorageLogConnectionsWorkers

### **10.4 CPU-bound workload**

| Metric         | Fixed   | Demand-only | Resource-aware |
| -------------- | ------- | ----------- | -------------- |
| Completed      | 5,580   | 8,415       | 8,415          |
| Rejected       | 2,920   | 85          | 85             |
| Goodput        | 111.6/s | 168.3/s     | 168.3/s        |
| Core-seconds   | 100     | 140         | 140            |
| Bucket-end p99 | 500 ms  | 400 ms      | 400 ms         |

Goodput improvement

# **50.81%**

Rejection reduction

# **97.09%**

Elastic versus fixed compute in the CPU-bound simulation.

The results establish that elasticity improves modeled throughput when additional compute addresses the actual bottleneck.

### **10.5 Non-CPU-bound workloads**

All five non-CPU cases produce the following actual results:

| Metric         | Fixed    | Demand-only | Resource-aware |
| -------------- | -------- | ----------- | -------------- |
| Completed      | 3,590    | 3,590       | 3,590          |
| Rejected       | 4,910    | 4,910       | 4,910          |
| Goodput        | 71.8/s   | 71.8/s      | 71.8/s         |
| Core-seconds   | 100      | 143.6       | 100            |
| Bucket-end p99 | 1,000 ms | 1,000 ms    | 1,000 ms       |

04080120160FixedDemand-onlyResource-aware

Demand-only scaling consumes 43.6% more compute without improving modeled goodput.

Resource-aware scaling reduces allocated compute consumption relative to demand-only scaling by:

\\[ 1-\frac{100}{143.6}=30.36\\% \\]

### **10.6 Cost efficiency**

The simulator uses a fictional compute rate of 0.20 currency units per core-hour.

\\[ Cost=\frac{CoreSeconds}{3600}(0.20) \\]

| Scenario      | Policy         | Cost per million completions |
| ------------- | -------------- | ---------------------------- |
| CPU-bound     | Fixed          | 0.996                        |
| CPU-bound     | Demand-only    | 0.924                        |
| CPU-bound     | Resource-aware | 0.924                        |
| Non-CPU-bound | Fixed          | 1.547                        |
| Non-CPU-bound | Demand-only    | 2.222                        |
| Non-CPU-bound | Resource-aware | 1.547                        |

These values exclude storage, backup, licensing, networking and replica costs. They are modeled compute economics, not Azure prices.

### **10.7 Interactive bottleneck experiment explorer**

Resource bottleneckCPU

**Fixed**

5,580 completed2,920 rejected

Goodput

### **111.6/s**

Core-seconds

### **100**

Bucket p99

### **500 ms**

**Demand-only**

8,415 completed85 rejected

Goodput

### **168.3/s**

Core-seconds

### **140**

Bucket p99

### **400 ms**

**Resource-aware**

8,415 completed85 rejected

Goodput

### **168.3/s**

Core-seconds

### **140**

Bucket p99

### **400 ms**

Explorer of the 18 recorded deterministic simulation cases.

## **11. Elastic pool resource allocation and isolation**

### **11.1 Elastic pool architecture**

**Shared resource pool**

Retail banking

Corporate banking

Reporting

Shared compute and resource budgets

Individual database demand must fit both database-level and pool-level constraints.

Elastic pools are useful when databases have different peak periods and their combined demand can be satisfied more efficiently by shared resources.

### **11.2 Statistical multiplexing**

Suppose three databases each require four cores at peak.

Dedicated provisioning requires:

\\[ C\_{dedicated}=4+4+4=12 \\]

If their peaks never overlap, and each non-peak database requires one core:

\\[ C\_{pool}=4+1+1=6 \\]

The theoretical reduction is 50%.

However, if the peaks become correlated, the six-core pool becomes insufficient.

Banking end-of-day processing is a common example of potentially correlated demand.

### **11.3 Actual BankCloud elastic pool algorithm**

The new implementation models a shared resource vector and per-database operation caps.

```python
remaining = list(
    budgets(l, l.cores)
)

done = [0] * len(demands)

while True:
    progress = False

    for i, d in enumerate(demands):
        ds = list(vars(d).values())

        if (
            done[i] < min(arrivals[i], caps[i])
            and all(
                a >= b
                for a, b in zip(remaining, ds)
            )
        ):
            remaining = [
                a - b
                for a, b in zip(remaining, ds)
            ]

            done[i] += 1
            progress = True

    if not progress:
        break
```

This is a bounded, round-robin, single-tick resource-allocation model.

It is not a reproduction of Azure SQL elastic pool scheduling.

### **11.4 Actual pool experiment**

Two databases share a two-core pool with capacity for 20 operations per tick.

| Database        | Offered | Individual cap | Completed | Rejected |
| --------------- | ------- | -------------- | --------- | -------- |
| A — High demand | 35      | 15             | 15        | 20       |
| B — Low demand  | 5       | 15             | 5         | 0        |
| Total           | 40      | —              | 20        | 20       |

**Shared CPU budget: 200 CPU-ms per tick**

A: 150 ms

B: 50 ms

Database A cannot consume the entire shared budget while database B also has eligible work.

The recorded remaining CPU budget is zero.

A separate regression test gives both databases demand for 35 operations with individual caps of 35. The modeled round-robin allocation completes ten operations for each.

### **11.5 Pool engineering limitations**

The current implementation does not model:

- Cross-tick queues for individual databases.
- Database minimum resource reservations.
- Weighted scheduling.
- Memory grant competition.
- Variable operation service times.
- Actual Azure elastic pool isolation mechanisms.

The round-robin algorithm can also favor earlier databases when the remaining budget cannot serve every participant in a final round.

These limitations must be addressed before using the model for production capacity decisions.

## **12. C#/.NET Azure SQL connectivity and financial transaction resilience**

### **12.1 Application-side resource governance**

Database resource governance protects the database service. Application-side resource governance protects the complete distributed system.

Incoming banking requestRate limiterBounded concurrencyApplication deadlineConnection poolParameterized SQLAzure SQL resourcegovernanceDatabase executionFinancial outcome validation

Without application-side admission control, database throttling can cause application queue growth, connection exhaustion, retry storms and widespread latency amplification.

### **12.2 Managed identity connection string**

```plaintext
Server=tcp:bank-sql.database.windows.net,1433;
Database=Banking;
Authentication=Active Directory Managed Identity;
Encrypt=True;
TrustServerCertificate=False;
Connect Timeout=5;
ConnectRetryCount=0;
Pooling=True;
Min Pool Size=0;
Max Pool Size=20;
```

This is a representative configuration, not a connection string tested against a deployed database.

The managed identity must be configured and authorized in the target database.

### **12.3 Actual BankCloud C# reference implementation**

The new `SqlRead.cs` file implements bounded concurrent account reads, parameterized SQL, cancellation and limited retries.

```csharp
using System;
using System.Data;
using System.Threading;
using System.Threading.Tasks;
using Microsoft.Data.SqlClient;

public static class SqlRead
{
    static readonly SemaphoreSlim Gate = new(8);

    public static async Task<long?> Read(
        string connectionString,
        long id,
        CancellationToken ct)
    {
        using var deadline =
            CancellationTokenSource
                .CreateLinkedTokenSource(ct);

        deadline.CancelAfter(
            TimeSpan.FromSeconds(10));

        await Gate.WaitAsync(deadline.Token);

        try
        {
            for (int attempt = 0; ; attempt++)
            {
                try
                {
                    await using var c =
                        new SqlConnection(
                            connectionString);

                    await c.OpenAsync(
                        deadline.Token);

                    using var cmd =
                        c.CreateCommand();

                    cmd.CommandText =
                        """
                        SELECT BalanceMinor
                        FROM dbo.Account
                        WHERE AccountId = @id
                        """;

                    cmd.Parameters.Add(
                        "@id",
                        SqlDbType.BigInt
                    ).Value = id;

                    cmd.CommandTimeout = 3;

                    var value =
                        await cmd.ExecuteScalarAsync(
                            deadline.Token);

                    return value is null ||
                           value is DBNull
                        ? null
                        : Convert.ToInt64(value);
                }
                catch (SqlException e)
                    when (
                        attempt < 2 &&
                        (
                            e.Number == 40501 ||
                            e.Number == 40613
                        )
                    )
                {
                    await Task.Delay(
                        200 * (attempt + 1),
                        deadline.Token);
                }
            }
        }
        finally
        {
            Gate.Release();
        }
    }
}
```

The packaged file uses an equivalent ordinary string for the SQL statement.

### **12.4 Implementation analysis**

| Mechanism                      | Purpose                                     |
| ------------------------------ | ------------------------------------------- |
| `SemaphoreSlim(8)`             | Bound active logical operations per process |
| Linked cancellation token      | Propagate caller cancellation               |
| Ten-second cancellation budget | Limit operation lifetime cooperatively      |
| `OpenAsync`                    | Asynchronous connection acquisition         |
| `await using`                  | Dispose database connection                 |
| Typed parameter                | Avoid SQL injection and type ambiguity      |
| Command timeout                | Bound command execution cooperatively       |
| Selected transient retries     | Recover selected read failures              |
| `finally`                      | Release concurrency permit                  |

The implementation holds its concurrency permit during retry backoff. This reduces retry concurrency but can also reduce available capacity for unrelated requests.

It does not bound the total number of callers waiting for the semaphore. Production code should combine it with bounded admission.

The source is uncompiled because the .NET SDK is unavailable.

### **12.5 Connection-pool amplification**

Suppose a payment application has 30 replicas.

Each replica permits 20 physical connections:

\\[ P\_{maximum}=30(20)=600 \\]

Each replica permits eight active operations through the application gate:

\\[ N\_{active}=30(8)=240 \\]

These limits have different meanings. Connection-pool size controls potential pooled connections, while the semaphore controls active logical operations.

Neither automatically guarantees that the Azure SQL database has sufficient workers or execution capacity.

### **12.6 Financial writes and unknown commit outcomes**

A read retry policy must not be copied directly into a payment-write operation.

Azure SQL authorityPayment applicationAzure SQL authorityPayment applicationExecute payment P123Insert durable operation identityInsert debit and credit postingsCommit transactionConnection failureOutcome UNKNOWNResolve operation P123Existing committed result

The authoritative transaction must atomically maintain the operation identity and its financial effects.

### **12.7 Representative durable operation schema**

```sql
CREATE TABLE dbo.PaymentOperation
(
    OperationId uniqueidentifier NOT NULL,
    SourceAccountId bigint NOT NULL,
    DestinationAccountId bigint NOT NULL,
    AmountMinor bigint NOT NULL,
    CommittedAt datetime2(3) NOT NULL,

    CONSTRAINT PK_PaymentOperation
        PRIMARY KEY (OperationId),

    CONSTRAINT CK_PaymentOperation_Amount
        CHECK (AmountMinor > 0),

    CONSTRAINT CK_PaymentOperation_Accounts
        CHECK (
            SourceAccountId <>
            DestinationAccountId
        )
);
```

A corresponding posting table:

```sql
CREATE TABLE dbo.PaymentPosting
(
    OperationId uniqueidentifier NOT NULL,
    Side smallint NOT NULL,
    AccountId bigint NOT NULL,
    AmountMinor bigint NOT NULL,

    CONSTRAINT PK_PaymentPosting
        PRIMARY KEY (OperationId, Side),

    CONSTRAINT FK_PaymentPosting_Operation
        FOREIGN KEY (OperationId)
        REFERENCES dbo.PaymentOperation
            (OperationId),

    CONSTRAINT CK_PaymentPosting_Side
        CHECK (Side IN (-1, 1)),

    CONSTRAINT CK_PaymentPosting_Sign
        CHECK (
            (Side = -1 AND AmountMinor < 0)
            OR
            (Side = 1 AND AmountMinor > 0)
        )
);
```

These constraints establish useful local invariants but do not alone guarantee exactly two balanced postings for every operation.

The transaction implementation and reconciliation process must enforce the complete invariant.

### **12.8 Financial reconciliation query**

```sql
SELECT
    o.OperationId,
    COUNT(p.Side) AS PostingCount,
    SUM(
        CONVERT(decimal(38, 0), p.AmountMinor)
    ) AS NetAmount

FROM dbo.PaymentOperation AS o

LEFT JOIN dbo.PaymentPosting AS p
    ON p.OperationId = o.OperationId

GROUP BY
    o.OperationId,
    o.SourceAccountId,
    o.DestinationAccountId,
    o.AmountMinor

HAVING COUNT(p.Side) <> 2

    OR COALESCE(
        SUM(
            CONVERT(decimal(38, 0), p.AmountMinor)
        ), 0
    ) <> 0

    OR SUM(
        CASE
            WHEN p.Side = -1
             AND p.AccountId = o.SourceAccountId
             AND p.AmountMinor = -o.AmountMinor
            THEN 1 ELSE 0
        END
    ) <> 1

    OR SUM(
        CASE
            WHEN p.Side = 1
             AND p.AccountId =
                 o.DestinationAccountId
             AND p.AmountMinor = o.AmountMinor
            THEN 1 ELSE 0
        END
    ) <> 1;
```

A correct result contains no inconsistent operations under this particular reconciliation contract.

This is a standalone educational SQL example. It was not executed against Azure SQL, and the new BankCloud simulator does not execute financial postings.

## **13. Azure SQL infrastructure engineering and enterprise banking scenarios**

### **13.1 Actual Bicep reference**

BankCloud v0.2 contains `infra/sql-reference.bicep`.

The template references an existing logical SQL server and defines a General Purpose database and private endpoint.

```bicep
param serverName string
param location string = resourceGroup().location
param databaseName string = 'banklab'
param subnetId string

resource server 'Microsoft.Sql/servers@2023-08-01' existing = {
  name: serverName
}

resource db 'Microsoft.Sql/servers/databases@2023-08-01' = {
  parent: server
  name: databaseName
  location: location

  sku: {
    name: 'GP_Gen5'
    tier: 'GeneralPurpose'
    capacity: 2
  }
}

resource endpoint 'Microsoft.Network/privateEndpoints@2023-09-01' = {
  name: '${databaseName}-pe'
  location: location

  properties: {
    subnet: {
      id: subnetId
    }

    privateLinkServiceConnections: [
      {
        name: 'sql'
        properties: {
          privateLinkServiceId: server.id
          groupIds: [
            'sqlServer'
          ]
        }
      }
    ]
  }
}
```

The two-core General Purpose configuration is an illustrative infrastructure choice.

The template requires additional configuration before deployment:

| Component                      | Actual template status    |
| ------------------------------ | ------------------------- |
| Existing logical server        | Referenced                |
| Database                       | Defined                   |
| Private endpoint               | Defined                   |
| Existing subnet                | Referenced                |
| Public access restriction      | Not configured            |
| Private DNS zone and link      | Not configured            |
| Entra administrator            | Not configured            |
| Managed identity authorization | Not configured            |
| Diagnostic settings            | Not configured            |
| Backup and redundancy policy   | Not explicitly configured |

The Bicep template was not compiled or deployed.

### **13.2 Target secure infrastructure**

Banking applicationManaged identityPrivate DNSPrivate endpointAzure SQL logical serverPayment databaseManaged backupHA and DR configurationAzure Monitor diagnosticsAzure Policy and RBACGovernance

This is the proposed target architecture, not the infrastructure already implemented by the template.

### **13.3 Scenario A — Transaction-log saturation**

A payment authority processes 1,500 payments/s.

Each payment generates 24 KiB of transaction-log data.

\\[ L=1500(24)=36000\ KiB/s \\]

\\[ L=35.15625\ MiB/s \\]

If its hypothetical log-generation budget is 20 MiB/s:

\\[ X\_{max}=\frac{20(1024)}{24} =853.33/s \\]

The offered demand exceeds modeled capacity by approximately 647 payments/s.

Engineering actions include investigating redundant indexes, unnecessary updates, oversized transactions, write amplification and service-tier log capacity.

Financial audit records must not be removed merely to reduce logging demand.

### **13.4 Scenario B — Worker exhaustion**

A transaction-history API executes expensive parallel queries.

Assume:

- 100 concurrent requests.
- Eight worker-equivalents per request.
- A hypothetical worker budget of 400.

\\[ W\_{demand}=100(8)=800 \\]

The modeled worker demand is twice the available budget.

Possible mitigations include reducing query cost, limiting application concurrency, investigating blocking and evaluating query-specific parallelism.

Reducing MAXDOP globally without workload evidence can harm other queries.

### **13.5 Scenario C — Elastic pool contention**

Three banking databases share a hypothetical 800 operations/s pool.

| Database   | Normal demand | End-of-day demand |
| ---------- | ------------- | ----------------- |
| Retail     | 250/s         | 400/s             |
| Corporate  | 150/s         | 500/s             |
| Settlement | 100/s         | 600/s             |
| Total      | 500/s         | 1,500/s           |

Normal utilization:

\\[ U=\frac{500}{800}=62.5\\% \\]

End-of-day offered load:

\\[ U\_{offered}=\frac{1500}{800}=187.5\\% \\]

The system must reject, defer or otherwise manage excess demand.

Staggering settlement and reporting jobs may improve capacity efficiency without permanently increasing provisioned resources.

### **13.6 Scenario D — Serverless resume latency**

Suppose a rarely accessed development database is paused.

The first application request requires database resume, connection establishment and query execution.

\\[ T\_{first}= T\_{resume} +T\_{connect} +T\_{query} \\]

Even if subsequent queries execute in 5 ms, the initial request may experience a much larger delay.

For an interactive payment authority with strict latency objectives, this behavior requires explicit testing rather than relying on steady-state query benchmarks.

### **13.7 Scenario E — Hyperscale read scaling**

A large banking transaction-history database receives both payment writes and customer inquiry traffic.

Payment servicePrimary computeHistory inquiryNamed read replicaReportingSeparate read replicaLog servicePage servers and storage

Read scaling can reduce competition for primary compute.

However, read-after-write requirements must be considered.

| Query                           | Suitable routing                               |
| ------------------------------- | ---------------------------------------------- |
| Confirm newly committed payment | Authoritative path                             |
| Validate available balance      | Authoritative path                             |
| Historical statement            | Replica if staleness contract permits          |
| Regulatory report               | Validated snapshot or analytical path          |
| Customer dashboard              | Derived or replica data with defined freshness |

Read replicas are not automatically appropriate for financial authorization decisions.

### **13.8 Scenario F — Failover and reconciliation**

During a database failover, applications may experience interrupted connections and uncertain transaction outcomes.

The recovery procedure must distinguish:

| Outcome                       | Required handling                         |
| ----------------------------- | ----------------------------------------- |
| Known committed               | Return durable existing result            |
| Known rolled back             | Retry according to business contract      |
| Unknown                       | Resolve durable operation identity        |
| Duplicate request             | Return or validate existing operation     |
| Conflicting duplicate payload | Reject and investigate                    |
| Reconciliation discrepancy    | Escalate and restrict affected processing |

Database availability and financial correctness are separate engineering objectives.

## **14. Practical laboratories and actual regression evidence**

### **14.1 Reproduce BankCloud v0.2**

Download the BankCloud v0.2 source package.

```bash
unzip bankcloud_v02.zip -d bankcloud_v02

cd bankcloud_v02

python -m unittest -v

python governance.py > local-report.json
```

The Python laboratories require only the standard library.

### **14.2 Lab A — Inspect independent resource limits**

```python
from governance import (
    Limits,
    Demand,
    capacity
)

limits = Limits()
demand = Demand()

for cores in (2, 4):
    result = capacity(
        limits,
        demand,
        cores
    )

    print("Cores:", cores)

    for resource, value in result.items():
        print(resource, value * 10)

    print(
        "Overall capacity:",
        min(result.values()) * 10
    )
```

Expected capacity:

```plaintext
2 cores:
Overall capacity: 200 operations/s

4 cores:
Overall capacity: 400 operations/s
```

The individual capacity calculations are covered by the executed regression suite.

### **14.3 Lab B — Compare scaling strategies**

```python
from governance import (
    Limits,
    Demand,
    simulate
)

arrivals = (
    [5] * 100
    + [35] * 200
    + [5] * 200
)

limits = Limits(
    iops=200
)

for policy in (
    "fixed",
    "blind",
    "aware"
):
    result = simulate(
        limits,
        Demand(),
        arrivals,
        policy
    )

    print(
        policy,
        result["completed"],
        result["rejected"],
        result["core_seconds"]
    )
```

Actual recorded results:

```plaintext
fixed 3590 4910 100.0
blind 3590 4910 143.6
aware 3590 4910 100.0
```

### **14.4 Lab C — Investigate scaling delay**

```python
from governance import (
    Limits,
    Demand,
    simulate
)

arrivals = [5] * 100 + [35] * 200 + [5] * 200

for delay in (1, 5, 10, 20, 50):
    result = simulate(
        Limits(delay=delay),
        Demand(),
        arrivals,
        "aware"
    )

    print(
        delay * 100,
        result["completed"],
        result["rejected"],
        result["p99_bucket_ms"]
    )
```

This is a proposed additional sensitivity experiment. The complete delay sweep was not executed for the recorded report.

### **14.5 Lab D — Shared resource allocation**

```python
from governance import (
    Limits,
    Demand,
    pool
)

result = pool(
    Limits(),
    [Demand(), Demand()],
    [35, 5],
    [15, 15]
)

print(result)
```

Actual result:

```plaintext
{
    'completed': [15, 5],
    'rejected': [20, 0],
    'remaining': [
        0,
        40,
        1920,
        160,
        1200,
        1200
    ]
}
```

The remaining resource vector follows the order CPU, IOPS, storage, log, connections and workers.

### **14.6 Lab E — Inspect time-series evidence**

```python
import json

with open("governance-report.json") as f:
    report = json.load(f)

case = report["cases"]["cpu_aware"]

for row in case["rows"]:
    print(
        row["t"] * 100,
        row["cores"],
        row["capacity"],
        row["completed"],
        row["queued"]
    )
```

The report contains 9,000 interval records across the 18 simulation cases.

This permits independent inspection of compute allocation, modeled capacity, queue depth and completed operations.

### **14.7 Lab F — Authorized Azure SQL diagnostics**

The package includes a read-only diagnostic script:

Download diagnostics.sql

Execute it only against an approved database using an identity with appropriate monitoring permissions.

The script covers resource statistics, resource governance, waits, active requests, memory grants, file I/O, log usage, Query Store and index usage.

No production database was contacted during this lesson.

### **14.8 Actual environment capabilities**

| Tool              | Detected status |
| ----------------- | --------------- |
| Python            | Available       |
| Azure CLI         | Not found       |
| Bicep CLI         | Not found       |
| Terraform         | Not found       |
| .NET SDK          | Not found       |
| SQL Server client | Not found       |
| PostgreSQL client | Not found       |
| MySQL client      | Not found       |
| Docker            | Not found       |
| Podman            | Not found       |
| Linux perf        | Not found       |

These results are executable-path detection results, not exhaustive proof that every corresponding component is absent from the machine.

### **14.9 Actual BankCloud regression coverage**

Thirteen new tests were implemented.

| Test                | Validation                                  |
| ------------------- | ------------------------------------------- |
| `test_bounds`       | Configuration bounds and type validation    |
| `test_demand`       | Invalid resource demand                     |
| `test_capacity`     | Default capacity calculation                |
| `test_limits`       | Five independent non-CPU bottlenecks        |
| `test_conservation` | All 18 workload accounting invariants       |
| `test_scaling`      | Delayed compute adjustment                  |
| `test_aware`        | Avoidance of unnecessary compute cost       |
| `test_missing`      | Missing latency when no operations complete |
| `test_cost`         | Compute cost arithmetic                     |
| `test_pool`         | Shared budget and individual caps           |
| `test_pool_fair`    | Equal allocation for symmetric demand       |
| `test_arrivals`     | Invalid arrival rejection                   |
| `test_determinism`  | Reproducible simulation results             |

Actual baseline before implementation:

```plaintext
----------------------------------------------------------------------
Ran 15 tests in 0.007s

OK
```

Actual complete BankCloud regression after implementation:

```plaintext
----------------------------------------------------------------------
Ran 28 tests in 0.065s

OK
```

### **14.10 Resolution of the incomplete BankPerf regression**

Lesson 75 could not complete the BankPerf v1.0 rerun because of an execution timeout.

For Lesson 76, the original inherited BankPerf archive was extracted into an isolated directory and executed with an explicit 180-second process timeout.

**The previously incomplete BankPerf regression has now completed successfully.**

```plaintext
----------------------------------------------------------------------
Ran 176 tests in 33.175s

OK
```

Process exit code:

```plaintext
0
```

The previous incomplete log remains preserved in the package.

### **14.11 Complete inherited regression results**

Successful final test executions

# **533/533**

Completed final suites

# **4/4**

**BankCloud v0.2**

0.065s

28/28

**BankPerf v1.0**

33.175s

176/176

**BankDDS v1.0**

13.345s

207/207

**BankDBRE v1.0**

1.977s

122/122

The separate 15-test pre-implementation baseline is excluded from the final-suite total.

The three inherited project suites were run in separate directories and concurrently. Their durations should not be treated as controlled performance comparisons.

### **14.12 Investigation of inherited SQLite warnings**

The BankPerf rerun contains 24 occurrences of:

```plaintext
ResourceWarning: unclosed database
```

Inspection also identified SQLite connection creation in inherited fixture modules, including:

```plaintext
dds_fixture/cdc.py
dds_fixture/event_store.py
dds_fixture/transactions.py
```

However, connection creation alone does not prove a leak, and the warning output does not establish the exact allocation origin of every unclosed connection.

An important Python detail is that the SQLite connection context manager manages transaction completion, not necessarily connection closure.

For example:

```python
import sqlite3

with sqlite3.connect("bank.db") as conn:
    conn.execute("SELECT 1")
```

Exiting this context does not itself guarantee that `conn.close()` has been called.

An explicit ownership pattern is:

```python
from contextlib import closing
import sqlite3

with closing(
    sqlite3.connect("bank.db")
) as conn:
    with conn:
        conn.execute("SELECT 1")
```

The inherited code was not modified because a complete root-cause investigation is still required.

The regression timeout issue is resolved for this run. The SQLite resource-ownership issue remains open.

### **14.13 Actual execution evidence**

| Evidence                      | Download               |
| ----------------------------- | ---------------------- |
| Complete project              | BankCloud v0.2 ZIP     |
| All 18 simulation reports     | governance-report.json |
| Pre-implementation baseline   | baseline-v02.txt       |
| Complete BankCloud regression | regression-v02.txt     |
| Completed BankPerf rerun      | bankperf-rerun-v02.txt |
| BankDDS rerun                 | bankdds-rerun-v02.txt  |
| BankDBRE rerun                | bankdbre-rerun-v02.txt |
| Reproduction instructions     | README-v02.md          |
| SQL diagnostics               | diagnostics.sql        |
| Managed reference source      | SqlRead.cs             |
| Infrastructure reference      | sql-reference.bicep    |

## **15. Production readiness, optimization methodology and engineering decisions**

### **15.1 Azure SQL performance incident runbook**

Performance incidentValidate financial correctnessMeasure goodput andlatencyCheck recent changesInspect resource utilizationSaturated resource?Plans and CPU demandPhysical I/O and accesspathsWrite amplificationParallelism and blockingNetwork, locks anddependenciesSelect targeted mitigationControlled changeValidate correctness andperformanceDocument and monitorCPUIOPS or storageLogWorkersNone

### **15.2 Optimization decision matrix**

| Bottleneck         | First investigation                | Potential mitigation                           |
| ------------------ | ---------------------------------- | ---------------------------------------------- |
| CPU                | Top queries and execution plans    | Query optimization or compute scaling          |
| IOPS               | Scans, lookups and physical reads  | Index and access-path optimization             |
| Storage throughput | Large scans and bulk I/O           | Reduce transfer or adjust storage architecture |
| Log generation     | Index maintenance and write volume | Reduce unnecessary writes or change capacity   |
| Log flush latency  | Commit frequency and storage       | Transaction and service-tier evaluation        |
| Memory             | Grants and cardinality             | Query optimization and memory capacity         |
| Workers            | Parallelism and blocking           | Concurrency and execution-plan tuning          |
| Connections        | Pool occupancy and holding time    | Shorter ownership and bounded pools            |
| tempdb             | Spills and temporary workloads     | Grant and query optimization                   |
| Network            | RTT and connection establishment   | Fewer round trips and appropriate routing      |
| Elastic pool       | Correlated database demand         | Isolation, scheduling or pool capacity         |
| Serverless         | Scaling and resume behavior        | Capacity floor or provisioned compute          |

### **15.3 Service-tier selection methodology**

| Workload                            | General Purpose       | Business Critical       | Hyperscale                            |
| ----------------------------------- | --------------------- | ----------------------- | ------------------------------------- |
| Standard retail OLTP                | Strong candidate      | Evaluate latency needs  | Evaluate growth                       |
| Latency-sensitive payment authority | Benchmark carefully   | Strong candidate        | Benchmark carefully                   |
| Very large transaction history      | Evaluate limits       | Evaluate limits         | Strong candidate                      |
| Multiple independent read workloads | Evaluate options      | Evaluate read scaling   | Strong candidate                      |
| Intermittent development            | Serverless candidate  | Often excessive         | Evaluate database size                |
| High-volume settlement              | Evaluate log capacity | Evaluate write behavior | Evaluate log and storage architecture |

These are engineering starting points rather than definitive purchasing recommendations.

### **15.4 Architecture decision records**

| ADR           | Decision                                         |
| ------------- | ------------------------------------------------ |
| ADR-CLOUD-020 | Extend the actual BankCloud v0.1 archive         |
| ADR-CLOUD-021 | Preserve all 14 inherited files                  |
| ADR-CLOUD-022 | Verify inherited archive SHA-256 identities      |
| ADR-CLOUD-023 | Execute the baseline before implementation       |
| ADR-CLOUD-024 | Rerun inherited projects in isolated directories |
| ADR-CLOUD-025 | Introduce 100 ms resource-budget intervals       |
| ADR-CLOUD-026 | Model six independent capacity dimensions        |
| ADR-CLOUD-027 | Compare fixed and two elastic policies           |
| ADR-CLOUD-028 | Bound compute scaling by non-CPU capacity        |
| ADR-CLOUD-029 | Implement explicit conservation exceptions       |
| ADR-CLOUD-030 | Preserve missing latency as `None`               |
| ADR-CLOUD-031 | Use deterministic workload fixtures              |
| ADR-CLOUD-032 | Model shared resource pools                      |
| ADR-CLOUD-033 | Use per-database operation caps                  |
| ADR-CLOUD-034 | Preserve fictional compute pricing               |
| ADR-CLOUD-035 | Include read-only SQL diagnostics                |
| ADR-CLOUD-036 | Bound managed read concurrency                   |
| ADR-CLOUD-037 | Keep financial write resolution separate         |
| ADR-CLOUD-038 | Preserve uncompiled infrastructure source        |
| ADR-CLOUD-039 | Avoid unauthorized cloud deployment              |
| ADR-CLOUD-040 | Preserve SQLite warnings as unresolved evidence  |

### **15.5 Risk register**

| Risk                             | Severity | Mitigation                                 |
| -------------------------------- | -------- | ------------------------------------------ |
| Financial duplication            | Critical | Durable operation identity                 |
| Incorrect ledger postings        | Critical | Atomic transactions and reconciliation     |
| Unknown commit outcome           | Critical | Authoritative outcome resolution           |
| Unauthorized resource deployment | Critical | Approved infrastructure workflow           |
| Public database exposure         | Critical | Network restrictions and identity controls |
| Log saturation                   | High     | Write-demand and capacity analysis         |
| Worker exhaustion                | High     | Concurrency and parallelism governance     |
| Pool contention                  | High     | Database isolation and scheduling          |
| Parameter-sensitive plans        | High     | Query Store and regression testing         |
| Unbounded retries                | High     | Retry ownership and deadlines              |
| Inherited connection warnings    | High     | Allocation tracing and ownership repair    |
| Unvalidated managed source       | High     | Build and integration tests                |
| Inaccurate simulator assumptions | Medium   | Calibrate against actual measurements      |
| Unexpected cloud costs           | High     | Budgets and validated capacity decisions   |

### **15.6 Technical debt status**

| Existing debt                                        | Lesson 76 status               |
| ---------------------------------------------------- | ------------------------------ |
| CLOUD-TD-001 — Incomplete BankPerf regression        | Resolved for current execution |
| CLOUD-TD-002 — SQLite connection warnings            | Investigated, unresolved       |
| CLOUD-TD-003 — Actual financial workload integration | Open                           |
| CLOUD-TD-004 — Managed source execution              | Open                           |
| CLOUD-TD-006 — Bicep compilation                     | Open                           |
| CLOUD-TD-009 — Finer simulation timing               | Partially addressed            |
| CLOUD-TD-010 — Bottleneck-aware scaling              | Implemented in new simulator   |
| CLOUD-TD-011 — Scaling hysteresis and cooldown       | Open                           |
| CLOUD-TD-012 — Independent storage throughput        | Implemented                    |
| CLOUD-TD-019 — Explicit conservation validation      | Implemented in new simulator   |
| CLOUD-TD-022 — Actual cloud telemetry                | Open                           |

Other unresolved technical debt from Lesson 75 remains applicable.

New technical debt:

| ID           | Outstanding work                                  |
| ------------ | ------------------------------------------------- |
| CLOUD-TD-025 | Implement event-driven resource occupancy         |
| CLOUD-TD-026 | Preserve fractional resource budgets across ticks |
| CLOUD-TD-027 | Model memory grants and spills                    |
| CLOUD-TD-028 | Model tempdb capacity independently               |
| CLOUD-TD-029 | Support variable per-operation demand             |
| CLOUD-TD-030 | Implement multi-interval elastic pools            |
| CLOUD-TD-031 | Add minimum resource reservations                 |
| CLOUD-TD-032 | Implement weighted resource fairness              |
| CLOUD-TD-033 | Add pool-level scaling experiments                |
| CLOUD-TD-034 | Calibrate model against real Azure SQL            |
| CLOUD-TD-035 | Validate diagnostic SQL and permissions           |
| CLOUD-TD-036 | Execute KQL against configured telemetry          |
| CLOUD-TD-037 | Complete secure infrastructure template           |
| CLOUD-TD-038 | Compile managed connectivity reference            |
| CLOUD-TD-039 | Bound managed admission waiters                   |
| CLOUD-TD-040 | Implement managed retry jitter                    |
| CLOUD-TD-041 | Implement actual financial outcome resolution     |
| CLOUD-TD-042 | Validate current SKU-specific limits              |
| CLOUD-TD-043 | Investigate SQLite allocation origins             |
| CLOUD-TD-044 | Add real service-specific cost accounting         |

### **15.7 Explicit implementation limitations and assumptions**

The following distinctions are essential for interpreting the lesson correctly.

| Area                                      | Actual status                     |
| ----------------------------------------- | --------------------------------- |
| BankCloud implementation                  | Executed                          |
| Original package preservation             | Verified                          |
| All inherited regression suites           | Completed successfully            |
| New simulation cases                      | 18 executed                       |
| Actual Azure SQL queries                  | None executed                     |
| Actual Azure SQL performance measurements | None                              |
| Actual Azure deployment                   | None                              |
| SQL diagnostics                           | Unexecuted reference              |
| C# source                                 | Uncompiled reference              |
| Bicep source                              | Uncompiled reference              |
| Financial ledger integration              | Not implemented in new simulator  |
| Latency                                   | 100 ms bucket-end approximation   |
| Elastic pool                              | Single-tick aggregate model       |
| Cost                                      | Fictional compute-only accounting |
| SQLite warnings                           | Unresolved                        |

I selected the resource budgets, 100 ms interval, operation demands, scaling delay, queue capacity and workload rates for controlled engineering comparisons.

The simulator discards fractional resource budgets at interval boundaries. It models worker and connection time as aggregate capacity rather than tracking individual resource ownership across intervals. It also lacks memory grants, tempdb behavior, actual network communication and real database transactions.

Consequently, the results validate the simulator's behavior, not Azure SQL's internal implementation.

Current Microsoft documentation was retrieved for resource governance, purchasing-related architecture, serverless support and Hyperscale. A comprehensive verification of every SKU limit, Singapore regional availability, lifecycle change, actual price and SLA condition was not completed.

For production decisions, those values must be verified for the intended subscription, region, hardware, service tier and deployment configuration.

## **16. References, engineering conclusions and next lesson**

### **16.1 Official technical references**

| Subject               | Documentation                                                                                                                                                                            |
| --------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Azure SQL overview    | [Azure SQL Database](https://learn.microsoft.com/en-us/azure/azure-sql/database/sql-database-paas-overview?view=azuresql\&utm_source=chatgpt.com)                                        |
| Resource governance   | [Azure SQL resource management](https://learn.microsoft.com/azure/azure-sql/database/resource-limits-logical-server?utm_source=chatgpt.com)                                              |
| Logical server limits | [Resource and subscription limits](https://learn.microsoft.com/en-us/azure/sql-database/sql-database-resource-limits?utm_source=chatgpt.com)                                             |
| Hyperscale            | [Hyperscale service tier](https://learn.microsoft.com/azure/azure-sql/database/service-tier-hyperscale?utm_source=chatgpt.com)                                                           |
| Serverless            | [Serverless compute tier](https://learn.microsoft.com/en-us/azure/azure-sql/database/serverless-tier-overview?view=azuresql\&utm_source=chatgpt.com)                                     |
| Serverless FAQ        | [Serverless features and limitations](https://learn.microsoft.com/en-us/azure/azure-sql/database/serverless-tier-faq?view=azuresql\&utm_source=chatgpt.com)                              |
| Connectivity          | [Azure SQL connectivity architecture](https://learn.microsoft.com/en-us/azure/azure-sql/database/connectivity-architecture?utm_source=chatgpt.com)                                       |
| Purchasing models     | [Azure SQL purchasing models](https://learn.microsoft.com/en-us/azure/azure-sql/database/purchasing-models?utm_source=chatgpt.com)                                                       |
| Elastic pools         | [Azure SQL elastic pools](https://learn.microsoft.com/en-us/azure/azure-sql/database/elastic-pool-overview?utm_source=chatgpt.com)                                                       |
| Query Store           | [Monitoring performance with Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store?utm_source=chatgpt.com) |
| Automatic tuning      | [Azure SQL automatic tuning](https://learn.microsoft.com/en-us/azure/azure-sql/database/automatic-tuning-overview?utm_source=chatgpt.com)                                                |
| Monitoring            | [Azure SQL monitoring](https://learn.microsoft.com/en-us/azure/azure-sql/database/monitoring-sql-database-azure-monitor?utm_source=chatgpt.com)                                          |
| Private networking    | [Azure SQL Private Link](https://learn.microsoft.com/en-us/azure/azure-sql/database/private-endpoint-overview?utm_source=chatgpt.com)                                                    |
| Managed connectivity  | [Microsoft.Data.SqlClient](https://learn.microsoft.com/en-us/sql/connect/ado-net/introduction-microsoft-data-sqlclient-namespace?utm_source=chatgpt.com)                                 |
| Pricing               | [Azure SQL Database pricing](https://azure.microsoft.com/en-us/pricing/details/azure-sql-database/?utm_source=chatgpt.com)                                                               |
| Regional availability | [Azure products by region](https://azure.microsoft.com/en-us/explore/global-infrastructure/products-by-region/?utm_source=chatgpt.com)                                                   |

The first six references were retrieved during this lesson. The remaining references are provided for further technical investigation.

### **16.2 Engineering conclusions**

| Principle                                             | Implication                                       |
| ----------------------------------------------------- | ------------------------------------------------- |
| Azure SQL retains SQL Server engine fundamentals      | Continue execution-plan and internals engineering |
| Resource governance is multidimensional               | CPU is only one capacity boundary                 |
| Log generation differs from log flush latency         | Diagnose the correct write bottleneck             |
| Worker demand differs from connection count           | Manage both independently                         |
| Elasticity is delayed                                 | Backlog can survive successful scaling            |
| Shared pools introduce correlated demand              | Evaluate simultaneous workload peaks              |
| Query Store aggregates execution evidence             | Weight statistics by execution count              |
| Read replicas introduce freshness considerations      | Preserve authoritative financial reads            |
| Managed identity does not grant automatic data access | Configure database authorization                  |
| Retries can amplify overload                          | Use bounded retry ownership                       |
| Financial correctness is infrastructure-independent   | Preserve idempotency and reconciliation           |
| Simulation is not production measurement              | Validate against actual Azure SQL                 |

### **16.3 Most important experimental finding**

CPU-bound elastic goodput improvement

# **50.81%**

Non-CPU-bound goodput improvement

# **0%**

Unnecessary compute from demand-only scaling

# **+43.6%**

Compute saved by resource-aware scaling

# **30.36%**

Results from controlled deterministic BankCloud v0.2 simulations.

The most effective cloud performance optimization is not necessarily increasing capacity. It is reducing resource demand or increasing the capacity of the resource that actually limits validated goodput.

### **16.4 Phase 06 roadmap**

| Lesson | Topic                                        | BankCloud        |
| ------ | -------------------------------------------- | ---------------- |
| 75     | Cloud Database Architecture & Service Models | v0.1 — Completed |
| 76     | Azure SQL Performance Engineering            | v0.2 — Completed |
| 77     | Azure SQL Managed Instance & SQL Server VM   | v0.3 — Next      |
| 78     | Azure PostgreSQL Engineering                 | v0.4             |
| 79     | Azure Cosmos DB Performance                  | v0.5             |
| 80     | Azure Managed Redis Engineering              | v0.6             |
| 81     | Cloud Messaging & Event Engineering          | v0.7             |
| 82     | Cloud Analytical Data Platforms              | v0.8             |
| 83     | Cloud FinOps & Capacity Engineering          | v0.9             |
| 84     | Enterprise Azure Data Platform Capstone      | v1.0             |

### **16.5 Curriculum progress**

Overall curriculum coverage

# **73.08%**

76 of 104 lessons

Phase 06 coverage

# **20%**

2 of 10 lessons

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems

14/14

05 — Application & System Performance

16/16

06 — Cloud Data Platform Engineering

2/10

07 — Financial & Banking Data

0/12

08 — Advanced Performance Masterclass

0/8

28 lessons remaining. Coverage indicates lessons delivered, not independently verified mastery.

# **Next lesson — Lesson 77: Azure SQL Managed Instance & SQL Server VM**

## **Complete Lesson 77 prompt**

Start Lesson 77 — Azure SQL Managed Instance & SQL Server VM.

Continue Phase 06 — Cloud Data Platform Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Follow our established 16-section learning standard. Teach me in full technical detail.

Include Azure SQL Managed Instance architecture, instance-level compatibility, virtual network integration, managed instance subnets, service-managed infrastructure, management and data planes, connectivity endpoints, private connectivity, DNS, TLS, Microsoft Entra authentication, managed identities, SQL Server Agent, cross-database workloads, linked-server considerations, instance-level configuration and migration compatibility.

Include Managed Instance General Purpose, Next-gen General Purpose where supported, Business Critical, compute models, storage architecture, remote storage, local SSD storage, high-availability replicas, failover groups, backup architecture, point-in-time restore, maintenance windows, instance pools where applicable, resource governance, service limits and instance-level performance boundaries.

Include SQL Server on Azure Virtual Machines, Azure VM architecture, hypervisors, virtual CPUs, VM families, NUMA, memory allocation, Azure Managed Disks, Premium SSD, Premium SSD v2, Ultra Disk, disk striping, Storage Spaces, disk caching, host caching, temporary disks, storage latency, IOPS, throughput, VM-level storage limits, network bandwidth, accelerated networking, availability zones and SQL IaaS Agent extension.

Include SQL Server VM operating-system and database performance engineering, Windows Server, Linux where applicable, SQLOS scheduling, max server memory, MAXDOP, cost threshold for parallelism, tempdb configuration, transaction-log layout, data-file layout, instant file initialization, buffer pool, checkpoints, antivirus exclusions where applicable, power configuration, memory pressure, NUMA locality and virtualized hardware performance.

Include Azure SQL Database versus Managed Instance versus SQL Server VM, service responsibility boundaries, feature compatibility, control-plane differences, database and instance-level resource governance, performance visibility, operational effort, security, licensing, Azure Hybrid Benefit where eligible, reserved capacity, backup responsibility, high availability, disaster recovery and total cost of ownership.

Include mathematical models for CPU capacity, NUMA locality, disk striping, aggregate IOPS, storage throughput, VM-level resource ceilings, queue depth, disk latency, log-generation rate, write amplification, connection occupancy, worker saturation, memory pressure, replica throughput, recovery time, availability composition, cost per validated operation and performance-per-cost optimization.

Correlate Managed Instance and SQL Server VM performance with Lessons 01–76, especially SQL Server execution plans, SQLOS, storage engine internals, buffer management, transaction logging, database reliability, replication, high availability, backup and restore, operating-system performance, CPU and memory performance, networking and Azure SQL resource governance.

Implement BankCloud v0.2 to v0.3 using the actual previous package. Inspect and preserve all inherited files and archive identities. Execute the complete inherited BankCloud baseline before implementation.

Carry forward the successful BankPerf v1.0 regression rerun from Lesson 76, unresolved SQLite connection resource warnings, unavailable managed compilation, unavailable Bicep validation, unvalidated Azure SQL diagnostic scripts and all remaining BankCloud technical debt.

Implement a bounded Managed Instance and SQL Server VM capacity simulator covering compute, memory, disk IOPS, disk throughput, VM-level storage ceilings, disk striping, transaction-log demand, storage queueing, instance-level resource allocation, database workload contention and service-model cost comparisons.

Implement controlled experiments comparing single-disk and striped-disk configurations, disk-level and VM-level bottlenecks, CPU-bound and storage-bound workloads, transaction-log saturation, shared instance contention, dedicated databases and resource-aware capacity optimization.

Where supported, execute actual local file I/O experiments using bounded temporary files, controlled sequential and random access patterns, explicit durability operations, deterministic data validation, elapsed time, throughput, IOPS and latency distributions.

Clearly distinguish buffered file I/O, operating-system page-cache behavior, durable flush requests, local filesystem measurements, modeled cloud disk performance and unavailable actual Azure Managed Disk measurements.

Do not fabricate physical disk latency, cloud disk IOPS, storage-controller behavior, Managed Instance performance, SQL Server execution plans or Azure VM benchmark results.

Implement representative T-SQL diagnostic scripts for Managed Instance and SQL Server VM, including instance-level DMVs, database resource statistics where applicable, wait statistics, file I/O statistics, SQL Server memory configuration, NUMA and scheduler diagnostics, worker exhaustion, blocking, transaction-log investigation, tempdb usage, Query Store and execution-plan analysis.

Clearly distinguish Azure SQL Database, Managed Instance and self-managed SQL Server diagnostic availability and permissions.

Implement representative C#/.NET connectivity and bounded workload source using Microsoft.Data.SqlClient, connection pooling, managed identity where supported, parameterized SQL, explicit deadlines, bounded retries, durable financial operation identity and unknown commit outcome resolution.

Include Bicep or Terraform reference infrastructure for Managed Instance and SQL Server VM, secure networking, managed identities, storage configuration, diagnostic settings, high availability concepts and approved deployment workflows.

Detect actual Azure CLI, Terraform, Bicep, .NET SDK, SQL Server tooling, local database engines, Docker, operating-system diagnostics, filesystem capabilities and storage benchmarking tools.

Do not create billable cloud resources, modify subscriptions, expose credentials, access production databases or execute destructive storage experiments without explicit authorization.

Where actual Azure access is unavailable, execute supported local experiments and provide reproducible infrastructure and diagnostic source. Clearly distinguish executed measurements, deterministic simulations, uncompiled source and unavailable cloud measurements.

Use current official Microsoft documentation for Managed Instance architecture, supported features, service tiers, resource limits, Azure VM families, managed disk types, disk caching, SQL Server VM configuration, licensing, regional availability, pricing models and SLA conditions. Do not fabricate current limits, prices or service availability.

Implement meaningful regression tests covering configuration validation, disk and VM resource ceilings, striping calculations, resource contention, workload bounds, deterministic fixtures, operation-count conservation, latency accounting, cost calculations, unavailable-tool handling, local file validation and inherited compatibility.

Execute the complete new regression suite and supported inherited regression suites. Preserve inherited files byte-for-byte unless a necessary compatibility change is explicitly documented.

Investigate inherited SQLite resource ownership where feasible without altering original archived projects. Report exact evidence and unresolved allocation origins rather than assuming all warnings have the same cause.

Include enterprise banking scenarios for legacy core banking migration, SQL Server Agent settlement jobs, cross-database financial workflows, high-volume payment processing, transaction-log saturation, tempdb contention, disk throughput limits, VM storage ceilings, database failover, disaster recovery, financial reconciliation and Managed Instance versus SQL Server VM architecture decisions.

Include mathematical derivations, internal architecture diagrams, execution sequences, interactive calculators, controlled experiments, Python implementations, C# implementations, T-SQL diagnostics, production runbooks, engineering decision matrices, architecture decision records, risk register, technical debt and explicit implementation limitations.

Provide downloadable BankCloud v0.3 source code, structured measurement reports, complete available regression evidence and reproducible execution instructions.

Conclude with the complete Lesson 78 prompt — Azure PostgreSQL Engineering.

No knowledge assessment. Maximum 5,000 lines. Do not include a separate Lesson deliverables section.

Start Lesson 77 — Azure SQL Managed Instance & SQL Server VM&#x20;
