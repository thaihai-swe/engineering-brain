Lesson 10 — Databricks Compute Types, Runtime, Serverless & Cost Models
Phase 02 — Databricks Platform Foundations

In Lesson 08, we learned how the Databricks control plane, compute plane and storage architecture interact.

In Lesson 09, we developed a parameterized banking reconciliation notebook, reused the actual M01 banking fixtures, performed 11 successful regression tests and demonstrated reproducibility from a clean Git clone.

In this lesson, we investigate the infrastructure that executes those notebooks and data pipelines.

The central engineering question is:
How do we select, configure and operate Databricks compute resources to satisfy workload performance, reliability, security and cost requirements?

Choosing compute is not simply a matter of selecting a larger virtual machine. It requires understanding execution architecture, workload characteristics, resource bottlenecks, concurrency, provisioning latency and billing behavior.
1. Learning objectives, prerequisites and certification relevance
1.1 Learning objectives
Engineering domain	Learning outcome
Compute architecture	Understand classic and serverless compute
Cluster internals	Understand drivers, workers, executors and task execution
Interactive compute	Select resources for notebook development
Job compute	Configure production-oriented workload execution
SQL warehouses	Understand warehouse sizing, concurrency and scaling
Databricks Runtime	Understand runtime components, compatibility and LTS releases
Spark Connect	Understand client-server distributed execution
Access modes	Understand multi-user isolation and dedicated compute
Photon	Understand native vectorized query execution
Resource sizing	Estimate CPU, memory, disk and network requirements
Autoscaling	Understand elastic resource allocation and its limitations
Provisioning	Understand instance pools, startup and termination
Spot instances	Understand discounted but interruptible infrastructure
Cost engineering	Calculate DBUs, infrastructure costs and cost per workload
Banking architecture	Select compute configurations for enterprise banking pipelines
1.2 Prerequisites
This lesson directly depends on Lessons 08 and 09.

We will also reuse concepts established during Phase 01:
- OLTP, OLAP, batch and streaming workloads.
- Cloud object storage.
- Parquet and columnar data processing.
- ETL, ELT and incremental processing.
- Idempotency and financial reconciliation.
Existing banking artifacts
Artifact	Purpose
M01 golden baseline	100 deterministic banking transactions
M01 normal dataset	20,000 synthetic transactions
M01 CDC batches	114 change-event deliveries across four batches
Lesson 09 notebook	Parameterized baseline reconciliation
Lesson 09 Python reference	Independent verification of financial aggregates
Lesson 09 regression suite	Automated correctness validation
We will preserve these artifacts. Compute experiments must not change their financial semantics.
1.3 Certification mapping
According to our Databricks Data Engineering Master Roadmap v2.0, Lesson 10 principally maps to D1 — Databricks Intelligence Platform.
Topic	Certification relevance
Identify appropriate compute for a workload	High
Serverless versus classic compute	High
Interactive versus automated workloads	High
SQL warehouse selection	High
Compute configuration	High
Photon and performance optimization	Supporting
DBU calculations and capacity planning	Supplementary engineering knowledge
JVM memory, executor internals and scaling mathematics	Supplementary engineering knowledge
We will go considerably deeper than the Associate examination requires.
1.4 Execution environments
Environment	Available experiments
Databricks Free Edition	Serverless notebooks, SQL warehouses and supported jobs
Enterprise Azure Databricks	Classic compute, VM selection, access policies, pools and spot configurations
Local Python environment	Banking correctness tests and analytical sizing models
Our calculations will be explicitly identified as illustrative estimates rather than actual cloud billing or measured Databricks performance.
2. Fundamental concepts and terminology
2.1 What is Databricks compute?
Databricks compute is the collection of execution resources used to process data, execute code and run analytical workloads.

A compute environment may provide:
- CPU cores.
- Main memory.
- Local disk capacity.
- Network bandwidth.
- Spark execution services.
- Python execution environments.
- SQL query execution.
- Storage access and security enforcement.
The compute environment is separate from the persistent lakehouse storage system.
Databricks workspace
Notebooks · Jobs · SQL queries · Pipelines
Classic compute
Customer-configured infrastructure

Serverless compute
Databricks-managed infrastructure


Persistent lakehouse storage
Delta Lake · Unity Catalog · ADLS · S3 · GCS

Because storage and compute are separated, terminating a cluster does not ordinarily delete committed lakehouse tables or persistent volume files.

It does, however, remove the execution resources and potentially their transient local state.
2.2 Compute classification
There are several independent dimensions of compute classification.
Dimension	Examples
Infrastructure management	Classic, serverless
Workload lifecycle	Interactive, automated job, pipeline
Execution interface	Notebook, Python task, SQL warehouse
Security isolation	Standard, dedicated
Resource allocation	Fixed-size, autoscaling
Execution engine	Spark JVM operators, Photon operators
Instance procurement	On-demand, spot
Runtime software	LTS runtime, feature runtime, managed serverless environment
These classifications must not be confused.

For example, both an interactive notebook and an automated job may use serverless compute. Serverless does not mean interactive, and classic does not mean automated.
2.3 Databricks compute taxonomy
Compute selection landscape
Classic compute
All-purpose
Interactive development
Jobs
Automated tasks
Pipeline compute
Managed data pipelines


Serverless compute
Notebooks
Interactive execution
Jobs
Managed task execution
Pipelines
Managed pipeline infrastructure



SQL warehouses
Classic

Pro

Serverless




Azure Databricks currently recommends serverless compute for most compatible notebook, job and pipeline workloads, while retaining classic compute for workloads requiring particular configurations, APIs or infrastructure capabilities. 

Microsoft Learn

2.4 Important vocabulary
Term	Definition
Node	A physical or virtual computational resource
Cluster	A collection of cooperating compute resources
Driver	Coordinates Spark application execution
Worker	Node providing distributed execution capacity
Executor	Process or execution component running Spark tasks
Task	Unit of distributed execution
Partition	Logical subdivision of a distributed dataset
vCPU	Virtual CPU exposed to an operating system
Runtime	Software environment used to execute workloads
DBU	Databricks Unit, used to meter platform consumption
SQL warehouse	Compute endpoint specialized for SQL workloads
Autoscaling	Dynamic adjustment of execution capacity
Auto-termination	Automatic shutdown of inactive compute
Instance pool	Collection of reusable provisioned instances
A worker node and a Spark executor are related concepts, but they are not synonymous. The executor is an execution process or service component; the worker is the infrastructure hosting that execution.

A Spark partition is also not a CPU core. Partitions represent divisions of data or computation, while CPU cores represent processing capacity.

These distinctions will become important when sizing distributed workloads.
3. Problem statement — Why compute engineering matters
3.1 Enterprise banking workload characteristics
Imagine our banking lakehouse eventually handles the following workloads.
Workload	Data volume	Frequency	Primary requirement
Transaction ingestion	50 million records	Daily	Throughput
Payment monitoring	Continuous event stream	Continuous	Low latency
Daily reconciliation	500 GB	Daily	Financial correctness and completion deadline
Regulatory reporting	3 TB	Monthly	Predictable completion
BI dashboards	Hundreds of queries	Throughout the day	Concurrency and response time
Data engineering development	Variable	Business hours	Fast feedback
Historical reprocessing	10 TB	Occasionally	Cost efficiency
These workloads have fundamentally different resource requirements.

A cluster optimized for interactive experimentation may not be appropriate for a mission-critical nightly reconciliation process.

Likewise, a SQL warehouse supporting hundreds of analysts may be poorly suited to executing a specialized Python application with custom system dependencies.
3.2 The single-cluster anti-pattern
A common early implementation uses one large, permanently running cluster for every workload.
Developers

ETL jobs

BI queries


Shared permanent cluster
CPU contention · memory contention · overlapping jobs
Shared banking lakehouse

Problems include:
- Unpredictable execution performance.
- Resource contention between unrelated users.
- Increased blast radius during failures.
- Dependency conflicts.
- Difficulty attributing costs to business workloads.
- Idle infrastructure expenses.
- Greater operational risk during configuration changes.
3.3 Workload-oriented compute architecture
A better architecture separates workloads according to their requirements.
Development
Interactive notebooks

Production ETL
Scheduled jobs

Analytics
BI and reporting


Notebook compute

Job compute

SQL warehouse


Shared governed lakehouse storage


This architecture allows the same governed data to be processed by independent execution environments.

It also demonstrates a major advantage of separating storage and compute.
3.4 The engineering optimization objective
The cheapest cluster is not necessarily the cluster with the lowest hourly rate.

For a banking workload, we might formulate the problem as:
\[
\min C_{\text{successful workload}}
\]

Subject to:
\[
T_{p95}\leq T_{\text{deadline}}
\]

\[
Availability\geq Availability_{\text{required}}
\]

\[
ReconciliationErrors=0
\]

Where:
- \(C\) is the total cost of completing a valid workload.
- \(T_{p95}\) is the 95th-percentile completion time.
- The availability constraint represents operational requirements.
- Financial correctness is a required condition, not an optional optimization.
A lower-cost run that produces incorrect regulatory results is not a successful optimization.
4. Databricks compute architecture and internal mechanisms
4.1 Classic compute architecture
On Azure Databricks, classic compute is provisioned within the customer-side cloud infrastructure boundary, unlike serverless compute, which uses infrastructure managed by Databricks.

With classic compute, engineers configure resources such as worker types, driver types, runtime versions and supported performance settings. 

Microsoft Learn

Databricks-managed control plane
Workspace services · job scheduling · resource coordination
Compute provisioning and control
Customer-side Azure compute boundaryDriver node
Scheduling · coordination · application state


Worker 1
ExecutorCPU · RAM · disk

Worker 2
ExecutorCPU · RAM · disk

Worker 3
ExecutorCPU · RAM · disk


Worker-to-worker data exchange where required
Azure Data Lake Storage
Persistent tables and files

This is a logical topology. The precise location of individual application services, Python execution processes and security boundaries depends on the access mode and runtime.
4.2 What is the Spark driver?
The driver coordinates the Spark application.

Its responsibilities typically include:
1. Receiving DataFrame or SQL operations.
2. Creating and coordinating query execution plans.
3. Dividing computations into stages.
4. Scheduling distributed tasks.
5. Tracking task and executor status.
6. Coordinating retries.
7. Managing application-level metadata.
8. Receiving requested execution results.
Driver components
Spark Driver
│
├── SparkSession / SQL execution context
│
├── Query optimizer
│   ├── Logical plan analysis
│   ├── Logical optimization
│   └── Physical plan selection
│
├── DAGScheduler
│   ├── Stage construction
│   └── Shuffle dependencies
│
├── TaskScheduler
│   ├── Task placement
│   ├── Resource coordination
│   └── Task retry management
│
└── Application state and execution results


This diagram represents the conventional Spark application model rather than a promise that every internal component is directly accessible through Databricks APIs.
4.3 What is a worker?
A worker provides the infrastructure used to execute distributed work.

Its resources include:
- Virtual CPU cores.
- Physical memory exposed to the VM.
- Local and attached storage.
- Network interface capacity.
- Executor processes and execution services.
Worker nodes may perform:
- Reading source data.
- Decompression.
- Column decoding.
- Filtering.
- Join processing.
- Sorting.
- Aggregation.
- Shuffle exchange.
- Writing output files.
4.4 What is a Spark executor?
In the conventional Spark model, an executor is a process that runs tasks assigned by the driver and manages execution-related resources.
Illustrative worker with 8 vCPUs
Executor execution capacity
Core 1

Core 2

Core 3

Core 4

Core 5

Core 6

Core 7

Core 8


Executor heap and execution memory
Native memory, memory overhead and Python processes
Operating system and supporting services

The exact resource split depends on runtime configuration, execution engine and reserved system resources.
Databricks classic compute commonly uses worker-level execution resources corresponding to the configured worker nodes. Do not assume you can independently control arbitrary executor layouts in every managed compute environment.
4.5 Driver failure versus worker failure
This distinction is fundamental to distributed systems.
Worker failure
Driver
  ├── Worker 1: Healthy
  ├── Worker 2: Failed
  └── Worker 3: Healthy


Spark may recover by:
- Retrying failed tasks.
- Recomputing lost intermediate data.
- Rescheduling work on healthy executors.
- Acquiring replacement workers where supported.
However, recovery increases execution time and may require additional shuffle processing.
Driver failure
Driver: Failed
  ├── Worker 1
  ├── Worker 2
  └── Worker 3


The application loses its central execution coordinator. The current application attempt may fail, and a job-level retry or restart may be needed.
Failure domain comparison
Failure	Likely effect	Engineering response
Worker process exits	Some distributed tasks fail	Task retry or recomputation
Worker VM removed	Execution and local shuffle data may be lost	Replacement and recovery
Driver process exits	Application attempt may fail	Job retry or restart
Python client fails	Interactive execution context may be lost	Reinitialize notebook
Cloud storage temporarily unavailable	Read/write operations fail	Bounded retries and recovery
UC permission revoked	Authorized operation no longer succeeds	Correct permissions; do not bypass
Regional infrastructure failure	Multiple resources may become unavailable	Disaster recovery design
Spark retry mechanisms do not make arbitrary external side effects exactly-once. The application must still be engineered for replay safety.
4.6 Serverless compute architecture
Serverless compute changes the infrastructure management boundary.
Workspace and workload definition
Notebook · Job · Pipeline
Databricks-managed serverless compute boundaryExecution orchestration
Resource allocation and workload isolation
Managed Spark execution service

