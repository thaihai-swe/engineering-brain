# **Lesson 75 — Cloud Database Architecture & Service Models**

# **Phase 06 — Cloud Data Platform Engineering**

## **1. Cloud database engineering fundamentals**

### **1.1 What is a cloud database?**

A cloud database is a database system deployed using cloud computing infrastructure, where some or all infrastructure provisioning, resource management, maintenance, availability and operational responsibilities are handled through cloud services.

A cloud database does not necessarily introduce a new database engine.

For example, SQL Server running on an Azure Virtual Machine retains its fundamental SQL Server architecture:

- Query optimizer and execution engine.
- Buffer pool and memory management.
- Transaction log and recovery.
- Locking and concurrency control.
- Indexes and physical storage structures.
- SQLOS scheduling.

However, the infrastructure underneath the database introduces additional engineering boundaries: virtual CPUs, virtual disks, network virtualization, storage replication, resource quotas and cloud management APIs.

The knowledge developed in Lessons 01–74 therefore remains directly relevant.

### **1.2 Traditional versus cloud database architecture**

**Traditional database**

Application

Database engine

Operating system

Physical server

Local or SAN storage

Data center

**Managed cloud database**

Application

Service endpoint

Database compute

Virtualized infrastructure

Distributed storage

Cloud region

The managed architecture is conceptual. Actual compute and storage separation varies by database service and service tier.

### **1.3 Why cloud databases require additional engineering knowledge**

| Traditional concern  | Additional cloud concern                   |
| -------------------- | ------------------------------------------ |
| CPU utilization      | vCore allocation, quotas and throttling    |
| Memory pressure      | Service-tier memory limits                 |
| Disk latency         | Remote storage and provisioned IOPS        |
| Transaction log      | Service-specific log throughput limits     |
| Database connections | Distributed gateways and connection quotas |
| High availability    | Zone placement and managed failover        |
| Backup               | Retention policies and managed restore     |
| Network latency      | Private endpoints and regional topology    |
| Capacity planning    | Elasticity and scaling delays              |
| Infrastructure cost  | Metered consumption and billing dimensions |
| Database security    | Cloud identity, RBAC and management APIs   |

Cloud infrastructure changes the location and ownership of engineering problems. It does not eliminate them.

### **1.4 The fundamental cloud engineering objective**

We extend the performance optimization model from Lesson 74:

\\[ \min_x Cost(x) \\]

Subject to:

\\[ \begin{aligned} Goodput(x)&\ge G\_{required}\\\ p99(x)&\le L\_{SLO}\\\ Availability(x)&\ge A\_{required}\\\ RPO(x)&\le RPO\_{required}\\\ RTO(x)&\le RTO\_{required}\\\ Correctness(x)&=true\\\ Security(x)&=compliant \end{aligned} \\]

The decision variables now include service selection, compute size, storage tier, region, replication topology, network configuration and scaling policy.

A cheaper database that cannot meet the financial correctness or recovery contract is not an acceptable optimization.

## **2. Cloud service models and shared responsibility**

### **2.1 IaaS, PaaS, DBaaS and serverless**

Customer responsibility

Provider responsibility

Shared or service-dependent

On-premises

Application

Data

DB configuration

DB engine

OS

Virtualization

Server

Storage

Facility

IaaS

Application

Data

DB configuration

DB engine

OS

Virtualization

Server

Storage

Facility

DBaaS

Application

Data

DB configuration

DB engine

OS

Virtualization

Server

Storage

Facility

Serverless

Application

Data

DB configuration

DB engine

OS

Virtualization

Server

Storage

Facility

Conceptual responsibility model. Exact operational responsibilities depend on the service and contract.

### **2.2 Infrastructure as a Service**

Example: SQL Server on an Azure Virtual Machine.

The cloud provider manages the physical infrastructure. The customer retains substantial responsibility for:

- Operating-system configuration and maintenance.
- Database engine configuration.
- Database security and access.
- Backup and recovery architecture.
- High availability configuration.
- Storage layout and performance.
- Database licensing choices.

IaaS provides substantial control, but also introduces greater operational responsibility.

### **2.3 Platform as a Service and Database as a Service**

Examples include Azure SQL Database and Azure Database for PostgreSQL.

The provider manages much of the underlying database platform, including infrastructure and service-managed maintenance.

The customer remains responsible for schema design, queries, indexes, application behavior, data governance, access control and business correctness.

Managed databases do not automatically optimize inefficient SQL.

### **2.4 Serverless databases**

Serverless is a resource provisioning and consumption model, not the absence of servers.

A serverless database may dynamically adjust compute capacity according to workload and configured boundaries.

Potential advantages include reduced idle compute consumption and simplified elasticity. Potential disadvantages include scaling delays, resume latency, feature restrictions and unpredictable consumption costs.

Automatic pause, billing granularity and scaling behavior are service-specific.

### **2.5 Service model comparison**

| Characteristic            | IaaS database           | Provisioned DBaaS      | Serverless DBaaS      |
| ------------------------- | ----------------------- | ---------------------- | --------------------- |
| OS control                | High                    | Limited                | Limited               |
| Engine control            | High                    | Service-dependent      | Service-dependent     |
| Capacity management       | Customer-driven         | Configured capacity    | Elastic within limits |
| Idle compute cost         | Usually persists        | Usually persists       | May decrease          |
| Operational effort        | Higher                  | Lower                  | Lower                 |
| Scaling predictability    | Configuration-dependent | Relatively predictable | Workload-dependent    |
| Legacy compatibility      | Often strongest         | Service-dependent      | Service-dependent     |
| Infrastructure visibility | Higher                  | Reduced                | Reduced               |

### **2.6 Enterprise banking service selection**

A bank might choose different service models for different workloads:

| Workload                        | Candidate model               | Reason                                           |
| ------------------------------- | ----------------------------- | ------------------------------------------------ |
| Legacy core banking             | IaaS or managed instance      | Compatibility requirements                       |
| New payment authority           | Managed relational database   | Transactional guarantees and reduced maintenance |
| Customer reference data         | Managed relational database   | Structured data and governance                   |
| Customer-facing read projection | Distributed document database | Partitioned read scalability                     |
| Session and reference cache     | Managed Redis                 | Low-latency non-authoritative access             |
| Development environment         | Serverless where suitable     | Intermittent utilization                         |
| Regulatory reporting            | Analytical platform           | Large-scale analytical processing                |

Service selection must follow the workload's consistency, performance, security and recovery requirements.

## **3. Cloud database internal architecture**

### **3.1 Control plane, data plane and management plane**

A critical cloud architecture principle is separating infrastructure management from database workload execution.

Platform engineerAzure Resource ManagerDatabase resource providerProvisioning andorchestrationDatabase computeStorage infrastructureBanking applicationDatabase endpointReplication and recoveryAzure MonitorMetricsActivity events

| Plane            | Responsibilities           | Examples                                       |
| ---------------- | -------------------------- | ---------------------------------------------- |
| Control plane    | Resource lifecycle         | Create database, change SKU, configure HA      |
| Data plane       | Workload execution         | SELECT, INSERT, UPDATE, transaction commit     |
| Management plane | Operational administration | Monitoring, configuration, policy and recovery |

Management plane is sometimes used as a synonym for control plane. Here, it describes the broader operational management functions.

### **3.2 Why the distinction matters**

Consider the following failures:

| Failure                                | Potential impact                             |
| -------------------------------------- | -------------------------------------------- |
| Resource Manager unavailable           | Provisioning and scaling operations may fail |
| Database endpoint unavailable          | Application queries may fail                 |
| Monitoring ingestion unavailable       | Telemetry may be delayed or missing          |
| Identity token acquisition unavailable | New authenticated connections may fail       |
| Storage subsystem degraded             | Query and transaction latency may increase   |

A control-plane outage does not necessarily imply a data-plane outage. Conversely, successful management API calls do not prove that database queries are healthy.

### **3.3 Compute and storage separation**

Traditional database engines often operate with relatively tightly coupled compute and storage.

Cloud-native architectures can separate these layers.

Application connections

Database routing endpoint

Primary compute

HA compute

Read compute

**Log and storage services**

Durability, page retrieval and replication

Storage A

Storage B

Storage C

Conceptual disaggregated database architecture. Replica and storage topology vary by service.

Potential benefits include independent compute scaling, storage growth, read scale-out and reduced data movement during compute changes.

Potential costs include remote page-access latency, distributed storage coordination and additional network dependencies.

### **3.4 Azure SQL Hyperscale architecture**

Azure SQL Database Hyperscale is an important example of a disaggregated relational database architecture.

Its architectural model includes:

| Component       | Responsibility                                    |
| --------------- | ------------------------------------------------- |
| Compute replica | SQL execution, optimization and buffer management |
| Log service     | Transaction-log processing and distribution       |
| Page servers    | Management and retrieval of database pages        |
| Storage         | Durable data persistence                          |
| HA replicas     | Availability and recovery support                 |
| Named replicas  | Independently configured read workloads           |

Microsoft documents rapid compute scaling without moving the underlying database data, along with independently configurable named replicas. Hyperscale is an Azure SQL Database tier rather than an Azure SQL Managed Instance tier.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



SQL clientPrimary computeTransaction log servicePage serversHA compute replicasNamed read replicasDurable storage

The diagram represents major architectural relationships, not the exact proprietary execution protocol.

### **3.5 Azure PostgreSQL architecture**

Azure Database for PostgreSQL Flexible Server uses managed PostgreSQL compute and Azure storage. Its high-availability options include primary and standby arrangements within or across availability zones, subject to supported configurations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



The PostgreSQL fundamentals from our earlier phases remain relevant:

- WAL generation and replay.
- MVCC visibility.
- VACUUM and autovacuum.
- Shared buffers.
- Query planning.
- Index maintenance.
- Checkpoints and transaction processing.

Managed operation changes infrastructure ownership, not the underlying principles of PostgreSQL execution.

### **3.6 Multi-tenancy and resource isolation**

Cloud resource isolation can occur at multiple levels.

| Isolation layer  | Mechanism                        |
| ---------------- | -------------------------------- |
| Physical host    | Hardware and host scheduling     |
| Virtual machine  | Hypervisor                       |
| Container        | Namespaces and resource controls |
| Database engine  | Resource governance              |
| Database service | Tenant quotas and admission      |
| Network          | Virtual networks and policy      |
| Storage          | IOPS and throughput allocation   |

A vCore should not automatically be treated as an exclusively dedicated physical CPU core.

Resource allocation, CPU generation, hyperthreading, scheduling and service-tier guarantees must be considered.

### **3.7 Noisy-neighbor effects**

A noisy neighbor is another workload whose resource consumption affects the performance of a shared infrastructure component.

Possible contention boundaries include CPU scheduling, storage throughput, network bandwidth and shared caches.

A performance incident should not be attributed to noisy neighbors without evidence. Similar symptoms can arise from inefficient SQL, internal contention, quota exhaustion or application behavior.

## **4. Azure infrastructure, identity and private networking**

### **4.1 Azure resource hierarchy**

**Microsoft Entra tenant**

Identity and directory boundary

**Management groups**

Governance across subscriptions

**Subscriptions**

