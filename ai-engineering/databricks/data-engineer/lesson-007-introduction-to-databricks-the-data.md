# **Lesson 07 — Introduction to Databricks & the Data Intelligence Platform**

**Databricks Data Engineering Master Roadmap v2.0**

## **Phase 02 — Databricks Platform Fundamentals**

M01 completed

Phase 02 · Lesson 07/80

# **From data engineering fundamentals to the Databricks platform**

Engineering depth

**Fundamental to advanced**

Primary cloud

**Microsoft Azure**

Practical environment

**Databricks Free Edition**

Capstone

**Enterprise Banking Lakehouse**

Suggested learning time

**4–6 hours**

Prerequisites

**Lessons 01–06**

In Phase 01, we learned data engineering independently of any particular commercial platform.

We studied:

- OLTP and OLAP workloads.
- Batch and streaming processing.
- Databases, warehouses, data lakes and lakehouses.
- Cloud object storage.
- Parquet, Avro, ORC and other data formats.
- ETL, ELT, CDC and incremental processing.
- Idempotency, checkpointing, recovery and reconciliation.

We also completed **Milestone M01**, preparing the six canonical banking source datasets and executing 18 successful regression tests against our local incremental ingestion pipeline.

We are now ready to understand how Databricks brings these engineering concepts together.

## **1. Learning objectives, prerequisites and certification relevance**

### **1.1 Learning objectives**

After completing this lesson, you should understand:

**Platform architecture**

- What Databricks is and what infrastructure it manages.
- The relationship between Databricks, Apache Spark and cloud providers.
- The difference between the control plane, classic compute plane and serverless compute plane.
- Account, workspace, metastore, catalog and storage boundaries.

**Execution architecture**

- How Spark executes distributed workloads.
- How Photon accelerates supported analytical operations.
- How Databricks Runtime differs from open-source Spark.
- How SQL warehouses, notebook compute and scheduled jobs differ.

**Storage and governance**

- How ADLS, Parquet and Delta Lake work together.
- How Unity Catalog manages data governance.
- Managed versus external tables.
- Data discovery, lineage, privileges and auditability.

**Data engineering**

- Lakeflow Connect.
- Lakeflow Spark Declarative Pipelines.
- Lakeflow Jobs.
- Auto Loader.
- Medallion architecture.
- Enterprise data ingestion and transformation.

### **1.2 Prerequisites**

| Previous lesson | Knowledge carried into Lesson 07                   |
| --------------- | -------------------------------------------------- |
| 01              | Data engineering ecosystem                         |
| 02              | OLTP, OLAP, distributed workloads                  |
| 03              | Warehouse and lakehouse design                     |
| 04              | Object storage and storage-compute separation      |
| 05              | Physical data file formats                         |
| 06              | Incremental ingestion and fault-tolerant pipelines |

### **1.3 Certification relevance**

This lesson establishes platform-level knowledge that will later support the Databricks Certified Data Engineer Associate examination.

The direct emphasis is on platform architecture and the foundational capabilities used throughout data ingestion, transformation, orchestration and governance.

We will not focus on memorizing certification questions. Instead, we will understand why each component exists and how it works.

### **1.4 The continuing banking capstone**

Our M01 source contract remains unchanged.

| Dataset        | Golden source rows |
| -------------- | ------------------ |
| Customers      | 1,001              |
| Accounts       | 2,000              |
| Transactions   | 100                |
| Branches       | 20                 |
| Products       | 12                 |
| Exchange rates | 1,825              |

Additional artifacts include:

- 20,000 normal synthetic transactions.
- Four incremental delivery batches.
- Source manifests and checksums.
- Data dictionary.
- Deterministic financial control totals.
- Regression and recovery tests.

During Phase 02, we will gradually move these datasets from our local implementation into Databricks.

## **2. Fundamental concepts and terminology**

### **2.1 What is Databricks?**

Databricks is a managed cloud platform for data engineering, analytics, machine learning, artificial intelligence and data governance.

Its foundational architectural idea is the **lakehouse**.

It combines the scalability and flexibility of cloud data lakes with table management, transactional reliability, query engines and governance capabilities associated with data warehouses.

**Warehouse**

SQL and analytics

**Data lake**

Scalable storage

**Processing**

Distributed compute

## **Databricks Lakehouse**

Unified data engineering, SQL analytics, governance and AI

Traditional systems often require different products for different workloads:

```plaintext
OLTP database
    |
    v
ETL server
    |
    v
Data warehouse
    |
    +--> BI system

Separate data lake
    |
    +--> Machine learning system
```

Databricks aims to support these analytical workflows within a unified platform, while still integrating with external operational systems.

It is not intended to replace every operational database. For example, a SQL Server banking ledger and a Databricks analytical lakehouse can and usually should serve different responsibilities.

### **2.2 What is the Data Intelligence Platform?**

The Data Intelligence Platform extends the lakehouse concept beyond storing and processing data.

It integrates:

1. Distributed data processing.
2. Transactional analytical storage.
3. Metadata and data governance.
4. Automated pipeline management.
5. SQL analytics.
6. Machine learning.
7. AI-assisted discovery, development and optimization.

Official documentation also uses the name **Databricks Data + AI Platform**. Product names evolve, but the underlying architectural responsibilities remain substantially the same.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



For a data engineer, the most important components are:

**Lakeflow**

Ingestion, transformation and orchestration

**Apache Spark + Photon**

Data processing and analytical execution

**Delta Lake**

Transactional table format and reliable data management

**Unity Catalog**

Governance, security, metadata and lineage

**Cloud object storage**

Durable storage for data files and table metadata

### **2.3 Databricks is not Apache Spark**

This distinction is fundamental.

Apache Spark is an open-source distributed processing engine.

Databricks is a managed platform that incorporates Spark and other technologies.

| Component          | Responsibility                         |
| ------------------ | -------------------------------------- |
| Apache Spark       | Distributed processing                 |
| Databricks Runtime | Managed execution environment          |
| Photon             | Native analytical execution engine     |
| Delta Lake         | Transactional table format             |
| Unity Catalog      | Governance and metadata                |
| Lakeflow           | Pipeline ingestion and orchestration   |
| Azure Databricks   | Azure-integrated service               |
| Databricks SQL     | SQL analytics and warehouse experience |

Imagine the following comparison:

```plaintext
Apache Spark
    ≈ Distributed execution engine

Databricks
    ≈ Complete managed data and analytics platform
```

It would be inaccurate to treat Spark as the equivalent of the entire Databricks platform, just as SQL Server's query execution engine is not the equivalent of the complete Microsoft data ecosystem.

### **2.4 Platform terminology**

| Term          | Meaning                                               |
| ------------- | ----------------------------------------------------- |
| Account       | Top-level organizational management boundary          |
| Workspace     | Environment where users develop and execute workloads |
| Compute       | Resources that execute code and queries               |
| Driver        | Spark application coordinator                         |
| Executor      | Process responsible for distributed task execution    |
| Metastore     | Central metadata and governance container             |
| Catalog       | Top-level data namespace within Unity Catalog         |
| Schema        | Logical grouping of objects                           |
| Table         | Structured data object                                |
| Volume        | Governed storage for files                            |
| SQL warehouse | Compute optimized for SQL workloads                   |
| Job           | Orchestrated workload                                 |
| Task          | Unit of execution within a job                        |
| Pipeline      | Managed data-processing workflow                      |
| Runtime       | Software execution environment                        |
| DBU           | Databricks billing or consumption unit                |

## **3. Problem statement — why do enterprises need Databricks?**

### **3.1 Traditional banking analytics architecture**

Suppose our bank has:

- SQL Server for core banking transactions.
- Azure Data Factory for orchestration.
- SSIS packages for transformation.
- ADLS Gen2 for historical archives.
- A relational data warehouse for reporting.
- Separate machine learning infrastructure for fraud detection.

**SQL Server — Core banking**

Accounts, payments, customers and ledger

**Azure Data Factory / SSIS**

Extraction and movement

Data warehouse

Structured financial data

Data lake

Historical files and events

Financial reporting

Fraud analytics and ML

Illustrative multi-system architecture. Each system may have its own governance, execution and operational management.

This architecture can work successfully, but architectural complexity increases when data must be copied between independent systems.

Potential problems:

- Multiple copies of transaction data.
- Inconsistent financial aggregates.
- Duplicate transformation logic.
- Separate security models.
- Different metadata catalogs.
- Increasing infrastructure management.
- Difficult end-to-end lineage.
- Independent failure and recovery boundaries.

### **3.2 Worked calculation — duplicated storage**

Assume a bank ingests 100 GB of raw transaction data each day.

For 365 days:

\\[ 100 \times 365 = 36{,}500\text{ GB} \\]

Suppose three independent analytical systems each retain a full copy:

\\[ 36{,}500 \times 3 =109{,}500\text{ GB} \\]

A shared lakehouse might retain one raw copy and smaller derived datasets.

Assume:

- Raw data: 36.5 TB.
- Validated data: 18.25 TB.
- Aggregated data: 3.65 TB.

\\[ 36.5+18.25+3.65=58.4\text{ TB} \\]

0 TB30 TB60 TB90 TB120 TBThree full copiesExample lakehouse

Illustrative storage reduction:

\\[ \frac{109.5-58.4}{109.5}\times100 =46.7\\% \\]

This is an architectural calculation, not a measured Databricks benchmark. Real storage use depends on compression, retention, version history, replication and the amount of derived data materialized.

### **3.3 The lakehouse alternative**

```plaintext
Operational source systems
          |
          v
        Lakeflow
          |
          v
    Shared data lake
          |
          v
      Delta tables
          |
          v
   Spark / Photon compute
          |
          +--> Financial reporting
          +--> Risk analytics
          +--> Fraud detection
          +--> Machine learning

Unity Catalog governs access and metadata.
```

The goal is not necessarily to eliminate all data copies. Some materialization is valuable for performance, isolation, historical reproducibility and recovery.

The goal is to make copies intentional, governed and traceable.

## **4. Architecture and internal mechanisms**

### **4.1 Databricks layered architecture**

A useful way to understand the platform is through its architectural layers.

Consumption layer

Power BI

SQL analytics

AI / ML

Unity Catalog — Governance across layers

Identity · Privileges · Lineage · Metadata · Audit

Developer and orchestration services

Notebooks

Lakeflow

SQL editor

Distributed execution

Apache Spark

Photon

Transactional table layer

Delta Lake · Supported open table formats

Physical storage

ADLS

Amazon S3

Google Cloud Storage

This is a logical capability diagram, not a claim that every component executes in one process or that all requests travel through every layer.

### **4.2 Control plane versus compute plane**

This is one of the most important architectural concepts in Databricks.

Broadly:

- The **control plane** coordinates and manages platform operations.
- The **compute plane** executes user workloads.
- The **storage layer** persists data.

Microsoft's Azure Databricks architecture distinguishes classic compute in the customer's Azure subscription from serverless compute in an environment operated by Azure Databricks.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