Execution capacity

Execution capacity

Execution capacity


Physical infrastructure allocated and managed by the platform
Governed storage
Unity Catalog authorization

The preceding illustration is conceptual. Databricks does not expose the complete proprietary serverless resource scheduler or physical execution topology.

With serverless compute, Databricks takes responsibility for resource provisioning and scaling, while the customer remains responsible for correct business logic, authorized data access and appropriate workload configuration. 

Microsoft Learn

Serverless does not mean servers do not exist
Physical servers and execution resources still exist.

The term describes a managed operational model in which the customer does not directly provision and administer the underlying compute fleet.
4.7 Classic versus serverless architecture
Capability	Classic	Serverless
Select worker VM type	Yes	Managed
Select driver VM type	Yes	Managed
Configure node count	Yes	Managed for serverless notebooks/jobs
Configure infrastructure scaling	Yes	Managed
Choose classic Runtime version	Yes	Server runtime managed
Manage client environment	Yes	Environment versions
Use custom init scripts	Supported in applicable configurations	Not supported
Use unrestricted SparkContext/RDD APIs	Available on compatible dedicated compute	No
Provision cloud VMs in customer account	Generally yes	No
Operate instance pools	Supported	Not exposed as customer-managed serverless pools
Infrastructure management overhead	Higher	Lower
The serverless notebook/job limitations are documented separately because compatibility evolves over time. 

Microsoft Learn

4.8 Spark Connect architecture
We introduced Spark Connect in Lesson 09. Here we examine why it matters for compute selection.

Traditional Spark:
Python application
        │ Py4J
        ▼
Driver JVM
        │
        ▼
Distributed executors


Spark Connect:
Python client
        │
Build unresolved logical plan
        │
        ▼ gRPC
Remote Spark server
        │
Analyze and optimize
        │
        ▼
Distributed execution


Important engineering consequences
- Python client code is separated from the remote Spark execution service.
- Spark plans can be transmitted without exposing direct JVM internals.
- Some errors may be deferred until execution.
- Low-level execution APIs may be unavailable.
- Client environment versions can be managed independently of server upgrades.
For example, the following code works through the portable DataFrame API:
df = spark.range(1_000_000)

df.groupBy().sum("id").show()


But this conventional low-level Spark pattern is unsuitable for serverless compute:
sc = spark.sparkContext

rdd = sc.parallelize([1, 2, 3])


Our Lesson 09 banking notebook therefore intentionally uses DataFrame transformations rather than RDD-specific operations.
5. Detailed technical explanation
5.1 Classic all-purpose compute
All-purpose compute is commonly used for interactive activities.

Examples include:
- Notebook development.
- Investigating data quality problems.
- Exploring new datasets.
- Interactive performance troubleshooting.
- Developing Python or SQL transformations.
- Collaborative engineering sessions.
Lifecycle
Create compute definition
Provision driver and workers
Attach notebooks
Execute interactive workloads
Become idle
Automatically terminate or stop

An interactive cluster can remain running between execution requests.

This reduces repeated provisioning delays, but may result in idle resource costs.
Benefits
- Convenient for exploration.
- Allows repeated notebook execution.
- Can support specialized dependencies.
- Allows explicit infrastructure configuration.
- Can serve multiple authorized users in standard access mode.
Disadvantages
- Idle costs.
- Shared resource contention.
- Potentially inconsistent session environments.
- Less predictable production isolation.
- Increased operational management.
5.2 Classic jobs compute
Classic jobs compute is configured for automated workload execution.

Instead of maintaining an interactive cluster indefinitely, a job can provision compute for its tasks and release it when no longer required.
Scheduled job triggered
          │
          ▼
Provision job compute
          │
          ▼
Initialize runtime and dependencies
          │
          ▼
Execute job tasks
          │
          ▼
Record execution outcome
          │
          ▼
Release job compute


A job may also share an appropriately configured job compute resource between tasks in the same run, reducing repeated initialization overhead.
Fresh job compute versus existing all-purpose compute
Property	Classic jobs compute	Existing all-purpose compute
Typical purpose	Automated production workloads	Interactive development
Startup	May provision resources	May already be running
Workload isolation	Generally stronger lifecycle isolation	Shared with interactive work
Idle lifetime	Limited by job lifecycle	Can remain active
Cost attribution	More straightforward	May be shared
Runtime state	Newly initialized when compute is created	Existing shared infrastructure
Recommendation	Preferred classic option for automated workloads	Generally avoid for production jobs
Azure Databricks recommends using jobs compute rather than all-purpose compute for classic automated workloads, unless a specific exception justifies the latter. 

Microsoft Learn

5.3 Serverless notebooks and jobs
Serverless compute removes most manual infrastructure configuration.

For interactive notebooks, the platform handles the environment and execution capacity rather than requiring you to pick worker instances.

For jobs, the available performance modes are particularly important.
Property	Performance-optimized mode	Standard mode
Main priority	Fast startup and execution feedback	Reduced consumption
Typical startup	Under a minute	Around 4–6 minutes
DBU consumption	Can be higher	Generally lower
Suitable for	Time-sensitive runs	Scheduled workloads with slack
Default for new serverless jobs	Yes	Must be selected explicitly
These are documented typical behaviors, not guaranteed startup SLAs. The performance mode setting applies to supported serverless jobs and pipelines, not interactive notebooks. 

Microsoft Learn+1

Banking example
A reconciliation pipeline has:
- Completion deadline: 06:00.
- Scheduled start: 04:00.
- Processing time: approximately 25 minutes.
- Available scheduling margin: 95 minutes.
Standard mode should be evaluated because the workload can potentially accommodate additional provisioning latency.

A fraud investigation workflow triggered by an analyst who needs an immediate result may favor performance-optimized mode.

The final choice must be based on representative measurements rather than mode names alone.
5.4 SQL warehouses
A SQL warehouse is a managed compute endpoint specialized for executing SQL workloads.

It is not itself a data warehouse database containing all the tables.
SQL clients / BI tools
        │
        ▼
Databricks SQL warehouse
        │
        ▼
Query planning and execution
        │
        ▼
Governed Delta tables and files


The same Unity Catalog table can be queried by multiple authorized warehouses.
SQL warehouse types
Feature	Classic	Pro	Serverless
Compute placement on Azure	Customer-side	Customer-side	Databricks-managed
Photon	Supported	Supported	Supported
Predictive IO	No	Yes	Yes
Intelligent Workload Management	No	No	Yes
Startup behavior	Generally slower	Generally slower	Generally faster
Custom networking requirements	Applicable	Applicable	Managed networking capabilities
Recommended use	Basic workloads or constraints	Specialized networking requirements	Most SQL BI and analytics
These are the three conventional warehouse types covered by our roadmap. Current Databricks products may also offer preview or specialized warehouse options. Those are not required for our foundational implementation. 

Microsoft Learn

5.4.1 SQL warehouse size versus cluster count
Two independent configuration dimensions are important.
Scale up
XS
L


Increase the resources of an individual warehouse cluster.

Scale out
Cluster 1

Cluster 2

Cluster 3

Cluster 4



Add more clusters to serve simultaneous query demand.


Increasing warehouse size can help individual intensive queries by providing more resources.

Increasing cluster count primarily improves workload concurrency by providing more execution capacity across queries.

It does not necessarily distribute one query across every additional warehouse cluster.

For serverless SQL warehouses, Intelligent Workload Management considers query demands and available resources when admitting and scheduling queries. 

Microsoft Learn

5.4.2 SQL warehouse concurrency calculation
Suppose a banking BI platform receives:
- Query arrival rate: 12 queries per second.
- Average active query execution time: 4 seconds.
By Little's Law:
\[
L=\lambda W
\]

\[
L=12\times4=48
\]

The average number of queries executing concurrently is approximately 48, assuming a stable system and excluding time spent waiting before execution.

If representative tests establish that one warehouse cluster can handle 10 concurrent queries at the required response time:
\[
Clusters_{minimum}=\left\lceil\frac{48}{10}\right\rceil=5
\]

To target approximately 80% utilization:
\[
Clusters=
\left\lceil\frac{48}{10\times0.8}\right\rceil=6
\]

Six clusters would be an initial analytical estimate, not a final Databricks configuration recommendation.

Actual query concurrency depends on:
- Query complexity.
- Memory requirements.
- Warehouse size.
- Arrival patterns.
- Result caching.
- Data caching.
- Intelligent Workload Management.
- Long-running queries.
- Tenant and account restrictions.
5.4.3 Query latency decomposition
\[
T_{response}=
T_{startup}+T_{queue}+T_{compile}+T_{execute}+T_{fetch}
\]

A SQL query that appears slow may be waiting for compute resources rather than executing a slow physical plan.

This distinction is essential when troubleshooting banking dashboards.
5.5 Databricks Runtime
Databricks Runtime, commonly abbreviated DBR, is a packaged software execution environment.

It contains more than Apache Spark.
Databricks Runtime
│
├── Operating system and supporting services
├── Java runtime
├── Apache Spark
│   ├── Spark Core
│   ├── Spark SQL
│   ├── DataFrame APIs
│   └── Structured Streaming
│
├── Delta Lake integration
├── Databricks platform extensions
├── Security and governance integration
├── Python and Scala environments
├── Standard libraries
├── Storage connectors
└── Optional execution acceleration


The exact component versions vary by Databricks Runtime release.
5.5.1 Databricks Runtime versus Apache Spark version
They are different versioning systems.
Databricks Runtime example	Apache Spark foundation
DBR 16.4 LTS	Spark 3.5.2
DBR 17.3 LTS	Spark 4.0.0
These are documented release examples, not a claim that either is the latest available runtime. 

Microsoft Learn+1

Two workloads using the same major Spark version may still behave differently if their Databricks Runtime, dependencies or configuration differ.
5.5.2 Long-term support
LTS means Long-Term Support.

An LTS release is intended to provide a more stable upgrade target and a defined support lifecycle.

Databricks documents runtime support phases, including ongoing stability and security updates and eventual end of support. Consult the current lifecycle and release notes rather than assuming that an older LTS version remains supported forever. 

Microsoft Learn

Recommended production upgrade process
Current approved runtime
         │
         ▼
Run regression suite
         │
         ▼
Run representative workloads on candidate runtime
         │
         ▼
Compare correctness, plans and resource consumption
         │
         ▼
Security and operational approval
         │
         ▼
Deploy to production
         │
         ▼
Monitor and retain rollback capability


For banking systems, a runtime upgrade should be treated as a controlled software change.
5.5.3 Runtime compatibility risks
Component change	Potential impact
Spark version	SQL behavior or optimizer changes
Python version	Package and ABI compatibility
Scala version	Binary compatibility for Scala and Java-related artifacts
Java version	JVM and library behavior
Delta features	Table protocol and client compatibility
Python libraries	Transformation semantics and dependency conflicts
Security configuration	Access behavior
ANSI mode	Invalid casts and arithmetic overflow behavior
Consider:
spark.sql("""
    SELECT CAST('invalid-number' AS INT)
""")


Depending on SQL configuration, an invalid conversion may raise an error rather than returning a null value.

For explicitly tolerant conversion:
SELECT TRY_CAST('invalid-number' AS INT);


This produces a null result where the conversion is invalid.

In a financial pipeline, however, returning null must be accompanied by data validation and rejection logic. Silently accepting malformed monetary data is not an appropriate optimization.
5.5.4 Serverless environment versions
Serverless compute uses a Databricks-managed server runtime. The notebook or job can select a supported client environment version.

The environment version establishes a compatible Python and library environment, including the Spark Connect client interface, while Databricks can update the server independently.

Documented examples include:
Serverless environment	Python	Databricks Connect
Version 3	3.12.3	16.4.2
Version 4	3.12.3	17.3.2
Version 5	3.12.3	18
Version 6	3.12.3	19
These are selected examples from the official environment-version documentation, which currently specifies a three-year support lifecycle for these environments. 

Microsoft Learn

Important reproducibility distinction
Pinning a serverless environment version is not the same as pinning the entire server-side execution engine indefinitely.

For our banking pipeline, we should additionally record:
- Source data hash or Delta snapshot.
- Git commit.
- Environment version.
- Business parameters.
- Relevant SQL settings.
- Regression results.
- Observed runtime behavior.
5.6 Compute access modes and security isolation
A compute access mode controls how users and workloads share execution resources and how their execution is isolated.
5.6.1 Standard access mode
Formerly associated with shared access-mode terminology, standard compute is intended for sharing compute among authorized users while providing workload isolation.
Engineer A

Engineer B


Shared physical compute
Isolated workload A

Isolated workload B



Unity Catalog data authorization

Suitable for most general-purpose data engineering workloads and collaborative development.

Access to underlying machine resources and some low-level APIs is restricted.
5.6.2 Dedicated access mode
Dedicated compute is assigned to a particular principal. Supported configurations can also provide group assignment.

It is useful when a workload requires capabilities unavailable in standard mode, such as:
- Certain RDD operations.
- Specialized machine-learning environments.
- R support.
- GPU resources.
- Low-level machine access.
Dedicated compute has its own requirements and limitations, including runtime-dependent fine-grained access control support. 

Microsoft Learn

