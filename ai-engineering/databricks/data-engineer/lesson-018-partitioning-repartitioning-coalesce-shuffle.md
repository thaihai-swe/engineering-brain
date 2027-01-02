# **Lesson 18 — Spark Execution Performance Engineering & Milestone M03**

## **Phase 03 — Spark Architecture and Execution**

Performance engineering is the discipline of understanding, measuring, diagnosing and improving the execution of a system while preserving its correctness.

In Spark, performance engineering requires considerably more than adjusting executor memory, increasing the number of partitions or enabling caching. It requires understanding the entire execution lifecycle, from logical query compilation to distributed physical execution, resource consumption, failure recovery and result production.

This lesson consolidates Lessons 13–17 into a unified engineering methodology and establishes the completion criteria for **Milestone M03 — Spark Architecture and Execution Analysis**.

Our banking workload will remain the foundation for financial correctness and reproducible performance experiments.

# **1. Learning objectives and prerequisites**

## **1.1 Learning objectives**

| Engineering domain      | Technical coverage                                        |
| ----------------------- | --------------------------------------------------------- |
| Distributed execution   | Drivers, executors, jobs, stages, tasks and attempts      |
| Scheduling              | Critical paths, task concurrency, retries and speculation |
| Data distribution       | Partition sizing, shuffle, skew and data locality         |
| Memory engineering      | Execution memory, storage memory, caching and spill       |
| Query optimization      | Catalyst, statistics, cardinality and physical planning   |
| CPU optimization        | Tungsten, WholeStageCodegen and Photon                    |
| Runtime optimization    | Adaptive Query Execution                                  |
| Observability           | Spark UI, SparkListener, event logs and History Server    |
| Performance mathematics | Percentiles, utilization, amplification and cost models   |
| Diagnostics             | Execution-plan forensics and bottleneck identification    |
| Implementation          | Python instrumentation, profiling and diagnostic tooling  |
| Financial correctness   | Exact reconciliation and failure recovery                 |

## **1.2 Consolidation of Lessons 13–17**

## **13**

**Distributed computing**

Applications, drivers, executors, partitions and lineage

## **14**

**Execution scheduling**

DAGs, stages, task attempts and failure recovery

## **15**

**Partitioning and shuffle**

Data distribution, indexed shuffle, skew and network transfer

## **16**

**Memory management**

Allocation, eviction, serialization and external spill

## **17**

**Catalyst and query planning**

Logical optimization, physical planning and adaptive execution

## **18**

**Performance engineering**

Measurement, diagnosis, optimization and integrated validation

Each subsystem contributes to overall execution performance.

A query can have an excellent logical plan but suffer from poor data distribution. A well-partitioned workload can suffer from memory pressure. A workload with sufficient memory can still be slow because of excessive scheduling overhead or inefficient expression evaluation.

Performance engineering connects these subsystems rather than optimizing them independently.

## **1.3 Certification relevance**

This lesson supports Databricks Data Engineer Associate topics involving Spark SQL, DataFrame transformations, compute resources and data-processing pipelines.

However, Spark internals, execution forensics and quantitative performance engineering extend considerably beyond associate-level certification requirements.

# **2. Spark performance engineering fundamentals**

## **2.1 Performance dimensions**

Performance is multidimensional.

| Dimension      | Measurement                                          |
| -------------- | ---------------------------------------------------- |
| Latency        | Time required to complete a query                    |
| Throughput     | Rows, bytes or queries processed per second          |
| Scalability    | Performance change as workload or resources increase |
| Efficiency     | Useful work relative to resources consumed           |
| Reliability    | Successful execution despite failures                |
| Predictability | Variability across equivalent executions             |
| Cost           | Compute, storage and network expenditure             |
| Correctness    | Preservation of required query semantics             |

For enterprise banking systems, correctness is a non-negotiable constraint.

\\[ \min C(P) \\]

Subject to:

\\[ Result(P)=Result(P\_{\text{reference}}) \\]

\\[ T(P)\leq SLA \\]

Where:

- \\(P\\) is an execution plan.
- \\(C(P)\\) is its execution cost.
- \\(T(P)\\) is its completion time.
- \\(Result(P)\\) is its observable result.

A faster financial reconciliation that loses transactions, duplicates amounts or incorrectly combines currencies is not an optimization.

## **2.2 Latency versus throughput**

Suppose a Spark job processes 120 million transactions in 240 seconds.

\\[ Throughput=\frac{120,000,000}{240} \\]

\\[ =500,000\ rows/s \\]

After optimization, the same workload completes in 150 seconds.

\\[ Throughput\_{\text{new}}=800,000\ rows/s \\]

The speedup is:

\\[ S=\frac{240}{150}=1.6 \\]

The latency reduction is:

\\[ 1-\frac{150}{240}=37.5\\% \\]

Throughput increased by 60%, while latency decreased by 37.5%.

These are different measurements of the same improvement.

## **2.3 Strong and weak scaling**

**Strong scaling** increases resources while holding the workload constant.

**Weak scaling** increases workload and resources proportionally.

Ideal strong scalingIllustrative actual scaling

0918273612481632

Illustrative scaling model, not a measured Spark benchmark.

Parallel efficiency is:

\\[ E_p=\frac{S_p}{p} \\]

For a speedup of 8 using 16 cores:

\\[ E\_{16}=\frac{8}{16}=50\\% \\]

Additional resources may produce diminishing returns because of scheduling, serialization, network transfer, skew and sequential work.

## **2.4 Amdahl's law**

If fraction \\(f\\) of a workload is inherently sequential:

\\[ S(p)=\frac{1}{f+\frac{1-f}{p}} \\]

### **Parallel execution speedup calculator**

Sequential workload fraction

5%

Parallel processing slots

16

Theoretical speedup

# **9.14×**

Parallel efficiency

# **57.1%**

Maximum possible speedup

# **20.0×**

Normalized execution time

# **10.94%**

Theoretical model excluding additional distributed coordination overhead.

Spark workloads rarely achieve ideal linear scaling indefinitely.

## **2.5 Work amplification**

Work amplification measures how much unnecessary processing occurs relative to useful work.

Read amplification:

\\[ A\_{\text{read}}=\frac{Bytes\_{\text{read}}}{Bytes\_{\text{required}}} \\]

Shuffle amplification:

\\[ A\_{\text{shuffle}}=\frac{Bytes\_{\text{shuffled}}}{Bytes\_{\text{useful input}}} \\]

Retry amplification:

\\[ A\_{\text{retry}}=\frac{Total\ task\ attempts}{Successful\ logical\ tasks} \\]

If 1,000 logical tasks require 1,040 attempts:

\\[ A\_{\text{retry}}=1.04 \\]

There is 4% attempt-count amplification. Actual resource amplification depends on how much work the failed or speculative attempts performed.

# **3. Problem statement — Diagnosing a slow banking workload**

Consider an illustrative daily banking settlement pipeline with the following requirements.

| Property           | Requirement                               |
| ------------------ | ----------------------------------------- |
| Daily transactions | 200 million                               |
| Source data        | 48 GB                                     |
| Settlement window  | 30 minutes                                |
| Monetary precision | Exact decimal arithmetic                  |
| Reconciliation     | Every business date and currency          |
| Recovery           | Retry without duplicate financial effects |

The pipeline performs source scanning, validation, dimension joins, currency conversion, aggregation and publication.

Suppose the pipeline takes 42 minutes and violates its settlement SLA.

Potential explanations include excessive file scanning, inefficient joins, poor cardinality estimates, insufficient parallelism, excessive small tasks, skewed partitions, shuffle fetch delays, memory spills, garbage collection, executor failures or slow output commits.

Increasing compute capacity without identifying the bottleneck can increase cost without solving the underlying problem.

## **3.1 Performance investigation methodology**

The correct engineering sequence is:

1. Establish the expected financial result and workload identity.
2. Capture a reproducible baseline.
3. Inspect logical and physical execution plans.
4. Locate the expensive jobs, stages and operators.
5. Identify the dominant resource constraint.
6. Form a specific optimization hypothesis.
7. Change one controlled variable where possible.
8. Measure execution work and completion time.
9. Reconcile results against independent controls.
10. Preserve evidence and check for regressions.

## **3.2 Performance engineering hierarchy**

| Priority | Optimization target                             |
| -------- | ----------------------------------------------- |
| P0       | Eliminate incorrect or unnecessary computation  |
| P1       | Reduce source data scanning                     |
| P2       | Reduce intermediate data volume                 |
| P3       | Reduce unnecessary shuffle and sorting          |
| P4       | Correct data skew and partition sizing          |
| P5       | Improve memory utilization and spill behavior   |
| P6       | Reduce CPU and serialization overhead           |
| P7       | Adjust compute capacity and resource allocation |

This is a diagnostic priority framework, not an absolute ordering for every workload.

Eliminating 90% of unnecessary input work is generally preferable to provisioning ten times more resources to process it.

# **4. Integrated Spark execution architecture**

## **4.1 End-to-end execution architecture**

Conventional Apache Spark architecture. Databricks serverless compute and Photon introduce platform-specific execution components.

The execution architecture can be divided into five cooperating subsystems.

| Subsystem              | Main responsibility                                    |
| ---------------------- | ------------------------------------------------------ |
| Query compilation      | Resolve and optimize declarative operations            |
| Distributed scheduling | Convert execution dependencies into runnable tasks     |
| Resource management    | Allocate compute, memory and storage resources         |
| Physical execution     | Scan, filter, join, sort, aggregate and exchange data  |
| Observability          | Capture execution events, metrics and diagnostic state |

## **4.2 Jobs, stages, tasks and attempts**

Consider the following banking query:

```python
result = (
    transactions
    .filter("status = 'POSTED'")
    .groupBy("business_date", "currency")
    .sum("signed_amount")
)

result.collect()
```

A conventional execution might contain:

```plaintext
SQL execution
│
├── Job 0
│   ├── Shuffle map stage
│   │   ├── Task partition 0
│   │   ├── Task partition 1
│   │   └── Task partition 2
│   │
│   └── Result stage
│       ├── Task partition 0
│       └── Task partition 1
│
└── Additional jobs where required by AQE,
    broadcast materialization or other operations
```

A SQL execution is not necessarily equivalent to one Spark job.

Likewise, a physical operator is not necessarily equivalent to one stage. Multiple narrow operations can execute together inside the same task.

### **Execution identity**

| Identity            | Purpose                                     |
| ------------------- | ------------------------------------------- |
| Application ID      | Identifies a Spark application              |
| SQL execution ID    | Correlates structured query execution       |
| Job ID              | Identifies a submitted Spark job            |
| Stage ID            | Identifies a stage                          |
| Stage attempt ID    | Distinguishes repeated stage execution      |
| Partition index     | Identifies logical work within a stage      |
| Task ID             | Identifies a particular task execution      |
| Task attempt number | Distinguishes attempts of logical task work |
| Executor ID         | Identifies the executing resource           |

A performance-analysis system must preserve these distinctions. Grouping only by partition index can accidentally combine unrelated tasks.

## **4.3 Execution sequence**

UI and Event LogListenerBusExecutorTaskSchedulerDAGSchedulerQueryExecutionUI and Event LogListenerBusExecutorTaskSchedulerDAGSchedulerQueryExecutionSubmit distributed computationJob and stage submittedSubmit TaskSetLaunch task attemptMetrics and task updatesTask result or failureTask completionStage and job completionDeliver execution eventsExecution result

This is a simplified sequence. Actual event ordering involves asynchronous communication, scheduler event loops and listener queues.

## **4.4 Narrow versus wide execution**

```plaintext
NARROW PIPELINE

Partition 0 → Scan → Filter → Project
Partition 1 → Scan → Filter → Project
Partition 2 → Scan → Filter → Project

WIDE DEPENDENCY

Map partitions             Reduce partitions

P0 ──────────────────────── R0
   ├─────────────────────── R1
   └─────────────────────── R2

P1 ──────────────────────── R0
   ├─────────────────────── R1
   └─────────────────────── R2
```

Narrow operations can usually be pipelined without redistributing the entire dataset.

Wide dependencies require data from multiple upstream partitions. They frequently introduce shuffle materialization and stage boundaries.

Performance implications of wide dependencies include network transfer, serialization, disk writes, fetch waits, partition imbalance and additional scheduling overhead.

