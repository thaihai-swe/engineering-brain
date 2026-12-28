# **Lesson 13 — Apache Spark Fundamentals & Distributed Computing Architecture**

**Phase 03 — Spark Architecture and Execution**

Databricks Data Engineering Master Roadmap v2.0

# **1. Learning objectives and engineering context**

In Phase 01, we studied the fundamental problems that data engineering systems solve. In Phase 02, we established the Databricks platform foundations, including compute, notebooks, Unity Catalog, governed storage and reproducible financial reconciliation.

Beginning with Lesson 13, we move inside the distributed execution engine itself.

Our objective is not merely to learn PySpark syntax. It is to understand what happens internally when a Spark application processes data, why certain operations are expensive, how execution is distributed, how failures are recovered and how to design correct, scalable enterprise data pipelines.

## **1.1 Transition into Phase 03**

**Phase 01 — Data Engineering Foundations**

M01: Banking fixtures, CDC, incremental processing and financial controls

**Phase 02 — Databricks Platform Fundamentals**

M02: Local integration complete; live Databricks acceptance pending

**Phase 03 — Spark Architecture and Execution**

Distributed computation, scheduling, shuffle, memory and execution optimization

Lesson 13 — Apache Spark fundamentals

## **1.2 Learning objectives**

By the end of this lesson, you will understand:

- Distributed computing and shared-nothing architecture.
- Spark applications, drivers, executors and cluster managers.
- SparkContext, SparkSession and Spark Connect.
- RDDs, DataFrames and Datasets.
- Lazy evaluation, transformations and actions.
- Partitioning, lineage and directed acyclic graphs.
- Jobs, stages, tasks and scheduling.
- Narrow and wide dependencies.
- Shuffle, serialization and data locality.
- Fault tolerance, recomputation, caching and persistence.
- Differences between Spark and SQL Server parallel execution.
- Exact financial reconciliation across distributed partitions.
- Practical execution-plan investigation in PySpark and Databricks.

## **1.3 Existing banking engineering assets**

We will carry forward the following assets from our completed foundational lessons.

| Asset                                | Purpose in Phase 03                               |
| ------------------------------------ | ------------------------------------------------- |
| M01 golden baseline — 100 records    | Exact distributed correctness verification        |
| M01 normal workload — 20,000 records | Partitioning and execution experiments            |
| M01 incremental batches              | Future distributed CDC processing                 |
| Lesson 09 parameterized notebook     | Reusable workload interface                       |
| Lesson 11 Unity Catalog hierarchy    | Governed input and output locations               |
| M02 integration package              | Regression tests and independent financial oracle |

The original golden reconciliation remains our primary correctness invariant.

| Business date | Currency | Transactions | Net amount |
| ------------- | -------- | ------------ | ---------- |
| 2026-12-25    | SGD      | 25           | 115.0000   |
| 2026-12-25    | USD      | 25           | -140.0000  |
| 2026-12-26    | SGD      | 25           | 365.0000   |
| 2026-12-26    | USD      | 25           | -390.0000  |

Changing the number of partitions, execution workers or aggregation strategy must not change these financial results.

# **2. Distributed computing fundamentals**

## **2.1 Why distributed computing exists**

A single computer has finite resources:

- CPU processing capacity.
- Physical memory.
- Storage throughput.
- Network bandwidth.
- Concurrent execution capacity.

Vertical scaling, also called scaling up, increases the resources available to one machine.

Horizontal scaling, also called scaling out, distributes work across multiple machines.

**Vertical scaling**

Increase CPU, memory and storage capacity on one machine.

**Horizontal scaling**

Distribute computation across multiple machines.

Spark primarily addresses the horizontal scaling problem.

It provides a programming and execution model that divides a large computation into smaller units that can execute across multiple resources.

## **2.2 Shared-nothing architecture**

In a shared-nothing execution architecture, individual nodes generally have their own CPU, memory and local execution resources.

**Node A**

CPU

Memory

Local disk

**Node B**

CPU

Memory

Local disk

**Node C**

CPU

Memory

Local disk

Network communication

Shared persistent object storage

Shared-nothing compute can coexist with shared cloud object storage.

This is particularly important in Databricks.

The compute resources do not share a single physical memory address space, but they can access the same governed persistent datasets.

An executor cannot directly read another executor's ordinary in-memory objects as if they belonged to the same process.

Data exchange requires communication, serialization and appropriate execution protocols.

## **2.3 Concurrency versus parallelism versus distribution**

| Concept                | Meaning                                                                 |
| ---------------------- | ----------------------------------------------------------------------- |
| Concurrency            | Multiple units of work make progress during overlapping periods         |
| Parallelism            | Multiple units of work execute simultaneously                           |
| Distribution           | Work executes across independently communicating processes or machines  |
| Multithreading         | Multiple threads execute within a process                               |
| Multiprocessing        | Multiple independent processes execute work                             |
| Distributed processing | Multiple execution processes cooperate across a distributed environment |

A Spark application can exhibit all these properties.

A single executor may execute multiple tasks concurrently using different CPU cores, while multiple executors execute tasks across separate machines.

## **2.4 Data parallelism**

Consider 100 banking transactions.

Instead of processing all records sequentially, we can divide them into four partitions.

100 transaction records

**P0**

## **25**

Records

**P1**

## **25**

Records

**P2**

## **25**

Records

**P3**

## **25**

Records

Task 0

Task 1

Task 2

Task 3

Combine partial results

Each partition can be processed independently until the computation requires coordination or redistribution.

This is the foundation of Spark's distributed processing model.

## **2.5 Mathematical model of distributed execution**

Let:

\\[ D=\\{r_1,r_2,\ldots,r_N\\} \\]

Partition the dataset into \\(P\\) disjoint subsets:

\\[ D=D_1\cup D_2\cup\cdots\cup D_P \\]

For non-overlapping partitions:

\\[ D_i\cap D_j=\varnothing,\quad i\ne j \\]

The total record count is:

\\[ N=\sum\_{i=1}^{P}|D_i| \\]

For balanced partitions:

\\[ |D_i|\approx\frac{N}{P} \\]

Our 20,000-record banking workload can be logically divided as follows.

| Partitions | Average records per partition |
| ---------- | ----------------------------- |
| 1          | 20,000                        |
| 2          | 10,000                        |
| 4          | 5,000                         |
| 8          | 2,500                         |
| 16         | 1,250                         |
| 32         | 625                           |
| 100        | 200                           |

More partitions do not necessarily mean faster execution. Every partition introduces scheduling and processing overhead.

## **2.6 Speedup and parallel efficiency**

Speedup is defined as:

\\[ S(P)=\frac{T_1}{T_P} \\]

Parallel efficiency is:

\\[ E(P)=\frac{S(P)}{P} \\]

Suppose a workload requires 100 seconds on one processing resource and 30 seconds on four equivalent resources.

\\[ S(4)=\frac{100}{30}=3.33 \\]

\\[ E(4)=\frac{3.33}{4}=83.33\\% \\]

The difference between ideal and observed speedup may arise from scheduling, communication, serialization, skew or sequential work.

## **2.7 Amdahl's Law**

If fraction \\(f\\) of a workload is parallelizable, theoretical speedup is:

\\[ S(P)=\frac{1}{(1-f)+\frac{f}{P}} \\]

### **Distributed computing scalability simulator**

Parallelizable workload

## **90%**

Processing resources

## **8**

Theoretical speedup

# **4.71×**

Efficiency

# **58.8%**

100s workload

# **21.2s**

Theoretical speedup versus processing resources. Excludes additional communication and scheduling overhead.

With a 90% parallelizable workload, even infinitely many processors cannot exceed a theoretical speedup of 10×.

Distributed execution is therefore an optimization problem, not simply a resource allocation problem.

# **3. Problem statement — Distributed banking transaction processing**

## **3.1 The single-machine limitation**

Consider an enterprise bank processing transactions from:

- Core banking systems.
- Credit card platforms.
- ATM networks.
- Mobile banking applications.
- Payment gateways.
- International settlement systems.

Assume the following hypothetical production workload.

| Metric                      | Value       |
| --------------------------- | ----------- |
| Daily transactions          | 100 million |
| Average record size         | 500 bytes   |
| Daily uncompressed volume   | 50 GB       |
| Monthly uncompressed volume | 1.5 TB      |
| Annual uncompressed volume  | 18.25 TB    |
| Processing deadline         | 30 minutes  |

The required average processing throughput is:

\\[ Throughput=\frac{100,000,000}{30\times60} \\]

\\[ Throughput\approx55,556\ records/sec \\]

The corresponding raw input bandwidth is approximately:

\\[ 55,556\times500=27.78\ MB/sec \\]

However, raw input bandwidth alone does not determine the actual processing requirements.

The pipeline may also perform:

- JSON deserialization.
- Schema validation.
- Timestamp normalization.
- Account reference joins.
- Currency validation.
- Duplicate detection.
- Financial aggregation.
- Data redistribution.
- Delta table writes.

Each operation consumes additional resources.

## **3.2 Distributed reconciliation problem**

Our initial Spark engineering problem is:

> Given a dataset of banking transactions, calculate the exact transaction count and signed monetary total for each Singapore business date and currency, independently of how the dataset is partitioned.

The aggregation key is:

\\[ K=(BusinessDate,Currency) \\]

The signed monetary value is:

\\[ V(r)= \begin{cases} Amount(r),& Direction=CREDIT\\\ -Amount(r),& Direction=DEBIT \end{cases} \\]

The reconciliation result for each key is:

\\[ R(K)=\left( \sum\_{r\in K}1, \sum\_{r\in K}V(r) \right) \\]

This operation is suitable for distributed processing because counts and exact monetary sums can be partially aggregated and combined.

## **3.3 Distributed processing invariants**

| Invariant              | Requirement                                           |
| ---------------------- | ----------------------------------------------------- |
| Completeness           | Every accepted input record contributes exactly once  |
| Partition independence | Changing partition count does not change results      |
| Monetary correctness   | Four decimal places are preserved                     |
| Timezone correctness   | Business dates use Asia/Singapore                     |
| Currency isolation     | Different currencies are not added together           |
| Recovery correctness   | Recomputed partitions do not duplicate contributions  |
| Reproducibility        | Equivalent inputs produce equivalent business results |

We will use these invariants to evaluate both our standalone Python implementation and the future Spark execution.

# **4. Apache Spark internal architecture**

## **4.1 What is Apache Spark?**

Apache Spark is a distributed computation engine designed for large-scale data processing.

Spark provides several related processing capabilities.

**Spark SQL**

Structured data and SQL

**Structured Streaming**

Incremental stream processing

**MLlib**

Distributed machine learning

**GraphX**

Graph processing in Scala

**Spark execution engine**

Scheduling · memory · shuffle · distributed execution

Cluster resources and storage systems

Spark is an execution engine, not inherently a database management system or a persistent storage system.

It can process data stored in many systems, including Parquet, Delta Lake, cloud object storage and relational databases.

## **4.2 Spark application architecture**

A conventional Spark application consists of a driver and one or more executors.

User application — Python, Scala, Java or SQL

**Driver process**

SparkSession

SparkContext

DAG Scheduler

Task Scheduler

Cluster manager

**Worker node 1**

**Executor**

Task 1

Task 2

Execution memory

Block Manager

Local disk and shuffle files

**Worker node 2**

**Executor**

Task 1

Task 2

Execution memory

Block Manager

Local disk and shuffle files

Persistent data storage

Conceptual classic Spark architecture. Managed serverless implementations may expose different process and resource boundaries.

## **4.3 Spark driver**

The driver is responsible for coordinating the Spark application.

Its major responsibilities include:

| Responsibility           | Description                                         |
| ------------------------ | --------------------------------------------------- |
| Application coordination | Maintains application-level execution state         |
| Plan construction        | Builds and coordinates computation plans            |
| DAG scheduling           | Organizes execution into stages                     |
| Task scheduling          | Submits tasks to available execution resources      |
| Metadata tracking        | Tracks partitions, dependencies and execution state |
| Result coordination      | Receives or coordinates task results                |
| Failure handling         | Coordinates applicable retries and recomputation    |
| Broadcast coordination   | Distributes supported shared read-only values       |

The driver is not normally responsible for processing every transaction individually.

For example:

```python
df = spark.read.parquet("/data/transactions")

result = df.groupBy("currency").sum("amount")
```

The application constructs a distributed computation. The executors perform the partition-level work when execution is triggered.

### **Driver memory failure**

Consider:

```python
rows = df.collect()
```

If `df` contains 100 million records, collecting all records into the client or driver-side environment can exhaust memory.

The fact that Spark has many executors does not mean the receiving process has unlimited memory.

## **4.4 Spark executors**

An executor is an application-associated execution process in conventional Spark architecture.

Executors are responsible for:

- Executing assigned tasks.
- Processing data partitions.
- Performing serialization and deserialization.
- Reading source data.
- Producing shuffle data.
- Fetching shuffle data.
- Caching partitions.
- Reporting execution metrics.
- Returning task results.

An executor can execute multiple tasks concurrently, subject to allocated resources and task requirements.

For example:

| Executor   | Allocated cores | Illustrative concurrent tasks |
| ---------- | --------------- | ----------------------------- |
| Executor A | 4               | 4                             |
| Executor B | 4               | 4                             |
| Executor C | 4               | 4                             |
| Total      | 12              | 12                            |

This assumes each task requires one CPU core and no additional scheduling constraints.

## **4.5 Worker versus executor versus task**

These terms are frequently confused.

| Component     | Meaning                                                |
| ------------- | ------------------------------------------------------ |
| Worker node   | Machine or infrastructure resource hosting computation |
| Executor      | Application execution process                          |
| Executor core | CPU resource allocated to executor execution           |
| Task          | Individual scheduled computation unit                  |
| Partition     | Logical subdivision of a dataset                       |
| Driver        | Application coordination process                       |

A worker can host one or more executors depending on deployment configuration.

An executor can process many partitions over its lifetime.

A task generally processes one partition for a particular stage.

A partition is not permanently assigned to a particular worker.

## **4.6 Cluster managers**

Spark supports several cluster management environments.

| Cluster manager                   | Responsibility                                                  |
| --------------------------------- | --------------------------------------------------------------- |
| Spark Standalone                  | Spark's own cluster resource manager                            |
| Hadoop YARN                       | Resource management within Hadoop environments                  |
| Kubernetes                        | Container-oriented resource orchestration                       |
| Local mode                        | Executes locally without a separate distributed cluster manager |
| Databricks-managed infrastructure | Managed provisioning and execution resources                    |

Databricks manages much of the underlying infrastructure lifecycle for supported compute.

You should not assume Databricks exposes the same administrative controls as a self-managed Spark Standalone or Kubernetes deployment.

## **4.7 Application isolation**

In conventional Spark deployments, different applications generally have their own executor processes.

**Application A**

Driver A

Executors A1, A2

**Application B**

Driver B

Executors B1, B2

Shared infrastructure resource management

Shared governed persistent data

The applications may access the same persistent Delta tables, but ordinary executor memory is not automatically shared between them.

# **5. Deep technical engineering — Spark programming and execution model**

## **5.1 SparkContext**

`SparkContext` is the foundational entry point to conventional Spark execution capabilities.

Historically, Spark applications interact with the cluster through a SparkContext.

```python
from pyspark import SparkContext

sc = SparkContext.getOrCreate()
```

In traditional PySpark:

```python
sc = spark.sparkContext
```

SparkContext provides access to capabilities such as:

- RDD creation.
- Broadcast variables.
- Accumulators.
- Application configuration.
- Job coordination.
- Cluster interaction.

On Spark Connect and Databricks serverless environments, direct SparkContext access may not be supported.

For our Databricks laboratories, prefer supported SparkSession, DataFrame and SQL interfaces.

## **5.2 SparkSession**

SparkSession is the unified entry point for structured Spark processing.

```python
from pyspark.sql import SparkSession

spark = (
    SparkSession.builder
    .appName("BankingLesson13")
    .master("local[4]")
    .getOrCreate()
)
```

This is suitable for a standalone local PySpark application.

Inside Databricks, use the provided session:

```python
spark
```

Do not create a new local Spark master inside a Databricks notebook.

SparkSession provides:

```python
spark.read
spark.sql(...)
spark.createDataFrame(...)
spark.table(...)
spark.catalog
spark.conf
```

A SparkSession is not equivalent to an executor or worker node.

Multiple sessions may share an underlying SparkContext in traditional Spark architecture while maintaining separate session-level SQL configuration and temporary views.

## **5.3 Traditional PySpark versus Spark Connect**

**Traditional PySpark**

Python application

Py4J bridge

Driver JVM

Executors

**Spark Connect**

Python client

Protocol / gRPC

Remote Spark service

Execution resources

Spark Connect sends representations of computation plans to a remote Spark service.

This separates the client application from the server-side execution environment.

Consequences include:

| Capability               | Traditional PySpark                  | Spark Connect                          |
| ------------------------ | ------------------------------------ | -------------------------------------- |
| DataFrame API            | Supported                            | Supported subset, expanding by version |
| SQL API                  | Supported                            | Supported                              |
| Direct SparkContext      | Generally available                  | Not supported                          |
| RDD API                  | Available                            | Not supported                          |
| Direct JVM access        | Possible through internal interfaces | Not available in the same manner       |
| Client-server separation | Closely coupled                      | Explicit                               |

This architectural distinction explains why some older PySpark examples cannot run unchanged on Databricks serverless compute.

## **5.4 Resilient Distributed Datasets — RDDs**

RDD stands for **Resilient Distributed Dataset**.

An RDD is an immutable, partitioned collection of elements that can be processed in parallel and reconstructed through lineage where applicable.

The five important conceptual RDD properties are:

| Property            | Meaning                            |
| ------------------- | ---------------------------------- |
| Partitions          | Logical subdivisions of data       |
| Compute function    | How each partition is calculated   |
| Dependencies        | Relationships with parent RDDs     |
| Partitioner         | Optional key-to-partition mapping  |
| Preferred locations | Optional data locality information |

### **Basic RDD example**

Traditional PySpark or local Spark:

```python
rdd = sc.parallelize(
    [10, 20, 30, 40, 50, 60],
    3
)

result = rdd.map(lambda x: x * 2)

print(result.collect())
```

Expected:

```plaintext
[20, 40, 60, 80, 100, 120]
```

Partition 010, 20

Partition 130, 40

Partition 250, 60

map(x → x × 2)

Partition 020, 40

Partition 160, 80

Partition 2100, 120

The transformation creates a new RDD rather than mutating the original RDD.

## **5.5 DataFrames**

A DataFrame is a distributed collection of structured rows with named columns and a schema.

```python
df = spark.createDataFrame(
    [
        ("SGD", 100),
        ("USD", 200),
        ("SGD", 300)
    ],
    ["currency", "amount"]
)
```

```python
df.groupBy("currency").sum("amount").show()
```

Expected, with row ordering unspecified:

| Currency | sum(amount) |
| -------- | ----------- |
| SGD      | 400         |
| USD      | 200         |

Unlike arbitrary RDD functions, DataFrame expressions expose structured computation to the Spark SQL optimizer.

```python
df.filter(F.col("amount") > 100)
```

Spark can understand that this operation is a predicate involving a specific column and constant.

That enables optimizations such as predicate pushdown, column pruning and expression simplification where supported.

## **5.6 Datasets**

The Dataset API provides strongly typed distributed collections in Scala and Java.

Scala example:

```scala
case class Transaction(
    currency: String,
    amount: BigDecimal
)

val transactions = Seq(
    Transaction("SGD", BigDecimal("100.00")),
    Transaction("USD", BigDecimal("200.00"))
).toDS()
```

Datasets use encoders to translate between JVM objects and Spark's internal structured representation.

PySpark does not expose the same strongly typed Dataset API.

In Scala, a DataFrame is effectively a `Dataset[Row]`.

## **5.7 RDD versus DataFrame versus Dataset**

| Characteristic                        | RDD                             | DataFrame      | Dataset                 |
| ------------------------------------- | ------------------------------- | -------------- | ----------------------- |
| Abstraction level                     | Low                             | High           | High                    |
| Schema awareness                      | Not inherent                    | Yes            | Yes                     |
| Catalyst optimization                 | Limited for arbitrary functions | Yes            | Yes                     |
| Compile-time type safety              | Language-dependent              | Limited        | Stronger in Scala/Java  |
| Python support                        | Yes, traditional Spark          | Yes            | No equivalent typed API |
| SQL integration                       | Indirect                        | Native         | Native                  |
| Spark Connect                         | No                              | Yes            | Depends on language/API |
| Recommended for our banking pipelines | Specialized cases               | Primary choice | JVM-specific cases      |

For modern Databricks data engineering, DataFrames and SQL should generally be the starting point.

## **5.8 Lazy evaluation**

Spark transformations generally describe computations without immediately executing the full data-processing workload.

```python
df = spark.read.parquet("/data/transactions")

filtered = df.filter(
    F.col("currency") == "SGD"
)

selected = filtered.select(
    "account_id",
    "amount"
)
```

At this point, Spark has constructed computation descriptions.

When an action is invoked:

```python
selected.count()
```

Spark executes the required computation.

Some operations may perform metadata access, schema inference or other work before an explicit action. Lazy evaluation does not mean absolutely nothing happens until an action.

**Read**

Describe source relation — build computation plan

**Filter**

Add predicate — build computation plan

**Select**

Add projection — build computation plan

Action: count()

Optimize, schedule and execute required computation

### **Why lazy evaluation matters**

