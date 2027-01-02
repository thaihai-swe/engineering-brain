# **Lesson 77 — Azure SQL Managed Instance & SQL Server VM**

## **Phase 06 — Cloud Data Platform Engineering**

## **1. Database service models and architectural foundations**

### **1.1 From database-level management to instance-level engineering**

In Lesson 76, we examined Azure SQL Database performance through six independent resource dimensions: CPU, IOPS, storage throughput, transaction-log generation, connections and workers.

We now extend those concepts to two additional deployment models:

- **Azure SQL Managed Instance (MI):** A managed database service offering substantial SQL Server instance-level compatibility.
- **SQL Server on Azure Virtual Machines (VM):** An infrastructure-as-a-service deployment providing operating-system and database-engine control.

The fundamental difference is the boundary of operational responsibility.

Azure SQL Database

Application

Database schema

SQL instance

Operating system

Virtualization

Physical hardware

Managed Instance

Application

Database schema

SQL instance

Operating system

Virtualization

Physical hardware

SQL Server VM

Application

Database schema

SQL instance

Operating system

Virtualization

Physical hardware

Customer-managed layer

Service-managed layer

Simplified responsibility model. Managed Instance customers still control supported instance settings and database objects.

### **1.2 Deployment model comparison**

| Capability                   | SQL Database            | Managed Instance | SQL Server VM                     |
| ---------------------------- | ----------------------- | ---------------- | --------------------------------- |
| Service model                | PaaS                    | PaaS             | IaaS                              |
| Management boundary          | Database                | Instance         | VM and instance                   |
| Operating-system access      | No                      | No               | Yes                               |
| SQL Server Agent             | Not native              | Supported        | Supported                         |
| Cross-database queries       | Restricted alternatives | Supported        | Supported                         |
| Instance-level configuration | Limited                 | Supported subset | Extensive                         |
| Physical file placement      | Service-managed         | Service-managed  | Customer-controlled               |
| Disk configuration           | Service-managed         | Service-managed  | Customer-controlled               |
| SQL patching                 | Managed                 | Managed          | Customer or configured automation |
| HA architecture              | Managed                 | Managed          | Customer-designed or configured   |
| Migration compatibility      | Application-dependent   | High             | Highest flexibility               |
| Operational responsibility   | Lower                   | Moderate         | Higher                            |

### **1.3 Why instance-level compatibility matters in banking**

A legacy core banking platform may contain:

- Customer and account databases.
- Payment and settlement databases.
- SQL Server Agent reconciliation jobs.
- Cross-database stored procedures.
- Instance-level logins and security policies.
- Linked servers and external integrations.
- Legacy backup and disaster-recovery processes.

Migrating such a platform to Azure SQL Database may require substantial architectural changes. Managed Instance can preserve many instance-level behaviors, while SQL Server VM offers greater control over the original operating environment.

Compatibility is not the same as performance equivalence. A successfully migrated database can still suffer from different storage latency, resource limits, memory allocation and network behavior.

### **1.4 Fundamental performance model**

For an instance hosting multiple databases:

\\[ X\_{\text{instance}}\leq \min(C\_{\text{CPU}},C\_{\text{memory}}, C\_{\text{IOPS}},C\_{\text{bandwidth}}, C\_{\text{log}},C\_{\text{workers}}) \\]

For each resource \\(r\\), the combined demand must satisfy:

\\[ \sum\_{i=1}^{n}X_i d\_{i,r}\leq B_r \\]

Where:

- \\(X_i\\) is the throughput of database workload \\(i\\).
- \\(d\_{i,r}\\) is its resource demand per operation.
- \\(B_r\\) is the available instance-level resource budget.

Unlike isolated single-database provisioning, instance-level engineering must explicitly account for interference between databases.

## **2. Azure SQL Managed Instance architecture**

### **2.1 Instance-level architecture**

Banking applicationsVirtual networkManaged Instance endpointSQL Server engineCore banking databasePayment databaseSettlement databaseSystem databasesSQL Server AgentAzure management planeManaged storageHigh availabilityinfrastructureManaged backupsService management

Managed Instance exposes a shared SQL instance environment without providing direct access to the underlying operating system.

The engineering consequence is that you can investigate instance-level database-engine behavior, but cannot directly tune the underlying hypervisor, operating-system storage driver or physical storage controller.

### **2.2 Management plane versus data plane**

| Dimension      | Management plane                      | Data plane                           |
| -------------- | ------------------------------------- | ------------------------------------ |
| Purpose        | Provision and configure service       | Execute database operations          |
| Interface      | Azure Resource Manager                | SQL/TDS endpoint                     |
| Authorization  | Azure RBAC                            | SQL and Entra database authorization |
| Examples       | Change compute tier, configure backup | SELECT, INSERT, EXECUTE              |
| Failure impact | Management operations may fail        | Application operations may fail      |

Management-plane availability and database availability are not identical.

### **2.3 Networking architecture**

Managed Instance uses virtual network integration and a dedicated delegated subnet. Network configuration must accommodate service-managed requirements.

Application subnetDNS resolutionManaged Instance endpointDelegated MI subnetOn-premises data centerVPN or ExpressRoute

Important design considerations include subnet address capacity, DNS resolution, network security rules, routing, connectivity policy, private connectivity and TLS validation.

Do not apply ordinary VM subnet restrictions indiscriminately to a Managed Instance subnet. Its service-managed networking requirements differ.

### **2.4 General Purpose**

The General Purpose architecture separates database compute from remote durable storage.

**Managed SQL instance**

CPU · Buffer pool · Workers · Query execution

Remote storage access

Data storage

Log storage

Remote storage performance can make physical reads, checkpoints, transaction-log writes and cache effectiveness especially important.

Next-gen General Purpose introduces a different storage architecture and additional storage-performance flexibility. Its supported hardware, capacity configuration and availability must be checked against the current service documentation.

### **2.5 Business Critical**

Business Critical uses replica-based high availability with local storage associated with database compute replicas.

**Primary replica**

SQL execution and local SSD storage

Log replication and coordination

Secondary 1

Local storage

Secondary 2

Local storage

Secondary 3

Local storage

Conceptual replica topology; exact configuration depends on service capabilities.

Local SSD storage can reduce data-page access latency. Commit latency can still include log hardening, scheduling and synchronous replication coordination.

### **2.6 SQL Server Agent and shared workload interference**

A settlement job may run inside the same instance that processes real-time payments.

If payment processing consumes six effective cores and settlement consumes four, an eight-core instance experiences offered CPU demand of:

\\[ U\_{\text{offered}}=\frac{6+4}{8}=125\\% \\]

The result may be queueing, longer query execution and payment latency amplification.

Moving a job to a managed database service does not eliminate its resource consumption.

### **2.7 Availability and disaster recovery**

Managed Instance provides service-managed availability and backup capabilities. Additional disaster-recovery mechanisms, including failover groups, must be evaluated for regional failure scenarios.

Distinguish:

| Mechanism               | Primary objective                          |
| ----------------------- | ------------------------------------------ |
| Local high availability | Recover from local component failures      |
| Zone redundancy         | Reduce availability-zone failure exposure  |
| Failover group          | Support cross-region disaster recovery     |
| Point-in-time restore   | Recover an earlier database state          |
| Long-term retention     | Preserve historical backup recovery points |

None of these mechanisms independently guarantees financial correctness after an interrupted transaction.

## **3. SQL Server on Azure Virtual Machines**

### **3.1 Virtualized database architecture**

SQL Server query processorSQLOSWindows or Linux guest OSVirtual CPU and memoryVirtual storage controllerVirtual network adapterHypervisor and physical hostAzure managed storageAzure virtual network

SQL Server VM provides control over the guest operating system, SQL Server configuration, storage layout and database-engine deployment.

This additional control creates both optimization opportunities and operational responsibilities.

### **3.2 Azure VM family selection**

| VM family category | Resource emphasis          | Database suitability                      |
| ------------------ | -------------------------- | ----------------------------------------- |
| General purpose    | Balanced CPU and memory    | General SQL workloads                     |
| Compute optimized  | CPU capacity               | CPU-intensive processing                  |
| Memory optimized   | Memory-to-vCPU ratio       | Large buffer pools and OLTP               |
| Storage optimized  | Storage-oriented resources | I/O-intensive workloads                   |
| Burstable          | Credit-based CPU           | Carefully evaluated development workloads |

Individual VM generations have different memory, disk, network and CPU limits. Family names alone are insufficient for capacity planning.

### **3.3 vCPU versus physical CPU**

A virtual CPU represents a schedulable virtual processor exposed to the guest operating system.

It should not automatically be treated as an entire dedicated physical core.

Effective performance depends on:

- Processor generation and clock behavior.
- Simultaneous multithreading.
- Hypervisor scheduling.
- NUMA topology.
- Cache locality.
- Memory bandwidth.
- Workload instruction characteristics.

This connects directly to Lessons 60 and 61 on operating-system and CPU performance.

### **3.4 NUMA and SQL Server**

**NUMA node 0**

CPU 0

CPU 1

CPU 2

CPU 3

Local memory

**NUMA node 1**

CPU 4

CPU 5

CPU 6

CPU 7

Local memory

Inter-node memory access

Conceptual guest-visible NUMA topology, not a measured Azure VM.

If local memory access takes 80 ns and remote access takes 140 ns, with remote-access fraction \\(f\\):

\\[ E[T]=(1-f)80+f140 \\]

| Remote access fraction | Mean modeled latency |
| ---------------------- | -------------------- |
| 0%                     | 80 ns                |
| 25%                    | 95 ns                |
| 50%                    | 110 ns               |
| 75%                    | 125 ns               |
| 100%                   | 140 ns               |

These are illustrative hardware values.

SQL Server's scheduler and memory-node architecture attempts to exploit locality. Poor workload placement, skewed memory access or inappropriate affinity settings can reduce scaling efficiency.

## **4. Azure Managed Disks and storage engineering**

### **4.1 Storage types**

| Disk type      | General characteristics                |
| -------------- | -------------------------------------- |
| Standard HDD   | Cost-oriented magnetic storage         |
| Standard SSD   | General-purpose SSD storage            |
| Premium SSD    | Performance-oriented managed SSD       |
| Premium SSD v2 | More flexible performance provisioning |
| Ultra Disk     | High-performance configurable storage  |

Support for caching, bursting, disk attachment, redundancy, VM families and availability zones varies by disk type.

Do not assume Premium SSD v2 or Ultra Disk supports every feature available with conventional Premium SSD.

### **4.2 Storage I/O path**

**SQL Server buffer pool**

Logical reads and dirty pages

**SQL Server I/O subsystem**

Physical reads, writes and log flushes

**Guest operating system**

Filesystem and storage drivers

**Virtual storage controller**

VM-level I/O limits

**Optional host caching**

Supported cache policy and disk type

**Azure Managed Disk**

Disk-level IOPS and throughput limits

**Durable storage infrastructure**

Service-managed persistence

A storage bottleneck may occur at the disk level or at the VM-level aggregate storage boundary.

Adding disks cannot overcome a saturated VM-level limit.

### **4.3 IOPS versus throughput**

\\[ Bandwidth=IOPS\times IOSize \\]

For 8,000 IOPS:

| Average I/O size | Theoretical throughput |
| ---------------- | ---------------------- |
| 4 KiB            | 31.25 MiB/s            |
| 8 KiB            | 62.5 MiB/s             |
| 64 KiB           | 500 MiB/s              |
| 256 KiB          | 2,000 MiB/s            |

SQL Server data pages are 8 KiB, but actual physical I/O requests may be larger because of read-ahead, write aggregation and other storage-engine behavior.

### **4.4 Disk striping**

SQL Server data volume

Striped logical storage

Disk 1

B0

B4

B8

Disk 2

B1

B5

B9

Disk 3

B2

B6

B10

Disk 4

B3

B7

B11

Conceptual block distribution across four disks.

For equal disks under ideal balanced access:

\\[ I\_{\text{aggregate}}= \min(nI\_{\text{disk}},I\_{\text{VM}}) \\]

\\[ B\_{\text{aggregate}}= \min(nB\_{\text{disk}},B\_{\text{VM}}) \\]

Real scaling may be lower due to uneven access, stripe alignment, queueing, caching and workload characteristics.

### **4.5 Interactive disk capacity calculator**

Number of disks4

IOPS per disk3,000

VM IOPS limit8,000

Disk throughput (MiB/s)125

VM throughput (MiB/s)250

Average I/O request size

4 KiB8 KiB64 KiB256 KiB

Effective IOPS bound

# **8,000**

Effective throughput bound

# **62.5 MiB/s**

Aggregate disk IOPS

12,000

VM IOPS

8,000

Throughput-derived IOPS

32,000

Hypothetical limits, not Azure SKU specifications. Assumes sustained balanced I/O without cache or bursting.

### **4.6 Storage queue depth**

Applying Little's Law:

\\[ Q=IOPS\times T\_{IO} \\]

For 10,000 IOPS at a mean I/O latency of 2 ms:

\\[ Q=10000(0.002)=20 \\]

A queue depth of approximately 20 outstanding requests would be required under these steady-state assumptions.

Increasing queue depth can improve device utilization, but excessive queue depth can increase latency.

### **4.7 Host caching**

| Cache configuration | Engineering consideration                           |
| ------------------- | --------------------------------------------------- |
| None                | Common starting point for transaction-log disks     |
| Read-only           | Can benefit supported data-disk read workloads      |
| Read/write          | Requires careful evaluation of durability semantics |

SQL Server depends on correct durable-write behavior. Do not enable write caching merely because a benchmark reports higher throughput.

### **4.8 Recommended logical storage separation**

SQL ServerData volumeTransaction-log volumetempdb volumeBackup destinationManaged data disksManaged log disksAppropriate temporary orpersistent storageDurable backup storage

Separate volumes improve observability and may reduce resource interference, but they do not necessarily provide independent physical storage or independent VM-level capacity.

Temporary disks must never hold the only durable copy of financial data or transaction logs.

## **5. Mathematical foundations of instance and VM performance**

### **5.1 CPU service demand**

For \\(C\\) effective cores and CPU demand \\(D_c\\) milliseconds per operation:

\\[ X_c=\frac{1000C}{D_c} \\]

Eight cores with four CPU-ms per payment:

\\[ X_c=\frac{8000}{4}=2000/s \\]

### **5.2 Memory occupancy**

Suppose each operation holds an average of 80 MiB of execution memory for 100 ms.

\\[ D_m=80(100)=8000\ MiB\cdot ms \\]

With an available modeled memory budget of 8,192 MiB:

\\[ X_m=\frac{8192(1000)}{8000}=1024/s \\]

This is an aggregate occupancy approximation. Real memory grants are discrete allocations with overlapping lifetimes and cannot always be represented by a fluid budget.

### **5.3 Combined storage and transaction-log capacity**

For each payment requiring eight I/O operations, 64 KiB of storage transfer and 16 KiB of log generation:

| Resource           | Hypothetical budget | Capacity |
| ------------------ | ------------------- | -------- |
| CPU                | 8 cores             | 2,000/s  |
| Execution memory   | 8,192 MiB           | 1,024/s  |
| IOPS               | 8,000/s             | 1,000/s  |
| Storage throughput | 256,000 KiB/s       | 4,000/s  |
| Log generation     | 16,000 KiB/s        | 1,000/s  |

01.5K3K4.5KCPUMemoryIOPSBandwidthLog

The joint IOPS and log bottlenecks limit modeled throughput to 1,000 payments/s.

### **5.4 Queueing and saturation**

For an idealized M/M/1 queue:

\\[ \rho=\frac{\lambda}{\mu} \\]

\\[ E[T]=\frac{1}{\mu-\lambda} \\]

Storage utilization80%

Mean response time relative to mean service time

# **5.00×**

Idealized single-server queue; not a prediction of Azure storage latency.

The nonlinear latency increase near saturation explains why sustained maximum utilization is generally an unsuitable operating target for latency-sensitive payment processing.

### **5.5 Availability composition**

If three independent serial dependencies each have 99.99% availability:

\\[ A\_{\text{system}}=0.9999^3 \\]

\\[ A\_{\text{system}}\approx99.970003\\% \\]

Actual cloud dependencies are not necessarily independent. Shared regional, identity, network and control-plane failures can invalidate this simplified model.

### **5.6 Recovery time**

A useful recovery decomposition is:

\\[ RTO=T\_{\text{detect}}+ T\_{\text{decision}}+ T\_{\text{failover}}+ T\_{\text{reconnect}}+ T\_{\text{validate}} \\]

Financial systems must include transaction-outcome resolution and reconciliation in their recovery validation.

## **6. SQL Server operating-system and execution-engine optimization**

### **6.1 SQL Server memory architecture**

VM physical memoryallocationGuest operating systemSQL Server processMonitoring and otherprocessesBuffer poolPlan cacheQuery execution memoryLock and transactionstructuresOther allocations

The `max server memory` configuration controls important SQL Server memory allocations, but is not a hard limit on every byte allocated by the process.

A simplified planning equation is:

\\[ M\_{\text{SQL target}}\leq M\_{\text{VM}}-M\_{\text{OS}}-M\_{\text{other}}-M\_{\text{headroom}} \\]

For a hypothetical 64 GiB VM:

| Allocation                    | Memory |
| ----------------------------- | ------ |
| Operating system              | 6 GiB  |
| Monitoring and other services | 2 GiB  |
| Additional headroom           | 4 GiB  |
| Candidate SQL memory target   | 52 GiB |

The corresponding candidate value is:

\\[ 52(1024)=53248\ MiB \\]

This is a worked example, not a universal recommended setting.

Inspect the current configuration before considering any changes:

```sql
SELECT
    name,
    value,
    value_in_use,
    description
FROM sys.configurations
WHERE name IN
(
    'min server memory (MB)',
    'max server memory (MB)',
    'max degree of parallelism',
    'cost threshold for parallelism'
);
```

### **6.2 SQLOS scheduling**

SQL Server uses SQLOS to manage workers, schedulers, synchronization and resource coordination.

SQL request

Execution tasks and workers

Scheduler 0

Running

Runnable

Waiting

Scheduler 1

Running

Runnable

Waiting

Scheduler 2

Running

Runnable

Waiting

Scheduler diagnostics:

```sql
SELECT
    scheduler_id,
    cpu_id,
    parent_node_id,
    current_tasks_count,
    runnable_tasks_count,
    current_workers_count,
    active_workers_count,
    work_queue_count,
    pending_disk_io_count
FROM sys.dm_os_schedulers
WHERE status = 'VISIBLE ONLINE';
```

Sustained runnable queue growth across multiple schedulers can indicate CPU pressure. A single snapshot is insufficient to establish sustained saturation.

### **6.3 MAXDOP and cost threshold**

`MAXDOP` controls the maximum degree of parallelism for eligible execution operations.

The cost threshold for parallelism influences whether the optimizer considers parallel plans. Optimizer cost is an internal estimate, not measured execution time in seconds.

Consider the following simplified comparison:

| Query strategy | Elapsed time | CPU consumed |
| -------------- | ------------ | ------------ |
| Serial         | 800 ms       | 800 CPU-ms   |
| Parallel       | 250 ms       | 1,000 CPU-ms |

Parallel execution improves individual query latency while increasing aggregate CPU consumption in this example.

For a high-concurrency payment authority, optimizing single-query latency can conflict with optimizing total goodput.

### **6.4 tempdb engineering**

Common tempdb consumers include:

| Consumer         | Cause                               |
| ---------------- | ----------------------------------- |
| Sort spills      | Insufficient execution memory       |
| Hash spills      | Cardinality or memory pressure      |
| Temporary tables | Application and procedure design    |
| Worktables       | Intermediate query processing       |
| Version store    | Applicable row-versioning workloads |

Version-store placement can differ when Accelerated Database Recovery and related features are enabled.

SQL Server VM allows control over tempdb file layout and storage placement. Managed Instance provides less underlying storage control.

For self-managed SQL Server:

- Start with a sensible number of equally sized data files.
- Use consistent growth increments.
- Pre-size files for predictable workloads.
- Investigate allocation contention before increasing file count.
- Ensure temporary storage is recreated and available after VM restart or relocation.

### **6.5 Data and log file growth**

Repeated autogrowth can introduce latency and storage-management overhead.

Pre-sizing files can reduce growth events, but capacity must be monitored to avoid running out of disk space.

Instant file initialization can accelerate eligible data-file allocation. Transaction-log initialization has different rules, including version-dependent exceptions for certain small growth operations.

### **6.6 Checkpoint pressure**

A simplified dirty-page model is:

\\[ D\_{t+1}=D_t+W_t-F_t \\]

Where:

- \\(D_t\\) is the number of dirty pages.
- \\(W_t\\) is newly dirtied pages.
- \\(F_t\\) is flushed pages.

If the workload dirties 12,000 pages/s while storage can flush 8,000 pages/s:

\\[ \Delta D=4000\ pages/s \\]

At 8 KiB per page, the dirty-page backlog grows at approximately 31.25 MiB/s until another mechanism constrains demand.

This is a simplified model; SQL Server uses adaptive flushing and checkpoint mechanisms.

### **6.7 Operating-system considerations**

| Area                        | SQL Server VM engineering action               |
| --------------------------- | ---------------------------------------------- |
| Windows power configuration | Verify appropriate performance settings        |
| Linux CPU scheduling        | Inspect CPU affinity and scheduling            |
| NUMA                        | Inspect guest-visible topology                 |
| Antivirus                   | Apply approved SQL-specific exclusions         |
| Memory                      | Avoid sustained OS memory pressure             |
| Storage                     | Inspect disk and VM-level limits               |
| Network                     | Validate accelerated networking support        |
| Monitoring agents           | Measure their resource consumption             |
| Patching                    | Test and schedule changes                      |
| Backup                      | Validate durable backup and restore procedures |

Avoid blanket disabling of security software or operating-system protections in the name of performance.

## **7. Internal implementation and diagnostic source investigation**

### **7.1 SQL Server internals versus observable evidence**

SQL Server's database engine, SQLOS and Azure Managed Instance orchestration are proprietary.

We can investigate their observable behavior using documented interfaces, execution plans, DMVs, Extended Events and controlled experiments. We cannot claim to have inspected their private implementation source code.

For open-source portions of the storage stack, relevant investigation areas include:

| Component                  | Representative source location        |
| -------------------------- | ------------------------------------- |
| Linux block multiqueue     | `block/blk-mq.c`                      |
| Linux writeback            | `mm/page-writeback.c`                 |
| Linux file synchronization | `fs/sync.c`                           |
| Linux storage drivers      | `drivers/block/`                      |
| Microsoft.Data.SqlClient   | Connection and command implementation |
| Python file I/O            | CPython `Modules/_io/`                |

These are source-investigation targets, not source files inspected during this execution.

### **7.2 Physical read path**

Virtual diskOS I/O subsystemBuffer managerSQL operatorVirtual diskOS I/O subsystemBuffer managerSQL operatoralt[Page alreadycached][Cache miss]Request data pageReturn pageSubmit readStorage requestRead completionI/O completionReturn page

Logical reads and physical reads must be measured separately.

A query performing one million logical reads may generate few physical reads when its working set is cached. It can nevertheless consume substantial CPU and memory bandwidth.

### **7.3 Transaction commit path**

Durable storageLog managerSQL ServerApplicationDurable storageLog managerSQL ServerApplicationCOMMITCommit log recordDurable flush requestCompletionRequired log hardenedCommit acknowledgement

For synchronous replication, additional replica-hardening requirements can participate in the commit path.

### **7.4 Group commit**

If an individual durable flush takes 2 ms, a simplified serialized one-transaction-per-flush model permits:

\\[ X=\frac{1000}{2}=500\ transactions/s \\]

If eight transactions share each flush:

\\[ X=\frac{8(1000)}{2}=4000/s \\]

This illustrates why transaction batching and group commit can improve throughput without changing storage latency.

It is not a guarantee that SQL Server will group eight transactions per flush.

## **8. Managed Instance and SQL Server VM observability**

### **8.1 Monitoring layers**

| Layer                    | Managed Instance       | SQL Server VM        |
| ------------------------ | ---------------------- | -------------------- |
| Application tracing      | Available              | Available            |
| Query Store              | Available              | Available            |
| Execution plans          | Available              | Available            |
| Instance DMVs            | Supported subset       | Broad access         |
| Azure Monitor            | Available              | Available            |
| Guest OS counters        | No direct guest access | Available            |
| Filesystem diagnostics   | Service-managed        | Available            |
| Disk-level Azure metrics | Service abstraction    | Managed Disk metrics |
| Hypervisor internals     | Not directly exposed   | Not directly exposed |

### **8.2 File I/O statistics**

```sql
SELECT
    DB_NAME(v.database_id) AS database_name,
    m.type_desc,
    m.physical_name,
    v.num_of_reads,
    v.num_of_writes,
    v.io_stall_read_ms,
    v.io_stall_write_ms,

    1.0 * v.io_stall_read_ms
        / NULLIF(v.num_of_reads, 0)
        AS cumulative_read_ms,

    1.0 * v.io_stall_write_ms
        / NULLIF(v.num_of_writes, 0)
        AS cumulative_write_ms

FROM sys.dm_io_virtual_file_stats(NULL, NULL) AS v

JOIN sys.master_files AS m
    ON m.database_id = v.database_id
   AND m.file_id = v.file_id;
```

The query produces cumulative averages. For incident analysis, capture two snapshots and calculate deltas.

\\[ IOPS= \frac{\Delta reads+\Delta writes} {\Delta time} \\]

\\[ ReadLatency= \frac{\Delta readStall} {\Delta reads} \\]

### **8.3 Memory pressure diagnostics**

```sql
SELECT *
FROM sys.dm_os_process_memory;

SELECT *
FROM sys.dm_exec_query_memory_grants;

SELECT *
FROM sys.dm_os_memory_clerks;
```

Investigate memory-grant waiters, requested versus granted memory, memory clerk growth and process memory pressure.

### **8.4 Instance-level wait statistics**

```sql
SELECT TOP (30)
    wait_type,
    waiting_tasks_count,
    wait_time_ms,
    signal_wait_time_ms
FROM sys.dm_os_wait_stats
ORDER BY wait_time_ms DESC;
```

| Wait                  | Primary investigation            |
| --------------------- | -------------------------------- |
| `PAGEIOLATCH_*`       | Physical data-page reads         |
| `WRITELOG`            | Log flush behavior               |
| `IO_COMPLETION`       | I/O completion                   |
| `RESOURCE_SEMAPHORE`  | Execution memory grants          |
| `SOS_SCHEDULER_YIELD` | CPU-intensive execution          |
| `THREADPOOL`          | Worker exhaustion                |
| `PAGELATCH_*`         | In-memory page synchronization   |
| `LCK_M_*`             | Lock contention                  |
| `HADR_SYNC_COMMIT`    | Synchronous replica coordination |

Wait types are diagnostic signals, not definitive root causes.

### **8.5 Distinguishing latch and I/O pressure**

| Symptom                       | `PAGELATCH_EX`                     | `PAGEIOLATCH_EX`                 |
| ----------------------------- | ---------------------------------- | -------------------------------- |
| Primary resource              | In-memory page synchronization     | Page I/O completion              |
| Typical investigation         | Hot pages or allocation contention | Storage latency and physical I/O |
| Faster disk necessarily helps | No                                 | Potentially                      |

This distinction is especially important for tempdb contention and sequential-key insert hotspots.

### **8.6 Guest operating-system diagnostics**

On a self-managed Windows SQL Server VM, relevant Performance Monitor counters include:

```plaintext
Processor\% Processor Time
System\Processor Queue Length
Memory\Available MBytes
PhysicalDisk\Avg. Disk sec/Read
PhysicalDisk\Avg. Disk sec/Write
PhysicalDisk\Disk Transfers/sec
PhysicalDisk\Disk Bytes/sec
SQLServer:Buffer Manager\Page life expectancy
SQLServer:Memory Manager\Memory Grants Pending
SQLServer:SQL Statistics\Batch Requests/sec
```

Counter object names can differ for named instances.

On Linux:

```bash
iostat -xz 1
vmstat 1
pidstat -dru 1
lsblk
numactl --hardware
```

Execute only tools actually installed and available to the authorized operator.

### **8.7 Correlating multiple layers**

CPU utilizationDisk IOPS utilizationVM storage utilization

0%30%60%90%120%09:0009:0509:1009:1509:2009:25

Illustrative VM-level storage saturation while individual disks remain below their own limits.

In this scenario, adding more disks without changing the VM-level storage ceiling would not resolve the dominant bottleneck.

## **9. BankCloud v0.3 — Actual implementation**

### **9.1 Inherited package inspection**

The actual `bankcloud_v02.zip` from Lesson 76 was available and extracted into a new working directory.

The original package was not reconstructed from earlier lesson descriptions.

| Verification                            | Actual result |
| --------------------------------------- | ------------- |
| Original v0.2 archive                   | Available     |
| Original files                          | 29            |
| Inherited files preserved byte-for-byte | 29/29         |
| BankPerf archive SHA-256                | Verified      |
| BankDDS archive SHA-256                 | Verified      |
| BankDBRE archive SHA-256                | Verified      |
| Pre-implementation baseline             | 28/28 passed  |
| Modifications to inherited files        | None          |

### **9.2 BankCloud v0.3 package**

## **BankCloud v0.3**

Managed Instance and SQL Server VM performance laboratory

Download complete BankCloud v0.3 ZIP

Package files

# **44**

Local storage trials

# **12**

BankCloud tests

# **45/45**

Inherited project tests

# **505/505**

Original file identity, inherited archive hashes and final ZIP integrity verified.

### **9.3 Implementation architecture**

BankCloud v0.2BankCloud v0.3Instance resource modelLocal filesystem laboratorySQL diagnosticsInfrastructure referenceDisk and VM capacityceilingsShared workload schedulerBounded queuesCost accountingSequential and randomwritesBuffered and per-block fsyncExact data validationStructured JSON report

### **9.4 New resource configuration**

The actual `instance_lab.py` implementation introduces the following configuration:

```python
from dataclasses import dataclass

@dataclass(frozen=True)
class Config:
    cores: int = 8
    memory_mib: int = 8192

    disks: int = 1
    disk_iops: int = 3000
    disk_kib_s: int = 128000

    vm_iops: int = 8000
    vm_kib_s: int = 256000

    log_kib_s: int = 16000
    queue: int = 2000

    hourly_microunits: int = 1000000
```

These are deliberately selected experimental parameters, not specifications for a particular Azure VM or Managed Instance SKU.

The implementation validates positive integer configuration values, limits disk count to 64 and limits queue capacity to 10,000 operations per workload.

### **9.5 Operation demand**

```python
@dataclass(frozen=True)
class Demand:
    cpu_ms: int = 4
    memory_mib_ms: int = 8000
    io: int = 8
    kib: int = 64
    log_kib: int = 16
```

Memory demand represents aggregate memory occupancy over time.

The model does not allocate actual SQL Server query memory or reproduce the SQL Server memory-grant scheduler.

### **9.6 Hierarchical resource budgets**

The actual implementation calculates:

```python
def budget(c):
    return (
        c.cores * 1000,

        c.memory_mib * 1000,

        min(
            c.disks * c.disk_iops,
            c.vm_iops
        ),

        min(
            c.disks * c.disk_kib_s,
            c.vm_kib_s
        ),

        c.log_kib_s
    )
```

This explicitly distinguishes disk-level capacity from VM-level capacity.

The resulting resource vector is:

\\[ B= (B\_{CPU},B\_{memory},B\_{IOPS}, B\_{storage},B\_{log}) \\]

### **9.7 Capacity calculation**

```python
def capacity(c, d):
    return dict(
        zip(
            (
                "cpu",
                "memory",
                "io",
                "storage",
                "log"
            ),
            (
                b // v
                for b, v in zip(
                    budget(c),
                    vars(d).values()
                )
            )
        )
    )
```

Each resource budget is divided by per-operation demand.

The minimum result determines the maximum modeled number of completed operations in a one-second interval.

### **9.8 Shared instance scheduling**

The simulator maintains an independent FIFO queue for each workload.

Within each tick, it rotates the starting workload and attempts to allocate one operation at a time.

```python
while True:
    progress = False

    for j in range(n):
        i = (j + t) % n

        ds = list(
            vars(demands[i]).values()
        )

        if q[i] and all(
            b >= v
            for b, v in zip(rem, ds)
        ):
            rem = [
                b - v
                for b, v in zip(rem, ds)
            ]

            counts[i] += 1
            done[i] += 1

            latency[i].append(
                (t - q[i].popleft() + 1)
                * 1000
            )

            progress = True

    if not progress:
        break
```

This is a rotating round-robin aggregate resource scheduler.

It is not SQL Server Resource Governor, SQLOS or Azure Managed Instance's internal scheduling implementation.

### **9.9 Queue admission**

```python
admit = min(
    offered_operations,
    queue_capacity - current_queue_length
)
```

Operations exceeding available queue capacity are counted as rejected.

The accounting invariant is:

\\[ Offered_i= Completed_i+Rejected_i+Pending_i \\]

The actual simulator validates this invariant independently for every workload using an explicit runtime exception.

### **9.10 Cost accounting**

```python
cost = (
    config.hourly_microunits
    / 1_000_000
    * duration_seconds
    / 3600
)
```

Cost per million modeled completions:

\\[ C\_{million}= \frac{C\_{total}}{N\_{completed}} 10^6 \\]

The model returns `None` when no operations complete.

These fictional costs are useful for comparing capacity strategies, not for estimating an Azure invoice.

## **10. Controlled capacity and storage-governance experiments**

### **10.1 Workload definition**

The actual single-workload experiments use 35 one-second intervals.

```python
arrivals = (
    [[200]] * 5
    + [[1200]] * 20
    + [[200]] * 10
)
```

03507001K1.4K045242534

| Period   | Duration   | Demand  | Offered operations |
| -------- | ---------- | ------- | ------------------ |
| Normal   | 5 seconds  | 200/s   | 1,000              |
| Burst    | 20 seconds | 1,200/s | 24,000             |
| Recovery | 10 seconds | 200/s   | 2,000              |
| Total    | 35 seconds | —       | 27,000             |

### **10.2 Experiment A — Single disk versus striped disks**

| Configuration | Disk aggregate IOPS | VM IOPS ceiling | Effective IOPS |
| ------------- | ------------------- | --------------- | -------------- |
| One disk      | 3,000               | 8,000           | 3,000          |
| Two disks     | 6,000               | 8,000           | 6,000          |
| Four disks    | 12,000              | 8,000           | 8,000          |

Disk aggregate IOPS

Effective IOPS bound

03.5K7K10.5K14K1 disk2 disks4 disks

Actual deterministic simulation results:

| Metric                 | One disk | Two disks | Four disks |
| ---------------------- | -------- | --------- | ---------- |
| Capacity/s             | 375      | 750       | 1,000      |
| Completed              | 12,125   | 19,250    | 24,000     |
| Rejected               | 14,875   | 7,750     | 3,000      |
| Pending                | 0        | 0         | 0          |
| Mean goodput/s         | 346.43   | 550.00    | 685.71     |
| Bucket-end p99         | 6,000 ms | 3,000 ms  | 2,000 ms   |
| Fictional cost/million | 0.8018   | 0.6061    | 0.6481     |

Completed

Rejected

06.5K13K19.5K26K1 disk2 disks4 disks

### **10.3 Scaling efficiency**

Moving from one disk to four disks:

\\[ Speedup=\frac{24000}{12125}\approx1.9794 \\]

\\[ Efficiency=\frac{1.9794}{4}\approx49.48\\% \\]

This is completion-count scaling efficiency for the specified burst workload. It is not physical disk efficiency.

The theoretical IOPS capacity speedup is:

\\[ \frac{8000}{3000}=2.667 \\]

The two measures differ because workload arrivals, queue admission, recovery time and other resource limits affect total completions.

### **10.4 Cost-performance frontier**

9K13.5K18K22.5K27K0.60.70.70.80.8

The two-disk configuration has the lowest modeled cost per completion among these three cases.

The four-disk configuration has the highest goodput and lowest modeled p99.

This illustrates a fundamental architecture trade-off: minimum cost per operation is not necessarily the configuration that best satisfies the latency or rejection-rate SLO.

### **10.5 Experiment B — Independent bottlenecks**

The four-disk configuration is used as the starting point for additional bottleneck experiments.

| Scenario        | Changed parameter               | Capacity/s |
| --------------- | ------------------------------- | ---------- |
| Baseline        | Default four-disk configuration | 1,000      |
| CPU-bound       | 20 CPU-ms/operation             | 400        |
| Log-bound       | 3,200 KiB/s log budget          | 200        |
| Memory-bound    | 1,024 MiB memory budget         | 128        |
| Bandwidth-bound | 16,000 KiB/s VM throughput      | 250        |

Actual results:

| Scenario  | Completed | Rejected | Pending | Bucket p99 |
| --------- | --------- | -------- | ------- | ---------- |
| Baseline  | 24,000    | 3,000    | 0       | 2 s        |
| CPU       | 12,600    | 14,400   | 0       | 5 s        |
| Log       | 7,000     | 18,200   | 1,800   | 10 s       |
| Memory    | 4,480     | 20,648   | 1,872   | 16 s       |
| Bandwidth | 8,500     | 17,250   | 1,250   | 8 s        |

06.5K13K19.5K26KBaselineCPULogMemoryBandwidth

### **10.6 Interactive experiment explorer**

Recorded experimentFour striped disks

Completed

24,000

Rejected

3,000

Pending

0

Goodput

# **685.71/s**

Capacity bound

# **1000/s**

Completion rate

# **88.89%**

Bucket-end p99

# **2s**

Recorded deterministic model results. Latency includes completed operations only.

### **10.7 Important interpretation of pending operations**

The log-bound experiment ends with 1,800 pending operations.

These operations are neither successful nor rejected.

Excluding them from completion latency statistics introduces right-censoring: their eventual latency is unknown because the observation window ended before completion.

A production performance report must expose pending operations rather than silently discard them.

## **11. Shared Managed Instance versus dedicated database workloads**

### **11.1 Experimental design**

Two banking workloads execute simultaneously.

| Resource demand  | Payment workload | Reporting workload |
| ---------------- | ---------------- | ------------------ |
| CPU              | 4 ms             | 4 ms               |
| Memory occupancy | 8,000 MiB-ms     | 8,000 MiB-ms       |
| I/O operations   | 8                | 16                 |
| Storage transfer | 64 KiB           | 64 KiB             |
| Log generation   | 16 KiB           | 16 KiB             |
| Offered rate     | 800/s            | 800/s              |

Each workload offers 16,000 operations over 20 seconds.

The reporting workload is intentionally assigned twice the I/O demand to expose resource interference. Its log demand is also held equal to the payment workload for experimental simplicity; real read-only reporting would have a different demand vector.

### **11.2 Shared instance model**

Payments

Reporting

**Shared instance**

8 cores · 8 GiB modeled memory8,000 IOPS · 16,000 KiB/s log budget

### **11.3 Dedicated model**

**Payments**

Dedicated instance

4 cores · 4 GiB4,000 IOPS8,000 KiB/s log

**Reporting**

Dedicated instance

4 cores · 4 GiB4,000 IOPS8,000 KiB/s log

The dedicated configurations divide the same aggregate modeled CPU, memory, VM IOPS, bandwidth and log budgets between the two workloads.

### **11.4 Actual results**

| Deployment | Workload  | Completed | Rejected | Pending | Bucket p99 |
| ---------- | --------- | --------- | -------- | ------- | ---------- |
| Shared     | Payments  | 6,680     | 7,654    | 1,666   | 6 s        |
| Shared     | Reporting | 6,660     | 7,673    | 1,667   | 6 s        |
| Dedicated  | Payments  | 10,000    | 4,500    | 1,500   | 4 s        |
| Dedicated  | Reporting | 5,000     | 9,250    | 1,750   | 8 s        |

Shared instance

Dedicated instance

03K6K9K12KPaymentsReporting

### **11.5 Payment isolation improvement**

\\[ Improvement= \frac{10000-6680}{6680} =49.70\\% \\]

Total completions:

\\[ N\_{\text{shared}}=6680+6660=13340 \\]

\\[ N\_{\text{dedicated}}=10000+5000=15000 \\]

The dedicated allocation increases total modeled completions by approximately 12.44%.

### **11.6 Why sharing performs worse in this experiment**

The round-robin scheduler attempts to give both workloads approximately equal operation counts.

However, reporting operations consume twice as much I/O.

For one operation of each type:

\\[ IO\_{pair}=8+16=24 \\]

With an 8,000 IOPS budget:

\\[ Pairs/s\approx\frac{8000}{24}=333.33 \\]

This produces approximately 667 combined operations/s.

Under dedicated allocation:

\\[ X\_{\text{payments}}=\frac{4000}{8}=500/s \\]

\\[ X\_{\text{reporting}}=\frac{4000}{16}=250/s \\]

Total:

\\[ X\_{\text{dedicated}}=750/s \\]

Equal operation-count fairness is not the same as equal resource fairness.

A production resource scheduler may use priorities, reservations, resource weights or other policies. This experiment does not establish that dedicated Azure databases are universally faster than Managed Instance.

### **11.7 Banking architecture implication**

Payment authorization and regulatory reporting often have different objectives.

| Dimension             | Payment processing            | Reporting                    |
| --------------------- | ----------------------------- | ---------------------------- |
| Latency sensitivity   | High                          | Usually lower                |
| Correctness           | Immediate authoritative state | Validated consistent dataset |
| Throughput pattern    | Continuous and bursty         | Scheduled or batch-oriented  |
| Resource consumption  | Short transactions            | Large scans and aggregations |
| Isolation requirement | Strong                        | Workload-dependent           |

Isolation should be designed around business-critical service objectives, not merely equal allocation of database resources.

## **12. Actual local storage performance experiments**

### **12.1 Experimental environment**

Unlike the cloud capacity simulations, this laboratory executed actual filesystem operations.

| Environment property        | Actual observation       |
| --------------------------- | ------------------------ |
| Operating system            | Linux 6.18.64            |
| Architecture                | x86-64                   |
| Python                      | 3.13                     |
| Filesystem interface        | Python buffered file I/O |
| Block size                  | 4 KiB                    |
| Blocks per trial            | 512                      |
| File size                   | 2 MiB                    |
| Repetitions                 | Three per configuration  |
| Total trials                | 12                       |
| Random seed                 | 77                       |
| Maximum permitted file size | 8 MiB                    |
| Cloud storage accessed      | None                     |

### **12.2 Actual storage experiment architecture**

Deterministic blockgeneratorSequential or random orderTemporary fileBuffered write and flushPer-block durability request?os.fsyncNext blockFinal fsyncRead every blockExact byte validationLatency and throughputreportYesNo

The experiment never writes directly to a raw block device and does not modify host storage configuration.

### **12.3 Actual Python implementation**

The essential write loop is:

```python
with tempfile.TemporaryFile() as f:
    f.truncate(blocks * size)

    lat = []
    start = time.perf_counter()

    for i in order:
        t = time.perf_counter()

        f.seek(i * size)
        f.write(data(i))
        f.flush()

        if sync:
            os.fsync(f.fileno())

        lat.append(
            (time.perf_counter() - t)
            * 1000
        )

    write_s = time.perf_counter() - start

    t = time.perf_counter()

    f.flush()
    os.fsync(f.fileno())

    final_sync_s = (
        time.perf_counter() - t
    )
```

The data generator creates a deterministic 4 KiB payload containing repeated encodings of the block identity.

```python
def data(i):
    return (
        i.to_bytes(8, "little")
        * (4096 // 8)
    )
```

The read phase checks every returned byte against the expected payload.

```python
for i in order:
    f.seek(i * size)
    actual = f.read(size)

    if actual != data(i):
        raise RuntimeError(
            "data mismatch"
        )
```

This verifies the logical data returned by the filesystem. It does not establish crash durability or physical-media persistence.

### **12.4 Buffered writes versus durability requests**

**Buffered write**

Application

OS page cache

Deferred writeback

Completion need not mean durable storage.

**Write with fsync**

Application

OS page cache

Durability request

Wait for the filesystem's synchronization contract.

Python `flush()` and operating-system `fsync()` have different meanings.

`flush()` transfers Python-buffered data toward the operating system. `fsync()` requests synchronization through the filesystem and storage stack.