5.6.3 Security decision matrix
Requirement	Standard	Dedicated
Team collaboration	Preferred	Only if justified
General ETL	Preferred	Supported
Workload isolation between attached users	Designed for it	Assigned principal model
Direct RDD access	Restricted	Supported where compatible
Specialized GPU/ML workload	Limited	Often appropriate
Native system dependencies	Restricted	More flexibility
Enterprise banking least privilege	Apply	Apply
Access mode does not replace Unity Catalog permissions.

In banking environments, authorization must be enforced at multiple boundaries:
1. Workspace access.
2. Compute attachment and management permissions.
3. Job execution identity.
4. Unity Catalog privileges.
5. Cloud identity and storage permissions.
6. Network connectivity rules.
5.6.4 Important operational distinction
Do not confuse:
- Standard access mode: a compute security and isolation model.
- Standard serverless performance mode: a cost/performance configuration for supported serverless workloads.
They solve entirely different problems.
5.7 Photon execution engine
Photon is the Databricks native query execution engine. It accelerates supported SQL and DataFrame operations using a vectorized C++ implementation. Spark's Catalyst optimizer remains part of the planning architecture. 

Microsoft Learn

5.7.1 Spark execution without Photon
Conceptually:
SQL / DataFrame API
        │
        ▼
Catalyst optimizer
        │
        ▼
Spark physical plan
        │
        ▼
JVM execution operators
        │
        ▼
Output


Traditional Spark execution already includes important optimizations such as whole-stage code generation, vectorized file readers and optimized binary row representations.

It would be inaccurate to characterize the entire non-Photon Spark engine as a naive row-by-row interpreter.
5.7.2 Spark execution with Photon
SQL / DataFrame API
        │
        ▼
Catalyst optimizer
        │
        ▼
Physical execution plan
        │
        ├── Supported operators → Photon native execution
        │
        └── Unsupported operations → Supported fallback path
        │
        ▼
Output


5.7.3 Vectorized execution
Consider this expression:
amount * exchange_rate


A conceptual scalar execution processes one value at a time.

A vectorized execution processes a batch of values together.
Scalar processing
100
× 1.25125


200
× 1.25250


300
× 1.25375


400
× 1.25500



Vectorized processing
100
200
300
400

Batch multiplication
125
250
375
500

Conceptual illustration of data-level parallelism, not an actual trace of Photon instructions.
Potential benefits include:
- Better CPU cache behavior.
- Reduced per-value processing overhead.
- SIMD instruction utilization.
- Efficient columnar memory layouts.
- Reduced JVM garbage-collection overhead for native operators.
5.7.4 SIMD worked calculation
Suppose a CPU supports 256-bit vector operations and the computation uses 64-bit numeric values.

The theoretical number of values per vector is:
\[
256/64=4
\]

For 100 million values, the idealized number of scalar arithmetic operations is:
\[
100,000,000
\]

The corresponding idealized vector arithmetic instruction count is:
\[
100,000,000/4=25,000,000
\]

This describes a simplified four-lane arithmetic model.

It does not imply a guaranteed 4× query speedup. Actual performance depends on CPU architecture, supported types, null handling, memory bandwidth, branch behavior and operation-specific implementation.

Exact decimal financial arithmetic may use representations and instruction sequences different from the simple 64-bit example.
5.7.5 Photon operator coverage
Operations commonly benefiting from Photon include supported:
- File scans.
- Filters.
- Projections.
- Hash joins.
- Aggregate operations.
- Sort operations.
- Delta write processing.
- SQL expressions.
Unsupported expressions or operations may fall back to the Spark execution path.

Python UDF execution is particularly important: arbitrary Python application logic does not automatically become native Photon code.
Banking example
Prefer native Spark expressions:
from pyspark.sql import functions as F

df = df.withColumn(
    "signed_amount",
    F.when(
        F.col("direction") == "CREDIT",
        F.col("amount").cast("decimal(18,4)")
    ).otherwise(
        -F.col("amount").cast("decimal(18,4)")
    )
)


Over implementing the same simple transformation through a Python UDF.

Native expressions allow the execution engine to reason about the computation, optimize it and potentially use Photon where supported.
5.7.6 Photon versus SQL Server batch mode
Characteristic	SQL Server batch mode	Databricks Photon
Objective	Efficient analytical operator execution	Accelerated lakehouse query execution
Processing approach	Batch-oriented operators	Native vectorized operators
Optimizer	SQL Server optimizer	Catalyst and Databricks extensions
Storage commonly accessed	Rowstore or columnstore engine	Lakehouse files and tables
Execution infrastructure	SQL Server instance and supported distributed platforms	Databricks distributed compute
Guaranteed acceleration for every operator	No	No
Your SQL Server columnstore and batch-mode experience provides a useful foundation for understanding Photon.

However, Photon and SQL Server batch mode are different implementations, not identical engines.
5.8 CPU sizing and distributed task capacity
5.8.1 Basic CPU capacity
Assume a classic compute configuration contains:
- 1 driver with 8 vCPUs.
- 4 workers with 8 vCPUs each.
Total provisioned CPU capacity:
\[
CPU_{total}=8+(4\times8)=40
\]

Worker processing capacity:
\[
CPU_{workers}=4\times8=32
\]

For the conventional distributed Spark model, the driver primarily coordinates the work. We should not automatically count its cores as additional worker task capacity.

If one task requires one CPU slot, and all 32 worker slots are available, the idealized maximum concurrent task count is approximately 32.
Task waves
Suppose a stage contains 200 equally sized tasks.
\[
Waves=\left\lceil\frac{200}{32}\right\rceil=7
\]

If every task takes 10 seconds:
\[
T_{stage}\approx7\times10=70\text{ seconds}
\]

This omits scheduler overhead, resource contention, variability, I/O and shuffle delays.
Interactive Spark task-capacity simulator
Idealized CPU-bound stage with equally sized tasks, one CPU slot per task and no scheduling overhead.Number of workers4

vCPUs per worker481632

Stage tasks200

Average task duration10 sec

Task slots32

Task waves7

Stage time70s


Wave 132 tasks

Wave 232 tasks

Wave 332 tasks

Wave 432 tasks

Wave 532 tasks

Wave 632 tasks

Wave 78 tasks



5.8.2 Partition count matters
Suppose a workload contains only eight partitions, while the cluster provides 32 task slots.

Maximum utilization from that stage:
\[
Utilization=\frac{8}{32}\times100=25\%
\]

Adding more workers will not make the eight existing tasks run on 64 independent cores.

You must examine the relationship between dataset partitioning and available execution resources.
5.8.3 Amdahl's Law
Not every part of an application can execute in parallel.

If 10% of a workload is effectively serial:
\[
Speedup(N)=\frac{1}{0.1+\frac{0.9}{N}}
\]

With 8 equivalent processing units:
\[
S(8)=\frac{1}{0.1+0.1125}\approx4.71
\]

With 32:
\[
S(32)=\frac{1}{0.1+0.028125}\approx7.80
\]

03691213671106128













Even with unlimited processors, this model cannot exceed a 10× speedup.

Driver-bound operations, serialized external calls and unavoidable coordination costs are examples of constraints that can limit scaling.
5.9 Memory sizing and execution memory
5.9.1 Memory is not one interchangeable pool
A VM containing 64 GiB of physical RAM does not provide an unrestricted 64 GiB Spark execution heap.

Memory is consumed by different components.
Illustrative 64 GiB worker memory budget
40 GiB

12

8


JVM heap

40 GiB

Native/Python/overhead allowance

12 GiB

OS and supporting services

8 GiB

Additional headroom

4 GiB

Planning assumptions only. This is not a Databricks default memory allocation.
5.9.2 Spark unified memory model
In conventional JVM-based Spark execution, unified memory includes areas used for execution and storage.

Conceptually:
Executor JVM heap
│
├── Reserved memory
├── User and internal memory
└── Unified memory region
    ├── Execution memory
    │   ├── Hash tables
    │   ├── Sorting
    │   └── Aggregation
    │
    └── Storage memory
        ├── Cached partitions
        └── Cached blocks


A simplified upstream Spark model is:
\[
M=(H-R)\times f
\]

Where:
- \(H\) is executor JVM heap.
- \(R\) is reserved memory.
- \(f\) is the configured memory fraction.
For example:
- Heap: 40 GiB.
- Reserved memory: 300 MiB.
- Memory fraction: 0.6.
\[
M=(40-300/1024)\times0.6
\]

\[
M\approx23.82\text{ GiB}
\]

This is an illustrative JVM Spark memory calculation, not the complete memory manager used by every Databricks runtime, serverless environment or Photon operator.
5.9.3 Memory per concurrent task
Suppose the execution resource has an effective 24 GiB working-memory budget for concurrent tasks.

With eight active tasks:
\[
M_{task,average}=24/8=3\text{ GiB}
\]

With sixteen active tasks:
\[
M_{task,average}=24/16=1.5\text{ GiB}
\]

This demonstrates an important trade-off: increasing task concurrency without increasing memory can reduce memory available per task.

That can increase spilling and potentially reduce performance.

Spark dynamically allocates execution memory; these values are average planning estimates rather than hard per-task limits.
5.9.4 Spill mechanics
When an operator cannot retain its complete working state in memory, supported operators may spill intermediate data to disk.
Input records
      │
      ▼
Hash table or sort buffer
      │
      ├── Fits in memory → Continue processing
      │
      └── Memory pressure
               │
               ▼
          Spill to disk
               │
               ▼
          Read/merge spilled data


Potential costs:
- Additional disk writes.
- Additional disk reads.
- Serialization overhead.
- Longer task duration.
- Increased competition for I/O bandwidth.
- Potential out-of-memory failure if an operation cannot spill sufficiently.
Increasing worker memory may help, but reducing join cardinality, addressing skew or changing partitioning may be more effective.
5.9.5 Driver memory sizing
Driver memory is especially important for:
- Large task graphs.
- File metadata.
- Large execution plans.
- Collected results.
- Large broadcast construction.
- Notebook Python objects.
A driver out-of-memory problem is not necessarily fixed by increasing worker count.
Worked example
Suppose an engineer calls:
transactions.collect()


On 30 million rows averaging 250 bytes.

Raw logical data:
\[
30,000,000\times250=7.5\text{ GB}
\]

Assuming an illustrative 3× local representation expansion:
\[
M=7.5\times3=22.5\text{ GB}
\]

A driver or client environment with 16 GB available may fail.

The better solution is usually to avoid collecting the entire dataset.

Our Lesson 09 notebook collects at most four baseline reconciliation groups, not the raw transaction dataset.
5.10 Worker sizing, storage bandwidth and network throughput
5.10.1 Vertical versus horizontal scaling
Consider two hypothetical cluster designs excluding drivers.
Configuration	Workers	vCPUs/worker	Memory/worker	Total vCPUs	Total memory
A — Many small workers	8	4	32 GiB	32	256 GiB
B — Fewer larger workers	2	16	128 GiB	32	256 GiB
They have identical aggregate CPU and RAM capacity.

But performance may differ.

Configuration A may provide:
- More independent nodes.
- Greater distributed storage-read concurrency.
- More worker-to-worker communication.
- Smaller failure domains per failed node.
Configuration B may provide:
- More per-node memory.
- Less cross-node shuffle for some distributions.
- Greater local parallelism.
- Larger impact when one worker fails.
Azure Databricks' classic-compute guidance recognizes that workloads involving significant shuffling may benefit from fewer, larger workers. Actual performance still depends on the workload and VM characteristics. 

Microsoft Learn

5.10.2 Storage throughput calculation
Assume a job needs to scan 2 TiB of data in 10 minutes.

Data volume:
\[
D=2\times1024=2048\text{ GiB}
\]

Time:
\[
T=600\text{ seconds}
\]

Required aggregate throughput:
\[
B=\frac{2048}{600}\approx3.413\text{ GiB/s}
\]

Suppose representative measurements establish that one worker sustains 250 MiB/s.
\[
250/1024\approx0.2441\text{ GiB/s}
\]

Ideal worker count:
\[
N=\left\lceil\frac{3.413}{0.2441}\right\rceil=14
\]

If we apply a planning efficiency factor of 70%:
\[
N=
\left\lceil
\frac{3.413}{0.2441\times0.7}
\right\rceil=20
\]

Twenty workers would be an initial estimate for the scan requirement.

It might still be inappropriate if cloud storage throttling, CPU processing time, network contention or downstream aggregation becomes the bottleneck.
5.10.3 Shuffle network calculation
Suppose a join produces 600 GiB of shuffle data.

Sustained effective aggregate shuffle transfer rate:
\[
B=2\text{ GiB/s}
\]

Idealized transfer time:
\[
T=\frac{600}{2}=300\text{ seconds}
\]

That is five minutes solely for the modeled transfer volume.

If data must also be written to local disk and read back, total execution time may be longer.

We will study Spark shuffle internals, partitioning and skew in the dedicated Spark engineering phase.
5.11 Autoscaling
Autoscaling adjusts available execution capacity according to workload demand.

For classic Spark compute, you can configure minimum and maximum worker counts.

Example:
Driver: 1
Minimum workers: 2
Maximum workers: 16
Worker type: Approved VM SKU