**Data engineer**

Browser · API · Databricks CLI

Databricks-managed control plane

Workspace services

Identity and APIs

Job scheduling

Compute coordination

Classic compute

Spark driver

Workers / executors

Customer Azure subscription

Serverless compute

Managed execution

Managed workers

Databricks-managed compute plane

**Governed cloud storage**

Parquet data, Delta transaction logs and source files

Conceptual Azure architecture with alternative compute environments. Actual networking, workspace storage and identity paths depend on deployment configuration.

### **4.3 Control plane responsibilities**

The control plane contains managed platform services that support operations such as:

- Workspace interaction.
- Compute creation and lifecycle coordination.
- Job and pipeline scheduling.
- Authentication and administrative interfaces.
- Notebook commands and result delivery.
- Platform APIs.
- Configuration and metadata management.

Consider a notebook command:

```python
transactions = spark.table(
    "banking.banking_dev.silver_transactions"
)

transactions.count()
```

The user submits the operation through the workspace. The application coordinates its execution, and the relevant compute environment processes the data.

The browser itself does not read every Parquet file or execute a distributed aggregation.

Also, do not interpret the separation to mean that the control plane can never handle user-related information. Notebook content, command results, metadata, logs and other service-specific information have their own residency and processing considerations.

### **4.4 Compute plane responsibilities**

The compute plane is responsible for operations such as:

- Reading data.
- Parsing JSON and CSV.
- Decoding Parquet columns.
- Applying filters.
- Executing joins and aggregations.
- Sorting and shuffling.
- Training models.
- Writing output files.
- Executing transactional table operations.

In classic Spark compute, these operations can be distributed among worker machines.

```plaintext
Driver
  |
  +--> Executor A --> Partition 1
  |
  +--> Executor B --> Partition 2
  |
  +--> Executor C --> Partition 3
```

A compute plane failure does not necessarily imply loss of the persisted table.

If a worker fails while processing a task, Spark may retry the task on another available executor. If the driver fails, the application itself may fail and require recovery or restart.

Durability of the underlying data remains a separate responsibility.

### **4.5 Storage layer**

For an enterprise Azure deployment, a table might be stored under an ADLS Gen2 location such as:

```plaintext
abfss://lakehouse@bankstorage.dfs.core.windows.net/
```

Physical contents of a simple Delta table:

```plaintext
transactions/
├── _delta_log/
│   ├── 00000000000000000000.json
│   └── 00000000000000000001.json
├── part-00000-....parquet
└── part-00001-....parquet
```

Compute can terminate without deleting these persisted data files.

Later, another authorized compute resource can process the same table.

This is the storage-compute separation introduced in Lessons 03 and 04.

### **4.6 Azure Databricks enterprise resource boundaries**

**Microsoft Entra ID**

Users, groups, managed identities and service principals

Organization's Azure subscriptions

Databricks workspace resource

ADLS Gen2 storage

Virtual networks / private endpoints

Azure Databricks access connector

**Databricks account and managed services**

Control plane, account administration, Unity Catalog, serverless services

Azure Databricks introduces several distinct administrative concepts:

| Azure concept      | Databricks usage                          |
| ------------------ | ----------------------------------------- |
| Azure tenant       | Organizational identity boundary          |
| Azure subscription | Resource ownership and consumption        |
| Resource group     | Lifecycle grouping for Azure resources    |
| Microsoft Entra ID | Authentication and identities             |
| Virtual network    | Network connectivity and isolation        |
| ADLS Gen2          | Data storage                              |
| Access connector   | Integration with Azure managed identities |
| Azure RBAC         | Azure resource permissions                |
| Unity Catalog      | Governed access to Databricks data assets |

Azure RBAC and Unity Catalog privileges address different layers of authorization.

A user having permission to access a Databricks table does not automatically mean that the user should receive direct Azure Storage access.

### **4.7 Classic versus serverless network architecture**

Classic compute can be deployed using networking configurations in the organization's Azure subscription, including organization-managed virtual networks when appropriately configured.

Serverless compute is operated in a Databricks-managed network environment. Connectivity to private organizational resources must use supported serverless networking mechanisms.

The enterprise design requires deliberate decisions about:

- Inbound access to the workspace.
- Outbound connectivity from compute.
- Storage firewall policies.
- Private connectivity.
- Regional deployment.
- Central identity administration.
- Data exfiltration controls.

For regulated banking environments, serverless does not eliminate the need for network governance. It changes which party manages the infrastructure and which connectivity mechanisms are available.

Microsoft documents managed, hardened and isolated network reference architectures for different organizational requirements.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



We will go deeper into these infrastructure boundaries in Lesson 08.

## **5. Detailed technical explanation of the platform components**

### **5.1 Account, workspace and metastore hierarchy**

Databricks account

Organization-level administration

Development workspace

Production workspace

Regional Unity Catalog metastore

Development catalog

Production catalog

Schemas and tables

Schemas and tables

Multiple workspaces in one region can share a metastore, subject to permission and workspace-binding controls.

A workspace is primarily a place to develop, run and manage workloads.

A catalog is a data governance namespace.

These are not equivalent.

Creating separate workspaces does not, by itself, establish complete data isolation. Catalog permissions, workspace bindings, storage credentials and other controls also matter.

Azure Databricks allows workspaces in the same region to be associated with a shared Unity Catalog metastore.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **5.2 Classic compute**

Classic compute allows users and administrators to configure compute infrastructure within permitted policies.

Typical configuration dimensions include:

- Driver node type.
- Worker node type.
- Worker count.
- Autoscaling minimum and maximum.
- Databricks Runtime version.
- Compute access mode.
- Libraries.
- Spark configuration.
- Auto-termination.
- Photon enablement.

Illustrative configuration:

```plaintext
Driver:
    8 vCPU
    32 GiB RAM

Workers:
    4 workers
    8 vCPU each
    32 GiB RAM each
```

Worker resources:

\\[ 4 \times 8=32\text{ vCPU} \\]

\\[ 4 \times 32=128\text{ GiB RAM} \\]

Including the driver:

\\[ 40\text{ vCPU} \\]

\\[ 160\text{ GiB total machine RAM} \\]

These are gross machine resources, not all available to Spark tasks.

The operating system, JVM, native engine, Python processes, memory overhead and platform services also consume resources.

### **5.3 Standard versus dedicated access modes**

Classic compute access modes control how users or identities share compute resources.

| Access mode | Purpose                                                  |
| ----------- | -------------------------------------------------------- |
| Standard    | Supported multi-user compute with managed isolation      |
| Dedicated   | Compute assigned to a particular user or supported group |

Older training material may refer to:

- Shared access mode.
- Single User access mode.
- Legacy access modes.

Current terminology and feature support depend on runtime and configuration.

Standard access mode does not mean users can access one another's data without permission. Compute sharing and data authorization remain separate concerns.

### **5.4 Serverless compute**

Serverless means you are not responsible for manually provisioning and managing the execution infrastructure.

It does not mean servers no longer exist.

```plaintext
Traditional compute provisioning

User configuration
    -> Infrastructure deployment
    -> VM startup
    -> Runtime initialization
    -> Execute workload
    -> Manage lifecycle
```

```plaintext
Serverless execution

Submit supported workload
    -> Platform allocates compute
    -> Platform executes and scales workload
    -> Platform manages lifecycle
```

The platform abstracts many hardware and operational details.

This generally improves developer productivity, but it can reduce direct access to low-level configuration and diagnostics.

### **5.5 Classic versus serverless comparison**

| Characteristic                   | Classic                                          | Serverless                           |
| -------------------------------- | ------------------------------------------------ | ------------------------------------ |
| Infrastructure location on Azure | Customer subscription                            | Databricks-managed compute plane     |
| Node configuration               | Greater control                                  | Managed                              |
| Runtime configuration            | User-selectable within policies                  | Managed within supported environment |
| Scaling                          | Configurable                                     | Platform-managed                     |
| Startup                          | Infrastructure provisioning involved             | Designed for faster availability     |
| Network integration              | Classic connectivity controls                    | Serverless connectivity controls     |
| Low-level Spark customization    | Greater flexibility                              | More restrictions                    |
| Diagnostics                      | Traditional Spark UI and metrics where available | Managed query and execution profiles |
| Free Edition                     | Not available                                    | Available within limits              |

Microsoft's compute documentation separates interactive, automated, pipeline and SQL compute options.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **5.6 Compute is not the same as SQL warehouse**

A SQL warehouse is compute optimized for SQL queries and analytical workloads.

Typical consumers:

- SQL editors.
- Business intelligence tools.
- JDBC and ODBC clients.
- Dashboards.
- SQL-based ETL tasks.

Notebook compute is designed for broader programmatic workloads, including PySpark DataFrame processing.

&#x20;**Python notebook**

&#x20;**BI / SQL client**

Notebook compute

SQL warehouse

**Same governed Delta tables**

Independent compute workloads; shared durable data

Azure Databricks documents Serverless, Pro and Classic SQL warehouse types, with their availability and capabilities dependent on deployment configuration.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



For our banking capstone:

- PySpark notebook compute will perform transformations.
- Lakeflow Jobs will automate recurring processing.
- SQL warehouse compute will serve reporting and analytical SQL.

### **5.7 DBU consumption model**

A Databricks Unit (DBU) is a billing or consumption measure.

It is not a physical CPU core, a memory quantity or a fixed number of rows processed.

A simplified classic compute cost model is:

\\[ C\_{\text{total}} =C\_{\text{infrastructure}}+C\_{\text{DBU}}+ C\_{\text{storage}}+C\_{\text{network}} \\]

For serverless offerings, the applicable billing model may package infrastructure differently. Use the relevant workload SKU rather than blindly applying classic VM billing calculations.

Consider two hypothetical processing configurations:

| Configuration | Runtime    | Total DBU rate | Total DBUs |
| ------------- | ---------- | -------------- | ---------- |
| A             | 2 hours    | 6 DBU/hour     | 12         |
| B             | 0.75 hours | 12 DBU/hour    | 9          |

Configuration B has a higher hourly consumption rate but finishes sooner.

DBU reduction:

\\[ \frac{12-9}{12}\times100=25\\% \\]

This does not establish that configuration B has a 25% lower total monetary cost; other pricing and infrastructure dimensions may differ.

### **Illustrative compute consumption calculator**

Workers

4

Runtime

2.00 hours

Hypothetical DBU rate per worker

1.50

Worker-hours

# **8.00**

Illustrative worker DBUs

# **12.00**

Teaching model only. Excludes driver consumption, actual SKU rates, idle resources and other billing dimensions.

We will examine cluster sizing and actual cost models more deeply in Lesson 10.

### **5.8 Apache Spark internal architecture**

Apache Spark is the underlying distributed execution framework for many Databricks workloads.

Its core execution concepts are:

- Application.
- Driver.
- Cluster manager.
- Executor.
- Partition.
- Job.
- Stage.
- Task.