The latter is a stronger durability operation, but the experiment does not independently verify the underlying device's power-loss guarantees.

### **12.5 Actual write performance results**

The following values are medians across three trials per configuration.

| Access pattern | Synchronization  | Write operations/s | Write p99   |
| -------------- | ---------------- | ------------------ | ----------- |
| Sequential     | Final fsync only | 282,493.05         | 0.01631 ms  |
| Random         | Final fsync only | 168,272.26         | 0.08706 ms  |
| Sequential     | Every block      | 1,046.60           | 4.33787 ms  |
| Random         | Every block      | 447.63             | 14.24715 ms |

075K150K225K300KSequential bufferedRandom bufferedSequential fsyncRandom fsync

The buffered-write timing excludes the separately measured final `fsync()` duration. Consequently, buffered write operations/s must not be interpreted as durable transaction throughput.

### **12.6 Per-block synchronization comparison**

03006009001.2KSequentialRandom

For the synchronized configurations:

\\[ \frac{1046.60}{447.63}\approx2.34 \\]

Sequential synchronized writes achieved approximately 2.34 times the median write operation rate of random synchronized writes in this particular experiment.

The experiment does not establish which physical storage mechanism caused the difference.

### **12.7 Tail latency comparison**

0 ms4 ms8 ms12 ms16 msSequential bufferedRandom bufferedSequential fsyncRandom fsync

For random versus sequential synchronized writes:

\\[ \frac{14.24715}{4.33787}\approx3.28 \\]

Random synchronized writes had approximately 3.28 times the median trial p99 latency.

The reported value is the median of three trial-level p99 measurements, not the p99 of all combined samples.

### **12.8 Derived write throughput**

With 4 KiB blocks:

\\[ Throughput\_{MiB/s}= \frac{Operations/s}{256} \\]

| Configuration       | Derived throughput |
| ------------------- | ------------------ |
| Sequential buffered | 1,103.49 MiB/s     |
| Random buffered     | 657.31 MiB/s       |
| Sequential fsync    | 4.09 MiB/s         |
| Random fsync        | 1.75 MiB/s         |

The very high buffered throughput reflects the measured application/filesystem path, potentially dominated by page-cache behavior. It is not evidence that the underlying disk sustains that throughput.

### **12.9 Actual read results**

| Prior write configuration | Read operations/s | Read p99   |
| ------------------------- | ----------------- | ---------- |
| Sequential buffered       | 440,948.63        | 0.00230 ms |
| Random buffered           | 206,796.75        | 0.02532 ms |
| Sequential fsync          | 368,231.15        | 0.00525 ms |
| Random fsync              | 397,645.50        | 0.00299 ms |

Reads were performed immediately after writing and synchronizing the file.

No cache eviction or direct-I/O procedure was used. The results are therefore warm-read filesystem measurements, not cold physical-disk read measurements.

### **12.10 Final synchronization duration**

| Configuration       | Median final fsync |
| ------------------- | ------------------ |
| Sequential buffered | 2.17 ms            |
| Random buffered     | 2.57 ms            |
| Sequential fsync    | 0.09 ms            |
| Random fsync        | 0.19 ms            |

The final synchronization generally had less remaining work in the per-block synchronization cases.

### **12.11 Data validation evidence**

Actual file trials

# **12**

Validated blocks

# **6,144/6,144**

Bytes written

# **24 MiB**

Bytes read and validated

# **24 MiB**

Excludes additional small file operations performed by regression tests.

### **12.12 Experimental limitations**

The laboratory uses a single writer and a small temporary file. It does not measure:

- Direct I/O.
- Physical-device queue depth.
- Azure Managed Disk performance.
- SQL Server transaction-log behavior.
- Multi-disk striping performance.
- Cold-cache storage reads.
- Power-loss recovery.
- Sustained storage behavior over long durations.

The configurations were executed in a fixed order, with three repetitions each. Randomized trial ordering and a larger workload would be appropriate for a more rigorous follow-up benchmark.

## **13. C#/.NET connectivity, financial correctness and infrastructure engineering**

### **13.1 Bounded application-side database concurrency**

Managed Instance and SQL Server VM may offer more instance-level resources than an individual Azure SQL Database, but application concurrency still needs explicit control.

A production architecture should combine bounded admission, connection pooling, request deadlines, retry ownership and transaction-outcome resolution.

The following standalone C# example illustrates immediate admission rejection rather than an unbounded semaphore waiting queue.

```csharp
using System;
using System.Data;
using System.Threading;
using System.Threading.Tasks;
using Microsoft.Data.SqlClient;

public sealed class AccountReader
{
    private readonly SemaphoreSlim _gate = new(16);
    private readonly string _connectionString;

    public AccountReader(string connectionString)
    {
        _connectionString = connectionString;
    }

    public async Task<long?> ReadBalanceAsync(
        long accountId,
        CancellationToken cancellationToken)
    {
        using var deadline =
            CancellationTokenSource
                .CreateLinkedTokenSource(
                    cancellationToken);

        deadline.CancelAfter(
            TimeSpan.FromSeconds(5));

        if (!await _gate.WaitAsync(
                0,
                deadline.Token))
        {
            throw new InvalidOperationException(
                "Database admission limit reached");
        }

        try
        {
            await using var connection =
                new SqlConnection(
                    _connectionString);

            await connection.OpenAsync(
                deadline.Token);

            using var command =
                connection.CreateCommand();

            command.CommandText =
                """
                SELECT BalanceMinor
                FROM dbo.Account
                WHERE AccountId = @accountId
                """;

            command.Parameters.Add(
                "@accountId",
                SqlDbType.BigInt
            ).Value = accountId;

            command.CommandTimeout = 3;

            object? result =
                await command.ExecuteScalarAsync(
                    deadline.Token);

            return result is null ||
                   result is DBNull
                ? null
                : Convert.ToInt64(result);
        }
        finally
        {
            _gate.Release();
        }
    }
}
```

This example is uncompiled lesson reference code. The package retains the actual inherited C# connectivity files from Lessons 75 and 76.

The cancellation budget is cooperative; it is not proof of a strict wall-clock deadline.

### **13.2 Instance connection amplification**

Suppose 40 payment service replicas each allow:

- 50 pooled connections.
- 16 active database operations.

Potential pooled connections:

\\[ P=40(50)=2000 \\]

Potential active operations:

\\[ N=40(16)=640 \\]

If each active operation averages two worker-equivalents:

\\[ W=640(2)=1280 \\]

This can create significant instance-level pressure even before reporting, settlement and administrative workloads are considered.

### **13.3 Durable financial operation identity**

For a payment request, the operation identity must remain stable across network failures and retries.

SubmittedCommittedRejectedUnknownResolvingReconciled

An application timeout is not equivalent to a database rollback.

### **13.4 Outcome resolution example**

```sql
SELECT
    OperationId,
    SourceAccountId,
    DestinationAccountId,
    AmountMinor,
    CommittedAt
FROM dbo.PaymentOperation
WHERE OperationId = @OperationId;
```

The authoritative resolution path must validate the original request payload as well as the operation identity.

A missing record during an uncertain transaction does not necessarily establish that the original request can never commit. The complete protocol requires suitable concurrency control, idempotent resubmission semantics and authoritative transaction state.

The new BankCloud model does not implement this complete financial transaction protocol.

### **13.5 Infrastructure reference**

The actual package includes `infra/vm-disk-reference.bicep`.

```bicep
param location string = resourceGroup().location
param diskName string
param sizeGiB int = 128

resource dataDisk 'Microsoft.Compute/disks@2023-10-02' = {
  name: diskName
  location: location

  sku: {
    name: 'Premium_LRS'
  }

  properties: {
    creationData: {
      createOption: 'Empty'
    }

    diskSizeGB: sizeGiB
  }
}
```

This is a limited managed-disk resource reference. It does not create or attach a SQL Server VM, configure disk striping or provision Managed Instance.

It was not compiled or deployed.

### **13.6 Target Managed Instance infrastructure**

Approved Azure subscriptionResource groupVirtual networkApplication subnetDelegated MI subnetManaged InstanceBanking applicationDatabase backupsAzure MonitorDR configurationManaged identity and RBACAuthorization

### **13.7 Target SQL Server VM infrastructure**

Banking applicationPrivate networkSQL Server VMOS diskData disk volumeLog disk volumetempdb storageMonitoringDurable backup storageHA replica where required

The SQL IaaS Agent extension can support SQL Server VM management and integration capabilities. It does not transfer all database availability, performance and security responsibilities to Azure.

### **13.8 Deployment approval boundaries**

Before provisioning production infrastructure, validate the VM family, disk compatibility, region, subnet design, licensing, encryption, identity, backup policies, availability configuration and expected cost.

No Azure resources were provisioned during this lesson.

## **14. Practical laboratories and complete regression evidence**

### **14.1 Reproduce BankCloud v0.3**

Download the BankCloud v0.3 source package.

```bash
unzip bankcloud_v03.zip -d bankcloud_v03

cd bankcloud_v03

python -m unittest -v

python instance_lab.py > local-report.json
```

The new Python laboratory uses only standard-library dependencies.

### **14.2 Lab A — Calculate disk striping limits**

```python
from instance_lab import Config, Demand, capacity

for disks in (1, 2, 4, 8):
    config = Config(disks=disks)

    caps = capacity(config, Demand())

    print(
        disks,
        caps,
        min(caps.values())
    )
```

Expected mathematical results:

| Disks | Effective IOPS | Operation capacity |
| ----- | -------------- | ------------------ |
| 1     | 3,000          | 375/s              |
| 2     | 6,000          | 750/s              |
| 4     | 8,000          | 1,000/s            |
| 8     | 8,000          | 1,000/s            |

The one-, two- and four-disk calculations were exercised by the actual regression suite. The eight-disk row is a derived extension.

### **14.3 Lab B — Investigate VM-level ceilings**

```python
from instance_lab import Config, Demand, capacity

for vm_iops in (4000, 8000, 12000, 16000):
    config = Config(
        disks=4,
        vm_iops=vm_iops
    )

    print(
        vm_iops,
        capacity(config, Demand())
    )
```

This proposed sensitivity experiment demonstrates that removing the VM IOPS bottleneck can expose the transaction-log or memory bottleneck.

The complete sweep was not executed in the recorded experiment.

### **14.4 Lab C — Compare synchronization strategies**

```python
from instance_lab import file_trial

for pattern in ("sequential", "random"):
    for sync in (False, True):
        result = file_trial(
            pattern=pattern,
            sync=sync,
            blocks=512
        )

        print(
            pattern,
            sync,
            result["write_ops_s"],
            result["write_p99_ms"],
            result["final_sync_s"],
            result["validated"]
        )
```

This reproduces the four configurations used in the actual storage experiment.

### **14.5 Lab D — Inspect measured latency distributions**

```python
import json
import statistics

with open("instance-report.json") as f:
    report = json.load(f)

for trial in report["files"]:
    latencies = trial["write_latencies_ms"]

    print(
        trial["pattern"],
        trial["sync_each"],
        statistics.mean(latencies),
        statistics.median(latencies),
        max(latencies)
    )
```

The structured report preserves all individual write and read latency observations from the 12 trials.

This permits independent percentile calculations rather than relying only on aggregated measurements.

### **14.6 Lab E — Shared instance contention**