Actual node count varies over time.
5.11.1 Autoscaling control loop
#chatgpt-mermaid-_r_718_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-_r_718_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_718_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_718_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-_r_718_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-_r_718_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-_r_718_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-_r_718_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-_r_718_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-_r_718_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-_r_718_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-_r_718_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-_r_718_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-_r_718_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-_r_718_ p{margin:0;}#chatgpt-mermaid-_r_718_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-_r_718_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-_r_718_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-_r_718_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-_r_718_ .label text,#chatgpt-mermaid-_r_718_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-_r_718_ .node rect,#chatgpt-mermaid-_r_718_ .node circle,#chatgpt-mermaid-_r_718_ .node ellipse,#chatgpt-mermaid-_r_718_ .node polygon,#chatgpt-mermaid-_r_718_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-_r_718_ .rough-node .label text,#chatgpt-mermaid-_r_718_ .node .label text,#chatgpt-mermaid-_r_718_ .image-shape .label,#chatgpt-mermaid-_r_718_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-_r_718_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-_r_718_ .rough-node .label,#chatgpt-mermaid-_r_718_ .node .label,#chatgpt-mermaid-_r_718_ .image-shape .label,#chatgpt-mermaid-_r_718_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-_r_718_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-_r_718_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-_r_718_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-_r_718_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-_r_718_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-_r_718_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-_r_718_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-_r_718_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-_r_718_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-_r_718_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-_r_718_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-_r_718_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-_r_718_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-_r_718_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-_r_718_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-_r_718_ .icon-shape,#chatgpt-mermaid-_r_718_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-_r_718_ .icon-shape p,#chatgpt-mermaid-_r_718_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-_r_718_ .icon-shape .label rect,#chatgpt-mermaid-_r_718_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-_r_718_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-_r_718_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-_r_718_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-_r_718_ [data-look="neo"].node rect,#chatgpt-mermaid-_r_718_ [data-look="neo"].cluster rect,#chatgpt-mermaid-_r_718_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-_r_718_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_718_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-_r_718_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-_r_718_-gradient);stroke-width:1px;}#chatgpt-mermaid-_r_718_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_718_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-_r_718_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-_r_718_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_718_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-_r_718_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-_r_718_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_718_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-_r_718_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_718_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-_r_718_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-_r_718_ .node tspan[font-weight="normal"],#chatgpt-mermaid-_r_718_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-_r_718_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-_r_718_ .node rect,#chatgpt-mermaid-_r_718_ .node circle,#chatgpt-mermaid-_r_718_ .node ellipse,#chatgpt-mermaid-_r_718_ .node polygon,#chatgpt-mermaid-_r_718_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-_r_718_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-_r_718_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-_r_718_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-_r_718_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-_r_718_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Observe workload demandMore execution capacityneeded?Request additional workersProvision and registerworkersSustained underutilization?Safely release eligibleworkersMaintain current capacityYesNoYesNo





This is a general feedback-control model, not the proprietary Databricks autoscaler algorithm.

Autoscaling behavior varies according to compute configuration and platform implementation.

Current classic-compute documentation specifically warns against independently enabling Spark Dynamic Allocation alongside Databricks autoscaling because their resource-management decisions can conflict. 

Microsoft Learn

5.11.2 Autoscaling versus static provisioning
Consider the following workload profile.
Fixed 12 workersIllustrative autoscaling

0481216015304560













For billing, resource consumption depends on the integral of allocated capacity over time:
\[
WorkerHours=\int_0^T N(t)\,dt
\]

Suppose the actual piecewise allocation is:
Interval	Workers	Worker-minutes
0–10 minutes	2	20
10–30 minutes	8	160
30–40 minutes	12	120
40–60 minutes	4	80
Total	—	380
Elastic worker-hours:
\[
380/60=6.333
\]

Static worker-hours:
\[
12\times1=12
\]

Worker-hour reduction:
\[
1-\frac{6.333}{12}=47.22\%
\]

0 h4 h8 h12 h16 hFixedElastic













Driver resources must be added separately.

The example assumes that both designs complete valid work within the same overall hour. Actual savings may differ if autoscaling changes completion time or incurs additional overhead.
5.11.3 Autoscaling limitations
Autoscaling cannot automatically repair every performance problem.

For example:
- One severely skewed partition may remain a bottleneck.
- Too few partitions may limit parallelism.
- Driver memory exhaustion persists regardless of worker count.
- External storage throttling may persist.
- Worker startup delays may exceed the duration of a short workload.
- Stateful streaming workloads can make scale-down more complex.
- Cloud resource quota or capacity limits may prevent scale-up.
Autoscaling is a resource-management mechanism, not a general-purpose query optimizer.
5.12 Auto-termination and idle costs
Autoscaling and auto-termination solve different problems.
Mechanism	Function
Autoscaling	Changes available worker capacity while compute is active
Auto-termination	Stops eligible inactive compute after a configured interval
SQL warehouse auto-stop	Stops an idle warehouse
Job lifecycle	Releases job-specific compute when no longer required
Idle-cost example
Suppose an interactive classic environment costs an illustrative $5.40 per running hour, including compute and infrastructure.

It is used for three hours per day but remains active for 12 hours.

Daily cost:
\[
12\times5.40=\$64.80
\]

If an improved operational configuration reduces active lifetime to four hours:
\[
4\times5.40=\$21.60
\]

Daily savings:
\[
64.80-21.60=\$43.20
\]

Monthly savings over 22 working days:
\[
43.20\times22=\$950.40
\]

These are illustrative figures, not a cloud pricing quote.
5.13 Instance pools
A classic compute instance pool maintains ready-to-use cloud instances.
Job A

Job B


Instance pool
Ready

Ready

In use

In use



Azure VM capacity

When computation needs a new instance, it can obtain one from the pool if capacity is available.

When a cluster releases an instance, that instance can return to the pool for reuse.
Benefits
- Reduced infrastructure provisioning latency.
- Reusable instances.
- Faster scale-up when idle instances are available.
- Improved startup consistency for frequent classic workloads.
Costs
Idle pool instances do not incur Databricks DBU charges, but underlying cloud infrastructure can still incur VM charges. 

Microsoft Learn

Worked example
Assume a pool maintains four idle instances for eight hours at an illustrative VM price of $0.50 per instance-hour.
\[
C_{idle}=4\times8\times0.50=\$16
\]

Whether this is worthwhile depends on the number of jobs, startup latency improvement and value of meeting completion deadlines.

Keeping an oversized pool permanently idle can undermine cost savings.
5.14 Spot instances
Azure Spot VMs provide discounted infrastructure that can be reclaimed when capacity is needed elsewhere.

They are generally suitable for interruptible, retryable workloads rather than workloads requiring guaranteed uninterrupted instance availability.
5.14.1 Driver and workers
The documented Azure Databricks spot-instance configuration uses an on-demand driver and spot workers. Replacement behavior includes attempts to obtain new spot capacity and, in supported circumstances, on-demand fallback. 

Microsoft Learn

Driver — on-demand

Spot worker A

Worker B evicted


Spot worker C


Replacement and task recomputation
Possible additional duration and infrastructure cost

5.14.2 Spot savings calculation
Suppose:
- Driver on-demand price: $1.00/hour.
- Number of workers: 8.
- On-demand worker price: $1.00/hour.
- Spot worker price: $0.35/hour.
All on-demand infrastructure:
\[
C_{OD}=1+8(1)=\$9.00/h
\]

Mixed spot-worker infrastructure:
\[
C_{spot}=1+8(0.35)=\$3.80/h
\]

Infrastructure savings:
\[
\frac{9-3.8}{9}\times100=57.78\%
\]

However, this applies only to the assumed VM infrastructure portion. Databricks DBUs, storage and other charges must be included.
5.14.3 Failure-adjusted cost
Assume:
- DBU component: $6 per hour for either configuration.
- On-demand completion time: 1 hour.
- Spot completion time with interruptions: 1.3 hours.
On-demand total:
\[
C_{OD}=(9+6)\times1=\$15
\]

Spot total:
\[
C_{spot}=(3.8+6)\times1.3=\$12.74
\]

Actual modeled saving:
\[
\frac{15-12.74}{15}\times100=15.07\%
\]

The initial 57.78% infrastructure discount becomes approximately 15.07% savings for the complete workload.

Spot savings must therefore be evaluated against interruption frequency, time lost, retries and the complete billing model.
5.15 Databricks Unit (DBU) cost models
5.15.1 What is a DBU?
A Databricks Unit is a consumption-metering unit used by Databricks.

It is not interchangeable with:
- One CPU core.
- One worker node.
- One gigabyte of memory.
- One Spark executor.
- One SQL query.
- One dollar.
The amount of consumption depends on the compute product, configuration, resource type and applicable metering model.
5.15.2 Distinguishing usage rate and usage quantity
Suppose an instance consumes two DBUs per running hour.

Running that instance for 30 minutes produces:
\[
Q_{DBU}=2\times0.5=1\text{ DBU}
\]

If the applicable price is $0.30 per DBU:
\[
C=1\times0.30=\$0.30
\]

The published hourly DBU consumption rate determines quantity over time. It is not the monetary price.

Azure's pricing documentation describes time-based DBU usage and separately identifies Azure infrastructure charges for classic workloads. 

Microsoft Azure

5.15.3 Published Azure pricing examples
The following are values retrieved from Microsoft's public Azure Databricks Premium pricing page during this lesson.
Compute product	Published DBU price example (USD)
Classic Jobs Compute	$0.30
Classic All-Purpose Compute	$0.55
Automated Serverless Compute	$0.47
Interactive Serverless Compute	$1.00
Serverless SQL	$0.70
Sources: Microsoft Azure's public pricing listings. 

Microsoft Azure+1

Pricing qualification: These are public list-price examples, not verified Singapore-region account-specific quotes as of December 28, 2026. Prices, contractual discounts, applicable SKUs, taxes, regional availability and supplementary charges can differ. Use your organization's actual Azure rate card or billing data before approving expenditure.

The following calculations use published DBU prices but explicitly assumed consumption quantities and VM costs.
5.15.4 Classic compute cost equation
\[
C_{classic}=
C_{DBU}+C_{VM}+C_{disk}+C_{storage}
+C_{network}+C_{other}
\]

For a fixed configuration:
\[
Q_{DBU}=
T\left(r_d+\sum_{i=1}^{N}r_{w_i}\right)
\]

Where:
- \(T\): billed operating time in hours.
- \(r_d\): driver DBU consumption rate.
- \(r_{w_i}\): worker DBU consumption rate.
- \(N\): number of workers.
DBU cost:
\[
C_{DBU}=Q_{DBU}\times P_{DBU}
\]

VM infrastructure cost:
\[
C_{VM}=T\left(P_d+\sum_{i=1}^{N}P_{w_i}\right)
\]

For an autoscaling cluster, calculate each node's actual billed time rather than multiplying the maximum worker count by the entire elapsed time.
5.15.5 Serverless cost equation
A simplified model is:
\[
C_{serverless}=
\sum_i Q_iP_i+C_{additional}
\]

The important difference is that the serverless compute charge does not require you to add a separate estimate for customer-provisioned worker VMs.

Additional networking, storage and other applicable service charges can still exist.

For serverless compute, use actual metered DBU consumption. Do not invent an underlying worker count and multiply it by a classic compute DBU rate.
5.15.6 Classic jobs compute worked example
Assume:
- 1 driver.
- 4 workers.
- Each instance consumes 2 DBUs/hour.
- Total billed lifetime: 40 minutes.
- Illustrative VM rate: $0.60 per instance-hour.
- Published Jobs Compute DBU price example: $0.30.
Total nodes:
\[
N=1+4=5
\]

Billed time:
\[
T=40/60=0.6667\text{ hours}
\]

DBU usage:
\[
Q=5\times2\times\frac{40}{60}
=6.6667
\]

DBU charge:
\[
C_{DBU}=6.6667\times0.30=\$2.00
\]

VM charge:
\[
C_{VM}=5\times0.60\times\frac{40}{60}=\$2.00
\]

Combined modeled cost:
\[
C=\$4.00
\]

For 30 equivalent executions:
\[
30\times4=\$120
\]

This excludes supplementary service charges.
5.15.7 Interactive classic compute worked example
Use the same five-node configuration, but assume a billed lifetime of 60 minutes because the compute remains active after the job.

All-purpose DBU price: $0.55.
\[
Q=5\times2\times1=10
\]

\[
C_{DBU}=10\times0.55=\$5.50
\]

\[
C_{VM}=5\times0.60\times1=\$3.00
\]

\[
C_{total}=\$8.50
\]

The same underlying infrastructure configuration may cost more over the complete workload lifecycle because of the workload-specific rate and active lifetime.
5.15.8 Serverless jobs worked example
Suppose actual serverless billing data were to report:
\[
Q=18\text{ DBUs}
\]

Using the published automated serverless price example:
\[
C=18\times0.47=\$8.46
\]

Here, the 18 DBU quantity is deliberately hypothetical. It was not measured from our notebook.
DBU charge
Assumed separate VM charge


$0$3$6$9Classic jobsAll-purposeServerless jobs













Configuration	Modeled subtotal
Classic jobs compute	$4.00
Classic all-purpose compute	$8.50
Serverless jobs compute	$8.46
This is a cost-model demonstration, not a measured performance comparison. The assumed consumption values do not establish that one product is cheaper for your real workloads.
5.15.9 Interactive DBU calculator
Databricks compute cost calculator
Educational estimate in USD. Published DBU rate examples; editable hypothetical usage and infrastructure assumptions. Excludes storage, networking, taxes and account-specific pricing.Compute productClassic jobs — $0.30/DBU
Classic all-purpose — $0.55/DBU
Serverless jobs — $0.47/DBU
Serverless SQL — $0.70/DBU