The following classic Spark architecture is the mental model we will use throughout the course.

**Notebook / Spark application**

Python DataFrame or SQL operations

Spark driver

Logical plan

Physical plan

DAG scheduler

Task scheduler

Task scheduling and execution results

Executor 1

Task 1

Task 2

Memory / disk

Executor 2

Task 3

Task 4

Memory / disk

Executor 3

Task 5

Task 6

Memory / disk

**Cloud data files**

Distributed reads and writes

Apache Spark's cluster architecture assigns application coordination to the driver and distributed tasks to executors.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://spark.apache.org\&sz=32)

Spark 4.2.0 Documentation



#### **Driver**

The driver coordinates the Spark application.

Its responsibilities include:

- Constructing and planning distributed computations.
- Requesting execution resources.
- Scheduling stages and tasks.
- Collecting execution status.
- Coordinating task failures and retries.
- Returning results to the calling application.

A driver is not intended to hold every row of a very large dataset.

For example:

```python
rows = transactions.collect()
```

This can transfer all result rows to the driver or client, depending on the execution API.

With a sufficiently large dataset, this may result in memory exhaustion.

A safer exploration:

```python
transactions.limit(20).show()
```

#### **Executors**

Executors process assigned partitions and maintain intermediate execution state in memory or storage.

A simplified worker computation:

```plaintext
Input partition
    |
    v
Decode records
    |
    v
Filter
    |
    v
Aggregate
    |
    v
Return partial result
```

Serverless environments abstract more of the deployment and process details and may use client-server execution interfaces, such as Spark Connect. The diagram above represents the logical classic distributed engine model, not a guarantee about every serverless process boundary.

### **5.9 Partitions and distributed parallelism**

Suppose our bank has a 64 GiB analytical input dataset.

Assume each input partition is approximately 256 MiB.

\\[ N=\frac{64\times1024}{256}=256 \\]

There are approximately 256 input tasks if each partition is processed by one task in a stage.

Assume 32 available task slots:

\\[ W=\left\lceil\frac{256}{32}\right\rceil=8 \\]

The stage requires at least eight idealized task waves.

### **Execution of 256 partitions across 32 task slots**

Illustrative ideal scheduling. Actual task duration, partition sizes, data skew and resources can vary.

If each wave requires approximately 10 seconds:

\\[ T\_{\text{ideal}}=8\times10=80\text{ seconds} \\]

Actual execution can be slower because of scheduling, storage throughput, shuffle, skew, serialization, retries and other overhead.

We will perform controlled Spark execution experiments in Phase 03.

### **5.10 Spark lazy evaluation**

Consider:

```python
transactions = spark.read.parquet(path)

large_transactions = transactions.filter(
    "amount > 10000"
)

result = large_transactions.select(
    "transaction_id",
    "account_id",
    "amount"
)
```

These transformations construct a computation plan.

Spark typically does not perform the complete distributed computation until an action requires the result.

```python
result.count()
```

or:

```python
result.write.format("delta").saveAsTable(
    "large_transactions"
)
```

Lazy evaluation allows Spark to optimize the overall operation instead of executing each transformation as a disconnected processing step.

### **5.11 Catalyst query optimizer**

Spark SQL and PySpark DataFrame operations use a query planning framework called Catalyst.

Consider:

```sql
SELECT
    currency,
    SUM(amount)
FROM banking_transactions
WHERE status = 'POSTED'
GROUP BY currency;
```

Conceptual optimization path:

```plaintext
SQL text or DataFrame expression
             |
             v
Unresolved logical plan
             |
             v
Analysis and name/type resolution
             |
             v
Optimized logical plan
             |
             v
Physical planning
             |
             v
Adaptive execution where supported
             |
             v
Distributed execution
```

An illustrative physical plan:

```plaintext
HashAggregate: final
    |
Exchange: hashpartitioning(currency)
    |
HashAggregate: partial
    |
Filter: status = 'POSTED'
    |
Scan: currency, amount, status
```

The actual plan can differ depending on runtime, statistics, data layout, enabled optimizations and Photon.

This connects directly to your earlier studies of SQL Server query optimizers, cardinality estimation, hash aggregation and execution plans.

### **5.12 Databricks Runtime**

Databricks Runtime is a platform-managed collection of execution software.

It includes versions or distributions of components such as:

- Apache Spark.
- Delta Lake integration.
- Programming language environments.
- Cloud storage connectors.
- Platform-specific optimizations.
- Libraries and execution services.

A Databricks Runtime version is not simply a Spark version number.

Two environments with a similar Spark API may differ in:

- Supported Delta protocol features.
- Python package versions.
- Runtime optimizations.
- Access-mode limitations.
- API compatibility.
- Streaming capabilities.

In production, runtime selection is a software compatibility and lifecycle-management decision.

### **5.13 Photon — native vectorized query engine**

Photon accelerates supported analytical execution while remaining integrated with Spark SQL and DataFrame APIs.

It uses native C++ execution and columnar processing for supported operations. Catalyst remains responsible for query planning, and unsupported portions may fall back to Spark's regular execution engine.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



**Spark SQL / DataFrame API**

Catalyst optimizer and physical planning

Photon

Native execution

Columnar batches

Vectorized operators

**Spark fallback**

Operations not supported by Photon

Regular runtime execution

Query result or Delta output

Photon does not replace Spark as an entire distributed processing framework.

It accelerates supported sections of query execution.

### **5.14 Row-oriented versus vectorized execution**

Recall SQL Server batch mode and the CPU cache lessons from your database engineering program.

Suppose we need to process these transactions:

| Transaction | Amount | Currency |
| ----------- | ------ | -------- |
| T001        | 100    | SGD      |
| T002        | 200    | SGD      |
| T003        | 300    | SGD      |
| T004        | 400    | SGD      |

A row-oriented execution pattern conceptually processes one record at a time.

A vectorized operator can process a batch of values through tight, optimized loops and, where applicable, SIMD instructions.

**Scalar processing**

100

Compare amount with 250

200

Compare amount with 250

300

Compare amount with 250

400

Compare amount with 250

**Vectorized processing**

100

200

300

400

Batch comparison operator

Evaluate multiple values efficiently

FALSE

FALSE

TRUE

TRUE

Conceptual predicate evaluation, not an actual Photon instruction trace.

Advantages can include:

- Better CPU cache locality.
- Reduced interpreted or per-row execution overhead.
- Greater opportunities for SIMD.
- Efficient columnar data access.
- Optimized joins, aggregations and shuffles.

### **5.15 Worked calculation — theoretical SIMD throughput**

Suppose a CPU can compare four 64-bit values in one idealized 256-bit vector operation.

For 100 million values:

Scalar comparison count:

\\[ 100{,}000{,}000 \\]

Idealized vector comparison count:

\\[ \frac{100{,}000{,}000}{4} =25{,}000{,}000 \\]

This does not imply that the entire query executes four times faster.

Memory bandwidth, null handling, decoding, predicate complexity, instruction throughput and other operators determine real performance.

### **5.16 Worked calculation — Amdahl's Law**

Assume 80% of a query's original runtime can be accelerated by a factor of four.

The remaining 20% is unchanged.

\\[ S=\frac{1}{(1-p)+p/s} \\]

\\[ S=\frac{1}{0.2+0.8/4}=2.5 \\]

The total theoretical acceleration is 2.5 times, despite the accelerated portion being four times faster.

### **Execution acceleration calculator**

Accelerated fraction of original runtime

80%

Acceleration of that fraction

4×

# **2.50×**

Theoretical overall speedupOriginal runtime — normalized to 100%Accelerated runtime

Accelerated portion

Unchanged portion

Mathematical model, not a measured Photon benchmark.

An important production practice is to inspect query profiles instead of assuming that enabling Photon automatically accelerates every operation.

Python UDFs, unsupported expressions and stateful processing can introduce fallback or execution boundaries.

### **5.17 Delta Lake — transactional table format**

In Lesson 05, we learned that Parquet is a columnar file format.

A directory of Parquet files is not independently a transactional database table.

Delta Lake adds a transaction protocol and metadata log to stored data.

**Delta table directory**

\_delta_log/

000...000.json

000...001.json

Checkpoint metadata

Data files

part-A.parquet

part-B.parquet

part-C.parquet

The transaction log defines committed table snapshots; Parquet files hold row data.

Delta Lake provides:

- ACID table transactions.
- Snapshot construction.
- Schema management.
- Updates and deletes.
- MERGE.
- Version history.
- Time travel subject to retention.
- Batch and streaming integration.

These capabilities build on an open transaction protocol.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **5.18 Delta transaction example**

Imagine the table starts with two data files:

```plaintext
Version 0
    Active files: A, B

Version 1
    Add file C

Version 2
    Remove file B
    Add replacement file D
```

Version 0

Initial snapshot

A

B

Version 1

Append C

A

B

C

Version 2

Replace B with D

A

C

D

Illustrative file-replacement update. Modern table features such as deletion vectors can use alternative physical update mechanisms.

The current logical table consists of A, C and D.

File B may still exist physically for historical readers until applicable retention and cleanup policies allow reclamation.

This differs from directly listing all Parquet files in the directory.

A Delta reader reconstructs the valid snapshot from the transaction metadata.

### **5.19 Delta Lake versus SQL Server storage engine**

| SQL Server                       | Delta Lake                                                       |
| -------------------------------- | ---------------------------------------------------------------- |
| Data pages inside database files | Data stored in analytical files                                  |
| Transaction log records          | File-based table transaction protocol                            |
| Buffer pool                      | Distributed execution storage and caching mechanisms             |
| Row/page modification            | File-based changes and supported row-level metadata mechanisms   |
| B-tree indexes                   | File statistics, clustering, pruning and data layout             |
| Local database transactions      | Table transactions and supported platform transaction mechanisms |

Delta Lake does not implement the same physical storage engine as SQL Server.

The transaction log in Delta is not equivalent to SQL Server's WAL and recovery log, even though both support correctness and recovery-related properties.

### **5.20 Unity Catalog — unified governance**

Unity Catalog is the platform's central data and AI governance system.

Its major responsibilities include:

- Object discovery.
- Permissions.
- Ownership.
- Metadata.
- Data lineage.
- Auditability.
- Governed storage access.
- Data sharing.

The namespace structure:

```plaintext
catalog.schema.object
```

For example:

```sql
SELECT *
FROM banking.banking_dev.transactions;
```

Here:

```plaintext
banking       = catalog
banking_dev   = schema
transactions  = table
```

The catalog name is illustrative. In your practice workspace, we will use the actual writable catalog while preserving the roadmap's `banking_dev` schema.

### **5.21 Unity Catalog object hierarchy**

Metastore

Catalog: banking

Schema: banking_dev

&#x20;Tables

&#x20;Views

&#x20;Volumes

&#x20;Functions

Unity Catalog controls the governed objects, not merely their display names in a UI.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



The metastore is not itself the relational database containing all transaction rows.