Spark can optimize the complete structured computation instead of immediately materializing every intermediate result.

Consider:

```python
df.select(
    "currency",
    "amount",
    "account_id"
).filter(
    F.col("currency") == "SGD"
).select(
    "amount"
)
```

The optimizer may remove unnecessary columns and push the currency filter closer to the data source.

This can reduce input scanning, memory consumption and CPU work.

## **5.9 Transformations and actions**

| Transformations   | Actions or execution-triggering operations |
| ----------------- | ------------------------------------------ |
| `select()`        | `collect()`                                |
| `filter()`        | `count()`                                  |
| `withColumn()`    | `show()`                                   |
| `groupBy().agg()` | `take()`                                   |
| `join()`          | `first()`                                  |
| `repartition()`   | `write.save()`                             |
| `orderBy()`       | `write.saveAsTable()`                      |
| RDD `map()`       | RDD `reduce()`                             |

Not every transformation is equally expensive.

A projection may be inexpensive, while a large distributed join may require substantial network and memory resources.

## **5.10 Partitions**

A partition is a logical unit of distributed data processing.

Partitions determine important aspects of Spark execution parallelism.

For a stage with 100 partitions, Spark will generally need 100 partition-processing tasks, excluding retries and special execution behavior.

Suppose we have:

- 100 partitions.
- Four executors.
- Four available task slots per executor.

Total concurrent task capacity:

\\[ Slots=4\times4=16 \\]

The idealized number of task waves is:

\\[ Waves=\left\lceil\frac{100}{16}\right\rceil=7 \\]

### **Partition and task scheduling simulator**

Partitions

20

Executors

3

Task slots per executor

2

Tasks

# **20**

Concurrent slots

# **6**

Task waves

# **4**

Wave 1

Wave 2

Wave 3

Wave 4

Equal-duration task illustration. Real Spark tasks finish asynchronously and may have unequal resource requirements.

### **Too few partitions**

If 32 cores are available but the stage has only four partitions, much of the execution capacity may remain unused.

### **Too many partitions**

If a small dataset has 100,000 partitions, scheduling overhead and tiny tasks can dominate execution.

The appropriate partition count depends on data size, task complexity, skew, available resources and execution overhead.

## **5.11 Storage partitions versus execution partitions**

These are distinct concepts.

| Concept           | Example                                     |
| ----------------- | ------------------------------------------- |
| Table partition   | Delta table partitioned by business date    |
| File              | One Parquet file in object storage          |
| Input split       | Portion of source data assigned for reading |
| Spark partition   | Logical execution subdivision               |
| Shuffle partition | Output subdivision after redistribution     |

One table partition can contain many files.

One file may contribute to multiple Spark input partitions, depending on its format, compression and splitting characteristics.

Multiple small files may be grouped into a single input partition.

Do not assume:

```plaintext
One file = one Spark partition = one worker
```

## **5.12 Lineage and directed acyclic graphs**

A directed acyclic graph, or DAG, represents computation dependencies without cycles.

\#chatgpt-mermaid-\_r_ajp\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ajp\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ajp\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ajp\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ajp\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajp\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ajp\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ajp\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ajp\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ajp\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ajp\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ajp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ajp\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ajp\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ajp\_ p{margin:0;}#chatgpt-mermaid-\_r_ajp\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajp\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajp\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajp\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ajp\_ .label text,#chatgpt-mermaid-\_r_ajp\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajp\_ .node rect,#chatgpt-mermaid-\_r_ajp\_ .node circle,#chatgpt-mermaid-\_r_ajp\_ .node ellipse,#chatgpt-mermaid-\_r_ajp\_ .node polygon,#chatgpt-mermaid-\_r_ajp\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ajp\_ .rough-node .label text,#chatgpt-mermaid-\_r_ajp\_ .node .label text,#chatgpt-mermaid-\_r_ajp\_ .image-shape .label,#chatgpt-mermaid-\_r_ajp\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ajp\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ajp\_ .rough-node .label,#chatgpt-mermaid-\_r_ajp\_ .node .label,#chatgpt-mermaid-\_r_ajp\_ .image-shape .label,#chatgpt-mermaid-\_r_ajp\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ajp\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ajp\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ajp\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ajp\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ajp\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ajp\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ajp\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ajp\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ajp\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_ajp\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ajp\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajp\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajp\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ajp\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajp\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ajp\_ .icon-shape,#chatgpt-mermaid-\_r_ajp\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ajp\_ .icon-shape p,#chatgpt-mermaid-\_r_ajp\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_ajp\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ajp\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ajp\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ajp\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ajp\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ajp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ajp\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ajp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ajp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ajp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ajp\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ajp\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ajp\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ajp\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ajp\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ajp\_ .node rect,#chatgpt-mermaid-\_r_ajp\_ .node circle,#chatgpt-mermaid-\_r_ajp\_ .node ellipse,#chatgpt-mermaid-\_r_ajp\_ .node polygon,#chatgpt-mermaid-\_r_ajp\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ajp\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ajp\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ajp\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ajp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ajp\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Read transactionsParse source recordsValidate transactionsNormalize business dateCalculate signed amountGroup by date and currencyFinancial reconciliation

Lineage describes how a dataset was derived from its dependencies.

For example:

```python
rdd1 = sc.parallelize([1, 2, 3, 4])

rdd2 = rdd1.map(lambda x: x * 10)

rdd3 = rdd2.filter(lambda x: x > 20)
```

The lineage is:

```plaintext
rdd3
 └── filter
      └── rdd2
           └── map
                └── rdd1
```

If a required partition is lost, Spark may reconstruct it from its dependencies.

This is an important aspect of RDD resilience.

### **Spark lineage versus Unity Catalog lineage**

| Spark lineage                     | Unity Catalog lineage                     |
| --------------------------------- | ----------------------------------------- |
| Execution dependencies            | Governed data relationships               |
| Used for computation and recovery | Used for governance and impact analysis   |
| Partition or plan-oriented        | Table and column-oriented where supported |
| Associated with execution state   | Can persist as governance metadata        |

They are related concepts but serve different engineering purposes.

## **5.13 Narrow dependencies**

A narrow dependency exists when a parent partition contributes to at most one child partition.

Common examples include RDD `map()` and `filter()`.

Typical one-to-one narrow dependency. No cross-partition redistribution is required.

Narrow transformations can often be pipelined within the same stage.

For example:

```python
rdd.map(parse_record) \
   .filter(is_valid) \
   .map(calculate_signed_amount)
```

These operations do not necessarily require separate stages.

## **5.14 Wide dependencies**

A wide dependency occurs when parent partitions can contribute to multiple child partitions.

Operations such as distributed grouping, repartitioning and many joins require redistribution.

Potential many-to-many partition dependencies. Actual data movement depends on keys and partitioning.

Wide dependencies commonly introduce shuffle boundaries.

## **5.15 Narrow versus wide transformation costs**

| Characteristic             | Narrow                          | Wide                                         |
| -------------------------- | ------------------------------- | -------------------------------------------- |
| Cross-partition dependency | Limited                         | Potentially extensive                        |
| Network redistribution     | Usually unnecessary             | Often required                               |
| Stage boundary             | Usually no new shuffle boundary | Commonly introduces one                      |
| Recovery                   | Often localized                 | May require upstream shuffle recomputation   |
| Examples                   | Map, filter, projection         | Repartition, grouped aggregation, many joins |

A DataFrame `groupBy()` does not guarantee that every execution requires a new shuffle. Existing partitioning and optimizer decisions can sometimes eliminate redistribution.

# **6. Actual standalone Python distributed-processing implementation**

## **6.1 Implementation package**

I recovered the original M02 package, inspected its reconciliation module and reused its original M01 fixtures.

I also implemented and executed a local multiprocessing simulation using both original transaction datasets.

**Download Lesson 13 — Distributed Processing Simulation**

Python implementation and actual JSON execution results. Requires the previously supplied M02 package.

The simulation uses real independent Python worker processes. It does not use Apache Spark or multiple physical machines.

Its purpose is to demonstrate partitioning, task execution, partial aggregation, result merging and recomputation using a transparent implementation.

## **6.2 Simulation architecture**

Original M01 transaction fixture

Python coordinator

Partition records and submit tasks

Process 1

Partial totals

Process 2

Partial totals

Process 3

Partial totals

Process 4

Partial totals

Merge exact counts and monetary units

Compare against reference result

## **6.3 Actual source verification**

Before running the simulation, the implementation reused the M02 manifest verification function.

| Dataset         | Records | Source bytes |
| --------------- | ------- | ------------ |
| Golden baseline | 100     | 24,342       |
| Normal workload | 20,000  | 4,895,810    |

All 11 original manifest-listed files passed SHA-256 verification.

The original Lesson 09 module was also used to independently validate the golden baseline result.

## **6.4 Partition implementation**

The following function divides records into approximately equal contiguous partitions.

```python
def partition(lines, p):

    if p < 1:
        raise ValueError("partitions")

    return [
        lines[
            i * len(lines) // p:
            (i + 1) * len(lines) // p
        ]
        for i in range(p)
    ]
```

For 100 records and three partitions:

\\[ Start_i=\left\lfloor\frac{iN}{P}\right\rfloor \\]

\\[ End_i=\left\lfloor\frac{(i+1)N}{P}\right\rfloor \\]

| Partition | Start index | End index, exclusive | Records |
| --------- | ----------- | -------------------- | ------- |
| 0         | 0           | 33                   | 33      |
| 1         | 33          | 66                   | 33      |
| 2         | 66          | 100                  | 34      |

This ensures complete coverage without overlapping records.

## **6.5 Partial aggregation implementation**

The worker function processes a partition independently.

```python
from collections import Counter
from datetime import datetime
from decimal import Decimal
from zoneinfo import ZoneInfo

import json
import os


def partial(lines):

    groups = Counter()
    counts = Counter()

    for line in lines:

        r = json.loads(line)

        amount = Decimal(r["amount"])

        if (
            not amount.is_finite()
            or amount < 0
            or amount.as_tuple().exponent < -4
        ):
            raise ValueError("amount")

        if r["direction"] not in (
            "CREDIT", "DEBIT"
        ):
            raise ValueError("direction")

        timestamp = datetime.fromisoformat(
            r["posted_at"]
        )

        if timestamp.tzinfo is None:
            raise ValueError("timezone")

        day = timestamp.astimezone(
            ZoneInfo("Asia/Singapore")
        ).date().isoformat()

        key = day + "|" + r["currency"]

        sign = (
            1 if r["direction"] == "CREDIT"
            else -1
        )

        counts[key] += 1

        groups[key] += (
            int(amount * 10000) * sign
        )

    return (
        dict(counts),
        dict(groups),
        os.getpid()
    )
```

The worker returns compact partial aggregation dictionaries instead of returning every original transaction.

The process identifier is included as execution information.

The function is intended for the verified baseline and normal snapshot fixtures. It is not a replacement for the complete M01 CDC validation and deduplication pipeline.

## **6.6 Final aggregation implementation**

```python
def combine(parts):

    counts = Counter()
    amounts = Counter()

    for partial_counts, partial_units, _ in parts:

        counts.update(partial_counts)

        amounts.update(partial_units)

    return {
        key: (counts[key], amounts[key])
        for key in sorted(counts)
    }
```

Mathematically, each partial aggregation returns a pair:

\\[ A_i(K)=(Count_i,Units_i) \\]

The combination operator is:

\\[ (c_1,u_1)\oplus(c_2,u_2) = (c_1+c_2,u_1+u_2) \\]

This operator is associative and commutative under exact integer arithmetic.

Therefore, the partition-level results can be combined in different orders without changing the final result.

## **6.7 Execute independent worker processes**

```python
from concurrent.futures import ProcessPoolExecutor

chunks = partition(lines, 8)

with ProcessPoolExecutor(
    max_workers=4
) as pool:

    partial_results = list(
        pool.map(partial, chunks)
    )

result = combine(partial_results)
```

The coordinator submits eight partition-processing tasks to a pool containing up to four worker processes.

This is conceptually similar to scheduling multiple Spark tasks onto a limited number of execution resources.

However, Python's `ProcessPoolExecutor` is not a Spark DAG scheduler, executor runtime or distributed cluster manager.

## **6.8 Recompute a lost partition**

The simulation explicitly recomputes one partition and replaces its previous result.

```python
partial_results[0] = partial(chunks[0])

recovered = combine(partial_results)

assert recovered == expected
```

The important detail is replacement rather than append.

If a retry's output is appended to an already accepted result, the same financial contribution may be counted twice.

P0 result

P1 result

P2 result

Recompute P0 from original input

P0 recovered

P1 retained

P2 retained

Combine each logical partition once

The experiment demonstrates logical recomputation. It does not simulate an actual executor crash, network partition or Spark task-attempt commit protocol.

# **7. Spark execution internals — Jobs, stages, tasks and shuffle**

## **7.1 Execution hierarchy**

Spark's conventional execution hierarchy is:

Spark application

**Job 1**

Stage 1

Task 1

Task 2

Task 3

Stage 2

Task 1

Task 2

Task 3

**Job 2**

Stage 1

Task 1

Task 2

Task 3

Stage 2

Task 1

Task 2

Task 3

| Unit         | Description                                                   |
| ------------ | ------------------------------------------------------------- |
| Application  | Complete Spark program                                        |
| Job          | Computation submitted for execution                           |
| Stage        | Group of tasks separated by applicable execution dependencies |
| Task         | Individual partition-level work unit                          |
| Task attempt | Particular execution attempt of a logical task                |

A single action may trigger one or more Spark jobs, especially with SQL execution, subqueries, adaptive execution or additional supporting computations.

## **7.2 DAG Scheduler**

The DAG Scheduler is responsible for high-level stage-oriented execution planning in conventional Spark.

Its responsibilities include:

- Identifying shuffle dependencies.
- Constructing stage dependencies.
- Determining which stages are ready.
- Tracking shuffle output availability.
- Submitting stage tasks.
- Coordinating stage recomputation when required.

Two important stage categories are:

| Stage type      | Responsibility                                        |
| --------------- | ----------------------------------------------------- |
| ShuffleMapStage | Produces shuffle output consumed by downstream stages |
| ResultStage     | Produces the result required by the submitted job     |

## **7.3 Task Scheduler**

The Task Scheduler handles lower-level task execution coordination.

Its responsibilities include:

- Receiving task sets.
- Assigning tasks to available executor resources.
- Considering data locality.
- Tracking task attempts.
- Handling applicable task failures and retries.
- Reporting completion to higher-level scheduling components.

## **7.4 Internal scheduling sequence**

ExecutorsTask SchedulerDAG SchedulerDriverUser applicationExecutorsTask SchedulerDAG SchedulerDriverUser application#chatgpt-mermaid-\_r_anr\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_anr\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_anr\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_anr\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_anr\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_anr\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_anr\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_anr\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_anr\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_anr\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_anr\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_anr\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_anr\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_anr\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_anr\_ p{margin:0;}#chatgpt-mermaid-\_r_anr\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_anr\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anr\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anr\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_anr\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_anr\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_anr\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_anr\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_anr\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_anr\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_anr\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_anr\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_anr\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_anr\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_anr\_ .labelText,#chatgpt-mermaid-\_r_anr\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_anr\_ .loopText,#chatgpt-mermaid-\_r_anr\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_anr\_ .sectionTitle,#chatgpt-mermaid-\_r_anr\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_anr\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_anr\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_anr\_ .noteText,#chatgpt-mermaid-\_r_anr\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_anr\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_anr\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_anr\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_anr\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_anr\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_anr\_ .actor-man circle,#chatgpt-mermaid-\_r_anr\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_anr\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_anr\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_anr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_anr\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_anr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_anr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_anr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anr\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Trigger actionSubmit computationIdentify stage dependenciesSubmit ready stage tasksLaunch partition tasksTask results and metricsStage completionSubmit dependent stageExecute downstream tasksReturn required resultsComplete action

This is a conceptual execution sequence based on conventional Spark architecture, not a captured trace from our local simulation.

## **7.5 Worked stage example**

Consider:

```python
result = (
    transactions
    .filter(F.col("status") == "POSTED")
    .withColumn(
        "signed_amount",
        F.when(
            F.col("direction") == "CREDIT",
            F.col("amount")
        ).otherwise(-F.col("amount"))
    )
    .groupBy("business_date", "currency")
    .agg(
        F.sum("signed_amount").alias("net")
    )
)

result.collect()
```

A representative execution structure is:

**Stage 0 — Scan and partial aggregation**

**Task 0**

ScanFilterProjectPartial sum

**Task 1**

ScanFilterProjectPartial sum

**Task 2**

ScanFilterProjectPartial sum

Shuffle exchange by business date and currency

**Stage 1 — Final aggregation**

Task 0: merge keys

Task 1: merge keys

Return reconciliation results

Illustrative stage and task counts. Actual execution depends on source partitions, runtime and optimizer decisions.

## **7.6 Shuffle fundamentals**

Shuffle is the redistribution of data between partitions.

It is required when records that must be processed together are located in different upstream partitions.

Consider grouping banking transactions by currency.

### **Banking shuffle visualization**

Before shuffleAfter shuffle

SGD partition

SGD

+100

SGD

-30

SGD

+40

Final sum

**110**

USD partition

USD

-50

USD

+200

USD

-20

Final sum

**130**

EUR partition

EUR

+20

EUR

+10

EUR

-5

Final sum

**25**

Records with the same aggregation key are brought together. This example assigns one currency per destination for illustration.

In actual Spark, hash partitioning may place several distinct keys into the same destination partition.

## **7.7 Shuffle internal flow**

A simplified sort-based shuffle process is:

```plaintext
Upstream task
    │
    ├── Calculate destination partition
    ├── Buffer and organize records
    ├── Serialize shuffle data
    ├── Spill when necessary
    └── Produce shuffle output
              │
              ▼
       Shuffle metadata
              │
              ▼
Downstream task
    │
    ├── Locate required shuffle blocks
    ├── Fetch local or remote blocks
    ├── Deserialize data
    ├── Merge or aggregate
    └── Produce downstream result
```

Shuffle can consume substantial resources because it involves:

- CPU for hashing and serialization.
- Memory for buffering and aggregation.
- Disk for shuffle output and spills.
- Network bandwidth for remote fetches.
- Coordination and metadata overhead.

## **7.8 Shuffle partitioning mathematics**

A conceptual hash partitioner is:

\\[ Partition(K)=pmod(hash(K),P) \\]

Where \\(P\\) is the number of destination partitions.

Suppose:

| Key | Illustrative hash | Destination with 4 partitions |
| --- | ----------------- | ----------------------------- |
| SGD | 101               | 1                             |
| USD | 204               | 0                             |
| EUR | 303               | 3                             |
| GBP | 402               | 2                             |
| JPY | 505               | 1                             |

SGD and JPY share destination partition 1, but remain separate aggregation keys.

The hash values above are illustrative, not actual Spark hash outputs.

## **7.9 Shuffle block complexity**

If there are \\(M\\) upstream map tasks and \\(R\\) downstream shuffle partitions, the logical number of map-output partition segments can be as high as:

\\[ B=M\times R \\]

For:

\\[ M=100,\quad R=200 \\]

\\[ B=20,000 \\]

This does not necessarily mean 20,000 physical files.

Modern shuffle implementations can consolidate output segments and use index metadata.

## **7.10 Network transfer calculation**

Assume an illustrative shuffle transfers 80 GiB of data over an effective aggregate bandwidth of 2 GiB/s.

The idealized transfer lower bound is:

\\[ T\_{network}\geq\frac{80}{2}=40\ seconds \\]

Actual shuffle duration may be longer because of:

- Disk throughput.
- Serialization.
- Fetch coordination.
- Network contention.
- Skew.
- Spill and merge operations.
- Executor availability.

## **7.11 Partial aggregation optimization**

Suppose 20,000 records are grouped into 75 distinct date-currency keys.

Without local aggregation, a simple redistribution could involve all 20,000 records.

With local partial aggregation, each input partition can emit one compact aggregate state per distinct key it contains.

Our actual Python simulation with 16 partitions produced 150 partial group states.

The reduction in logical item count is:

\\[ Reduction= 1-\frac{150}{20,000} \\]

\\[ Reduction=99.25\\% \\]

This is an actual observation from our local simulation, not measured Spark shuffle bytes.

The partial states and original records have different serialized sizes, so item-count reduction is not identical to byte reduction.

## **7.12 Data locality**

Traditional Spark scheduling can consider where input data is located.

Common locality levels include:

| Locality level  | Meaning                                         |
| --------------- | ----------------------------------------------- |
| `PROCESS_LOCAL` | Data available within the same executor process |
| `NODE_LOCAL`    | Data available on the same machine              |
| `NO_PREF`       | No particular location preference               |
| `RACK_LOCAL`    | Data located within the same rack               |
| `ANY`           | Execution at any available location             |

Locality-aware scheduling was especially important for distributed storage systems such as HDFS.

In cloud lakehouse architectures, persistent data typically resides in remote object storage. Locality considerations may instead involve cached data, shuffle blocks and execution-local resources.

## **7.13 Serialization**

Serialization converts data structures into a representation suitable for transfer or storage.

Deserialization reconstructs the data.

Transaction object

Serialize

01010011 01000111 01000100

Illustrative byte representation

Network or storage transfer

Deserialize

Reconstructed data

Important serialization mechanisms include:

| Mechanism                         | Typical context                                                |
| --------------------------------- | -------------------------------------------------------------- |
| Java serialization                | Conventional JVM object serialization                          |
| Kryo                              | Configurable JVM serialization for applicable Spark operations |
| Python pickle/cloudpickle         | Python objects and functions                                   |
| Apache Arrow                      | Columnar data exchange for supported Python operations         |
| Spark internal row representation | Structured Spark SQL processing                                |
| Parquet encoding                  | Persistent columnar file representation                        |

Configuring Kryo does not automatically replace all serialization mechanisms used by PySpark or Spark SQL.

## **7.14 Python UDF execution overhead**

Consider:

```python
from pyspark.sql.functions import udf

@udf("long")
def double_value(x):
    return x * 2
```

Compared with:

```python
F.col("amount") * 2
```

The built-in expression is visible to Spark's structured execution engine.

An ordinary Python UDF may require additional cross-language execution and serialization, and its internal business logic is less visible to the optimizer.

For banking transformations, prefer built-in Spark SQL functions when they correctly express the required semantics.

## **7.15 Fault tolerance and recomputation**

Spark can recover from certain task and executor failures by retrying tasks and reconstructing required partitions.

Persistent source dataset

Partition 0

Partition 1

Partition 2

Reschedule missing partition computation

Recover required output

Different failure domains have different recovery behavior.

| Failure                   | Potential recovery                                    |
| ------------------------- | ----------------------------------------------------- |
| Task exception            | Retry task, subject to configuration                  |
| Executor loss             | Reschedule affected work                              |
| Lost cached partition     | Recompute from lineage                                |
| Lost shuffle output       | Recompute required upstream shuffle work              |
| Driver failure            | Application-level recovery or restart may be required |
| Missing persistent source | Requires source recovery or correction                |
| Deterministic code defect | Retries generally do not fix the defect               |

Spark fault tolerance is not a substitute for persistent source retention, checkpoints, durable transactions or application-level idempotency.

## **7.16 Task retries and side effects**

Consider this dangerous pattern:

```python
def process_partition(records):

    for record in records:
        external_payment_api(record)
```

If Spark retries the task, the external payment operation may execute again.

Spark task retry behavior does not automatically make external side effects exactly once.

For banking systems, external effects require appropriate idempotency keys, transactional mechanisms and explicit failure handling.

## **7.17 Caching and persistence**

By default, Spark may recompute a dataset when multiple actions require it.

```python
validated = df.filter(
    F.col("status") == "POSTED"
)

validated.count()

validated.groupBy(
    "currency"
).count().show()
```

Without persistence, Spark may execute parts of the upstream computation again.

With caching:

```python
validated = validated.cache()

validated.count()

validated.groupBy(
    "currency"
).count().show()
```

**Without cache**

Read and transform

Action 1

Read and transform again

Action 2

**With cache**

Read and transform

Cached partitions

Action 1

Action 2

Caching is generally lazy. An action is needed to materialize the required cached partitions.

Caching may be restricted or managed differently on serverless environments.

## **7.18 Storage levels**

Traditional Spark supports persistence levels with different memory, disk, serialization and replication characteristics.

| Storage level     | General behavior                                |
| ----------------- | ----------------------------------------------- |
| `MEMORY_ONLY`     | Retain partitions in memory where possible      |
| `MEMORY_AND_DISK` | Use memory with disk fallback                   |
| `DISK_ONLY`       | Persist partitions to disk                      |
| Replicated levels | Maintain additional partition copies            |
| `OFF_HEAP`        | Use configured off-heap storage where supported |

Defaults and exact representations differ between RDDs, DataFrames, language APIs and Spark versions.

Inspect the actual storage level rather than assuming one universal default.

## **7.19 Cache break-even calculation**

Let:

- \\(C\\): cost of computing a dataset.
- \\(W\\): additional cache materialization cost.
- \\(R\\): cost of reading the cached dataset.
- \\(K\\): number of uses.

Without caching:

\\[ T\_{without}=KC \\]

With caching:

\\[ T\_{cache}=C+W+(K-1)R \\]

Caching is beneficial when:

\\[ (K-1)(C-R)>W \\]

### **Cache cost and reuse calculator**

Dataset uses

5

Compute time

20 s

Cache write overhead

5 s

Cache read time

3 s

Without caching

100s

With caching

37s

# **63s saved**

Illustrative model assuming cached data remains available and all uses require equivalent computation.

## **7.20 Cache versus checkpoint versus Delta table**

| Characteristic                   | Cache                             | Checkpoint                      | Delta table                        |
| -------------------------------- | --------------------------------- | ------------------------------- | ---------------------------------- |
| Primary purpose                  | Performance                       | Recovery or lineage truncation  | Durable transactional data         |
| Long-term business storage       | No                                | Not normally                    | Yes                                |
| Can be recomputed                | Usually                           | Depends on checkpoint design    | Through source/recovery mechanisms |
| Survives application termination | Not guaranteed                    | Durable checkpoint may          | Yes                                |
| Unity Catalog governance         | Not a standalone governed table   | Depends on location             | Yes, when registered               |
| Typical use                      | Repeated intermediate computation | Long lineage or streaming state | Persistent data products           |

Caching does not provide durable financial publication.

# **8. SQL Server parallel execution versus Apache Spark**

Given our database internals and SQL Server performance engineering background, it is useful to connect Spark's distributed execution model with relational database parallelism.

## **8.1 Architecture comparison**

**SQL Server parallel query**

Query coordinator

Worker 1

Worker 2

Worker 3

Worker 4

Exchange operators

Database engine and shared buffer pool

**Apache Spark query**

Driver

Executor 1

Independent memory

Executor 2

Independent memory

Distributed shuffle exchange

Persistent data storage

## **8.2 Execution concept mapping**

| SQL Server            | Spark                                 | Relationship                        |
| --------------------- | ------------------------------------- | ----------------------------------- |
| Query optimizer       | Catalyst optimizer                    | Structured query optimization       |
| Execution plan        | Physical Spark plan                   | Operator execution strategy         |
| Parallel worker       | Task execution thread/resource        | Parallel work                       |
| Degree of parallelism | Available task concurrency            | Resource-dependent parallelism      |
| Repartition Streams   | Shuffle Exchange                      | Key-based redistribution            |
| Gather Streams        | Result collection or gather operation | Combining parallel output           |
| Hash Match Aggregate  | HashAggregate                         | Grouped aggregation                 |
| Memory grant          | Execution memory allocation           | Memory for processing operators     |
| Tempdb spill          | Local shuffle or execution spill      | Disk fallback under memory pressure |
| Actual execution plan | Executed plan and query profile       | Runtime evidence                    |
| Worker skew           | Partition/task skew                   | Uneven parallel work                |

These are engineering analogies, not exact implementation equivalences.

## **8.3 Equivalent financial queries**

SQL Server:

```sql
SELECT
    business_date,
    currency,
    COUNT_BIG(*) AS transaction_count,

    SUM(
        CASE
            WHEN direction = 'CREDIT'
                THEN amount
            ELSE -amount
        END
    ) AS net_amount

FROM dbo.transactions

WHERE status = 'POSTED'

GROUP BY
    business_date,
    currency;
```

Spark SQL:

```sql
SELECT
    business_date,
    currency,
    COUNT(*) AS transaction_count,

    SUM(
        CASE
            WHEN direction = 'CREDIT'
                THEN amount
            ELSE -amount
        END
    ) AS net_amount

FROM workspace.banking_silver.transactions

WHERE status = 'POSTED'

GROUP BY
    business_date,
    currency;
```

The logical relational operation is nearly identical.

The underlying execution architecture can be substantially different.

## **8.4 SQL Server execution plan analogy**

```plaintext
SELECT
 └── Gather Streams
      └── Hash Match Aggregate
           └── Repartition Streams
                └── Partial Aggregate
                     └── Parallel Scan
```

Spark representative physical plan:

```plaintext
AdaptiveSparkPlan
 └── HashAggregate
      └── Exchange
           └── HashAggregate
                └── Project
                     └── Filter
                          └── Scan
```

Both engines can use partial aggregation and redistribution.

Spark's exchange may involve data transfer between independent executor processes and physical machines.

## **8.5 Important architectural differences**

| Dimension               | SQL Server                                 | Spark                                                   |
| ----------------------- | ------------------------------------------ | ------------------------------------------------------- |
| Typical execution scope | Database engine instance                   | Distributed application                                 |
| Parallel resource       | Worker threads                             | Partition-processing tasks                              |
| Shared memory           | Engine-managed shared memory               | Independent executor memory                             |
| Persistent storage      | Database files                             | External storage and table formats                      |
| Failure recovery        | Database engine and transaction mechanisms | Task/stage recovery plus storage/application mechanisms |
| Data exchange           | Often within database instance             | Potentially across machines                             |
| OLTP processing         | Core capability                            | Not Spark's primary purpose                             |

## **8.6 MAXDOP versus Spark partitions**

SQL Server:

```sql
OPTION (MAXDOP 4);
```

Spark:

```python
df.repartition(4)
```

These operations are not equivalent.

`MAXDOP` constrains parallel query execution according to SQL Server's execution model.

`repartition(4)` requests a DataFrame with four partitions and can introduce a shuffle.

The Spark application may still have more or fewer available execution resources than four.

# **9. Enterprise banking distributed processing architecture**

## **9.1 Target pipeline architecture**

Core banking

Card payments

Reference data

**Bronze**

Original source events and ingestion evidence

**Spark distributed execution**

Driver and execution coordination

Validation

Reference joins

Normalization

Shuffle and distributed aggregation

**Silver**

Validated and reconciled transactions

**Gold**

Financial reporting and risk data products

Unity Catalog governance · Lakeflow orchestration · operational evidence

## **9.2 Preserve the Lesson 11 governed hierarchy**

```plaintext
workspace
├── banking_bronze
│   ├── m01_fixtures
│   └── transactions_raw
├── banking_silver
│   └── transactions
├── banking_gold
│   └── daily_reconciliation
├── banking_control
│   └── reconciliation_runs
└── banking_lab12
    └── reconciliation_snapshot
```

For Lesson 13, use the original source volume and temporary DataFrames.

We do not need to overwrite the M02 persisted reconciliation snapshot or introduce another production table.

## **9.3 Distributed financial correctness**

Consider three partitions containing SGD amounts.

| Partition | Credits  | Debits   | Net      |
| --------- | -------- | -------- | -------- |
| P0        | 150.1234 | 50.1234  | 100.0000 |
| P1        | 100.0000 | 135.0000 | -35.0000 |
| P2        | 80.0000  | 30.0000  | 50.0000  |

The final reconciliation is:

\\[ 100.0000-35.0000+50.0000=115.0000 \\]

Changing the order of these exact partial sums does not change the result.

For binary floating-point arithmetic, different addition orders can produce different rounding results.

Therefore, our banking pipelines will use explicitly controlled decimal precision and scale, or exact scaled integers where appropriate.

## **9.4 Data skew**

Data skew occurs when work is distributed unevenly across partitions.

Our original 20,000-record normal fixture contains the following actual currency distribution.

02K4K6K8KEURGBPJPYSGDUSD

SGD accounts for:

\\[ \frac{7221}{20000}\times100=36.105\\% \\]

The dataset is not uniformly distributed by currency.

If all records of a currency must be processed together, the SGD key can create more work than the other individual currency keys.

Actual shuffle partition skew also depends on hash collisions, additional grouping keys, partial aggregation and adaptive execution.

## **9.5 Straggler effect**

Suppose four parallel tasks require:

```plaintext
Task 0: 2 seconds
Task 1: 3 seconds
Task 2: 2 seconds
Task 3: 15 seconds
```

Task 0

2s

Task 1

3s

Task 2

2s

Task 3

15s

Stage completion time, assuming simultaneous start

# **15s**

The stage cannot complete until its required tasks complete.

The slowest task can dominate stage latency.

This is why partition balance is often more important than average task duration.

## **9.6 Banking-specific distributed failure considerations**

| Scenario                | Required engineering response                           |
| ----------------------- | ------------------------------------------------------- |
| Task retry              | Avoid duplicate business effects                        |
| Executor failure        | Recompute affected work                                 |
| Source file corruption  | Fail integrity verification                             |
| Duplicate source event  | Apply M01 identity and version rules                    |
| Currency skew           | Inspect key distribution and shuffle behavior           |
| Decimal overflow        | Fail or explicitly handle according to financial policy |
| Missing reference data  | Quarantine or block according to policy                 |
| Reconciliation mismatch | Prevent publication                                     |
| Driver failure          | Restart from durable state where supported              |

# **10. Practical laboratories and actual execution results**

## **Laboratory 1 — Recover the original fixtures**

The new simulation requires the original M02 package.

Extract both archives into the same parent directory:

```plaintext
banking-labs/
├── m02/
│   ├── banking-m01/
│   ├── lesson09/
│   ├── integrate.py
│   └── ...
└── lesson13/
    ├── simulate.py
    └── results.json
```

Run:

```bash
python lesson13/simulate.py m02
```

No third-party Python packages are required for this simulation.

## **Laboratory 2 — Actual distributed partition experiments**

I executed the simulation using Python 3.13.5 and a process pool configured with four workers.

The following experiments used the original 100-row baseline and 20,000-row normal dataset.

Original records processed

# **20,100**

Across two distinct fixtures

Partition configurations

# **12/12**

Matched reference results

Partition recomputations

# **12/12**

Preserved financial results

Original source hashes

# **11/11**

Verified before execution

### **Actual golden baseline results**

| Partitions | Records | Partial group states | Result |
| ---------- | ------- | -------------------- | ------ |
| 1          | 100     | 4                    | PASS   |
| 2          | 100     | 4                    | PASS   |
| 4          | 100     | 8                    | PASS   |
| 8          | 100     | 16                   | PASS   |
| 16         | 100     | 32                   | PASS   |
| 32         | 100     | 44                   | PASS   |

All six configurations matched the original Lesson 09 financial reconciliation oracle.

### **Actual normal workload results**

| Partitions | Records per partition | Partial group states | Result |
| ---------- | --------------------- | -------------------- | ------ |
| 1          | 20,000                | 75                   | PASS   |
| 2          | 10,000                | 80                   | PASS   |
| 4          | 5,000                 | 90                   | PASS   |
| 8          | 2,500                 | 110                  | PASS   |
| 16         | 1,250                 | 150                  | PASS   |
| 32         | 625                   | 230                  | PASS   |

The final normal workload contained 75 distinct business-date and currency groups.

Increasing the number of partitions increased the number of intermediate aggregation states.

This demonstrates a genuine distributed-processing trade-off: finer partitioning may improve execution concurrency but can increase intermediate result coordination.

5010015020025012481632

## **Laboratory 3 — Actual normal workload financial reconciliation**

The original 20,000-row fixture produced the following currency totals.

| Currency      | Transactions | Net amount     |
| ------------- | ------------ | -------------- |
| EUR           | 3,183        | -15,941.9325   |
| GBP           | 3,083        | -16,388.5375   |
| JPY           | 3,225        | 8,315.2801     |
| SGD           | 7,221        | -16,593.9358   |
| USD           | 3,288        | 8,932.3016     |
| Total records | **20,000**   | Not applicable |

These are actual calculated values from the recovered original normal fixture.

They must not be summed into a single monetary total without an appropriate currency conversion policy.

The normal workload was compared against a sequential execution of the same aggregation implementation. Unlike the golden baseline, these results were not independently validated against an external financial ledger.

## **Laboratory 4 — Actual local execution timings**

The following timings were recorded during the normal workload experiment.

| Partitions | Elapsed time |
| ---------- | ------------ |
| 1          | 457.428 ms   |
| 2          | 210.314 ms   |
| 4          | 127.366 ms   |
| 8          | 95.595 ms    |
| 16         | 58.986 ms    |
| 32         | 60.415 ms    |

0 ms150 ms300 ms450 ms600 ms12481632

### **Interpretation and experimental limitations**

These are actual local measurements, but they are **not a controlled parallel speedup benchmark**.

The measured intervals include:

- Process-pool task submission.
- Serialization and transfer of input partitions.
- Partial aggregation.
- Result merging.
- Recomputing the first partition.
- A second correctness comparison.

The first configuration can also include process startup overhead, while subsequent configurations reuse the pool.

Moreover, recomputing partition zero performs less work when partitions are smaller.

Consequently, the apparent improvement cannot be attributed solely to parallelism.

The reliable conclusion is that all tested partition configurations preserved the financial results.

## **Laboratory 5 — Install standalone PySpark**

For local experiments outside Databricks, install a compatible PySpark version and the Java runtime required by that version.

```bash
python -m venv .venv
```

Activate the environment and install:

```bash
pip install pyspark
```

Create a local SparkSession:

```python
from pyspark.sql import SparkSession

spark = (
    SparkSession.builder
    .master("local[4]")
    .appName("BankingLesson13")
    .getOrCreate()
)

print(spark.version)
```

The `local[4]` configuration allows up to four local execution threads for ordinary task scheduling.

It does not create four distributed physical worker machines.

PySpark was not installed in the environment used for the actual simulation, so the following Spark laboratories have not been executed here.

## **Laboratory 6 — Read the original banking fixtures in Databricks**

Use the existing M01 volume established during M02.

Upload the original normal workload under a separate directory to avoid overwriting the golden baseline.

```plaintext
/Volumes/workspace/banking_bronze/m01_fixtures/
├── transactions.jsonl
└── normal/
    └── transactions.jsonl
```

### **Notebook cell 1 — Configuration**

```python
dbutils.widgets.text(
    "catalog", "workspace"
)

dbutils.widgets.text(
    "schema", "banking_bronze"
)

dbutils.widgets.text(
    "volume", "m01_fixtures"
)

dbutils.widgets.dropdown(
    "dataset",
    "baseline",
    ["baseline", "normal"]
)
```

```python
import re

catalog = dbutils.widgets.get("catalog")
schema = dbutils.widgets.get("schema")
volume = dbutils.widgets.get("volume")
dataset = dbutils.widgets.get("dataset")

for value in (catalog, schema, volume):

    if not re.fullmatch(
        r"[A-Za-z_][A-Za-z0-9_]*",
        value
    ):
        raise ValueError("Invalid identifier")

root = f"/Volumes/{catalog}/{schema}/{volume}"

source = (
    f"{root}/transactions.jsonl"
    if dataset == "baseline"
    else f"{root}/normal/transactions.jsonl"
)
```

This retains the original Lesson 09 governed namespace pattern while introducing a dataset selector for Phase 03.

### **Notebook cell 2 — Verify source integrity**

```python
from pathlib import Path
from hashlib import sha256

expected_hashes = {
    "baseline":
        "9be95ceaa1eba598a3c572ad1416f2c831"
        "16a08e115311f2afafcea4012b1f5c",

    "normal":
        "e9cbd53ee10d384df72b294e0f60160165"
        "9910c1c1ae1c9805194a017de034ec"
}

actual_hash = sha256(
    Path(source).read_bytes()
).hexdigest()

assert actual_hash == expected_hashes[dataset]
```

Reading the entire file into Python is acceptable for these small fixtures. It is not an appropriate general strategy for terabyte-scale source verification.

### **Notebook cell 3 — Define an explicit schema**

```python
from pyspark.sql.types import (
    StructType,
    StructField,
    StringType,
    LongType
)

source_schema = StructType([
    StructField("transaction_id", StringType()),
    StructField("account_id", StringType()),
    StructField("amount", StringType()),
    StructField("currency", StringType()),
    StructField("direction", StringType()),
    StructField("posted_at", StringType()),
    StructField("event_at", StringType()),
    StructField("operation", StringType()),
    StructField("source_version", LongType()),
    StructField("status", StringType())
])
```

### **Notebook cell 4 — Read the original source**

```python
df = (
    spark.read
    .schema(source_schema)
    .option("mode", "FAILFAST")
    .json(source)
)

df.printSchema()

df.show(5, truncate=False)
```

The schema is based on the inspected original M01 transaction format.

## **Laboratory 7 — Transform and reconcile the banking dataset**

### **Normalize timestamps and monetary values**

```python
from pyspark.sql import functions as F

spark.conf.set(
    "spark.sql.session.timeZone",
    "UTC"
)

transactions = (
    df.withColumn(
        "business_date",
        F.to_date(
            F.from_utc_timestamp(
                F.to_timestamp("posted_at"),
                "Asia/Singapore"
            )
        )
    )
    .withColumn(
        "amount_decimal",
        F.col("amount").cast("decimal(20,4)")
    )
)
```

### **Validate essential reconciliation fields**

```python
invalid = transactions.filter(
    F.col("transaction_id").isNull()
    | F.col("currency").isNull()
    | F.col("business_date").isNull()
    | F.col("amount_decimal").isNull()
    | (F.col("amount_decimal") < 0)
    | F.col("direction").isNull()
    | ~F.col("direction").isin("CREDIT", "DEBIT")
    | F.col("status").isNull()
    | (F.col("status") != "POSTED")
)

assert invalid.count() == 0
```

This introductory validation is intended for the original hash-verified snapshot fixtures.

For untrusted incoming datasets, additional checks are required, including strict source amount-scale validation, currency reference validation, unique transaction identity and CDC version handling.

### **Calculate signed amounts**

```python
transactions = transactions.withColumn(
    "signed_amount",

    F.when(
        F.col("direction") == "CREDIT",
        F.col("amount_decimal")
    ).otherwise(
        -F.col("amount_decimal")
    )
)
```

### **Execute distributed aggregation**