Workers (plus one driver)4

Billed duration40 min

DBUs/hour per node2.0

VM cost per node-hour$0.60

Executions per month30

Estimated DBU usage/run6.67

DBU charge/run$2.00

Separate VM charge/run$2.00

Subtotal per execution$4.00


Estimated monthly compute subtotal$120.00

DBUsVMs


5.15.10 Cost versus performance optimization
A common mistake is comparing hourly price without considering execution duration.

Suppose:
Configuration	All-in hourly rate	Runtime	Workload cost
Small	$4	60 min	$4.00
Medium	$7	30 min	$3.50
Large	$12	20 min	$4.00
Extra large	$20	15 min	$5.00
$0$2$4$6SmallMediumLargeExtra large













In this hypothetical scenario:
- Medium is the lowest-cost configuration.
- Extra large is the fastest configuration.
- Large may be the preferred option if the workload has a 25-minute deadline.
The objective is not to maximize hardware utilization or minimize the hourly price in isolation. It is to meet business requirements at an acceptable total workload cost.
5.15.11 Photon cost break-even
Suppose enabling Photon increases the total hourly rate by 25%.

Photon is cheaper if:
\[
1.25T_{photon}<T_{baseline}
\]

Therefore:
\[
T_{photon}<0.8T_{baseline}
\]

A baseline workload requiring 60 minutes must complete in less than 48 minutes to produce lower modeled compute cost.
Baseline60 min
$8.00/hr → $8.00

Photon example30 min
$10.00/hr → $5.00


Modeled workload savings: 37.5%

These are hypothetical rates and performance outcomes.

Actual Photon DBU consumption rates can differ from equivalent non-Photon instance configurations, so use the applicable pricing and metering values. 

Microsoft Learn

6. Practical implementation — Execute the existing banking workload across compute types
6.1 Carry forward our actual M01 and Lesson 09 implementation
I reused the original M01 archive and the actual Lesson 09 repository rather than generating replacement datasets.

The existing repository is at Git commit:
41422be


Its original source fixture was verified against the M01 archive.
Actual verification results
Golden baseline100
Original transactions verified

Normal workload20,000
Original transactions verified

Regression tests11/11
Actually executed locally

Normal dataset reconciliationPASS
75 date-and-currency groups matched M01


We will use two existing datasets.
Fixture	Purpose
fixtures/source/transactions.jsonl	Notebook correctness and reproducibility
fixtures/normal/transactions.jsonl	Larger workload and compute experimentation
The original banking data model remains unchanged.
6.2 Actual workload characteristics
The recovered normal transaction fixture contains exactly 4,895,810 uncompressed JSONL bytes.
\[
DataSize=\frac{4,895,810}{1024^2}\approx4.669\text{ MiB}
\]

Average serialized record size:
\[
AverageRowSize=\frac{4,895,810}{20,000}
=244.7905\text{ bytes}
\]

Actual currency distribution:
02K4K6K8KSGDUSDJPYEURGBP













Currency	Transaction count	Percentage
SGD	7,221	36.105%
USD	3,288	16.440%
JPY	3,225	16.125%
EUR	3,183	15.915%
GBP	3,083	15.415%
Total	20,000	100%
These counts were calculated from the actual existing fixture.

Although the data includes uneven currency distribution, a small number of grouping keys alone is not sufficient to establish a distributed skew-performance problem. We would need partition-level execution evidence.
6.3 Use the existing Lesson 09 parameterized notebook
Our original source notebook remains:
lesson09_banking_reconcile.py


From the previously delivered lesson09-banking-notebook.zip.

Its business parameters are:
catalog
schema
volume
start_date
end_date
currency


For this lesson, avoid modifying the transaction transformations merely to make a compute configuration appear faster.

The controlled comparison should vary compute configuration while retaining:
- Identical input data.
- Identical notebook source.
- Identical business parameters.
- Identical monetary arithmetic.
- Identical timezone rules.
- Identical output validation.
This allows compute-related effects to be evaluated independently of changes in business logic.
6.4 Prepare the source files in Databricks
Reuse your existing Lesson 09 Unity Catalog volume.

Example:
/Volumes/workspace/lesson09/m01_fixtures/


Recommended layout:
m01_fixtures/
│
├── transactions.jsonl
│   └── Original 100-row golden baseline
│
└── normal/
    └── transactions.jsonl
        └── Original 20,000-row normal dataset


Keep the files separate. Do not overwrite the baseline with the larger fixture.

The Lesson 09 notebook requires the original baseline SHA-256 value and intentionally rejects other inputs.

For compute experimentation, create a separate Lesson 10 notebook using the normal dataset.
6.5 Inspect the execution environment
Run the following cell:
import sys
import platform

print("Python:", sys.version)
print("Platform:", platform.platform())
print("Spark API version:", spark.version)


Then:
print(
    "Session timezone:",
    spark.conf.get("spark.sql.session.timeZone")
)


Inspect the notebook's compute selection and Environment panel in the Databricks UI.
Important limitation
The operating system reported by platform.platform() describes the Python execution environment.

It does not necessarily identify the physical operating system or VM type of the remote Spark workers, particularly with Spark Connect.
6.6 Load the existing normal dataset with PySpark
from pyspark.sql import functions as F
from pyspark.sql.types import (
    StructType,
    StructField,
    StringType,
    LongType
)

spark.conf.set(
    "spark.sql.session.timeZone",
    "UTC"
)

source_path = (
    "/Volumes/workspace/lesson09/"
    "m01_fixtures/normal/transactions.jsonl"
)

transaction_schema = StructType([
    StructField("transaction_id", StringType(), True),
    StructField("account_id", StringType(), True),
    StructField("amount", StringType(), True),
    StructField("currency", StringType(), True),
    StructField("direction", StringType(), True),
    StructField("event_at", StringType(), True),
    StructField("posted_at", StringType(), True),
    StructField("operation", StringType(), True),
    StructField("source_version", LongType(), True),
    StructField("status", StringType(), True)
])

transactions = (
    spark.read
    .schema(transaction_schema)
    .option("mode", "FAILFAST")
    .json(source_path)
)


Apply the existing M01 signing and timezone rules:
transformed = (
    transactions
    .withColumn(
        "business_date",
        F.to_date(
            F.from_utc_timestamp(
                F.to_timestamp("posted_at"),
                "Asia/Singapore"
            )
        )
    )
    .withColumn(
        "signed_amount",
        F.when(
            F.col("direction") == "CREDIT",
            F.col("amount").cast("decimal(18,4)")
        ).when(
            F.col("direction") == "DEBIT",
            -F.col("amount").cast("decimal(18,4)")
        )
    )
)


This lab uses the fixed M01 normal fixture. Unlike our original baseline notebook, this example must not be treated as a complete ingestion, source-validation or quarantine implementation for arbitrary banking data.
6.7 Financial aggregation workload
summary = (
    transformed
    .groupBy(
        "business_date",
        "currency"
    )
    .agg(
        F.count("*").alias("transaction_count"),
        F.sum("signed_amount").alias("net_amount")
    )
    .orderBy(
        "business_date",
        "currency"
    )
)

display(summary)


Expected output characteristics:
Metric	Expected value
Input transactions	20,000
Distinct currencies	5
Date-and-currency groups	75
These expectations were independently verified in our local execution.
6.8 Compare the complete result against M01 controls
Upload the original M01 fixtures/manifest.json into the same volume if it is not already there.
import json
from pathlib import Path

manifest_path = (
    "/Volumes/workspace/lesson09/"
    "m01_fixtures/manifest.json"
)

manifest = json.loads(
    Path(manifest_path).read_text()
)

expected = manifest["expected"]["normal_totals"]


Collect only the bounded aggregate result:
actual = {
    f"{row.business_date}|{row.currency}": [
        row.transaction_count,
        int(row.net_amount * 10000)
    ]
    for row in summary.collect()
}

assert actual == expected, (
    "Financial reconciliation does not match M01"
)

print("PASS: all M01 normal controls matched")


Because this fixture contains exactly 75 aggregate groups, collecting this result is appropriate for the laboratory.

Do not generalize that practice to an unbounded production aggregation without verifying result size.
6.9 Measure notebook execution time
from time import perf_counter

start = perf_counter()

records = summary.collect()

elapsed_seconds = perf_counter() - start

print({
    "result_groups": len(records),
    "client_elapsed_seconds": round(
        elapsed_seconds, 3
    )
})


What does this time represent?
It measures elapsed time observed by the Python client during that operation.

Depending on the execution environment, it may include:
- Spark Connect communication.
- Query analysis and planning.
- Queueing.
- Compute allocation.
- Distributed execution.
- Result serialization.
- Network transfer.
- Python-side result construction.
It is not a pure measurement of worker CPU processing time.
6.10 Inspect the execution plan
summary.explain("formatted")


An illustrative plan may contain:
Scan JSON
    │
Project
    │
Partial Aggregate
    │
Exchange
    │
Final Aggregate
    │
Sort


The actual operators, adaptive changes and execution strategy must be inspected in your environment.

On serverless notebooks, use the available query performance insights and query profile to investigate actual query executions. 

Microsoft Learn+1

6.11 Execute the equivalent workload in a SQL warehouse
The SQL warehouse uses the same governed storage but provides a distinct SQL execution endpoint.

Open the Databricks SQL editor and select the available warehouse.

First, establish the timezone explicitly:
SET TIME ZONE 'UTC';


Then:
WITH source_transactions AS
(
    SELECT
        transaction_id,
        currency,
        direction,
        CAST(amount AS DECIMAL(18,4)) AS amount,
        TO_TIMESTAMP(posted_at) AS posted_at
    FROM read_files(
        '/Volumes/workspace/lesson09/m01_fixtures/normal/transactions.jsonl',
        format => 'json',
        schema => 'transaction_id STRING,
                   account_id STRING,
                   amount STRING,
                   currency STRING,
                   direction STRING,
                   event_at STRING,
                   posted_at STRING,
                   operation STRING,
                   source_version BIGINT,
                   status STRING'
    )
),
transformed AS
(
    SELECT
        transaction_id,

        TO_DATE(
            FROM_UTC_TIMESTAMP(
                posted_at,
                'Asia/Singapore'
            )
        ) AS business_date,

        currency,

        CASE
            WHEN direction = 'CREDIT'
                THEN amount
            WHEN direction = 'DEBIT'
                THEN -amount
        END AS signed_amount

    FROM source_transactions
)
SELECT
    business_date,
    currency,
    COUNT(*) AS transaction_count,
    SUM(signed_amount) AS net_amount
FROM transformed
GROUP BY
    business_date,
    currency
ORDER BY
    business_date,
    currency;


The read_files table-valued function supports JSON and explicit schema configuration for SQL warehouse processing. 

Microsoft Learn

The SQL query is independent of the temporary view created by the Lesson 09 notebook. This is intentional: a SQL warehouse is not the same execution session as an attached notebook.

The expected 75 groups must match the original M01 control values.
7. Execution flows, performance metrics and internal diagrams
7.1 Classic jobs compute provisioning
Governed storageWorkersSpark driverAzure infrastructureDatabricks control planeLakeflow JobsGoverned storageWorkersSpark driverAzure infrastructureDatabricks control planeLakeflow Jobs#chatgpt-mermaid-_r_78j_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-_r_78j_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_78j_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_78j_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-_r_78j_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-_r_78j_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-_r_78j_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-_r_78j_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-_r_78j_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-_r_78j_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-_r_78j_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-_r_78j_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-_r_78j_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-_r_78j_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-_r_78j_ p{margin:0;}#chatgpt-mermaid-_r_78j_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-_r_78j_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_78j_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_78j_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-_r_78j_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-_r_78j_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-_r_78j_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-_r_78j_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-_r_78j_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-_r_78j_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-_r_78j_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-_r_78j_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-_r_78j_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-_r_78j_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-_r_78j_ .labelText,#chatgpt-mermaid-_r_78j_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-_r_78j_ .loopText,#chatgpt-mermaid-_r_78j_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-_r_78j_ .sectionTitle,#chatgpt-mermaid-_r_78j_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-_r_78j_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-_r_78j_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-_r_78j_ .noteText,#chatgpt-mermaid-_r_78j_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-_r_78j_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-_r_78j_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-_r_78j_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-_r_78j_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-_r_78j_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-_r_78j_ .actor-man circle,#chatgpt-mermaid-_r_78j_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-_r_78j_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-_r_78j_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-_r_78j_ [data-look="neo"].node rect,#chatgpt-mermaid-_r_78j_ [data-look="neo"].cluster rect,#chatgpt-mermaid-_r_78j_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-_r_78j_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_78j_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-_r_78j_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-_r_78j_-gradient);stroke-width:1px;}#chatgpt-mermaid-_r_78j_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_78j_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-_r_78j_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-_r_78j_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_78j_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-_r_78j_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-_r_78j_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_78j_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-_r_78j_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_78j_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Request workload executionProvision compute resourcesInfrastructure availableInitialize runtimeRegister execution resourcesSubmit distributed tasksRead banking source filesTransaction dataAggregate resultsExecution statusRelease job resources