```python
from dataclasses import replace
from instance_lab import Config, Demand, simulate

payment = Demand()

reporting = replace(
    payment,
    io=16
)

result = simulate(
    Config(disks=4),
    [payment, reporting],
    [[800, 800]] * 20
)

print(result["completed"])
print(result["rejected"])
print(result["pending"])
```

Actual recorded output:

```plaintext
[6680, 6660]
[7654, 7673]
[1666, 1667]
```

Independent accounting:

\\[ 6680+7654+1666=16000 \\]

\\[ 6660+7673+1667=16000 \\]

### **14.7 Lab F — Authorized SQL diagnostics**

The package contains an instance-level read-only SQL reference:

Download instance-diagnostics.sql

It includes:

| Diagnostic area        | SQL interface                     |
| ---------------------- | --------------------------------- |
| Engine version         | `@@VERSION`                       |
| Instance configuration | `sys.configurations`              |
| Schedulers             | `sys.dm_os_schedulers`            |
| NUMA nodes             | `sys.dm_os_nodes`                 |
| Process memory         | `sys.dm_os_process_memory`        |
| Wait statistics        | `sys.dm_os_wait_stats`            |
| File I/O               | `sys.dm_io_virtual_file_stats`    |
| Memory grants          | `sys.dm_exec_query_memory_grants` |
| Blocking               | `sys.dm_exec_requests`            |
| Transaction log        | Log-space and log-statistics DMVs |
| tempdb                 | File-space usage                  |
| Query Store            | Runtime statistics                |

Execute against an authorized test environment. Exact diagnostic availability and permissions must be validated for the target SQL Server version and deployment model.

### **14.8 Actual capability detection**

| Tool         | Detected result                                    |
| ------------ | -------------------------------------------------- |
| Python       | Available                                          |
| Azure CLI    | Not found                                          |
| Bicep CLI    | Not found                                          |
| Terraform    | Not found                                          |
| .NET SDK     | Not found                                          |
| `sqlcmd`     | Not found                                          |
| `psql`       | Not found                                          |
| MySQL client | Not found                                          |
| Docker       | Not found                                          |
| Podman       | Not found                                          |
| `lsblk`      | Available                                          |
| `iostat`     | Not found                                          |
| Linux `perf` | Not found                                          |
| `fio`        | Name found, but not the expected storage benchmark |

An additional version probe established that the detected `fio` executable is the Fiona-related command-line interface, rather than the Flexible I/O Tester expected for storage benchmarking.

Therefore, no actual `fio` storage benchmark was claimed or executed.

### **14.9 Actual block-device visibility**

The read-only `lsblk` command returned:

```plaintext
NAME  TYPE  SIZE
vda   disk   32G
pmem0 disk 25.5G
```

This establishes visible block-device names and sizes only.

It does not establish which device backs the temporary filesystem, its physical storage characteristics or whether it corresponds to Azure Managed Disks.

### **14.10 New regression coverage**

Seventeen new tests were implemented.

| Test                | Validation                                |
| ------------------- | ----------------------------------------- |
| `test_bounds`       | Invalid configuration and resource bounds |
| `test_demand`       | Invalid operation demand                  |
| `test_disk`         | Single-disk capacity                      |
| `test_stripe`       | Two-disk aggregate capacity               |
| `test_vm`           | VM-level IOPS ceiling                     |
| `test_bandwidth`    | VM throughput ceiling                     |
| `test_memory`       | Memory occupancy limit                    |
| `test_log`          | Transaction-log limit                     |
| `test_conservation` | Operation accounting                      |
| `test_shared`       | Symmetric workload allocation             |
| `test_determinism`  | Repeatable simulation                     |
| `test_latency`      | Bucket-end latency accounting             |
| `test_cost`         | Fictional cost arithmetic                 |
| `test_empty`        | Missing cost per completion               |
| `test_arrivals`     | Invalid workload rejection                |
| `test_file`         | Sequential and random file validation     |
| `test_file_bounds`  | Maximum workload size                     |

### **14.11 Actual pre-implementation baseline**

```plaintext
----------------------------------------------------------------------
Ran 28 tests in 0.118s

OK
```

### **14.12 Actual final BankCloud regression**

```plaintext
----------------------------------------------------------------------
Ran 45 tests in 0.115s

OK
```

The small difference in execution duration is not evidence of an optimization. These are regression execution times, not controlled performance measurements.

### **14.13 Inherited project regression investigation**

The first inherited regression attempt ran the BankPerf, BankDDS and BankDBRE suites concurrently in isolated project directories.

BankDDS and BankDBRE completed successfully. The enclosing tool execution timed out before BankPerf completed.

The interrupted BankPerf output was preserved.

BankPerf was subsequently rerun separately with an explicit process timeout. The second execution completed successfully:

```plaintext
----------------------------------------------------------------------
Ran 176 tests in 27.918s

OK
```

Process exit code:

```plaintext
0
```

### **14.14 Complete final regression results**

Successful final test executions

# **550/550**

Completed final suites

# **4/4**

**BankCloud v0.3**

0.115s

45/45

**BankPerf v1.0**

27.918s

176/176

**BankDDS v1.0**

9.290s

207/207

**BankDBRE v1.0**

2.118s

122/122

The separate 28-test pre-implementation baseline and interrupted BankPerf attempt are excluded from the final total.

### **14.15 SQLite resource ownership investigation**

Resource warnings remain an inherited concern.

The first regression attempt produced:

| Project                       | Recorded unclosed database warnings |
| ----------------------------- | ----------------------------------- |
| BankPerf, interrupted attempt | 4                                   |
| BankDBRE                      | 3                                   |
| BankDDS                       | 0                                   |

The BankPerf warnings appeared during execution of inherited HTTP laboratory tests, including a warning emitted while Python's weak-reference machinery was executing.

That emission location is not necessarily the allocation location of the SQLite connection.

The available evidence does not establish the complete ownership path of every unclosed connection. A dedicated allocation-tracing investigation remains necessary.

Representative investigation command:

```bash
python -X tracemalloc=10 \
    -W always::ResourceWarning \
    -m unittest -v
```

This allocation-tracing command is a proposed follow-up, not an executed experiment in Lesson 77.

No inherited database fixture source was changed.

### **14.16 Actual execution evidence**

| Evidence                           | Download                 |
| ---------------------------------- | ------------------------ |
| Complete source package            | bankcloud_v03.zip        |
| Capacity and filesystem laboratory | instance_lab.py          |
| Structured measurements            | instance-report.json     |
| New regression tests               | test_instance_lab.py     |
| Pre-implementation baseline        | baseline-v03.txt         |
| Final BankCloud regression         | regression-v03.txt       |
| Interrupted BankPerf attempt       | bankperf-rerun-v03.txt   |
| Successful BankPerf rerun          | bankperf-retry-v03.txt   |
| BankDDS regression                 | bankdds-rerun-v03.txt    |
| BankDBRE regression                | bankdbre-rerun-v03.txt   |
| SQL diagnostics                    | instance-diagnostics.sql |
| Disk infrastructure reference      | vm-disk-reference.bicep  |
| Reproduction instructions          | README-v03.md            |

## **15. Enterprise banking architecture decisions and production readiness**

### **15.1 Scenario A — Legacy core banking migration**

Consider an existing core banking system with multiple SQL Server databases, SQL Server Agent jobs, cross-database transactions, stored procedures and tightly coupled legacy applications.

A migration assessment should examine:

| Requirement                    | Managed Instance                       | SQL Server VM                          |
| ------------------------------ | -------------------------------------- | -------------------------------------- |
| SQL Server Agent jobs          | Supported, subject to compatibility    | Broad support                          |
| Cross-database transactions    | Supported within applicable boundaries | Broad support                          |
| Operating-system scripts       | Restricted                             | Supported with appropriate controls    |
| Third-party server agents      | Restricted                             | Customer-controlled                    |
| Custom filesystem dependencies | Restricted                             | Customer-controlled                    |
| Managed backups                | Built in                               | Must configure suitable solution       |
| Storage layout control         | Limited                                | Extensive                              |
| Migration redesign effort      | Feature-dependent                      | Often lower for OS-dependent workloads |

Managed Instance is a strong candidate when the application requires instance-level SQL compatibility but not direct operating-system control.

SQL Server VM is appropriate when essential features or dependencies require control unavailable in Managed Instance.

### **15.2 Scenario B — End-of-day settlement interference**

Payment APIPayment databaseSettlement jobsSettlement databaseReporting jobsReporting databaseShared SQL instanceresourcesCPUMemoryStorage I/OLog processing

A common failure pattern is that settlement processing and reporting consume enough shared resources to degrade online payment processing.

Potential mitigations include workload scheduling, query optimization, concurrency limits, supported resource governance, read-workload separation and dedicated infrastructure.

The appropriate choice depends on the observed limiting resource.

### **15.3 Scenario C — High-volume transaction-log saturation**

Suppose a payment system must process 2,500 transactions/s, generating 32 KiB of log per transaction.

\\[ L=2500(32)=80000\ KiB/s \\]

\\[ L=78.125\ MiB/s \\]

If the effective log-processing capacity is hypothetically 50 MiB/s:

\\[ X\_{\max}= \frac{50(1024)}{32} =1600/s \\]

The system cannot sustain the target throughput under those assumptions.

Possible engineering actions are reducing unnecessary write amplification, improving transaction structure, reviewing index maintenance and selecting a configuration with adequate log capacity.

Durability and audit requirements must remain intact.

### **15.4 Scenario D — VM storage ceiling**

Suppose eight disks each provide a hypothetical 5,000 IOPS.

\\[ I\_{\text{disk aggregate}}=8(5000)=40000 \\]

If the VM supports only 20,000 uncached IOPS:

\\[ I\_{\text{effective}}\leq20000 \\]

Aggregate disk capacity

40,000 IOPS

VM capacity

20,000 IOPS

Effective capacity bound

20,000 IOPS

Half of the aggregate disk IOPS potential cannot be exploited under this simplified VM-level ceiling.

This is why disk and VM sizing must be performed together.

### **15.5 Scenario E — High availability and financial recovery**

Payment database failureDetect and restrict affectedprocessingExecute approved failoverReconnect applicationResolve unknown paymentoutcomesReconcile authoritativeledgerCorrectness validated?Restore normal processingRestrict affected operationsand investigateYesNo

Database failover success is not the final recovery condition.

A banking system must additionally establish that committed payments remain identifiable, duplicated requests do not create additional financial effects, and the ledger reconciles.

### **15.6 Total cost of ownership**

\\[ TCO= C\_{\text{compute}}+ C\_{\text{storage}}+ C\_{\text{license}}+ C\_{\text{backup}}+ C\_{\text{network}}+ C\_{\text{HA/DR}}+ C\_{\text{operations}} \\]

Managed Instance and SQL Server VM have different cost structures.

| Cost component | Managed Instance              | SQL Server VM                         |
| -------------- | ----------------------------- | ------------------------------------- |
| Compute        | Service-tier capacity         | VM size and runtime                   |
| Storage        | Service storage configuration | Managed disks and performance         |
| Licensing      | Service licensing model       | SQL Server licensing model            |
| HA             | Service architecture          | Additional configured resources       |
| Backup         | Managed service policies      | Selected backup infrastructure        |
| Operations     | Reduced infrastructure work   | Greater administrative responsibility |