```python
reconciliation = (
    transactions
    .groupBy(
        "business_date",
        "currency"
    )
    .agg(
        F.count("*").alias("transaction_count"),

        F.sum("signed_amount").alias(
            "net_amount"
        )
    )
)

reconciliation.orderBy(
    "business_date",
    "currency"
).show(truncate=False)
```

Expected baseline result:

| Business date | Currency | Transaction count | Net amount |
| ------------- | -------- | ----------------- | ---------- |
| 2026-12-25    | SGD      | 25                | 115.0000   |
| 2026-12-25    | USD      | 25                | -140.0000  |
| 2026-12-26    | SGD      | 25                | 365.0000   |
| 2026-12-26    | USD      | 25                | -390.0000  |

## **Laboratory 8 — Inspect logical and physical execution plans**

Run:

```python
reconciliation.explain("extended")
```

This exposes available parsed, analyzed, optimized and physical plan information.

**Parsed logical plan**

Initial query representation

**Analyzed logical plan**

Resolved relations, columns and types

**Optimized logical plan**

Rewritten relational expressions

**Physical plan**

Selected execution operators

**Executed plan**

Runtime plan and adaptive decisions where available

For a more readable physical operator breakdown:

```python
reconciliation.explain("formatted")
```

An illustrative plan may resemble:

```plaintext
AdaptiveSparkPlan
+- HashAggregate
   +- Exchange hashpartitioning(...)
      +- HashAggregate
         +- Project
            +- Scan json
```

Actual operator names can differ depending on Spark version, Photon support, adaptive execution and runtime configuration.

### **Plan inspection guide**

| Operator          | What to investigate                |
| ----------------- | ---------------------------------- |
| Scan              | Source format and required columns |
| Project           | Decimal and timestamp expressions  |
| Filter            | Validation or business predicates  |
| HashAggregate     | Partial or final aggregation       |
| Exchange          | Partition redistribution           |
| Sort              | Requested ordering                 |
| AdaptiveSparkPlan | Runtime optimization decisions     |

Do not assume the illustrative plan is the plan your Databricks environment will produce.

## **Laboratory 9 — Verify partition independence in Spark**

```python
from decimal import Decimal

def result_map(frame):

    rows = frame.collect()

    return {
        (
            str(r["business_date"]),
            r["currency"]
        ): (
            r["transaction_count"],
            r["net_amount"]
        )
        for r in rows
    }


def aggregate(frame):

    return (
        frame.groupBy(
            "business_date",
            "currency"
        )
        .agg(
            F.count("*").alias(
                "transaction_count"
            ),

            F.sum("signed_amount").alias(
                "net_amount"
            )
        )
    )
```

Calculate a reference result:

```python
reference = result_map(
    aggregate(transactions)
)
```

For the golden baseline, compare it against the original independent controls:

```python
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

if dataset == "baseline":
    assert reference == expected
```

Execute several partition configurations:

```python
import time

for partitions in [1, 2, 4, 8, 16, 32]:

    start = time.perf_counter()

    repartitioned = transactions.repartition(
        partitions
    )

    actual = result_map(
        aggregate(repartitioned)
    )

    assert actual == reference

    print({
        "requested_partitions": partitions,
        "elapsed_seconds":
            time.perf_counter() - start,
        "status": "PASS"
    })
```

The partition counts are requested repartitioning configurations, not guaranteed final adaptive shuffle partition counts.

This laboratory also includes the cost of explicit repartitioning, so it should not be treated as a pure aggregation benchmark.

## **Laboratory 10 — Inspect actual partition distribution**

For traditional PySpark, where supported:

```python
print(df.rdd.getNumPartitions())
```

On Spark Connect and compatible serverless environments, use DataFrame expressions instead.

```python
distribution = (
    transactions
    .repartition(8)
    .withColumn(
        "partition_id",
        F.spark_partition_id()
    )
    .groupBy("partition_id")
    .count()
    .orderBy("partition_id")
)

distribution.show()
```

Investigate:

- Number of nonempty observed partitions.
- Record counts per partition.
- Maximum partition size.
- Minimum partition size.
- Distribution imbalance.

Empty partitions do not appear in this grouped output.

### **Partition skew ratio**

A simple diagnostic metric is:

\\[ SkewRatio= \frac{MaximumPartitionRows} {AveragePartitionRows} \\]

For partition counts of:

```plaintext
1000, 1000, 1000, 7000
```

The average is:

\\[ \frac{10000}{4}=2500 \\]

Therefore:

\\[ SkewRatio=\frac{7000}{2500}=2.8 \\]

A row-count skew ratio is only one indicator. Equal record counts can still have unequal processing costs.

## **Laboratory 11 — Compare repartition and coalesce**

```python
a = transactions.repartition(16)

b = a.coalesce(4)

c = a.repartition(4)
```

Inspect:

```python
b.explain("formatted")

c.explain("formatted")
```

| Operation         | General behavior                                                        |
| ----------------- | ----------------------------------------------------------------------- |
| `repartition(16)` | Redistributes data into requested partitions                            |
| `coalesce(4)`     | Reduces partitions without a full shuffle in the typical DataFrame case |
| `repartition(4)`  | Redistributes data into four partitions                                 |

`coalesce()` can reduce parallelism significantly if used too aggressively.

We will investigate partition sizing and redistribution strategies in greater depth in later lessons.

## **Laboratory 12 — Compare RDD aggregation with DataFrame aggregation**

**Traditional local PySpark only.** This example is not intended for Spark Connect or serverless environments without RDD support.

```python
rdd = spark.sparkContext.parallelize(
    [
        ("SGD", 1000000),
        ("USD", -500000),
        ("SGD", -300000),
        ("USD", 2000000)
    ],
    2
)

result = rdd.reduceByKey(
    lambda a, b: a + b
)

print(result.collect())
```

Expected, with order unspecified:

```plaintext
[('SGD', 700000), ('USD', 1500000)]
```

Using four-decimal scaled units:

```plaintext
SGD 70.0000
USD 150.0000
```

The `reduceByKey()` operation can perform map-side combining before redistribution.

Contrast with:

```python
rdd.groupByKey().mapValues(sum)
```

For this aggregation, grouping every value before summation is generally less efficient than combining values locally where possible.

## **Laboratory 13 — Cache and repeated actions**

On compatible traditional Spark compute:

```python
import time

prepared = transactions.filter(
    F.col("currency") == "SGD"
)
```

Without caching:

```python
for i in range(3):

    start = time.perf_counter()

    result = prepared.count()

    print(
        i,
        result,
        time.perf_counter() - start
    )
```

With caching:

```python
cached = prepared.cache()

cached.count()  # Materialization

for i in range(3):

    start = time.perf_counter()

    result = cached.count()

    print(
        i,
        result,
        time.perf_counter() - start
    )

cached.unpersist()
```

Record cache materialization separately from subsequent reads.

On Databricks serverless compute, check the supported caching capabilities before executing this experiment. Do not attempt to bypass runtime restrictions.

## **Laboratory 14 — Spark UI and query profile investigation**

After executing the banking aggregation, inspect the available execution diagnostics.

### **Databricks execution laboratory**

0/11

Upload original baseline and normal fixtures

Verify both original SHA-256 hashes

Read source using explicit schema

Validate exact golden baseline controls

Reconcile the normal workload

Inspect extended and formatted execution plans

Run all six partition configurations

Inspect partition distribution

Inspect available job and stage diagnostics

Compare cache behavior where supported

Record actual runtime and execution evidence

Cloud laboratories remain pending. This checklist is for recording your actual Databricks execution.

Capture the following metrics where available.

| Metric                     | Purpose                     |
| -------------------------- | --------------------------- |
| Number of jobs             | Execution coordination      |
| Number of stages           | Dependency structure        |
| Number of tasks            | Partition-level execution   |
| Task duration distribution | Skew and stragglers         |
| Input bytes                | Source scanning             |
| Shuffle read bytes         | Downstream redistribution   |
| Shuffle write bytes        | Upstream shuffle production |
| Memory spill               | Execution memory pressure   |
| Disk spill                 | Storage fallback            |
| Failed task attempts       | Reliability                 |
| Executor utilization       | Resource efficiency         |

These observations will become the foundation of our Spark performance engineering work.

# **11. Troubleshooting, anti-patterns and best practices**

## **11.1 Anti-pattern — Using Spark for every small computation**

Processing ten records with a distributed engine may be slower than ordinary Python because startup, planning and scheduling overhead dominate.

Our 100-row golden baseline is primarily a correctness fixture, not a scalability benchmark.

## **11.2 Anti-pattern — Collecting an entire large dataset**

Poor:

```python
all_transactions = transactions.collect()
```

Preferred:

```python
summary = (
    transactions
    .groupBy("currency")
    .agg(
        F.sum("signed_amount").alias("net")
    )
)

rows = summary.collect()
```

The second example collects a bounded aggregation result rather than all source records.

## **11.3 Anti-pattern — Excessive repartitioning**

Poor:

```python
df = df.repartition(100)

df = df.filter(F.col("status") == "POSTED")

df = df.repartition(200)

df = df.select("currency", "amount")

df = df.repartition(500)
```

Each explicit repartitioning operation may introduce unnecessary redistribution.

Prefer repartitioning only when justified by the workload and execution evidence.

## **11.4 Anti-pattern — Using one partition for large outputs**

```python
df.coalesce(1).write.parquet(output)
```

This can create a single-task bottleneck.

For small control reports, a single output partition may be acceptable.

For large Bronze or Silver datasets, it can severely restrict throughput.

## **11.5 Anti-pattern — Assuming DataFrame row order**

Distributed datasets do not guarantee a meaningful global row order unless explicitly requested.

```python
df.orderBy(
    "business_date",
    "currency"
)
```

Sorting can require additional distributed work.

For reconciliation equality, compare keyed results instead of relying on incidental output ordering.

## **11.6 Anti-pattern — Floating-point monetary aggregation**

Poor:

```python
df.withColumn(
    "amount",
    F.col("amount").cast("double")
)
```

Preferred for our fixed-scale fixture:

```python
df.withColumn(
    "amount",
    F.col("amount").cast("decimal(20,4)")
)
```

Precision, scale, rounding policy and overflow behavior must be defined explicitly.

## **11.7 Anti-pattern — Non-deterministic external effects**

Poor:

```python
rdd.foreach(send_payment)
```

A retried task can repeat the external operation.

Use properly designed transactional or idempotent interfaces for external business effects.

## **11.8 Anti-pattern — Caching every DataFrame**

Caching consumes resources that could otherwise support joins, aggregations and shuffle operations.

Cache only when reuse justifies the materialization and storage cost.

Release cached data when it is no longer needed:

```python
df.unpersist()
```

## **11.9 Anti-pattern — Confusing partition count with worker count**

A 200-partition DataFrame does not require 200 workers.

A four-worker cluster can process many more than four partitions over multiple scheduling waves.

## **11.10 Troubleshooting matrix**

| Symptom                    | Potential cause                              | Investigation                     |
| -------------------------- | -------------------------------------------- | --------------------------------- |
| Driver out of memory       | Large collection or local objects            | Driver/client memory              |
| Executor out of memory     | Large partitions or aggregation state        | Partition size and memory metrics |
| Slow final tasks           | Data or computational skew                   | Task duration distribution        |
| Excessive shuffle          | Unnecessary joins or repartitioning          | Physical plan exchanges           |
| Repeated computation       | Missing beneficial persistence               | Job and stage history             |
| Many tiny tasks            | Excessive partitions or small files          | Task overhead and input splits    |
| Few active executors       | Insufficient parallel work                   | Partition count                   |
| Shuffle fetch failure      | Lost or unavailable shuffle output           | Executor and shuffle diagnostics  |
| RDD API unsupported        | Spark Connect/serverless restrictions        | Execution environment             |
| Incorrect financial totals | Arithmetic, duplication or validation errors | M01 reference controls            |
| Inconsistent benchmark     | Cache, startup or workload differences       | Experimental methodology          |

## **11.11 Engineering decision guide**

| Requirement                        | Preferred starting approach                       |
| ---------------------------------- | ------------------------------------------------- |
| Structured banking transformations | DataFrames or Spark SQL                           |
| Exact financial reconciliation     | Decimal or scaled integer arithmetic              |
| Large grouped aggregation          | Partial aggregation with appropriate partitioning |
| Repeated expensive computation     | Evaluate persistence                              |
| Durable financial output           | Governed Delta table                              |
| Small result inspection            | Bounded `collect()`                               |
| Large result persistence           | Distributed write                                 |
| Failure recovery                   | Retry-safe computation and durable source         |
| Execution performance analysis     | Actual plans and runtime metrics                  |

# **12. Key takeaways, official references and progression**

## **12.1 Spark architecture consolidated**

Application

Complete distributed program

SparkSession

Structured programming interface

Logical plan

What computation is requested

Physical plan

How the computation will execute

Job

Submitted execution

Stage

Dependency-aware task grouping

Task

Partition-level computation

Executor

Execution process and resources

Partition

Logical subdivision of data

## **12.2 Fundamental engineering principles**

| Principle              | Engineering implication                          |
| ---------------------- | ------------------------------------------------ |
| Distributed computing  | Divide work and coordinate results               |
| Shared-nothing compute | Communication between processes has a cost       |
| Lazy evaluation        | Optimize computations before execution           |
| Partitions             | Determine available work granularity             |
| Narrow dependencies    | Enable pipelined computation                     |
| Wide dependencies      | Frequently require redistribution                |
| Shuffle                | Major distributed execution cost                 |
| Lineage                | Enables applicable recomputation                 |
| Fault tolerance        | Retries require safe business semantics          |
| Caching                | Trades resources for reduced recomputation       |
| DataFrames             | Expose structured computation to optimization    |
| Exact aggregation      | Preserve financial correctness across partitions |

## **12.3 Actual implementation report**

Lesson 13 — Local implementation evidence

# **Distributed reconciliation verified**

Source integrity

# **11/11**

Partition comparisons

# **12/12**

Recomputation comparisons

# **12/12**

Normal workload records

# **20,000**

Original M01 fixtures recovered from M02

Original Lesson 09 baseline oracle reused

Local multiprocessing implementation executed

Golden financial controls preserved

Normal workload partition independence verified

Logical partition recomputation verified

Live PySpark execution

Databricks serverless execution

Actual Spark execution plans

Actual Spark shuffle and executor metrics

## **12.4 Implementation decisions and limitations**

I reused the original M02 archive and its manifest verification and baseline reconciliation modules. I did not generate replacement banking datasets or change the original M01 financial controls.

The new simulation is standalone rather than a modification of the original M02 implementation.

Important distinctions:

| Component                                | Status                                               |
| ---------------------------------------- | ---------------------------------------------------- |
| Original fixture inspection              | Actually performed                                   |
| Manifest verification                    | Actually performed                                   |
| Python process-pool execution            | Actually performed                                   |
| Twelve partition comparisons             | Actually passed                                      |
| Twelve logical recomputation comparisons | Actually passed                                      |
| Physical worker failure injection        | Not performed                                        |
| Complete previous regression suite rerun | Not performed in Lesson 13                           |
| Apache Spark execution                   | Pending                                              |
| Databricks execution                     | Pending                                              |
| Spark physical plan diagrams             | Conceptual                                           |
| Normal workload timings                  | Actual local measurements, not controlled benchmarks |
| Production banking architecture          | Proposed                                             |

The complete master roadmap v2.0 was not independently recovered and verified for this lesson. Curriculum progression follows our established lesson sequence and the previous lesson context.

## **12.5 Implementation artifact**

Download Lesson 13 — Python Distributed Processing Simulation and Execution Results

The archive contains:

| File           | Purpose                                                      |
| -------------- | ------------------------------------------------------------ |
| `simulate.py`  | Multiprocessing, partitioning, aggregation and recomputation |
| `results.json` | Actual execution evidence                                    |

It intentionally depends on our existing M02 package rather than duplicating the original fixtures.

## **12.6 Apache Spark official references**