This is a conceptual provisioning sequence. Exact control-plane APIs, component placement and provisioning internals are managed by Databricks and vary by configuration.
7.2 Serverless notebook execution
Governed storageExecution resourcesManaged query plannerSpark Connect serviceNotebook clientGoverned storageExecution resourcesManaged query plannerSpark Connect serviceNotebook client#chatgpt-mermaid-_r_78q_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-_r_78q_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_78q_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_78q_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-_r_78q_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-_r_78q_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-_r_78q_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-_r_78q_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-_r_78q_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-_r_78q_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-_r_78q_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-_r_78q_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-_r_78q_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-_r_78q_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-_r_78q_ p{margin:0;}#chatgpt-mermaid-_r_78q_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-_r_78q_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_78q_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_78q_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-_r_78q_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-_r_78q_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-_r_78q_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-_r_78q_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-_r_78q_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-_r_78q_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-_r_78q_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-_r_78q_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-_r_78q_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-_r_78q_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-_r_78q_ .labelText,#chatgpt-mermaid-_r_78q_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-_r_78q_ .loopText,#chatgpt-mermaid-_r_78q_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-_r_78q_ .sectionTitle,#chatgpt-mermaid-_r_78q_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-_r_78q_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-_r_78q_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-_r_78q_ .noteText,#chatgpt-mermaid-_r_78q_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-_r_78q_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-_r_78q_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-_r_78q_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-_r_78q_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-_r_78q_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-_r_78q_ .actor-man circle,#chatgpt-mermaid-_r_78q_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-_r_78q_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-_r_78q_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-_r_78q_ [data-look="neo"].node rect,#chatgpt-mermaid-_r_78q_ [data-look="neo"].cluster rect,#chatgpt-mermaid-_r_78q_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-_r_78q_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_78q_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-_r_78q_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-_r_78q_-gradient);stroke-width:1px;}#chatgpt-mermaid-_r_78q_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_78q_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-_r_78q_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-_r_78q_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_78q_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-_r_78q_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-_r_78q_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_78q_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-_r_78q_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_78q_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Submit logical computationAnalyze and optimizeCoordinate executionRead source dataData blocksFilter, aggregate and exchangeResultsReturn bounded result





7.3 Query execution hierarchy
Banking notebook application

Spark actions and jobs
count() · collect() · writes
Stage A
Read and transform

Stage B
Final aggregation


Task 1

Task 2

Task 3

Task 4


Illustrative hierarchy. A single Spark action can lead to multiple Spark jobs and stages, depending on the execution plan.
Distinguish a Spark job from a Lakeflow Job
Spark job	Lakeflow Job
Internal distributed execution unit	Operational workflow definition
Associated with Spark actions	May contain notebooks, SQL, pipelines and other tasks
Divided into execution stages	Divided into workflow tasks
Managed by the Spark application	Managed by Databricks orchestration
A single Lakeflow Job can execute many Spark jobs.
7.4 Performance metric interpretation
Metric	What it helps establish
End-to-end run duration	Whether business deadline is met
Compute startup	Infrastructure readiness delay
Query queue duration	Capacity or concurrency pressure
Scan bytes	Data read and access amplification
CPU utilization	Potential compute pressure
Shuffle read/write	Data redistribution cost
Spill bytes	Execution memory pressure
Peak memory	Operator or process working-set requirements
Task duration distribution	Skew or stragglers
Executor loss	Infrastructure instability
DBUs consumed	Metered Databricks usage
VM node-hours	Classic infrastructure consumption
Cost per successful run	End-to-end economic efficiency
Always distinguish elapsed time from accumulated task time.

Suppose eight tasks execute concurrently for 10 seconds each.
\[
TotalTaskTime=8\times10=80\text{ seconds}
\]

But the ideal wall-clock stage time is:
\[
ElapsedTime=10\text{ seconds}
\]

Summing all task durations does not directly produce query response time.
7.5 Diagnosing skew
Consider this hypothetical stage profile.
0 s30 s60 s90 s120 s12345678













Most tasks finish within 9–13 seconds, but one takes 96 seconds.

The median task duration is 11 seconds.
\[
SkewRatio=\frac{96}{11}\approx8.73
\]

The stage cannot complete until the required straggling task finishes.

Adding more workers may have limited effect if one indivisible hot partition is responsible.

Investigate:
- Partition size distribution.
- Hot join keys.
- Uneven record complexity.
- Shuffle spill.
- Storage access latency.
- Failed or retried tasks.
This is an illustrative task profile. We have not measured task skew on the M01 fixtures in Databricks.
8. Comparisons, compute selection and engineering decisions
8.1 Comprehensive compute decision matrix
Workload	First option to evaluate	Alternative
Interactive PySpark development	Serverless notebook	Classic all-purpose
Scheduled ETL	Serverless jobs	Classic jobs
Custom runtime/system requirements	Classic jobs	Refactor for serverless
Lightweight SQL reporting	Serverless SQL warehouse	Pro or classic warehouse
High-concurrency BI	Serverless SQL warehouse	Pro with suitable scaling
RDD-dependent processing	Compatible dedicated classic compute	Migrate to DataFrames
Specialized distributed ML	Compatible AI/ML or classic compute	Managed ML alternatives
Private custom network integration	Appropriate serverless networking if supported	Classic jobs or pro warehouse
Large interruptible historical replay	Serverless batch or spot classic jobs	On-demand classic jobs
Critical financial close	Isolated job configuration meeting SLA	Alternative validated configuration
The appropriate option also depends on region, account features, permissions, dependency compatibility, data access and business requirements.
8.2 Compute selection decision tree
#chatgpt-mermaid-_r_79q_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-_r_79q_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_79q_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_79q_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-_r_79q_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-_r_79q_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-_r_79q_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-_r_79q_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-_r_79q_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-_r_79q_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-_r_79q_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-_r_79q_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-_r_79q_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-_r_79q_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-_r_79q_ p{margin:0;}#chatgpt-mermaid-_r_79q_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-_r_79q_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-_r_79q_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-_r_79q_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-_r_79q_ .label text,#chatgpt-mermaid-_r_79q_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-_r_79q_ .node rect,#chatgpt-mermaid-_r_79q_ .node circle,#chatgpt-mermaid-_r_79q_ .node ellipse,#chatgpt-mermaid-_r_79q_ .node polygon,#chatgpt-mermaid-_r_79q_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-_r_79q_ .rough-node .label text,#chatgpt-mermaid-_r_79q_ .node .label text,#chatgpt-mermaid-_r_79q_ .image-shape .label,#chatgpt-mermaid-_r_79q_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-_r_79q_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-_r_79q_ .rough-node .label,#chatgpt-mermaid-_r_79q_ .node .label,#chatgpt-mermaid-_r_79q_ .image-shape .label,#chatgpt-mermaid-_r_79q_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-_r_79q_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-_r_79q_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-_r_79q_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-_r_79q_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-_r_79q_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-_r_79q_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-_r_79q_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-_r_79q_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-_r_79q_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-_r_79q_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-_r_79q_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-_r_79q_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-_r_79q_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-_r_79q_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-_r_79q_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-_r_79q_ .icon-shape,#chatgpt-mermaid-_r_79q_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-_r_79q_ .icon-shape p,#chatgpt-mermaid-_r_79q_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-_r_79q_ .icon-shape .label rect,#chatgpt-mermaid-_r_79q_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-_r_79q_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-_r_79q_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-_r_79q_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-_r_79q_ [data-look="neo"].node rect,#chatgpt-mermaid-_r_79q_ [data-look="neo"].cluster rect,#chatgpt-mermaid-_r_79q_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-_r_79q_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_79q_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-_r_79q_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-_r_79q_-gradient);stroke-width:1px;}#chatgpt-mermaid-_r_79q_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_79q_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-_r_79q_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-_r_79q_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_79q_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-_r_79q_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-_r_79q_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_79q_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-_r_79q_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_79q_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-_r_79q_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-_r_79q_ .node tspan[font-weight="normal"],#chatgpt-mermaid-_r_79q_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-_r_79q_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-_r_79q_ .node rect,#chatgpt-mermaid-_r_79q_ .node circle,#chatgpt-mermaid-_r_79q_ .node ellipse,#chatgpt-mermaid-_r_79q_ .node polygon,#chatgpt-mermaid-_r_79q_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-_r_79q_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-_r_79q_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-_r_79q_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-_r_79q_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-_r_79q_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Identify workloadSQL-only analytics or BI?Serverless SQL supported?Evaluate serverless SQLwarehouseEvaluate pro or classic SQLwarehouseServerless workloadcompatible?Interactive or automated?Serverless notebookServerless job or pipelineStartup deadline strict?Performance-optimizedmodeEvaluate standard modeClassic computeInteractive or automated?Classic all-purposeClassic jobsYesYesNoNoYesInteractiveAutomatedYesNoNoInteractiveAutomated





8.3 SQL Server and Databricks resource comparison
Concept	SQL Server	Databricks
Compute capacity	SQL Server host or service tier	Drivers, workers or managed serverless resources
Query optimizer	SQL Server optimizer	Catalyst and Databricks extensions
Parallel execution	SQL Server query workers	Distributed Spark tasks
Parallelism control	MAXDOP and related settings	Partitions, task slots and supported Spark configuration
Execution memory	Memory grants and operator workspace	Distributed execution memory and native memory
Spill	tempdb spill	Worker-local or managed execution storage spill
Resource isolation	Resource Governor where supported	Compute access modes, policies and workload management
SQL workload scaling	Instance/service capacity	Warehouse size and cluster count
Persistent data	Database files and associated storage	Delta tables over cloud storage
Execution acceleration	Batch mode, columnstore	Photon and Spark optimization
Cost model	Licensing and infrastructure or service consumption	DBUs and applicable infrastructure/service charges
8.4 MAXDOP versus Spark task parallelism
SQL Server:
SELECT
    Currency,
    SUM(Amount)
FROM dbo.Transactions
GROUP BY Currency
OPTION (MAXDOP 8);


MAXDOP limits the degree of parallelism for the relevant execution context and parallel operators.

Spark:
transactions = transactions.repartition(32)


This requests repartitioning into 32 partitions. It does not reserve 32 CPU cores.

If the available execution capacity is eight task slots, 32 appropriately scheduled tasks may execute in approximately four waves.

The conceptual shared principle is parallel execution, but the actual control mechanisms differ.
8.5 Resource Governor versus Databricks compute separation
SQL Server Resource Governor can control certain resource allocations and classify workloads within an instance.

Databricks often achieves architectural isolation by assigning different workload groups independent compute resources and applying compute policies, access controls and warehouse workload management.

Neither mechanism automatically guarantees business-level latency or cost targets. These must be validated through workload measurements.
8.6 Compute policies
Enterprise administrators should use compute policies to establish permitted configurations.

A banking policy might govern:
- Approved runtime versions.
- Permitted VM families.
- Maximum workers.
- Auto-termination.
- Allowed access modes.
- Availability of spot instances.
- Required tags.
- Restrictions on init scripts.
- Approved libraries.
- Networking requirements.
This is an illustrative governance policy design, not a deployed Databricks policy.

A compute policy controls configuration choices. It does not substitute for data access controls or data classification.
9. Enterprise banking workload sizing
9.1 Proposed banking lakehouse compute architecture
Development compute
Engineers, notebooks and synthetic data

Batch jobs
Daily ingestion and reconciliation

Streaming workloads
Payment events and freshness requirements

SQL warehouses
Business reporting and risk analytics


Unity Catalog governed lakehouse
Bronze

Silver

Gold


Independent compute workloads operating over governed persistent data

This is a proposed future architecture for our banking capstone.
9.2 Estimate workload scale from actual M01 data
Our normal M01 dataset has an actual average serialized JSONL size of approximately 244.79 bytes per transaction.

Extrapolate to a hypothetical 100 million transactions per day:
\[
D=100,000,000\times244.7905
\]

\[
D\approx24.479\text{ GB/day}
\]

In binary units:
\[
D\approx22.80\text{ GiB/day}
\]

Annual uncompressed source volume:
\[
24.479\times365
\approx8,934.85\text{ GB}
\]

Approximately 8.93 TB annually.

This projection assumes unchanged average record size and daily volume. It excludes replication, retained CDC history, Delta transaction logs, additional banking attributes, intermediate tables and data growth.

Production payments may have a very different schema and compression ratio.
9.3 Account for processing amplification
Suppose daily source data totals 24.48 GB, but the pipeline performs multiple operations:
Operation	Illustrative bytes processed
Bronze ingestion read	24.48 GB
Bronze write	24.48 GB
Silver transformation read	24.48 GB
Silver write	15 GB
Reconciliation and joins	40 GB
Gold summary write	1 GB
Total logical I/O estimate:
\[
24.48+24.48+24.48+15+40+1
=129.44\text{ GB}
\]

Processing amplification:
\[
A=\frac{129.44}{24.48}\approx5.29
\]

A 24.48 GB incoming dataset may therefore generate over five times its source size in logical pipeline I/O under these assumptions.

Actual physical I/O will depend on compression, caching, pruning, shuffle implementation and storage layout.
9.4 Nightly banking reconciliation sizing
Assume the following proposed production requirements:
Requirement	Value
Data scanned by reconciliation	500 GiB
Shuffle volume	200 GiB
Completion deadline	20 minutes
Reserved non-processing margin	5 minutes
Available processing window	15 minutes
Measured scan capacity per worker	Assumed 150 MiB/s
Planning efficiency	65%
Required scan throughput:
\[
B_{required}=\frac{500\times1024}{15\times60}
\]

\[
B_{required}\approx568.89\text{ MiB/s}
\]

Effective throughput per worker:
\[
B_{worker}=150\times0.65=97.5\text{ MiB/s}
\]