## **4.5 Task retries and speculative execution**

A logical task can have multiple execution attempts.

Accepted attempt

Failed attempt

Superseded attempt

Speculative execution can help when an individual task is unusually slow relative to comparable tasks.

It is less effective when the underlying cause is deterministic data skew. A duplicate attempt processing the same oversized partition may encounter the same problem.

For banking pipelines, external side effects must be idempotent or protected by a suitable transactional commit protocol. Task retries do not automatically provide exactly-once semantics for arbitrary external writes.

# **5. Spark UI internals, SparkListener and event logs**

## **5.1 Spark UI architecture**

The Spark UI is a presentation layer over execution state and metrics collected during application execution.

Important components include:

| Component              | Responsibility                                       |
| ---------------------- | ---------------------------------------------------- |
| `SparkListener`        | Listener callbacks for application execution events  |
| `LiveListenerBus`      | Asynchronous delivery of listener events             |
| `AppStatusListener`    | Maintains application execution status               |
| `AppStatusStore`       | Exposes stored execution information                 |
| `SQLAppStatusListener` | Tracks structured query execution information        |
| `SQLAppStatusStore`    | Exposes SQL execution status and metrics             |
| `EventLoggingListener` | Persists supported execution events                  |
| `ReplayListenerBus`    | Replays previously recorded events                   |
| `FsHistoryProvider`    | Discovers and processes filesystem-backed event logs |
| `HistoryServer`        | Presents historical application information          |

Listener processing is not cost-free. Excessive event volume, slow custom listeners and large application histories can introduce driver overhead and observability delays.

## **5.2 Spark UI navigation**

**Spark application — diagnostic navigation**

Jobs

Stages

Storage

Environment

Executors

SQL / DataFrame

Illustrative navigation structure, not a live Spark UI screenshot.

| Tab         | Primary diagnostic purpose               |
| ----------- | ---------------------------------------- |
| Jobs        | Job duration and stage dependencies      |
| Stages      | Task distributions, shuffle and spill    |
| Storage     | Persisted datasets and cached blocks     |
| Environment | Runtime configuration and classpath      |
| Executors   | Resource usage, task failures and GC     |
| SQL         | Physical operators and execution metrics |

A practical investigation generally starts with the SQL execution or job that violates the SLA, then moves to its expensive stages and individual tasks.

## **5.3 SparkListener events**

Representative events include:

```plaintext
SparkListenerApplicationStart
SparkListenerApplicationEnd

SparkListenerJobStart
SparkListenerJobEnd

SparkListenerStageSubmitted
SparkListenerStageCompleted

SparkListenerTaskStart
SparkListenerTaskEnd

SparkListenerExecutorAdded
SparkListenerExecutorRemoved
SparkListenerExecutorMetricsUpdate

SparkListenerBlockUpdated
SparkListenerEnvironmentUpdate
```

Spark SQL also produces SQL-specific listener events for execution lifecycle, adaptive plan updates and driver-side accumulator updates.

These events allow external tooling to reconstruct substantial portions of application execution.

## **5.4 Custom Scala listener**

A conventional JVM-based Spark application can register a listener.

```scala
import org.apache.spark.scheduler._

class BankingPerformanceListener extends SparkListener {

  override def onTaskEnd(
      event: SparkListenerTaskEnd
  ): Unit = {

    val info = event.taskInfo
    val metrics = event.taskMetrics

    if (metrics != null) {
      val record = Map(
        "stageId" -> event.stageId,
        "stageAttempt" -> event.stageAttemptId,
        "taskId" -> info.taskId,
        "partitionIndex" -> info.index,
        "attempt" -> info.attemptNumber,
        "executorId" -> info.executorId,
        "durationMs" -> info.duration,
        "executorRunTimeMs" -> metrics.executorRunTime,
        "executorCpuTimeNs" -> metrics.executorCpuTime,
        "jvmGcTimeMs" -> metrics.jvmGCTime,
        "diskSpillBytes" -> metrics.diskBytesSpilled,
        "memorySpillBytes" -> metrics.memoryBytesSpilled
      )

      println(record)
    }
  }
}
```

Registration:

```scala
spark.sparkContext.addSparkListener(
  new BankingPerformanceListener()
)
```

This is a prepared example for conventional Spark. Arbitrary JVM listener registration may not be available in Databricks Free Edition or Spark Connect environments.

Production listeners should avoid synchronous remote calls, large payloads and expensive processing on listener threads.

## **5.5 Event logs**

Spark event logs persist execution events so that application activity can be inspected after the original driver has terminated.

An illustrative task-end record is:

```json
{
  "Event": "SparkListenerTaskEnd",
  "Stage ID": 4,
  "Stage Attempt ID": 0,
  "Task Type": "ShuffleMapTask",
  "Task Info": {
    "Task ID": 125,
    "Index": 7,
    "Attempt": 0,
    "Executor ID": "3"
  },
  "Task Metrics": {
    "Executor Run Time": 1820,
    "Executor CPU Time": 1250000000,
    "JVM GC Time": 120,
    "Memory Bytes Spilled": 16777216,
    "Disk Bytes Spilled": 8388608
  }
}
```

This is a simplified illustrative record, not an event captured from our banking workload.

Typical upstream configuration:

```properties
spark.eventLog.enabled=true
spark.eventLog.dir=file:///var/log/spark/events
spark.eventLog.compress=true
```

These settings normally need to be established before the SparkContext starts.

For distributed deployments, the event log directory must be accessible to the application and the History Server through an appropriate shared filesystem.

## **5.6 Spark History Server**

```plaintext
Running Spark application
          │
          ▼
EventLoggingListener
          │
          ▼
Persistent event logs
          │
          ▼
History Server
          │
          ▼
Replay and reconstruct application state
          │
          ▼
Historical jobs, stages, tasks and SQL UI
```

Conventional configuration:

```properties
spark.history.fs.logDirectory=file:///var/log/spark/events
```

The History Server reconstructs historical execution information. It does not re-execute the original financial workload.

Operational considerations include event-log retention, compression, rolling logs, storage access, application discovery and sensitive metadata exposure.

SQL text, table names, configuration values and execution metadata can contain sensitive information. Banking environments must apply access control and retention policies to these artifacts.

## **5.7 SQL execution metrics**

SQL physical operators can maintain metrics through `SQLMetric` accumulators.

Examples include:

| Operator           | Representative metrics                     |
| ------------------ | ------------------------------------------ |
| Scan               | Output rows, files read, scan time         |
| Filter             | Output rows                                |
| Hash aggregate     | Output rows, aggregation time, spill size  |
| Sort               | Sort time, peak memory, spill size         |
| Shuffle exchange   | Shuffle records and bytes written          |
| Shuffle reader     | Bytes read, fetch wait, partition counts   |
| Broadcast exchange | Data size, collection and broadcast time   |
| Join               | Output rows and algorithm-specific metrics |

Metric availability and interpretation depend on the operator, Spark version and execution engine.

An operator's output row count is especially valuable for detecting unexpected join expansion.

For example:

\\[ JoinAmplification=\frac{JoinOutputRows}{FactInputRows} \\]

For a banking dimension join that should preserve fact cardinality, an amplification of 1.08 indicates an unexpected 8% expansion that must be investigated before publication.

# **6. Execution metrics, performance mathematics and cost models**

## **6.1 Task metric reference**

| Metric                    | Typical unit | Interpretation                                   |
| ------------------------- | ------------ | ------------------------------------------------ |
| Task duration             | ms           | Launch-to-finish elapsed time                    |
| Executor deserialize time | ms           | Task deserialization overhead                    |
| Executor run time         | ms           | Executor task execution elapsed time             |
| Executor CPU time         | ns           | CPU time attributed to the task execution thread |
| JVM GC time               | ms           | GC time observed during task execution           |
| Result serialization time | ms           | Serialization of task result                     |
| Result size               | bytes        | Serialized task result size                      |
| Input bytes read          | bytes        | Recorded source input                            |
| Input records read        | records      | Recorded source records                          |
| Output bytes written      | bytes        | Recorded output                                  |
| Shuffle read bytes        | bytes        | Shuffle data fetched or read                     |
| Shuffle fetch wait        | ms           | Time blocked waiting for shuffle input           |
| Shuffle write time        | ns           | Recorded shuffle-write time                      |
| Peak execution memory     | bytes        | Task execution-memory metric                     |
| Memory bytes spilled      | bytes        | Recorded in-memory representation spilled        |
| Disk bytes spilled        | bytes        | Recorded spill data written to disk              |

A task's peak execution memory is not the same as the executor's total JVM heap usage or process resident memory.

## **6.2 Task-duration distributions**

Averages can conceal severe stragglers.

Consider 100 tasks:

- 90 tasks complete in 2 seconds.
- 5 tasks complete in 4 seconds.
- 4 tasks complete in 8 seconds.
- 1 task completes in 30 seconds.

Using the nearest-rank percentile definition:

\\[ rank(p)=\lceil pN\rceil \\]

02550751002 s4 s8 s30 s

p50

# **2 s**

p95

# **4 s**

p99

# **8 s**

Maximum

# **30 s**

Mean task duration:

\\[ \frac{90(2)+5(4)+4(8)+30}{100} =2.62\ seconds \\]

The mean is only 2.62 seconds, but the slowest task requires 30 seconds.

Useful tail ratios include:

\\[ R\_{95}=\frac{p95}{p50}=2 \\]

\\[ R\_{\max}=\frac{\max}{p50}=15 \\]

High tail ratios are signals for investigation, not proof of data skew.

## **6.3 Percentile implementation**

```python
import math

def percentile(values, q):
    if not values:
        raise ValueError("Empty sample")

    if not 0 <= q <= 1:
        raise ValueError("Invalid percentile")

    ordered = sorted(values)

    rank = max(1, math.ceil(q * len(ordered)))

    return ordered[rank - 1]
```

Different systems use different percentile interpolation methods. Always document the method when comparing results.

For four tasks, nearest-rank p95 and p99 both equal the maximum. Small task samples cannot provide stable estimates of extreme tails.

## **6.4 Executor CPU utilization**

Two useful measurements must be distinguished.

**Task CPU-to-runtime ratio:**

\\[ U\_{\text{task}}= \frac{\sum CPUTime\_{\text{task}}} {\sum ExecutorRunTime\_{\text{task}}} \\]

**Capacity-normalized utilization estimate:**

\\[ U\_{\text{capacity}}= \frac{\sum CPUTime\_{\text{task}}} {\sum_e C_eT_e} \\]

Where \\(C_e\\) represents executor cores and \\(T_e\\) represents their observation intervals.

For example, suppose eight executor cores are available for 100 seconds, and recorded task CPU time totals 480 CPU-seconds.

\\[ U\_{\text{capacity}}=\frac{480}{800}=60\\% \\]

This is task-attributed CPU utilization, not necessarily total host CPU utilization. JVM background threads, Python workers, native execution and other processes may consume additional CPU.

## **6.5 Garbage collection analysis**

A task-level GC ratio can be expressed as:

\\[ R\_{\text{GC}}= \frac{JVMGCTime}{ExecutorRunTime} \\]

For a task with 20 seconds of executor runtime and 4 seconds of observed GC time:

\\[ R\_{\text{GC}}=20\\% \\]

Potential causes include excessive object allocation, large cached object graphs, serialization overhead and heap pressure.

However, JVM GC is process-wide. Concurrent tasks can observe overlapping GC intervals. Summing their GC times does not necessarily yield the executor's actual total GC pause duration.

## **6.6 Scheduler delay**

The Spark UI derives scheduler delay approximately by subtracting recorded execution and transfer components from task duration.

\\[ T\_{\text{delay}}\approx T\_{\text{duration}} -T\_{\text{deserialize}} -T\_{\text{run}} -T\_{\text{serialize}} -T\_{\text{getting result}} \\]

For example:

| Component                | Duration |
| ------------------------ | -------- |
| Total task duration      | 2,500 ms |
| Executor deserialization | 100 ms   |
| Executor runtime         | 1,800 ms |
| Result serialization     | 50 ms    |
| Getting result           | 150 ms   |
| Derived scheduler delay  | 400 ms   |

This is not necessarily the time a task spent waiting for an available execution slot before launch.