Azure Hybrid Benefit and reserved capacity may affect eligible deployments. Eligibility, pricing and contractual conditions must be verified rather than assumed.

### **15.7 Interactive TCO calculator**

Illustrative monthly costs in arbitrary currency units

Managed Instance total2,200

VM compute1,200

Managed disks350

SQL licensing400

HA and DR resources600

Backup and other costs150

Additional VM administration hours/month20

Administration cost/hour80

Managed Instance

# **2,200**

SQL Server VM

# **4,300**

Managed Instance

2,200

SQL Server VM

4,300

Difference: 2,100 per month. This is a hypothetical cost model, not current Azure pricing. Configurations must be compared at equivalent availability and performance objectives.

### **15.8 Production performance incident runbook**

| Step | Engineering action                                   |
| ---- | ---------------------------------------------------- |
| 1    | Validate financial correctness and affected services |
| 2    | Measure offered load, goodput, failures and latency  |
| 3    | Identify recent deployment or configuration changes  |
| 4    | Inspect instance CPU and scheduler pressure          |
| 5    | Inspect memory grants and OS memory pressure         |
| 6    | Calculate interval file-I/O statistics               |
| 7    | Compare disk-level and VM-level storage utilization  |
| 8    | Investigate log generation and flush latency         |
| 9    | Investigate blocking and worker exhaustion           |
| 10   | Correlate settlement and reporting schedules         |
| 11   | Select the narrowest effective mitigation            |
| 12   | Validate performance and financial invariants        |
| 13   | Preserve incident evidence and document remediation  |

### **15.9 Engineering decision matrix**

| Bottleneck                   | Managed Instance approach          | SQL Server VM approach                      |
| ---------------------------- | ---------------------------------- | ------------------------------------------- |
| CPU saturation               | Query tuning and service capacity  | Query tuning and VM sizing                  |
| Memory grants                | Query optimization and capacity    | Query optimization and memory configuration |
| Data IOPS                    | Service storage configuration      | Disk and VM capacity engineering            |
| Log saturation               | Workload and tier evaluation       | Log layout and storage engineering          |
| tempdb pressure              | Query and supported configuration  | Query, file layout and storage              |
| NUMA imbalance               | Limited underlying control         | Guest and SQL diagnostics                   |
| Shared workload interference | Scheduling and supported isolation | Scheduling, Resource Governor or separation |
| OS dependency                | Evaluate compatibility             | Customer-controlled                         |
| HA requirements              | Managed service options            | AG, FCI or other approved design            |
| Backup and restore           | Service-managed policies           | Customer-configured recovery architecture   |

### **15.10 Architecture decision records**

| ADR           | Decision                                                  |
| ------------- | --------------------------------------------------------- |
| ADR-CLOUD-041 | Extend the actual BankCloud v0.2 package                  |
| ADR-CLOUD-042 | Preserve all 29 inherited files                           |
| ADR-CLOUD-043 | Verify inherited project archive hashes                   |
| ADR-CLOUD-044 | Model disk-level and VM-level limits independently        |
| ADR-CLOUD-045 | Use aggregate memory occupancy accounting                 |
| ADR-CLOUD-046 | Maintain independent workload queues                      |
| ADR-CLOUD-047 | Use rotating round-robin allocation                       |
| ADR-CLOUD-048 | Expose rejected and pending operations separately         |
| ADR-CLOUD-049 | Use explicit conservation validation                      |
| ADR-CLOUD-050 | Use bounded temporary-file experiments                    |
| ADR-CLOUD-051 | Compare sequential and random access                      |
| ADR-CLOUD-052 | Separate buffered-write timing from final synchronization |
| ADR-CLOUD-053 | Validate every returned block                             |
| ADR-CLOUD-054 | Preserve raw latency observations                         |
| ADR-CLOUD-055 | Avoid raw-device and destructive experiments              |
| ADR-CLOUD-056 | Keep infrastructure examples unprovisioned                |
| ADR-CLOUD-057 | Verify executable identity before benchmarking            |
| ADR-CLOUD-058 | Preserve interrupted regression evidence                  |
| ADR-CLOUD-059 | Rerun BankPerf separately after timeout                   |
| ADR-CLOUD-060 | Preserve unresolved SQLite ownership warnings             |

### **15.11 Risk register**

| Risk                                | Severity    | Mitigation                                     |
| ----------------------------------- | ----------- | ---------------------------------------------- |
| Duplicate financial effects         | Critical    | Durable idempotency contract                   |
| Unknown commit outcome              | Critical    | Authoritative resolution                       |
| Loss of financial data              | Critical    | Durable storage and tested recovery            |
| Incorrect caching policy            | Critical    | Validate durability semantics                  |
| Unauthorized cloud provisioning     | High        | Approved deployment workflow                   |
| VM storage ceiling                  | High        | Joint disk and VM sizing                       |
| Shared workload interference        | High        | Resource isolation                             |
| Transaction-log saturation          | High        | Log-demand engineering                         |
| Incorrect memory configuration      | High        | OS headroom and grant diagnostics              |
| Unvalidated failover                | High        | Controlled recovery exercises                  |
| Buffered I/O misinterpretation      | High        | Separate cache and durability measurements     |
| Unclosed SQLite connections         | Medium–High | Allocation tracing and ownership repair        |
| Incomplete infrastructure templates | High        | Compile, review and validate before deployment |

### **15.12 Technical debt**

All unresolved debt from Lessons 75–76 remains applicable unless explicitly addressed.

| ID           | Outstanding work                                                        |
| ------------ | ----------------------------------------------------------------------- |
| CLOUD-TD-045 | Replace aggregate memory budget with discrete memory grants             |
| CLOUD-TD-046 | Model overlapping I/O requests and queue depth                          |
| CLOUD-TD-047 | Implement per-disk resource distribution                                |
| CLOUD-TD-048 | Model uneven stripe utilization                                         |
| CLOUD-TD-049 | Add storage-cache behavior                                              |
| CLOUD-TD-050 | Model disk bursting and credit consumption                              |
| CLOUD-TD-051 | Integrate connection and worker budgets into the new instance simulator |
| CLOUD-TD-052 | Implement weighted resource allocation                                  |
| CLOUD-TD-053 | Add priority and minimum reservations                                   |
| CLOUD-TD-054 | Implement automatic resource-configuration search                       |
| CLOUD-TD-055 | Add direct-I/O experiments where supported                              |
| CLOUD-TD-056 | Add randomized benchmark ordering                                       |
| CLOUD-TD-057 | Measure sustained storage workloads                                     |
| CLOUD-TD-058 | Validate actual filesystem backing-device identity                      |
| CLOUD-TD-059 | Calibrate against real Azure Managed Disks                              |
| CLOUD-TD-060 | Execute actual Managed Instance workloads                               |
| CLOUD-TD-061 | Execute actual SQL Server VM workloads                                  |
| CLOUD-TD-062 | Compile new managed connectivity examples                               |
| CLOUD-TD-063 | Complete Managed Instance infrastructure template                       |
| CLOUD-TD-064 | Complete SQL Server VM infrastructure template                          |
| CLOUD-TD-065 | Implement durable financial outcome resolution                          |
| CLOUD-TD-066 | Complete SQLite allocation tracing                                      |
| CLOUD-TD-067 | Verify current SKU-specific service limits                              |
| CLOUD-TD-068 | Add actual licensing and TCO inputs                                     |
| CLOUD-TD-069 | Add dedicated capability-detection regression tests                     |
| CLOUD-TD-070 | Add explicit timeout and cancellation to file experiments               |

### **15.13 Implementation limitations and verification boundaries**

The implementation and testing completed in this lesson should be distinguished from the remaining reference material.

| Area                                     | Actual status                        |
| ---------------------------------------- | ------------------------------------ |
| Actual previous package inspection       | Completed                            |
| Inherited file preservation              | Verified                             |
| BankCloud regression                     | 45/45 passed                         |
| Inherited project regressions            | 505/505 passed                       |
| Deterministic simulation                 | Executed                             |
| Local filesystem experiments             | 12 executed                          |
| File-content validation                  | 6,144/6,144 blocks                   |
| Actual Managed Instance benchmark        | Not executed                         |
| Actual SQL Server VM benchmark           | Not executed                         |
| Physical disk striping benchmark         | Not executed                         |
| SQL diagnostic validation                | Not executed against SQL Server      |
| New C# example                           | Uncompiled, lesson reference only    |
| Bicep validation                         | Not executed                         |
| Complete MI and VM templates             | Not implemented                      |
| Financial transaction integration        | Not implemented in the new simulator |
| SQLite ownership investigation           | Partial, unresolved                  |
| Current official documentation retrieval | Not completed                        |

I selected the experimental disk budgets, operation demands, memory budgets, queue capacity, fictional costs, file sizes, repetition counts and workload arrival rates to isolate the engineering relationships.

The new instance model uses one-second intervals, while the inherited Lesson 76 simulator uses 100 ms intervals. The new model adds multi-workload queues and disk/VM ceilings, but its latency resolution is coarser. Both implementations remain available.

The new simulator does not model connection and worker occupancy, actual asynchronous I/O service, physical striping, SQL Server memory grants or dynamic autoscaling. The requested full managed connectivity implementation and complete infrastructure templates are only partially addressed through inherited source and new reference examples.

Current Azure SKU limits, regional availability, pricing, licensing conditions and SLA terms were not independently retrieved and verified during this lesson. No numerical Azure service guarantees are inferred from the experiments.

## **16. References, engineering conclusions and next lesson**

### **16.1 Official technical references**

The following are documentation entry points for continued investigation. They were not freshly retrieved or exhaustively validated during this lesson.