Worker estimate:
\[
N=\left\lceil\frac{568.89}{97.5}\right\rceil=6
\]

Six workers are an initial lower-bound scan-capacity estimate.

They are not a final sizing recommendation because we have not accounted for all join CPU time, shuffle latency, memory pressure, data skew, storage throttling or failure recovery.

A controlled engineering experiment could compare:
Configuration	Workers	vCPUs/worker	Worker memory	Purpose
A	4	8	64 GiB	Smaller baseline
B	8	8	64 GiB	Horizontal scaling
C	4	16	128 GiB	Larger workers
D	Managed	Managed	Managed	Serverless comparison
The VM shapes are illustrative. Select actual approved Azure VM SKUs available in the deployment region.
9.5 Banking BI concurrency planning
Suppose the Gold layer serves:
- Treasury analysts.
- Risk management.
- Finance.
- Compliance.
- Operations.
- Management dashboards.
Avoid allowing a large ad hoc exploratory query to disrupt time-critical regulatory dashboards.

A proposed architecture is:
Warehouse	Consumers	Objective
Operational BI	Daily banking dashboards	Consistent low latency
Risk analytics	Risk models and investigations	High analytical throughput
Regulatory reporting	Scheduled reports	Deadline compliance
Sandbox	Exploratory SQL	Controlled spending
Separate warehouses are justified when the required isolation, concurrency or cost attribution outweighs the extra management and idle capacity.
9.6 Compute planning for streaming workloads
Suppose a payment event stream arrives at:
\[
\lambda=15,000\text{ events/s}
\]

The compute environment processes:
\[
\mu=20,000\text{ events/s}
\]

Utilization:
\[
\rho=\frac{\lambda}{\mu}=75\%
\]

If traffic increases to 25,000 events/s without a capacity increase:
\[
BacklogGrowth=25,000-20,000
\]

\[
BacklogGrowth=5,000\text{ events/s}
\]

After ten minutes:
\[
Backlog=5,000\times600=3,000,000
\]

0850K1.7M2.6M3.4M036910













Suppose traffic subsequently returns to 15,000 events/s.

Spare processing capacity:
\[
20,000-15,000=5,000\text{ events/s}
\]

Estimated backlog clearance time:
\[
3,000,000/5,000=600\text{ seconds}
\]

An additional ten minutes.

This simplified fluid model demonstrates why streaming workloads require headroom rather than compute sized exactly to the average arrival rate.

When choosing actual serverless streaming configurations, verify current support for the required streaming triggers and processing mode. Long-running, low-latency workloads may require different managed pipeline or classic compute configurations.
9.7 Cost attribution in a banking organization
Standard resource tags could include:
application = banking-lakehouse
environment = prod
cost_center = finance
workload = daily-reconciliation
owner = data-engineering
criticality = high


Supported tags and attribution granularity depend on the product.

Use approved organizational identifiers, not actual customer account numbers or sensitive transaction information.
9.8 Billing and cost observability
Databricks exposes usage and pricing system tables on supported accounts with the required access.

Important tables:
system.billing.usage
system.billing.list_prices


A simplified list-price estimate:
SELECT
    u.usage_date,
    u.sku_name,
    SUM(u.usage_quantity) AS usage_quantity,
    ROUND(
        SUM(
            u.usage_quantity *
            p.pricing.effective_list.default
        ),
        2
    ) AS estimated_list_cost_usd

FROM system.billing.usage AS u

JOIN system.billing.list_prices AS p
    ON u.sku_name = p.sku_name
    AND u.cloud = p.cloud
    AND u.usage_end_time >= p.price_start_time
    AND (
        p.price_end_time IS NULL
        OR u.usage_end_time < p.price_end_time
    )

WHERE u.usage_date >= CURRENT_DATE() - INTERVAL 30 DAYS
  AND u.usage_unit = 'DBU'
  AND p.currency_code = 'USD'

GROUP BY
    u.usage_date,
    u.sku_name

ORDER BY
    u.usage_date,
    u.sku_name;


The pricing lookup must be matched to the effective pricing period rather than assuming that the current price applies to all historical consumption. Databricks provides official examples for this usage and pricing-table correlation. 

Microsoft Learn

In your production implementation, validate the join grain, metering units, applicable currency and record correction behavior.
Cost limitations
A list-price estimate may differ from the actual invoice due to:
- Contractual discounts.
- Commitments.
- Promotional pricing.
- Additional platform charges.
- Azure VM and storage charges.
- Networking services.
- Corrections and billing adjustments.
Do not assume that system tables will be accessible in Free Edition.
10. Hands-on laboratories and actual execution evidence
10.1 Laboratory environment availability
Databricks Free Edition provides limited serverless resources and does not allow the classic compute configurations discussed in this lesson.

The official published limits include one SQL warehouse with a 2X-Small size restriction and limited concurrent job tasks. Usage quotas and feature availability also apply. 

Databricks on AWS

Laboratory	Free Edition	Enterprise workspace
Serverless notebook	Supported	Supported
SQL warehouse	Limited configuration	Configurable
Serverless jobs	Subject to supported features and quotas	Supported
Classic compute sizing	No	Supported
Compare worker VM families	No	Supported
Configure instance pools	No	Supported
Spot worker experiment	No	Supported
Toggle classic Photon setting	No	Supported where applicable
Detailed billing attribution	May be unavailable	Subject to permissions
Do not create unnecessary paid cloud infrastructure just to complete the foundational learning objectives.
Laboratory 1 — Re-execute the Lesson 09 banking notebook
Open the existing lesson09_banking_reconcile.py notebook.

Select serverless compute.

Set:
start_date = 2026-12-25
end_date   = 2026-12-26
currency   = ALL


Execute all cells.

The expected result is:
Business date	Currency	Transactions	Net amount
2026-12-25	SGD	25	115.0000
2026-12-25	USD	25	'-140.0000
2026-12-26	SGD	25	365.0000
2026-12-26	USD	25	'-390.0000
Then inspect the compute selection, notebook execution insights and available environment version.
Acceptance criteria
- Original source SHA-256 matches.
- All four financial groups match M01.
- Notebook completes successfully.
- No persistent data modifications occur.
Laboratory 2 — Separate cold and warm notebook execution
Execute:
from time import perf_counter
from pyspark.sql import functions as F

def run_calculation():
    return (
        spark.range(1_000_000)
        .agg(
            F.count("*").alias("n"),
            F.sum("id").alias("total")
        )
        .collect()
    )

start = perf_counter()

result = run_calculation()

print(result)
print("Elapsed seconds:", perf_counter() - start)


Expected result:
n = 1000000

total = 499999500000


Derived mathematically:
\[
S=\frac{1,000,000(999,999)}{2}
\]

\[
S=499,999,500,000
\]

Run it several times using the same session.

Then establish a new notebook session and repeat.

Record:
Experiment	Observations
First run	Elapsed time, startup behavior
Second run	Elapsed time
Third run	Elapsed time
Fresh session run	Elapsed time
The first-run overhead may differ from subsequent runs. A fresh notebook session does not guarantee a physically cold serverless infrastructure fleet, so classify this as a fresh-session experiment rather than proof that all server-side caches and resources have been cleared.
Laboratory 3 — Investigate logical partitioning
Use:
from pyspark.sql import functions as F

for partitions in [4, 16, 64]:

    df = spark.range(
        0,
        1_000_000,
        1,
        partitions
    )

    result = (
        df
        .groupBy(
            (F.col("id") % 100).alias("group_id")
        )
        .count()
    )

    result.explain("formatted")

    rows = result.collect()

    print(
        partitions,
        len(rows),
        sum(r["count"] for r in rows)
    )


Expected logical results:
Requested initial partitions	Groups	Total rows
4	100	1,000,000
16	100	1,000,000
64	100	1,000,000
Different logical partition counts can influence the execution plan without changing the correct result.

Adaptive execution and managed compute behavior may change the final physical partitioning.
Laboratory 4 — Run the 20,000-row M01 workload
Use the PySpark normal-dataset implementation provided in Section 6.

Execute the aggregation and compare all 75 groups with the M01 manifest.

Record:
Input rows:
Result groups:
Elapsed time:
Scan bytes:
Shuffle bytes:
Spill bytes:
Execution profile:
Reconciliation status:


This fixture is small. It is suitable for learning, correctness verification and basic plan inspection, but not for establishing production cluster-sizing requirements.
Laboratory 5 — SQL warehouse comparison
Open the SQL editor and choose your available SQL warehouse.

Run a synthetic SQL workload:
SELECT
    id % 100 AS group_id,
    COUNT(*) AS row_count,
    SUM(id) AS total
FROM RANGE(1000000)
GROUP BY id % 100
ORDER BY group_id;


Expected:
- 100 output groups.
- 10,000 rows per group.
- Total count: 1,000,000.
- Sum across all groups: 499,999,500,000.
Then execute the M01 SQL reconciliation query from Section 6.11.

Compare its financial output with the serverless notebook output.
Evidence to collect
- Warehouse type and size.
- Query history.
- Total elapsed duration.
- Available query profile.
- Scan bytes.
- Operator metrics.
- Shuffle and spill metrics where exposed.
- Result correctness.
The objective is to see how the same data can be processed through a SQL-specialized execution endpoint and a general Spark notebook environment.
Laboratory 6 — Serverless job execution
Where available in Free Edition:
1. Open Lakeflow Jobs.
2. Create a practice job.
3. Add a notebook task.
4. Select the existing Lesson 09 notebook.
5. Configure the notebook parameters.
6. Select serverless compute.
7. Execute the job manually.
8. Inspect the job execution history.
Example parameters:
{
  "start_date": "2026-12-26",
  "end_date": "2026-12-26",
  "currency": "SGD"
}


Expected:
Count: 25
Currency: SGD
Net amount: 365.0000
Status: PASS


If the performance-mode control is available, compare standard and performance-optimized modes.

Record startup, run duration and correctness separately. Do not claim DBU savings unless you have metered usage data.
Laboratory 7 — Compare three compute configurations
This directly addresses the Lesson 10 practical requirement in our master roadmap.

Create an engineering decision record covering:
Configuration	A	B	C
Compute	Serverless notebook	Serverless job	Classic jobs
Workload	M01 baseline	M01 baseline	M01 baseline
Infrastructure management	Managed	Managed	Customer-configured
Code version	41422be	41422be	41422be
Source data	Identical	Identical	Identical
Business parameters	Identical	Identical	Identical
Primary purpose	Development	Automation	Specialized infrastructure
Live execution	Pending user lab	Pending user lab	Enterprise-only
Use documented rates and measured consumption for the cost comparison.

Do not assign a classic DBU rate to a Free Edition resource or invent a physical worker count for serverless compute.
Decision record template
decision:
  workload: banking_daily_reconciliation

  source:
    fixture: M01_golden_baseline
    code_commit: "41422be"

  configurations:
    - serverless_notebook
    - serverless_job
    - classic_jobs

  acceptance:
    financial_reconciliation: exact_match
    duplicate_transactions: 0

  observations:
    startup_seconds: null
    execution_seconds: null
    result_groups: null
    dbus_consumed: null
    vm_node_hours: null
    total_cost_usd: null

  selected_configuration: null

  rationale: >
    Establish correctness, compatibility,
    completion time and workload cost.


Null values deliberately represent missing observations rather than fabricated measurements.
Laboratory 8 — Enterprise-only classic compute experiment
If you have access to an authorized paid Azure Databricks workspace, create controlled short-lived test configurations.

Example experiment:
Configuration	Driver	Workers	Worker vCPUs	Autoscaling
A	Same approved type	2	8	Disabled
B	Same approved type	4	8	Disabled
C	Same approved type	2–8	8	Enabled
Use a common supported runtime, equivalent node types, identical input data and approved access mode.

Record actual instance sizes and DBU rates.

Then repeat with Photon enabled where configurable and applicable.
Benchmark design
For each configuration:
- Record startup separately.
- Run the same workload repeatedly.
- Verify output correctness for every run.
- Record median execution duration.
- Compare peak memory, shuffle and spill.
- Capture actual metered consumption.
- Stop the resources immediately after testing.
For a reliable p95 latency estimate, collect sufficiently many representative runs. Three or five samples are useful for preliminary comparisons, but insufficient for a defensible production tail-latency claim.
Laboratory 9 — Local reproducibility and SQL verification
Actual Lesson 09 regression results
I reran the existing test suite successfully.
test_all ............... ok
test_bad_date .......... ok
test_currency .......... ok
test_empty ............. ok
test_identifier ........ ok
test_net_by_currency ... ok
test_report ............ ok
test_reversed .......... ok
test_sgd ............... ok
test_tamper ............ ok
test_usd ............... ok

Ran 11 tests in 0.005s

OK


The test suite remains unchanged.

I also independently ran a local SQL reconciliation using SQLite 3.55.0. Monetary amounts were represented as scaled integers, and Singapore business dates were normalized before loading into the temporary in-memory SQL database.

The following is a standalone reproducible version of that experiment.
import sqlite3
import json
import zipfile

from decimal import Decimal
from datetime import datetime
from zoneinfo import ZoneInfo

archive = zipfile.ZipFile("banking-m01.zip")

manifest = json.loads(
    archive.read(
        "banking-m01/fixtures/manifest.json"
    )
)

db = sqlite3.connect(":memory:")