It governs and describes assets whose data can be stored in cloud storage.

### **5.22 Managed versus external tables**

Managed tables are governed by Unity Catalog, which also manages their underlying storage lifecycle.

External tables reference an externally managed storage location.

| Characteristic              | Managed table                                                       | External table                                                 |
| --------------------------- | ------------------------------------------------------------------- | -------------------------------------------------------------- |
| Governance                  | Unity Catalog                                                       | Unity Catalog                                                  |
| Storage location management | Platform-managed                                                    | Externally defined                                             |
| File lifecycle              | Managed by platform                                                 | External responsibility                                        |
| Best starting point         | New lakehouse workloads                                             | Existing shared datasets or controlled storage requirements    |
| Dropping the table          | Can lead to managed data cleanup under applicable recovery policies | Generally removes table metadata, not underlying external data |

A managed table does not mean the data must be stored inside the control plane.

It refers to ownership and lifecycle management of the table's storage.

### **5.23 Governed file volumes**

Volumes provide governed access to files, including:

- CSV.
- JSON.
- Documents.
- Landing data.
- Artifacts.
- Reference files.

Example volume path:

```plaintext
/Volumes/banking/banking_dev/landing/transactions.jsonl
```

A volume is a file-oriented storage object.

A table is a structured queryable data object.

For our banking capstone:

```plaintext
Volume:
    Source transaction files

Table:
    Validated transaction records
```

This distinction will be important when we implement incremental file ingestion later in the roadmap.

### **5.24 Storage credentials and external locations**

An Azure enterprise architecture might use:

```plaintext
Azure Databricks access connector
          |
          v
Azure managed identity
          |
          v
Storage credential
          |
          v
Unity Catalog external location
          |
          v
ADLS Gen2 container or path
```

The storage credential represents the authorized storage-access mechanism.

The external location associates an approved cloud storage path with that credential.

The Azure access connector supports the integration of managed identities with Unity Catalog storage access.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



This avoids requiring every analyst to possess or manage an Azure storage account key.

We will implement or design these capabilities in the appropriate enterprise governance lessons.

### **5.25 Example Unity Catalog authorization**

```sql
GRANT USE CATALOG
ON CATALOG banking
TO `finance_analysts`;

GRANT USE SCHEMA
ON SCHEMA banking.banking_dev
TO `finance_analysts`;

GRANT SELECT
ON TABLE banking.banking_dev.gold_daily_movements
TO `finance_analysts`;
```

The ability to query a table depends on the applicable object permissions, inherited privileges and organizational policies.

The group names above are proposed enterprise roles, not existing identities in your Free Edition account.

### **5.26 Unity Catalog versus SQL Server catalog and security**

| SQL Server               | Unity Catalog                                   |
| ------------------------ | ----------------------------------------------- |
| Server/database metadata | Central governance metastore                    |
| Database                 | Some conceptual similarity to catalog or schema |
| Schema                   | Schema                                          |
| Object permissions       | Fine-grained object privileges                  |
| SQL login/database user  | Platform identities and groups                  |
| Database ownership       | Governed object ownership                       |
| SQL Server Audit         | Platform audit capabilities                     |
| Dependency metadata      | Data and workload lineage                       |

The comparison is useful, but there is no perfect one-to-one equivalence between SQL Server database boundaries and Databricks catalogs.

### **5.27 Lakeflow — data engineering platform**

Lakeflow integrates data ingestion, declarative transformations and orchestration.

**SQL Server · ADLS · APIs · Event systems**

Lakeflow Connect

Source connectors and ingestion

Lakeflow Spark Declarative Pipelines

Data dependencies, transformations, streaming tables and quality rules

Processed Delta tables

Lakeflow Jobs

Orchestrates workloads, dependencies, schedules, retries and recovery.

#### **Lakeflow Connect**

Provides ingestion capabilities for supported data sources.

Examples can include:

- Relational databases.
- Enterprise applications.
- Cloud storage.
- Messaging systems.

Connector support, CDC architecture, required networking and compute differ by source and deployment.

Our future bank design can use an appropriate SQL Server ingestion connector. For the Free Edition laboratory, we will use our exported synthetic files instead.

#### **Lakeflow Spark Declarative Pipelines**

A declarative pipeline describes the desired datasets and their transformations.

The framework manages the appropriate execution dependencies and processing.

Illustrative pipeline Python:

```python
from pyspark import pipelines as dp

@dp.table
def bronze_transactions():
    return (
        spark.readStream
        .format("cloudFiles")
        .option("cloudFiles.format", "json")
        .load(source_path)
    )

@dp.materialized_view
def transaction_summary():
    return spark.sql("""
        SELECT currency, COUNT(*) AS total
        FROM bronze_transactions
        GROUP BY currency
    """)
```

This example belongs in a supported declarative pipeline environment; it is not a general-purpose notebook script to execute immediately.

#### **Lakeflow Jobs**

Jobs coordinate independently executable tasks.

For example:

```plaintext
Ingest
    |
Validate
    |
Transform
    |
Reconcile
    |
Publish
```

Jobs support schedules, dependencies, conditional paths and other orchestration capabilities.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



A job may run a notebook or a declarative pipeline. A notebook by itself is not a complete production workflow.

### **5.28 Product naming history**

Older courses may use different names.

| Older terminology       | Current terminology or relationship                                          |
| ----------------------- | ---------------------------------------------------------------------------- |
| Delta Live Tables (DLT) | Lakeflow Spark Declarative Pipelines                                         |
| `import dlt`            | Newer pipeline API uses `from pyspark import pipelines as dp`                |
| Databricks Workflows    | Lakeflow Jobs                                                                |
| Databricks Repos        | Git folders                                                                  |
| Single User access mode | Dedicated access mode                                                        |
| Shared access mode      | Standard access mode                                                         |
| SQL endpoint            | SQL warehouse                                                                |
| Community Edition       | Legacy learning environment; use Free Edition for the current learning track |

The DLT-to-Lakeflow transition maintains compatibility for existing pipeline workloads, with newer API terminology available.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



Do not assume that older tutorials are technically useless, but verify their APIs, feature names and environment requirements.

## **6. Implementation — first Databricks banking workload**

This section introduces the practical connection between the platform components.

Our goal is not yet to build the complete enterprise ingestion pipeline. It is to understand how a notebook, compute resource, governed volume, Delta table and SQL query work together.

### **6.1 Implementation environment**

We will use:

| Component  | Learning configuration                     |
| ---------- | ------------------------------------------ |
| Platform   | Databricks Free Edition                    |
| Compute    | Serverless notebook compute                |
| Language   | Python, PySpark and SQL                    |
| Catalog    | Writable workspace catalog                 |
| Schema     | `banking_dev`                              |
| Volume     | `landing`                                  |
| Table      | `transactions_m01_baseline`                |
| Data       | M01 golden transactions                    |
| Validation | Expected counts and exact decimal controls |

The following Databricks code is prepared for you to execute in your workspace. I have not connected to or created resources in a live Databricks account during this lesson.

### **6.2 First Spark DataFrame**

Create a Python notebook.

Run:

```python
data = [
    ("T001", "SGD", 100),
    ("T002", "SGD", 200),
    ("T003", "USD", 300),
    ("T004", "USD", 400)
]

columns = [
    "transaction_id",
    "currency",
    "amount"
]

df = spark.createDataFrame(data, columns)

display(df)
```

Expected result:

| transaction_id | currency | amount |
| -------------- | -------- | ------ |
| T001           | SGD      | 100    |
| T002           | SGD      | 200    |
| T003           | USD      | 300    |
| T004           | USD      | 400    |

The example uses integer amounts for simplicity. Our real banking fixtures will preserve `DECIMAL(20,4)`.

Perform an aggregation:

```python
from pyspark.sql import functions as F

result = (
    df.groupBy("currency")
      .agg(F.sum("amount").alias("total_amount"))
)

display(result)
```

Expected result, irrespective of row ordering:

| Currency | Total amount |
| -------- | ------------ |
| SGD      | 300          |
| USD      | 700          |

The grouping does not mix currencies.

### **6.3 Equivalent SQL implementation**

Register a temporary view:

```python
df.createOrReplaceTempView(
    "demo_transactions"
)
```

Run in a SQL notebook cell:

```sql
%sql

SELECT
    currency,
    SUM(amount) AS total_amount
FROM demo_transactions
GROUP BY currency
ORDER BY currency;
```

The SQL and PySpark DataFrame versions express the same relational operation.

Important distinction:

A temporary view is associated with its Spark session. It is not automatically a permanent Unity Catalog table available to an independent SQL warehouse session.

### **6.4 Inspect the physical execution plan**

```python
result.explain("formatted")
```

Or in SQL:

```sql
%sql

EXPLAIN FORMATTED
SELECT
    currency,
    SUM(amount)
FROM demo_transactions
GROUP BY currency;
```

An illustrative plan:

```plaintext
AdaptiveSparkPlan
  |
HashAggregate
  |
Exchange hashpartitioning(currency)
  |
HashAggregate
  |
Scan
```

Understand each component.

| Operator              | Responsibility                                      |
| --------------------- | --------------------------------------------------- |
| Scan                  | Read input records                                  |
| Partial HashAggregate | Aggregate nearby records before redistribution      |
| Exchange              | Redistribute records by grouping key                |
| Final HashAggregate   | Combine partial results                             |
| AdaptiveSparkPlan     | Adjust supported execution decisions during runtime |

The actual plan in your workspace may differ, particularly for small datasets or when Photon and adaptive optimizations are applied.

### **6.5 Observe the current workspace namespace**

Use the following SQL:

```sql
SHOW CATALOGS;
```

```sql
SELECT
    current_catalog(),
    current_schema(),
    current_user();
```

You can run these through a SQL notebook or SQL editor, subject to the appropriate compute configuration.

Do not assume every workspace has the same default catalog.

For the examples below, `workspace` represents a potential writable catalog. Replace it with the actual catalog available to you.

```sql
USE CATALOG workspace;

CREATE SCHEMA IF NOT EXISTS banking_dev;

USE SCHEMA banking_dev;
```

If schema creation is denied:

- Inspect available catalogs.
- Check whether an existing writable schema is provided.
- Request appropriate privileges if working in an organizational workspace.

Do not attempt to bypass the privilege boundary.

### **6.6 Create the landing volume**

```sql
CREATE VOLUME IF NOT EXISTS
    workspace.banking_dev.landing;
```

The governed file location becomes:

```plaintext
/Volumes/workspace/banking_dev/landing/
```

This managed volume will be used to stage the M01 source files.

### **6.7 Inspect the M01 source package**

Reuse the previously saved `banking-m01.zip` artifact from Lesson 06.

Extract it locally.

```plaintext
banking-m01/
└── fixtures/
    ├── manifest.json
    ├── source/
    │   ├── customers.csv
    │   ├── accounts.csv
    │   ├── transactions.jsonl
    │   ├── branches.csv
    │   ├── products.csv
    │   └── exchange_rates.jsonl
    ├── normal/
    └── batches/
```