| Reference                                                                                                               | Subject                                   |
| ----------------------------------------------------------------------------------------------------------------------- | ----------------------------------------- |
| [Apache Spark documentation](https://spark.apache.org/docs/latest/?utm_source=chatgpt.com)                              | Core documentation                        |
| [Spark cluster mode overview](https://spark.apache.org/docs/latest/cluster-overview.html?utm_source=chatgpt.com)        | Driver, executor and cluster architecture |
| [RDD programming guide](https://spark.apache.org/docs/latest/rdd-programming-guide.html?utm_source=chatgpt.com)         | RDDs, dependencies and persistence        |
| [Spark SQL programming guide](https://spark.apache.org/docs/latest/sql-programming-guide.html?utm_source=chatgpt.com)   | DataFrames and Datasets                   |
| [Spark Connect overview](https://spark.apache.org/docs/latest/spark-connect-overview.html?utm_source=chatgpt.com)       | Client-server execution                   |
| [Spark tuning guide](https://spark.apache.org/docs/latest/tuning.html?utm_source=chatgpt.com)                           | Serialization, memory and performance     |
| [Spark job scheduling](https://spark.apache.org/docs/latest/job-scheduling.html?utm_source=chatgpt.com)                 | Resource and job scheduling               |
| [Spark monitoring](https://spark.apache.org/docs/latest/monitoring.html?utm_source=chatgpt.com)                         | Execution diagnostics                     |
| [Spark SQL performance tuning](https://spark.apache.org/docs/latest/sql-performance-tuning.html?utm_source=chatgpt.com) | Structured query optimization             |

## **12.7 Internal source-code investigation references**

These are useful starting points for studying Spark internals directly.

| Source component                                                                                                                                                          | Engineering responsibility    |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------- |
| [SparkContext.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/SparkContext.scala?utm_source=chatgpt.com)                          | Application execution context |
| [DAGScheduler.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/DAGScheduler.scala?utm_source=chatgpt.com)                | Stage scheduling              |
| [TaskSchedulerImpl.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/TaskSchedulerImpl.scala?utm_source=chatgpt.com)      | Task scheduling               |
| [RDD.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/rdd/RDD.scala?utm_source=chatgpt.com)                                        | RDD abstraction               |
| [Dependency.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/Dependency.scala?utm_source=chatgpt.com)                              | Dataset dependencies          |
| [Executor.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/executor/Executor.scala?utm_source=chatgpt.com)                         | Executor implementation       |
| [BlockManager.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/storage/BlockManager.scala?utm_source=chatgpt.com)                  | Distributed block storage     |
| [SortShuffleManager.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/shuffle/sort/SortShuffleManager.scala?utm_source=chatgpt.com) | Shuffle management            |

These are reference entry points rather than source files inspected during the current implementation. For detailed source investigation, use a release tag corresponding to the Spark version under study instead of assuming the development branch matches Databricks Runtime.

# **Curriculum progression**

Master roadmap lesson coverage

# **13 / 80**

# **16.25%**

Phase 01 — Data Engineering Foundations

M01 completed

Phase 02 — Databricks Platform Fundamentals

M02 local implementation complete; cloud acceptance pending

Phase 03 — Spark Architecture and Execution

Lesson 13 completed locally — phase in progress

Phase 04 — SQL and PySpark Transformations

Phase 05 — Delta Lake

Phase 06 — Medallion Architecture and Data Modeling

Phase 07 — Batch Data Ingestion

Phase 08 — Streaming Data Ingestion

Phase 09 — Pipeline Development and Orchestration

Phase 10 — Governance and Security

Phase 11 — Production Engineering and Deployment

Phase 12 — Certification Preparation

Progress measures curriculum coverage, not completion of every live cloud experiment.

# **Next lesson**

## **Lesson 14 — Spark Execution Internals: DAGs, Jobs, Stages, Tasks & Scheduling**

Lesson 13 established the distributed computing model.

Lesson 14 will investigate the execution scheduler in greater depth, moving from conceptual architecture into internal scheduling state, stage construction, task lifecycle, resource offers, task attempts and failure recovery.

Spark action

DAG Scheduler

Stage dependency graph

Task Scheduler and task sets

Executor 1

Executor 2

Executor 3

Next proposed focus: internal execution coordination.

## **Reusable Lesson 14 prompt**# **Lesson 13 — Apache Spark Fundamentals & Distributed Computing Architecture**

**Phase 03 — Spark Architecture and Execution**

Databricks Data Engineering Master Roadmap v2.0

# **1. Learning objectives and engineering context**

In Phase 01, we studied the fundamental problems that data engineering systems solve. In Phase 02, we established the Databricks platform foundations, including compute, notebooks, Unity Catalog, governed storage and reproducible financial reconciliation.

Beginning with Lesson 13, we move inside the distributed execution engine itself.

Our objective is not merely to learn PySpark syntax. It is to understand what happens internally when a Spark application processes data, why certain operations are expensive, how execution is distributed, how failures are recovered and how to design correct, scalable enterprise data pipelines.

## **1.1 Transition into Phase 03**

**Phase 01 — Data Engineering Foundations**

M01: Banking fixtures, CDC, incremental processing and financial controls

**Phase 02 — Databricks Platform Fundamentals**

M02: Local integration complete; live Databricks acceptance pending

**Phase 03 — Spark Architecture and Execution**

Distributed computation, scheduling, shuffle, memory and execution optimization

Lesson 13 — Apache Spark fundamentals

## **1.2 Learning objectives**

By the end of this lesson, you will understand:

- Distributed computing and shared-nothing architecture.
- Spark applications, drivers, executors and cluster managers.
- SparkContext, SparkSession and Spark Connect.
- RDDs, DataFrames and Datasets.
- Lazy evaluation, transformations and actions.
- Partitioning, lineage and directed acyclic graphs.
- Jobs, stages, tasks and scheduling.
- Narrow and wide dependencies.
- Shuffle, serialization and data locality.
- Fault tolerance, recomputation, caching and persistence.
- Differences between Spark and SQL Server parallel execution.
- Exact financial reconciliation across distributed partitions.
- Practical execution-plan investigation in PySpark and Databricks.

## **1.3 Existing banking engineering assets**

We will carry forward the following assets from our completed foundational lessons.

| Asset                                | Purpose in Phase 03                               |
| ------------------------------------ | ------------------------------------------------- |
| M01 golden baseline — 100 records    | Exact distributed correctness verification        |
| M01 normal workload — 20,000 records | Partitioning and execution experiments            |
| M01 incremental batches              | Future distributed CDC processing                 |
| Lesson 09 parameterized notebook     | Reusable workload interface                       |
| Lesson 11 Unity Catalog hierarchy    | Governed input and output locations               |
| M02 integration package              | Regression tests and independent financial oracle |

The original golden reconciliation remains our primary correctness invariant.

| Business date | Currency | Transactions | Net amount |
| ------------- | -------- | ------------ | ---------- |
| 2026-12-25    | SGD      | 25           | 115.0000   |
| 2026-12-25    | USD      | 25           | -140.0000  |
| 2026-12-26    | SGD      | 25           | 365.0000   |
| 2026-12-26    | USD      | 25           | -390.0000  |

Changing the number of partitions, execution workers or aggregation strategy must not change these financial results.

# **2. Distributed computing fundamentals**

## **2.1 Why distributed computing exists**

A single computer has finite resources:

- CPU processing capacity.
- Physical memory.
- Storage throughput.
- Network bandwidth.
- Concurrent execution capacity.

Vertical scaling, also called scaling up, increases the resources available to one machine.

Horizontal scaling, also called scaling out, distributes work across multiple machines.

**Vertical scaling**

Increase CPU, memory and storage capacity on one machine.

**Horizontal scaling**

Distribute computation across multiple machines.

Spark primarily addresses the horizontal scaling problem.

It provides a programming and execution model that divides a large computation into smaller units that can execute across multiple resources.

## **2.2 Shared-nothing architecture**

In a shared-nothing execution architecture, individual nodes generally have their own CPU, memory and local execution resources.

**Node A**

CPU

Memory

Local disk

**Node B**

CPU

Memory

Local disk

**Node C**

CPU

Memory

Local disk

Network communication

Shared persistent object storage

Shared-nothing compute can coexist with shared cloud object storage.

This is particularly important in Databricks.

The compute resources do not share a single physical memory address space, but they can access the same governed persistent datasets.

An executor cannot directly read another executor's ordinary in-memory objects as if they belonged to the same process.

Data exchange requires communication, serialization and appropriate execution protocols.

## **2.3 Concurrency versus parallelism versus distribution**

| Concept                | Meaning                                                                 |
| ---------------------- | ----------------------------------------------------------------------- |
| Concurrency            | Multiple units of work make progress during overlapping periods         |
| Parallelism            | Multiple units of work execute simultaneously                           |
| Distribution           | Work executes across independently communicating processes or machines  |
| Multithreading         | Multiple threads execute within a process                               |
| Multiprocessing        | Multiple independent processes execute work                             |
| Distributed processing | Multiple execution processes cooperate across a distributed environment |

A Spark application can exhibit all these properties.

A single executor may execute multiple tasks concurrently using different CPU cores, while multiple executors execute tasks across separate machines.

## **2.4 Data parallelism**

Consider 100 banking transactions.

Instead of processing all records sequentially, we can divide them into four partitions.

100 transaction records

**P0**

## **25**

Records

**P1**

## **25**

Records

**P2**

## **25**

Records

**P3**

## **25**

Records

Task 0

Task 1

Task 2

Task 3

Combine partial results

Each partition can be processed independently until the computation requires coordination or redistribution.

This is the foundation of Spark's distributed processing model.

## **2.5 Mathematical model of distributed execution**

Let:

\\[ D=\\{r_1,r_2,\ldots,r_N\\} \\]

Partition the dataset into \\(P\\) disjoint subsets:

\\[ D=D_1\cup D_2\cup\cdots\cup D_P \\]

For non-overlapping partitions:

\\[ D_i\cap D_j=\varnothing,\quad i\ne j \\]

The total record count is:

\\[ N=\sum\_{i=1}^{P}|D_i| \\]

For balanced partitions:

\\[ |D_i|\approx\frac{N}{P} \\]

Our 20,000-record banking workload can be logically divided as follows.

| Partitions | Average records per partition |
| ---------- | ----------------------------- |
| 1          | 20,000                        |
| 2          | 10,000                        |
| 4          | 5,000                         |
| 8          | 2,500                         |
| 16         | 1,250                         |
| 32         | 625                           |
| 100        | 200                           |

More partitions do not necessarily mean faster execution. Every partition introduces scheduling and processing overhead.

## **2.6 Speedup and parallel efficiency**

Speedup is defined as:

\\[ S(P)=\frac{T_1}{T_P} \\]

Parallel efficiency is:

\\[ E(P)=\frac{S(P)}{P} \\]

Suppose a workload requires 100 seconds on one processing resource and 30 seconds on four equivalent resources.

\\[ S(4)=\frac{100}{30}=3.33 \\]

\\[ E(4)=\frac{3.33}{4}=83.33\\% \\]

The difference between ideal and observed speedup may arise from scheduling, communication, serialization, skew or sequential work.

## **2.7 Amdahl's Law**

If fraction \\(f\\) of a workload is parallelizable, theoretical speedup is:

\\[ S(P)=\frac{1}{(1-f)+\frac{f}{P}} \\]

### **Distributed computing scalability simulator**

Parallelizable workload

## **90%**

Processing resources

## **8**

Theoretical speedup

# **4.71×**

Efficiency

# **58.8%**

100s workload

# **21.2s**

Theoretical speedup versus processing resources. Excludes additional communication and scheduling overhead.

With a 90% parallelizable workload, even infinitely many processors cannot exceed a theoretical speedup of 10×.

Distributed execution is therefore an optimization problem, not simply a resource allocation problem.

# **3. Problem statement — Distributed banking transaction processing**

## **3.1 The single-machine limitation**

Consider an enterprise bank processing transactions from:

- Core banking systems.
- Credit card platforms.
- ATM networks.
- Mobile banking applications.
- Payment gateways.
- International settlement systems.

Assume the following hypothetical production workload.

| Metric                      | Value       |
| --------------------------- | ----------- |
| Daily transactions          | 100 million |
| Average record size         | 500 bytes   |
| Daily uncompressed volume   | 50 GB       |
| Monthly uncompressed volume | 1.5 TB      |
| Annual uncompressed volume  | 18.25 TB    |
| Processing deadline         | 30 minutes  |

The required average processing throughput is:

\\[ Throughput=\frac{100,000,000}{30\times60} \\]

\\[ Throughput\approx55,556\ records/sec \\]

The corresponding raw input bandwidth is approximately:

\\[ 55,556\times500=27.78\ MB/sec \\]

However, raw input bandwidth alone does not determine the actual processing requirements.

The pipeline may also perform:

- JSON deserialization.
- Schema validation.
- Timestamp normalization.
- Account reference joins.
- Currency validation.
- Duplicate detection.
- Financial aggregation.
- Data redistribution.
- Delta table writes.

Each operation consumes additional resources.

## **3.2 Distributed reconciliation problem**

Our initial Spark engineering problem is:

> Given a dataset of banking transactions, calculate the exact transaction count and signed monetary total for each Singapore business date and currency, independently of how the dataset is partitioned.

The aggregation key is:

\\[ K=(BusinessDate,Currency) \\]

The signed monetary value is:

\\[ V(r)= \begin{cases} Amount(r),& Direction=CREDIT\\\ -Amount(r),& Direction=DEBIT \end{cases} \\]

The reconciliation result for each key is:

\\[ R(K)=\left( \sum\_{r\in K}1, \sum\_{r\in K}V(r) \right) \\]

This operation is suitable for distributed processing because counts and exact monetary sums can be partially aggregated and combined.

## **3.3 Distributed processing invariants**

| Invariant              | Requirement                                           |
| ---------------------- | ----------------------------------------------------- |
| Completeness           | Every accepted input record contributes exactly once  |
| Partition independence | Changing partition count does not change results      |
| Monetary correctness   | Four decimal places are preserved                     |
| Timezone correctness   | Business dates use Asia/Singapore                     |
| Currency isolation     | Different currencies are not added together           |
| Recovery correctness   | Recomputed partitions do not duplicate contributions  |
| Reproducibility        | Equivalent inputs produce equivalent business results |

We will use these invariants to evaluate both our standalone Python implementation and the future Spark execution.

# **4. Apache Spark internal architecture**

## **4.1 What is Apache Spark?**

Apache Spark is a distributed computation engine designed for large-scale data processing.

Spark provides several related processing capabilities.

**Spark SQL**

Structured data and SQL

**Structured Streaming**

Incremental stream processing

**MLlib**

Distributed machine learning

**GraphX**

Graph processing in Scala

**Spark execution engine**

Scheduling · memory · shuffle · distributed execution

Cluster resources and storage systems

Spark is an execution engine, not inherently a database management system or a persistent storage system.

It can process data stored in many systems, including Parquet, Delta Lake, cloud object storage and relational databases.

## **4.2 Spark application architecture**

A conventional Spark application consists of a driver and one or more executors.

User application — Python, Scala, Java or SQL

**Driver process**

SparkSession

SparkContext

DAG Scheduler

Task Scheduler

Cluster manager

**Worker node 1**

**Executor**

Task 1

Task 2

Execution memory

Block Manager

Local disk and shuffle files

**Worker node 2**

**Executor**

Task 1

Task 2

Execution memory

Block Manager

Local disk and shuffle files

Persistent data storage

Conceptual classic Spark architecture. Managed serverless implementations may expose different process and resource boundaries.

## **4.3 Spark driver**

The driver is responsible for coordinating the Spark application.

Its major responsibilities include:

| Responsibility           | Description                                         |
| ------------------------ | --------------------------------------------------- |
| Application coordination | Maintains application-level execution state         |
| Plan construction        | Builds and coordinates computation plans            |
| DAG scheduling           | Organizes execution into stages                     |
| Task scheduling          | Submits tasks to available execution resources      |
| Metadata tracking        | Tracks partitions, dependencies and execution state |
| Result coordination      | Receives or coordinates task results                |
| Failure handling         | Coordinates applicable retries and recomputation    |
| Broadcast coordination   | Distributes supported shared read-only values       |

The driver is not normally responsible for processing every transaction individually.

For example:

```python
df = spark.read.parquet("/data/transactions")

result = df.groupBy("currency").sum("amount")
```

The application constructs a distributed computation. The executors perform the partition-level work when execution is triggered.

### **Driver memory failure**

Consider:

```python
rows = df.collect()
```

If `df` contains 100 million records, collecting all records into the client or driver-side environment can exhaust memory.

The fact that Spark has many executors does not mean the receiving process has unlimited memory.

## **4.4 Spark executors**

An executor is an application-associated execution process in conventional Spark architecture.

Executors are responsible for:

- Executing assigned tasks.
- Processing data partitions.
- Performing serialization and deserialization.
- Reading source data.
- Producing shuffle data.
- Fetching shuffle data.
- Caching partitions.
- Reporting execution metrics.
- Returning task results.

An executor can execute multiple tasks concurrently, subject to allocated resources and task requirements.

For example:

| Executor   | Allocated cores | Illustrative concurrent tasks |
| ---------- | --------------- | ----------------------------- |
| Executor A | 4               | 4                             |
| Executor B | 4               | 4                             |
| Executor C | 4               | 4                             |
| Total      | 12              | 12                            |

This assumes each task requires one CPU core and no additional scheduling constraints.

## **4.5 Worker versus executor versus task**

These terms are frequently confused.

| Component     | Meaning                                                |
| ------------- | ------------------------------------------------------ |
| Worker node   | Machine or infrastructure resource hosting computation |
| Executor      | Application execution process                          |
| Executor core | CPU resource allocated to executor execution           |
| Task          | Individual scheduled computation unit                  |
| Partition     | Logical subdivision of a dataset                       |
| Driver        | Application coordination process                       |

A worker can host one or more executors depending on deployment configuration.

An executor can process many partitions over its lifetime.

A task generally processes one partition for a particular stage.

A partition is not permanently assigned to a particular worker.

## **4.6 Cluster managers**

Spark supports several cluster management environments.

| Cluster manager                   | Responsibility                                                  |
| --------------------------------- | --------------------------------------------------------------- |
| Spark Standalone                  | Spark's own cluster resource manager                            |
| Hadoop YARN                       | Resource management within Hadoop environments                  |
| Kubernetes                        | Container-oriented resource orchestration                       |
| Local mode                        | Executes locally without a separate distributed cluster manager |
| Databricks-managed infrastructure | Managed provisioning and execution resources                    |

Databricks manages much of the underlying infrastructure lifecycle for supported compute.

You should not assume Databricks exposes the same administrative controls as a self-managed Spark Standalone or Kubernetes deployment.

## **4.7 Application isolation**

In conventional Spark deployments, different applications generally have their own executor processes.

**Application A**

Driver A

Executors A1, A2

**Application B**

Driver B

Executors B1, B2

Shared infrastructure resource management

Shared governed persistent data

The applications may access the same persistent Delta tables, but ordinary executor memory is not automatically shared between them.

# **5. Deep technical engineering — Spark programming and execution model**

## **5.1 SparkContext**

`SparkContext` is the foundational entry point to conventional Spark execution capabilities.

Historically, Spark applications interact with the cluster through a SparkContext.

```python
from pyspark import SparkContext

sc = SparkContext.getOrCreate()
```

In traditional PySpark:

```python
sc = spark.sparkContext
```

SparkContext provides access to capabilities such as:

- RDD creation.
- Broadcast variables.
- Accumulators.
- Application configuration.
- Job coordination.
- Cluster interaction.

On Spark Connect and Databricks serverless environments, direct SparkContext access may not be supported.

For our Databricks laboratories, prefer supported SparkSession, DataFrame and SQL interfaces.

## **5.2 SparkSession**

SparkSession is the unified entry point for structured Spark processing.

```python
from pyspark.sql import SparkSession

spark = (
    SparkSession.builder
    .appName("BankingLesson13")
    .master("local[4]")
    .getOrCreate()
)
```

This is suitable for a standalone local PySpark application.

Inside Databricks, use the provided session:

```python
spark
```

Do not create a new local Spark master inside a Databricks notebook.

SparkSession provides:

```python
spark.read
spark.sql(...)
spark.createDataFrame(...)
spark.table(...)
spark.catalog
spark.conf
```

A SparkSession is not equivalent to an executor or worker node.

Multiple sessions may share an underlying SparkContext in traditional Spark architecture while maintaining separate session-level SQL configuration and temporary views.

## **5.3 Traditional PySpark versus Spark Connect**

**Traditional PySpark**

Python application

Py4J bridge

Driver JVM

Executors

**Spark Connect**

Python client

Protocol / gRPC

Remote Spark service

Execution resources

Spark Connect sends representations of computation plans to a remote Spark service.

This separates the client application from the server-side execution environment.

Consequences include:

| Capability               | Traditional PySpark                  | Spark Connect                          |
| ------------------------ | ------------------------------------ | -------------------------------------- |
| DataFrame API            | Supported                            | Supported subset, expanding by version |
| SQL API                  | Supported                            | Supported                              |
| Direct SparkContext      | Generally available                  | Not supported                          |
| RDD API                  | Available                            | Not supported                          |
| Direct JVM access        | Possible through internal interfaces | Not available in the same manner       |
| Client-server separation | Closely coupled                      | Explicit                               |

This architectural distinction explains why some older PySpark examples cannot run unchanged on Databricks serverless compute.

## **5.4 Resilient Distributed Datasets — RDDs**

RDD stands for **Resilient Distributed Dataset**.

An RDD is an immutable, partitioned collection of elements that can be processed in parallel and reconstructed through lineage where applicable.

The five important conceptual RDD properties are:

| Property            | Meaning                            |
| ------------------- | ---------------------------------- |
| Partitions          | Logical subdivisions of data       |
| Compute function    | How each partition is calculated   |
| Dependencies        | Relationships with parent RDDs     |
| Partitioner         | Optional key-to-partition mapping  |
| Preferred locations | Optional data locality information |

### **Basic RDD example**

Traditional PySpark or local Spark:

```python
rdd = sc.parallelize(
    [10, 20, 30, 40, 50, 60],
    3
)

result = rdd.map(lambda x: x * 2)

print(result.collect())
```

Expected:

```plaintext
[20, 40, 60, 80, 100, 120]
```

Partition 010, 20

Partition 130, 40

Partition 250, 60

map(x → x × 2)

Partition 020, 40

Partition 160, 80

Partition 2100, 120

The transformation creates a new RDD rather than mutating the original RDD.

## **5.5 DataFrames**

A DataFrame is a distributed collection of structured rows with named columns and a schema.

```python
df = spark.createDataFrame(
    [
        ("SGD", 100),
        ("USD", 200),
        ("SGD", 300)
    ],
    ["currency", "amount"]
)
```

```python
df.groupBy("currency").sum("amount").show()
```

Expected, with row ordering unspecified:

| Currency | sum(amount) |
| -------- | ----------- |
| SGD      | 400         |
| USD      | 200         |

Unlike arbitrary RDD functions, DataFrame expressions expose structured computation to the Spark SQL optimizer.

```python
df.filter(F.col("amount") > 100)
```

Spark can understand that this operation is a predicate involving a specific column and constant.

That enables optimizations such as predicate pushdown, column pruning and expression simplification where supported.

## **5.6 Datasets**

The Dataset API provides strongly typed distributed collections in Scala and Java.

Scala example:

```scala
case class Transaction(
    currency: String,
    amount: BigDecimal
)

val transactions = Seq(
    Transaction("SGD", BigDecimal("100.00")),
    Transaction("USD", BigDecimal("200.00"))
).toDS()
```

Datasets use encoders to translate between JVM objects and Spark's internal structured representation.

PySpark does not expose the same strongly typed Dataset API.

In Scala, a DataFrame is effectively a `Dataset[Row]`.

## **5.7 RDD versus DataFrame versus Dataset**

| Characteristic                        | RDD                             | DataFrame      | Dataset                 |
| ------------------------------------- | ------------------------------- | -------------- | ----------------------- |
| Abstraction level                     | Low                             | High           | High                    |
| Schema awareness                      | Not inherent                    | Yes            | Yes                     |
| Catalyst optimization                 | Limited for arbitrary functions | Yes            | Yes                     |
| Compile-time type safety              | Language-dependent              | Limited        | Stronger in Scala/Java  |
| Python support                        | Yes, traditional Spark          | Yes            | No equivalent typed API |
| SQL integration                       | Indirect                        | Native         | Native                  |
| Spark Connect                         | No                              | Yes            | Depends on language/API |
| Recommended for our banking pipelines | Specialized cases               | Primary choice | JVM-specific cases      |

For modern Databricks data engineering, DataFrames and SQL should generally be the starting point.

## **5.8 Lazy evaluation**

Spark transformations generally describe computations without immediately executing the full data-processing workload.

```python
df = spark.read.parquet("/data/transactions")

filtered = df.filter(
    F.col("currency") == "SGD"
)

selected = filtered.select(
    "account_id",
    "amount"
)
```

At this point, Spark has constructed computation descriptions.

When an action is invoked:

```python
selected.count()
```

Spark executes the required computation.

Some operations may perform metadata access, schema inference or other work before an explicit action. Lazy evaluation does not mean absolutely nothing happens until an action.

**Read**

Describe source relation — build computation plan

**Filter**

Add predicate — build computation plan

**Select**

Add projection — build computation plan

Action: count()

Optimize, schedule and execute required computation

### **Why lazy evaluation matters**

Spark can optimize the complete structured computation instead of immediately materializing every intermediate result.

Consider:

```python
df.select(
    "currency",
    "amount",
    "account_id"
).filter(
    F.col("currency") == "SGD"
).select(
    "amount"
)
```

The optimizer may remove unnecessary columns and push the currency filter closer to the data source.

This can reduce input scanning, memory consumption and CPU work.

## **5.9 Transformations and actions**

| Transformations   | Actions or execution-triggering operations |
| ----------------- | ------------------------------------------ |
| `select()`        | `collect()`                                |
| `filter()`        | `count()`                                  |
| `withColumn()`    | `show()`                                   |
| `groupBy().agg()` | `take()`                                   |
| `join()`          | `first()`                                  |
| `repartition()`   | `write.save()`                             |
| `orderBy()`       | `write.saveAsTable()`                      |
| RDD `map()`       | RDD `reduce()`                             |

Not every transformation is equally expensive.

A projection may be inexpensive, while a large distributed join may require substantial network and memory resources.

## **5.10 Partitions**

A partition is a logical unit of distributed data processing.

Partitions determine important aspects of Spark execution parallelism.

For a stage with 100 partitions, Spark will generally need 100 partition-processing tasks, excluding retries and special execution behavior.

Suppose we have:

- 100 partitions.
- Four executors.
- Four available task slots per executor.

Total concurrent task capacity:

\\[ Slots=4\times4=16 \\]

The idealized number of task waves is:

\\[ Waves=\left\lceil\frac{100}{16}\right\rceil=7 \\]

### **Partition and task scheduling simulator**

Partitions

20

Executors

3

Task slots per executor

2

Tasks

# **20**

Concurrent slots

# **6**

Task waves

# **4**

Wave 1

Wave 2

Wave 3

Wave 4

Equal-duration task illustration. Real Spark tasks finish asynchronously and may have unequal resource requirements.

### **Too few partitions**

If 32 cores are available but the stage has only four partitions, much of the execution capacity may remain unused.

### **Too many partitions**

If a small dataset has 100,000 partitions, scheduling overhead and tiny tasks can dominate execution.

The appropriate partition count depends on data size, task complexity, skew, available resources and execution overhead.

## **5.11 Storage partitions versus execution partitions**

These are distinct concepts.

| Concept           | Example                                     |
| ----------------- | ------------------------------------------- |
| Table partition   | Delta table partitioned by business date    |
| File              | One Parquet file in object storage          |
| Input split       | Portion of source data assigned for reading |
| Spark partition   | Logical execution subdivision               |
| Shuffle partition | Output subdivision after redistribution     |

One table partition can contain many files.

One file may contribute to multiple Spark input partitions, depending on its format, compression and splitting characteristics.

Multiple small files may be grouped into a single input partition.

Do not assume:

```plaintext
One file = one Spark partition = one worker
```

## **5.12 Lineage and directed acyclic graphs**

A directed acyclic graph, or DAG, represents computation dependencies without cycles.

\#chatgpt-mermaid-\_r_ajp\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ajp\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ajp\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ajp\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ajp\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajp\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ajp\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ajp\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ajp\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ajp\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ajp\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ajp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ajp\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ajp\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ajp\_ p{margin:0;}#chatgpt-mermaid-\_r_ajp\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajp\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajp\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajp\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ajp\_ .label text,#chatgpt-mermaid-\_r_ajp\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajp\_ .node rect,#chatgpt-mermaid-\_r_ajp\_ .node circle,#chatgpt-mermaid-\_r_ajp\_ .node ellipse,#chatgpt-mermaid-\_r_ajp\_ .node polygon,#chatgpt-mermaid-\_r_ajp\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ajp\_ .rough-node .label text,#chatgpt-mermaid-\_r_ajp\_ .node .label text,#chatgpt-mermaid-\_r_ajp\_ .image-shape .label,#chatgpt-mermaid-\_r_ajp\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ajp\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ajp\_ .rough-node .label,#chatgpt-mermaid-\_r_ajp\_ .node .label,#chatgpt-mermaid-\_r_ajp\_ .image-shape .label,#chatgpt-mermaid-\_r_ajp\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ajp\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ajp\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ajp\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ajp\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ajp\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ajp\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ajp\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ajp\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ajp\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_ajp\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ajp\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajp\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajp\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ajp\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajp\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ajp\_ .icon-shape,#chatgpt-mermaid-\_r_ajp\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ajp\_ .icon-shape p,#chatgpt-mermaid-\_r_ajp\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_ajp\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ajp\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ajp\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ajp\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ajp\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ajp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ajp\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ajp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ajp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ajp\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ajp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ajp\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ajp\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ajp\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ajp\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ajp\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ajp\_ .node rect,#chatgpt-mermaid-\_r_ajp\_ .node circle,#chatgpt-mermaid-\_r_ajp\_ .node ellipse,#chatgpt-mermaid-\_r_ajp\_ .node polygon,#chatgpt-mermaid-\_r_ajp\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ajp\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ajp\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ajp\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ajp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ajp\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Read transactionsParse source recordsValidate transactionsNormalize business dateCalculate signed amountGroup by date and currencyFinancial reconciliation

Lineage describes how a dataset was derived from its dependencies.

For example:

```python
rdd1 = sc.parallelize([1, 2, 3, 4])

rdd2 = rdd1.map(lambda x: x * 10)

rdd3 = rdd2.filter(lambda x: x > 20)
```

The lineage is:

```plaintext
rdd3
 └── filter
      └── rdd2
           └── map
                └── rdd1
```

If a required partition is lost, Spark may reconstruct it from its dependencies.

This is an important aspect of RDD resilience.

### **Spark lineage versus Unity Catalog lineage**

| Spark lineage                     | Unity Catalog lineage                     |
| --------------------------------- | ----------------------------------------- |
| Execution dependencies            | Governed data relationships               |
| Used for computation and recovery | Used for governance and impact analysis   |
| Partition or plan-oriented        | Table and column-oriented where supported |
| Associated with execution state   | Can persist as governance metadata        |

They are related concepts but serve different engineering purposes.

## **5.13 Narrow dependencies**

A narrow dependency exists when a parent partition contributes to at most one child partition.

Common examples include RDD `map()` and `filter()`.

Typical one-to-one narrow dependency. No cross-partition redistribution is required.

Narrow transformations can often be pipelined within the same stage.

For example:

```python
rdd.map(parse_record) \
   .filter(is_valid) \
   .map(calculate_signed_amount)
```

These operations do not necessarily require separate stages.

## **5.14 Wide dependencies**

A wide dependency occurs when parent partitions can contribute to multiple child partitions.

Operations such as distributed grouping, repartitioning and many joins require redistribution.

Potential many-to-many partition dependencies. Actual data movement depends on keys and partitioning.

Wide dependencies commonly introduce shuffle boundaries.

## **5.15 Narrow versus wide transformation costs**

| Characteristic             | Narrow                          | Wide                                         |
| -------------------------- | ------------------------------- | -------------------------------------------- |
| Cross-partition dependency | Limited                         | Potentially extensive                        |
| Network redistribution     | Usually unnecessary             | Often required                               |
| Stage boundary             | Usually no new shuffle boundary | Commonly introduces one                      |
| Recovery                   | Often localized                 | May require upstream shuffle recomputation   |
| Examples                   | Map, filter, projection         | Repartition, grouped aggregation, many joins |

A DataFrame `groupBy()` does not guarantee that every execution requires a new shuffle. Existing partitioning and optimizer decisions can sometimes eliminate redistribution.

# **6. Actual standalone Python distributed-processing implementation**

## **6.1 Implementation package**

I recovered the original M02 package, inspected its reconciliation module and reused its original M01 fixtures.

I also implemented and executed a local multiprocessing simulation using both original transaction datasets.

**Download Lesson 13 — Distributed Processing Simulation**

Python implementation and actual JSON execution results. Requires the previously supplied M02 package.

The simulation uses real independent Python worker processes. It does not use Apache Spark or multiple physical machines.

Its purpose is to demonstrate partitioning, task execution, partial aggregation, result merging and recomputation using a transparent implementation.

## **6.2 Simulation architecture**

Original M01 transaction fixture

Python coordinator

Partition records and submit tasks

Process 1

Partial totals

Process 2

Partial totals

Process 3

Partial totals

Process 4

Partial totals

Merge exact counts and monetary units

Compare against reference result

## **6.3 Actual source verification**

Before running the simulation, the implementation reused the M02 manifest verification function.

| Dataset         | Records | Source bytes |
| --------------- | ------- | ------------ |
| Golden baseline | 100     | 24,342       |
| Normal workload | 20,000  | 4,895,810    |

All 11 original manifest-listed files passed SHA-256 verification.

The original Lesson 09 module was also used to independently validate the golden baseline result.

## **6.4 Partition implementation**

The following function divides records into approximately equal contiguous partitions.

```python
def partition(lines, p):

    if p < 1:
        raise ValueError("partitions")

    return [
        lines[
            i * len(lines) // p:
            (i + 1) * len(lines) // p
        ]
        for i in range(p)
    ]
```

For 100 records and three partitions:

\\[ Start_i=\left\lfloor\frac{iN}{P}\right\rfloor \\]

\\[ End_i=\left\lfloor\frac{(i+1)N}{P}\right\rfloor \\]

| Partition | Start index | End index, exclusive | Records |
| --------- | ----------- | -------------------- | ------- |
| 0         | 0           | 33                   | 33      |
| 1         | 33          | 66                   | 33      |
| 2         | 66          | 100                  | 34      |

This ensures complete coverage without overlapping records.

## **6.5 Partial aggregation implementation**

The worker function processes a partition independently.

```python
from collections import Counter
from datetime import datetime
from decimal import Decimal
from zoneinfo import ZoneInfo

import json
import os


def partial(lines):

    groups = Counter()
    counts = Counter()

    for line in lines:

        r = json.loads(line)

        amount = Decimal(r["amount"])

        if (
            not amount.is_finite()
            or amount < 0
            or amount.as_tuple().exponent < -4
        ):
            raise ValueError("amount")

        if r["direction"] not in (
            "CREDIT", "DEBIT"
        ):
            raise ValueError("direction")

        timestamp = datetime.fromisoformat(
            r["posted_at"]
        )

        if timestamp.tzinfo is None:
            raise ValueError("timezone")

        day = timestamp.astimezone(
            ZoneInfo("Asia/Singapore")
        ).date().isoformat()

        key = day + "|" + r["currency"]

        sign = (
            1 if r["direction"] == "CREDIT"
            else -1
        )

        counts[key] += 1

        groups[key] += (
            int(amount * 10000) * sign
        )

    return (
        dict(counts),
        dict(groups),
        os.getpid()
    )
```

The worker returns compact partial aggregation dictionaries instead of returning every original transaction.

The process identifier is included as execution information.

The function is intended for the verified baseline and normal snapshot fixtures. It is not a replacement for the complete M01 CDC validation and deduplication pipeline.

## **6.6 Final aggregation implementation**

```python
def combine(parts):

    counts = Counter()
    amounts = Counter()

    for partial_counts, partial_units, _ in parts:

        counts.update(partial_counts)

        amounts.update(partial_units)

    return {
        key: (counts[key], amounts[key])
        for key in sorted(counts)
    }
```

Mathematically, each partial aggregation returns a pair:

\\[ A_i(K)=(Count_i,Units_i) \\]

The combination operator is:

\\[ (c_1,u_1)\oplus(c_2,u_2) = (c_1+c_2,u_1+u_2) \\]

This operator is associative and commutative under exact integer arithmetic.

Therefore, the partition-level results can be combined in different orders without changing the final result.

## **6.7 Execute independent worker processes**

```python
from concurrent.futures import ProcessPoolExecutor

chunks = partition(lines, 8)

with ProcessPoolExecutor(
    max_workers=4
) as pool:

    partial_results = list(
        pool.map(partial, chunks)
    )

result = combine(partial_results)
```

The coordinator submits eight partition-processing tasks to a pool containing up to four worker processes.

This is conceptually similar to scheduling multiple Spark tasks onto a limited number of execution resources.

However, Python's `ProcessPoolExecutor` is not a Spark DAG scheduler, executor runtime or distributed cluster manager.

## **6.8 Recompute a lost partition**

The simulation explicitly recomputes one partition and replaces its previous result.

```python
partial_results[0] = partial(chunks[0])

recovered = combine(partial_results)

assert recovered == expected
```

The important detail is replacement rather than append.

If a retry's output is appended to an already accepted result, the same financial contribution may be counted twice.

P0 result

P1 result

P2 result

Recompute P0 from original input

P0 recovered

P1 retained

P2 retained

Combine each logical partition once

The experiment demonstrates logical recomputation. It does not simulate an actual executor crash, network partition or Spark task-attempt commit protocol.

# **7. Spark execution internals — Jobs, stages, tasks and shuffle**

## **7.1 Execution hierarchy**

Spark's conventional execution hierarchy is:

Spark application

**Job 1**

Stage 1

Task 1

Task 2

Task 3

Stage 2

Task 1

Task 2

Task 3

**Job 2**

Stage 1

Task 1

Task 2

Task 3

Stage 2

Task 1

Task 2

Task 3

| Unit         | Description                                                   |
| ------------ | ------------------------------------------------------------- |
| Application  | Complete Spark program                                        |
| Job          | Computation submitted for execution                           |
| Stage        | Group of tasks separated by applicable execution dependencies |
| Task         | Individual partition-level work unit                          |
| Task attempt | Particular execution attempt of a logical task                |

A single action may trigger one or more Spark jobs, especially with SQL execution, subqueries, adaptive execution or additional supporting computations.

## **7.2 DAG Scheduler**

The DAG Scheduler is responsible for high-level stage-oriented execution planning in conventional Spark.

Its responsibilities include:

- Identifying shuffle dependencies.
- Constructing stage dependencies.
- Determining which stages are ready.
- Tracking shuffle output availability.
- Submitting stage tasks.
- Coordinating stage recomputation when required.

Two important stage categories are:

| Stage type      | Responsibility                                        |
| --------------- | ----------------------------------------------------- |
| ShuffleMapStage | Produces shuffle output consumed by downstream stages |
| ResultStage     | Produces the result required by the submitted job     |

## **7.3 Task Scheduler**

The Task Scheduler handles lower-level task execution coordination.

Its responsibilities include:

- Receiving task sets.
- Assigning tasks to available executor resources.
- Considering data locality.
- Tracking task attempts.
- Handling applicable task failures and retries.
- Reporting completion to higher-level scheduling components.

## **7.4 Internal scheduling sequence**

ExecutorsTask SchedulerDAG SchedulerDriverUser applicationExecutorsTask SchedulerDAG SchedulerDriverUser application#chatgpt-mermaid-\_r_anr\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_anr\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_anr\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_anr\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_anr\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_anr\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_anr\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_anr\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_anr\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_anr\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_anr\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_anr\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_anr\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_anr\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_anr\_ p{margin:0;}#chatgpt-mermaid-\_r_anr\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_anr\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anr\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anr\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_anr\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_anr\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_anr\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_anr\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_anr\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_anr\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_anr\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_anr\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_anr\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_anr\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_anr\_ .labelText,#chatgpt-mermaid-\_r_anr\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_anr\_ .loopText,#chatgpt-mermaid-\_r_anr\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_anr\_ .sectionTitle,#chatgpt-mermaid-\_r_anr\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_anr\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_anr\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_anr\_ .noteText,#chatgpt-mermaid-\_r_anr\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_anr\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_anr\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_anr\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_anr\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_anr\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_anr\_ .actor-man circle,#chatgpt-mermaid-\_r_anr\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_anr\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_anr\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_anr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_anr\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_anr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_anr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anr\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_anr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anr\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Trigger actionSubmit computationIdentify stage dependenciesSubmit ready stage tasksLaunch partition tasksTask results and metricsStage completionSubmit dependent stageExecute downstream tasksReturn required resultsComplete action

This is a conceptual execution sequence based on conventional Spark architecture, not a captured trace from our local simulation.

## **7.5 Worked stage example**

Consider:

```python
result = (
    transactions
    .filter(F.col("status") == "POSTED")
    .withColumn(
        "signed_amount",
        F.when(
            F.col("direction") == "CREDIT",
            F.col("amount")
        ).otherwise(-F.col("amount"))
    )
    .groupBy("business_date", "currency")
    .agg(
        F.sum("signed_amount").alias("net")
    )
)

result.collect()
```

A representative execution structure is:

**Stage 0 — Scan and partial aggregation**

**Task 0**

ScanFilterProjectPartial sum

**Task 1**

ScanFilterProjectPartial sum

**Task 2**

ScanFilterProjectPartial sum

Shuffle exchange by business date and currency

**Stage 1 — Final aggregation**

Task 0: merge keys

Task 1: merge keys

Return reconciliation results

Illustrative stage and task counts. Actual execution depends on source partitions, runtime and optimizer decisions.

## **7.6 Shuffle fundamentals**

Shuffle is the redistribution of data between partitions.

It is required when records that must be processed together are located in different upstream partitions.

Consider grouping banking transactions by currency.

### **Banking shuffle visualization**

Before shuffleAfter shuffle

SGD partition

SGD

+100

SGD

-30

SGD

+40

Final sum

**110**

USD partition

USD

-50

USD

+200

USD

-20

Final sum

**130**

EUR partition

EUR

+20

EUR

+10

EUR

-5

Final sum

**25**

Records with the same aggregation key are brought together. This example assigns one currency per destination for illustration.

In actual Spark, hash partitioning may place several distinct keys into the same destination partition.

## **7.7 Shuffle internal flow**

A simplified sort-based shuffle process is:

```plaintext
Upstream task
    │
    ├── Calculate destination partition
    ├── Buffer and organize records
    ├── Serialize shuffle data
    ├── Spill when necessary
    └── Produce shuffle output
              │
              ▼
       Shuffle metadata
              │
              ▼
Downstream task
    │
    ├── Locate required shuffle blocks
    ├── Fetch local or remote blocks
    ├── Deserialize data
    ├── Merge or aggregate
    └── Produce downstream result
```

Shuffle can consume substantial resources because it involves:

- CPU for hashing and serialization.
- Memory for buffering and aggregation.
- Disk for shuffle output and spills.
- Network bandwidth for remote fetches.
- Coordination and metadata overhead.

## **7.8 Shuffle partitioning mathematics**

A conceptual hash partitioner is:

\\[ Partition(K)=pmod(hash(K),P) \\]

Where \\(P\\) is the number of destination partitions.

Suppose:

| Key | Illustrative hash | Destination with 4 partitions |
| --- | ----------------- | ----------------------------- |
| SGD | 101               | 1                             |
| USD | 204               | 0                             |
| EUR | 303               | 3                             |
| GBP | 402               | 2                             |
| JPY | 505               | 1                             |

SGD and JPY share destination partition 1, but remain separate aggregation keys.

The hash values above are illustrative, not actual Spark hash outputs.

## **7.9 Shuffle block complexity**

If there are \\(M\\) upstream map tasks and \\(R\\) downstream shuffle partitions, the logical number of map-output partition segments can be as high as:

\\[ B=M\times R \\]

For:

\\[ M=100,\quad R=200 \\]

\\[ B=20,000 \\]

This does not necessarily mean 20,000 physical files.

Modern shuffle implementations can consolidate output segments and use index metadata.

## **7.10 Network transfer calculation**

Assume an illustrative shuffle transfers 80 GiB of data over an effective aggregate bandwidth of 2 GiB/s.

The idealized transfer lower bound is:

\\[ T\_{network}\geq\frac{80}{2}=40\ seconds \\]

Actual shuffle duration may be longer because of:

- Disk throughput.
- Serialization.
- Fetch coordination.
- Network contention.
- Skew.
- Spill and merge operations.
- Executor availability.

## **7.11 Partial aggregation optimization**

Suppose 20,000 records are grouped into 75 distinct date-currency keys.

Without local aggregation, a simple redistribution could involve all 20,000 records.

With local partial aggregation, each input partition can emit one compact aggregate state per distinct key it contains.

Our actual Python simulation with 16 partitions produced 150 partial group states.

The reduction in logical item count is:

\\[ Reduction= 1-\frac{150}{20,000} \\]

\\[ Reduction=99.25\\% \\]

This is an actual observation from our local simulation, not measured Spark shuffle bytes.

The partial states and original records have different serialized sizes, so item-count reduction is not identical to byte reduction.

## **7.12 Data locality**

Traditional Spark scheduling can consider where input data is located.

Common locality levels include:

| Locality level  | Meaning                                         |
| --------------- | ----------------------------------------------- |
| `PROCESS_LOCAL` | Data available within the same executor process |
| `NODE_LOCAL`    | Data available on the same machine              |
| `NO_PREF`       | No particular location preference               |
| `RACK_LOCAL`    | Data located within the same rack               |
| `ANY`           | Execution at any available location             |

Locality-aware scheduling was especially important for distributed storage systems such as HDFS.

In cloud lakehouse architectures, persistent data typically resides in remote object storage. Locality considerations may instead involve cached data, shuffle blocks and execution-local resources.

## **7.13 Serialization**

Serialization converts data structures into a representation suitable for transfer or storage.

Deserialization reconstructs the data.

Transaction object

Serialize

01010011 01000111 01000100

Illustrative byte representation

Network or storage transfer

Deserialize

Reconstructed data

Important serialization mechanisms include:

| Mechanism                         | Typical context                                                |
| --------------------------------- | -------------------------------------------------------------- |
| Java serialization                | Conventional JVM object serialization                          |
| Kryo                              | Configurable JVM serialization for applicable Spark operations |
| Python pickle/cloudpickle         | Python objects and functions                                   |
| Apache Arrow                      | Columnar data exchange for supported Python operations         |
| Spark internal row representation | Structured Spark SQL processing                                |
| Parquet encoding                  | Persistent columnar file representation                        |

Configuring Kryo does not automatically replace all serialization mechanisms used by PySpark or Spark SQL.

## **7.14 Python UDF execution overhead**

Consider:

```python
from pyspark.sql.functions import udf

@udf("long")
def double_value(x):
    return x * 2
```

Compared with:

```python
F.col("amount") * 2
```

The built-in expression is visible to Spark's structured execution engine.

An ordinary Python UDF may require additional cross-language execution and serialization, and its internal business logic is less visible to the optimizer.

For banking transformations, prefer built-in Spark SQL functions when they correctly express the required semantics.

## **7.15 Fault tolerance and recomputation**

Spark can recover from certain task and executor failures by retrying tasks and reconstructing required partitions.

Persistent source dataset

Partition 0

Partition 1

Partition 2

Reschedule missing partition computation

Recover required output

Different failure domains have different recovery behavior.

| Failure                   | Potential recovery                                    |
| ------------------------- | ----------------------------------------------------- |
| Task exception            | Retry task, subject to configuration                  |
| Executor loss             | Reschedule affected work                              |
| Lost cached partition     | Recompute from lineage                                |
| Lost shuffle output       | Recompute required upstream shuffle work              |
| Driver failure            | Application-level recovery or restart may be required |
| Missing persistent source | Requires source recovery or correction                |
| Deterministic code defect | Retries generally do not fix the defect               |

Spark fault tolerance is not a substitute for persistent source retention, checkpoints, durable transactions or application-level idempotency.

## **7.16 Task retries and side effects**

Consider this dangerous pattern:

```python
def process_partition(records):

    for record in records:
        external_payment_api(record)
```

If Spark retries the task, the external payment operation may execute again.

Spark task retry behavior does not automatically make external side effects exactly once.

For banking systems, external effects require appropriate idempotency keys, transactional mechanisms and explicit failure handling.

## **7.17 Caching and persistence**

By default, Spark may recompute a dataset when multiple actions require it.

```python
validated = df.filter(
    F.col("status") == "POSTED"
)

validated.count()

validated.groupBy(
    "currency"
).count().show()
```

Without persistence, Spark may execute parts of the upstream computation again.

With caching:

```python
validated = validated.cache()

validated.count()

validated.groupBy(
    "currency"
).count().show()
```

**Without cache**

Read and transform

Action 1

Read and transform again

Action 2

**With cache**

Read and transform

Cached partitions

Action 1

Action 2

Caching is generally lazy. An action is needed to materialize the required cached partitions.

Caching may be restricted or managed differently on serverless environments.

## **7.18 Storage levels**

Traditional Spark supports persistence levels with different memory, disk, serialization and replication characteristics.

| Storage level     | General behavior                                |
| ----------------- | ----------------------------------------------- |
| `MEMORY_ONLY`     | Retain partitions in memory where possible      |
| `MEMORY_AND_DISK` | Use memory with disk fallback                   |
| `DISK_ONLY`       | Persist partitions to disk                      |
| Replicated levels | Maintain additional partition copies            |
| `OFF_HEAP`        | Use configured off-heap storage where supported |

Defaults and exact representations differ between RDDs, DataFrames, language APIs and Spark versions.

Inspect the actual storage level rather than assuming one universal default.

## **7.19 Cache break-even calculation**

Let:

- \\(C\\): cost of computing a dataset.
- \\(W\\): additional cache materialization cost.
- \\(R\\): cost of reading the cached dataset.
- \\(K\\): number of uses.

Without caching:

\\[ T\_{without}=KC \\]

With caching:

\\[ T\_{cache}=C+W+(K-1)R \\]

Caching is beneficial when:

\\[ (K-1)(C-R)>W \\]

### **Cache cost and reuse calculator**

Dataset uses

5

Compute time

20 s

Cache write overhead

5 s

Cache read time

3 s

Without caching

100s

With caching

37s

# **63s saved**

Illustrative model assuming cached data remains available and all uses require equivalent computation.

## **7.20 Cache versus checkpoint versus Delta table**

| Characteristic                   | Cache                             | Checkpoint                      | Delta table                        |
| -------------------------------- | --------------------------------- | ------------------------------- | ---------------------------------- |
| Primary purpose                  | Performance                       | Recovery or lineage truncation  | Durable transactional data         |
| Long-term business storage       | No                                | Not normally                    | Yes                                |
| Can be recomputed                | Usually                           | Depends on checkpoint design    | Through source/recovery mechanisms |
| Survives application termination | Not guaranteed                    | Durable checkpoint may          | Yes                                |
| Unity Catalog governance         | Not a standalone governed table   | Depends on location             | Yes, when registered               |
| Typical use                      | Repeated intermediate computation | Long lineage or streaming state | Persistent data products           |

Caching does not provide durable financial publication.

# **8. SQL Server parallel execution versus Apache Spark**

Given our database internals and SQL Server performance engineering background, it is useful to connect Spark's distributed execution model with relational database parallelism.

## **8.1 Architecture comparison**

**SQL Server parallel query**

Query coordinator

Worker 1

Worker 2

Worker 3

Worker 4

Exchange operators

Database engine and shared buffer pool

**Apache Spark query**

Driver

Executor 1

Independent memory

Executor 2

Independent memory

Distributed shuffle exchange

Persistent data storage

## **8.2 Execution concept mapping**

| SQL Server            | Spark                                 | Relationship                        |
| --------------------- | ------------------------------------- | ----------------------------------- |
| Query optimizer       | Catalyst optimizer                    | Structured query optimization       |
| Execution plan        | Physical Spark plan                   | Operator execution strategy         |
| Parallel worker       | Task execution thread/resource        | Parallel work                       |
| Degree of parallelism | Available task concurrency            | Resource-dependent parallelism      |
| Repartition Streams   | Shuffle Exchange                      | Key-based redistribution            |
| Gather Streams        | Result collection or gather operation | Combining parallel output           |
| Hash Match Aggregate  | HashAggregate                         | Grouped aggregation                 |
| Memory grant          | Execution memory allocation           | Memory for processing operators     |
| Tempdb spill          | Local shuffle or execution spill      | Disk fallback under memory pressure |
| Actual execution plan | Executed plan and query profile       | Runtime evidence                    |
| Worker skew           | Partition/task skew                   | Uneven parallel work                |

These are engineering analogies, not exact implementation equivalences.

## **8.3 Equivalent financial queries**

SQL Server:

```sql
SELECT
    business_date,
    currency,
    COUNT_BIG(*) AS transaction_count,

    SUM(
        CASE
            WHEN direction = 'CREDIT'
                THEN amount
            ELSE -amount
        END
    ) AS net_amount

FROM dbo.transactions

WHERE status = 'POSTED'

GROUP BY
    business_date,
    currency;
```

Spark SQL:

```sql
SELECT
    business_date,
    currency,
    COUNT(*) AS transaction_count,

    SUM(
        CASE
            WHEN direction = 'CREDIT'
                THEN amount
            ELSE -amount
        END
    ) AS net_amount

FROM workspace.banking_silver.transactions

WHERE status = 'POSTED'

GROUP BY
    business_date,
    currency;
```

The logical relational operation is nearly identical.

The underlying execution architecture can be substantially different.

## **8.4 SQL Server execution plan analogy**

```plaintext
SELECT
 └── Gather Streams
      └── Hash Match Aggregate
           └── Repartition Streams
                └── Partial Aggregate
                     └── Parallel Scan
```

Spark representative physical plan:

```plaintext
AdaptiveSparkPlan
 └── HashAggregate
      └── Exchange
           └── HashAggregate
                └── Project
                     └── Filter
                          └── Scan
```

Both engines can use partial aggregation and redistribution.

Spark's exchange may involve data transfer between independent executor processes and physical machines.

## **8.5 Important architectural differences**

| Dimension               | SQL Server                                 | Spark                                                   |
| ----------------------- | ------------------------------------------ | ------------------------------------------------------- |
| Typical execution scope | Database engine instance                   | Distributed application                                 |
| Parallel resource       | Worker threads                             | Partition-processing tasks                              |
| Shared memory           | Engine-managed shared memory               | Independent executor memory                             |
| Persistent storage      | Database files                             | External storage and table formats                      |
| Failure recovery        | Database engine and transaction mechanisms | Task/stage recovery plus storage/application mechanisms |
| Data exchange           | Often within database instance             | Potentially across machines                             |
| OLTP processing         | Core capability                            | Not Spark's primary purpose                             |

## **8.6 MAXDOP versus Spark partitions**

SQL Server:

```sql
OPTION (MAXDOP 4);
```

Spark:

```python
df.repartition(4)
```

These operations are not equivalent.

`MAXDOP` constrains parallel query execution according to SQL Server's execution model.

`repartition(4)` requests a DataFrame with four partitions and can introduce a shuffle.

The Spark application may still have more or fewer available execution resources than four.

# **9. Enterprise banking distributed processing architecture**

## **9.1 Target pipeline architecture**

Core banking

Card payments

Reference data

**Bronze**

Original source events and ingestion evidence

**Spark distributed execution**

Driver and execution coordination

Validation

Reference joins

Normalization

Shuffle and distributed aggregation

**Silver**

Validated and reconciled transactions

**Gold**

Financial reporting and risk data products

Unity Catalog governance · Lakeflow orchestration · operational evidence

## **9.2 Preserve the Lesson 11 governed hierarchy**

```plaintext
workspace
├── banking_bronze
│   ├── m01_fixtures
│   └── transactions_raw
├── banking_silver
│   └── transactions
├── banking_gold
│   └── daily_reconciliation
├── banking_control
│   └── reconciliation_runs
└── banking_lab12
    └── reconciliation_snapshot
```

For Lesson 13, use the original source volume and temporary DataFrames.

We do not need to overwrite the M02 persisted reconciliation snapshot or introduce another production table.

## **9.3 Distributed financial correctness**

Consider three partitions containing SGD amounts.

| Partition | Credits  | Debits   | Net      |
| --------- | -------- | -------- | -------- |
| P0        | 150.1234 | 50.1234  | 100.0000 |
| P1        | 100.0000 | 135.0000 | -35.0000 |
| P2        | 80.0000  | 30.0000  | 50.0000  |

The final reconciliation is:

\\[ 100.0000-35.0000+50.0000=115.0000 \\]

Changing the order of these exact partial sums does not change the result.

For binary floating-point arithmetic, different addition orders can produce different rounding results.

Therefore, our banking pipelines will use explicitly controlled decimal precision and scale, or exact scaled integers where appropriate.

## **9.4 Data skew**

Data skew occurs when work is distributed unevenly across partitions.

Our original 20,000-record normal fixture contains the following actual currency distribution.

02K4K6K8KEURGBPJPYSGDUSD

SGD accounts for:

\\[ \frac{7221}{20000}\times100=36.105\\% \\]

The dataset is not uniformly distributed by currency.

If all records of a currency must be processed together, the SGD key can create more work than the other individual currency keys.

Actual shuffle partition skew also depends on hash collisions, additional grouping keys, partial aggregation and adaptive execution.

## **9.5 Straggler effect**

Suppose four parallel tasks require:

```plaintext
Task 0: 2 seconds
Task 1: 3 seconds
Task 2: 2 seconds
Task 3: 15 seconds
```

Task 0

2s

Task 1

3s

Task 2

2s

Task 3

15s

Stage completion time, assuming simultaneous start

# **15s**

The stage cannot complete until its required tasks complete.

The slowest task can dominate stage latency.

This is why partition balance is often more important than average task duration.

## **9.6 Banking-specific distributed failure considerations**

| Scenario                | Required engineering response                           |
| ----------------------- | ------------------------------------------------------- |
| Task retry              | Avoid duplicate business effects                        |
| Executor failure        | Recompute affected work                                 |
| Source file corruption  | Fail integrity verification                             |
| Duplicate source event  | Apply M01 identity and version rules                    |
| Currency skew           | Inspect key distribution and shuffle behavior           |
| Decimal overflow        | Fail or explicitly handle according to financial policy |
| Missing reference data  | Quarantine or block according to policy                 |
| Reconciliation mismatch | Prevent publication                                     |
| Driver failure          | Restart from durable state where supported              |

# **10. Practical laboratories and actual execution results**

## **Laboratory 1 — Recover the original fixtures**

The new simulation requires the original M02 package.

Extract both archives into the same parent directory:

```plaintext
banking-labs/
├── m02/
│   ├── banking-m01/
│   ├── lesson09/
│   ├── integrate.py
│   └── ...
└── lesson13/
    ├── simulate.py
    └── results.json
```

Run:

```bash
python lesson13/simulate.py m02
```

No third-party Python packages are required for this simulation.

## **Laboratory 2 — Actual distributed partition experiments**

I executed the simulation using Python 3.13.5 and a process pool configured with four workers.

The following experiments used the original 100-row baseline and 20,000-row normal dataset.

Original records processed

# **20,100**

Across two distinct fixtures

Partition configurations

# **12/12**

Matched reference results

Partition recomputations

# **12/12**

Preserved financial results

Original source hashes

# **11/11**

Verified before execution

### **Actual golden baseline results**

| Partitions | Records | Partial group states | Result |
| ---------- | ------- | -------------------- | ------ |
| 1          | 100     | 4                    | PASS   |
| 2          | 100     | 4                    | PASS   |
| 4          | 100     | 8                    | PASS   |
| 8          | 100     | 16                   | PASS   |
| 16         | 100     | 32                   | PASS   |
| 32         | 100     | 44                   | PASS   |

All six configurations matched the original Lesson 09 financial reconciliation oracle.

### **Actual normal workload results**

| Partitions | Records per partition | Partial group states | Result |
| ---------- | --------------------- | -------------------- | ------ |
| 1          | 20,000                | 75                   | PASS   |
| 2          | 10,000                | 80                   | PASS   |
| 4          | 5,000                 | 90                   | PASS   |
| 8          | 2,500                 | 110                  | PASS   |
| 16         | 1,250                 | 150                  | PASS   |
| 32         | 625                   | 230                  | PASS   |

The final normal workload contained 75 distinct business-date and currency groups.

Increasing the number of partitions increased the number of intermediate aggregation states.

This demonstrates a genuine distributed-processing trade-off: finer partitioning may improve execution concurrency but can increase intermediate result coordination.

5010015020025012481632

## **Laboratory 3 — Actual normal workload financial reconciliation**

The original 20,000-row fixture produced the following currency totals.

| Currency      | Transactions | Net amount     |
| ------------- | ------------ | -------------- |
| EUR           | 3,183        | -15,941.9325   |
| GBP           | 3,083        | -16,388.5375   |
| JPY           | 3,225        | 8,315.2801     |
| SGD           | 7,221        | -16,593.9358   |
| USD           | 3,288        | 8,932.3016     |
| Total records | **20,000**   | Not applicable |

These are actual calculated values from the recovered original normal fixture.

They must not be summed into a single monetary total without an appropriate currency conversion policy.

The normal workload was compared against a sequential execution of the same aggregation implementation. Unlike the golden baseline, these results were not independently validated against an external financial ledger.

## **Laboratory 4 — Actual local execution timings**

The following timings were recorded during the normal workload experiment.

| Partitions | Elapsed time |
| ---------- | ------------ |
| 1          | 457.428 ms   |
| 2          | 210.314 ms   |
| 4          | 127.366 ms   |
| 8          | 95.595 ms    |
| 16         | 58.986 ms    |
| 32         | 60.415 ms    |

0 ms150 ms300 ms450 ms600 ms12481632

### **Interpretation and experimental limitations**

These are actual local measurements, but they are **not a controlled parallel speedup benchmark**.

The measured intervals include:

- Process-pool task submission.
- Serialization and transfer of input partitions.
- Partial aggregation.
- Result merging.
- Recomputing the first partition.
- A second correctness comparison.

The first configuration can also include process startup overhead, while subsequent configurations reuse the pool.

Moreover, recomputing partition zero performs less work when partitions are smaller.

Consequently, the apparent improvement cannot be attributed solely to parallelism.

The reliable conclusion is that all tested partition configurations preserved the financial results.

## **Laboratory 5 — Install standalone PySpark**

For local experiments outside Databricks, install a compatible PySpark version and the Java runtime required by that version.

```bash
python -m venv .venv
```

Activate the environment and install:

```bash
pip install pyspark
```

Create a local SparkSession:

```python
from pyspark.sql import SparkSession

spark = (
    SparkSession.builder
    .master("local[4]")
    .appName("BankingLesson13")
    .getOrCreate()
)

print(spark.version)
```

The `local[4]` configuration allows up to four local execution threads for ordinary task scheduling.

It does not create four distributed physical worker machines.

PySpark was not installed in the environment used for the actual simulation, so the following Spark laboratories have not been executed here.

## **Laboratory 6 — Read the original banking fixtures in Databricks**

Use the existing M01 volume established during M02.

Upload the original normal workload under a separate directory to avoid overwriting the golden baseline.

```plaintext
/Volumes/workspace/banking_bronze/m01_fixtures/
├── transactions.jsonl
└── normal/
    └── transactions.jsonl
```

### **Notebook cell 1 — Configuration**

```python
dbutils.widgets.text(
    "catalog", "workspace"
)

dbutils.widgets.text(
    "schema", "banking_bronze"
)

dbutils.widgets.text(
    "volume", "m01_fixtures"
)

dbutils.widgets.dropdown(
    "dataset",
    "baseline",
    ["baseline", "normal"]
)
```

```python
import re

catalog = dbutils.widgets.get("catalog")
schema = dbutils.widgets.get("schema")
volume = dbutils.widgets.get("volume")
dataset = dbutils.widgets.get("dataset")

for value in (catalog, schema, volume):

    if not re.fullmatch(
        r"[A-Za-z_][A-Za-z0-9_]*",
        value
    ):
        raise ValueError("Invalid identifier")

root = f"/Volumes/{catalog}/{schema}/{volume}"

source = (
    f"{root}/transactions.jsonl"
    if dataset == "baseline"
    else f"{root}/normal/transactions.jsonl"
)
```

This retains the original Lesson 09 governed namespace pattern while introducing a dataset selector for Phase 03.

### **Notebook cell 2 — Verify source integrity**

```python
from pathlib import Path
from hashlib import sha256

expected_hashes = {
    "baseline":
        "9be95ceaa1eba598a3c572ad1416f2c831"
        "16a08e115311f2afafcea4012b1f5c",

    "normal":
        "e9cbd53ee10d384df72b294e0f60160165"
        "9910c1c1ae1c9805194a017de034ec"
}

actual_hash = sha256(
    Path(source).read_bytes()
).hexdigest()

assert actual_hash == expected_hashes[dataset]
```

Reading the entire file into Python is acceptable for these small fixtures. It is not an appropriate general strategy for terabyte-scale source verification.

### **Notebook cell 3 — Define an explicit schema**

```python
from pyspark.sql.types import (
    StructType,
    StructField,
    StringType,
    LongType
)

source_schema = StructType([
    StructField("transaction_id", StringType()),
    StructField("account_id", StringType()),
    StructField("amount", StringType()),
    StructField("currency", StringType()),
    StructField("direction", StringType()),
    StructField("posted_at", StringType()),
    StructField("event_at", StringType()),
    StructField("operation", StringType()),
    StructField("source_version", LongType()),
    StructField("status", StringType())
])
```

### **Notebook cell 4 — Read the original source**

```python
df = (
    spark.read
    .schema(source_schema)
    .option("mode", "FAILFAST")
    .json(source)
)

df.printSchema()

df.show(5, truncate=False)
```

The schema is based on the inspected original M01 transaction format.

## **Laboratory 7 — Transform and reconcile the banking dataset**

### **Normalize timestamps and monetary values**

```python
from pyspark.sql import functions as F

spark.conf.set(
    "spark.sql.session.timeZone",
    "UTC"
)

transactions = (
    df.withColumn(
        "business_date",
        F.to_date(
            F.from_utc_timestamp(
                F.to_timestamp("posted_at"),
                "Asia/Singapore"
            )
        )
    )
    .withColumn(
        "amount_decimal",
        F.col("amount").cast("decimal(20,4)")
    )
)
```

### **Validate essential reconciliation fields**

```python
invalid = transactions.filter(
    F.col("transaction_id").isNull()
    | F.col("currency").isNull()
    | F.col("business_date").isNull()
    | F.col("amount_decimal").isNull()
    | (F.col("amount_decimal") < 0)
    | F.col("direction").isNull()
    | ~F.col("direction").isin("CREDIT", "DEBIT")
    | F.col("status").isNull()
    | (F.col("status") != "POSTED")
)

assert invalid.count() == 0
```

This introductory validation is intended for the original hash-verified snapshot fixtures.

For untrusted incoming datasets, additional checks are required, including strict source amount-scale validation, currency reference validation, unique transaction identity and CDC version handling.

### **Calculate signed amounts**

```python
transactions = transactions.withColumn(
    "signed_amount",

    F.when(
        F.col("direction") == "CREDIT",
        F.col("amount_decimal")
    ).otherwise(
        -F.col("amount_decimal")
    )
)
```

### **Execute distributed aggregation**

```python
reconciliation = (
    transactions
    .groupBy(
        "business_date",
        "currency"
    )
    .agg(
        F.count("*").alias("transaction_count"),

        F.sum("signed_amount").alias(
            "net_amount"
        )
    )
)

reconciliation.orderBy(
    "business_date",
    "currency"
).show(truncate=False)
```

Expected baseline result:

| Business date | Currency | Transaction count | Net amount |
| ------------- | -------- | ----------------- | ---------- |
| 2026-12-25    | SGD      | 25                | 115.0000   |
| 2026-12-25    | USD      | 25                | -140.0000  |
| 2026-12-26    | SGD      | 25                | 365.0000   |
| 2026-12-26    | USD      | 25                | -390.0000  |

## **Laboratory 8 — Inspect logical and physical execution plans**

Run:

```python
reconciliation.explain("extended")
```

This exposes available parsed, analyzed, optimized and physical plan information.

**Parsed logical plan**

Initial query representation

**Analyzed logical plan**

Resolved relations, columns and types

**Optimized logical plan**

Rewritten relational expressions

**Physical plan**

Selected execution operators

**Executed plan**

Runtime plan and adaptive decisions where available

For a more readable physical operator breakdown:

```python
reconciliation.explain("formatted")
```

An illustrative plan may resemble:

```plaintext
AdaptiveSparkPlan
+- HashAggregate
   +- Exchange hashpartitioning(...)
      +- HashAggregate
         +- Project
            +- Scan json
```

Actual operator names can differ depending on Spark version, Photon support, adaptive execution and runtime configuration.

### **Plan inspection guide**

| Operator          | What to investigate                |
| ----------------- | ---------------------------------- |
| Scan              | Source format and required columns |
| Project           | Decimal and timestamp expressions  |
| Filter            | Validation or business predicates  |
| HashAggregate     | Partial or final aggregation       |
| Exchange          | Partition redistribution           |
| Sort              | Requested ordering                 |
| AdaptiveSparkPlan | Runtime optimization decisions     |

Do not assume the illustrative plan is the plan your Databricks environment will produce.

## **Laboratory 9 — Verify partition independence in Spark**

```python
from decimal import Decimal

def result_map(frame):

    rows = frame.collect()

    return {
        (
            str(r["business_date"]),
            r["currency"]
        ): (
            r["transaction_count"],
            r["net_amount"]
        )
        for r in rows
    }


def aggregate(frame):

    return (
        frame.groupBy(
            "business_date",
            "currency"
        )
        .agg(
            F.count("*").alias(
                "transaction_count"
            ),

            F.sum("signed_amount").alias(
                "net_amount"
            )
        )
    )
```

Calculate a reference result:

```python
reference = result_map(
    aggregate(transactions)
)
```

For the golden baseline, compare it against the original independent controls:

```python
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

if dataset == "baseline":
    assert reference == expected
```

Execute several partition configurations:

```python
import time

for partitions in [1, 2, 4, 8, 16, 32]:

    start = time.perf_counter()

    repartitioned = transactions.repartition(
        partitions
    )

    actual = result_map(
        aggregate(repartitioned)
    )

    assert actual == reference

    print({
        "requested_partitions": partitions,
        "elapsed_seconds":
            time.perf_counter() - start,
        "status": "PASS"
    })
```

The partition counts are requested repartitioning configurations, not guaranteed final adaptive shuffle partition counts.

This laboratory also includes the cost of explicit repartitioning, so it should not be treated as a pure aggregation benchmark.

## **Laboratory 10 — Inspect actual partition distribution**

For traditional PySpark, where supported:

```python
print(df.rdd.getNumPartitions())
```

On Spark Connect and compatible serverless environments, use DataFrame expressions instead.

```python
distribution = (
    transactions
    .repartition(8)
    .withColumn(
        "partition_id",
        F.spark_partition_id()
    )
    .groupBy("partition_id")
    .count()
    .orderBy("partition_id")
)

distribution.show()
```

Investigate:

- Number of nonempty observed partitions.
- Record counts per partition.
- Maximum partition size.
- Minimum partition size.
- Distribution imbalance.

Empty partitions do not appear in this grouped output.

### **Partition skew ratio**

A simple diagnostic metric is:

\\[ SkewRatio= \frac{MaximumPartitionRows} {AveragePartitionRows} \\]

For partition counts of:

```plaintext
1000, 1000, 1000, 7000
```

The average is:

\\[ \frac{10000}{4}=2500 \\]

Therefore:

\\[ SkewRatio=\frac{7000}{2500}=2.8 \\]

A row-count skew ratio is only one indicator. Equal record counts can still have unequal processing costs.

## **Laboratory 11 — Compare repartition and coalesce**

```python
a = transactions.repartition(16)

b = a.coalesce(4)

c = a.repartition(4)
```

Inspect:

```python
b.explain("formatted")

c.explain("formatted")
```

| Operation         | General behavior                                                        |
| ----------------- | ----------------------------------------------------------------------- |
| `repartition(16)` | Redistributes data into requested partitions                            |
| `coalesce(4)`     | Reduces partitions without a full shuffle in the typical DataFrame case |
| `repartition(4)`  | Redistributes data into four partitions                                 |

`coalesce()` can reduce parallelism significantly if used too aggressively.

We will investigate partition sizing and redistribution strategies in greater depth in later lessons.

## **Laboratory 12 — Compare RDD aggregation with DataFrame aggregation**

**Traditional local PySpark only.** This example is not intended for Spark Connect or serverless environments without RDD support.

```python
rdd = spark.sparkContext.parallelize(
    [
        ("SGD", 1000000),
        ("USD", -500000),
        ("SGD", -300000),
        ("USD", 2000000)
    ],
    2
)

result = rdd.reduceByKey(
    lambda a, b: a + b
)

print(result.collect())
```

Expected, with order unspecified:

```plaintext
[('SGD', 700000), ('USD', 1500000)]
```

Using four-decimal scaled units:

```plaintext
SGD 70.0000
USD 150.0000
```

The `reduceByKey()` operation can perform map-side combining before redistribution.

Contrast with:

```python
rdd.groupByKey().mapValues(sum)
```

For this aggregation, grouping every value before summation is generally less efficient than combining values locally where possible.

## **Laboratory 13 — Cache and repeated actions**

On compatible traditional Spark compute:

```python
import time

prepared = transactions.filter(
    F.col("currency") == "SGD"
)
```

Without caching:

```python
for i in range(3):

    start = time.perf_counter()

    result = prepared.count()

    print(
        i,
        result,
        time.perf_counter() - start
    )
```

With caching:

```python
cached = prepared.cache()

cached.count()  # Materialization

for i in range(3):

    start = time.perf_counter()

    result = cached.count()

    print(
        i,
        result,
        time.perf_counter() - start
    )

cached.unpersist()
```

Record cache materialization separately from subsequent reads.

On Databricks serverless compute, check the supported caching capabilities before executing this experiment. Do not attempt to bypass runtime restrictions.

## **Laboratory 14 — Spark UI and query profile investigation**

After executing the banking aggregation, inspect the available execution diagnostics.

### **Databricks execution laboratory**

0/11

Upload original baseline and normal fixtures

Verify both original SHA-256 hashes

Read source using explicit schema

Validate exact golden baseline controls

Reconcile the normal workload

Inspect extended and formatted execution plans

Run all six partition configurations

Inspect partition distribution

Inspect available job and stage diagnostics

Compare cache behavior where supported

Record actual runtime and execution evidence

Cloud laboratories remain pending. This checklist is for recording your actual Databricks execution.

Capture the following metrics where available.

| Metric                     | Purpose                     |
| -------------------------- | --------------------------- |
| Number of jobs             | Execution coordination      |
| Number of stages           | Dependency structure        |
| Number of tasks            | Partition-level execution   |
| Task duration distribution | Skew and stragglers         |
| Input bytes                | Source scanning             |
| Shuffle read bytes         | Downstream redistribution   |
| Shuffle write bytes        | Upstream shuffle production |
| Memory spill               | Execution memory pressure   |
| Disk spill                 | Storage fallback            |
| Failed task attempts       | Reliability                 |
| Executor utilization       | Resource efficiency         |

These observations will become the foundation of our Spark performance engineering work.

# **11. Troubleshooting, anti-patterns and best practices**

## **11.1 Anti-pattern — Using Spark for every small computation**

Processing ten records with a distributed engine may be slower than ordinary Python because startup, planning and scheduling overhead dominate.

Our 100-row golden baseline is primarily a correctness fixture, not a scalability benchmark.

## **11.2 Anti-pattern — Collecting an entire large dataset**

Poor:

```python
all_transactions = transactions.collect()
```

Preferred:

```python
summary = (
    transactions
    .groupBy("currency")
    .agg(
        F.sum("signed_amount").alias("net")
    )
)

rows = summary.collect()
```

The second example collects a bounded aggregation result rather than all source records.

## **11.3 Anti-pattern — Excessive repartitioning**

Poor:

```python
df = df.repartition(100)

df = df.filter(F.col("status") == "POSTED")

df = df.repartition(200)

df = df.select("currency", "amount")

df = df.repartition(500)
```

Each explicit repartitioning operation may introduce unnecessary redistribution.

Prefer repartitioning only when justified by the workload and execution evidence.

## **11.4 Anti-pattern — Using one partition for large outputs**

```python
df.coalesce(1).write.parquet(output)
```

This can create a single-task bottleneck.

For small control reports, a single output partition may be acceptable.

For large Bronze or Silver datasets, it can severely restrict throughput.

## **11.5 Anti-pattern — Assuming DataFrame row order**

Distributed datasets do not guarantee a meaningful global row order unless explicitly requested.

```python
df.orderBy(
    "business_date",
    "currency"
)
```

Sorting can require additional distributed work.

For reconciliation equality, compare keyed results instead of relying on incidental output ordering.

## **11.6 Anti-pattern — Floating-point monetary aggregation**

Poor:

```python
df.withColumn(
    "amount",
    F.col("amount").cast("double")
)
```

Preferred for our fixed-scale fixture:

```python
df.withColumn(
    "amount",
    F.col("amount").cast("decimal(20,4)")
)
```

Precision, scale, rounding policy and overflow behavior must be defined explicitly.

## **11.7 Anti-pattern — Non-deterministic external effects**

Poor:

```python
rdd.foreach(send_payment)
```

A retried task can repeat the external operation.

Use properly designed transactional or idempotent interfaces for external business effects.

## **11.8 Anti-pattern — Caching every DataFrame**

Caching consumes resources that could otherwise support joins, aggregations and shuffle operations.

Cache only when reuse justifies the materialization and storage cost.

Release cached data when it is no longer needed:

```python
df.unpersist()
```

## **11.9 Anti-pattern — Confusing partition count with worker count**

A 200-partition DataFrame does not require 200 workers.

A four-worker cluster can process many more than four partitions over multiple scheduling waves.

## **11.10 Troubleshooting matrix**

| Symptom                    | Potential cause                              | Investigation                     |
| -------------------------- | -------------------------------------------- | --------------------------------- |
| Driver out of memory       | Large collection or local objects            | Driver/client memory              |
| Executor out of memory     | Large partitions or aggregation state        | Partition size and memory metrics |
| Slow final tasks           | Data or computational skew                   | Task duration distribution        |
| Excessive shuffle          | Unnecessary joins or repartitioning          | Physical plan exchanges           |
| Repeated computation       | Missing beneficial persistence               | Job and stage history             |
| Many tiny tasks            | Excessive partitions or small files          | Task overhead and input splits    |
| Few active executors       | Insufficient parallel work                   | Partition count                   |
| Shuffle fetch failure      | Lost or unavailable shuffle output           | Executor and shuffle diagnostics  |
| RDD API unsupported        | Spark Connect/serverless restrictions        | Execution environment             |
| Incorrect financial totals | Arithmetic, duplication or validation errors | M01 reference controls            |
| Inconsistent benchmark     | Cache, startup or workload differences       | Experimental methodology          |

## **11.11 Engineering decision guide**

| Requirement                        | Preferred starting approach                       |
| ---------------------------------- | ------------------------------------------------- |
| Structured banking transformations | DataFrames or Spark SQL                           |
| Exact financial reconciliation     | Decimal or scaled integer arithmetic              |
| Large grouped aggregation          | Partial aggregation with appropriate partitioning |
| Repeated expensive computation     | Evaluate persistence                              |
| Durable financial output           | Governed Delta table                              |
| Small result inspection            | Bounded `collect()`                               |
| Large result persistence           | Distributed write                                 |
| Failure recovery                   | Retry-safe computation and durable source         |
| Execution performance analysis     | Actual plans and runtime metrics                  |

# **12. Key takeaways, official references and progression**

## **12.1 Spark architecture consolidated**

Application

Complete distributed program

SparkSession

Structured programming interface

Logical plan

What computation is requested

Physical plan

How the computation will execute

Job

Submitted execution

Stage

Dependency-aware task grouping

Task

Partition-level computation

Executor

Execution process and resources

Partition

Logical subdivision of data

## **12.2 Fundamental engineering principles**

| Principle              | Engineering implication                          |
| ---------------------- | ------------------------------------------------ |
| Distributed computing  | Divide work and coordinate results               |
| Shared-nothing compute | Communication between processes has a cost       |
| Lazy evaluation        | Optimize computations before execution           |
| Partitions             | Determine available work granularity             |
| Narrow dependencies    | Enable pipelined computation                     |
| Wide dependencies      | Frequently require redistribution                |
| Shuffle                | Major distributed execution cost                 |
| Lineage                | Enables applicable recomputation                 |
| Fault tolerance        | Retries require safe business semantics          |
| Caching                | Trades resources for reduced recomputation       |
| DataFrames             | Expose structured computation to optimization    |
| Exact aggregation      | Preserve financial correctness across partitions |

## **12.3 Actual implementation report**

Lesson 13 — Local implementation evidence

# **Distributed reconciliation verified**

Source integrity

# **11/11**

Partition comparisons

# **12/12**

Recomputation comparisons

# **12/12**

Normal workload records

# **20,000**

Original M01 fixtures recovered from M02

Original Lesson 09 baseline oracle reused

Local multiprocessing implementation executed

Golden financial controls preserved

Normal workload partition independence verified

Logical partition recomputation verified

Live PySpark execution

Databricks serverless execution

Actual Spark execution plans

Actual Spark shuffle and executor metrics

## **12.4 Implementation decisions and limitations**

I reused the original M02 archive and its manifest verification and baseline reconciliation modules. I did not generate replacement banking datasets or change the original M01 financial controls.

The new simulation is standalone rather than a modification of the original M02 implementation.

Important distinctions:

| Component                                | Status                                               |
| ---------------------------------------- | ---------------------------------------------------- |
| Original fixture inspection              | Actually performed                                   |
| Manifest verification                    | Actually performed                                   |
| Python process-pool execution            | Actually performed                                   |
| Twelve partition comparisons             | Actually passed                                      |
| Twelve logical recomputation comparisons | Actually passed                                      |
| Physical worker failure injection        | Not performed                                        |
| Complete previous regression suite rerun | Not performed in Lesson 13                           |
| Apache Spark execution                   | Pending                                              |
| Databricks execution                     | Pending                                              |
| Spark physical plan diagrams             | Conceptual                                           |
| Normal workload timings                  | Actual local measurements, not controlled benchmarks |
| Production banking architecture          | Proposed                                             |

The complete master roadmap v2.0 was not independently recovered and verified for this lesson. Curriculum progression follows our established lesson sequence and the previous lesson context.

## **12.5 Implementation artifact**

Download Lesson 13 — Python Distributed Processing Simulation and Execution Results

The archive contains:

| File           | Purpose                                                      |
| -------------- | ------------------------------------------------------------ |
| `simulate.py`  | Multiprocessing, partitioning, aggregation and recomputation |
| `results.json` | Actual execution evidence                                    |

It intentionally depends on our existing M02 package rather than duplicating the original fixtures.

## **12.6 Apache Spark official references**

| Reference                                                                                                               | Subject                                   |
| ----------------------------------------------------------------------------------------------------------------------- | ----------------------------------------- |
| [Apache Spark documentation](https://spark.apache.org/docs/latest/?utm_source=chatgpt.com)                              | Core documentation                        |
| [Spark cluster mode overview](https://spark.apache.org/docs/latest/cluster-overview.html?utm_source=chatgpt.com)        | Driver, executor and cluster architecture |
| [RDD programming guide](https://spark.apache.org/docs/latest/rdd-programming-guide.html?utm_source=chatgpt.com)         | RDDs, dependencies and persistence        |
| [Spark SQL programming guide](https://spark.apache.org/docs/latest/sql-programming-guide.html?utm_source=chatgpt.com)   | DataFrames and Datasets                   |
| [Spark Connect overview](https://spark.apache.org/docs/latest/spark-connect-overview.html?utm_source=chatgpt.com)       | Client-server execution                   |
| [Spark tuning guide](https://spark.apache.org/docs/latest/tuning.html?utm_source=chatgpt.com)                           | Serialization, memory and performance     |
| [Spark job scheduling](https://spark.apache.org/docs/latest/job-scheduling.html?utm_source=chatgpt.com)                 | Resource and job scheduling               |
| [Spark monitoring](https://spark.apache.org/docs/latest/monitoring.html?utm_source=chatgpt.com)                         | Execution diagnostics                     |
| [Spark SQL performance tuning](https://spark.apache.org/docs/latest/sql-performance-tuning.html?utm_source=chatgpt.com) | Structured query optimization             |

## **12.7 Internal source-code investigation references**

These are useful starting points for studying Spark internals directly.

| Source component                                                                                                                                                          | Engineering responsibility    |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------- |
| [SparkContext.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/SparkContext.scala?utm_source=chatgpt.com)                          | Application execution context |
| [DAGScheduler.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/DAGScheduler.scala?utm_source=chatgpt.com)                | Stage scheduling              |
| [TaskSchedulerImpl.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/TaskSchedulerImpl.scala?utm_source=chatgpt.com)      | Task scheduling               |
| [RDD.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/rdd/RDD.scala?utm_source=chatgpt.com)                                        | RDD abstraction               |
| [Dependency.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/Dependency.scala?utm_source=chatgpt.com)                              | Dataset dependencies          |
| [Executor.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/executor/Executor.scala?utm_source=chatgpt.com)                         | Executor implementation       |
| [BlockManager.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/storage/BlockManager.scala?utm_source=chatgpt.com)                  | Distributed block storage     |
| [SortShuffleManager.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/shuffle/sort/SortShuffleManager.scala?utm_source=chatgpt.com) | Shuffle management            |

These are reference entry points rather than source files inspected during the current implementation. For detailed source investigation, use a release tag corresponding to the Spark version under study instead of assuming the development branch matches Databricks Runtime.

# **Curriculum progression**

Master roadmap lesson coverage

# **13 / 80**

# **16.25%**

Phase 01 — Data Engineering Foundations

M01 completed

Phase 02 — Databricks Platform Fundamentals

M02 local implementation complete; cloud acceptance pending

Phase 03 — Spark Architecture and Execution

Lesson 13 completed locally — phase in progress

Phase 04 — SQL and PySpark Transformations

Phase 05 — Delta Lake

Phase 06 — Medallion Architecture and Data Modeling

Phase 07 — Batch Data Ingestion

Phase 08 — Streaming Data Ingestion

Phase 09 — Pipeline Development and Orchestration

Phase 10 — Governance and Security

Phase 11 — Production Engineering and Deployment

Phase 12 — Certification Preparation

Progress measures curriculum coverage, not completion of every live cloud experiment.

# **Next lesson**

## **Lesson 14 — Spark Execution Internals: DAGs, Jobs, Stages, Tasks & Scheduling**

Lesson 13 established the distributed computing model.

Lesson 14 will investigate the execution scheduler in greater depth, moving from conceptual architecture into internal scheduling state, stage construction, task lifecycle, resource offers, task attempts and failure recovery.

Spark action

DAG Scheduler

Stage dependency graph

Task Scheduler and task sets

Executor 1

Executor 2

Executor 3

Next proposed focus: internal execution coordination.

## **Reusable Lesson 14 prompt**

Start Lesson 14 — Spark Execution Internals: DAGs, Jobs, Stages, Tasks & Scheduling.

Follow our Databricks Data Engineering Master Roadmap v2.0 and established 12-section learning standard. Continue Phase 03 — Spark Architecture and Execution.

Teach me in full technical detail, including Spark driver internals, DAGScheduler, TaskSchedulerImpl, SchedulerBackend, TaskSetManager, ActiveJob, ShuffleMapStage, ResultStage, stage dependency construction, job submission, task serialization, resource offers, executor registration, task launch, task lifecycle, task attempts, locality-aware scheduling, FIFO and FAIR scheduling, scheduler pools, dynamic allocation, speculative execution, task retries, executor failures, shuffle fetch failures, stage recomputation, SparkListener events and execution diagnostics.

Include internal architecture diagrams, sequence diagrams, scheduling mathematics, critical-path analysis, Apache Spark source-code investigation, SQL Server parallel execution comparisons, actual standalone Python DAG scheduler and task scheduling simulations, practical PySpark and Databricks Free Edition laboratories and enterprise banking scenarios.

Carry forward our actual M01 banking fixtures, Lesson 09 parameterized notebook, Lesson 11 governed banking hierarchy, M02 integration package and Lesson 13 distributed-processing implementation. Reuse the original 100-row baseline and 20,000-row normal workload. Include actual execution tests, partition-level failure simulations and exact financial reconciliation.

Distinguish actual implementation results from conceptual Spark architecture and pending Databricks experiments. No knowledge assessment.

&#x20;Copy Lesson 14 prompt

Start Lesson 14 — Spark Execution Internals: DAGs, Jobs, Stages, Tasks & Scheduling.

Follow our Databricks Data Engineering Master Roadmap v2.0 and established 12-section learning standard. Continue Phase 03 — Spark Architecture and Execution.

Teach me in full technical detail, including Spark driver internals, DAGScheduler, TaskSchedulerImpl, SchedulerBackend, TaskSetManager, ActiveJob, ShuffleMapStage, ResultStage, stage dependency construction, job submission, task serialization, resource offers, executor registration, task launch, task lifecycle, task attempts, locality-aware scheduling, FIFO and FAIR scheduling, scheduler pools, dynamic allocation, speculative execution, task retries, executor failures, shuffle fetch failures, stage recomputation, SparkListener events and execution diagnostics.

Include internal architecture diagrams, sequence diagrams, scheduling mathematics, critical-path analysis, Apache Spark source-code investigation, SQL Server parallel execution comparisons, actual standalone Python DAG scheduler and task scheduling simulations, practical PySpark and Databricks Free Edition laboratories and enterprise banking scenarios.

Carry forward our actual M01 banking fixtures, Lesson 09 parameterized notebook, Lesson 11 governed banking hierarchy, M02 integration package and Lesson 13 distributed-processing implementation. Reuse the original 100-row baseline and 20,000-row normal workload. Include actual execution tests, partition-level failure simulations and exact financial reconciliation.

Distinguish actual implementation results from conceptual Spark architecture and pending Databricks experiments. No knowledge assessment.

&#x20;Copy Lesson 14 prompt