db.execute("""
    CREATE TABLE transactions
    (
        transaction_id TEXT PRIMARY KEY,
        business_date TEXT,
        currency TEXT,
        amount_units INTEGER,
        direction TEXT
    )
""")

fixtures = [
    (
        "baseline",
        "banking-m01/fixtures/source/transactions.jsonl",
        manifest["expected"]["baseline"]
    ),
    (
        "normal",
        "banking-m01/fixtures/normal/transactions.jsonl",
        manifest["expected"]["normal_totals"]
    )
]

for name, path, expected in fixtures:

    db.execute("DELETE FROM transactions")

    for line in archive.read(path).splitlines():

        record = json.loads(line)

        business_date = (
            datetime.fromisoformat(record["posted_at"])
            .astimezone(ZoneInfo("Asia/Singapore"))
            .date()
            .isoformat()
        )

        amount_units = int(
            Decimal(record["amount"]) * 10000
        )

        db.execute(
            """
            INSERT INTO transactions
            VALUES (?, ?, ?, ?, ?)
            """,
            (
                record["transaction_id"],
                business_date,
                record["currency"],
                amount_units,
                record["direction"]
            )
        )

    rows = db.execute("""
        SELECT
            business_date,
            currency,
            COUNT(*),
            SUM(
                CASE direction
                    WHEN 'CREDIT' THEN amount_units
                    WHEN 'DEBIT' THEN -amount_units
                END
            )
        FROM transactions
        GROUP BY business_date, currency
        ORDER BY business_date, currency
    """).fetchall()

    actual = {
        f"{business_date}|{currency}": [
            count,
            net
        ]
        for business_date, currency, count, net in rows
    }

    assert actual == expected

    print(
        name,
        "rows:", sum(r[2] for r in rows),
        "groups:", len(rows),
        "status: PASS"
    )

db.close()
archive.close()


Actual SQL verification results:
Dataset	Rows	Groups	M01 control comparison
Golden baseline	100	4	PASS
Normal dataset	20,000	75	PASS
This is actual SQL execution in SQLite, not Databricks SQL, SQL Server or distributed Spark execution.

The experiment independently establishes the correctness of the expected aggregate results.
10.2 Actual versus proposed execution summary
M01 source and previous notebook verified
Original artifacts retained
Actual

Lesson 09 regression suite
11 tests passed again
Actual

Normal dataset reconciliation
20,000 rows and all 75 control groups matched
Actual

Local SQL execution
Independent SQLite verification
Actual

Databricks Spark and SQL warehouse execution
Requires your workspace
Pending

Classic compute, Photon and autoscaling comparison
Requires compatible enterprise compute
Pending

Resource and cost calculations
Analytical models, not invoice or benchmark results
Illustrative


PySpark was unavailable in the local environment, and no live Databricks workspace was accessible for these experiments.

Accordingly, I have not invented compute startup timings, Photon speedups, worker utilization metrics, query profiles or actual cloud charges.
11. Troubleshooting, anti-patterns and production best practices
11.1 Compute troubleshooting matrix
Symptom	Possible cause	Evidence to inspect	Corrective action
Slow startup	Provisioning delay	Compute events and job timeline	Serverless, appropriate pool or job sharing
Low CPU utilization	I/O bound workload	Scan throughput, I/O wait, task metrics	Optimize data access
High CPU utilization	Computational workload	Operator profile and CPU metrics	Optimize logic or increase CPU
Driver OOM	Large collected results or metadata	Driver logs and memory	Avoid collection; size driver
Executor OOM	Large working set or skew	Executor/task failure and memory metrics	Repartition, optimize joins, adjust memory
Heavy spilling	Insufficient execution memory	Spill bytes and operator profile	Reduce working set or increase appropriate capacity
High shuffle volume	Join or repartition overhead	Exchange operators	Optimize joins and partitioning
One very slow task	Skew or straggler	Task duration distribution	Investigate hot partitions
Warehouse queueing	Insufficient concurrency capacity	Queued queries	Increase available warehouse clusters
Slow individual SQL query	Insufficient per-query resources or inefficient plan	Query profile	Optimize query; evaluate larger warehouse size
Worker eviction	Spot or infrastructure interruption	Compute events	Retry or select on-demand resources
Scaling fails	VM quota, availability or policy	Provisioning errors	Review Azure quota and policy
Unexpected DBUs	Idle time, scaling or workload changes	Usage and job history	Attribute cost; right-size compute
Unsupported API	Access mode/serverless restriction	Runtime error	Use portable API or compatible compute
11.2 Performance investigation method
1. Verify financial correctness
Input version, record counts, decimal totals and reconciliation
2. Identify the slow phase
Startup, queue, execution, transfer or commit
3. Inspect the execution plan
Scans, filters, joins, exchanges and aggregates
4. Inspect resource saturation
CPU, memory, local disk, network and storage
5. Identify the bottleneck
Parallelism, skew, spilling, I/O, driver or infrastructure
6. Change one major variable
Worker size, count, query plan or execution mode
7. Repeat representative tests
Compare correctness, latency and complete workload cost

The correct response to poor performance is not automatically to increase cluster size.
11.3 Common architectural anti-patterns
Anti-pattern 1: Oversizing every workload
A 100-row banking reconciliation fixture does not require a large multi-worker cluster.

The startup cost alone may dominate its execution.
Anti-pattern 2: Comparing DBU prices without usage
A lower DBU rate does not guarantee a lower bill.
\[
Cost=Usage\times Rate
\]

Both dimensions must be considered.
Anti-pattern 3: Treating serverless as unlimited
Serverless execution still faces service limits, resource availability, security restrictions, supported API constraints and data access bottlenecks.
Anti-pattern 4: Increasing warehouse size to solve all concurrency problems
If individual queries are already efficient and users primarily experience queueing, increased concurrency capacity may be more effective.
Anti-pattern 5: Increasing workers to solve driver OOM
Worker execution memory is not automatically part of driver memory.
Anti-pattern 6: Running all production jobs on shared interactive compute
This creates unnecessary contention, state coupling and cost attribution problems.
Anti-pattern 7: Choosing spot capacity without replay safety
Interruptions may cause recomputation and repeated execution of external operations.

Reapply the idempotency principles from Lesson 06.
Anti-pattern 8: Changing financial logic during benchmarking
Changing decimal precision, filtering away problematic records or altering business-date behavior invalidates a performance comparison.
Anti-pattern 9: Treating an execution profile as a complete cost report
Query profiles describe execution behavior. Billing data is needed to establish actual metered cost.
11.4 Production compute readiness checklist
Enterprise compute readiness
0/14

[ ] Workload latency and throughput requirements documented
[ ] Financial reconciliation controls established
[ ] Compute compatibility verified
[ ] Runtime or environment version approved
[ ] Workload execution identity configured
[ ] Unity Catalog permissions verified
[ ] Compute policies applied
[ ] Representative data volumes tested
[ ] CPU, memory and I/O bottlenecks investigated
[ ] Autoscaling boundaries validated
[ ] Failure and retry behavior validated
[ ] Auto-termination or lifecycle configured
[ ] Actual metered cost reviewed
[ ] Operational alerts and ownership established
Use this checklist before deploying a production workload, not as evidence that our current learning environment is production-ready.
12. Key takeaways, official references and next lesson
12.1 Essential engineering principles
Principle	Key understanding
Storage-compute separation	Persistent data survives independent compute lifecycles
Classic compute	Provides control over applicable infrastructure configurations
Serverless compute	Moves infrastructure management to Databricks
Interactive compute	Optimized for convenient development and exploration
Jobs compute	Designed for automated execution lifecycles
SQL warehouse	SQL-specialized compute endpoint, not persistent table storage
Driver	Coordinates Spark execution
Workers	Provide distributed processing capacity
Partitions	Determine logical units of distributed computation
Databricks Runtime	Packaged execution software environment
Spark Connect	Client-server abstraction for Spark execution
Access modes	Govern workload attachment and isolation
Photon	Accelerates supported execution operators
Autoscaling	Adjusts execution capacity but cannot fix every bottleneck
Instance pools	Reduce classic provisioning latency at potential idle VM cost
Spot instances	Trade infrastructure price for interruption risk
DBUs	Meter platform consumption, not direct CPU capacity
Cost engineering	Optimize cost per correct, successful workload
The most important principle is:

Choose compute based on measured workload behavior, financial correctness, compatibility, operational reliability and complete workload cost—not merely cluster size or hourly price.
12.2 Certification relevance
The official Data Engineer Associate exam guide dated May 4, 2026 includes selecting appropriate compute for a given use case and understanding cluster configuration for performance requirements. 

May 4,2026

Lesson 10 establishes the engineering foundations for these objectives.

The deeper coverage of:
- Amdahl's Law.
- Spark memory budgeting.
- Shuffle throughput modeling.
- Queueing relationships.
- Spot interruption economics.
- Cost optimization.
is supplementary engineering knowledge that will also support later performance engineering phases.
12.3 Official references
Compute architecture and configuration
Reference	Focus
Azure Databricks compute	Overall compute architecture
Compute selection recommendations	Workload-based configuration selection
Classic compute overview	Classic resources and execution
Compute configuration reference	Driver, workers, autoscaling and spot
Classic compute best practices	Resource sizing
Compute for Lakeflow Jobs	Automated workload configuration
Instance pools	Instance reuse and provisioning
Serverless, Runtime and security
Reference	Focus
Serverless compute	Managed compute
Serverless limitations	APIs and configuration restrictions
Serverless performance modes	Standard versus performance-optimized mode
Runtime release notes	Runtime versions
Runtime support lifecycles	LTS and upgrades
Environment versions	Serverless client environments
Standard compute	Shared compute isolation
Dedicated compute	Dedicated execution requirements
Photon	Vectorized execution
SQL warehouses and cost
Reference	Focus
SQL warehouse types	Classic, pro and serverless
SQL warehouse sizing and queuing	Concurrency and autoscaling
Query profile	Execution diagnostics
Azure Databricks pricing	Published pricing
Billing usage system table	Metered consumption
Pricing system table	Historical list prices
Monitor costs using system tables	Cost attribution
Apache Spark internals
- Spark Cluster Mode Overview
- Spark Configuration
- Spark Tuning Guide
- Spark SQL Performance Tuning
- Spark Connect
Learning environment and certification
- Databricks Free Edition limitations
- Databricks Certified Data Engineer Associate
- Official Exam Guide — May 4, 2026
12.4 Lesson 10 completion checklist
Lesson 10 laboratory progress
11/15

[x] Classic and serverless compute architecture
[x] Driver, workers, executors and task scheduling
[x] Interactive, job and SQL compute selection
[x] Runtime, Spark Connect and access modes
[x] Photon and vectorized execution
[x] CPU, memory and network sizing mathematics
[x] Autoscaling, pools and spot instances
[x] DBU and infrastructure cost models
[x] Enterprise banking compute architecture
[x] Reuse and verify original M01 and Lesson 09 artifacts
[x] Execute local regression and SQL verification
[ ] Execute serverless notebook laboratory
[ ] Execute SQL warehouse laboratory
[ ] Execute and observe serverless job
[ ] Capture actual compute decision record
The theory and local implementation work are covered. The live Databricks laboratories remain for execution in your workspace.
The design decisions for this lesson were to preserve the existing M01 data and Lesson 09 notebook unchanged, add a separate normal-dataset compute exercise, use local SQLite as an independent correctness reference, and use documented rate examples with hypothetical capacity and usage figures.

No actual Databricks performance or cloud billing results have been claimed.
Next lesson
Lesson 11 — Unity Catalog Fundamentals: Catalogs, Schemas, Tables & Volumes
The next lesson introduces the governance and metadata architecture that connects our workloads to persistent banking data.

So far, we have concentrated on:
Lesson 07: Platform
Lesson 08: Internal infrastructure
Lesson 09: Development environment
Lesson 10: Execution resources
Lesson 11: Data governance and object organization


We will investigate:
- Unity Catalog architecture.
- Account-level metastore.
- Workspace and metastore associations.
- Catalogs and schemas.
- Managed and external tables.
- Managed and external volumes.
- Three-level namespace.
- Metadata and physical storage separation.
- Object ownership and privilege inheritance.
- Storage credentials and external locations.
- Unity Catalog versus Hive Metastore.
- SQL Server database and schema comparisons.
- Banking Bronze, Silver and Gold namespaces.
- Practical Free Edition governance laboratories.
Reusable Lesson 11 prompt
Start Lesson 11 — Unity Catalog Fundamentals: Catalogs, Schemas, Tables & Volumes. Follow our Databricks Data Engineering Master Roadmap v2.0 and established 12-section learning standard. Teach me in full technical detail, including Unity Catalog internal architecture, account and metastore relationships, workspace assignments, catalogs, schemas, three-level namespaces, managed and external tables, managed and external volumes, metadata versus physical storage, object ownership, privilege inheritance, storage credentials, external locations, identity and authorization flows, Unity Catalog versus Hive Metastore, legacy DBFS and mounts, SQL Server database and schema comparisons, internal diagrams, enterprise banking governance architecture and practical Free Edition laboratories. Reuse our actual M01 banking fixtures and Lesson 09 parameterized notebook. Establish the governed banking object hierarchy for our future Bronze, Silver and Gold pipelines. Distinguish actual execution results from conceptual architecture. No knowledge assessment.
 Copy Lesson 11 prompt
After completing Lessons 11 and 12, we will consolidate our work into Milestone M02 — Databricks Platform Foundations.