For today's first table, use:

```plaintext
fixtures/source/transactions.jsonl
```

Do not use the 20,000-row normal fixture or the incremental change-batch directory in place of this file.

They serve different laboratory purposes.

### **6.8 Upload the source file**

Within Databricks, use the file upload option for a Unity Catalog volume.

The current documented workflow includes:

1. Open the **New** or **Add or upload data** interface.
2. Select the volume upload option.
3. Select `transactions.jsonl`.
4. Select the `banking_dev.landing` volume as destination.
5. Upload the file.

The volume upload interface requires appropriate catalog, schema and volume privileges.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on Google Cloud



The expected destination is:

```plaintext
/Volumes/workspace/banking_dev/landing/transactions.jsonl
```

Some UI labels may vary with workspace features and releases.

### **6.9 Read the transaction file with PySpark**

Use an explicit schema.

```python
from pyspark.sql.types import (
    StructType,
    StructField,
    StringType,
    LongType
)

schema = StructType([
    StructField(
        "transaction_id", StringType(), True
    ),
    StructField(
        "account_id", StringType(), True
    ),
    StructField(
        "source_version", LongType(), True
    ),
    StructField(
        "operation", StringType(), True
    ),
    StructField(
        "currency", StringType(), True
    ),
    StructField(
        "amount", StringType(), True
    ),
    StructField(
        "direction", StringType(), True
    ),
    StructField(
        "status", StringType(), True
    ),
    StructField(
        "event_at", StringType(), True
    ),
    StructField(
        "posted_at", StringType(), True
    )
])
```

Read the file:

```python
catalog = "workspace"

source_path = (
    f"/Volumes/{catalog}/banking_dev/"
    "landing/transactions.jsonl"
)

raw = (
    spark.read
    .schema(schema)
    .json(source_path)
)

raw.printSchema()

display(raw.limit(10))
```

Expected schema:

```plaintext
root
 |-- transaction_id: string
 |-- account_id: string
 |-- source_version: long
 |-- operation: string
 |-- currency: string
 |-- amount: string
 |-- direction: string
 |-- status: string
 |-- event_at: string
 |-- posted_at: string
```

Reading the monetary amount as a string in the source stage preserves its textual representation until controlled conversion.

### **6.10 Validate and transform the golden fixture**

```python
from pyspark.sql import functions as F

spark.conf.set(
    "spark.sql.session.timeZone", "UTC"
)

transactions = (
    raw
    .withColumn(
        "amount",
        F.expr(
            "try_cast(amount AS DECIMAL(20,4))"
        )
    )
    .withColumn(
        "event_at",
        F.expr(
            "try_cast(event_at AS TIMESTAMP)"
        )
    )
    .withColumn(
        "posted_at",
        F.expr(
            "try_cast(posted_at AS TIMESTAMP)"
        )
    )
    .withColumn(
        "business_date",
        F.to_date(
            F.from_utc_timestamp(
                "posted_at",
                "Asia/Singapore"
            )
        )
    )
    .withColumn(
        "signed_amount",
        F.when(
            F.col("direction") == "CREDIT",
            F.col("amount")
        ).when(
            F.col("direction") == "DEBIT",
            -F.col("amount")
        )
    )
)
```

Validate the known input:

```python
from decimal import Decimal

assert raw.count() == 100

assert (
    transactions
    .select("transaction_id")
    .distinct()
    .count()
) == 100

invalid = transactions.filter(
    F.col("transaction_id").isNull()
    | F.col("amount").isNull()
    | (F.col("amount") <= Decimal("0"))
    | F.col("posted_at").isNull()
    | F.col("signed_amount").isNull()
)

assert invalid.count() == 0
```

This is a constrained golden-fixture laboratory, not the complete M01 validation engine.

The full CDC implementation will additionally need conflict detection, source version enforcement, precision checks, reference-data validation and replay semantics.

### **6.11 Create the first permanent Delta table**

Create a session-local view:

```python
transactions.createOrReplaceTempView(
    "m01_baseline_input"
)
```

Then persist the data:

```python
target = (
    f"{catalog}.banking_dev."
    "transactions_m01_baseline"
)

spark.sql(f"""
    CREATE TABLE IF NOT EXISTS {target}
    USING DELTA
    AS
    SELECT * FROM m01_baseline_input
""")
```

We deliberately use `CREATE TABLE IF NOT EXISTS` to avoid silently overwriting an existing table during a repeated learning session.

Verify that any existing table matches the expected input:

```python
persisted = spark.table(target).select(
    *transactions.columns
)

assert persisted.count() == 100

assert persisted.exceptAll(
    transactions
).count() == 0

assert transactions.exceptAll(
    persisted
).count() == 0
```

These assertions compare the contents in both directions and retain duplicate-sensitive comparison semantics.

A matching row count alone would not prove that the data contents match.

### **6.12 Inspect the Delta table**

```python
spark.sql(
    f"DESCRIBE TABLE {target}"
).show(truncate=False)
```

```python
spark.sql(
    f"DESCRIBE DETAIL {target}"
).show(truncate=False)
```

```python
spark.sql(
    f"DESCRIBE HISTORY {target}"
).show(truncate=False)
```

Expected types of evidence:

| Command             | Evidence                                           |
| ------------------- | -------------------------------------------------- |
| `DESCRIBE TABLE`    | Logical schema                                     |
| `DESCRIBE DETAIL`   | Table format, location and available file metadata |
| `DESCRIBE HISTORY`  | Recorded Delta table operations                    |
| `SHOW CREATE TABLE` | Table definition                                   |

The physical file count, location, table identifier, timestamps and history depend on your workspace.

We will not invent these results.

### **6.13 Perform the first banking reconciliation in Spark**

```python
summary = (
    spark.table(target)
    .filter(F.col("status") == "POSTED")
    .groupBy("business_date", "currency")
    .agg(
        F.count("*").alias("transaction_count"),
        F.sum("signed_amount").alias("net_movement")
    )
    .orderBy("business_date", "currency")
)

display(summary)
```

These are the exact baseline controls carried forward from the successful M01 local implementation:

| Business date | Currency | Count | Net amount |
| ------------- | -------- | ----- | ---------- |
| 2026-12-25    | SGD      | 25    | 115.0000   |
| 2026-12-25    | USD      | 25    | -140.0000  |
| 2026-12-26    | SGD      | 25    | 365.0000   |
| 2026-12-26    | USD      | 25    | -390.0000  |

Automated expected-result comparison:

```python
from decimal import Decimal

expected = {
    ("2026-12-25", "SGD"):
        (25, Decimal("115.0000")),

    ("2026-12-25", "USD"):
        (25, Decimal("-140.0000")),

    ("2026-12-26", "SGD"):
        (25, Decimal("365.0000")),

    ("2026-12-26", "USD"):
        (25, Decimal("-390.0000"))
}

actual = {
    (str(row.business_date), row.currency):
        (row.transaction_count, row.net_movement)
    for row in summary.collect()
}

assert actual == expected

print("M01 baseline reconciliation passed")
```

Here, `collect()` is appropriate because the result contains only four expected aggregate groups.

Do not generalize this practice to the unbounded collection of raw transaction records.

### **6.14 Equivalent Databricks SQL query**

Once the permanent table exists, it can be queried from a compatible, authorized SQL warehouse.

```sql
SELECT
    business_date,
    currency,
    COUNT(*) AS transaction_count,
    SUM(signed_amount) AS net_movement
FROM workspace.banking_dev.transactions_m01_baseline
WHERE status = 'POSTED'
GROUP BY
    business_date,
    currency
ORDER BY
    business_date,
    currency;
```

The important architectural result is:

```plaintext
Python notebook
    |
    v
Creates Delta table

SQL warehouse
    |
    v
Reads the same Delta table
```

There is no need to export the table into a separate relational reporting database merely to execute this SQL query.

## **7. Internal execution diagrams and request flows**

### **7.1 End-to-end notebook execution**

Consider this command:

```python
spark.table(
    "workspace.banking_dev.transactions_m01_baseline"
).groupBy(
    "currency"
).sum(
    "signed_amount"
).show()
```

Conceptually:

1

**Submit notebook command**

Browser communicates with workspace services

2

**Resolve execution context**

Choose active compute and session

3

**Resolve governed table**

Unity Catalog metadata and applicable permissions

4

**Build and optimize execution plan**

Spark SQL analysis and planning

5

**Read Delta snapshot**

Determine participating data files

6

**Execute distributed operators**

Scan, filter, partial aggregate, shuffle, final aggregate

7

**Return result**

Small aggregated output delivered to the notebook

These are logical responsibilities. Actual authorization calls, metadata resolution, caching and execution sequencing can be interleaved.

### **7.2 Reading a Delta table internally**

Suppose the table's current snapshot contains three Parquet files.

```plaintext
file-A.parquet    SGD transactions
file-B.parquet    USD transactions
file-C.parquet    SGD transactions
```

Query:

```sql
SELECT SUM(signed_amount)
FROM transactions
WHERE currency = 'SGD';
```

With suitable file statistics, the engine may determine that file B cannot contain matching records.

**Query predicate: currency = SGD**

Delta metadata and file statistics

File A

SGD · read

File B

USD · skip

File C

SGD · read

Aggregate selected records

Illustrative file skipping. Whether a file can be skipped depends on available statistics, predicates and data distribution.

This is one of the reasons physical data layout matters.

A poor layout can force the engine to inspect many files even when the query returns only a small number of records.

### **7.3 Distributed aggregation**

Suppose Spark partitions contain the following partial transaction movements.

| Partition | SGD  | USD |
| --------- | ---- | --- |
| P1        | +100 | -20 |
| P2        | +30  | -10 |
| P3        | -50  | +40 |
| P4        | +20  | -30 |

Partial aggregation occurs within partitions.

The data is then redistributed and combined by currency.

```plaintext
P1: SGD +100  USD -20
P2: SGD  +30  USD -10
P3: SGD  -50  USD +40
P4: SGD  +20  USD -30
              |
            Shuffle
              |
     +--------+--------+
     |                 |
SGD aggregation    USD aggregation
     |                 |
   +100               -20
```

This avoids transferring every original record across the network when partial aggregation is applicable.

Final result:

| Currency | Net movement |
| -------- | ------------ |
| SGD      | +100         |
| USD      | -20          |

### **7.4 Different failure domains**

| Failed component           | Possible consequence                          | Recovery mechanism                                     |
| -------------------------- | --------------------------------------------- | ------------------------------------------------------ |
| Browser session            | User loses interactive connection             | Reconnect                                              |
| Notebook or client session | Temporary session state lost                  | Re-execute or recreate session                         |
| Worker/executor            | Tasks fail                                    | Task retry where supported                             |
| Spark driver               | Application fails                             | Restart application or job                             |
| Job task                   | Workflow incomplete                           | Retry or repair failed task                            |
| Storage access             | Read/write failure                            | Repair credentials, networking or storage availability |
| Delta commit               | Write fails or conflicts                      | Transaction protocol and controlled retry              |
| Streaming checkpoint       | Progress unavailable or invalid               | Controlled replay or recovery                          |
| Metadata service           | Table resolution or authorization unavailable | Restore service access                                 |