The exact UI calculation depends on the Spark implementation and available task timing fields.

## **6.7 Shuffle fetch wait**

\\[ R\_{\text{fetch}}= \frac{ShuffleFetchWaitTime}{ExecutorRunTime} \\]

If a reduce task runs for 10 seconds and spends 6 seconds blocked waiting for shuffle input:

\\[ R\_{\text{fetch}}=60\\% \\]

Potential explanations include network congestion, slow shuffle storage, large remote blocks, unavailable executors or insufficient fetch concurrency.

Fetch wait is a component of execution time. It must not simply be added to executor runtime when constructing a total latency estimate.

## **6.8 Spill analysis**

Memory spill and disk spill measure different representations.

Suppose a task reports:

```plaintext
Memory bytes spilled:  4 GiB
Disk bytes spilled:    1 GiB
```

The ratio is:

\\[ R=\frac{4}{1}=4 \\]

The difference may reflect serialization, compression or representation changes. It should not automatically be interpreted as a measured compression ratio.

Spill is a mechanism for completing workloads whose working state cannot remain entirely in memory.

The performance concern is excessive spill, repeated merging or resource contention—not the mere existence of spill.

## **6.9 Partition sizing**

A first-order partition count estimate is:

\\[ P=\left\lceil\frac{B}{B\_{\text{target}}}\right\rceil \\]

For 120 GiB of input and a target partition size of 128 MiB:

\\[ P=\frac{120\times1024}{128}=960 \\]

With 64 concurrent task slots:

\\[ Waves=\left\lceil\frac{960}{64}\right\rceil=15 \\]

Input partitions, shuffle partitions and output file counts are distinct concepts. A target size appropriate for file scanning may be inappropriate for a memory-intensive join.

### **Partition sizing calculator**

Data volume

120 GiB

Target partition size

64 MiB

128 MiB

256 MiB

512 MiB

Concurrent task slots64

Estimated partitions

# **960**

Minimum task waves

# **15**

First-order sizing estimate. File splitting, compression, skew, AQE and memory requirements can change the appropriate partition count.

## **6.10 Skew metrics**

Common measures include:

\\[ Skew\_{\max/\text{mean}}= \frac{\max(B_i)}{\operatorname{mean}(B_i)} \\]

\\[ Skew\_{\max/\text{median}}= \frac{\max(B_i)}{\operatorname{median}(B_i)} \\]

\\[ CV=\frac{\sigma}{\mu} \\]

The coefficient of variation measures relative dispersion.

Skew should be measured using multiple dimensions: source rows, bytes, intermediate records, aggregation-state size and task duration.

A partition containing many original rows may still produce a small shuffle block after map-side aggregation.

## **6.11 Critical-path analysis**

For a stage DAG:

\\[ CP(v)=d(v)+\max\_{u\in Parents(v)}CP(u) \\]

The theoretical critical path is:

\\[ \max(12,5)+20+8=40\ seconds \\]

Reducing the dimension stage from 5 seconds to 2 seconds does not shorten this idealized critical path.

Reducing the join from 20 seconds to 10 seconds reduces it to 30 seconds.

Real Spark execution can have additional resource dependencies, scheduling gaps and adaptive stages. The DAG longest path is therefore a useful model, not always an exact reconstruction of application wall-clock time.

## **6.12 Execution cost model**

A first-order distributed performance model is:

\\[ T\approx T\_{\text{planning}}+ T\_{\text{scheduling}}+ T\_{\text{critical execution}}+ T\_{\text{commit}} \\]

Within an execution stage:

\\[ T\_{\text{task}}\approx T\_{\text{CPU}}+ T\_{\text{blocking I/O}}+ T\_{\text{blocking network}}+ T\_{\text{other overhead}} \\]

Avoid double-counting overlapping components.

A lower bound for a stage with \\(p\\) identical execution slots is:

\\[ T\_{\text{stage}}\geq \max\left( \frac{\sum_i t_i}{p}, \max_i t_i \right) \\]

The first term represents total work. The second represents the longest indivisible task.

This explains why adding more executors may not solve a single oversized partition.

# **7. Spark execution-plan forensics and optimization techniques**

## **7.1 Complete execution-plan investigation**

Consider the following banking reconciliation query:

```sql
SELECT
    t.business_date,
    t.currency,
    COUNT(*) AS transaction_count,
    SUM(t.signed_amount) AS net_amount
FROM workspace.banking_silver.transactions t
JOIN workspace.banking_silver.accounts a
    ON t.account_id = a.account_id
WHERE t.status = 'POSTED'
    AND a.account_status = 'ACTIVE'
GROUP BY
    t.business_date,
    t.currency;
```

The `accounts` table in this example represents a proposed governed dimension table. Its existence must be verified before executing the query.

A conventional physical plan could resemble:

```plaintext
AdaptiveSparkPlan
+- HashAggregate
   +- Exchange hashpartitioning(business_date, currency)
      +- HashAggregate (partial)
         +- SortMergeJoin (account_id)
            :- Sort (account_id)
            :  +- Exchange hashpartitioning(account_id)
            :     +- Filter (status = POSTED)
            :        +- Scan transactions
            |
            +- Sort (account_id)
               +- Exchange hashpartitioning(account_id)
                  +- Filter (account_status = ACTIVE)
                     +- Scan accounts
```

This plan contains three potential shuffle exchanges.

The performance investigation should answer:

| Operator          | Investigation                                   |
| ----------------- | ----------------------------------------------- |
| Transaction scan  | Are unnecessary files and columns being read?   |
| Account scan      | Are dimension filters applied early?            |
| Filters           | How many rows are eliminated?                   |
| Exchanges         | How much data is shuffled?                      |
| Sorts             | Are they spilling to disk?                      |
| Join              | Is the selected algorithm appropriate?          |
| Partial aggregate | How much data reduction occurs before shuffle?  |
| Final aggregate   | Is the grouping distribution balanced?          |
| AQE               | Did runtime statistics change the initial plan? |

## **7.2 Physical plan improvement**

If the filtered account dimension is sufficiently small and broadcast-compatible, a different plan might be selected.

**Sort-merge join**

Both join inputs may require redistribution and sorting.

**Broadcast hash join**

Potentially avoids fact-side join shuffle and sorting.

Broadcasting is not universally better. The build relation must fit within applicable broadcast and memory constraints, and the join semantics must support the selected strategy.

## **7.3 Cardinality estimation forensics**

Suppose the optimizer estimates:

```plaintext
Filtered dimension: 100,000 rows
Estimated row width: 64 bytes
```

Estimated size:

\\[ 100,000\times64=6.4\ MB \\]

Actual dimension:

```plaintext
Actual rows: 2,000,000
Actual row width: 96 bytes
```

Actual logical size:

\\[ 2,000,000\times96=192\ MB \\]

Size estimation error:

\\[ \frac{192}{6.4}=30 \\]

A relation estimated at 6.4 MB may actually require 192 MB before accounting for hash-table overhead.

Potential consequences include an inappropriate broadcast decision, executor memory pressure, increased network transfer and broadcast timeout.

A useful symmetric cardinality error measure is Q-error:

\\[ Q=\max\left( \frac{N\_{\text{actual}}}{N\_{\text{estimated}}}, \frac{N\_{\text{estimated}}}{N\_{\text{actual}}} \right) \\]

For positive cardinalities, Q-error is always at least one. Zero-cardinality cases require an explicit handling convention.

## **7.4 Join strategy decision matrix**

| Strategy                   | Main benefit                               | Principal risk                    |
| -------------------------- | ------------------------------------------ | --------------------------------- |
| Broadcast hash join        | Avoids repartitioning large streamed input | Build-side memory pressure        |
| Shuffled hash join         | Avoids sorting eligible inputs             | Large per-partition hash tables   |
| Sort-merge join            | Suitable for large equality joins          | Shuffle and sorting cost          |
| Broadcast nested-loop join | Supports certain non-equality conditions   | Pairwise comparison amplification |
| Cartesian product          | Implements necessary cross products        | Extreme cardinality growth        |

Join selection should be based on measured relation sizes, join semantics, available memory, distribution and runtime behavior.

## **7.5 Partition optimization**

Increasing partitions reduces average partition size but increases task-management overhead.

Consider the illustrative model:

\\[ T(P)\approx \frac{W}{\min(P,C)} + \left\lceil\frac{P}{C}\right\rceil h + T\_{\text{spill}}(P) + T\_{\text{skew}}(P) \\]

Where:

- \\(W\\) is total parallelizable work.
- \\(P\\) is partition count.
- \\(C\\) is available execution slots.
- \\(h\\) is per-wave task overhead.

0 s50 s100 s150 s200 s81632641282565121024

Illustrative trade-off between parallelism, memory pressure and scheduling overhead. The optimum is workload-dependent.

There is no universally optimal value for `spark.sql.shuffle.partitions`.

## **7.6 Data skew optimization**

Suppose a transaction dataset has one hot account containing 40% of all transactions.

Hash partitioning by account ID sends that account's records to one logical destination partition.

**Before salting**

P0

40%

P1

9%

P2

8%

P3

9%

P4

8%

P5

8%

P6

9%

P7

9%

**After idealized hot-key distribution**

P0

13%

P1

12%

P2

13%

P3

12%

P4

12%

P5

13%

P6

12%

P7

13%

Illustrative distribution. Actual salted keys can collide and may require additional aggregation or dimension replication.

For decomposable aggregations, salting can distribute hot-key work.

```python
from pyspark.sql import functions as F

salted = transactions.withColumn(
    "salt",
    F.when(
        F.col("account_id") == "HOT_ACCOUNT",
        F.pmod(F.xxhash64("transaction_id"), F.lit(16))
    ).otherwise(F.lit(0))
)

partial = (
    salted
    .groupBy("account_id", "currency", "salt")
    .agg(
        F.count("*").alias("partial_count"),
        F.sum("signed_amount").alias("partial_amount")
    )
)

final = (
    partial
    .groupBy("account_id", "currency")
    .agg(
        F.sum("partial_count").alias("transaction_count"),
        F.sum("partial_amount").alias("net_amount")
    )
)
```

This two-level aggregation is valid for count and sum, subject to compatible numeric precision and overflow behavior.

The same technique cannot blindly be applied to non-decomposable computations.

## **7.7 Map-side aggregation**

Suppose 20 million input rows are processed by 100 map tasks, and each task produces 75 distinct aggregation keys.

Without partial aggregation:

\\[ R\_{\text{shuffle}}=20,000,000 \\]

With idealized partial aggregation:

\\[ R\_{\text{shuffle}}=100\times75=7,500 \\]

Record reduction:

\\[ 1-\frac{7500}{20,000,000}=99.9625\\% \\]

This model demonstrates why partial aggregation can dramatically reduce shuffle volume.

Actual savings depend on local key cardinality, aggregation-buffer size, operator selection and spill behavior.

## **7.8 Memory sizing and concurrent tasks**

Consider a conventional executor configuration:

```plaintext
Executor JVM heap: 16 GiB
Executor cores:    4
Memory fraction:   0.6
Reserved memory:   300 MiB
```

The approximate unified execution and storage region is:

\\[ M=(16384-300)\times0.6 \\]

\\[ M=9650.4\ MiB \\]

With a storage fraction of 0.5:

\\[ R=4825.2\ MiB \\]

### **Illustrative 16 GiB executor heap**

The execution/storage boundary is dynamic. This is not a permanently fixed allocation to each task.

If the unified region were fully available to four concurrent tasks, an illustrative equal share would be:

\\[ \frac{9650.4}{4}=2412.6\ MiB \\]

This is not a guaranteed Spark task memory grant.

Cached blocks, other consumers, execution-memory acquisition rules, off-heap allocations and task concurrency affect actual availability.

## **7.9 Caching cost model**

Caching is useful when the avoided recomputation cost exceeds materialization, read and eviction costs.

Without caching:

\\[ C\_{\text{uncached}}=kC_r \\]

With caching:

\\[ C\_{\text{cached}}=C_r+C_w+(k-1)C_c \\]

Where:

- \\(k\\) is the number of uses.
- \\(C_r\\) is recomputation cost.
- \\(C_w\\) is cache materialization overhead.
- \\(C_c\\) is cached-read cost.

Assume:

```plaintext
Recomputation:       40 seconds
Cache write overhead: 8 seconds
Cached read:          5 seconds
Uses:                 5
```

Without caching:

\\[ 5\times40=200\ seconds \\]

With caching:

\\[ 40+8+4(5)=68\ seconds \\]

Modeled speedup:

\\[ 200/68=2.94 \\]

Caching a dataset used only once may increase execution cost.

Spark persistence must also be distinguished from Databricks disk caching, which accelerates applicable remote file reads rather than persisting an arbitrary DataFrame computation.

## **7.10 Serialization optimization**

| Representation        | Performance characteristics                          |
| --------------------- | ---------------------------------------------------- |
| Java serialization    | General-purpose JVM object serialization             |
| Kryo                  | Often more compact for suitable JVM object workloads |
| UnsafeRow             | Compact Spark SQL internal binary representation     |
| Python pickle         | Python object serialization                          |
| Arrow                 | Columnar interchange for applicable workloads        |
| Photon representation | Native vectorized execution structures               |

Changing `spark.serializer` to Kryo does not automatically improve every Spark SQL query. Structured execution already uses specialized internal representations for many operations.

Avoid unnecessary transitions between JVM, Python and native execution.

Prefer built-in Spark SQL functions over Python UDFs where they provide equivalent semantics.

## **7.11 WholeStageCodegen and Photon**

**Conventional operator execution**

Scan

Filter

Project

Aggregate

**WholeStageCodegen**

Generated JVM execution pipeline

Scan → Filter → Project → Aggregate

**Photon**

Supported native vectorized execution pipelineBatch-oriented native processing where supported.

Whole-stage code generation reduces interpreter and operator-boundary overhead for supported JVM pipelines.

Photon provides a different native vectorized execution path for supported Databricks workloads.

Performance comparisons must account for operator coverage, data types, runtime versions and compute configuration.

## **7.12 Adaptive Query Execution**

AQE can use runtime statistics to improve remaining execution decisions.

Important mechanisms include:

| AQE mechanism                | Performance objective                            |
| ---------------------------- | ------------------------------------------------ |
| Shuffle partition coalescing | Reduce excessive small reduce tasks              |
| Skewed partition handling    | Reduce straggler impact in eligible joins        |
| Join strategy conversion     | Select a more appropriate runtime join algorithm |
| Local shuffle reader         | Improve applicable shuffle-read arrangements     |

Consider a shuffle initially configured with 200 partitions, producing only 40 MiB of data.

Average partition size:

\\[ 40/200=0.2\ MiB \\]

This may create unnecessary scheduling overhead. AQE can potentially combine small partitions into fewer downstream tasks.

However, coalescing after shuffle materialization does not erase the original shuffle-write work.

# **8. Apache Spark source-code investigation and diagnostic engineering**

## **8.1 Source-code navigation**

The following source map identifies the upstream Apache Spark classes relevant to this lesson. These are source-navigation references and architectural explanations; I have not independently fetched and inspected the current repository revisions during this lesson.

For reproducible investigation, use a Spark release tag matching the version you are studying rather than assuming the latest development branch matches Databricks Runtime.

| Source component              | Investigation target                           |
| ----------------------------- | ---------------------------------------------- |
| `DAGScheduler.scala`          | Stage construction, job lifecycle and recovery |
| `TaskSchedulerImpl.scala`     | Resource offers and task scheduling            |
| `TaskSetManager.scala`        | Task attempts, failures and speculation        |
| `Executor.scala`              | Task execution and metric collection           |
| `TaskMetrics.scala`           | Execution metric definitions                   |
| `SparkListener.scala`         | Listener event types                           |
| `LiveListenerBus.scala`       | Asynchronous event distribution                |
| `AppStatusListener.scala`     | Application status reconstruction              |
| `EventLoggingListener.scala`  | Persistent event logging                       |
| `SQLAppStatusListener.scala`  | SQL execution tracking                         |
| `SQLMetrics.scala`            | Physical operator metrics                      |
| `QueryExecution.scala`        | Query compilation lifecycle                    |
| `AdaptiveSparkPlanExec.scala` | Adaptive execution                             |
| `EnsureRequirements.scala`    | Distribution and ordering requirements         |
| `WholeStageCodegenExec.scala` | Generated execution pipelines                  |

## **8.2 Scheduler source investigation**

Official source: [DAGScheduler.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/DAGScheduler.scala?utm_source=chatgpt.com)

Investigate the relationship between:

```plaintext
Job submission
    ↓
DAGScheduler event processing
    ↓
Stage dependency construction
    ↓
Missing parent stage detection
    ↓
TaskSet submission
    ↓
Task completion
    ↓
Stage completion or recovery
```

Important method names to investigate in the matching Spark release include:

```plaintext
submitJob
handleJobSubmitted
submitStage
submitMissingTasks
handleTaskCompletion
```

The central performance question is whether a stage is delayed because its dependencies are incomplete, its tasks are not yet scheduled, or its executing tasks are slow.

## **8.3 Task scheduling source investigation**

Official sources:

[TaskSchedulerImpl.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/TaskSchedulerImpl.scala?utm_source=chatgpt.com)

[TaskSetManager.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/TaskSetManager.scala?utm_source=chatgpt.com)

Investigate resource offers, locality preferences, attempt tracking, failure handling and speculative-task eligibility.

The distinction between the logical task and the physical task attempt is fundamental when building a performance-analysis tool.

For resource accounting, include failed and speculative attempts. For business-result accounting, include only accepted logical output.

## **8.4 Task metrics source investigation**

Official source: [TaskMetrics.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/executor/TaskMetrics.scala?utm_source=chatgpt.com)

Investigate metric families such as:

```plaintext
TaskMetrics
├── Executor timing metrics
├── JVM garbage collection metrics
├── Result serialization metrics
├── Spill metrics
├── InputMetrics
├── OutputMetrics
├── ShuffleReadMetrics
└── ShuffleWriteMetrics
```

The main engineering concern is unit consistency.

For example:

```python
executor_cpu_ms = executor_cpu_ns / 1_000_000
shuffle_write_ms = shuffle_write_ns / 1_000_000
```

Mixing milliseconds and nanoseconds produces errors of six orders of magnitude.

## **8.5 Listener and event-log source investigation**

Official sources:

[SparkListener.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/SparkListener.scala?utm_source=chatgpt.com)

[LiveListenerBus.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/LiveListenerBus.scala?utm_source=chatgpt.com)

[EventLoggingListener.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/EventLoggingListener.scala?utm_source=chatgpt.com)

Investigate the path from scheduler events to asynchronous listener queues and persistent event records.

A robust diagnostic system must account for incomplete logs, applications still running, repeated stage attempts and events that arrive asynchronously.

## **8.6 Query execution source investigation**