| Subject                          | Reference                                                                                                                                                                                  |
| -------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| Managed Instance overview        | [Microsoft Learn](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/sql-managed-instance-paas-overview?utm_source=chatgpt.com)                                            |
| Managed Instance resource limits | [Resource limits](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/resource-limits?utm_source=chatgpt.com)                                                               |
| Managed Instance compatibility   | [T-SQL differences](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/transact-sql-tsql-differences-sql-server?utm_source=chatgpt.com)                                    |
| Managed Instance networking      | [Connectivity architecture](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/connectivity-architecture-overview?utm_source=chatgpt.com)                                  |
| SQL Server VM                    | [SQL Server on Azure VMs](https://learn.microsoft.com/en-us/azure/azure-sql/virtual-machines/windows/sql-server-on-azure-vm-iaas-what-is-overview?utm_source=chatgpt.com)                  |
| SQL Server VM performance        | [Performance guidelines](https://learn.microsoft.com/en-us/azure/azure-sql/virtual-machines/windows/performance-guidelines-best-practices-checklist?utm_source=chatgpt.com)                |
| VM storage performance           | [Disk performance](https://learn.microsoft.com/en-us/azure/virtual-machines/disks-performance?utm_source=chatgpt.com)                                                                      |
| Managed Disk types               | [Azure disk types](https://learn.microsoft.com/en-us/azure/virtual-machines/disks-types?utm_source=chatgpt.com)                                                                            |
| VM sizes                         | [Azure VM sizes](https://learn.microsoft.com/en-us/azure/virtual-machines/sizes/overview?utm_source=chatgpt.com)                                                                           |
| SQL Server memory                | [Server memory configuration](https://learn.microsoft.com/en-us/sql/database-engine/configure-windows/server-memory-server-configuration-options?utm_source=chatgpt.com)                   |
| SQL Server parallelism           | [MAXDOP configuration](https://learn.microsoft.com/en-us/sql/database-engine/configure-windows/configure-the-max-degree-of-parallelism-server-configuration-option?utm_source=chatgpt.com) |
| SQL Server client source         | [Microsoft.Data.SqlClient GitHub](https://github.com/dotnet/SqlClient?utm_source=chatgpt.com)                                                                                              |
| Linux kernel source              | [Linux kernel GitHub](https://github.com/torvalds/linux?utm_source=chatgpt.com)                                                                                                            |
| Regional availability            | [Azure products by region](https://azure.microsoft.com/en-us/explore/global-infrastructure/products-by-region/?utm_source=chatgpt.com)                                                     |
| Managed Instance pricing         | [Azure pricing](https://azure.microsoft.com/en-us/pricing/details/azure-sql-managed-instance/?utm_source=chatgpt.com)                                                                      |

### **16.2 Engineering conclusions**

| Principle                                               | Engineering implication                       |
| ------------------------------------------------------- | --------------------------------------------- |
| Managed Instance exposes an instance boundary           | Account for cross-database interference       |
| SQL Server VM exposes infrastructure controls           | Manage OS, storage and database together      |
| Disk limits and VM limits are independent               | Size both simultaneously                      |
| Disk striping has diminishing returns                   | Identify aggregate ceilings                   |
| Memory capacity is not just installed RAM               | Account for occupancy and allocation behavior |
| Parallelism can increase aggregate resource demand      | Optimize workload-wide goodput                |
| Buffered I/O is not durable transaction throughput      | Separate measurement boundaries               |
| Equal operation fairness differs from resource fairness | Design workload-specific isolation            |
| Database failover is not complete financial recovery    | Resolve and reconcile transactions            |
| Regression success is not production certification      | Validate the actual deployment environment    |

### **16.3 Most important experimental findings**

One to four disks

# **1.98×**

Modeled completion speedup

Disk-count scaling efficiency

# **49.48%**

Four-disk simulation

Dedicated payment allocation

# **+49.70%**

Modeled payment completions

Sequential vs random fsync

# **2.34×**

Measured local write operation rate

The first three findings are deterministic simulation results. The fourth is an actual local filesystem measurement, not an Azure disk benchmark.

The central engineering principle is that **database performance is governed by the complete resource path, not the advertised capacity of an individual component.**

A faster disk, larger VM or more powerful database service can simply move the bottleneck elsewhere.

### **16.4 Phase 06 roadmap**

| Lesson | Topic                                        | BankCloud        |
| ------ | -------------------------------------------- | ---------------- |
| 75     | Cloud Database Architecture & Service Models | v0.1 — Completed |
| 76     | Azure SQL Performance Engineering            | v0.2 — Completed |
| 77     | Azure SQL Managed Instance & SQL Server VM   | v0.3 — Completed |
| 78     | Azure PostgreSQL Engineering                 | v0.4 — Next      |
| 79     | Azure Cosmos DB Performance                  | v0.5             |
| 80     | Azure Managed Redis Engineering              | v0.6             |
| 81     | Cloud Messaging & Event Engineering          | v0.7             |
| 82     | Cloud Analytical Data Platforms              | v0.8             |
| 83     | Cloud FinOps & Capacity Engineering          | v0.9             |
| 84     | Enterprise Azure Data Platform Capstone      | v1.0             |

### **16.5 Master curriculum progress**

Overall curriculum coverage

# **74.04%**

77 of 104 lessons

Phase 06 coverage

# **30%**

3 of 10 lessons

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

3/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Masterclass

0/8

27 lessons remaining. Progress represents curriculum coverage, not independently verified mastery or production readiness.

# **Next lesson — Lesson 78: Azure PostgreSQL Engineering**

## **Complete Lesson 78 prompt**

Start Lesson 78 — Azure PostgreSQL Engineering.

Continue Phase 06 — Cloud Data Platform Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Follow our established 16-section learning standard. Teach me in full technical detail.

Include Azure Database for PostgreSQL Flexible Server architecture, managed service responsibilities, compute tiers, burstable compute, General Purpose, Memory Optimized compute, supported PostgreSQL versions, extensions, service limits, storage architecture, provisioned IOPS, storage throughput, storage autogrowth, backup architecture, point-in-time restore, maintenance windows and service lifecycle considerations.

Include PostgreSQL internal architecture, postmaster, backend processes, shared memory, shared buffers, WAL buffers, background writer, checkpointer, WAL writer, autovacuum launcher, autovacuum workers, transaction IDs, MVCC, tuple visibility, HOT updates, visibility maps, free-space maps, TOAST, table and index bloat, transaction ID wraparound and freeze management.

Include PostgreSQL query execution, planner and optimizer, cardinality estimation, statistics, extended statistics, sequential scans, index scans, index-only scans, bitmap scans, nested loops, hash joins, merge joins, parallel execution, JIT compilation, work_mem, maintenance_work_mem, temporary files, sort spills and hash batching.

Include Azure PostgreSQL networking, private connectivity, virtual network integration where applicable, private endpoints where supported, DNS, TLS, Microsoft Entra authentication, managed identity, connection limits, backend process overhead, connection pooling, PgBouncer, session pooling, transaction pooling, prepared statements and pooling compatibility.

Include PostgreSQL high availability, synchronous replication, streaming replication, physical and logical replication, replication slots, WAL retention, read replicas, replica lag, recovery conflicts, failover, backup restoration, disaster recovery and read-after-write consistency.

Include PostgreSQL observability, pg_stat_activity, pg_stat_statements, pg_stat_database, pg_stat_user_tables, pg_stat_user_indexes, pg_stat_io where supported, pg_stat_wal, pg_stat_replication, pg_stat_progress_vacuum, version-specific checkpoint statistics, EXPLAIN ANALYZE BUFFERS WAL, Azure Monitor, diagnostic logs and Query Store capabilities where supported.

Include mathematical models for backend connection memory, connection occupancy, query execution memory, buffer-cache effectiveness, physical I/O demand, WAL generation, checkpoint pressure, dirty-page accumulation, MVCC version retention, dead-tuple generation, vacuum capacity, table bloat, replication lag, replica replay throughput, transaction ID consumption, storage growth, queueing and cost per validated operation.

Compare Azure PostgreSQL Flexible Server with self-managed PostgreSQL on Azure VM, Azure SQL Database, Azure SQL Managed Instance and SQL Server VM. Distinguish process-based PostgreSQL connection architecture from SQL Server worker and scheduler architecture.

Correlate Azure PostgreSQL engineering with Lessons 01–77, especially database internals, execution plans, MVCC, transaction logging, replication, database reliability, distributed systems, operating-system performance, connection pooling, Azure SQL governance and VM storage ceilings.

Implement BankCloud v0.3 to v0.4 using the actual previous package. Inspect and preserve all inherited files and archive identities. Execute the complete inherited BankCloud baseline before implementation.

Carry forward all unresolved BankCloud technical debt, including SQLite resource warnings, managed compilation limitations, incomplete cloud infrastructure templates, unavailable actual cloud measurements, aggregate resource-accounting limitations and the unvalidated financial outcome-resolution protocol.

Implement a bounded PostgreSQL capacity simulator covering backend connection memory, connection admission, pooled and unpooled workloads, query execution memory, physical I/O, WAL generation, checkpoint pressure, autovacuum capacity, dead-tuple accumulation, storage growth and replica lag.

Implement deterministic experiments comparing connection-pool configurations, CPU-bound and I/O-bound workloads, memory-grant-like execution pressure, WAL saturation, autovacuum falling behind write demand, long-running transaction version retention, checkpoint pressure and replica replay capacity.

Implement representative PostgreSQL SQL schemas, deterministic banking fixtures, parameterized queries, transaction boundaries, indexes, execution-plan investigations and financial reconciliation queries.

Detect actual PostgreSQL executables, server availability, client libraries, Python PostgreSQL drivers, Npgsql dependencies, .NET SDK, Docker, Podman, Azure CLI, Bicep, Terraform, local storage capabilities and operating-system diagnostics.

Where an authorized isolated PostgreSQL environment is actually available, execute bounded database workloads and collect actual EXPLAIN ANALYZE BUFFERS WAL output, transaction statistics, query latency, throughput, WAL generation, connection statistics and vacuum-related observations.

Where PostgreSQL is unavailable, execute supported local laboratories and deterministic models only. Clearly distinguish PostgreSQL behavior from SQLite behavior, mathematical simulations and actual PostgreSQL measurements.

Do not fabricate PostgreSQL execution plans, MVCC internals, autovacuum results, replica lag, Azure PostgreSQL performance, cloud resource limits or database benchmark results.

Implement representative C#/.NET source using Npgsql, shared NpgsqlDataSource, connection pooling, typed parameters, cancellation, bounded admission, explicit transaction boundaries, durable financial operation identity and safe unknown commit outcome resolution.

Include representative Azure PostgreSQL infrastructure configuration using Bicep or Terraform, secure networking, identity, storage, backup, high availability and diagnostic settings. Clearly identify incomplete or unvalidated infrastructure source.

Use current official Microsoft and PostgreSQL documentation to verify supported features, PostgreSQL version differences, Flexible Server service limits, compute tiers, storage performance, PgBouncer availability, high availability, replication, regional availability and pricing. Report any documentation retrieval limitations explicitly.

Do not provision billable cloud resources, modify Azure subscriptions, access production databases, expose credentials or perform destructive storage operations without explicit authorization.

Implement meaningful regression tests covering configuration validation, connection-memory accounting, connection admission, workload bounds, deterministic operation demand, operation-count conservation, queueing, memory pressure, WAL accounting, checkpoint pressure, dead-tuple accumulation, vacuum capacity, version retention, replica lag, cost arithmetic and inherited compatibility.

Execute the complete new regression suite and supported inherited regression suites. Use explicit process timeouts and preserve interrupted execution evidence. Preserve inherited files byte-for-byte unless a necessary compatibility change is explicitly documented.

Investigate inherited SQLite connection resource warnings with allocation tracing where feasible. Do not claim root-cause resolution without sufficient evidence.

Include enterprise banking scenarios for PostgreSQL migration, high-volume payment processing, customer transaction history, long-running settlement transactions, autovacuum saturation, transaction ID wraparound prevention, WAL retention, replication slots, connection exhaustion, PgBouncer compatibility, read-replica staleness, failover and financial reconciliation.

Include mathematical derivations, internal architecture diagrams, execution sequences, interactive calculators, controlled experiments, Python implementations, C# implementations, PostgreSQL SQL diagnostics, production runbooks, engineering decision matrices, architecture decision records, risk register, technical debt and explicit implementation limitations.

Provide downloadable BankCloud v0.4 source code, structured measurement reports, complete available regression evidence and reproducible execution instructions.

Conclude with the complete Lesson 79 prompt — Azure Cosmos DB Performance.

No knowledge assessment. Maximum 5,000 lines. Do not include a separate Lesson deliverables section.

Start Lesson 78 — Azure PostgreSQL Engineering&#x20;