A persisted Delta table and a running Spark application have different lifecycles.

Durable analytical state should not exist exclusively in notebook variables or executor memory.

## **8. Comparisons and engineering decisions**

### **8.1 Databricks versus SQL Server**

For your background in database internals, the following comparison is particularly important.

| Dimension               | SQL Server                                  | Databricks                                                             |
| ----------------------- | ------------------------------------------- | ---------------------------------------------------------------------- |
| Primary orientation     | OLTP and relational analytics               | Distributed analytics, data engineering and AI                         |
| Storage engine          | Database pages and files                    | Object storage and analytical table formats                            |
| Execution               | Relational query engine                     | Distributed Spark/Photon execution                                     |
| Transaction log         | WAL-based recovery log                      | Delta table transaction protocol                                       |
| Indexing                | B-trees, columnstore and other indexes      | File pruning, statistics, clustering and other supported optimizations |
| Client languages        | T-SQL, application APIs                     | SQL, Python, PySpark and supported APIs                                |
| Batch processing        | T-SQL, SSIS, jobs                           | Notebooks, Lakeflow, Delta                                             |
| Scaling model           | Primarily instance/database-oriented        | Distributed and independently managed compute                          |
| Point-record updates    | Strong operational fit                      | Generally optimized for analytical processing                          |
| Large historical scans  | Possible and often optimized                | Core distributed analytical workload                                   |
| Metadata and governance | Database/server security                    | Unity Catalog                                                          |
| Compute lifecycle       | Database engine typically remains available | Separate workload-dependent compute resources                          |

The architectural recommendation for our bank is not:

```plaintext
Replace SQL Server with Databricks.
```

Instead:

```plaintext
SQL Server:
    Authoritative operational transaction system

Databricks:
    Governed analytical and data engineering platform
```

Databricks has additional operational database capabilities, but those are distinct from the Spark and Delta analytical architecture that we are studying.

### **8.2 Databricks versus SSIS**

| SSIS                                  | Databricks                                     |
| ------------------------------------- | ---------------------------------------------- |
| Package-based workflows               | Notebooks, jobs and declarative pipelines      |
| Data-flow components                  | Spark transformations and SQL                  |
| Pipeline memory buffers               | Distributed partitions and execution operators |
| Control-flow dependencies             | Lakeflow task dependencies                     |
| Traditional server-oriented execution | Cloud distributed compute                      |
| SQL Server ecosystem integration      | Lakehouse and multi-source integration         |

An SSIS Data Flow Task and a Spark transformation are conceptually related as data processing, but their execution engines are different.

SSIS pipelines generally move rows through components and buffers. Spark constructs distributed execution plans and processes partitions across available execution resources.

### **8.3 Databricks versus Azure Data Factory**

Azure Data Factory and Databricks frequently coexist.

Azure Data Factory can orchestrate movement and integration across Azure and external systems. Databricks provides powerful distributed data processing, lakehouse table management and its own orchestration capabilities.

Example hybrid architecture:

```plaintext
Azure Data Factory
    |
    +--> Extract external source data
    |
    +--> Deliver files to ADLS
    |
    +--> Trigger Databricks notebook or job
             |
             +--> Transform
             +--> Validate
             +--> Reconcile
             +--> Publish Delta tables
```

Alternatively, supported Lakeflow capabilities may handle ingestion and orchestration within Databricks.

The right choice depends on:

- Source connectors.
- Organizational integration standards.
- Security and network constraints.
- Existing operational investments.
- Workflow dependencies.
- Monitoring responsibilities.

### **8.4 SQL Server columnstore versus Photon**

| SQL Server columnstore / batch mode                              | Photon                                       |
| ---------------------------------------------------------------- | -------------------------------------------- |
| Analytical storage and execution optimizations within SQL Server | Native analytical execution in Databricks    |
| Column segments and compressed rowgroups                         | Columnar batches from supported data sources |
| Batch-mode execution operators                                   | Native vectorized operators                  |
| Local or database-engine-managed execution                       | Distributed workload execution               |
| SQL Server optimizer                                             | Spark planning integrated with Databricks    |

Both benefit from CPU-efficient analytical operations, but Photon is not a SQL Server columnstore index.

It is an execution engine, whereas a columnstore index also defines a physical storage structure.

### **8.5 Open source versus managed Databricks**

| Capability                | Open-source technologies                           | Managed Databricks                  |
| ------------------------- | -------------------------------------------------- | ----------------------------------- |
| Distributed execution     | Apache Spark                                       | Managed Spark and optimized runtime |
| Transactional lake tables | Delta Lake                                         | Integrated Delta capabilities       |
| Governance                | Open-source catalog solutions and external systems | Managed Unity Catalog               |
| Declarative pipelines     | Apache Spark Declarative Pipelines where supported | Managed Lakeflow pipelines          |
| Orchestration             | Airflow and other alternatives                     | Lakeflow Jobs                       |
| Native Photon engine      | Not part of ordinary open-source Spark             | Databricks capability               |
| Infrastructure            | Self-managed or independently managed services     | Integrated compute services         |

An open data format reduces dependence on a particular storage implementation, but it does not automatically make every proprietary platform service portable.

Production architecture should distinguish:

- Portable data.
- Portable transformation logic.
- Protocol-compatible readers and writers.
- Platform-specific security.
- Platform-specific operational APIs.
- Proprietary execution optimizations.

### **8.6 Workload selection matrix**

| Banking workload                              | Recommended starting point    |
| --------------------------------------------- | ----------------------------- |
| Develop a transformation                      | Notebook compute              |
| Daily scheduled transaction processing        | Job compute or serverless job |
| Dataset dependency management                 | Lakeflow pipelines            |
| Import SQL Server changes                     | Supported ingestion connector |
| Ingest incremental files                      | Auto Loader                   |
| Interactive financial SQL                     | SQL warehouse                 |
| Govern customer tables                        | Unity Catalog                 |
| Store curated transactions                    | Delta tables                  |
| Train a fraud detection model                 | ML-compatible compute         |
| Store source JSON files                       | Unity Catalog volume          |
| Serve low-latency operational account updates | Operational database          |

### **8.7 Classic versus serverless decision guide**

**Does the workload fit supported serverless capabilities?**

Yes

No

**Evaluate serverless**

Networking, identity, latency, cost and feature compatibility

Prefer when requirements are satisfied.

**Evaluate classic**

Required runtime, libraries, compute settings and connectivity

Use where additional control is necessary.

In Free Edition, classic compute is not available. Choose a supported serverless-compatible laboratory or use a local alternative.

For our initial engineering labs, serverless is sufficient. Later lessons will explain where classic infrastructure gives you additional technical control.

## **9. Enterprise banking use cases and capstone architecture**

### **9.1 Proposed Azure Banking Lakehouse**

Operational sources

SQL Server

Payment events

Reference data

**Lakeflow Connect / Event Hubs / File ingestion**

Source-specific extraction and delivery

Azure Databricks + ADLS Gen2

Bronze — Raw banking events

Source identities, LSNs, raw payloads and ingestion metadata

Silver — Validated banking data

Customers, accounts, transactions, references and event history

Gold — Reconciled reporting data

Daily movements, cash-flow metrics, risk aggregates and approved reports

Unity Catalog governance across all layers

Finance BI

Risk analytics

Fraud ML

Proposed enterprise architecture. The current laboratory uses only synthetic fixtures and a small Delta table.

### **9.2 Component-to-workload mapping**

| Banking requirement                       | Databricks component                           |
| ----------------------------------------- | ---------------------------------------------- |
| Capture operational transaction changes   | Lakeflow Connect or approved CDC pipeline      |
| Retain raw source deliveries              | ADLS and governed Bronze storage               |
| Validate schema and transaction amounts   | Spark SQL / PySpark                            |
| Handle updated transaction versions       | AUTO CDC or version-aware Delta MERGE          |
| Maintain historical customer attributes   | Delta and SCD Type 2 processing                |
| Join accounts to customers                | Spark distributed joins                        |
| Publish daily monetary aggregates         | Gold Delta tables                              |
| Run daily processing                      | Lakeflow Jobs                                  |
| Manage pipeline dependencies              | Lakeflow pipelines                             |
| Prevent unauthorized customer-data access | Unity Catalog                                  |
| Provide reporting compute                 | SQL warehouse                                  |
| Track transformation provenance           | Lineage and audit capabilities                 |
| Investigate performance                   | Query profiles and available Spark diagnostics |

### **9.3 Development, testing and production**

A proposed enterprise deployment:

| Environment | Workspace      | Catalog     | Purpose                               |
| ----------- | -------------- | ----------- | ------------------------------------- |
| Development | `banking-dev`  | `bank_dev`  | Development with synthetic/test data  |
| UAT         | `banking-uat`  | `bank_uat`  | Integration and controlled validation |
| Production  | `banking-prod` | `bank_prod` | Approved production workloads         |

These are proposed enterprise names, separate from the Free Edition workspace catalog and our preserved `banking_dev` schema.

Environment isolation requires more than naming conventions.

Production requirements should include:

- Workspace and catalog access controls.
- Separate service identities.
- Controlled deployment.
- Appropriate storage boundaries.
- Network restrictions.
- Secrets management.
- Audit retention.
- Recovery procedures.

### **9.4 Production authorization model**

| Role                     | Bronze                | Silver                | Gold                  |
| ------------------------ | --------------------- | --------------------- | --------------------- |
| Ingestion service        | Controlled write      | None by default       | None                  |
| Data engineering service | Read                  | Controlled write      | Controlled write      |
| Finance analysts         | None by default       | Restricted            | Approved read         |
| Fraud analysts           | Restricted            | Approved datasets     | Approved read         |
| Audit personnel          | Approved audit access | Approved audit access | Approved audit access |
| General business users   | None                  | None by default       | Curated views         |

Actual permissions should follow the organization's approved least-privilege policy.

### **9.5 Worked calculation — enterprise ingestion volume**

Assume:

- 20 million transaction events per day.
- Average raw event size of 750 bytes.

Daily raw volume:

\\[ 20{,}000{,}000\times750 =15\text{ GB} \\]

Annual raw payload:

\\[ 15\times365=5.475\text{ TB} \\]

Average daily arrival rate:

\\[ \lambda=\frac{20{,}000{,}000}{86{,}400} \approx231.48\text{ events/s} \\]

Assume peak arrival rate is five times the average:

\\[ 231.48\times5 \approx1{,}157.4\text{ events/s} \\]

Designing processing capacity only for the average rate would leave inadequate capacity during sustained peaks.