Official source: [QueryExecution.scala](https://github.com/apache/spark/blob/master/sql/core/src/main/scala/org/apache/spark/sql/execution/QueryExecution.scala?utm_source=chatgpt.com)

Relate the following plan representations to observed execution:

```plaintext
Logical plan
    ↓
Analyzed logical plan
    ↓
Optimized logical plan
    ↓
Selected physical plan
    ↓
Prepared execution plan
    ↓
Adaptive execution, where applicable
```

Plan analysis should distinguish logical simplification from actual physical work reduction.

For example, pushing a predicate into a JSON scan may reduce emitted rows without reducing source bytes read.

## **8.7 Physical operator metric investigation**

Official source: [SQLMetrics.scala](https://github.com/apache/spark/blob/master/sql/core/src/main/scala/org/apache/spark/sql/execution/metric/SQLMetrics.scala?utm_source=chatgpt.com)

Investigate how physical operators create and update metric accumulators and how SQL execution information associates metrics with physical plan nodes.

For an external diagnostic system, metric IDs and execution identities are more reliable than attempting to associate operators solely by display names.

## **8.8 Spark event-log parser**

The following standalone Python example parses conventional, uncompressed, line-delimited Spark event logs.

```python
import json
import math
from collections import defaultdict


def percentile(values, q):
    if not values:
        return None

    ordered = sorted(values)
    index = max(0, math.ceil(q * len(ordered)) - 1)

    return ordered[index]


def parse_task_events(path):
    with open(path, encoding="utf-8") as stream:
        for line in stream:
            event = json.loads(line)

            if event.get("Event") != "SparkListenerTaskEnd":
                continue

            info = event.get("Task Info") or {}
            metrics = event.get("Task Metrics") or {}

            shuffle = metrics.get(
                "Shuffle Read Metrics"
            ) or {}

            input_metrics = metrics.get(
                "Input Metrics"
            ) or {}

            launch = info.get("Launch Time")
            finish = info.get("Finish Time")

            duration = (
                finish - launch
                if launch is not None
                and finish is not None
                else None
            )

            reason = event.get("Task End Reason") or {}

            yield {
                "stage": event.get("Stage ID"),
                "stage_attempt": event.get(
                    "Stage Attempt ID", 0
                ),
                "task_id": info.get("Task ID"),
                "partition": info.get("Index"),
                "attempt": info.get("Attempt"),
                "executor": info.get("Executor ID"),
                "duration_ms": duration,
                "success": reason.get("Reason") == "Success",
                "cpu_ms": (
                    metrics["Executor CPU Time"] / 1_000_000
                    if "Executor CPU Time" in metrics
                    else None
                ),
                "run_ms": metrics.get("Executor Run Time"),
                "gc_ms": metrics.get("JVM GC Time"),
                "input_bytes": input_metrics.get("Bytes Read"),
                "fetch_wait_ms": shuffle.get("Fetch Wait Time"),
                "remote_shuffle_bytes": shuffle.get(
                    "Remote Bytes Read"
                ),
                "disk_spill": metrics.get(
                    "Disk Bytes Spilled"
                ),
                "memory_spill": metrics.get(
                    "Memory Bytes Spilled"
                ),
                "peak_execution_memory": metrics.get(
                    "Peak Execution Memory"
                )
            }
```

Stage-level profiling:

```python
def profile_stages(tasks):
    groups = defaultdict(list)

    for task in tasks:
        key = (
            task["stage"],
            task["stage_attempt"]
        )
        groups[key].append(task)

    result = []

    for key, attempts in groups.items():
        successful = [
            t for t in attempts
            if t["success"]
            and t["duration_ms"] is not None
        ]

        durations = [
            t["duration_ms"]
            for t in successful
        ]

        result.append({
            "stage": key[0],
            "stage_attempt": key[1],
            "attempt_count": len(attempts),
            "successful_attempts": len(successful),
            "p50_ms": percentile(durations, 0.50),
            "p95_ms": percentile(durations, 0.95),
            "p99_ms": percentile(durations, 0.99),
            "max_ms": max(durations, default=None),
            "disk_spill_bytes": sum(
                t["disk_spill"] or 0
                for t in attempts
            )
        })

    return result
```

This is a prepared Spark event-log adapter. It has not been validated against a live Spark-generated event log in this lesson.

A production parser must additionally support version-specific schemas, compressed and rolling event logs, application identities, missing metrics, duplicate event handling and accepted-task determination.

## **8.9 Critical-path analyzer**

A standalone DAG longest-path implementation:

```python
def critical_path(stages):
    memo = {}
    visiting = set()

    def visit(stage_id):
        if stage_id in memo:
            return memo[stage_id]

        if stage_id in visiting:
            raise ValueError("Cycle detected")

        visiting.add(stage_id)

        stage = stages[stage_id]

        if not stage["parents"]:
            duration = stage["duration"]
            path = [stage_id]

        else:
            parent_duration, parent_path = max(
                (
                    visit(parent)
                    for parent in stage["parents"]
                ),
                key=lambda item: item[0]
            )

            duration = (
                parent_duration + stage["duration"]
            )

            path = parent_path + [stage_id]

        visiting.remove(stage_id)

        memo[stage_id] = duration, path

        return memo[stage_id]

    return max(
        (visit(stage_id) for stage_id in stages),
        key=lambda item: item[0]
    )
```

Example:

```python
stages = {
    "scan": {
        "duration": 12,
        "parents": []
    },
    "dimension": {
        "duration": 5,
        "parents": []
    },
    "join": {
        "duration": 20,
        "parents": ["scan", "dimension"]
    },
    "aggregate": {
        "duration": 8,
        "parents": ["join"]
    }
}

duration, path = critical_path(stages)
```

Expected result:

```plaintext
Duration: 40 seconds
Path: scan → join → aggregate
```

This is a dependency-based model. Reconstructing an actual Spark application's critical path requires stage attempts, scheduling timestamps, resource contention and adaptive execution information.

# **9. SQL Server execution-plan comparisons and enterprise banking scenarios**

## **9.1 Spark versus SQL Server performance engineering**

Your database performance engineering studies provide a useful foundation for understanding Spark diagnostics.

| SQL Server                   | Spark                                                    |
| ---------------------------- | -------------------------------------------------------- |
| Actual execution plan        | Executed physical plan and SQL metrics                   |
| Estimated execution plan     | Initial physical plan and estimated statistics           |
| Actual versus estimated rows | Operator output rows versus logical estimates            |
| Query memory grant           | Task and operator execution-memory management            |
| TempDB spill                 | Local execution spill                                    |
| Parallel repartition streams | Distributed shuffle exchange                             |
| Gather streams               | Related single-partition or result-collection operations |
| Hash Match                   | Hash join or hash aggregation                            |
| Merge Join                   | Sort-merge join                                          |
| Batch mode                   | Related vectorized execution concepts                    |
| Wait statistics              | Task timing and resource-specific metrics                |
| Query Store                  | Query history and historical execution diagnostics       |
| Extended Events              | Related event-based execution instrumentation            |
| Buffer pool                  | Different caching and memory-management mechanisms       |

These are conceptual analogies, not one-to-one architectural equivalents.

## **9.2 Parallel exchange comparison**

**SQL Server**

Parallel workers generally operate within a database instance.

**Spark**

Shuffle can cross machine and network boundaries.

## **9.3 Wait and bottleneck comparison**

| SQL Server signal        | Related Spark investigation                       |
| ------------------------ | ------------------------------------------------- |
| `PAGEIOLATCH_*`          | Source or spill storage latency                   |
| `RESOURCE_SEMAPHORE`     | Memory pressure and execution-memory availability |
| `SOS_SCHEDULER_YIELD`    | CPU pressure and runnable work                    |
| `CXPACKET`, `CXCONSUMER` | Parallel work imbalance and synchronization       |
| `ASYNC_NETWORK_IO`       | Result transfer or consumer delays                |
| TempDB spill warnings    | Sort, aggregation and shuffle spill               |

Spark does not expose these SQL Server wait types. The table maps diagnostic concepts rather than identical metrics.

## **9.4 Banking scenario A — Slow daily settlement**

Illustrative observations:

```plaintext
Total runtime:           42 minutes
Transaction scan:         8 minutes
Dimension preparation:    3 minutes
Join and shuffle:        25 minutes
Final aggregation:        5 minutes
Publication:              4 minutes
```

Assume the scan and dimension preparation overlap.

Critical-path estimate:

\\[ \max(8,3)+25+5+4=42 \\]

If join optimization reduces the join stage from 25 minutes to 10 minutes:

\\[ T\_{\text{new}}=8+10+5+4=27 \\]

The settlement pipeline now satisfies a 30-minute SLA in this model.

## **9.5 Banking scenario B — Hot settlement key**

A payment network generates an unusually large number of transactions for one merchant account.

Observed symptoms might include high maximum task duration, one large shuffle partition, disproportionate spill and low cluster utilization near stage completion.

The engineering response is to inspect the key-frequency distribution, determine whether AQE can handle the applicable skew, consider decomposable pre-aggregation or salting, and validate the final monetary totals.

Simply increasing executor count may leave the same hot partition on the critical path.

## **9.6 Banking scenario C — Repeated financial reports**

Suppose liquidity reporting, settlement reporting and fraud analytics all consume the same expensive validated transaction dataset.

Possible approaches include:

| Approach                  | Appropriate condition                              |
| ------------------------- | -------------------------------------------------- |
| DataFrame persistence     | Repeated reuse within an application               |
| Databricks disk caching   | Repeated applicable remote file scans              |
| Materialized Delta table  | Reuse across applications and execution boundaries |
| Pre-aggregated Gold table | Stable, reusable business aggregation              |
| Recompute on demand       | Infrequent use or strict freshness requirements    |

The decision must include freshness, governance, storage cost, recomputation cost and operational recovery.

## **9.7 Banking scenario D — Duplicate task effects**

A task writes directly to an external ledger API and fails after the API accepts the write but before Spark receives task completion.

Spark retries the task.

Without an idempotency key or transactional protocol, the ledger may receive the same financial effect twice.

A suitable design uses stable business operation identifiers, idempotent destination handling and independently verifiable reconciliation.

Performance improvements must not weaken these correctness guarantees.

# **10. Actual implementation, execution evidence and practical laboratories**

## **10.1 Download Milestone M03 implementation**

I recovered the actual previous lesson packages and implemented an integrated local execution-analysis laboratory using their existing code and banking fixtures.

**Banking M03 — Execution Analysis**

ZIP archive · approximately 497 KiB · Python source, original fixtures, event logs and regression evidence

Download the complete M03 engineering package

The package contains:

```plaintext
banking-m03-execution-analysis/
│
├── m02/
│   ├── banking-m01/
│   │   ├── fixtures/
│   │   ├── pipeline.py
│   │   └── test_pipeline.py
│   ├── lesson09/
│   ├── integrate.py
│   ├── test_integration.py
│   └── lesson12_notebook.py
│
├── lesson13/
│   └── simulate.py
│
├── lesson14/
│   └── scheduler.py
│
├── lesson15/
│   └── shuffle.py
│
├── lesson16/
│   └── memory_lab.py
│
├── lesson17/
│   ├── optimizer.py
│   └── run.py
│
└── lesson18/
    ├── profile.py
    ├── events.jsonl
    ├── results.json
    ├── run.log
    ├── prior-regression.json
    ├── process-regression.json
    ├── scheduler-regression.json
    ├── integration-tests.txt
    ├── notebook-tests.txt
    ├── m01-tests.txt
    └── README.md
```

The archive also retains previous lesson evidence files.

## **10.2 Actual previous implementation reuse**

| Component | Integration in M03                                    |
| --------- | ----------------------------------------------------- |
| M01       | Original banking fixtures and pipeline regression     |
| Lesson 09 | Parameterized reconciliation and regression tests     |
| Lesson 11 | Governed banking namespace retained for cloud labs    |
| M02       | Manifest verification and integration tests           |
| Lesson 13 | Partitioning and exact partial aggregation            |
| Lesson 14 | Scheduler and task failure scenarios                  |
| Lesson 15 | Indexed shuffle, routing and output recovery          |
| Lesson 16 | Cache management and external spill                   |
| Lesson 17 | Relational execution and optimizer convergence        |
| Lesson 18 | Instrumentation, event logging and workload profiling |

The earlier implementations were reused rather than replaced with unrelated synthetic examples.

## **10.3 Actual workload inventory**

Golden baseline

# **100 rows**

4 reconciliation groups

24,342 source bytes

Normal workload

# **20,000 rows**

75 reconciliation groups

4,895,810 source bytes

All 11 files covered by the original fixture manifest passed integrity verification during the integrated experiment.

The 20,000-row workload is 200 times larger by record count than the golden baseline.

These remain educational datasets. They are not large enough to establish production-scale Spark performance characteristics.

## **10.4 Integrated execution laboratory architecture**

## **10.5 Actual Python execution instrumentation**

The implemented profiler uses high-resolution monotonic timing and per-thread CPU timing.

The core measurement mechanism is:

```python
start = time.perf_counter_ns()
cpu_start = time.thread_time_ns()

value = partial(chunks[i])

end = time.perf_counter_ns()

event = {
    "event": "task_end",
    "partition": i,
    "rows": len(chunks[i]),
    "start_ns": start,
    "end_ns": end,
    "duration_ms": (end - start) / 1e6,
    "cpu_ms": (
        time.thread_time_ns() - cpu_start
    ) / 1e6
}
```

Each partition is processed through the existing Lesson 13 exact partial-aggregation implementation.

Results are combined and compared with the original manifest's expected financial totals.

The profiler records:

| Metric                       | Actual measurement        |
| ---------------------------- | ------------------------- |
| Partition count              | Yes                       |
| Partition row count          | Yes                       |
| Partition elapsed time       | Yes                       |
| Python thread CPU time       | Yes                       |
| Overall trial elapsed time   | Yes                       |
| p50, p95 and p99             | Yes                       |
| Shuffle output bytes         | Yes, local implementation |
| Spill-file bytes             | Yes, local implementation |
| Optimizer work counters      | Yes                       |
| Failure and recovery events  | Yes                       |
| JVM garbage collection       | Not measured              |
| Remote network fetch wait    | Not measured              |
| Actual Spark operator memory | Not measured              |

The profiler uses a four-worker Python thread pool. It is an educational local execution model, not a Spark executor cluster.

## **10.6 Actual event logging**

Recorded local execution events

# **694**

Persisted in lesson18/events.jsonl

The log combines timestamped local task-profiling events and scheduler lifecycle events from the existing Lesson 14 implementation.

Representative event types include:

```plaintext
task_end
job_start
stage_submitted
task_submitted
task_failed
task_accepted
stage_completed
shuffle_lost
map_recomputed
duplicate_discarded
job_end
```

These events are intentionally separate from the native Spark event-log format.

The earlier scheduler events do not all contain timestamps. Consequently, the complete event file cannot be used to reconstruct an exact timestamped distributed critical path.

## **10.7 Actual controlled partition experiments**

Both original workloads were tested using:

```plaintext
Worker threads: 4

Partition configurations:
    4
    16
    64

Repetitions per configuration:
    3
```

Total:

\\[ 2\times3\times3=18\ trials \\]

All 18 trials reproduced the expected financial reconciliation results.

### **Golden baseline — measured median wall-clock time**

0 ms2 ms4 ms6 ms41664

### **Normal workload — measured median wall-clock time**

0 ms50 ms100 ms150 ms200 ms41664

| Partitions | Golden median | Normal median |
| ---------- | ------------- | ------------- |
| 4          | 2.640 ms      | 176.384 ms    |
| 16         | 3.239 ms      | 171.315 ms    |
| 64         | 3.875 ms      | 181.188 ms    |

The 16-partition configuration had the lowest observed median for the normal workload.

However, three repetitions without a dedicated warm-up protocol are insufficient to establish a statistically reliable speedup.

Python interpreter overhead, thread scheduling and the GIL also limit the applicability of these results to Spark.

## **10.8 Actual task-duration distributions**

The following explorer uses the measured first repetition of each partition configuration.

### **Actual local task-profile explorer**

Golden baselineNormal workload

4 partitions

16 partitions

64 partitions

p50 task duration

# **23.006 ms**

p95 task duration

# **103.022 ms**

p99 task duration

# **103.022 ms**

Trial wall time

# **171.315 ms**

p50

23.006 ms

p95

103.022 ms

p99

103.022 ms

Rows per partition

1250–1250

p95 / p50 ratio

4.48×

Actual local Python measurements, nearest-rank percentiles, first repetition. Not Spark runtime measurements.

An important observation is that the normal workload's input partitions were balanced by row count, but task durations were not identical.

This demonstrates that balanced data volume does not guarantee balanced execution time.

Runtime scheduling, CPU contention, interpreter behavior and record-processing complexity can all influence task duration.

## **10.9 Actual partition and skew analysis**

The existing indexed shuffle implementation was executed using eight map partitions and four reduce partitions.

### **Golden baseline**

Hash routing

Range routing

015304560P0P1P2P3

### **Normal workload**

Hash routing

Range routing

02.5K5K7.5K10KP0P1P2P3

| Metric                        | Hash routing | Range routing |
| ----------------------------- | ------------ | ------------- |
| Normal workload rows          | 20,000       | 20,000        |
| Maximum represented rows      | 8,669        | 5,538         |
| Minimum represented rows      | 1,556        | 4,418         |
| Mean represented rows         | 5,000        | 5,000         |
| Maximum/mean skew             | 1.7338       | 1.1076        |
| Partial aggregation records   | 110          | 110           |
| Compressed shuffle data bytes | 2,067        | 1,941         |
| Missing map-output recovery   | Passed       | Passed        |

Maximum represented partition load decreased by:

\\[ 1-\frac{5538}{8669}=36.12\\% \\]

The range routing produced a more balanced distribution for this particular dataset and key-boundary selection.

Important distinction: these loads count the original source rows represented by partial aggregation records. They are not the physical number of reduce-side records processed. The shuffle contains only 110 partial aggregation records.

Therefore, the 36.12% reduction is a distribution improvement, not a measured 36.12% reduction in reduce-task execution time.

## **10.10 Actual shuffle reduction**

The normal workload contains 20,000 source records.

The indexed shuffle produced 110 partial aggregation records.

\\[ Reduction= 1-\frac{110}{20000} \\]

\\[ =99.45\\% \\]

Source records

**20,000**

Partial aggregation records

**110**

Actual record-count reduction in the local indexed shuffle

# **99.45%**

The source JSON byte count and compressed shuffle byte count are different representations. Their ratio should not be described as a pure compression ratio.

## **10.11 Actual external spill experiments**

The existing Lesson 16 external aggregation implementation was executed with two input-buffer limits:

```plaintext
64 records per run
1,024 records per run
```

Each experiment also deleted and reconstructed its first spill run.

### **Normal workload results**

| Metric                     | 64-record buffer | 1,024-record buffer |
| -------------------------- | ---------------- | ------------------- |
| Input rows                 | 20,000           | 20,000              |
| Peak buffered records      | 64               | 1,024               |
| Initial spill runs         | 313              | 20                  |
| Initial spill bytes        | 52,527           | 5,630               |
| Merge output bytes         | 71,326           | 14,223              |
| Total recorded write bytes | 123,853          | 19,853              |
| Deleted run recovered      | Yes              | Yes                 |
| Financial reconciliation   | Passed           | Passed              |

Initial spill bytes

Merge output bytes

020K40K60K80K64 records1,024 records

Total recorded spill and merge write reduction:

\\[ 1-\frac{19853}{123853} =83.97\\% \\]

Increasing the record-buffer limit reduced the number of intermediate runs and the amount of repeated merge work.

This is actual local implementation evidence.

The limit controls the number of input records buffered per run. It does not establish a hard bound on total process memory, Python object overhead or resident set size.

The recorded write counters also exclude some recovery and metadata operations.

## **10.12 Actual optimizer convergence and work reduction**

The existing Lesson 17 relational optimizer was executed against both datasets.

The initial plan was:

```plaintext
Aggregate
  Project(posted_at, currency, amount, direction)
    Filter(status = POSTED AND currency = SGD)
      Scan(all 10 source columns)
```

The optimized plan was:

```plaintext
Aggregate
  Scan(
      output = posted_at, currency, amount, direction,
      predicate = status = POSTED AND currency = SGD
  )
```

The optimizer performed one changing rewrite pass and subsequently reached a fixed point.

Idempotence was checked:

\\[ Optimize(Optimize(P))=Optimize(P) \\]

### **Actual normal workload — all currencies**

| Work counter                   | Original  | Optimized |
| ------------------------------ | --------- | --------- |
| Source bytes read              | 4,895,810 | 4,895,810 |
| JSON rows decoded              | 20,000    | 20,000    |
| Scan output rows               | 20,000    | 20,000    |
| Fields emitted by scan         | 200,000   | 80,000    |
| Separate filter input rows     | 20,000    | 0         |
| Separate projection input rows | 20,000    | 0         |

### **Actual normal workload — SGD only**

Original plan

Optimized plan

055K110K165K220KScan rowsScan fields

| Work counter       | Original  | Optimized | Reduction |
| ------------------ | --------- | --------- | --------- |
| Source bytes read  | 4,895,810 | 4,895,810 | 0%        |
| JSON rows decoded  | 20,000    | 20,000    | 0%        |
| Scan output rows   | 20,000    | 7,221     | 63.90%    |
| Scan output fields | 200,000   | 28,884    | 85.56%    |

This experiment demonstrates an important distinction from Lesson 17:

**Logical predicate pushdown and column pruning can reduce downstream processing without reducing physical source I/O.**

The JSON reader still decodes the original records. A suitable columnar storage reader may achieve additional physical I/O savings.

All four new optimizer comparisons reproduced the corresponding manifest controls. The previous Lesson 17 six-case regression also completed successfully.

## **10.13 Actual failure recovery**

The integrated laboratory exercised the existing scheduler, indexed shuffle and spill implementation.

| Failure scenario             | Actual behavior                       | Result |
| ---------------------------- | ------------------------------------- | ------ |
| First task attempt fails     | Retry logical partition               | Passed |
| Intermediate map output lost | Recompute map output                  | Passed |
| Duplicate task result        | Discard duplicate logical output      | Passed |
| Indexed shuffle file deleted | Reconstruct missing map file          | Passed |
| Spill run deleted            | Rebuild run and verify checksum       | Passed |
| Retry limit exhausted        | Raise failure in scheduler regression | Passed |

These are controlled local failure simulations.

They do not establish recovery behavior for a real Spark executor crash, network partition, cloud-storage outage or native shuffle fetch failure.

## **10.14 Exact financial reconciliation**

The original golden baseline controls were preserved.

| Business date | Currency | Transactions | Net amount |
| ------------- | -------- | ------------ | ---------- |
| 2026-12-25    | SGD      | 25           | 115.0000   |
| 2026-12-25    | USD      | 25           | -140.0000  |
| 2026-12-26    | SGD      | 25           | 365.0000   |
| 2026-12-26    | USD      | 25           | -390.0000  |

Currency-level totals:

SGD · 50 transactions

# **480.0000**

USD · 50 transactions

# **-530.0000**

The normal workload was reconciled across all 75 expected business-date and currency groups.

The implementation uses integer monetary units scaled by 10,000 for aggregation, preserving exact four-decimal monetary arithmetic.

SGD and USD amounts are not combined into an unconverted monetary total.

## **10.15 Actual regression results**

# **37 / 37 unit tests passed**

M01, Lesson 09 and M02 regression suites

M01 pipeline

18/18

Lesson 09 reconciliation

11/11

M02 integration

8/8

Additional execution checks:

| Regression or experiment                     | Outcome |
| -------------------------------------------- | ------- |
| Fixture manifest verification                | 11/11   |
| Lesson 13 process-pool partition comparisons | 12/12   |
| Lesson 14 scheduler scenarios                | 24/24   |
| Lesson 14 retry exhaustion                   | Passed  |
| Lesson 16 nested memory and spill regression | Passed  |
| Lesson 17 optimizer regression               | 6/6     |
| Lesson 18 partition profiling                | 18/18   |
| Lesson 18 targeted shuffle recovery          | 4/4     |
| Lesson 18 spill and recovery                 | 4/4     |
| Lesson 18 optimizer comparisons              | 4/4     |
| Lesson 18 scheduler recovery scenarios       | 6/6     |

The full standalone Lesson 15 shuffle experiment sweep was interrupted by the execution timeout. Targeted shuffle tests and the nested shuffle regression completed successfully, but the entire standalone sweep is not recorded as passed.

## **10.16 Reproducing the local laboratory**

Extract the archive and execute from its root:

```bash
python lesson18/profile.py
```

Rerun the earlier distributed-processing implementation:

```bash
python lesson13/simulate.py m02
```

Rerun the scheduler:

```bash
python lesson14/scheduler.py m02
```

Rerun the complete standalone shuffle experiment:

```bash
python lesson15/shuffle.py
```

Rerun the memory-management implementation:

```bash
python lesson16/memory_lab.py
```

Rerun the optimizer and nested regression:

```bash
python lesson17/run.py
```

Run the original unit tests:

```bash
cd m02/banking-m01
python -m unittest -v
```

```bash
cd m02/lesson09
python -m unittest -v
```

```bash
cd m02
python -m unittest -v test_integration
```

Run these commands from the appropriate archive-root-relative locations.

The local laboratory uses the Python standard library. Do not run Python with `-O`, because the existing educational implementations use assertions as correctness gates.

## **10.17 Practical laboratory A — Databricks Free Edition preparation**

The following cloud laboratories are prepared for execution, not claimed as completed experiments.

Reuse the governed hierarchy established in Lesson 11:

```plaintext
workspace
├── banking_bronze
│   └── m01_fixtures
├── banking_silver
├── banking_gold
└── banking_control
```

Expected fixture paths:

```plaintext
/Volumes/workspace/banking_bronze/m01_fixtures/
    transactions.jsonl
    manifest.json
    normal/
        transactions.jsonl
```

Preserve the original Lesson 09 notebook and M02 reconciliation artifacts.

Create a separate Lesson 18 notebook for performance experiments.

### **Notebook cell 1 — Parameters**

```python
dbutils.widgets.dropdown(
    "dataset",
    "baseline",
    ["baseline", "normal"]
)

dbutils.widgets.dropdown(
    "partitions",
    "16",
    ["4", "8", "16", "32", "64"]
)

dataset = dbutils.widgets.get("dataset")

partitions = int(
    dbutils.widgets.get("partitions")
)

root = (
    "/Volumes/workspace/"
    "banking_bronze/m01_fixtures"
)

path = (
    f"{root}/transactions.jsonl"
    if dataset == "baseline"
    else f"{root}/normal/transactions.jsonl"
)
```

### **Notebook cell 2 — Verify source integrity**

```python
import json
import hashlib

with open(f"{root}/manifest.json") as stream:
    manifest = json.load(stream)

with open(path, "rb") as stream:
    payload = stream.read()

digest = hashlib.sha256(payload).hexdigest()

print("Dataset:", dataset)
print("Source bytes:", len(payload))
print("SHA-256:", digest)
```

Compare the digest against the corresponding original fixture manifest entry or the actual M03 `results.json`.

The manifest retains the original fixture-tree paths, so the relocated volume layout requires an explicit path mapping.

### **Notebook cell 3 — Explicit source schema**

```python
from pyspark.sql import types as T
from pyspark.sql import functions as F

schema = T.StructType([
    T.StructField("transaction_id", T.StringType()),
    T.StructField("account_id", T.StringType()),
    T.StructField("amount", T.StringType()),
    T.StructField("currency", T.StringType()),
    T.StructField("direction", T.StringType()),
    T.StructField("event_at", T.StringType()),
    T.StructField("posted_at", T.StringType()),
    T.StructField("operation", T.StringType()),
    T.StructField("source_version", T.LongType()),
    T.StructField("status", T.StringType())
])

spark.conf.set(
    "spark.sql.session.timeZone",
    "UTC"
)

raw = (
    spark.read
    .schema(schema)
    .option("mode", "FAILFAST")
    .json(path)
)
```

### **Notebook cell 4 — Validate and normalize**

```python
normalized = (
    raw
    .withColumn(
        "amount_decimal",
        F.col("amount").cast("decimal(20,4)")
    )
    .withColumn(
        "posted_timestamp",
        F.to_timestamp("posted_at")
    )
    .withColumn(
        "business_date",
        F.to_date(
            F.from_utc_timestamp(
                "posted_timestamp",
                "Asia/Singapore"
            )
        )
    )
)

invalid = normalized.filter(
    F.col("transaction_id").isNull()
    | F.col("currency").isNull()
    | F.col("amount_decimal").isNull()
    | F.col("business_date").isNull()
    | (F.col("amount_decimal") < 0)
    | F.col("direction").isNull()
    | ~F.col("direction").isin("CREDIT", "DEBIT")
    | F.col("status").isNull()
    | (F.col("status") != "POSTED")
)

assert invalid.limit(1).count() == 0

transactions = normalized.withColumn(
    "signed_amount",
    F.when(
        F.col("direction") == "CREDIT",
        F.col("amount_decimal")
    ).otherwise(-F.col("amount_decimal"))
)
```

This laboratory assumes verified original snapshot fixtures. It is not a replacement for the full M01 CDC validation and quarantine pipeline.

### **Notebook cell 5 — Financial aggregation**

```python
def reconciliation(df):
    return (
        df.groupBy("business_date", "currency")
        .agg(
            F.count("*").alias("transaction_count"),
            F.sum("signed_amount").alias("net_amount")
        )
    )

result = reconciliation(transactions)

result.explain("extended")
result.explain("formatted")
result.explain("cost")
```

### **Notebook cell 6 — Exact reconciliation**

```python
from decimal import Decimal

control_key = (
    "baseline"
    if dataset == "baseline"
    else "normal_totals"
)

expected = {
    key: tuple(value)
    for key, value in
    manifest["expected"][control_key].items()
}

def verify_result(rows):
    actual = {}

    for row in rows:
        key = (
            f"{row.business_date.isoformat()}"
            f"|{row.currency}"
        )

        amount = row.net_amount

        assert amount is not None

        scaled = amount * Decimal(10000)

        assert scaled == scaled.to_integral_value()

        assert key not in actual

        actual[key] = (
            row.transaction_count,
            int(scaled)
        )

    assert actual == expected

    return actual

actual = verify_result(result.collect())

print("Reconciliation groups:", len(actual))
print("Financial reconciliation: PASSED")
```

Expected group counts are four for the golden baseline and 75 for the normal workload.

## **10.18 Practical laboratory B — Partition sizing benchmark**

Use the same verified dataset for every trial.

```python
import time
import statistics

experiments = []

for p in [4, 8, 16, 32, 64]:

    query = reconciliation(
        transactions.repartition(p)
    )

    # Warm-up execution.
    verify_result(query.collect())

    durations = []

    for repetition in range(5):

        started = time.perf_counter()

        rows = query.collect()

        elapsed = time.perf_counter() - started

        verify_result(rows)

        durations.append(elapsed)

    experiments.append({
        "requested_partitions": p,
        "median_seconds": statistics.median(
            durations
        ),
        "minimum_seconds": min(durations),
        "maximum_seconds": max(durations)
    })

display(spark.createDataFrame(experiments))
```

This experiment measures the end-to-end effect of explicit repartitioning before aggregation. It does not isolate shuffle partition count alone.

Explicit repartitioning can introduce additional exchanges, so inspect each plan.

Repeated execution can also benefit from storage caches, query reuse and runtime warm-up. Record these conditions when interpreting results.

## **10.19 Practical laboratory C — Actual partition distribution**

```python
partitioned = transactions.repartition(
    partitions,
    "business_date",
    "currency"
)

distribution = (
    partitioned
    .withColumn(
        "partition_id",
        F.spark_partition_id()
    )
    .groupBy("partition_id")
    .agg(
        F.count("*").alias("rows")
    )
    .orderBy("partition_id")
)

display(distribution)
```

Compare:

```python
hash_partitioned = transactions.repartition(
    partitions,
    "business_date",
    "currency"
)

range_partitioned = (
    transactions.repartitionByRange(
        partitions,
        "business_date",
        "currency"
    )
)
```

Investigate maximum partition size, mean partition size, empty partitions, skew ratio and resulting execution plans.

A grouped partition report may omit empty partitions. Include them when computing mean load across all actual partitions.

The Python indexed shuffle uses CRC32 routing, while Spark uses its own partitioning expressions. Identical partition assignments should not be expected.

## **10.20 Practical laboratory D — Predicate pushdown and column pruning**

Create a filtered financial query:

```python
sgd = (
    transactions
    .filter(F.col("currency") == "SGD")
    .select(
        "business_date",
        "currency",
        "signed_amount"
    )
)

query = reconciliation(sgd)

query.explain("extended")
query.explain("formatted")
```

Investigate:

```plaintext
ReadSchema
PushedFilters
PartitionFilters
DataFilters
Filter
Project
Exchange
HashAggregate
AdaptiveSparkPlan
```

For a stronger physical I/O comparison, write the verified data to an isolated Parquet or Delta laboratory dataset and repeat the query.

Do not overwrite the governed Bronze, Silver or Gold production-style tables.

The expected normal-workload SGD count is 7,221.

## **10.21 Practical laboratory E — Join strategy comparison**

Use a synthetic unique account dimension derived from the verified transactions.

```python
accounts = (
    transactions
    .select("account_id")
    .distinct()
    .withColumn(
        "account_status",
        F.lit("ACTIVE")
    )
)
```

Broadcast strategy:

```python
broadcast_join = transactions.join(
    F.broadcast(accounts),
    "account_id",
    "inner"
)

broadcast_query = reconciliation(broadcast_join)

broadcast_query.explain("formatted")

verify_result(broadcast_query.collect())
```

Merge strategy hint:

```python
merge_join = (
    transactions.hint("MERGE")
    .join(
        accounts.hint("MERGE"),
        "account_id",
        "inner"
    )
)

merge_query = reconciliation(merge_join)

merge_query.explain("formatted")

verify_result(merge_query.collect())
```

Compare actual operator selection, exchanges, broadcast size, sorting, execution time and financial results.

Hints are not guarantees that every requested strategy will be applicable.

## **10.22 Practical laboratory F — AQE inspection**

Where the runtime permits configuration changes:

```python
spark.conf.set(
    "spark.sql.adaptive.enabled",
    "true"
)
```

Build the query:

```python
query = reconciliation(
    transactions.repartition(32)
)

query.explain("formatted")

verify_result(query.collect())

query.explain("formatted")
```

Investigate whether the final execution plan differs from the initial plan.

Possible observations include:

```plaintext
AdaptiveSparkPlan
ShuffleQueryStage
BroadcastQueryStage
AQEShuffleRead
Coalesced shuffle partitions
```

Databricks Free Edition uses managed serverless resources. Some Spark configurations, internal JVM interfaces and low-level execution controls may be unavailable.

Record unsupported settings as environment limitations rather than silently assuming they were applied.

## **10.23 Practical laboratory G — Caching**

Where DataFrame persistence is supported:

```python
from pyspark import StorageLevel

cached = transactions.select(
    "business_date",
    "currency",
    "signed_amount"
)

cached.persist(
    StorageLevel.MEMORY_AND_DISK
)

try:
    cached.count()

    for _ in range(5):
        verify_result(
            reconciliation(cached).collect()
        )

finally:
    cached.unpersist()
```

Compare this against repeated uncached execution.

Record materialization cost separately from subsequent cached-read cost.

If persistence is unsupported in the selected serverless environment, perform this experiment using conventional local Spark or supported classic compute instead.

## **10.24 Practical laboratory H — Controlled spill experiment**

The original banking fixtures are too small to reliably trigger real Spark spill.

Use a separate synthetic workload for memory-pressure investigation.

```python
synthetic = (
    spark.range(2_000_000)
    .select(
        F.col("id"),
        F.sha2(
            F.col("id").cast("string"),
            256
        ).alias("sort_key")
    )
)

query = (
    synthetic
    .repartition(4)
    .sortWithinPartitions("sort_key")
)
```

A materializing operation must actually consume the sorted data. A simple `count()` may allow the optimizer to eliminate unnecessary sorting.

For conventional Spark, an isolated scratch Parquet write can materialize the sorted output:

```python
query.write.mode("errorifexists").parquet(
    scratch_path
)
```

Use a new authorized scratch path and a bounded workload appropriate to the available resources.

Inspect sort time, peak execution memory, disk spill, task duration and GC.

Spill is not guaranteed. Increase workload size only within the environment's safe resource limits.

## **10.25 Practical laboratory I — Conventional local Spark event logging**

For an environment with Java and PySpark installed:

```python
from pathlib import Path
from pyspark.sql import SparkSession

event_dir = Path(
    "./spark-events"
).resolve()

event_dir.mkdir(
    parents=True,
    exist_ok=True
)

spark = (
    SparkSession.builder
    .master("local[4]")
    .appName("Banking-M03-Execution-Analysis")
    .config("spark.eventLog.enabled", "true")
    .config(
        "spark.eventLog.dir",
        event_dir.as_uri()
    )
    .config("spark.eventLog.compress", "false")
    .config("spark.sql.shuffle.partitions", "16")
    .getOrCreate()
)
```

Execute the verified banking workload, collect the financial reconciliation and inspect the application UI.

After stopping the application:

```python
spark.stop()
```

Use the generated event log with the parser introduced in Section 8.

This laboratory provides the bridge between the actual local Python simulation and real Spark execution evidence.

# **11. Troubleshooting, benchmarking and production best practices**

## **11.1 Performance diagnostic decision tree**

Multiple bottlenecks can coexist. Investigate the dominant critical-path constraint first.

## **11.2 Troubleshooting matrix**

| Observed symptom                 | Possible cause                                      | Investigation                              |
| -------------------------------- | --------------------------------------------------- | ------------------------------------------ |
| High input bytes                 | Missing pruning or unnecessary columns              | Scan metrics and read schema               |
| High output row count after join | Duplicate dimension keys                            | Cardinality and uniqueness                 |
| Large shuffle write              | Unnecessary exchange or weak aggregation reduction  | Physical plan                              |
| High remote shuffle read         | Expensive redistribution                            | Join and partition strategy                |
| High fetch wait                  | Network or shuffle-storage bottleneck               | Reduce-task metrics                        |
| Large p99/p50 ratio              | Skew, GC, contention or slow resources              | Individual task profiles                   |
| High disk spill                  | Insufficient operator working memory                | Partition size and aggregation state       |
| High GC                          | JVM allocation pressure                             | Executor metrics and object representation |
| Low task CPU ratio               | Blocking I/O or other non-CPU work                  | Task timing and resource telemetry         |
| Many tiny tasks                  | Excessive partition count or small files            | Scheduling overhead                        |
| Few active tasks                 | Insufficient parallelism or stage tail              | Task timeline                              |
| Driver OOM                       | Large collection, broadcast preparation or metadata | Driver memory diagnostics                  |
| Executor OOM                     | Large task state or process memory pressure         | Executor failure details                   |
| Repeated fetch failure           | Missing or inaccessible shuffle output              | Executor and stage recovery history        |
| Slow final publication           | Output file count or commit overhead                | Write and transaction metrics              |

## **11.3 Benchmarking methodology**

A reproducible Spark benchmark should record:

| Category      | Required evidence                                  |
| ------------- | -------------------------------------------------- |
| Workload      | Fixture identity, hashes, row counts and schema    |
| Environment   | Spark version, Databricks Runtime and compute type |
| Resources     | Executors, cores, memory and autoscaling           |
| Configuration | AQE, shuffle partitions and relevant settings      |
| Plans         | Initial, optimized and final physical plans        |
| Execution     | Wall time and task-duration distributions          |
| Resources     | CPU, memory, network, GC and spill                 |
| Repetitions   | Warm-up policy and repeated measurements           |
| Correctness   | Exact reconciliation controls                      |
| Cost          | Compute consumption and applicable billing metrics |

A useful experiment changes one major variable while preserving the workload and correctness contract.

Where possible, alternate baseline and candidate runs to reduce bias caused by changing infrastructure conditions.

## **11.4 Cold versus warm execution**

A cold execution may include:

```plaintext
Session initialization
Executor allocation
Class loading
JIT compilation
File metadata discovery
Remote storage reads
Cache population
```

A warm execution may reuse some of these resources.

Cold and warm results should be reported separately.

Do not compare a cold baseline against a warm optimized query and attribute the entire difference to query optimization.

## **11.5 Performance improvement versus cost improvement**

Suppose an illustrative compute configuration costs $4 per hour and completes a workload in 40 minutes.

\\[ Cost\_{\text{baseline}}= 4\times\frac{40}{60} =\\$2.67 \\]

A larger configuration costs $10 per hour and completes it in 20 minutes.

\\[ Cost\_{\text{new}}= 10\times\frac{20}{60} =\\$3.33 \\]

The workload is twice as fast, but execution cost increases by 25%.

### **Execution performance and cost calculator**

**Baseline**

Duration (minutes)

Compute cost ($/hour)

# **$2.67**

**Optimized**

Duration (minutes)

Compute cost ($/hour)

# **$3.33**

Execution speedup

# **2.00×**

Cost change

# **25.0%**

Illustrative constant hourly compute rates, not actual Databricks pricing. Excludes storage, network and other charges.

For banking workloads, a higher execution cost may be justified when necessary to meet a regulatory or settlement deadline. The decision should be explicit.

## **11.6 Common Spark performance anti-patterns**

| Anti-pattern                                    | Better engineering approach                     |
| ----------------------------------------------- | ----------------------------------------------- |
| Increasing executor memory for every slow query | Identify the dominant bottleneck first          |
| Repartitioning before every transformation      | Introduce exchanges only when useful            |
| Caching every DataFrame                         | Cache expensive, repeatedly reused computations |
| Using `collect()` on large datasets             | Aggregate or write distributed output           |
| Using Python UDFs unnecessarily                 | Prefer equivalent built-in expressions          |
| Forcing broadcast joins indiscriminately        | Validate relation size and memory requirements  |
| Using one partition for large output            | Preserve suitable parallelism                   |
| Ignoring task attempts                          | Separate logical tasks from physical attempts   |
| Comparing only average task duration            | Examine percentiles and maximum duration        |
| Treating spill as an automatic failure          | Measure its actual performance impact           |
| Assuming AQE solves all skew                    | Inspect runtime partition distribution          |
| Benchmarking with different result sets         | Enforce exact semantic equivalence              |
| Treating Python simulation as Spark evidence    | Validate on an actual Spark runtime             |

## **11.7 Production banking performance guardrails**

Financial performance engineering should preserve:

- Exact decimal arithmetic and explicit currency handling.
- Stable transaction identity and idempotent processing.
- Source integrity verification.
- Dimension-key uniqueness.
- Independent reconciliation controls.
- Governed access to source data and execution logs.
- Controlled resource consumption and failure recovery.
- Reproducible evidence for optimization decisions.

The M03 laboratory analyzes verified transaction snapshots. It does not change the earlier M01 publication-blocking behavior for intentionally invalid CDC deliveries.

# **12. Milestone M03 completion, key takeaways and official references**

## **12.1 Milestone M03 — Spark Architecture and Execution Analysis**

The objective of M03 is to integrate distributed execution, scheduling, shuffle, memory management, query optimization and performance diagnostics into one reproducible engineering workflow.

## **Milestone M03 status**

**Integrated local laboratory**

Implemented and executed against original banking fixtures

**Complete standalone regression sweep**

One previous shuffle sweep remains to be rerun

**Live Spark and Databricks acceptance**

Prepared laboratories; execution pending

## **12.2 Local engineering acceptance criteria**

| Acceptance criterion                           | Status        |
| ---------------------------------------------- | ------------- |
| Recover actual previous lesson implementations | Passed        |
| Verify original fixture manifest               | Passed        |
| Reuse 100-row golden baseline                  | Passed        |
| Reuse 20,000-row normal workload               | Passed        |
| Execute M01, Lesson 09 and M02 regression      | Passed        |
| Instrument local task execution                | Passed        |
| Persist execution events                       | Passed        |
| Calculate task-duration percentiles            | Passed        |
| Compare partition configurations               | Passed        |
| Measure hash and range distribution            | Passed        |
| Recover missing indexed shuffle output         | Passed        |
| Generate and measure spill files               | Passed        |
| Recover missing spill output                   | Passed        |
| Verify optimizer convergence                   | Passed        |
| Measure before-and-after execution work        | Passed        |
| Verify retry and duplicate-result handling     | Passed        |
| Preserve exact financial reconciliation        | Passed        |
| Complete standalone Lesson 15 sweep            | Pending rerun |

## **12.3 Live Spark and Databricks acceptance criteria**

### **Live acceptance checklist**

0/14

Execute both original fixtures using actual PySpark

Verify all 4 golden and 75 normal reconciliation groups

Capture analyzed, optimized and physical execution plans

Inspect actual Spark jobs, stages and task attempts

Capture native Spark event logs where supported

Validate event-log parser against real events

Measure actual shuffle read and write metrics

Compare actual task-duration distributions

Observe actual execution memory and spill metrics

Inspect AQE initial and final execution plans

Compare supported join strategies

Evaluate caching where supported

Execute governed Databricks Free Edition laboratory

Preserve live execution evidence and configuration

&#x20;Copy acceptance checklistMark criteria after completing the corresponding live experiment. Some low-level criteria may require conventional Spark rather than Free Edition.

## **12.4 Actual engineering improvements demonstrated**

Partial aggregation record reduction

## **99.45%**

20,000 → 110 shuffle records

Optimizer scan-field reduction

## **85.56%**

200,000 → 28,884 fields, SGD query

External spill write reduction

## **83.97%**

123,853 → 19,853 recorded bytes

Maximum represented partition-load reduction

## **36.12%**

8,669 → 5,538 represented rows

Actual local implementation work measurements. These percentages measure different resources and must not be added together or interpreted as Spark wall-clock speedups.

## **12.5 Implementation limitations and verification boundaries**

For transparency, the completed engineering work has the following boundaries.

| Area                 | Limitation                                                                                                                      |
| -------------------- | ------------------------------------------------------------------------------------------------------------------------------- |
| Runtime              | Local Python execution, not a live Spark cluster                                                                                |
| Databricks           | No connected Free Edition execution performed                                                                                   |
| Benchmarking         | Three repetitions per configuration, no dedicated warm-up                                                                       |
| CPU metrics          | Python thread CPU time, not executor or host utilization                                                                        |
| Memory               | Record-buffer bounds, not measured JVM heap or process RSS                                                                      |
| Shuffle              | Local indexed files, not Spark's native shuffle format                                                                          |
| Failure recovery     | Controlled injected failures, not actual executor loss                                                                          |
| Event logs           | Custom educational events, not native Spark events                                                                              |
| Critical path        | Mathematical model and prepared analyzer, not reconstructed live Spark timeline                                                 |
| Source investigation | Upstream source navigation provided; current source revisions not independently inspected                                       |
| Regression           | Full standalone Lesson 15 sweep interrupted by timeout                                                                          |
| Roadmap              | Lesson title and sequence follow your supplied roadmap instructions; the canonical v2.0 document was not independently verified |

The native Spark event-log parser, Scala listener and cloud notebook examples are prepared implementations requiring runtime validation.

**M03 has completed its integrated local engineering laboratory, with the remaining standalone regression and live acceptance criteria still open.** It would be inaccurate to declare full production Spark acceptance complete.

## **12.6 Official references**

### **Apache Spark documentation**

| Reference                                                                                                               | Subject                                 |
| ----------------------------------------------------------------------------------------------------------------------- | --------------------------------------- |
| [Spark Cluster Mode Overview](https://spark.apache.org/docs/latest/cluster-overview.html?utm_source=chatgpt.com)        | Driver and executor architecture        |
| [Spark Monitoring and Instrumentation](https://spark.apache.org/docs/latest/monitoring.html?utm_source=chatgpt.com)     | Spark UI, event logs and History Server |
| [Spark Configuration](https://spark.apache.org/docs/latest/configuration.html?utm_source=chatgpt.com)                   | Runtime configuration                   |
| [Spark Tuning Guide](https://spark.apache.org/docs/latest/tuning.html?utm_source=chatgpt.com)                           | Memory, serialization and performance   |
| [Spark SQL Performance Tuning](https://spark.apache.org/docs/latest/sql-performance-tuning.html?utm_source=chatgpt.com) | Joins, partitioning, caching and AQE    |
| [Spark Job Scheduling](https://spark.apache.org/docs/latest/job-scheduling.html?utm_source=chatgpt.com)                 | Scheduling and resource management      |
| [Spark SQL EXPLAIN](https://spark.apache.org/docs/latest/sql-ref-syntax-qry-explain.html?utm_source=chatgpt.com)        | Execution-plan inspection               |
| [Apache Spark GitHub](https://github.com/apache/spark?utm_source=chatgpt.com)                                           | Upstream implementation                 |

### **Databricks documentation**

| Reference                                                                                                                      | Subject                   |
| ------------------------------------------------------------------------------------------------------------------------------ | ------------------------- |
| [Databricks Free Edition](https://docs.databricks.com/aws/en/getting-started/free-edition?utm_source=chatgpt.com)              | Learning environment      |
| [Free Edition limitations](https://docs.databricks.com/aws/en/getting-started/free-edition-limitations?utm_source=chatgpt.com) | Supported capabilities    |
| [Spark UI](https://docs.databricks.com/aws/en/optimizations/spark-ui-guide/?utm_source=chatgpt.com)                            | Performance investigation |
| [Adaptive Query Execution](https://docs.databricks.com/aws/en/optimizations/aqe?utm_source=chatgpt.com)                        | Runtime optimization      |
| [Photon](https://docs.databricks.com/aws/en/compute/photon?utm_source=chatgpt.com)                                             | Native execution          |
| [Query profile](https://docs.databricks.com/aws/en/sql/user/queries/query-profile?utm_source=chatgpt.com)                      | SQL operator diagnostics  |
| [Disk caching](https://docs.databricks.com/aws/en/optimizations/disk-cache?utm_source=chatgpt.com)                             | Remote data caching       |

### **SQL Server documentation**

| Reference                                                                                                                                                    | Subject                   |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------- |
| [Query Processing Architecture Guide](https://learn.microsoft.com/en-us/sql/relational-databases/query-processing-architecture-guide?utm_source=chatgpt.com) | Compilation and execution |
| [Execution Plans](https://learn.microsoft.com/en-us/sql/relational-databases/performance/execution-plans?utm_source=chatgpt.com)                             | Query-plan analysis       |
| [Cardinality Estimation](https://learn.microsoft.com/en-us/sql/relational-databases/performance/cardinality-estimation-sql-server?utm_source=chatgpt.com)    | Estimated row counts      |

These references are provided for further investigation; their current contents and URL availability were not independently checked during this lesson.

## **12.7 Key engineering takeaways**

The central principle of Spark performance engineering is to **reduce unnecessary work before increasing resources**.

Catalyst reduces and reorganizes computation. Physical planning chooses execution algorithms. The scheduler organizes distributed work. Partitioning determines how that work is distributed. Memory management controls intermediate state. Shuffle enables wide dependencies. AQE adapts eligible execution decisions using runtime information. Observability connects these mechanisms to measurable evidence.

The performance engineer must understand all of them.

## **12.8 Phase 03 — Learning completion**

Phase 03 — Spark Architecture and Execution

# **6 / 6 lessons**

Lesson 13 — Apache Spark Fundamentals & Distributed Computing Architecture

Lesson 14 — Spark Execution Internals: DAGs, Jobs, Stages, Tasks & Scheduling

Lesson 15 — Spark Partitioning, Data Distribution & Shuffle Internals

Lesson 16 — Spark Memory Management, Caching, Persistence & Serialization

Lesson 17 — Spark SQL Architecture, Catalyst Optimizer & Query Planning

Lesson 18 — Spark Execution Performance Engineering & Milestone M03

Instructional coverage

**Complete**

Local integrated implementation

**Executed**

Full M03 acceptance

Pending

# **Next phase — Phase 04: SQL and PySpark Transformations**

Having studied how Spark works internally, we can now focus on developing correct, efficient and maintainable structured data transformations.

The next phase will build on the execution architecture rather than treating PySpark as a collection of isolated APIs.

## **Lesson 19 — Next lesson prompt**

The following prompt preserves our established learning sequence while requiring confirmation of the canonical Lesson 19 title from the master roadmap.

**Reusable Lesson 19 prompt**

&#x20;Copy

Start Lesson 19. Confirm its canonical title from our Databricks Data Engineering Master Roadmap v2.0. Begin Phase 04 — SQL and PySpark Transformations.

Follow our established 12-section learning standard. Teach me in full technical detail, including Spark SQL and PySpark DataFrame programming fundamentals, DataFrame construction, explicit schemas, StructType, StructField, Spark SQL data types, Column expressions, select, selectExpr, alias, withColumn, withColumns, drop, filter, where, lit, col, expr, SQL temporary views, SQL and DataFrame equivalence, lazy evaluation, expression resolution, type coercion, ANSI SQL semantics, decimal precision, null handling, timestamp semantics, deterministic transformations and execution-plan inspection.

Include internal architecture diagrams, worked calculations, SQL Server comparisons, Apache Spark source-code investigation, actual standalone Python implementations, practical PySpark and Databricks Free Edition laboratories and enterprise banking scenarios.

Carry forward our actual M01 banking fixtures, Lesson 09 parameterized notebook, Lesson 11 governed hierarchy, M02 integration package and M03 execution-analysis implementation, including Lessons 13–18.

Reuse the original 100-row golden baseline and 20,000-row normal workload. Include actual execution tests, transformation correctness, schema validation, exact financial reconciliation and execution-work comparisons.

Distinguish actual implementation results from conceptual architecture and pending live Spark and Databricks experiments.

No knowledge assessment.