Resource, billing and quota boundary

**Resource groups**

Resource lifecycle organization

**Resources**

Databases, networks, identities and applications

### **4.2 Azure Resource Manager**

Azure Resource Manager (ARM) provides a consistent management interface for Azure resources.

A resource identifier follows a hierarchical pattern:

```plaintext
/subscriptions/{subscriptionId}
/resourceGroups/{resourceGroup}
/providers/Microsoft.Sql
/servers/{serverName}
/databases/{databaseName}
```

A resource provider implements management operations for a resource family.

Examples include:

| Resource provider         | Resource family      |
| ------------------------- | -------------------- |
| Microsoft.Sql             | Azure SQL resources  |
| Microsoft.DBforPostgreSQL | PostgreSQL resources |
| Microsoft.DocumentDB      | Cosmos DB            |
| Microsoft.Network         | Virtual networking   |
| Microsoft.ServiceBus      | Service Bus          |
| Microsoft.EventHub        | Event Hubs           |
| Microsoft.Storage         | Storage accounts     |
| Microsoft.ManagedIdentity | Managed identities   |

### **4.3 Microsoft Entra ID and managed identities**

A managed identity provides an Azure workload with an identity that can obtain tokens without the application maintaining a conventional long-lived client secret.

Two common forms are system-assigned and user-assigned managed identities.

DatabaseMicrosoft Entra IDManaged identity endpointBanking applicationDatabaseMicrosoft Entra IDManaged identity endpointBanking applicationRequest database access tokenAuthenticate workload identityAccess tokenAccess tokenEstablish authenticated connectionValidate identity and database permissionsConnection accepted or rejected

The database must still authorize the authenticated identity.

### **4.4 Azure RBAC versus database authorization**

| Permission                   | Authorization system                       |
| ---------------------------- | ------------------------------------------ |
| Create an Azure SQL server   | Azure RBAC                                 |
| Change database compute size | Azure RBAC                                 |
| Configure a private endpoint | Azure RBAC                                 |
| Read a SQL table             | Database permissions                       |
| Execute a stored procedure   | Database permissions                       |
| Update financial postings    | Database permissions and business controls |

Granting a user Azure Contributor permissions does not automatically grant unrestricted access to the financial tables.

Likewise, database-level permissions do not automatically permit infrastructure changes.

### **4.5 Private networking architecture**

Application virtual networkApplication gatewayPayment application subnetPrivate DNS resolutionPrivate endpoint subnetBanking clientAzure Private LinkManaged databaseManaged identityAzure MonitorResolves service nameDiagnostics

A private endpoint exposes a supported service through a private IP address associated with the customer's virtual network.

Private Link provides private connectivity to the service. It does not automatically disable the service's public network endpoint.

### **4.6 Private DNS**

Private connectivity requires correct DNS resolution.

For Azure SQL Database, applications generally continue to use the normal database hostname:

```plaintext
bank-sql.database.windows.net
```

Private DNS configuration can resolve that hostname through the appropriate Private Link DNS chain to a private endpoint address.

Using the raw private IP instead of the expected hostname can introduce TLS certificate validation and routing problems.

### **4.7 Network security boundaries**

| Control          | Purpose                                      |
| ---------------- | -------------------------------------------- |
| Virtual network  | Logical network isolation                    |
| Subnet           | Workload segmentation                        |
| NSG              | Supported network traffic filtering          |
| Private endpoint | Private service connectivity                 |
| Private DNS      | Correct private name resolution              |
| Service firewall | Service-level network restrictions           |
| TLS              | Transport confidentiality and authentication |
| Managed identity | Workload authentication                      |
| Database roles   | Data-plane authorization                     |
| Azure Policy     | Infrastructure governance                    |

No single control replaces all the others.

### **4.8 Database connectivity diagnostics**

A useful diagnostic sequence is:

```bash
nslookup bank-sql.database.windows.net

getent hosts bank-sql.database.windows.net

nc -vz bank-sql.database.windows.net 1433
```

These are example commands for an authorized environment.

Successful TCP connectivity proves only that a network connection can be established. It does not prove successful authentication, query execution or correct database permissions.

For Azure SQL, connection policy and routing mode can introduce additional network requirements beyond the initial endpoint connection.

## **5. Cloud database service selection and cross-platform comparison**

### **5.1 Azure data platform services**

| Service                          | Data model                           | Primary engineering use                     |
| -------------------------------- | ------------------------------------ | ------------------------------------------- |
| Azure SQL Database               | Relational                           | Cloud-native transactional applications     |
| Azure SQL Managed Instance       | Relational                           | SQL Server instance-oriented migration      |
| SQL Server on Azure VM           | Relational                           | Maximum SQL Server infrastructure control   |
| Azure PostgreSQL Flexible Server | Relational                           | Managed PostgreSQL applications             |
| Azure Cosmos DB                  | Distributed NoSQL and supported APIs | Partitioned, globally distributed workloads |
| Azure Managed Redis              | In-memory data structures            | Caching and low-latency derived state       |
| Azure Service Bus                | Enterprise messaging                 | Reliable business commands and workflows    |
| Azure Event Hubs                 | Partitioned event streams            | High-volume event ingestion                 |
| Azure Storage                    | Object and other storage services    | Durable application and archival data       |
| Azure Data Lake Storage          | Hierarchical object storage          | Analytical data lakes                       |
| Azure Databricks                 | Distributed data processing          | Lakehouse and data engineering              |
| Microsoft Fabric                 | Integrated analytics                 | Data engineering, warehousing and BI        |

### **5.2 Azure SQL deployment model comparison**

| Capability                   | SQL Database                   | Managed Instance                   | SQL Server VM                                       |
| ---------------------------- | ------------------------------ | ---------------------------------- | --------------------------------------------------- |
| Management boundary          | Database-oriented              | Instance-oriented                  | VM and engine                                       |
| Operating-system access      | No                             | No                                 | Yes                                                 |
| SQL Server Agent             | Not traditional instance Agent | Supported                          | Supported                                           |
| Instance-level compatibility | Limited                        | Broad                              | Highest                                             |
| Infrastructure maintenance   | Managed                        | Managed                            | Customer/shared                                     |
| Storage architecture         | Tier-dependent                 | Tier-dependent                     | Configurable VM disks                               |
| HA architecture              | Service-managed options        | Service-managed options            | Customer-configured options                         |
| Migration complexity         | Application-dependent          | Often lower for instance workloads | Often lower for infrastructure-compatible workloads |

Azure SQL Database is a managed service based on the SQL Database Engine, with provider-managed infrastructure and availability capabilities.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Managed Instance is not identical to a self-managed SQL Server installation. Migration compatibility must still be validated feature by feature.

### **5.3 Azure SQL purchasing and service-tier models**

| Model               | Engineering meaning                            |
| ------------------- | ---------------------------------------------- |
| DTU                 | Bundled resource-capacity abstraction          |
| vCore               | More explicit compute-capacity configuration   |
| General Purpose     | General transactional workload tier            |
| Business Critical   | Performance and availability-oriented tier     |
| Hyperscale          | Disaggregated storage and compute architecture |
| Provisioned compute | Configured compute capacity                    |
| Serverless compute  | Elastic compute within configured boundaries   |

A DTU is not a physical CPU core, and there is no universally valid DTU-to-vCore conversion.

Serverless compute is documented for Azure SQL Database General Purpose and Hyperscale tiers. Auto-pause and related features must be checked for the specific tier and configuration.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **5.4 Azure PostgreSQL service model**

PostgreSQL Flexible Server provides managed PostgreSQL with configurable compute and storage, managed maintenance, availability options and cost-management capabilities such as burstable compute and stop/start behavior.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



For PostgreSQL engineers, the most important considerations remain:

| Area          | Cloud engineering question                     |
| ------------- | ---------------------------------------------- |
| WAL           | Is write throughput constrained?               |
| MVCC          | Are long transactions retaining dead tuples?   |
| VACUUM        | Can maintenance keep pace with updates?        |
| Connections   | Is connection memory or concurrency excessive? |
| Replication   | What lag and failover guarantees apply?        |
| Extensions    | Are required extensions supported?             |
| Storage       | Are IOPS or throughput saturated?              |
| Configuration | Which server parameters can be changed?        |

### **5.5 Azure Cosmos DB**

Cosmos DB introduces a different capacity and data-distribution model.

Its engineering considerations include:

- Logical and physical partitions.
- Partition-key selection.
- Request Unit consumption.
- Provisioned, autoscale and applicable serverless capacity models.
- Consistency levels.
- Regional replication.
- Hot partitions.
- Transaction boundaries.
- Query and indexing costs.

A relational database transaction spanning multiple accounts cannot simply be migrated to a distributed document database without reconsidering transactional scope and partitioning.

### **5.6 Azure Managed Redis**

Redis should normally remain a non-authoritative component for banking balances, payment authorization and financial commitments.

Suitable use cases include reference data, session state, derived account summaries, rate-limiting state and read optimization.

For new architectures, evaluate Azure Managed Redis and check the current lifecycle guidance for older Azure Cache for Redis offerings. Exact retirement dates, migration requirements and SKU availability were not verified in this lesson.

### **5.7 Azure Service Bus versus Event Hubs**

| Dimension           | Service Bus                               | Event Hubs                         |
| ------------------- | ----------------------------------------- | ---------------------------------- |
| Primary abstraction | Business messaging                        | Event streaming                    |
| Consumption         | Message processing and settlement         | Partitioned stream consumption     |
| Ordering            | Sessions and queue-specific semantics     | Partition ordering                 |
| Replay              | Depends on message lifecycle and design   | Retention-based stream replay      |
| Typical banking use | Payment commands, workflow events         | Telemetry, CDC and event ingestion |
| Capacity concern    | Messaging operations and service capacity | Ingestion and consumer throughput  |

Neither service eliminates the need for durable idempotency in financial applications.

### **5.8 Azure, AWS and Google Cloud comparison**

| Workload                   | Azure                           | AWS                       | Google Cloud             |
| -------------------------- | ------------------------------- | ------------------------- | ------------------------ |
| Managed SQL Server         | Azure SQL MI                    | Amazon RDS for SQL Server | Cloud SQL for SQL Server |
| Managed PostgreSQL         | PostgreSQL Flexible Server      | RDS for PostgreSQL        | Cloud SQL for PostgreSQL |
| Cloud-optimized relational | Azure SQL Hyperscale            | Amazon Aurora             | AlloyDB                  |
| Distributed relational     | Workload-dependent architecture | Aurora DSQL               | Spanner                  |
| Distributed NoSQL          | Cosmos DB                       | DynamoDB                  | Firestore / Bigtable     |
| Managed cache              | Azure Managed Redis             | ElastiCache               | Memorystore              |
| Enterprise messaging       | Service Bus                     | SQS / SNS                 | Pub/Sub                  |
| Event streaming            | Event Hubs                      | Kinesis / MSK             | Managed Kafka / Pub/Sub  |
| Object storage             | Azure Blob Storage              | Amazon S3                 | Cloud Storage            |
| Analytical platform        | Fabric / Databricks             | Redshift / EMR            | BigQuery                 |

These are functional comparisons, not claims of feature parity.