This is where the elastic compute capabilities of Databricks can help, provided the source, network, storage and destination can support the additional processing rate.

The exact capacity must be verified through workload testing.

### **9.6 Correctness boundaries inherited from M01**

The platform does not magically provide correct financial results.

Our future pipeline must still implement:

1. Source ordering.
2. Stable event identity.
3. Idempotency.
4. Checkpoint recovery.
5. Deduplication.
6. Deletion semantics.
7. Schema contracts.
8. Decimal precision.
9. Business timezones.
10. Reference-data integrity.
11. Reconciliation.
12. Publication gates.

Databricks provides capabilities that help implement these responsibilities. It does not remove them.

## **10. Practical laboratories — Databricks Free Edition**

### **10.1 Free Edition versus Free Trial**

These are different offerings.

| Feature                     | Free Edition                      | Free Trial                            |
| --------------------------- | --------------------------------- | ------------------------------------- |
| Primary purpose             | Personal learning and exploration | Business evaluation                   |
| Cost model                  | No-cost within usage limits       | Temporary evaluation credits          |
| Compute                     | Serverless with restrictions      | Broader platform capabilities         |
| Workspaces                  | One                               | Supports broader account capabilities |
| Enterprise networking       | Restricted                        | Configuration-dependent               |
| Support and SLA             | Not included                      | Depends on account arrangements       |
| Recommended for this course | Yes                               | Only when enterprise labs require it  |

Databricks distinguishes the personal learning environment from its business-oriented trial.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



Use synthetic information only. Do not upload real banking transactions, customer identities, credentials or proprietary organizational material to this personal learning account.

### **10.2 Current Free Edition limitations**

The official limitations documentation was last updated on December 23, 2026, and checked for this lesson on December 26, 2026.

| Resource                 | Documented restriction                      |
| ------------------------ | ------------------------------------------- |
| Classic compute          | Not available                               |
| Notebook compute         | Limited serverless resources                |
| SQL warehouse            | One; limited to 2X-Small                    |
| Jobs                     | Up to five concurrent job tasks per account |
| Lakeflow pipelines       | One active pipeline per pipeline type       |
| Workspace and metastore  | One of each per account                     |
| R and Scala              | Unsupported                                 |
| Custom workspace storage | Not supported                               |
| Database CDC connectors  | Listed as unsupported                       |
| Private networking       | Enterprise configuration unavailable        |
| Outbound internet        | Restricted                                  |
| SLA                      | None                                        |
| Usage capacity           | Subject to fair-use limits                  |

When usage quotas are exhausted, compute can become temporarily unavailable until limits reset.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



We will adapt our later labs accordingly.

For example:

```plaintext
Enterprise:
    SQL Server -> Managed CDC connector -> Delta

Free Edition:
    M01 synthetic CDC files -> Ingestion -> Delta
```

The second option teaches ordering, transformations and reconciliation without requiring private SQL Server connectivity.

### **Laboratory 01 — Create your learning workspace**

### **Databricks Free Edition**

Use the official sign-up process for your personal learning environment.Open Databricks Free Edition [Official sign-up and account options](https://docs.databricks.com/aws/en/getting-started/free-trial-vs-free-edition?utm_source=chatgpt.com)

Steps:

1. Open the official Free Edition sign-up page.
2. Create or sign in to your personal account.
3. Complete required account verification.
4. Open the workspace.
5. Confirm that compute is available.
6. Record the workspace's available catalog namespace.

Do not select a paid deployment merely to complete this lesson.

### **Laboratory 02 — Workspace component exploration**

Explore the platform's available interface.

The following is a conceptual workspace inventory, not an exact reproduction of the proprietary Databricks interface.

**Workspace**

Notebooks, files and development assets

**Catalog**

Catalogs, schemas, tables and volumes

**Jobs & Pipelines**

Workflow orchestration and declarative processing

**SQL Editor**

Develop and execute analytical SQL

**SQL Warehouses / Compute**

Inspect available execution resources

**Query History**

Examine previous SQL executions and diagnostics

Record which components are actually visible in your account.

Some navigation labels and capabilities may be grouped differently depending on the workspace version.

### **Laboratory 03 — Map each component to the banking workload**

### **Workspace inventory checklist**

0/8

**Workspace**

Develop banking ingestion and reconciliation notebooks

**Catalog Explorer**

Inspect customers, accounts and transaction tables

**Volumes**

Store M01 source fixtures

**Notebook compute**

Execute PySpark transformations

**SQL warehouse**

Query daily financial aggregates

**Jobs & Pipelines**

Schedule ingestion and reconciliation

**Query History**

Inspect SQL execution and performance

**Unity Catalog**

Govern future banking data access

Mark each item after you locate and understand its role in your actual workspace.

### **Laboratory 04 — Create and run the first notebook**

Suggested notebook name:

```plaintext
lesson07_platform_introduction
```

Suggested cell structure:

```plaintext
Cell 1 — Lesson metadata and environment
Cell 2 — Create demonstration DataFrame
Cell 3 — Execute aggregation
Cell 4 — Inspect execution plan
Cell 5 — Discover writable catalog
Cell 6 — Read M01 golden source
Cell 7 — Create Delta table
Cell 8 — Reconcile expected totals
```

Begin with the small DataFrame from Section 6.2.

Then record:

- Compute type.
- Notebook language.
- Current catalog.
- Current schema.
- Available query diagnostics.
- Spark version if exposed by the environment.

You can attempt:

```python
print(spark.version)
```

Available environment information depends on the managed execution interface.

### **Laboratory 05 — First governed M01 source**

Complete Sections 6.5 through 6.13.

Your intended objects:

```plaintext
<actual_catalog>
└── banking_dev
    ├── landing
    │   └── transactions.jsonl
    └── transactions_m01_baseline
```

The volume holds input files.

The Delta table holds structured, validated data.

Take note of the differences between the two in Catalog Explorer.

### **Laboratory 06 — SQL warehouse verification**

Run:

```sql
SELECT COUNT(*) AS transaction_count
FROM workspace.banking_dev.transactions_m01_baseline;
```

Expected:

```plaintext
100
```

Then:

```sql
SELECT
    currency,
    COUNT(*) AS total_count,
    SUM(signed_amount) AS total_amount
FROM workspace.banking_dev.transactions_m01_baseline
GROUP BY currency
ORDER BY currency;
```

Expected:

| Currency | Total count | Total amount |
| -------- | ----------- | ------------ |
| SGD      | 50          | 480.0000     |
| USD      | 50          | -530.0000    |

Worked derivation:

\\[ SGD=115+365=480 \\]

\\[ USD=-140-390=-530 \\]

### **Expected M01 baseline results**

Native SGD movement

# **+480.0000**

50 transactions

Native USD movement

# **-530.0000**

50 transactions

Previously verified fixture controls. These are expected Databricks results, not newly measured cloud execution results.

This laboratory is the first practical demonstration of notebook compute and SQL warehouse compute operating over the same governed analytical dataset.

### **Laboratory 07 — Inspect execution evidence**

For the SQL aggregation:

1. Locate the query in Query History.
2. Open any available query profile.
3. Examine the execution plan.
4. Identify scan and aggregation operations.
5. Look for applicable shuffle or data exchange information.
6. Record duration and other exposed metrics.
7. Distinguish actual execution metrics from estimated plan properties.

Example evidence log:

| Metric             | Your measured value |
| ------------------ | ------------------- |
| Compute type       | To record           |
| Query duration     | To record           |
| Rows returned      | To record           |
| Input data scanned | If exposed          |
| Files read         | If exposed          |
| Shuffle volume     | If exposed          |
| Photon utilization | If exposed          |

Do not use a 100-row dataset to draw meaningful conclusions about large-scale production performance.

Its purpose is correctness and architecture exploration.

### **Laboratory 08 — Verify rerun and persistence behavior**

After completing the first notebook:

1. Run the table creation and reconciliation cells again.
2. Confirm that the stored table remains at 100 records.
3. Confirm that both-direction content comparisons succeed.
4. Re-run the financial reconciliation.
5. Verify that the original Bronze source file remains available.
6. Where practical, reconnect to compute and query the persistent table.

Expected behavior:

```plaintext
Notebook session state:
    May need recreation

Persistent Delta table:
    Remains available to authorized compute
```

This illustrates the separation between temporary processing state and durable data.

### **Laboratory 09 — Local fallback**

If Free Edition compute is temporarily unavailable, reuse the existing M01 package:

```bash
cd banking-m01

python -m unittest -v
```

And:

```bash
python pipeline.py \
    --fixtures fixtures \
    --db m01.sqlite
```

The local laboratory can still validate the source contract, expected controls and replay behavior.

However, it cannot demonstrate:

- Actual Databricks serverless compute.
- Photon execution.
- Unity Catalog privileges.
- SQL warehouse execution.
- Azure networking.
- Managed Lakeflow services.

Do not treat local success as evidence that these cloud capabilities have been exercised.

### **10.3 Laboratory acceptance and evidence status**

## **Lesson 07 practical evidence**

M01 source package and control totals

Previously verified

M01 regression suite — 18 passes

Previously executed

Platform and Free Edition documentation

Verified

Free Edition account and workspace

Pending your lab

Notebook execution

Pending your lab

First Delta table

Pending your lab

SQL warehouse reconciliation

Pending your lab

Actual cloud query profile

Pending your lab

Milestone M02 will be completed after Lesson 12.

It requires a verified writable catalog, schema, volume, notebook, persisted table, successful rerun and an explained compute selection.

We are establishing those foundations now, not prematurely marking M02 complete.

## **11. Troubleshooting, anti-patterns and engineering best practices**

### **11.1 Common platform issues**

| Symptom                    | Potential cause                                     | Diagnostic / resolution                        |
| -------------------------- | --------------------------------------------------- | ---------------------------------------------- |
| Notebook cannot execute    | No available compute                                | Inspect compute connection and quotas          |
| SQL cannot find table      | Wrong catalog or schema                             | Use fully qualified table names                |
| File path cannot be read   | Incorrect volume or permissions                     | Inspect volume and file location               |
| Table creation denied      | Missing privileges                                  | Use an authorized writable namespace           |
| Temporary view missing     | Different session                                   | Recreate view or query permanent table         |
| Unsupported RDD API        | Serverless limitations                              | Use DataFrame APIs or eligible classic compute |
| Python library unavailable | Restricted environment or installation              | Check supported dependencies                   |
| Notebook results disappear | Session state was reset                             | Rebuild intermediate state                     |
| Table count differs        | Wrong input fixture or stale target                 | Check file manifest and data contents          |
| Incorrect financial totals | Invalid casts, currency or date handling            | Reconcile exact M01 control groups             |
| Slow query                 | Startup, data access, shuffle or execution overhead | Inspect available execution profile            |
| Free Edition unavailable   | Usage quota exhausted                               | Wait for quota reset or continue locally       |

### **11.2 Anti-pattern — treating Databricks as a large Python server**

Incorrect mental model:

```plaintext
Databricks = Cloud Python virtual machine
```

Better mental model:

```plaintext
Databricks = Governed distributed data platform
```

For example:

```python
pdf = spark.table(target).toPandas()
```

This collects data into a local pandas representation and can exhaust available memory for large datasets.

Prefer:

```python
result = (
    spark.table(target)
    .groupBy("currency")
    .agg(F.sum("signed_amount"))
)
```

Perform scalable distributed operations before collecting appropriately bounded results.

### **11.3 Anti-pattern — unnecessary Python UDFs**

Instead of:

```python
from pyspark.sql.functions import udf

@udf("string")
def standardize_currency(value):
    return value.strip().upper()
```

Prefer native Spark expressions:

```python
standardized = df.withColumn(
    "currency",
    F.upper(F.trim("currency"))
)
```

Built-in expressions generally provide better integration with query planning and supported native execution paths.

They also avoid unnecessary Python execution and serialization boundaries.

### **11.4 Anti-pattern — bypassing Unity Catalog**

A developer should not circumvent approved table authorization by attempting to read its underlying storage files directly.

For example, this is generally inappropriate for a governed managed table:

```python
spark.read.parquet(
    "physical_internal_table_location"
)
```

Instead:

```python
spark.table(
    "workspace.banking_dev.transactions_m01_baseline"
)
```

Reading the physical files directly can also ignore Delta's transaction snapshot, producing incorrect results by reading files that are no longer logically active.

Use governed file access for legitimate source volumes and properly configured external storage locations.

### **11.5 Anti-pattern — hardcoding Azure credentials**

Avoid placing credentials in notebooks, source code, SQL statements or Git repositories.

Prefer approved:

- Managed identities.
- Service principals.
- Unity Catalog connections.
- Storage credentials.
- Secret management mechanisms.

For real deployments, identity lifecycle, rotation, revocation and auditability are part of the pipeline's design.

### **11.6 Anti-pattern — assuming serverless automatically minimizes cost**

Serverless reduces infrastructure-management responsibilities.

It does not guarantee the lowest cost under every workload.

Cost depends on:

- Execution duration.
- Workload SKU.
- Data volume.
- Query efficiency.
- Concurrency.
- Startup behavior.
- Refresh frequency.
- Storage and networking.
- Caching.
- Failed or repeated work.

Recommended performance-engineering methodology:

```plaintext
Measure baseline
    |
Change one variable
    |
Repeat controlled workload
    |
Compare output correctness
    |
Compare duration and resource consumption
    |
Decide whether to retain the change
```

We will follow this methodology in later Spark and performance-engineering phases.

### **11.7 Anti-pattern — assuming lineage replaces reconciliation**

Lineage helps explain where data originated and how datasets are connected.

It does not, by itself, prove that the monetary output is correct.

For example, a lineage graph might correctly show that Gold depends on Silver, even if Silver contains duplicate transactions.

Continue to enforce:

- Exact source control totals.
- Event uniqueness.
- Reconciliation.
- Referential integrity.
- Publication quality gates.

### **11.8 Recommended project organization**

As the banking capstone grows, we will use an organization similar to:

```plaintext
banking-lakehouse/
├── docs/
│   ├── architecture/
│   ├── data-contracts/
│   └── runbooks/
├── source-fixtures/
├── notebooks/
│   ├── exploration/
│   ├── bronze/
│   ├── silver/
│   └── gold/
├── src/
│   ├── ingestion/
│   ├── transformation/
│   └── reconciliation/
├── tests/
├── deployment/
└── evidence/
```

This is our proposed future project organization.

For now, retain the existing M01 package as the authoritative fixture and local pipeline baseline.

### **11.9 Production engineering priorities**

For every future Databricks implementation, follow these principles.

| Priority | Principle                 |
| -------- | ------------------------- |
| 1        | Business correctness      |
| 2        | Security and governance   |
| 3        | Transactional reliability |
| 4        | Recoverability            |
| 5        | Reproducibility           |
| 6        | Observability             |
| 7        | Performance               |
| 8        | Cost efficiency           |

A fast pipeline producing incorrect financial results is not a successful data engineering implementation.

## **12. Takeaways, official references and next lesson**

### **12.1 Essential architecture summary**

Databricks

The complete managed data and AI platform

Control plane

Platform coordination and management services

Compute plane

Actual processing of data workloads

Apache Spark

Distributed computation and query planning

Photon

Native vectorized execution of supported operations

Databricks Runtime

Managed software execution environment

Delta Lake

Transactional analytical table format

Unity Catalog

Metadata, governance and access control

Lakeflow Connect

Source data ingestion

Lakeflow pipelines

Declarative data processing

Lakeflow Jobs

Workflow orchestration

SQL warehouse

Compute for SQL analytics

ADLS Gen2

Durable cloud object storage in Azure deployments

The most important architecture distinction is:

> Apache Spark processes the data. Photon accelerates supported processing. Delta Lake manages transactional table state. Unity Catalog governs access. Lakeflow coordinates data engineering workflows. Databricks integrates these capabilities into a managed platform.

### **12.2 Certification domain mapping**

The actual Lesson 07 entry in our master roadmap maps to:

| Objective                                           | Relevance                    |
| --------------------------------------------------- | ---------------------------- |
| **D1 — Databricks Intelligence Platform**           | Direct                       |
| **D1.a — Platform architecture, Delta and catalog** | Direct                       |
| FND — Distributed execution fundamentals            | Supporting engineering depth |
| Ingestion and transformation domains                | Supporting                   |
| Governance and orchestration domains                | Introductory                 |

The roadmap records D1 as 6% of the exam blueprint used when the roadmap was revised. Treat that as a baseline from our roadmap, not a guarantee that the certification blueprint will remain unchanged.

We will verify the current exam guide again during Phase 12.

### **12.3 Official documentation**

Platform capabilities were checked against current official documentation on **December 26, 2026**.

#### **Databricks platform and Azure architecture**

1. [What is Azure Databricks?](https://learn.microsoft.com/en-us/azure/databricks/introduction/?utm_source=chatgpt.com)
2. [Azure Databricks high-level architecture](https://learn.microsoft.com/azure/databricks/getting-started/high-level-architecture?utm_source=chatgpt.com)
3. [Azure Databricks network reference architecture](https://learn.microsoft.com/azure/databricks/security/network/deployment-architecture/?utm_source=chatgpt.com)
4. [Azure Databricks compute overview](https://learn.microsoft.com/en-us/azure/databricks/compute/?utm_source=chatgpt.com)
5. [Compute selection recommendations](https://learn.microsoft.com/azure/databricks/compute/choose-compute?utm_source=chatgpt.com)

#### **Spark, Photon and Delta Lake**

6. [Apache Spark cluster architecture](https://spark.apache.org/docs/latest/cluster-overview.html?utm_source=chatgpt.com)
7. [What is Photon?](https://learn.microsoft.com/azure/databricks/compute/photon?utm_source=chatgpt.com)
8. [Delta Lake on Databricks](https://docs.databricks.com/aws/en/delta?utm_source=chatgpt.com)
9. [Open-source Delta Lake documentation](https://docs.delta.io/?utm_source=chatgpt.com)

#### **Unity Catalog and Azure storage**

10. [What is Unity Catalog?](https://learn.microsoft.com/en-us/azure/databricks/data-governance/unity-catalog?utm_source=chatgpt.com)
11. [Connect ADLS Gen2 external locations](https://learn.microsoft.com/en-us/azure/databricks/connect/unity-catalog/external-locations?utm_source=chatgpt.com)
12. [Work with files in Unity Catalog volumes](https://docs.databricks.com/aws/en/volumes/volume-files?utm_source=chatgpt.com)

#### **Data engineering and Lakeflow**

13. [Data engineering with Databricks](https://docs.databricks.com/aws/en/data-engineering?utm_source=chatgpt.com)
14. [Lakeflow Jobs](https://docs.databricks.com/aws/en/jobs?utm_source=chatgpt.com)
15. [Delta Live Tables migration and naming](https://docs.databricks.com/aws/en/ldp/concepts/where-is-dlt?utm_source=chatgpt.com)

#### **Free Edition and certification**

16. [Databricks Free Edition limitations](https://docs.databricks.com/aws/en/getting-started/free-edition-limitations?utm_source=chatgpt.com)
17. [Databricks Free Edition versus Free Trial](https://docs.databricks.com/aws/en/getting-started/free-trial-vs-free-edition?utm_source=chatgpt.com)
18. [Databricks Certified Data Engineer Associate](https://www.databricks.com/learn/certification/data-engineer-associate?utm_source=chatgpt.com)

### **12.4 Learning progress**

Lessons covered

# **7 / 80**

8.75%

Milestones completed

# **1 / 12**

8.33%

**Phase 01 — Data Engineering Fundamentals**

Lessons 01–06 · M01 completed

**Phase 02 — Databricks Platform Fundamentals**

Lesson 07 covered; workspace lab pending

### **Phase 02 lesson sequence**

| Lesson | Topic                                                                    | Status         |
| ------ | ------------------------------------------------------------------------ | -------------- |
| 07     | Introduction to Databricks & the Data Intelligence Platform              | Theory covered |
| 08     | Databricks Internal Architecture: Control Plane, Compute Plane & Storage | Next           |
| 09     | Workspace, Notebooks, Git Folders & Databricks Utilities                 | Pending        |
| 10     | Databricks Compute Types, Runtime, Serverless & Cost Models              | Pending        |
| 11     | Unity Catalog and data organization fundamentals                         | Pending        |
| 12     | Platform integration and workspace milestone                             | Pending        |

M02 will require actual workspace evidence, including a rerunnable notebook and a verified Delta table.

Today's calculations and execution diagrams are illustrative engineering models. The actual M01 regression evidence comes from our completed local implementation. No live Databricks execution or deployment was claimed in this lesson, and the master roadmap file remains unchanged.

# **Next Lesson**

Phase 02 · Lesson 08 / 80

# **Databricks Internal Architecture: Control Plane, Compute Plane & Storage**

In Lesson 07, we established the platform's major responsibilities. In Lesson 08, we will investigate their infrastructure boundaries, resource lifecycles, security relationships and execution paths in much greater depth.

**Technical topics**

- Account and workspace internal architecture.
- Control plane services.
- Classic compute plane internals.
- Serverless compute plane architecture.
- Driver and worker provisioning.
- Azure resource boundaries.
- Azure VNet integration and private connectivity.
- Secure cluster connectivity.
- Microsoft Entra ID and managed identities.
- ADLS storage access paths.
- Storage credentials and external locations.
- Control plane versus data plane traffic.
- Azure, AWS and GCP architecture comparisons.
- Data residency and shared responsibility.
- End-to-end notebook request execution.
- Failure domains, recovery and enterprise banking isolation.
- Practical Free Edition and enterprise architecture laboratories.

  &#x20;Copy Lesson 08 promptStart Lesson 08&#x20;