For example, Spanner, Aurora and Azure SQL Hyperscale have materially different transaction, replication and storage architectures.

## **6. Cloud performance mathematics**

### **6.1 Multi-resource capacity model**

A cloud database may be limited by several independent resources:

\\[ X\_{max}=\min \left( X\_{CPU}, X\_{IOPS}, X\_{storage}, X\_{log}, X\_{connections}, X\_{network} \right) \\]

Increasing the vCore count improves capacity only when compute is a relevant bottleneck.

### **6.2 CPU capacity**

\\[ X\_{CPU}=\frac{mU}{D\_{CPU}} \\]

Where \\(m\\) is effective compute capacity, \\(U\\) is target utilization and \\(D\_{CPU}\\) is CPU demand per operation.

For eight effective cores, 70% target utilization and 2 ms CPU demand:

\\[ X\_{CPU}=\frac{8(0.7)}{0.002}=2800/s \\]

### **6.3 Storage IOPS capacity**

If each operation requires four physical I/O operations and the storage budget is 8,000 IOPS:

\\[ X\_{IOPS}=\frac{8000}{4}=2000/s \\]

Physical I/O demand depends on the buffer-cache hit ratio, execution plan, write behavior and workload distribution.

Logical reads must not be substituted directly for physical IOPS.

### **6.4 Storage throughput capacity**

\\[ X\_{storage}=\frac{B\_{storage}}{BytesPerOperation} \\]

For 200 MiB/s and 128 KiB of physical data transfer per operation:

\\[ X\_{storage}=\frac{200(1024)}{128}=1600/s \\]

### **6.5 Transaction-log throughput**

Cloud databases can impose log-generation or log-processing limits independently of compute capacity.

\\[ X\_{log}=\frac{B\_{log}}{LogBytesPerTransaction} \\]

For an illustrative log throughput budget of 24 MiB/s and 12 KiB generated per transaction:

\\[ X\_{log}=\frac{24(1024)}{12}=2048/s \\]

Adding indexes can increase log demand and reduce write capacity even when the new indexes improve read queries.

### **6.6 Connection capacity**

\\[ X\_{connections}=\frac{P}{D\_{hold}} \\]

For 100 available connections with a mean holding time of 50 ms:

\\[ X\_{connections}=\frac{100}{0.05}=2000/s \\]

Combining the preceding examples:

0 ops/s750 ops/s1.5K ops/s2.2K ops/s3K ops/sCPUIOPSStorageLogConnections

The modeled bottleneck is storage throughput at 1,600 operations/s.

All limits in this example are hypothetical, not published Azure SKU limits.

### **6.7 Network round-trip amplification**

Suppose an application executes \\(N\\) sequential database commands.

\\[ T\_{network}\approx N\times RTT \\]

For 20 commands and 2 ms RTT:

\\[ T\_{network}=40ms \\]

For the same workload across regions with an illustrative 40 ms RTT:

\\[ T\_{network}=800ms \\]

This excludes database execution, connection establishment and serialization.

A cloud migration can expose N+1 query patterns that appeared acceptable in a low-latency on-premises network.

### **6.8 Physical lower bound on regional latency**

Light propagates through optical fiber at approximately:

\\[ v\approx200000\ km/s \\]

For a hypothetical 6,000 km fiber route:

\\[ T\_{oneway}\ge\frac{6000}{200000}=30ms \\]

\\[ RTT\ge60ms \\]

Actual routes, switching, routing and congestion increase latency.

Cloud architecture cannot eliminate physical propagation limits.

### **6.9 Replication bandwidth**

For transaction-log generation \\(L\\) bytes/s and \\(r\\) independently transmitted replica streams:

\\[ B\_{replication}\approx Lr \\]

For 20 MiB/s and three streams:

\\[ B\_{replication}\approx60\ MiB/s \\]

This simplified model excludes compression, shared distribution trees, protocol overhead and retransmissions.

### **6.10 Elasticity and scaling delay**

Suppose workload increases from 200 to 500 requests/s, but the database initially processes only 200/s.

If scaling takes 30 seconds:

\\[ Backlog=(500-200)30=9000 \\]

If the new capacity is 700/s:

\\[ RecoveryTime=\frac{9000}{700-500}=45s \\]

The system needs 30 seconds to scale and another 45 seconds to eliminate the backlog, assuming no rejection and stable arrival rates.

Autoscaling is a delayed feedback-control mechanism. It is not instantaneous capacity.

### **6.11 Interactive cloud capacity model**

iframe

## **7. Cloud reliability, availability and disaster recovery**

### **7.1 Regions, availability zones and fault domains**

**Primary region**

Zone 1

Primary

Zone 2

HA standby

Zone 3

Other service capacity

Synchronous replication where supported

Geo-replication

**Secondary region**

Disaster recovery replica

Illustrative topology, not a universal Azure service deployment.

Availability zones provide separate infrastructure failure boundaries within supported regions.

Fault domains and update domains are particularly relevant to VM availability-set designs. They should not be assumed to map directly to the internal architecture of every managed database.

### **7.2 SLA, SLO and SLI**

| Term | Meaning                           |
| ---- | --------------------------------- |
| SLA  | Contractual service commitment    |
| SLO  | Engineering reliability objective |
| SLI  | Measured reliability indicator    |
| RPO  | Acceptable data-loss interval     |
| RTO  | Acceptable recovery duration      |
| MTBF | Mean time between failures        |
| MTTR | Mean time to repair or recover    |

A provider SLA is not automatically the availability of the complete banking application.

### **7.3 Availability mathematics**

\\[ A=\frac{MTBF}{MTBF+MTTR} \\]

For MTBF of 1,000 hours and MTTR of one hour:

\\[ A=\frac{1000}{1001}\approx99.9001\\% \\]

Illustrative annual downtime budgets using 365 days:

| Availability target | Annual downtime |
| ------------------- | --------------- |
| 99%                 | 87.6 hours      |
| 99.9%               | 8.76 hours      |
| 99.95%              | 4.38 hours      |
| 99.99%              | 52.56 minutes   |
| 99.999%             | 5.256 minutes   |

These are mathematical conversions, not actual Azure SLA commitments.

### **7.4 Composite availability**

For three independent mandatory dependencies, each with availability 99.9%:

\\[ A\_{system}=0.999^3 \\]

\\[ A\_{system}=99.7003\\% \\]

If a payment requires the application, identity service and database to be simultaneously available, the complete availability contract can be lower than each individual component's availability.

Real systems have correlated failures and may continue using existing tokens or connections during some dependency failures.

### **7.5 Redundant availability**

For two independent components where either one can serve the workload:

\\[ A\_{redundant}=1-(1-A_1)(1-A_2) \\]

With both at 99.9%:

\\[ A\_{redundant}=1-(0.001)^2=99.9999\\% \\]

This idealized result assumes independent failures, perfect failover and sufficient remaining capacity. Those assumptions rarely hold completely.

### **7.6 Synchronous versus asynchronous replication**

| Property               | Synchronous                       | Asynchronous                                      |
| ---------------------- | --------------------------------- | ------------------------------------------------- |
| Commit dependency      | Required replica acknowledgement  | Usually local commit first                        |
| Write latency          | Includes replication coordination | Less directly dependent on remote replica         |
| Data-loss exposure     | Reduced for covered failures      | Nonzero during replication lag                    |
| Geographic suitability | Often nearby infrastructure       | Common across regions                             |
| Failure behavior       | May reduce write availability     | May lose recent committed data on forced failover |

The actual guarantees depend on quorum configuration, durable acknowledgement semantics and failure mode.

### **7.7 Failover sequence**

Service orchestrationStandbyPrimary databaseApplicationService orchestrationStandbyPrimary databaseApplicationCommit payment XReplicate required stateCommit acknowledgementPrimary failurePromote eligible standbyExisting connection failsReconnect through service endpointResolve payment XDurable outcome

Even when failover preserves committed data, in-flight requests may have uncertain outcomes.

The durable operation identity principles from Lessons 57, 70 and 74 remain essential.

### **7.8 RPO estimation**

Suppose an asynchronous secondary is three seconds behind the primary and the workload commits 2,000 transactions/s.

\\[ TransactionsAtRisk\approx2000(3)=6000 \\]

This is an approximate exposure estimate, not a prediction of actual data loss.

Transaction count, log position and business value must all be considered.

### **7.9 Backup versus high availability**

| Mechanism             | Primary purpose                             |
| --------------------- | ------------------------------------------- |
| HA standby            | Recover from infrastructure failure         |
| Geo-replica           | Regional disaster recovery                  |
| Point-in-time restore | Recover historical database state           |
| Long-term backup      | Retention and recovery requirements         |
| Immutable archive     | Protection against modification or deletion |
| Reconciliation        | Establish financial correctness             |

Replication can propagate erroneous changes. It is not a replacement for backups.

### **7.10 Restore-time model**

\\[ T\_{restore}= T\_{provision} +T\_{data} +T\_{logReplay} +T\_{validation} +T\_{routing} \\]

A simplified data-copy estimate for 2 TiB at 200 MiB/s is:

\\[ T\_{data}=\frac{2(1024^2)}{200} =10485.76s \\]

Approximately 2.91 hours.

Managed snapshot-based restore architectures may avoid a complete synchronous copy before making a database available, so this model must not be applied blindly to services such as Hyperscale.

## **8. Cloud cost engineering and FinOps foundations**

### **8.1 Cloud database cost composition**

A realistic cloud database cost model includes more than compute.

\\[ C\_{total}= C\_{compute}+C\_{storage}+C\_{IO} +C\_{backup}+C\_{replication} +C\_{network}+C\_{monitoring}+C\_{license} \\]

Depending on the service, some components are bundled while others are billed separately.

| Cost dimension | Typical driver                                  |
| -------------- | ----------------------------------------------- |
| Compute        | Allocated capacity or consumed compute time     |
| Storage        | Provisioned or consumed storage                 |
| I/O            | Requests, operations or provisioned performance |
| Backup         | Retention and backup storage                    |
| Replicas       | Additional compute and storage                  |
| Networking     | Applicable data-transfer charges                |
| Observability  | Log ingestion, retention and queries            |
| Licensing      | Included license or eligible licensing benefit  |

### **8.2 Provisioned compute cost**

For a hypothetical four-core database:

\\[ C\_{compute}=4\times730\times0.20 \\]

\\[ C\_{compute}=584 \\]

This assumes 730 hours per modeled month and a fictional rate of 0.20 currency units per core-hour.

It is not an Azure price quotation.

### **8.3 Elastic compute cost**

For a simplified elastic workload:

| Period | Duration    | Compute |
| ------ | ----------- | ------- |
| Peak   | 8 hours/day | 8 cores |
| Normal | 8 hours/day | 4 cores |
| Quiet  | 8 hours/day | 1 core  |

Daily core-hours:

\\[ H=8(8)+8(4)+8(1)=104 \\]

Compared with continuously provisioning eight cores:

\\[ H\_{fixed}=8(24)=192 \\]

Idealized compute consumption reduction:

\\[ 1-\frac{104}{192}=45.83\\% \\]

Actual serverless billing can depend on memory usage, minimum compute, resume behavior and service-specific metering rules.

### **8.4 Cost per validated business operation**

The most useful financial performance metric is often:

\\[ C\_{operation}=\frac{C\_{total}}{N\_{validated}} \\]

Consider two hypothetical service configurations:

| Metric                      | Configuration A | Configuration B |
| --------------------------- | --------------- | --------------- |
| Monthly cost                | 1,000           | 1,400           |
| Correct operations          | 10 million      | 20 million      |
| Cost per million operations | 100             | 70              |

Configuration B costs more overall but is more efficient per validated operation.

This metric must be evaluated together with workload demand, reliability and latency.

### **8.5 Interactive provisioned versus elastic cost model**

iframe

### **8.6 Cost optimization decision matrix**

| Technique                   | Potential benefit             | Risk                          |
| --------------------------- | ----------------------------- | ----------------------------- |
| Right-sizing                | Lower provisioned cost        | Insufficient peak capacity    |
| Serverless compute          | Reduced idle consumption      | Scaling and resume delay      |
| Reserved capacity           | Reduced eligible compute cost | Commitment risk               |
| Eligible licensing benefits | Reduced licensing cost        | Licensing compliance          |
| Query optimization          | Lower resource demand         | Regression risk               |
| Storage lifecycle policies  | Lower archival cost           | Retrieval delay               |
| Read replicas               | Read scalability              | Additional replica cost       |
| Telemetry sampling          | Lower ingestion cost          | Reduced diagnostic visibility |

For actual budgeting, use the [Azure Pricing Calculator](https://azure.microsoft.com/en-us/pricing/calculator/?utm_source=chatgpt.com) with the required region, SKU, redundancy, storage and licensing configuration.

No current cloud prices were retrieved or assumed for the BankCloud experiments.

## **9. BankCloud v0.1 — Architecture and actual implementation**

### **9.1 Phase 06 engineering project**

BankCloud extends our educational engineering curriculum into cloud infrastructure modeling, cloud database architecture and service-selection analysis.

It starts with three actual inherited projects rather than reconstructing their implementations.

**BankPerf**

v1.0Performance

**BankDDS**

v1.0Data systems

**BankDBRE**

v1.0Reliability

## **BankCloud v0.1**

Capacity · Elasticity · Admission · Availability · Cost

Deterministic simulator

Cloud reference source

The inherited archives are preserved and inspected. They are not directly invoked by the cloud capacity simulator in this version.

### **9.2 Actual inherited archive inspection**

All three original archives were available in the execution environment.

| Archive       | Actual archived entries | Integrity |
| ------------- | ----------------------- | --------- |
| BankPerf v1.0 | 210                     | Passed    |
| BankDDS v1.0  | 57                      | Passed    |
| BankDBRE v1.0 | 26                      | Passed    |
| Total         | **293**                 | Passed    |

The original archives were copied unchanged into BankCloud's `inherited` directory, checked for ZIP integrity and recorded with SHA-256 hashes.

The SHA-256 values provide reproducible archive identity checks. They do not establish that the original implementations are production-safe.

### **9.3 Inherited implementation boundaries**

| Project  | Relevant existing implementation                           | Preserved limitation                      |
| -------- | ---------------------------------------------------------- | ----------------------------------------- |
| BankPerf | Actual local banking workload and performance measurements | No verified managed or cloud deployment   |
| BankDDS  | Local financial authority, CDC, cache and broker           | Controlled single writer and local SQLite |
| BankDBRE | Reliability workflows, recovery models and local ledger    | No production failover adapters           |

Actual inspection of the BankPerf `bank_worker.py` confirms that the financial workload uses a temporary local database, duplicate operation replay, rollback validation and final reconciliation.

The BankDBRE README explicitly documents its trusted-caller assumptions, local SQLite orchestration and absence of production distributed locks and failover adapters.

### **9.4 Actual environment capability detection**

| Tool                  | Status    |
| --------------------- | --------- |
| Python                | Available |
| Azure CLI             | Not found |
| Terraform             | Not found |
| Bicep CLI             | Not found |
| .NET SDK              | Not found |
| Docker                | Not found |
| Podman                | Not found |
| Kubernetes CLI        | Not found |
| PostgreSQL client     | Not found |
| SQL Server client     | Not found |
| MySQL client          | Not found |
| Redis server          | Not found |
| Linux perf executable | Not found |

Consequently, BankCloud v0.1 executes deterministic Python simulations and inherited local tests where possible.

No Azure subscription was accessed, no cloud resources were provisioned and no billable deployment was performed.

### **9.5 Actual BankCloud package**

## **BankCloud v0.1**

Cloud database service-model laboratory

Download BankCloud v0.1 source code

New regression tests

# **15/15**

Controlled simulation cases

# **4**

Inherited archives preserved

# **3/3**

Cloud deployments

# **0**

### **9.6 Actual source structure**

```plaintext
bankcloud_v01/
├── cloud.py
├── test_cloud.py
├── report.json
├── regression.txt
├── manifest.json
├── README.md
├── Connectivity.cs
├── infra/
│   └── network.bicep
├── inherited/
│   ├── bankperf_v1.zip
│   ├── bankdds_v1.zip
│   └── bankdbre_v1.zip
├── bankperf_v1-regression.txt
├── bankdds_v1-regression.txt
└── bankdbre_v1-regression.txt
```

The BankPerf regression log is partial because the rerun was interrupted by the execution environment's timeout. The other two inherited regression suites completed.

### **9.7 Simulator architecture**

Deterministic arrivalscheduleBounded admission queueCapacity evaluatorProvisioned or elasticcomputeIOPS limitConnection limitLog throughput limitStorage capacityExplicit outage scheduleCompleted operationsRejected operationsPending backlogScaling controllerStructured reportCost accounting

This is a deterministic, one-second discrete-time model. It is not a reproduction of any proprietary Azure autoscaling implementation.

### **9.8 Actual configuration contract**

The implementation uses an immutable Python dataclass.

```python
from dataclasses import dataclass

@dataclass(frozen=True)
class Config:
    minimum: int = 2
    maximum: int = 2
    delay: int = 3
    queue: int = 200

    cpu_ms: float = 10

    iops: int = 800
    io_per_op: int = 2

    connections: int = 20
    hold_ms: float = 40

    storage_gib: int = 100
    used_gib: int = 50

    log_bytes_s: int = 1_000_000
    log_per_op: int = 1000

    network_ms: float = 5

    core_hour: float = 0.2
    storage_month: float = 0.1

    availability: float = 0.999
```

The numeric values are deliberately hypothetical.

The actual class also validates integer bounds, finite numeric inputs, positive service demands, minimum/maximum compute ordering and availability range.

### **9.9 Actual capacity evaluator**

```python
def capacity(c, cores):
    return min(
        int(cores * 1000 / c.cpu_ms),

        c.iops // c.io_per_op,

        int(
            c.connections * 1000
            / c.hold_ms
        ),

        c.log_bytes_s // c.log_per_op

    ) if c.used_gib <= c.storage_gib else 0
```

For the default configuration:

| Resource                                 | Capacity           |
| ---------------------------------------- | ------------------ |
| Two effective CPU cores                  | 200 operations/s   |
| 800 IOPS, two I/O operations per request | 400 operations/s   |
| 20 connections, 40 ms holding time       | 500 operations/s   |
| Log throughput                           | 1,000 operations/s |

Therefore:

\\[ X\_{max}=\min(200,400,500,1000)=200/s \\]

With four cores:

\\[ X\_{max}=\min(400,400,500,1000)=400/s \\]

The storage-space check is intentionally simplified. If modeled used space exceeds configured capacity, the simulator blocks all operations. Real database engines may distinguish reads, writes, maintenance and space-recovery operations.

### **9.10 Actual elasticity controller**

The simulator calculates a target compute capacity from incoming demand and queued work.

```python
target = max(
    c.minimum,
    min(
        c.maximum,
        math.ceil(
            (a + len(q))
            * c.cpu_ms / 1000
        )
    )
)
```

Scaling is scheduled rather than applied immediately:

```python
if target != cores and pending is None:
    pending = (
        t + c.delay,
        target
    )
```

At the beginning of a subsequent simulation interval:

```python
if pending and t >= pending[0]:
    cores = pending[1]
    pending = None
```

The controller permits only one outstanding scaling action.

It does not implement a real provider's hysteresis, cooldown, memory-based scaling, billing rules or predictive algorithms.

### **9.11 Actual bounded admission**

```python
admitted = min(
    a,
    c.queue - len(q)
)

rejected += a - admitted

q.extend([t] * admitted)
```

The queue records the arrival interval for every admitted operation.

Admission occurs before processing within each simulation tick. Therefore, the queue bound includes work that may be processed during that same tick.

### **9.12 Actual processing and outage injection**

```python
n = min(
    len(q),
    0 if t in outages
    else capacity(c, cores)
)

for _ in range(n):
    age = t - q.popleft()

    hist[age] = hist.get(age, 0) + 1

done += n
```

During an injected outage interval, service capacity becomes zero.

Compute accounting continues because the model assumes allocated resources are still billed.

### **9.13 Conservation invariant**

For every simulation:

\\[ N\_{offered}= N\_{completed}+N\_{rejected}+N\_{pending} \\]

The actual implementation checks:

```python
assert sum(arrivals) == (
    done + rejected + len(q)
)
```

This establishes operation-count conservation in the simulator.

It does not establish double-entry financial correctness because these are abstract operations rather than executed banking transactions.

The check currently uses `assert`; a future version should use an explicit exception so that validation remains active under `python -O`.

### **9.14 Actual cost accounting**

```python
cost = (
    core_seconds
    * c.core_hour / 3600

    + c.storage_gib
    * c.storage_month
    * len(arrivals)
    / (730 * 3600)
)
```

The simulator calculates:

- Allocated core-seconds.
- Prorated storage cost.
- Total modeled cost.
- Cost per completed operation.

The model does not include actual cloud billing, backup charges, network transfer, replicas or license fees.

### **9.15 Actual latency approximation**

The simulator records queue age in whole seconds.

```python
return (age + 1) * 1000 + c.network_ms
```

This is a bucket-end latency estimate.

For an operation completed during its arrival tick, the estimate is 1,005 ms under the default network configuration.

It does not mean that the modeled 10 ms CPU operation actually took one second.

The one-second resolution is suitable for coarse capacity and backlog analysis but not accurate database tail-latency benchmarking.

## **10. Controlled cloud service-model experiments**

### **10.1 Actual workload definition**

All four simulation cases use the same deterministic arrival schedule.

| Interval | Arrival rate | Duration | Offered operations |
| -------- | ------------ | -------- | ------------------ |
| Normal   | 50/s         | 10 s     | 500                |
| Burst    | 350/s        | 20 s     | 7,000              |
| Recovery | 50/s         | 20 s     | 1,000              |
| Total    | —            | 50 s     | **8,500**          |

### **10.2 Experiment configurations**

| Case            | Compute range | IOPS | Queue capacity | Outage        |
| --------------- | ------------- | ---- | -------------- | ------------- |
| A — Fixed       | 2 cores       | 800  | 500            | None          |
| B — Elastic     | 2–4 cores     | 800  | 500            | None          |
| C — I/O limited | 2–4 cores     | 200  | 500            | None          |
| D — Outage      | 2–4 cores     | 800  | 500            | Three seconds |

All elastic cases have a modeled scaling delay of three seconds.

The outage occurs during the burst, at simulation ticks 15, 16 and 17.

### **10.3 Actual executed simulation results**

Total modeled offered operations

# **34,000**

Total modeled completions

# **25,150**

Total modeled rejections

# **8,850**

Final pending operations

# **0**

Actual outputs from executed deterministic simulations, not real cloud database transactions.

| Case        | Completed | Rejected | Pending | Goodput |
| ----------- | --------- | -------- | ------- | ------- |
| Fixed       | 5,800     | 2,700    | 0       | 116/s   |
| Elastic     | 8,200     | 300      | 0       | 164/s   |
| I/O limited | 3,900     | 4,600    | 0       | 78/s    |
| Outage      | 7,250     | 1,250    | 0       | 145/s   |

### **Modeled admission and completion outcomes**

Fixed

68.2% completed

5,800 completed2,700 rejected

Elastic

96.5% completed

8,200 completed300 rejected

I/O limited

45.9% completed

3,900 completed4,600 rejected

Outage

85.3% completed

7,250 completed1,250 rejected

### **10.4 Case A — Fixed compute**

The fixed two-core configuration is CPU-limited at 200 operations/s.

During the 350/s burst:

\\[ ExcessDemand=350-200=150/s \\]

The bounded queue absorbs part of this demand and rejects the remainder.

Actual simulated rejection rate:

\\[ \frac{2700}{8500}=31.76\\% \\]

The model protects the configured queue bound but cannot satisfy all offered demand.

### **10.5 Case B — Elastic compute**

The elastic controller increases compute capacity within its configured two-to-four-core range.

Actual modeled goodput improvement:

\\[ \frac{164}{116}-1=41.38\\% \\]

Actual modeled rejection reduction:

\\[ 1-\frac{300}{2700}=88.89\\% \\]

Elasticity improves completion capacity but does not eliminate the scaling-delay exposure.

### **10.6 Case C — I/O-limited elastic compute**

The IOPS budget is reduced to 200, with two I/O operations required per completed operation.

\\[ X\_{IOPS}=\frac{200}{2}=100/s \\]

Even four compute cores cannot overcome this storage bottleneck.

The controller continues to respond to CPU-equivalent demand because it is not bottleneck-aware.

This produces a particularly important cloud engineering result:

**Autoscaling the wrong resource can increase cost while leaving the actual bottleneck unresolved.**

### **10.7 Case D — Temporary service outage**

The elastic configuration experiences three explicitly injected unavailable intervals.

The observed fraction of available simulation intervals is:

\\[ A\_{observed}=\frac{47}{50}=94\\% \\]

This is an intentionally exaggerated short-window outage experiment, not an annual availability estimate.

The configuration's separate 99.9% availability assumption is descriptive metadata. It does not generate stochastic failures or influence the outage schedule.

### **10.8 Actual modeled compute consumption**

04080120160FixedElasticI/O limitedOutage

| Case        | Core-seconds | Change versus fixed |
| ----------- | ------------ | ------------------- |
| Fixed       | 100          | —                   |
| Elastic     | 140          | +40%                |
| I/O limited | 149          | +49%                |
| Outage      | 140          | +40%                |

The I/O-limited case consumes the most compute capacity despite completing the fewest operations.

### **10.9 Actual modeled cost efficiency**

The fictional compute rate is 0.20 currency units per core-hour, and storage is 0.10 per GiB-month.

| Case        | Total modeled cost | Cost per million completions |
| ----------- | ------------------ | ---------------------------- |
| Fixed       | 0.005746           | 0.991                        |
| Elastic     | 0.007968           | 0.972                        |
| I/O limited | 0.008468           | 2.171                        |
| Outage      | 0.007968           | 1.099                        |

00.61.21.82.4FixedElasticI/O limitedOutage

The elastic case costs more in total but completes enough additional operations to achieve slightly better modeled unit economics.

The I/O-limited case has approximately 2.19 times the fixed case's cost per completion.

These results are derived from the executed simulation and fictional pricing assumptions, not measured Azure charges.

### **10.10 Actual bucket-end latency estimates**

| Case        | Modeled p99 bucket-end latency |
| ----------- | ------------------------------ |
| Fixed       | 3,005 ms                       |
| Elastic     | 3,005 ms                       |
| I/O limited | 5,005 ms                       |
| Outage      | 4,005 ms                       |

These values describe the simulator's coarse queue-age distribution for completed operations.

They exclude rejected operations and must not be interpreted as actual SQL query latency or Azure database p99.

### **10.11 Cloud engineering interpretation**

Elastic goodput improvement

# **+41.4%**

Elastic rejection reduction

# **88.9%**

I/O-limited compute consumption

# **+49%**

Versus fixed compute

I/O-limited goodput

# **−32.8%**

Versus fixed compute

Deterministic service-model simulation results.

The correct engineering response to an overloaded cloud database is to identify the limiting resource before increasing capacity.

## **11. C#/.NET cloud database connectivity and resilience**

### **11.1 Cloud application connectivity architecture**

ASP.NET Core paymentserviceBounded admissionApplication deadlineEF Core or ADO.NETConnection poolManaged identityauthenticationTLS and private networkingCloud database endpointDatabase computeDurable storageOpenTelemetryDiagnostics

Lessons 63–68 remain particularly relevant to cloud database connectivity.

Cloud-managed database infrastructure does not remove CLR allocation, thread-pool starvation, inefficient EF Core queries, connection leaks or excessive transaction holding time.

### **11.2 Passwordless SQL connection configuration**

Representative connection string:

```plaintext
Server=tcp:bank-sql.database.windows.net,1433;
Database=Banking;
Authentication=Active Directory Managed Identity;
Encrypt=True;
TrustServerCertificate=False;
Connect Timeout=5;
ConnectRetryCount=0;
```

The application must run in an environment with the appropriate managed identity and database authorization.

Avoid storing database passwords or access tokens directly in application source code.

### **11.3 Actual BankCloud connectivity reference source**

The package contains `Connectivity.cs`, which implements a bounded, read-only connectivity probe using Microsoft.Data.SqlClient.

```csharp
using System;
using System.Threading;
using System.Threading.Tasks;
using Microsoft.Data.SqlClient;

public static class Connectivity
{
    public static async Task<int> Probe(
        string host,
        string database,
        CancellationToken ct)
    {
        var b = new SqlConnectionStringBuilder
        {
            DataSource = host,
            InitialCatalog = database,

            Authentication =
                SqlAuthenticationMethod
                    .ActiveDirectoryManagedIdentity,

            TrustServerCertificate = false,
            ConnectTimeout = 5,
            ConnectRetryCount = 0
        };

        b["Encrypt"] = "True";

        using var deadline =
            CancellationTokenSource
                .CreateLinkedTokenSource(ct);

        deadline.CancelAfter(
            TimeSpan.FromSeconds(15));

        for (int attempt = 0; ; attempt++)
        {
            try
            {
                await using var c =
                    new SqlConnection(
                        b.ConnectionString);

                await c.OpenAsync(
                    deadline.Token);

                using var cmd =
                    c.CreateCommand();

                cmd.CommandText = "SELECT 1";
                cmd.CommandTimeout = 3;

                return Convert.ToInt32(
                    await cmd.ExecuteScalarAsync(
                        deadline.Token));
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
}
```

Implementation characteristics:

| Property                        | Behavior                       |
| ------------------------------- | ------------------------------ |
| Authentication                  | Managed identity               |
| Encryption                      | Enabled                        |
| Certificate validation          | Enabled                        |
| Connection timeout              | Five seconds                   |
| Application cancellation budget | Fifteen seconds                |
| Command timeout                 | Three seconds                  |
| Maximum application attempts    | Three                          |
| Probe                           | Read-only `SELECT 1`           |
| Retry policy                    | Two selected SQL error numbers |

The source has not been compiled or executed. It is a reference file requiring a compatible project and Microsoft.Data.SqlClient dependency.

The cancellation budget is cooperative and should not be interpreted as proof of a strict wall-clock deadline under every provider or operating-system failure.

### **11.4 Cloud retry amplification**

Suppose three application layers each permit three attempts.

\\[ Attempts\_{worst}=3^3=27 \\]

A single logical payment can generate up to 27 downstream attempts if retry policies multiply independently.

At 1,000 logical requests/s:

\\[ AttemptRate=27000/s \\]

Retries can convert a partial outage into complete resource exhaustion.

### **11.5 Retry ownership**

Logical operationOverall deadlineSingle retry ownerDatabase attemptOutcomeReturn resultCheck remaining budgetBounded backoffResolve durable identityReturn classified failureSuccessSafe transient failureUnknown commit outcomePermanent failure

The read-only connectivity probe can safely retry selected transient errors.

Financial writes require a different contract.

### **11.6 Durable financial operation interface**

The following standalone C# reference illustrates the boundary between cloud connectivity and financial correctness.

```csharp
public sealed record PaymentCommand(
    string OperationId,
    string SourceAccount,
    string DestinationAccount,
    long AmountMinorUnits);

public sealed record PaymentOutcome(
    string OperationId,
    long CommitPosition,
    bool PreviouslyCommitted);

public interface IPaymentAuthority
{
    Task<PaymentOutcome> ExecuteAsync(
        PaymentCommand command,
        CancellationToken cancellationToken);

    Task<PaymentOutcome?> ResolveAsync(
        string operationId,
        CancellationToken cancellationToken);
}
```

A cloud database migration should preserve the durable operation identity contract from BankDDS and BankPerf.

### **11.7 Unknown commit outcome**

Cloud databasePayment serviceCloud databasePayment serviceExecute operation P123Commit transactionConnection interruptedOutcome unknownResolve operation P123Existing committed result

A missing record during resolution is not necessarily proof of rollback if the original execution may still be in progress.

A safe design needs appropriate transaction isolation, durable uniqueness and a defined resolution protocol.

### **11.8 Connection pool sizing in cloud environments**

Consider an application deployed with 20 replicas, each configured with a maximum pool size of 100.

\\[ P\_{potential}=20(100)=2000 \\]

If the application scales to 50 replicas:

\\[ P\_{potential}=50(100)=5000 \\]

Application autoscaling can amplify database connection demand even when database throughput remains unchanged.

A system-wide connection budget is therefore preferable to independently selecting a large pool maximum for every application replica.

## **12. Infrastructure as Code and deployment engineering**

### **12.1 Infrastructure as Code fundamentals**

Infrastructure as Code represents infrastructure configuration in version-controlled source files.

Common approaches include:

| Technology    | Model                                            |
| ------------- | ------------------------------------------------ |
| ARM templates | Azure declarative resource definitions           |
| Bicep         | Azure-native declarative language                |
| Terraform     | Provider-based infrastructure management         |
| Azure CLI     | Imperative commands and deployment orchestration |
| Azure Policy  | Governance and configuration enforcement         |

A banking cloud platform should treat infrastructure changes with the same review, testing and approval discipline as application changes.

### **12.2 Actual BankCloud Bicep reference**

The package includes `infra/network.bicep`.

```bicep
param location string = resourceGroup().location
param name string = 'bankcloud-lab'

resource vnet 'Microsoft.Network/virtualNetworks@2023-09-01' = {
  name: name
  location: location

  properties: {
    addressSpace: {
      addressPrefixes: [
        '10.40.0.0/16'
      ]
    }

    subnets: [
      {
        name: 'app'
        properties: {
          addressPrefix: '10.40.1.0/24'
        }
      }
      {
        name: 'private-endpoints'
        properties: {
          addressPrefix: '10.40.2.0/24'
        }
      }
    ]
  }
}

output vnetId string = vnet.id
```

This template defines a virtual network and two subnets.

**Virtual network — 10.40.0.0/16**

**Application subnet**

10.40.1.0/24

**Private endpoint subnet**

10.40.2.0/24

**Future managed database**

Not provisioned by this template

The actual template does not provision a database, private endpoint, private DNS zone, NSG or managed identity.

It was not compiled because the Bicep tooling was unavailable.

### **12.3 Azure CLI validation workflow**

On an authorized Azure development environment, begin with local tool inspection:

```bash
az version

az bicep version

az bicep build \
  --file infra/network.bicep
```

The following commands require an authenticated Azure context:

```bash
az account show

az group show \
  --name rg-bankcloud-lab
```

A deployment preview can then be requested:

```bash
az deployment group what-if \
  --resource-group rg-bankcloud-lab \
  --template-file infra/network.bicep
```

`what-if` is a preview rather than a resource deployment, but it requires appropriate Azure permissions and communicates with Azure management services.

None of these Azure commands were executed in the current environment.

### **12.4 Proposed infrastructure deployment sequence**

Approved subscription andregionResource group and policyVirtual network and subnetsManaged identityPrivate DNSDatabase servicePrivate endpointDatabase authorizationConnectivity validationBackup and HA validationPerformance workloadSecurity and cost review

Actual provisioning is deferred until an authorized cloud environment is available.

### **12.5 Cloud governance controls**

| Governance requirement     | Engineering control                      |
| -------------------------- | ---------------------------------------- |
| Approved regions           | Azure Policy and deployment review       |
| Data residency             | Region and replication configuration     |
| Public access restrictions | Network policy and private connectivity  |
| Identity                   | Managed identities and least privilege   |
| Encryption                 | Service and key-management configuration |
| Cost attribution           | Resource tags and billing analysis       |
| Configuration drift        | IaC state and periodic review            |
| Recovery                   | Backup policy and restore validation     |
| Auditability               | Activity logs and database audit records |

### **12.6 Terraform comparison**

Terraform introduces an additional infrastructure state-management concern.

A production Terraform workflow must protect state storage, access permissions, concurrency locks and sensitive outputs.

```plaintext
Infrastructure source
        ↓
Terraform configuration validation
        ↓
Provider planning
        ↓
Reviewed execution plan
        ↓
Authorized apply
        ↓
State and drift monitoring
```

A Terraform plan is not proof that the deployed infrastructure will meet database performance or financial correctness requirements.

## **13. Enterprise banking cloud architecture**

### **13.1 Reference banking data platform**

Mobile and internet bankingAPI gatewayPayment serviceCustomer inquiry serviceRelational financial authorityManaged RedisTransactional outboxAzure Service BusSettlement workflowReconciliationCDC and event ingestionEvent HubsData Lake StorageDatabricks or FabricFraud analytics and reportingEntra ID and privatenetworkingAzure Monitor andOpenTelemetrySecurityObservability

This is a proposed target architecture. BankCloud v0.1 has not deployed these services.

### **13.2 Workload-to-service decision matrix**

| Banking domain           | Candidate service                     | Primary requirement               |
| ------------------------ | ------------------------------------- | --------------------------------- |
| Core banking             | SQL MI, SQL Database or SQL Server VM | Financial transaction correctness |
| Payment authority        | Managed relational database           | Atomic postings and idempotency   |
| Customer reference       | Azure SQL or PostgreSQL               | Relational integrity              |
| Customer read projection | Cosmos DB where suitable              | Partitioned read scalability      |
| Session state            | Azure Managed Redis                   | Low-latency ephemeral access      |
| Settlement workflow      | Azure Service Bus                     | Durable business messaging        |
| CDC ingestion            | Event Hubs                            | High-volume partitioned streams   |
| Historical records       | Blob Storage / ADLS                   | Durable storage and retention     |
| Fraud analytics          | Databricks or Fabric                  | Large-scale analytical processing |
| Operational telemetry    | Azure Monitor                         | Diagnostics and alerting          |

The appropriate financial authority depends on transaction scope, consistency requirements, operational maturity and migration constraints.

### **13.3 Scenario A — Core banking migration**

Consider an existing SQL Server installation with:

- Instance-level SQL Server Agent jobs.
- Cross-database transactions.
- Stored procedures.
- Legacy authentication.
- Large transaction-history tables.
- Strict recovery requirements.

The initial evaluation should compare Managed Instance and SQL Server on Azure VMs before assuming that Azure SQL Database is a drop-in replacement.

| Migration dimension   | Required investigation                   |
| --------------------- | ---------------------------------------- |
| Feature compatibility | SQL language and instance dependencies   |
| Authentication        | Identity migration                       |
| Database dependencies | Cross-database behavior                  |
| Performance           | Baseline execution plans and waits       |
| Storage               | IOPS, log and throughput limits          |
| Availability          | Required failover topology               |
| Recovery              | Restore duration and data-loss exposure  |
| Cost                  | Licensing, compute, storage and replicas |

### **13.4 Scenario B — Payment authority**

The authoritative payment database must preserve the financial contract established in BankDDS:

\\[ \sum\_{e\in Entries(t)}Amount(e)=0 \\]

Additionally:

\\[ Count(CommittedOperationId)\le1 \\]

A cloud migration must verify that durable identity, postings and journal state remain atomically consistent.

Moving the database to a managed service does not automatically provide application-level idempotency.

### **13.5 Scenario C — Cache outage**

Suppose a banking inquiry service processes 20,000 requests/s with a 98% cache hit ratio.

Normal database fallback:

\\[ 20000(1-0.98)=400/s \\]

During complete cache failure:

\\[ 20000/s \\]

Database demand amplification:

\\[ \frac{20000}{400}=50 \\]

A serverless or elastic database cannot necessarily scale quickly enough to absorb this fiftyfold demand increase.

The architecture should combine bounded fallback, admission control, request coalescing and appropriate stale-read policies.

### **13.6 Scenario D — Regional disaster recovery**

Secondary regionPrimary regionStandby applicationDR databaseRecovery messagingPrimary applicationPrimary financial databasePrimary messagingGlobal routingReconciliationGeo-replicationControlled failover

Regional recovery requires more than database promotion.

Application routing, identity, DNS, secrets, message checkpoints, durable operation resolution and financial reconciliation must all be considered.

### **13.7 Scenario E — Singapore banking data residency**

For a Singapore banking deployment, relevant architectural considerations include:

| Concern                | Required evaluation                                |
| ---------------------- | -------------------------------------------------- |
| Primary data location  | Approved region and service availability           |
| Backup location        | Actual backup redundancy and geography             |
| DR replicas            | Permitted cross-border replication                 |
| Telemetry              | Sensitive information and ingestion location       |
| Encryption keys        | Key ownership and recovery                         |
| Outsourcing            | Applicable contractual and regulatory requirements |
| Audit evidence         | Access, change and recovery records                |
| Operational resilience | Tested recovery and dependency management          |

Data residency is not determined solely by the primary database region.

Backup copies, telemetry, support processes, disaster recovery and analytical pipelines can introduce additional data-processing locations.

Specific MAS and Singapore PDPA compliance obligations require current regulatory and organizational review; this lesson does not establish legal or regulatory compliance.

### **13.8 Scenario F — Cloud migration performance regression**

Suppose an on-premises payment service has:

| Metric                  | On-premises | Cloud candidate |
| ----------------------- | ----------- | --------------- |
| SQL execution           | 20 ms       | 15 ms           |
| Sequential SQL commands | 10          | 10              |
| RTT per command         | 0.2 ms      | 3 ms            |
| Modeled total           | 22 ms       | 45 ms           |

Although SQL execution improved, end-to-end latency more than doubled.

A set-based redesign reducing ten commands to two could substantially reduce the network contribution.

This illustrates why database migration must be evaluated at the application boundary rather than solely through isolated query benchmarks.

## **14. Practical laboratories and actual regression evidence**

### **14.1 Lab A — Reproduce BankCloud**

Download and extract the BankCloud v0.1 package.

```bash
unzip bankcloud_v01.zip -d bankcloud_v01

cd bankcloud_v01

python -m unittest -v

python cloud.py > local-report.json
```

The Python implementation uses the standard library.

No cloud account or external service is required.

### **14.2 Lab B — Compare fixed and elastic capacity**

```python
from cloud import Config, simulate

arrivals = (
    [50] * 10
    + [350] * 20
    + [50] * 20
)

fixed = simulate(
    Config(
        minimum=2,
        maximum=2,
        queue=500
    ),
    arrivals
)

elastic = simulate(
    Config(
        minimum=2,
        maximum=4,
        delay=3,
        queue=500
    ),
    arrivals
)

for result in (fixed, elastic):
    print(
        "Completed:", result["completed"],
        "Rejected:", result["rejected"],
        "Goodput:", result["goodput"],
        "Cost:", result["cost"]
    )
```

Expected deterministic results:

```plaintext
Fixed:
Completed: 5800
Rejected: 2700
Goodput: 116.0

Elastic:
Completed: 8200
Rejected: 300
Goodput: 164.0
```

These cases were executed during implementation.

### **14.3 Lab C — Investigate scaling delay**

```python
from cloud import Config, simulate

arrivals = [50] * 10 + [350] * 20 + [50] * 20

for delay in (1, 3, 5, 10, 20):
    result = simulate(
        Config(
            maximum=4,
            delay=delay,
            queue=500
        ),
        arrivals
    )

    print(
        delay,
        result["completed"],
        result["rejected"],
        result["core_seconds"],
        result["cost"]
    )
```

This is a proposed follow-up experiment. Only the three-second scaling-delay policy was used in the recorded four-case comparison.

### **14.4 Lab D — Identify storage bottlenecks**

```python
from cloud import Config, capacity

for cores in (2, 4, 8, 16):
    config = Config(
        maximum=16,
        iops=200,
        io_per_op=2
    )

    print(
        "Cores:", cores,
        "Capacity:", capacity(config, cores)
    )
```

The analytical expected capacity is 100 operations/s for every listed compute size.

The storage IOPS boundary prevents additional CPU capacity from increasing modeled throughput.

### **14.5 Lab E — Interactive service capacity simulator**

The following educational calculator illustrates backlog, scaling delay and resource saturation. It uses a simplified version of the BankCloud queue model.

iframe

The default interactive parameters reproduce the elastic case's admission, completion and core-second counts.

### **14.6 Lab F — Inspect raw simulation evidence**

```python
import json

with open("report.json") as f:
    report = json.load(f)

case = report["cases"]["elastic"]

for row in case["rows"]:
    print(
        row["t"],
        row["cores"],
        row["capacity"],
        row["completed"],
        row["queued"],
        row["rejected"]
    )
```

The report preserves every one-second interval, allowing independent inspection of scaling and queue behavior.

### **14.7 Actual new regression coverage**

| Test                | Behavior validated                     |
| ------------------- | -------------------------------------- |
| `test_bounds`       | Invalid configuration rejection        |
| `test_capacity`     | CPU capacity calculation               |
| `test_io`           | IOPS bottleneck                        |
| `test_connections`  | Connection occupancy limit             |
| `test_storage`      | Storage capacity boundary              |
| `test_log`          | Transaction-log throughput limit       |
| `test_scale`        | Delayed compute scaling                |
| `test_conservation` | Operation-count conservation           |
| `test_queue`        | Bounded admission                      |
| `test_cost`         | Cost arithmetic                        |
| `test_missing`      | Missing latency when no work completes |
| `test_outage`       | Zero processing during outage          |
| `test_availability` | Observed available interval fraction   |
| `test_arrivals`     | Invalid arrival schedule               |
| `test_determinism`  | Reproducible simulation output         |

Actual new regression execution:

```plaintext
----------------------------------------------------------------------
Ran 15 tests in 0.023s

OK
```

### **14.8 Actual inherited regression execution**

All three inherited archives were extracted into separate temporary directories and their regression suites were started.

| Project        | Previous verified suite | Current execution       |
| -------------- | ----------------------- | ----------------------- |
| BankDBRE v1.0  | 122 tests               | 122 passed              |
| BankDDS v1.0   | 207 tests               | 207 passed              |
| BankPerf v1.0  | 176 tests               | Interrupted; incomplete |
| BankCloud v0.1 | New                     | 15 passed               |

BankDBRE:

```plaintext
----------------------------------------------------------------------
Ran 122 tests in 2.190s

OK
```

BankDDS:

```plaintext
----------------------------------------------------------------------
Ran 207 tests in 13.807s

OK
```

BankCloud

15/15

BankDBRE

122/122

BankDDS

207/207

BankPerf

Incomplete rerun

# **344 successful test executions**

Three completed suites in this lesson. The interrupted BankPerf suite is excluded.

The BankPerf rerun encountered execution timeout, and its partial output also contains unclosed SQLite connection resource warnings.

Those warnings and the interrupted run require further investigation. The previous Lesson 74 success is historical evidence, not a substitute for a completed current regression.

### **14.9 Downloadable execution evidence**

| Evidence                       | File                       |
| ------------------------------ | -------------------------- |
| Complete project               | bankcloud_v01.zip          |
| Actual simulation measurements | report.json                |
| New regression results         | regression.txt             |
| BankDDS regression             | bankdds_v1-regression.txt  |
| BankDBRE regression            | bankdbre_v1-regression.txt |
| Partial BankPerf regression    | bankperf_v1-regression.txt |
| Inherited archive hashes       | manifest.json              |
| Reproduction instructions      | README.md                  |

## **15. Production readiness, engineering decisions and technical debt**

### **15.1 Cloud database performance runbook**

Detect databaseperformance degradationValidate financial correctnessCheck workload anddeployment changesInspect database CPU andwaitsInspect IOPS and storagethroughputInspect transaction-logthroughputInspect connections andblockingInspect network andapplication tracesIdentify limiting resourceResource saturation?Optimize demand or scalecorrect resourceInvestigate execution plansand contentionValidate latency goodput andcostYesNo

### **15.2 Cloud monitoring correlation matrix**

| Symptom                  | Investigation                               |
| ------------------------ | ------------------------------------------- |
| High database CPU        | Query plans, execution count and CPU demand |
| Low CPU but high latency | Locks, storage, network and pool waits      |
| High storage utilization | I/O demand and physical access patterns     |
| High log utilization     | Write amplification and transaction size    |
| Connection failures      | Authentication, DNS, routing and quotas     |
| Increased replica lag    | Log generation and replication capacity     |
| Scaling does not help    | Non-compute bottleneck                      |
| Unexpected cost increase | Scaling history and billing dimensions      |
| Poor serverless latency  | Resume and scaling behavior                 |
| High application p99     | Critical-path traces and dependency latency |

### **15.3 Architecture decision records**

| ADR           | Decision                                                   |
| ------------- | ---------------------------------------------------------- |
| ADR-CLOUD-001 | Begin BankCloud as a separate Phase 06 project             |
| ADR-CLOUD-002 | Preserve the actual three inherited archives               |
| ADR-CLOUD-003 | Record archive SHA-256 identities                          |
| ADR-CLOUD-004 | Execute inherited suites in isolated directories           |
| ADR-CLOUD-005 | Do not provision unauthorized cloud resources              |
| ADR-CLOUD-006 | Use a deterministic standard-library simulator             |
| ADR-CLOUD-007 | Model multiple independent resource limits                 |
| ADR-CLOUD-008 | Bound queue capacity and workload size                     |
| ADR-CLOUD-009 | Model scaling as delayed control                           |
| ADR-CLOUD-010 | Preserve completed, rejected and pending counts            |
| ADR-CLOUD-011 | Use explicit outage injection                              |
| ADR-CLOUD-012 | Keep assumed availability separate from observed intervals |
| ADR-CLOUD-013 | Use fictional cost rates                                   |
| ADR-CLOUD-014 | Report coarse latency estimates explicitly                 |
| ADR-CLOUD-015 | Use managed identity in connectivity reference             |
| ADR-CLOUD-016 | Retry only the read-only probe                             |
| ADR-CLOUD-017 | Start IaC with a limited network template                  |
| ADR-CLOUD-018 | Preserve incomplete regression evidence                    |
| ADR-CLOUD-019 | Separate simulation from cloud measurements                |

### **15.4 Risk register**

| Risk                            | Severity | Required mitigation                         |
| ------------------------------- | -------- | ------------------------------------------- |
| Incorrect financial transaction | Critical | Durable identity and atomic postings        |
| Unauthorized cloud deployment   | Critical | Explicit approval and least privilege       |
| Public database exposure        | Critical | Private networking and public access policy |
| Excessive permissions           | High     | Database roles and Azure RBAC               |
| Regional data loss              | High     | Tested DR and reconciliation                |
| Unexpected cloud charges        | High     | Budgets, alerts and reviewed deployments    |
| Autoscaling wrong resource      | High     | Bottleneck-aware capacity engineering       |
| Retry storm                     | High     | Central retry ownership and admission       |
| Cloud SKU mismatch              | High     | Representative workload validation          |
| Stale service-limit assumptions | High     | Current official documentation              |
| Managed code unverified         | High     | Build and integration testing               |
| Incomplete inherited regression | High     | Isolated rerun and investigation            |
| Coarse simulation latency       | Medium   | Higher-resolution event model               |

### **15.5 BankCloud technical debt**

| ID           | Outstanding work                                                      |
| ------------ | --------------------------------------------------------------------- |
| CLOUD-TD-001 | Complete the interrupted BankPerf regression                          |
| CLOUD-TD-002 | Investigate inherited SQLite connection warnings                      |
| CLOUD-TD-003 | Integrate actual inherited financial workloads into cloud experiments |
| CLOUD-TD-004 | Build and execute managed connectivity source                         |
| CLOUD-TD-005 | Pin and verify managed package dependencies                           |
| CLOUD-TD-006 | Compile and validate Bicep                                            |
| CLOUD-TD-007 | Extend IaC to private endpoints, DNS and database resources           |
| CLOUD-TD-008 | Validate actual Azure authentication                                  |
| CLOUD-TD-009 | Implement sub-second discrete-event simulation                        |
| CLOUD-TD-010 | Add bottleneck-aware scaling                                          |
| CLOUD-TD-011 | Add scaling cooldown and hysteresis                                   |
| CLOUD-TD-012 | Model storage throughput separately from IOPS                         |
| CLOUD-TD-013 | Add network bandwidth constraints                                     |
| CLOUD-TD-014 | Model memory pressure and cache effects                               |
| CLOUD-TD-015 | Implement realistic storage growth                                    |
| CLOUD-TD-016 | Add stochastic workload and failure models                            |
| CLOUD-TD-017 | Implement availability composition in the simulator                   |
| CLOUD-TD-018 | Add actual service pricing inputs when verified                       |
| CLOUD-TD-019 | Replace assertion-only conservation validation                        |
| CLOUD-TD-020 | Add complete managed deadline and cancellation tests                  |
| CLOUD-TD-021 | Validate cloud-specific database recovery                             |
| CLOUD-TD-022 | Implement actual telemetry collection                                 |
| CLOUD-TD-023 | Validate current regional service and SKU availability                |
| CLOUD-TD-024 | Complete provider-specific compatibility investigations               |

### **15.6 Explicit implementation limitations**

The current project is intentionally a foundation for the remaining Phase 06 lessons.

| Area                                   | Actual status                      |
| -------------------------------------- | ---------------------------------- |
| Inherited archive preservation         | Verified                           |
| BankDDS and BankDBRE regression        | Completed                          |
| BankPerf regression                    | Incomplete rerun                   |
| Cloud service-model simulation         | Executed                           |
| Real banking operations in simulation  | Not integrated                     |
| Actual Azure database measurements     | None                               |
| Actual cloud pricing                   | Not retrieved                      |
| Current provider quotas and SLA values | Not comprehensively verified       |
| Managed connectivity                   | Uncompiled reference source        |
| Bicep                                  | Uncompiled network-only template   |
| Financial resilience C# interfaces     | Educational examples               |
| Full cloud deployment                  | Not implemented                    |
| Availability simulation                | Explicit outage intervals only     |
| Latency modeling                       | One-second bucket resolution       |
| Elastic scaling                        | Simplified demand-based controller |

I selected the workload rates, compute range, queue capacity, three-second scaling delay, outage intervals and fictional cost parameters to demonstrate the engineering principles reproducibly.

The complete new regression suite passed. However, the requirement to complete every inherited regression suite remains partially unfulfilled because the BankPerf rerun was interrupted.

The lesson's official documentation verification also focused on Azure SQL Database and PostgreSQL architecture. The broader AWS, Google Cloud, networking, messaging and service-selection comparisons are architectural references rather than a fully current service-by-service compatibility audit.

## **16. References, engineering conclusions and next lesson**

### **16.1 Official technical references**

| Subject              | Reference                                                                                                                                                  |
| -------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Azure architecture   | [Azure Architecture Center](https://learn.microsoft.com/en-us/azure/architecture/?utm_source=chatgpt.com)                                                  |
| Azure SQL Database   | [Azure SQL Database overview](https://learn.microsoft.com/en-us/azure/azure-sql/database/sql-database-paas-overview?view=azuresql\&utm_source=chatgpt.com) |
| Hyperscale           | [Hyperscale service tier](https://learn.microsoft.com/azure/azure-sql/database/service-tier-hyperscale?utm_source=chatgpt.com)                             |
| Serverless           | [Azure SQL serverless compute](https://learn.microsoft.com/en-us/azure/sql-database/sql-database-serverless?utm_source=chatgpt.com)                        |
| PostgreSQL           | [PostgreSQL Flexible Server overview](https://learn.microsoft.com/azure/postgresql/flexible-server/service-overview?utm_source=chatgpt.com)                |
| PostgreSQL HA        | [High availability architecture](https://learn.microsoft.com/azure/postgresql/high-availability/concepts-high-availability?utm_source=chatgpt.com)         |
| Azure SQL MI         | [Managed Instance documentation](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/?utm_source=chatgpt.com)                               |
| Azure networking     | [Azure Virtual Network](https://learn.microsoft.com/en-us/azure/virtual-network/?utm_source=chatgpt.com)                                                   |
| Private connectivity | [Azure Private Link](https://learn.microsoft.com/en-us/azure/private-link/?utm_source=chatgpt.com)                                                         |
| Managed identities   | [Microsoft Entra managed identities](https://learn.microsoft.com/en-us/entra/identity/managed-identities-azure-resources/?utm_source=chatgpt.com)          |
| Cosmos DB            | [Azure Cosmos DB documentation](https://learn.microsoft.com/en-us/azure/cosmos-db/?utm_source=chatgpt.com)                                                 |
| Messaging            | [Azure Service Bus documentation](https://learn.microsoft.com/en-us/azure/service-bus-messaging/?utm_source=chatgpt.com)                                   |
| Event streaming      | [Azure Event Hubs documentation](https://learn.microsoft.com/en-us/azure/event-hubs/?utm_source=chatgpt.com)                                               |
| IaC                  | [Bicep documentation](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/?utm_source=chatgpt.com)                                        |
| FinOps               | [FinOps Foundation](https://www.finops.org/framework/?utm_source=chatgpt.com)                                                                              |
| AWS                  | [AWS database documentation](https://docs.aws.amazon.com/?utm_source=chatgpt.com)                                                                          |
| Google Cloud         | [Google Cloud databases](https://cloud.google.com/products/databases?utm_source=chatgpt.com)                                                               |

The linked Azure SQL and PostgreSQL overview documents were retrieved during this lesson. The remaining links are provided for further study.

### **16.2 Essential engineering principles**

| Principle                                             | Engineering implication                                |
| ----------------------------------------------------- | ------------------------------------------------------ |
| Cloud does not eliminate database internals           | Query plans, locks, WAL and indexes remain important   |
| Managed does not mean maintenance-free                | Application and data responsibilities remain           |
| Serverless does not mean unlimited capacity           | Scaling ranges and delays matter                       |
| vCores are not the only capacity boundary             | IOPS, log, connections and network can dominate        |
| Autoscaling is a control system                       | Feedback and delay affect overload behavior            |
| Availability is compositional                         | Complete application reliability matters               |
| HA is not backup                                      | Different failure scenarios require different controls |
| Private networking is not authorization               | Identity and database permissions remain necessary     |
| Lower total cost is not always better                 | Evaluate cost per validated operation                  |
| Financial correctness survives infrastructure changes | Preserve durable identity and reconciliation           |
| Simulation is not measurement                         | Validate assumptions against actual deployments        |

### **16.3 Phase 06 roadmap**

| Lesson | Topic                                        | BankCloud milestone          |
| ------ | -------------------------------------------- | ---------------------------- |
| 75     | Cloud Database Architecture & Service Models | v0.1 — Service modeling      |
| 76     | Azure SQL Performance Engineering            | v0.2 — Azure SQL             |
| 77     | Azure SQL Managed Instance & SQL Server VM   | v0.3 — Instance architecture |
| 78     | Azure PostgreSQL Engineering                 | v0.4 — PostgreSQL            |
| 79     | Azure Cosmos DB Performance                  | v0.5 — Distributed NoSQL     |
| 80     | Azure Managed Redis Engineering              | v0.6 — Cloud caching         |
| 81     | Cloud Messaging & Event Engineering          | v0.7 — Messaging             |
| 82     | Cloud Analytical Data Platforms              | v0.8 — Analytics             |
| 83     | Cloud FinOps & Capacity Engineering          | v0.9 — Cost and capacity     |
| 84     | Enterprise Azure Data Platform Capstone      | v1.0 — Integration           |

### **16.4 Curriculum progress**

Overall curriculum coverage

# **72.12%**

75 of 104 lessons

Phase 06 coverage

# **10%**

1 of 10 lessons

01 — Database Performance

20/20

02 — Database Internals

12/12

03 — Database Reliability

12/12

04 — Distributed Data Systems

14/14

05 — Application & System Performance

16/16

06 — Cloud Data Platform

1/10

07 — Financial & Banking Data

0/12

08 — Advanced Performance Masterclass

0/8

29 lessons remaining. Coverage represents lessons delivered, not verified production mastery.

# **Next lesson — Lesson 76: Azure SQL Performance Engineering**

## **Complete Lesson 76 prompt**

Start Lesson 76 — Azure SQL Performance Engineering.

Continue Phase 06 — Cloud Data Platform Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Follow our established 16-section learning standard. Teach me in full technical detail.

Include Azure SQL Database architecture, logical servers, single databases, elastic pools, database endpoints, connection routing, gateway architecture, proxy and redirect connection policies, private endpoints, Private Link, private DNS, Microsoft Entra authentication, managed identities, database authorization and secure application connectivity.

Include DTU and vCore purchasing models, General Purpose, Business Critical and Hyperscale service tiers, provisioned compute, serverless compute, autoscaling, auto-pause where supported, compute and storage separation, local and remote storage, page servers, log services, high-availability replicas, named replicas, read scale-out, storage snapshots and managed recovery.

Include Azure SQL resource governance, CPU limits, memory limits, data IOPS, storage throughput, transaction-log throughput, worker limits, session limits, connection limits, tempdb limits, resource saturation, throttling, elastic pool contention, noisy-neighbor considerations and service-specific performance boundaries.

Include Azure SQL query execution internals, SQL Server optimizer behavior, cardinality estimation, execution plans, statistics, indexing, parameter sensitivity, adaptive query processing, memory grants, parallelism, locking, blocking, isolation levels, row versioning, transaction-log behavior, checkpoint behavior and relevant differences from self-managed SQL Server.

Include Query Store, Query Performance Insight, automatic tuning, automatic plan correction, automatic index management where supported, Azure Monitor, diagnostic settings, Log Analytics, KQL, database-scoped DMVs, wait statistics, resource statistics, Extended Events, application tracing and performance incident investigation.

Include mathematical models for vCore capacity, CPU demand, IOPS, storage throughput, log-generation rate, connection occupancy, worker saturation, elastic pool resource allocation, query amplification, network round trips, scaling delay, backlog recovery, replica lag, availability, cost per validated operation and performance-per-cost optimization.

Correlate Azure SQL performance with Lessons 01–74, especially SQL Server execution plans, database internals, database reliability, replication, distributed consistency, ASP.NET Core, EF Core, ADO.NET, connection pooling, caching, messaging and BankPerf end-to-end performance engineering.

Implement BankCloud v0.1 to v0.2 using the actual previous package. Inspect and preserve all inherited files and archive identities. Execute the complete inherited BankCloud regression before implementation.

Carry forward the incomplete BankPerf regression from Lesson 75, inherited SQLite connection warnings, unavailable managed compilation, unavailable Bicep validation, coarse simulation latency and all unresolved BankCloud technical debt.

Where supported, rerun the actual BankPerf v1.0 suite in isolation with explicit execution bounds and investigate the interrupted regression without fabricating success.

Implement a bounded Azure SQL resource-governance simulator covering CPU, IOPS, storage throughput, transaction-log throughput, connection limits, worker limits, elastic pools, query demand, throttling, scaling delay and bottleneck-aware scaling.

Implement controlled workload experiments comparing CPU-bound, I/O-bound, log-bound, connection-bound and worker-bound workloads. Include fixed capacity, elastic capacity, shared elastic pools and resource-aware scaling strategies.

Where feasible, improve the simulation to support finer-grained timing, explicit latency boundaries, operation-count conservation using non-assert validation, deterministic fixtures and reproducible cost accounting.

Implement representative T-SQL diagnostic scripts for Azure SQL Database, including Query Store, sys.dm_db_resource_stats, relevant resource-governance views, query execution statistics, wait diagnostics, blocking, index usage, execution-plan analysis and transaction-log investigation. Clearly distinguish database-scoped and server-scoped permissions and version-dependent capabilities.

Implement representative C#/.NET Azure SQL connectivity and performance examples using Microsoft.Data.SqlClient, managed identity, connection pooling, parameterized SQL, bounded concurrency, explicit deadlines, safe transient retries, durable operation identity and unknown commit outcome resolution.

Include Bicep or Terraform reference infrastructure for Azure SQL Database, secure connectivity, managed identity concepts, private endpoints, private DNS, diagnostics and relevant service-tier configuration.

Detect actual Azure CLI, Bicep, Terraform, .NET SDK, SQL Server clients, local database engines, Docker and diagnostic tooling.

Do not create billable cloud resources, modify subscriptions, expose credentials or contact production databases without explicit authorization.

Where actual Azure SQL access is unavailable, execute supported local experiments and provide reproducible diagnostic and infrastructure source. Clearly distinguish deterministic simulations, local database measurements, uncompiled source and unavailable Azure SQL measurements.

Use current official Microsoft documentation for Azure SQL service tiers, resource limits, supported features, lifecycle changes, regional availability, pricing models and SLA conditions. Do not fabricate current SKU limits, prices, service availability or performance measurements.

Implement meaningful regression tests covering resource-governance calculations, workload bounds, throttling, elastic pool isolation, scaling behavior, cost accounting, missing measurements, operation-count conservation, configuration validation and inherited compatibility.

Execute the complete new regression suite and supported inherited regression suites. Preserve inherited files byte-for-byte unless a necessary compatibility change is explicitly documented.

Include enterprise banking scenarios for payment authorization, double-entry ledger processing, account inquiries, transaction-history queries, settlement workloads, transaction-log saturation, connection exhaustion, blocking incidents, parameter-sensitive queries, elastic pool contention, serverless resume latency, Hyperscale architecture, database failover and financial reconciliation.

Include mathematical derivations, internal architecture diagrams, execution sequences, interactive calculators, controlled experiments, Python implementations, C# implementations, T-SQL diagnostics, production runbooks, engineering decision matrices, architecture decision records, risk register and explicit implementation limitations.

Provide downloadable BankCloud v0.2 source code, structured experiment reports, complete available regression evidence and reproducible execution instructions.

Conclude with the complete Lesson 77 prompt — Azure SQL Managed Instance & SQL Server VM.

No knowledge assessment. Maximum 5,000 lines. Do not include a separate Lesson deliverables section.

Start Lesson 76 — Azure SQL Performance Engineering&#x20;

**Lesson 75 conclusion:** Cloud database engineering is the combination of database internals, distributed infrastructure, reliability engineering, application performance, security and cost management.

The central finding from BankCloud v0.1 is that elasticity can improve goodput and reduce rejected work when compute is the limiting resource. When storage IOPS is the bottleneck, increasing compute can instead consume more resources without resolving the capacity problem.

Lesson 76 will take this principle into the specific resource-governance and execution architecture of Azure SQL Database.
