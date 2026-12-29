# **Lesson 14 — Spark Execution Internals: DAGs, Jobs, Stages, Tasks & Scheduling**

**Phase 03 — Spark Architecture and Execution**

Databricks Data Engineering Master Roadmap v2.0

# **1. Learning objectives and engineering context**

In Lesson 13, we established the fundamental distributed computing architecture of Apache Spark, including drivers, executors, partitions, transformations, actions, lineage, shuffle and fault tolerance.

In Lesson 14, we move deeper into the execution engine itself.

Our primary engineering question is:

**How does Spark convert a distributed computation into executable tasks, coordinate those tasks across available resources, and recover from failures without corrupting the computation?**

Understanding these mechanisms is essential for diagnosing slow Databricks workloads, executor failures, shuffle failures, resource contention and unpredictable pipeline execution times.

## **1.1 Learning objectives**

| Engineering domain      | Topics                                                   |
| ----------------------- | -------------------------------------------------------- |
| Driver internals        | SparkContext, DAGScheduler, TaskSchedulerImpl            |
| Job management          | ActiveJob, job submission, execution dependencies        |
| Stage construction      | ShuffleMapStage, ResultStage, stage boundaries           |
| Task management         | TaskSetManager, task attempts, task lifecycle            |
| Resource management     | SchedulerBackend, executor registration, resource offers |
| Scheduling policies     | FIFO, FAIR, scheduler pools, locality                    |
| Elastic execution       | Dynamic allocation, speculative execution                |
| Reliability             | Task retries, executor loss, shuffle fetch failures      |
| Observability           | SparkListener, event logs, Spark UI                      |
| Performance engineering | Critical paths, scheduling overhead, stragglers          |
| Implementation          | Standalone Python DAG scheduler and failure simulation   |
| Financial correctness   | Partition-independent banking reconciliation             |

## **1.2 Carry forward our banking engineering assets**

| Existing asset                          | Lesson 14 application                              |
| --------------------------------------- | -------------------------------------------------- |
| M01 original 100-row golden baseline    | Independent financial correctness controls         |
| M01 original 20,000-row normal workload | Task scheduling and partition experiments          |
| Lesson 09 parameterized notebook        | Reproducible execution parameters                  |
| Lesson 11 governed hierarchy            | Governed source and destination boundaries         |
| M02 local integration package           | Source integrity and reconciliation evidence       |
| Lesson 13 distributed simulation        | Partition processing and exact partial aggregation |

The original golden financial controls remain unchanged.

| Business date | Currency | Count | Net amount |
| ------------- | -------- | ----- | ---------- |
| 2026-12-25    | SGD      | 25    | 115.0000   |
| 2026-12-25    | USD      | 25    | -140.0000  |
| 2026-12-26    | SGD      | 25    | 365.0000   |
| 2026-12-26    | USD      | 25    | -390.0000  |

The scheduler must preserve these results regardless of task execution order, partition count, retries or applicable recomputation.

## **1.3 Lesson 13 versus Lesson 14**

**Lesson 13 — Distributed computing architecture**

What are drivers, executors, partitions, lineage and shuffle?

**Lesson 14 — Execution coordination**

How are jobs constructed, stages scheduled, tasks launched and failures recovered?

**Subsequent Spark engineering**

Partition optimization, shuffle, memory management and structured query execution.

# **2. Spark execution fundamentals and terminology**

## **2.1 The execution hierarchy**

Spark organizes distributed execution into several levels.

Spark application

**Job 0**

Stage 0

Task 0

Task 1

Task 2

Stage 1

Task 0

Task 1

Task 2

**Job 1**

Stage 2

Task 0

Task 1

Task 2

Stage 3

Task 0

Task 1

Task 2

Conceptual hierarchy. Shuffle stages can also be reused across jobs, so actual stage ownership is not strictly a tree.

| Execution unit | Meaning                                                           |
| -------------- | ----------------------------------------------------------------- |
| Application    | Entire Spark program and its associated execution context         |
| Job            | Submitted computation requiring a result                          |
| Stage          | Collection of partition computations with compatible dependencies |
| Task set       | Collection of tasks submitted for a stage attempt                 |
| Task           | Logical partition-processing computation                          |
| Task attempt   | Individual execution of a logical task                            |
| Executor       | Process or managed execution resource running tasks               |
| Partition      | Logical subdivision of a distributed dataset                      |

## **2.2 Logical identity versus physical execution identity**

This distinction becomes critical during failure recovery.

Suppose stage 3 contains partition 7.

The first execution attempt fails. Spark schedules another attempt on a different executor.

```plaintext
Logical computation:
    Stage 3
    Partition 7

Physical executions:
    Attempt 0 → Executor A → FAILED
    Attempt 1 → Executor B → SUCCESS
```

There is still only one required logical partition result.

The scheduler must distinguish between:

- Stage ID.
- Stage attempt ID.
- Partition ID or task index.
- Task attempt number.
- Unique task ID.
- Executor ID.

Two successful physical attempts must not automatically become two accepted logical contributions.

This principle is especially important for financial aggregation and speculative execution.

## **2.3 Spark jobs versus Databricks Jobs**

| Spark job                                     | Databricks Lakeflow Job                                       |
| --------------------------------------------- | ------------------------------------------------------------- |
| Internal computation submitted to Spark       | Workflow orchestration object                                 |
| Often triggered by a DataFrame action         | Triggered manually, by schedule or other supported mechanisms |
| Contains Spark stages                         | Contains workflow tasks                                       |
| Managed by Spark execution scheduling         | Managed by Databricks workflow orchestration                  |
| Typically associated with a Spark application | May invoke multiple notebooks and compute resources           |

A single Databricks notebook task may trigger numerous Spark jobs.

Similarly, a single SQL query can trigger multiple internal jobs because of subqueries, adaptive execution or supporting computations.

## **2.4 Running example**

We will use the following financial aggregation throughout the lesson.

```python
from pyspark.sql import functions as F

result = (
    transactions
    .filter(F.col("status") == "POSTED")
    .select(
        "business_date",
        "currency",
        "signed_amount"
    )
    .groupBy("business_date", "currency")
    .agg(
        F.count("*").alias("transaction_count"),
        F.sum("signed_amount").alias("net_amount")
    )
)

result.collect()
```

The final `collect()` requests the execution of the computation.

Internally, Spark may need to:

1. Analyze and optimize the structured query.
2. Construct physical execution operators.
3. Identify shuffle dependencies.
4. Create executable stages.
5. Submit partition tasks.
6. Allocate execution resources.
7. Monitor task completion.
8. Recover failed work.
9. Return the final result.

# **3. Problem statement — Scheduling a distributed banking workload**

Suppose our 20,000 original transactions are divided into eight input partitions.

Each partition contains 2,500 records.

We have two executors, each capable of running two ordinary CPU-bound tasks concurrently.

\\[ Slots=2\times2=4 \\]

The first stage requires eight tasks.

\\[ Waves=\left\lceil\frac{8}{4}\right\rceil=2 \\]

After partial aggregation, the intermediate states must be redistributed into four destination partitions.

A downstream aggregation stage therefore requires four tasks in this illustrative execution.

**Stage 0 — Eight input partitions**

P0

2,500 rows

P1

2,500 rows

P2

2,500 rows

P3

2,500 rows

P4

2,500 rows

P5

2,500 rows

P6

2,500 rows

P7

2,500 rows

Shuffle boundary

**Stage 1 — Four destination partitions**

R0

R1

R2

R3

Exact financial reconciliation

Now introduce failures.

| Failure scenario             | Scheduler requirement                               |
| ---------------------------- | --------------------------------------------------- |
| Input partition task fails   | Retry the required partition                        |
| Executor disappears          | Recover unfinished tasks and unavailable outputs    |
| Shuffle output disappears    | Recompute required upstream output                  |
| Slow task delays stage       | Consider speculative execution where supported      |
| Duplicate successful attempt | Accept one logical result                           |
| Persistent computation error | Stop after the applicable retry policy              |
| Driver failure               | Rely on application or workflow recovery mechanisms |

The fundamental correctness condition is:

\\[ Result\_{normal}=Result\_{recovered} \\]

For a financial pipeline, successful recovery means more than finishing execution. It means producing exactly the same valid business result.

# **4. Spark driver and scheduler internal architecture**

## **4.1 Driver component architecture**

The Spark driver is not a single scheduling algorithm. It contains several cooperating components responsible for different levels of execution management.

PySpark / Scala / Spark SQL application

**Spark driver**

SparkSession / SparkContext

**DAGScheduler**

Jobs · stages · dependencies · recovery

**TaskSchedulerImpl**

TaskSetManager A

TaskSetManager B

FIFO / FAIR scheduling pools

SchedulerBackend

MapOutputTracker

Shuffle metadata

ListenerBus

Execution events

BlockManagerMaster

Block locations

ExecutorAllocationManager

Dynamic allocation

**Executor 1**

Task runners

**Executor 2**

Task runners

**Executor 3**

Task runners

Conceptual Apache Spark classic execution architecture. Optional components and Databricks-managed implementations vary by runtime.

## **4.2 Component responsibilities**

| Component                   | Primary responsibility                              |
| --------------------------- | --------------------------------------------------- |
| `SparkContext`              | Application-level execution context                 |
| `DAGScheduler`              | High-level job and stage scheduling                 |
| `TaskSchedulerImpl`         | Low-level task scheduling                           |
| `TaskSetManager`            | Task attempts and execution state for a task set    |
| `SchedulerBackend`          | Interface between scheduler and execution resources |
| `MapOutputTrackerMaster`    | Shuffle map-output metadata                         |
| `BlockManagerMaster`        | Distributed block metadata                          |
| `LiveListenerBus`           | Asynchronous execution event delivery               |
| `ExecutorAllocationManager` | Dynamic executor allocation where enabled           |
| `Executor`                  | Actual task execution                               |

The architectural separation between high-level scheduling and low-level task execution is fundamental.

The DAG scheduler does not need to directly implement every cluster manager's resource allocation protocol.

The task scheduler does not need to independently reconstruct the entire logical query plan.

## **4.3 SparkContext internals**

`SparkContext` initializes and coordinates the traditional Spark application environment.

Conceptually:

```scala
class SparkContext {

    val schedulerBackend: SchedulerBackend

    val taskScheduler: TaskScheduler

    val dagScheduler: DAGScheduler

    val listenerBus: LiveListenerBus

}
```

This is simplified pseudocode, not the exact Apache Spark class definition.

When an application requests an RDD computation, SparkContext provides methods such as `runJob()`.

Conceptual execution:

```scala
sc.runJob(
    rdd,
    partitionFunction,
    partitions
)
```

The requested RDD, function and partitions become inputs to the scheduling process.

For DataFrame and SQL operations, the structured execution engine constructs physical operators that ultimately invoke the relevant distributed execution mechanisms.

Spark Connect adds a remote client-server boundary, but server-side execution still requires coordination of the computation.

## **4.4 DAGScheduler**

The `DAGScheduler` is responsible for organizing computation dependencies into executable stages.

Its major responsibilities include:

- Receiving job submissions.
- Discovering shuffle dependencies.
- Constructing and reusing stages.
- Tracking active jobs.
- Identifying missing parent stages.
- Submitting ready stages.
- Processing task completion events.
- Handling shuffle output loss.
- Coordinating failed stage resubmission.

Important conceptual state includes:

| State                 | Purpose                                           |
| --------------------- | ------------------------------------------------- |
| `activeJobs`          | Jobs currently being processed                    |
| `jobIdToActiveJob`    | Job identifier to job state                       |
| `stageIdToStage`      | Stage identifier to stage metadata                |
| `shuffleIdToMapStage` | Shuffle dependency to associated map stage        |
| `waitingStages`       | Stages waiting for dependencies                   |
| `runningStages`       | Stages currently executing                        |
| `failedStages`        | Stages requiring failure handling or resubmission |

Exact fields and implementations can vary between Spark releases.

## **4.5 Event-driven scheduling**

The DAGScheduler uses an event-driven architecture.

Rather than allowing every task completion callback to independently mutate all scheduling state, important scheduling events are processed through a scheduling event loop.

Job submittedScheduler event queueTask completedExecutor lostStage resubmissionrequestedDAGScheduler eventprocessingUpdate scheduling stateSubmit ready tasks or stages

This architecture helps coordinate concurrent execution events while maintaining consistent scheduler state.

The event loop does not perform all distributed data processing itself. Executors perform the actual task computations.

## **4.6 ActiveJob**

An `ActiveJob` represents the execution state associated with a submitted Spark job.

Conceptually:

```scala
class ActiveJob(
    jobId: Int,
    finalStage: Stage,
    listener: JobListener,
    properties: Properties
)
```

It tracks information such as:

- Job identity.
- Final stage.
- Required result partitions.
- Completed result partitions.
- Job completion state.
- Associated job properties.
- Result or completion callbacks.

Suppose a result stage has four output partitions.

**ActiveJob 42**

3 of 4 results complete

Result 0

Result 1

Result 2

Result 3

Job remains active until all required results complete.

The job does not become successful simply because most tasks have completed.

## **4.7 ShuffleMapStage**

A `ShuffleMapStage` computes output associated with a shuffle dependency.

Its tasks produce shuffle data consumed by downstream stages.

For example:

```plaintext
Input partitions
    ↓
Scan and filter
    ↓
Partial aggregation
    ↓
ShuffleMapStage output
```

The stage's completion depends on the availability of the required shuffle map outputs.

A completed shuffle map stage may need to be partially recomputed if its output becomes unavailable.

## **4.8 ResultStage**

A `ResultStage` computes the final partition results required by a submitted job.

For our banking example:

```plaintext
Shuffle input
    ↓
Merge partial aggregates
    ↓
Final date-currency totals
    ↓
Return required results
```

Not every result stage returns a large dataset to the driver.

The actual result depends on the submitted action and its execution function.

## **4.9 ShuffleMapStage versus ResultStage**

| Characteristic       | ShuffleMapStage           | ResultStage                           |
| -------------------- | ------------------------- | ------------------------------------- |
| Primary output       | Shuffle data              | Job-specific result                   |
| Typical task         | ShuffleMapTask            | ResultTask                            |
| Output consumed by   | Downstream stages         | Job completion mechanism              |
| Reuse across jobs    | Possible                  | Generally associated with job results |
| Lost output handling | May require recomputation | Depends on job and output semantics   |

# **5. Deep technical engineering — DAG construction and task scheduling**

## **5.1 Logical plan DAG versus stage DAG**

There are several different graphs inside Spark.

They should not be treated as identical.

**Logical plan**

Read → Filter → Project → Aggregate

**Physical execution plan**

Scan → Filter → Partial HashAggregate → Exchange → Final HashAggregate

**RDD or execution dependencies**

Partition computation relationships and shuffle dependencies

**Stage dependency DAG**

ShuffleMapStage 0 → ResultStage 1

The Catalyst optimizer operates on structured query plans.

The DAGScheduler operates on executable computation dependencies.

Adaptive Query Execution introduces additional runtime planning and query-stage concepts, which are related to but not identical to DAGScheduler stages.

## **5.2 Stage dependency construction**

Consider the following computation.

```python
transactions = spark.read.parquet(transaction_path)

accounts = spark.read.parquet(account_path)

result = (
    transactions
    .join(accounts, "account_id")
    .groupBy("branch_id", "currency")
    .agg(F.sum("signed_amount"))
)
```

Assuming a shuffle-based join and subsequent aggregation, a representative stage DAG is:

Stage 0: Scan transactionsStage 2: Join and partialaggregationStage 1: Scan accountsStage 3: Final aggregation

Stages 0 and 1 are independent.

Stage 2 cannot execute its required shuffle-dependent computation until the relevant upstream outputs are available.

Stage 3 depends on stage 2.

The actual plan could be different if Spark selects a broadcast join or applies adaptive optimization.

## **5.3 Simplified stage construction algorithm**

```python
def discover_shuffle_dependencies(rdd):

    visited = set()
    shuffle_dependencies = []

    def visit(node):

        if node in visited:
            return

        visited.add(node)

        for dependency in node.dependencies:

            if dependency.is_shuffle:

                shuffle_dependencies.append(
                    dependency
                )

            else:

                visit(dependency.parent)

    visit(rdd)

    return shuffle_dependencies
```

The algorithm traverses narrow dependencies until it encounters shuffle boundaries.

A complete implementation recursively constructs parent stages and reuses previously registered shuffle stages where applicable.

This is educational pseudocode, not the actual Spark source implementation.

## **5.4 Stage readiness**

Let a stage DAG be:

\\[ G=(V,E) \\]

Where:

- \\(V\\) is the set of stages.
- \\(E\\) is the set of dependency edges.

For a stage \\(s\\), let \\(Parents(s)\\) be its required parent stages.

A simplified readiness condition is:

\\[ Ready(s)= \bigwedge\_{p\in Parents(s)} Available(p) \\]

The scheduler must consider output availability, not merely whether a parent stage once completed.

If shuffle output disappears, a previously satisfied dependency may become unsatisfied.

## **5.5 Topological scheduling**

For an ordinary acyclic dependency graph, a topological ordering ensures that each dependency appears before its dependent stage.

```python
from collections import deque

def topological_order(graph):

    indegree = {
        node: 0
        for node in graph
    }

    for children in graph.values():

        for child in children:
            indegree[child] += 1

    ready = deque(
        node
        for node, degree in indegree.items()
        if degree == 0
    )

    result = []

    while ready:

        node = ready.popleft()
        result.append(node)

        for child in graph[node]:

            indegree[child] -= 1

            if indegree[child] == 0:
                ready.append(child)

    if len(result) != len(graph):
        raise ValueError("Cyclic dependency")

    return result
```

Example:

```python
graph = {
    0: [2],
    1: [2],
    2: [3],
    3: []
}

print(topological_order(graph))
```

Expected:

```plaintext
[0, 1, 2, 3]
```

Complexity:

\\[ Time=O(|V|+|E|) \\]

\\[ Space=O(|V|+|E|) \\]

Spark's scheduler is more sophisticated because it must handle shared stages, cached partitions, retries, cancellation and changing output availability.

## **5.6 Job submission lifecycle**

ExecutorSchedulerBackendTaskSchedulerImplDAGSchedulerSparkContextApplicationExecutorSchedulerBackendTaskSchedulerImplDAGSchedulerSparkContextApplicationRequest computationSubmit jobCreate job and discover stagesFind missing parent stagesSubmit TaskSetCreate TaskSetManagerRequest scheduling offersAvailable executor resourcesSelected task descriptionsLaunch tasksTask status updatesTask completionCompletion eventUpdate stage and job stateComplete requested computation

This is a simplified sequence for conventional Spark execution.

## **5.7 TaskSchedulerImpl**

`TaskSchedulerImpl` coordinates task execution below the DAG scheduling layer.

Its responsibilities include:

- Receiving task sets.
- Maintaining scheduling pools.
- Processing executor resource offers.
- Selecting runnable tasks.
- Tracking task-to-executor assignments.
- Handling executor additions and removals.
- Processing task status updates.
- Coordinating speculative execution.
- Reporting task outcomes to DAGScheduler.

Conceptual interface:

```scala
trait TaskScheduler {

    def submitTasks(taskSet: TaskSet): Unit

    def cancelTasks(
        stageId: Int,
        interruptThread: Boolean
    ): Unit

}
```

The scheduler interacts with a backend rather than directly assuming a particular infrastructure deployment.

## **5.8 TaskSet**

A task set represents a collection of tasks submitted for a particular stage attempt.

Conceptually:

```scala
class TaskSet(
    tasks: Array[Task[_]],
    stageId: Int,
    stageAttemptId: Int,
    priority: Int,
    properties: Properties
)
```

A stage containing eight required partitions may submit a task set containing eight tasks.

If only selected shuffle outputs are missing during recovery, a later task set may contain fewer tasks.

## **5.9 TaskSetManager**

`TaskSetManager` maintains execution state for a submitted task set.

Important responsibilities include:

| Responsibility         | Explanation                                        |
| ---------------------- | -------------------------------------------------- |
| Pending tasks          | Tasks that still require execution                 |
| Running attempts       | Currently executing physical attempts              |
| Successful tasks       | Logical tasks with accepted results                |
| Failure counts         | Applicable retry tracking                          |
| Locality queues        | Tasks organized by preferred locations             |
| Speculative candidates | Slow-running tasks eligible for duplicate attempts |
| Resource offers        | Selecting suitable tasks for offered resources     |

A simplified logical state machine is:

PENDING

RUNNING ATTEMPT

SUCCESS

Accept logical result

FAILURE

Retry or abort according to policy

This diagram describes logical task handling rather than reproducing Spark's exact task-state enumeration.

## **5.10 Task serialization**

Before a task can execute remotely, Spark must transfer sufficient information for its computation.

This can include:

- Serialized computation functions.
- Partition descriptors.
- Stage metadata.
- Task-local properties.
- References to broadcast variables.
- Dependency information.

Consider:

```python
large_lookup = {
    i: str(i)
    for i in range(1_000_000)
}

rdd.map(
    lambda x: large_lookup.get(x)
)
```

Capturing a large object inside a task closure can increase serialization and distribution overhead.

For traditional Spark, broadcast variables may be appropriate for some read-only lookup data.

```python
lookup = sc.broadcast(large_lookup)

result = rdd.map(
    lambda x: lookup.value.get(x)
)
```

For structured banking workloads, a DataFrame broadcast join is often a more appropriate abstraction.

```python
result = transactions.join(
    F.broadcast(currency_reference),
    "currency"
)
```

Only broadcast datasets that are suitable for the available execution memory.

## **5.11 SchedulerBackend**

The `SchedulerBackend` provides an abstraction over execution infrastructure.

Conceptually:

```scala
trait SchedulerBackend {

    def start(): Unit

    def stop(): Unit

    def reviveOffers(): Unit

    def defaultParallelism(): Int

}
```

Different deployment environments can implement different backend behavior.

Examples include local execution and coarse-grained distributed executor management.

Databricks-managed compute may incorporate additional infrastructure and scheduling mechanisms that are not exposed through the public Spark API.

## **5.12 Executor registration**

In a conventional coarse-grained deployment, an executor establishes communication with the driver-side backend.

Task schedulerDriver backendExecutor backendCluster managerTask schedulerDriver backendExecutor backendCluster managerStart executor processRegister executor and resourcesRecord executor metadataRegistration responseNotify available executorPresent resource offerSelected tasksLaunch tasks

Executor metadata may include:

- Executor ID.
- Host information.
- Available CPU resources.
- Resource profile.
- Supported custom resources.
- Communication endpoint.

## **5.13 Resource offers**

A resource offer describes available execution capacity.

Suppose:

| Executor | Free CPU cores | Free GPUs |
| -------- | -------------- | --------- |
| E1       | 4              | 0         |
| E2       | 2              | 1         |
| E3       | 0              | 0         |

A CPU task requiring one core could potentially execute on E1 or E2.

A task requiring one GPU could execute only on a suitable GPU-enabled executor such as E2.

Task eligibility depends on resources, scheduling policy, locality and other constraints.

## **5.14 Resource scheduling mathematics**

If an executor has \\(C\\) available CPU cores and each task requires \\(c\\) cores:

\\[ Slots=\left\lfloor\frac{C}{c}\right\rfloor \\]

For eight cores:

| CPUs required per task | Maximum CPU-based concurrent tasks |
| ---------------------- | ---------------------------------- |
| 1                      | 8                                  |
| 2                      | 4                                  |
| 3                      | 2                                  |
| 4                      | 2                                  |
| 8                      | 1                                  |

For heterogeneous executors:

\\[ TotalSlots= \sum\_{i=1}^{E} \left\lfloor\frac{C_i}{c}\right\rfloor \\]

This is an upper bound based only on CPU resources. Other resource constraints can reduce effective concurrency.

## **5.15 Task launch and execution**

A conventional executor task runner performs operations broadly resembling:

```plaintext
Receive task description
    ↓
Deserialize task
    ↓
Initialize TaskContext
    ↓
Acquire required execution resources
    ↓
Execute partition computation
    ↓
Produce result or shuffle output
    ↓
Serialize completion information
    ↓
Report task status and metrics
    ↓
Release task resources
```

`TaskContext` provides access to task-level execution information and completion mechanisms.

Traditional PySpark example:

```python
from pyspark import TaskContext

def inspect_partition(records):

    ctx = TaskContext.get()

    rows = sum(1 for _ in records)

    yield {
        "stage_id": ctx.stageId(),
        "partition_id": ctx.partitionId(),
        "attempt_number": ctx.attemptNumber(),
        "task_attempt_id": ctx.taskAttemptId(),
        "rows": rows
    }
```

```python
metadata = (
    transactions.rdd
    .mapPartitions(inspect_partition)
    .collect()
)
```

This example requires traditional PySpark RDD support and is not intended for Spark Connect or restricted serverless compute.

# **6. Scheduling policies, elasticity and failure recovery**

## **6.1 Locality-aware scheduling**

Spark can prefer execution resources located near the data required by a task.

| Locality level  | Meaning                                            |
| --------------- | -------------------------------------------------- |
| `PROCESS_LOCAL` | Required data is available in the executor process |
| `NODE_LOCAL`    | Required data is available on the same host        |
| `NO_PREF`       | Task has no particular location preference         |
| `RACK_LOCAL`    | Data is available on the same rack                 |
| `ANY`           | Task may run on any suitable executor              |

Waiting briefly for a preferred executor can sometimes reduce data movement.

Waiting too long can leave available resources idle.

This trade-off motivates delay scheduling.

## **6.2 Delay scheduling mathematics**

Suppose a task has two execution alternatives:

| Alternative                           | Waiting time | Data transfer | Computation |
| ------------------------------------- | ------------ | ------------- | ----------- |
| Preferred local executor              | 2 s          | 0 s           | 5 s         |
| Immediately available remote executor | 0 s          | 4 s           | 5 s         |

Local execution:

\\[ T\_{local}=2+0+5=7s \\]

Remote execution:

\\[ T\_{remote}=0+4+5=9s \\]

Waiting is beneficial in this example.

However, if the local executor requires ten seconds of waiting:

\\[ T\_{local}=10+5=15s \\]

Immediate remote execution becomes preferable.

### **Locality scheduling trade-off**

Wait for local executor

2s

Remote transfer overhead

4s

Computation duration

5s

Wait for locality

7s

Execute remotely

9s

**Waiting for locality is faster in this model.**

Illustrative cost model, not Spark's exact locality scheduling algorithm.

## **6.3 FIFO scheduling**

FIFO stands for First In, First Out.

In Spark's FIFO scheduling mode, earlier submitted jobs generally receive priority when runnable tasks compete for resources within the application.

Suppose two jobs share four task slots.

- Job A: eight tasks.
- Job B: four tasks.
- Each task takes two seconds.

### **Illustrative FIFO scheduling**

Slot

0–2s

2–4s

4–6s

1

A

A

B

2

A

A

B

3

A

A

B

4

A

A

B

Job A completes at 4s. Job B completes at 6s, assuming both are ready and A retains scheduling priority.

FIFO does not necessarily mean every earlier job must completely finish before any later job can execute. Available capacity and runnable task dependencies also matter.

## **6.4 FAIR scheduling**

FAIR scheduling distributes execution opportunities among competing jobs or scheduling pools.

### **Illustrative FAIR scheduling**

Slot

0–2s

2–4s

4–6s

1

A

A

A

2

A

A

A

3

B

B

A

4

B

B

A

Job B completes at 4s and Job A at 6s in this simplified equal-share example.

The total amount of work is unchanged.

The difference is how completion latency is distributed among competing jobs.

## **6.5 Scheduler pools**

FAIR scheduler pools allow different workload categories to receive different scheduling priorities.

For an enterprise bank:

| Pool         | Workload                 | Illustrative weight | Minimum share |
| ------------ | ------------------------ | ------------------- | ------------- |
| `regulatory` | Regulatory reporting     | 4                   | 4             |
| `settlement` | Financial reconciliation | 3                   | 2             |
| `analytics`  | Business analytics       | 2                   | 1             |
| `research`   | Exploratory processing   | 1                   | 0             |

Example traditional Spark allocation configuration:

```xml
<allocations>

    <pool name="regulatory">
        <schedulingMode>FAIR</schedulingMode>
        <weight>4</weight>
        <minShare>4</minShare>
    </pool>

    <pool name="settlement">
        <schedulingMode>FAIR</schedulingMode>
        <weight>3</weight>
        <minShare>2</minShare>
    </pool>

    <pool name="analytics">
        <schedulingMode>FAIR</schedulingMode>
        <weight>2</weight>
        <minShare>1</minShare>
    </pool>

    <pool name="research">
        <schedulingMode>FIFO</schedulingMode>
        <weight>1</weight>
        <minShare>0</minShare>
    </pool>

</allocations>
```

Configure compatible traditional Spark applications before initialization:

```python
spark = (
    SparkSession.builder
    .master("local[8]")
    .config("spark.scheduler.mode", "FAIR")
    .config(
        "spark.scheduler.allocation.file",
        "/path/fairscheduler.xml"
    )
    .getOrCreate()
)
```

Assign a job to a pool using thread-local job properties:

```python
sc = spark.sparkContext

sc.setLocalProperty(
    "spark.scheduler.pool",
    "settlement"
)

try:
    result = transactions.count()
finally:
    sc.setLocalProperty(
        "spark.scheduler.pool",
        None
    )
```

These settings may not be available in Databricks serverless environments.

## **6.6 Weighted resource allocation model**

For continuously backlogged pools, a simplified proportional allocation model is:

\\[ Share_i= \frac{w_i}{\sum_jw_j} \\]

With 40 available task slots and weights 4, 3, 2 and 1:

### **Weighted scheduling allocation**

Total task slots

## **40**

Regulatory

16 slots

Settlement

12 slots

Analytics

8 slots

Research

4 slots

Idealized proportional allocation. Spark FAIR scheduling also considers minimum shares, running tasks, demand and resource availability.

FAIR scheduling pools are not security isolation boundaries or guaranteed infrastructure reservations.

Critical banking workloads may require separate compute resources rather than relying exclusively on scheduler weights.

## **6.7 Dynamic allocation**

Dynamic allocation adjusts the number of executors associated with an application according to workload demand and applicable configuration.

Pending task backlog increases

ExecutorAllocationManager requests capacity

E1

E2

E3

E4

Work completes; executors become idle

Eligible idle executors are removed

Relevant conventional Spark configuration includes:

| Configuration                                              | Purpose                                                       |
| ---------------------------------------------------------- | ------------------------------------------------------------- |
| `spark.dynamicAllocation.enabled`                          | Enable dynamic allocation                                     |
| `spark.dynamicAllocation.minExecutors`                     | Minimum executor target                                       |
| `spark.dynamicAllocation.maxExecutors`                     | Maximum executor target                                       |
| `spark.dynamicAllocation.initialExecutors`                 | Initial executor target                                       |
| `spark.dynamicAllocation.schedulerBacklogTimeout`          | Initial backlog threshold                                     |
| `spark.dynamicAllocation.sustainedSchedulerBacklogTimeout` | Sustained backlog threshold                                   |
| `spark.dynamicAllocation.executorIdleTimeout`              | Idle executor removal threshold                               |
| `spark.dynamicAllocation.shuffleTracking.enabled`          | Track shuffle dependencies for applicable allocation behavior |

Dynamic allocation requires an appropriate mechanism for preserving or safely handling shuffle data when executors are removed.

## **6.8 Dynamic allocation versus Databricks autoscaling**

| Spark dynamic allocation                               | Databricks autoscaling                                 |
| ------------------------------------------------------ | ------------------------------------------------------ |
| Application executor allocation mechanism              | Managed compute infrastructure scaling                 |
| Requests or removes executor resources                 | Adjusts underlying compute capacity                    |
| Controlled by Spark and cluster integration            | Controlled by Databricks compute policies and services |
| May require explicit configuration                     | Depends on selected compute type                       |
| Does not independently create arbitrary infrastructure | Integrates with managed provisioning                   |

Databricks serverless resource management is largely abstracted from the user.

Do not assume that setting traditional Spark allocation parameters will control serverless infrastructure.

## **6.9 Autoscaling and short workloads**

Consider a workload requiring 32 task slots for optimal parallel execution.

Initial capacity is eight slots.

Additional resources become available after 45 seconds.

If the entire workload completes in 30 seconds using the initial capacity, the additional resources arrive too late to improve that execution.

Autoscaling is most useful when workload duration and demand justify provisioning overhead.

## **6.10 Speculative execution**

Speculative execution can launch an additional attempt of a slow-running task.

Its purpose is to reduce the effect of stragglers when redundant execution is likely to finish sooner.

### **Speculative task execution**

Illustrative timeline: original attempt C.0 would finish at 20s. Speculative attempt C.1 starts at 7s and completes at 11s.

Without speculation:

\\[ T\_{stage}=20s \\]

With successful speculation:

\\[ T\_{stage}=11s \\]

The stage latency reduction is:

\\[ \frac{20-11}{20}\times100=45\\% \\]

However, redundant execution consumes additional resources.

Speculation may not help when a task is slow because its partition genuinely contains much more data. Both attempts could perform the same expensive work.

## **6.11 Speculation configuration**

Common conventional Spark settings include:

| Configuration                      | Purpose                                               |
| ---------------------------------- | ----------------------------------------------------- |
| `spark.speculation`                | Enable speculative execution                          |
| `spark.speculation.interval`       | Speculation evaluation interval                       |
| `spark.speculation.multiplier`     | Runtime threshold multiplier                          |
| `spark.speculation.quantile`       | Completed-task fraction used in eligibility decisions |
| `spark.speculation.minTaskRuntime` | Minimum applicable task runtime                       |

Modern Spark versions can include additional efficiency-based speculation criteria.

Do not assume a single threshold completely describes the current implementation.

## **6.12 Speculation versus retry**

| Retry                                    | Speculation                                          |
| ---------------------------------------- | ---------------------------------------------------- |
| Usually follows a failed or lost attempt | Can occur while an original attempt is running       |
| Replaces unsuccessful execution          | Introduces redundant concurrent execution            |
| Reliability-oriented                     | Latency-oriented                                     |
| May use another executor                 | Usually requires another suitable execution location |
| One logical result required              | One logical result required                          |

## **6.13 Task failure and retry**

A task can fail for many reasons:

- Temporary network failure.
- Executor process failure.
- Serialization failure.
- Memory exhaustion.
- Application exception.
- Missing input.
- Invalid data.
- Shuffle fetch failure.

Spark does not handle every failure identically.

For applicable ordinary task failures, `spark.task.maxFailures` controls the number of consecutive counted failures permitted for a particular task before the job is abandoned.

The conventional Apache Spark default is four, although runtime policies can differ.

This is not equivalent to four retries after the initial failure.

## **6.14 Retry mathematics**

Suppose each task attempt has an independent failure probability \\(q\\).

With at most \\(A\\) attempts:

\\[ P(success)=1-q^A \\]

If:

\\[ q=0.1,\quad A=4 \\]

Then:

\\[ P(success)=1-0.1^4=0.9999 \\]

The expected number of attempts is:

\\[ E[A]=\sum\_{k=0}^{A-1}q^k \\]

\\[ E[A]=1+0.1+0.01+0.001=1.111 \\]

### **Task retry reliability model**

Failure probability per attempt10%

Maximum attempts4

Required logical tasks1,000

Individual task success

# **99.9900%**

All tasks succeed

# **90.483%**

Expected attempts per task

# **1.111**

Expected exhausted tasks

# **0.100**

Assumes independent, identically distributed failures. Real executor failures and deterministic defects can be correlated.

The distinction between individual task reliability and whole-job reliability becomes important at scale.

## **6.15 Executor failure**

Suppose executor E2 disappears during a banking aggregation.

**E1**

Available

**E2**

Lost

**E3**

Available

Driver processes executor-loss information

Identify affected running tasks

Identify unavailable output blocks

Reschedule required computation

The consequences depend on what data was lost.

| Lost resource                  | Possible consequence                                        |
| ------------------------------ | ----------------------------------------------------------- |
| Running task                   | Reschedule the task                                         |
| Cached partition               | Recompute from lineage                                      |
| Shuffle output                 | Recompute required upstream map output                      |
| Executor-local temporary state | Reconstruct or abandon according to computation             |
| Durable Delta table            | Normally remains available independently of executor memory |

Shuffle output may survive executor removal under supported shuffle-preservation mechanisms. Executor loss does not always imply shuffle data loss.

## **6.16 Shuffle fetch failure**

A shuffle fetch failure occurs when a downstream task cannot retrieve required upstream shuffle data.

This can require recovery across stage boundaries.

Available executorDAGSchedulerShuffle outputDownstream reduce taskAvailable executorDAGSchedulerShuffle outputDownstream reduce taskFetch required shuffle blockFetch failureReport FetchFailedIdentify affected shuffle outputInvalidate unavailable metadataRecompute required map outputReplacement shuffle output availableResubmit affected downstream workComplete result

A fetch failure is different from an ordinary deterministic exception in a task function.

It can invalidate the assumptions under which a downstream stage was submitted.

## **6.17 Stage attempt versus task attempt**

```plaintext
Stage 0, attempt 0
    Partition 0 → success
    Partition 1 → success
    Partition 2 → success

Stage 1, attempt 0
    Partition 0 → fetch failure

Stage 0, attempt 1
    Partition 1 → recomputed

Stage 1, attempt 1
    Required downstream work → completed
```

The exact resubmission scope depends on Spark's scheduling state, available shuffle outputs and runtime behavior.

The important distinction is that recovery may require a new stage attempt rather than simply retrying the downstream task unchanged.

# **7. Scheduling mathematics and critical-path analysis**

## **7.1 Critical path**

Consider the following hypothetical banking pipeline.

**Stage A**

Transaction scan

# **12s**

**Stage B**

Account scan

# **8s**

**Stage C — Join**

# **15s**

**Stage D — Aggregation**

# **6s**

Critical path A → C → D

# **33s**

If stages A and B execute concurrently with sufficient resources:

\\[ T\_{job}=\max(12,8)+15+6 \\]

\\[ T\_{job}=33s \\]

Optimizing stage B from eight seconds to four seconds does not improve the modeled job completion time.

Optimizing stage A from 12 seconds to six seconds changes the critical path:

\\[ T\_{job}=\max(6,8)+15+6=29s \\]

The critical path becomes B → C → D.

## **7.2 Critical-path algorithm**

For a stage \\(v\\) with duration \\(d(v)\\):

\\[ EF(v)=d(v)+ \max\_{u\in Parents(v)}EF(u) \\]

For root stages:

\\[ EF(v)=d(v) \\]

Python implementation:

```python
def critical_path(order, parents, duration):

    finish = {}

    for stage in order:

        parent_finish = max(
            (
                finish[parent]
                for parent in parents[stage]
            ),
            default=0
        )

        finish[stage] = (
            parent_finish + duration[stage]
        )

    return max(finish.values()), finish
```

This calculation assumes the specified stage durations already account for their internal execution costs and that sufficient resources exist for independent stages to overlap.

## **7.3 Work and span**

Two useful theoretical quantities are:

- Work \\(W\\): total computation across all tasks.
- Span \\(S\\): length of the longest dependency-constrained path.

For \\(P\\) equivalent processing resources:

\\[ T_P\geq\max\left(\frac{W}{P},S\right) \\]

Suppose:

\\[ W=320\ CPU\text{-}seconds \\]

\\[ S=25\ seconds \\]

With eight resources:

\\[ T_8\geq\max(40,25)=40s \\]

With 32 resources:

\\[ T\_{32}\geq\max(10,25)=25s \\]

Additional resources cannot eliminate the dependency-constrained critical path.

## **7.4 Stage makespan**

For independent tasks with durations \\(t_1,\ldots,t_n\\), an idealized lower bound is:

\\[ T\_{stage}\geq \max\left( \frac{\sum_i t_i}{P}, \max_i t_i \right) \\]

Consider task durations:

```plaintext
2, 2, 3, 3, 4, 4, 5, 13 seconds
```

Total work:

\\[ W=36s \\]

With four task slots:

\\[ T\_{stage}\geq\max(9,13)=13s \\]

The 13-second task is a lower bound regardless of how quickly the other tasks execute.

## **7.5 Interactive scheduling simulation**

### **Task scheduling and critical-path laboratory**

Input orderLongest task first

Available task slots4

Straggler duration

13s

Stage duration

# **16s**

Slot utilization

# **56.3%**

Lower bound

# **13.0s**

Slot 1

T0

T4

Slot 2

T1

T5

Slot 3

T2

T6

Slot 4

T3

T7

0s8.0s16s

Deterministic list-scheduling model with known task durations. Spark does not generally know exact future task durations, and this input-order policy is not Spark's application-level FIFO scheduler.

## **7.6 Scheduling overhead**

Assume each task introduces an illustrative scheduling overhead of 20 milliseconds.

| Tasks   | Aggregate scheduling work |
| ------- | ------------------------- |
| 100     | 2 seconds                 |
| 1,000   | 20 seconds                |
| 10,000  | 200 seconds               |
| 100,000 | 2,000 seconds             |

This represents aggregate overhead work, not necessarily elapsed wall-clock time.

A useful diagnostic ratio is:

\\[ OverheadRatio= \frac{SchedulingOverhead} {SchedulingOverhead+UsefulComputation} \\]

For a task requiring 20 ms of scheduling work and 10 ms of computation:

\\[ OverheadRatio=\frac{20}{30}=66.67\\% \\]

Tiny tasks can therefore create inefficient execution even when many resources are available.

# **8. Actual Python DAG scheduler and banking implementation**

## **8.1 Implementation artifact**

I recovered the existing M02 integration directory and Lesson 13 implementation, reused their original source verification and partition aggregation functions, and implemented a new two-stage scheduler simulation.

**Download Lesson 14 — DAG Scheduler and Execution Results**

Executable Python scheduler, failure simulations and actual regression evidence.

The implementation uses Python threads for concurrent task execution and the original Lesson 13 exact aggregation functions.

It is a standalone educational scheduler, not an implementation of the complete Apache Spark scheduler.

## **8.2 Implementation architecture**

Original M01 transaction fixtures

**Scheduler coordinator**

Stage descriptors · attempts · accepted outputs · events

**Stage 0 — Partial aggregation**

Worker 0

Worker 1

Worker 2

Worker 3

**Logical shuffle**

Deterministic CRC32 key routing

**Stage 1 — Final aggregation**

Reduce 0

Reduce 1

Reduce 2

Reduce 3

Compare with exact reference reconciliation

## **8.3 Stage descriptor**

The actual implementation defines a small immutable stage descriptor.

```python
from dataclasses import dataclass

@dataclass(frozen=True)
class Stage:

    id: int
    parents: tuple
    tasks: int
```

Our banking workload uses two stages.

```python
stages = [
    Stage(0, (), input_partitions),
    Stage(1, (0,), reduce_partitions)
]
```

Stage 1 depends on stage 0.

The current implementation executes this fixed dependency graph explicitly. It does not implement a general-purpose automatic DAG discovery algorithm.

The topological sorting algorithm in Section 5 is provided separately as an educational extension.

## **8.4 Scheduler state**

```python
class Scheduler:

    def __init__(
        self,
        workers=4,
        retries=3
    ):

        self.workers = workers
        self.retries = retries
        self.events = []

    def emit(self, event, **kwargs):

        self.events.append({
            "event": event,
            **kwargs
        })
```

The scheduler maintains:

| State              | Purpose                           |
| ------------------ | --------------------------------- |
| Worker count       | Maximum thread-pool concurrency   |
| Retry limit        | Maximum attempts per logical task |
| Event collection   | Execution evidence                |
| Pending partitions | Tasks requiring execution         |
| Attempt counters   | Physical execution tracking       |
| Accepted results   | One result per logical partition  |

The parameter named `retries` in the implementation is actually a maximum-attempt limit, including the initial attempt.

## **8.5 Actual task scheduling implementation**

```python
from collections import Counter
from concurrent.futures import (
    ThreadPoolExecutor,
    as_completed
)

def stage(self, s, fn, fail=None):

    self.emit(
        "stage_submitted",
        stage=s.id
    )

    accepted = {}
    pending = list(range(s.tasks))
    attempts = Counter()

    with ThreadPoolExecutor(
        max_workers=self.workers
    ) as pool:

        while pending:

            futures = {}

            for p in pending:

                attempts[p] += 1
                a = attempts[p]

                self.emit(
                    "task_submitted",
                    stage=s.id,
                    partition=p,
                    attempt=a
                )

                def work(p=p, a=a):

                    if fail and fail(p, a):
                        raise RuntimeError(
                            "injected task failure"
                        )

                    return fn(p)

                futures[pool.submit(work)] = (
                    p, a
                )

            pending = []

            for f in as_completed(futures):

                p, a = futures[f]

                try:
                    value = f.result()

                except Exception:

                    self.emit(
                        "task_failed",
                        stage=s.id,
                        partition=p,
                        attempt=a
                    )

                    if a >= self.retries:
                        raise

                    pending.append(p)

                else:

                    accepted[p] = value

                    self.emit(
                        "task_accepted",
                        stage=s.id,
                        partition=p,
                        attempt=a
                    )

    self.emit(
        "stage_completed",
        stage=s.id
    )

    return accepted
```

The key correctness mechanism is:

```python
accepted[p] = value
```

The output is indexed by logical partition identity.

It is not an append-only collection of every physical task attempt.

The implementation schedules failed tasks in another batch after processing the current batch of futures. Real Spark can reschedule tasks more dynamically.

## **8.6 Reuse of Lesson 13 aggregation**

The actual scheduler imports the existing Lesson 13 implementation.

```python
from simulate import (
    partial,
    combine,
    partition
)
```

This preserves the previously established monetary arithmetic:

```python
int(amount * 10000)
```

For our validated four-decimal fixtures, this represents monetary amounts as exact integer units.

For example:

\\[ 115.0000\times10000=1,150,000 \\]

The scheduler does not introduce a new floating-point financial calculation.

## **8.7 Logical shuffle implementation**

The scheduler routes aggregation keys using deterministic CRC32 hashing.

```python
import zlib

destination = (
    zlib.crc32(key.encode())
    % reduce_partitions
)
```

The actual reduce function is:

```python
def reduce(i):

    counts = Counter()
    units = Counter()

    for partial_counts, partial_units, _ in maps.values():

        for key, value in partial_counts.items():

            destination = (
                zlib.crc32(key.encode()) % r
            )

            if destination == i:

                counts[key] += value

                units[key] += partial_units[key]

    return dict(counts), dict(units), 0
```

This guarantees that all partial aggregation states for the same key are assigned to the same logical reduce partition.

The implementation scans in-memory partial states for each reduce partition. It does not implement network transport, serialized shuffle blocks or Spark's actual hash partitioning algorithm.

## **8.8 Injected task failure**

The first attempt of input partition zero is deliberately failed.

```python
lambda i, a: (
    scenario == "retry"
    and i == 0
    and a == 1
)
```

Expected execution:

```plaintext
Partition 0, attempt 1 → FAILED
Partition 0, attempt 2 → SUCCESS
```

All other input partitions execute normally.

The resulting reconciliation must match the reference result.

## **8.9 Lost shuffle output simulation**

The implementation deliberately removes one previously computed map output.

```python
del maps[0]

self.emit(
    "shuffle_lost",
    partition=0
)
```

It then recomputes the missing partition from the original input.

```python
maps[0] = partial(chunks[0])

self.emit(
    "map_recomputed",
    partition=0
)
```

This demonstrates recovery from logical output loss.

It does not physically terminate an executor or generate a real Spark `FetchFailed` exception.

## **8.10 Duplicate attempt simulation**

The implementation recomputes a successful partition and checks that the duplicate result is equivalent.

```python
duplicate = partial(chunks[0])

assert duplicate[:2] == maps[0][:2]

self.emit(
    "duplicate_discarded",
    partition=0
)
```

The duplicate output is not added to the financial result.

This tests the logical acceptance invariant associated with redundant task attempts.

It is not a concurrent speculative execution race.

## **8.11 Retry exhaustion**

A separate test deliberately fails every attempt.

```python
scheduler = Scheduler(retries=2)

try:

    scheduler.stage(
        Stage(0, (), 1),
        lambda i: 0,
        lambda i, a: True
    )

except RuntimeError:

    print("Retry exhaustion detected")

else:

    raise AssertionError(
        "Expected failure"
    )
```

The scheduler correctly terminates with an exception after exhausting the configured attempt limit.

This is essential for preventing infinite retries of deterministic failures.

# **9. SQL Server comparison and enterprise banking scenarios**

## **9.1 SQL Server versus Spark scheduling architecture**

**SQL Server**

Query execution coordinator

SQLOS scheduling

Worker 1

Worker 2

Worker 3

Worker 4

Parallel exchange operators

Typically coordinated within a database engine instance.

**Apache Spark**

DAGScheduler

TaskSchedulerImpl

Executor 1

Executor 2

Distributed shuffle

Coordinates partition work across execution processes.

## **9.2 Conceptual mapping**

| SQL Server                | Apache Spark                                         |
| ------------------------- | ---------------------------------------------------- |
| SQLOS scheduler           | Task scheduling and executor resources               |
| Worker thread             | Task execution thread                                |
| Parallel execution branch | Stage/operator execution region                      |
| Exchange operator         | Shuffle exchange                                     |
| MAXDOP                    | Related but not equivalent to task concurrency       |
| Resource Governor         | Scheduler pools and infrastructure resource policies |
| Query execution plan      | Physical Spark execution plan                        |
| Worker imbalance          | Task and partition skew                              |
| Extended Events           | SparkListener and execution event logs               |
| Query Store               | Historical query and execution diagnostics           |
| Query cancellation        | Job or job-group cancellation                        |

These are useful conceptual analogies, not one-to-one implementation equivalents.

## **9.3 SQL Server diagnostic example**

```sql
SELECT
    session_id,
    request_id,
    status,
    command,
    cpu_time,
    total_elapsed_time,
    dop,
    wait_type,
    blocking_session_id
FROM sys.dm_exec_requests
WHERE session_id <> @@SPID;
```

For SQLOS scheduler investigation:

```sql
SELECT
    scheduler_id,
    cpu_id,
    current_tasks_count,
    runnable_tasks_count,
    active_workers_count,
    work_queue_count
FROM sys.dm_os_schedulers
WHERE status = 'VISIBLE ONLINE';
```

These views provide insight into runnable work, worker pressure and execution state.

In Spark, similar performance questions require examining job, stage, task and executor metrics.

## **9.4 Enterprise banking workload prioritization**

Suppose a bank operates several concurrent analytical workloads.

| Workload              | Deadline   | Priority |
| --------------------- | ---------- | -------- |
| End-of-day settlement | 15 minutes | Critical |
| Regulatory reporting  | 60 minutes | Critical |
| Fraud analytics       | 5 minutes  | High     |
| Customer segmentation | 4 hours    | Medium   |
| Research experiments  | Flexible   | Low      |

A single shared compute environment may create resource contention between these workloads.

A proposed production architecture separates critical financial execution from exploratory processing.

Lakeflow Jobs and enterprise orchestration

**Critical compute**

Settlement

Regulatory

**Analytics compute**

Fraud analysis

Reporting

**Research compute**

Exploration

Experiments

Unity Catalog — governed banking datasets

Operational metrics · audit evidence · reconciliation controls

The separation is a proposed production design, not a deployed banking environment.

## **9.5 Financial task acceptance invariant**

Let \\(P\\) be the set of logical partitions.

For each partition \\(p\\), there may be multiple physical attempts:

\\[ A_p=\\{a_0,a_1,\ldots,a_n\\} \\]

The accepted output must satisfy:

\\[ |Accepted(A_p)|=1 \\]

For a successfully completed computation:

\\[ FinalResult= \bigoplus\_{p\in P}AcceptedOutput(p) \\]

The number of physical attempts can exceed the number of logical partitions.

The number of accepted logical contributions must not.

## **9.6 Duplicate financial contribution example**

Suppose:

| Partition | Net SGD  |
| --------- | -------- |
| P0        | 100.0000 |
| P1        | -35.0000 |
| P2        | 50.0000  |

Correct result:

\\[ 100-35+50=115 \\]

If a duplicate attempt of P0 is incorrectly appended:

\\[ 100+100-35+50=215 \\]

The computation completes successfully but produces a financially incorrect result.

This is why execution success and business correctness must be verified separately.

Spark's task acceptance and output commit mechanisms do not automatically guarantee exactly-once effects for arbitrary external systems.

# **10. Practical laboratories and actual execution evidence**

## **Laboratory 1 — Run the actual Lesson 14 implementation**

The new archive intentionally reuses the previous implementation packages.

Extract the existing M02 package, Lesson 13 package and Lesson 14 package into a common directory.

```plaintext
banking-labs/
├── m02/
│   ├── banking-m01/
│   ├── lesson09/
│   └── integrate.py
├── lesson13/
│   └── simulate.py
└── lesson14/
    ├── scheduler.py
    └── results.json
```

Run:

```bash
python lesson14/scheduler.py m02
```

To save a new execution evidence file:

```bash
python lesson14/scheduler.py m02 > execution-results.json
```

No third-party Python dependencies are required.

## **Laboratory 2 — Actual source integrity and regression results**

The implementation was executed against the original M01 fixtures recovered from the existing M02 directory.

Original source integrity

# **11/11**

Manifest-listed files verified

Financial execution scenarios

# **24/24**

Exact reference equality

Original dataset sizes

# **20,100**

100 golden + 20,000 normal

Retry exhaustion test

# **1/1**

Expected exception observed

The experiment used:

- Three input partition configurations: 1, 8 and 32.
- Four logical reduce partitions.
- Four concurrent worker threads.
- Two original datasets.
- Four execution scenarios per configuration.

The total number of financial comparison scenarios was:

\\[ 2\times3\times4=24 \\]

## **Laboratory 3 — Actual failure simulation results**

| Dataset | Input partitions | Normal | Task retry | Lost shuffle | Duplicate attempt |
| ------- | ---------------- | ------ | ---------- | ------------ | ----------------- |
| Golden  | 1                | PASS   | PASS       | PASS         | PASS              |
| Golden  | 8                | PASS   | PASS       | PASS         | PASS              |
| Golden  | 32               | PASS   | PASS       | PASS         | PASS              |
| Normal  | 1                | PASS   | PASS       | PASS         | PASS              |
| Normal  | 8                | PASS   | PASS       | PASS         | PASS              |
| Normal  | 32               | PASS   | PASS       | PASS         | PASS              |

All 24 scenarios produced exact reference equality.

The additional retry-exhaustion test also passed.

## **Laboratory 4 — Actual golden baseline reconciliation**

The golden baseline was compared against the original Lesson 09 reconciliation implementation.

| Business date | Currency | Records | Net amount | Result |
| ------------- | -------- | ------- | ---------- | ------ |
| 2026-12-25    | SGD      | 25      | 115.0000   | PASS   |
| 2026-12-25    | USD      | 25      | -140.0000  | PASS   |
| 2026-12-26    | SGD      | 25      | 365.0000   | PASS   |
| 2026-12-26    | USD      | 25      | -390.0000  | PASS   |

Every tested scheduler configuration preserved these controls.

## **Laboratory 5 — Normal workload reconciliation**

The original 20,000-row fixture contains 75 business-date and currency groups.

All 12 normal-workload scenarios matched the sequential reference calculation using the original Lesson 13 aggregation implementation.

The established currency totals from Lesson 13 are:

| Currency | Records | Net amount   |
| -------- | ------- | ------------ |
| EUR      | 3,183   | -15,941.9325 |
| GBP      | 3,083   | -16,388.5375 |
| JPY      | 3,225   | 8,315.2801   |
| SGD      | 7,221   | -16,593.9358 |
| USD      | 3,288   | 8,932.3016   |

02K4K6K8KEURGBPJPYSGDUSD

The current scheduler tests verify equality across all 75 individual groups, which is stronger than comparing only overall currency totals.

The normal workload reference is not an independently certified external financial ledger.

## **Laboratory 6 — Actual task retry evidence**

For the golden dataset with eight input partitions and four reduce partitions, the injected retry scenario recorded the following actual event counts.

| Event           | Count |
| --------------- | ----- |
| Job start       | 1     |
| Stage submitted | 2     |
| Task submitted  | 13    |
| Task failed     | 1     |
| Task accepted   | 12    |
| Stage completed | 2     |
| Job end         | 1     |

### **Observed task-attempt accounting**

Logical tasks

# **12**

Physical attempts

# **13**

Accepted outputs

# **12**

Successful attempts

12

Failed attempts

1

Actual local scheduler event counts. Not Spark event-log metrics.

The failed physical attempt did not create an additional financial contribution.

## **Laboratory 7 — Inspect the actual execution evidence**

The archive contains `results.json`.

```python
import json

with open(
    "lesson14/results.json"
) as f:

    evidence = json.load(f)

for trial in evidence["trials"]:

    print(
        trial["dataset"],
        trial["partitions"],
        trial["scenario"],
        trial["passed"]
    )
```

To inspect only retry scenarios:

```python
retry_trials = [
    trial
    for trial in evidence["trials"]
    if trial["scenario"] == "retry"
]

for trial in retry_trials:

    print(trial["events"])
```

This creates a simple execution evidence interface that can later be extended into a Spark event-log analysis tool.

## **Laboratory 8 — Traditional PySpark task lifecycle**

The following laboratories are provided for execution in a compatible local PySpark environment.

They have not been executed against a live Spark runtime in this lesson.

```python
from pyspark.sql import SparkSession

spark = (
    SparkSession.builder
    .master("local[4]")
    .appName("BankingLesson14")
    .getOrCreate()
)

sc = spark.sparkContext
```

Create eight partitions:

```python
rdd = sc.parallelize(
    range(20000),
    8
)
```

Inspect partition-level task metadata:

```python
from pyspark import TaskContext

def inspect(records):

    ctx = TaskContext.get()

    count = sum(
        1 for _ in records
    )

    yield (
        ctx.stageId(),
        ctx.partitionId(),
        ctx.attemptNumber(),
        ctx.taskAttemptId(),
        count
    )

metadata = (
    rdd.mapPartitions(inspect)
    .collect()
)

for item in sorted(metadata):
    print(item)
```

Expected structural behavior:

| Metric                       | Expected                                |
| ---------------------------- | --------------------------------------- |
| Input partitions             | 8                                       |
| Records per partition        | 2,500                                   |
| Initial task attempts        | Normally 0 in Spark's attempt numbering |
| Total returned metadata rows | 8                                       |
| Total input records          | 20,000                                  |

Actual stage and task identifiers must be obtained from the running environment.

## **Laboratory 9 — Controlled Spark task retry**

For a dedicated local experimental Spark session, configure local execution with four threads and a maximum of two failures per task.

```python
spark = (
    SparkSession.builder
    .master("local[4,2]")
    .appName("BankingRetryLab")
    .getOrCreate()
)
```

Run this in a fresh Spark application rather than reusing a session initialized with a different master.

```python
from pyspark import TaskContext

def fail_first_attempt(records):

    ctx = TaskContext.get()

    if (
        ctx.partitionId() == 0
        and ctx.attemptNumber() == 0
    ):

        raise RuntimeError(
            "Controlled laboratory failure"
        )

    yield sum(
        1 for _ in records
    )
```

```python
rdd = spark.sparkContext.parallelize(
    range(20000),
    8
)

result = (
    rdd.mapPartitions(
        fail_first_attempt
    )
    .sum()
)

assert result == 20000
```

Expected behavior is one controlled failed attempt followed by successful recovery, subject to the runtime's actual local retry behavior.

Use only synthetic data and dedicated laboratory compute for intentional failure experiments.

## **Laboratory 10 — Inspect Spark jobs and stages**

Traditional Spark provides a status tracker.

```python
tracker = sc.statusTracker()

sc.setJobGroup(
    "banking-lesson14",
    "Banking scheduler experiment"
)

try:

    result = rdd.count()

    job_ids = tracker.getJobIdsForGroup(
        "banking-lesson14"
    )

    for job_id in job_ids:

        info = tracker.getJobInfo(job_id)

        if info is not None:

            print(
                job_id,
                info.status,
                list(info.stageIds)
            )

finally:

    sc.clearJobGroup()
```

Status tracker information is retained according to runtime limits and may not represent complete historical execution.

## **Laboratory 11 — Databricks Free Edition banking notebook**

Reuse the Lesson 09 parameterized notebook and Lesson 11 governed source hierarchy.

Use the actual catalog and volume names available in your workspace.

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

dbutils.widgets.dropdown(
    "partitions",
    "8",
    ["1", "4", "8", "16", "32"]
)
```

```python
import re

catalog = dbutils.widgets.get("catalog")
schema = dbutils.widgets.get("schema")
volume = dbutils.widgets.get("volume")

dataset = dbutils.widgets.get("dataset")

partitions = int(
    dbutils.widgets.get("partitions")
)

for name in (catalog, schema, volume):

    if not re.fullmatch(
        r"[A-Za-z_][A-Za-z0-9_]*",
        name
    ):
        raise ValueError(
            "Invalid identifier"
        )

root = (
    f"/Volumes/{catalog}/{schema}/{volume}"
)

source = (
    f"{root}/transactions.jsonl"
    if dataset == "baseline"
    else f"{root}/normal/transactions.jsonl"
)
```

Reuse the original Lesson 09 and Lesson 13 schema, source-integrity verification and validation functions before constructing the `transactions` DataFrame.

Do not replace these financial validation steps with an unvalidated inferred-schema read.

## **Laboratory 12 — Inspect the execution plan**

```python
from pyspark.sql import functions as F

workload = (
    transactions
    .repartition(partitions)
    .groupBy(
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

workload.explain("formatted")
```

An illustrative physical plan could resemble:

```plaintext
AdaptiveSparkPlan
+- HashAggregate
   +- Exchange
      +- HashAggregate
         +- Exchange RoundRobinPartitioning
            +- Project
               +- Scan
```

Notice the potential presence of two exchanges.

The first can arise from the explicit repartition request.

The second can arise from the grouped aggregation.

This is an important example of how unnecessary repartitioning can introduce additional shuffle work.

The actual plan must be captured from your runtime.

## **Laboratory 13 — Compare explicit repartitioning with optimizer-managed execution**

```python
def aggregate(frame):

    return (
        frame.groupBy(
            "business_date",
            "currency"
        )
        .agg(
            F.count("*").alias("n"),

            F.sum("signed_amount").alias(
                "net"
            )
        )
    )
```

```python
automatic = aggregate(transactions)

explicit = aggregate(
    transactions.repartition(16)
)
```

Compare plans:

```python
automatic.explain("formatted")

explicit.explain("formatted")
```

Compare exact results:

```python
def keyed_result(frame):

    return {
        (
            str(row["business_date"]),
            row["currency"]
        ): (
            row["n"],
            row["net"]
        )
        for row in frame.collect()
    }

assert (
    keyed_result(automatic)
    ==
    keyed_result(explicit)
)
```

The financial results must remain identical.

The execution cost may differ.

## **Laboratory 14 — SparkListener events and event logs**

Spark provides listener mechanisms for observing execution events.

Important events include:

| Event                          | Information                          |
| ------------------------------ | ------------------------------------ |
| `SparkListenerJobStart`        | Job submission and associated stages |
| `SparkListenerJobEnd`          | Job completion result                |
| `SparkListenerStageSubmitted`  | Stage submission                     |
| `SparkListenerStageCompleted`  | Stage completion                     |
| `SparkListenerTaskStart`       | Task attempt launch                  |
| `SparkListenerTaskEnd`         | Task outcome and metrics             |
| `SparkListenerExecutorAdded`   | Executor registration                |
| `SparkListenerExecutorRemoved` | Executor removal                     |
| `SparkListenerApplicationEnd`  | Application completion               |

Scala example for compatible traditional Spark:

```scala
import org.apache.spark.scheduler._

class BankingListener extends SparkListener {

    override def onTaskEnd(
        event: SparkListenerTaskEnd
    ): Unit = {

        val info = event.taskInfo

        println(
            s"stage=${event.stageId}, " +
            s"task=${info.taskId}, " +
            s"partition=${info.index}, " +
            s"executor=${info.executorId}, " +
            s"reason=${event.reason}"
        )
    }
}

sc.addSparkListener(
    new BankingListener()
)
```

Production listeners should avoid expensive synchronous processing or unbounded memory accumulation.

## **Laboratory 15 — Parse Spark event logs with Python**

For a compatible self-managed Spark application, enable event logging before initialization.

```python
spark = (
    SparkSession.builder
    .master("local[4]")
    .config(
        "spark.eventLog.enabled",
        "true"
    )
    .config(
        "spark.eventLog.dir",
        "file:///tmp/spark-events"
    )
    .getOrCreate()
)
```

Create the directory before starting Spark.

For an exported, uncompressed JSON-lines event log:

```python
import json
from collections import Counter

events = Counter()
task_outcomes = Counter()

with open("spark-event-log.json") as f:

    for line in f:

        event = json.loads(line)

        event_type = event.get(
            "Event", "Unknown"
        )

        events[event_type] += 1

        if event_type == "SparkListenerTaskEnd":

            reason = event.get(
                "Task End Reason", {}
            )

            task_outcomes[
                reason.get("Reason", "Unknown")
            ] += 1

print(events)

print(task_outcomes)
```

Spark event logs can use compression and rolling-file formats. The parser above assumes a decoded JSON-lines export.

Databricks serverless may not expose raw Spark event logs or listener registration. Use available query profiles and supported execution diagnostics instead.

## **Laboratory 16 — Task duration and skew analysis**

The following function calculates basic metrics from task durations.

```python
from statistics import median

def task_statistics(durations):

    if not durations:
        raise ValueError("No task durations")

    ordered = sorted(durations)

    return {
        "count": len(ordered),
        "minimum": ordered[0],
        "median": median(ordered),
        "maximum": ordered[-1],
        "total": sum(ordered),

        "max_to_median": (
            ordered[-1] / median(ordered)
            if median(ordered) > 0
            else None
        )
    }
```

For illustrative durations:

```python
durations = [
    120, 130, 125, 140,
    115, 150, 135, 2400
]
```

0 ms650 ms1.3K ms2K ms2.6K msT0T1T2T3T4T5T6T7

The median is 132.5 ms.

The maximum-to-median ratio is:

\\[ \frac{2400}{132.5}\approx18.11 \\]

This is a strong reason to investigate the final task.

Potential causes include skew, slow storage access, memory pressure, garbage collection, network contention or executor-specific resource problems.

The values are illustrative rather than captured Spark measurements.

## **Laboratory 17 — Cloud execution evidence checklist**

### **Lesson 14 Databricks laboratory**

0/11

Reuse original M01 source files and verify hashes

Execute original parameterized banking notebook

Validate all four golden reconciliation groups

Validate normal workload reconciliation

Capture formatted physical execution plans

Identify shuffle exchange boundaries

Inspect available job and stage information

Compare automatic and explicit repartitioning

Inspect task duration and skew where available

Record runtime and compute configuration

Record actual execution limitations

Pending live cloud experiments. The completed local scheduler tests are reported separately.

# **11. Troubleshooting, anti-patterns and best practices**

## **11.1 Scheduler troubleshooting decision tree**

Slow Spark jobTasks waiting for resources?Inspect executor capacityand scheduler contentionLarge task durationimbalance?Inspect skew and stragglersHigh shuffle or spill?Inspect exchanges andexecution memoryRepeated failures?Inspect task errors andexecutor lossInspect critical path andoperator costsYesNoYesNoYesNoYesNo

## **11.2 Troubleshooting matrix**

| Symptom                        | Potential cause                               | Investigation                              |
| ------------------------------ | --------------------------------------------- | ------------------------------------------ |
| Long scheduler delay           | Resource contention                           | Pending tasks and available executor slots |
| Few running tasks              | Insufficient partitions                       | Stage task count                           |
| Many tiny tasks                | Excessive partitioning                        | Task duration and scheduling overhead      |
| Slow final task                | Skew or straggler                             | Task duration distribution                 |
| Repeated executor loss         | Infrastructure or memory failure              | Executor removal reasons                   |
| Repeated fetch failures        | Unavailable shuffle data                      | Shuffle metadata and executor history      |
| Stage repeatedly recomputed    | Lost upstream outputs                         | Stage attempts and failure events          |
| Speculation consumes resources | Excessive redundant execution                 | Duplicate task attempts                    |
| Driver memory pressure         | Large results or metadata                     | Driver metrics                             |
| Jobs interfere with each other | Shared scheduling resources                   | FIFO/FAIR pools and compute isolation      |
| Incorrect reconciliation       | Duplicate contributions or invalid arithmetic | Original financial controls                |

## **11.3 Anti-pattern — Increasing retries without diagnosing the failure**

```plaintext
Task fails because amount cannot be parsed
    ↓
Increase retry limit
    ↓
Same invalid amount fails again
    ↓
Additional resources consumed
```

Retries help recover transient failures.

They do not fix deterministic data validation errors or programming defects.

For banking data, malformed records should be handled according to the established quarantine and publication policy.

## **11.4 Anti-pattern — Treating speculation as a universal skew solution**

A partition containing ten times more data than other partitions may remain expensive even when executed twice.

Speculation can help with machine-specific or transient stragglers.

Data skew generally requires addressing partitioning, key distribution, join strategy or aggregation design.

## **11.5 Anti-pattern — Assuming a successful stage guarantees durable data**

A completed shuffle stage may have produced temporary intermediate outputs.

Those outputs are not equivalent to a durable, transactionally committed Delta table.

Durable publication requires the appropriate table write and transaction semantics.

## **11.6 Anti-pattern — Performing external financial effects inside retryable tasks**

Avoid designs such as:

```python
def process_partition(records):

    for record in records:

        external_ledger.post(record)
```

Retries or speculative attempts can repeat the external operation.

Prefer transactional output mechanisms and explicitly idempotent interfaces.

## **11.7 Anti-pattern — Assuming FAIR pools guarantee SLA compliance**

FAIR scheduling can distribute execution opportunities, but it does not guarantee:

- Infrastructure availability.
- Fixed execution latency.
- Network bandwidth.
- Storage throughput.
- Security isolation.
- Completion before a regulatory deadline.

Critical workloads may require dedicated compute, admission control, capacity planning and workflow-level recovery.

## **11.8 Anti-pattern — Treating simulation timings as Spark benchmarks**

Our local scheduler uses Python threads and in-memory partial aggregation states.

It does not include:

- JVM executor processes.
- Spark RPC.
- Real shuffle block transfer.
- Distributed storage throughput.
- Photon execution.
- Spark memory management.
- Cluster provisioning.
- Actual network failure.

Consequently, the simulation verifies scheduling and financial correctness concepts, not Spark performance.

# **12. Key takeaways, source-code references and progression**

## **12.1 Scheduler architecture consolidated**

SparkContext

Application execution entry point

DAGScheduler

Construct and coordinate stages

ActiveJob

Track submitted job completion

ShuffleMapStage

Produce intermediate shuffle outputs

ResultStage

Produce required job results

TaskSchedulerImpl

Coordinate runnable task sets

TaskSetManager

Track task attempts and acceptance

SchedulerBackend

Connect scheduling to execution resources

Executor

Execute assigned partition computation

SparkListener

Expose execution events

## **12.2 Apache Spark source-code investigation**

The following Apache Spark source files are the appropriate starting points for investigating the internals covered in this lesson.

| Source file                                                                                                                                                                                          | Investigation focus                               |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------- |
| [SparkContext.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/SparkContext.scala?utm_source=chatgpt.com)                                                     | Application initialization and job submission     |
| [DAGScheduler.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/DAGScheduler.scala?utm_source=chatgpt.com)                                           | Stage construction and recovery                   |
| [DAGSchedulerEventProcessLoop.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/DAGScheduler.scala?utm_source=chatgpt.com)                           | Event-loop processing within the scheduler source |
| [ActiveJob.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/ActiveJob.scala?utm_source=chatgpt.com)                                                 | Active job state                                  |
| [Stage.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/Stage.scala?utm_source=chatgpt.com)                                                         | Common stage metadata                             |
| [ShuffleMapStage.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/ShuffleMapStage.scala?utm_source=chatgpt.com)                                     | Shuffle output stage state                        |
| [ResultStage.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/ResultStage.scala?utm_source=chatgpt.com)                                             | Final result stage                                |
| [TaskSchedulerImpl.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/TaskSchedulerImpl.scala?utm_source=chatgpt.com)                                 | Resource offers and task scheduling               |
| [TaskSetManager.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/TaskSetManager.scala?utm_source=chatgpt.com)                                       | Locality, retries and speculation                 |
| [SchedulerBackend.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/SchedulerBackend.scala?utm_source=chatgpt.com)                                   | Backend abstraction                               |
| [CoarseGrainedSchedulerBackend.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/cluster/CoarseGrainedSchedulerBackend.scala?utm_source=chatgpt.com) | Executor registration and task launch             |
| [Executor.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/executor/Executor.scala?utm_source=chatgpt.com)                                                    | Executor task runner                              |
| [MapOutputTracker.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/MapOutputTracker.scala?utm_source=chatgpt.com)                                             | Shuffle output tracking                           |
| [ExecutorAllocationManager.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/ExecutorAllocationManager.scala?utm_source=chatgpt.com)                           | Dynamic allocation                                |
| [SparkListener.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/SparkListener.scala?utm_source=chatgpt.com)                                         | Execution event definitions                       |

These links are source investigation entry points. I have not independently fetched and inspected the current upstream source files during this lesson.

For precise implementation research, select the Apache Spark release tag corresponding to your runtime rather than assuming the `master` branch matches Databricks Runtime.

### **Recommended source reading sequence**

```plaintext
SparkContext.runJob
    ↓
DAGScheduler job submission
    ↓
DAGScheduler stage construction
    ↓
DAGScheduler missing-task submission
    ↓
TaskSchedulerImpl.submitTasks
    ↓
TaskSetManager resource-offer handling
    ↓
SchedulerBackend task launch
    ↓
Executor task runner
    ↓
Task completion processing
    ↓
DAGScheduler job or stage completion
```

When investigating failures, follow the reverse flow from executor status updates back to task scheduling and DAG recovery.

## **12.3 Official documentation**

| Reference                                                                                                                                   | Subject                             |
| ------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------- |
| [Spark cluster mode overview](https://spark.apache.org/docs/latest/cluster-overview.html?utm_source=chatgpt.com)                            | Driver and executor architecture    |
| [Spark job scheduling](https://spark.apache.org/docs/latest/job-scheduling.html?utm_source=chatgpt.com)                                     | FIFO, FAIR and resource scheduling  |
| [Spark configuration](https://spark.apache.org/docs/latest/configuration.html?utm_source=chatgpt.com)                                       | Scheduling, retries and speculation |
| [Spark monitoring and instrumentation](https://spark.apache.org/docs/latest/monitoring.html?utm_source=chatgpt.com)                         | Event logs and metrics              |
| [Spark tuning guide](https://spark.apache.org/docs/latest/tuning.html?utm_source=chatgpt.com)                                               | Distributed execution performance   |
| [Spark SQL performance tuning](https://spark.apache.org/docs/latest/sql-performance-tuning.html?utm_source=chatgpt.com)                     | Structured execution and AQE        |
| [Azure Databricks documentation](https://learn.microsoft.com/en-us/azure/databricks/?utm_source=chatgpt.com)                                | Managed Databricks platform         |
| [Databricks Free Edition documentation](https://docs.databricks.com/aws/en/getting-started/free-edition?utm_source=chatgpt.com)             | Free Edition environment            |
| [SQL Server execution plans](https://learn.microsoft.com/en-us/sql/relational-databases/performance/execution-plans?utm_source=chatgpt.com) | Relational execution comparison     |

## **12.4 Actual implementation report**

Lesson 14 — Local execution evidence

# **Scheduler recovery and reconciliation verified**

Source hash checks

# **11/11**

Financial comparison scenarios

# **24/24**

Retry exhaustion

# **PASS**

Original normal workload

# **20,000**

Original M01 fixtures reused

Original Lesson 09 baseline oracle reused

Lesson 13 aggregation implementation reused

Two-stage scheduler executed

Task failure and retry tested

Logical shuffle output recovery tested

Duplicate attempt rejection tested

Exact financial reconciliation preserved

Actual Apache Spark scheduler execution

Physical executor failure injection

Real shuffle fetch failure recovery

Live Databricks execution diagnostics

## **12.5 Implementation decisions and limitations**

| Component                                | Actual status                                   |
| ---------------------------------------- | ----------------------------------------------- |
| Original fixture recovery                | Performed                                       |
| M01 manifest verification                | Performed                                       |
| Lesson 09 oracle comparison              | Performed                                       |
| Lesson 13 code reuse                     | Performed                                       |
| Local concurrent task execution          | Performed using Python threads                  |
| Financial comparison scenarios           | 24 passed                                       |
| Retry exhaustion test                    | Passed                                          |
| General-purpose automatic DAG scheduler  | Educational algorithm only                      |
| FIFO and FAIR execution policies         | Conceptual models and laboratories              |
| Physical executor termination            | Not performed                                   |
| Shuffle output loss                      | Simulated in memory                             |
| Speculative execution                    | Duplicate-result simulation only                |
| Complete previous regression suite rerun | Not performed                                   |
| Live PySpark execution                   | Pending                                         |
| Databricks Free Edition execution        | Pending                                         |
| Upstream source-code inspection          | Reference links provided, not freshly inspected |

I selected a fixed two-stage DAG and deterministic in-memory shuffle routing to isolate the scheduler correctness mechanisms. I did not modify the original M01, M02 or Lesson 13 packages.

The full 80-lesson master roadmap was not independently verified in this turn; lesson coverage follows our established curriculum sequence.

## **12.6 Implementation package**

Download Lesson 14 — Python DAG Scheduler, Failure Simulations and Actual Execution Evidence

| File           | Purpose                                                 |
| -------------- | ------------------------------------------------------- |
| `scheduler.py` | Executable two-stage scheduler and regression scenarios |
| `results.json` | Actual source verification and execution evidence       |

The package requires the existing M02 and Lesson 13 directories.

# **Curriculum progression**

Master roadmap lesson coverage

# **14 / 80**

# **17.5%**

Phase 01 — Data Engineering Foundations

M01 completed

Phase 02 — Databricks Platform Fundamentals

M02 local integration complete; cloud acceptance pending

Phase 03 — Spark Architecture and Execution

Lessons 13–14 covered; local execution verified

Phase 04 — SQL and PySpark Transformations

Phase 05 — Delta Lake

Phase 06 — Medallion Architecture and Data Modeling

Phase 07 — Batch Data Ingestion

Phase 08 — Streaming Data Ingestion

Phase 09 — Pipeline Development and Orchestration

Phase 10 — Governance and Security

Phase 11 — Production Engineering and Deployment

Phase 12 — Certification Preparation

Curriculum coverage is separate from live cloud laboratory completion.

# **Next lesson**

## **Lesson 15 — Spark Partitioning, Data Distribution & Shuffle Internals**

Our proposed next lesson moves from execution coordination into the mechanics of distributed data movement.

Map 0

Map 1

Map 2

Map 3

**Shuffle subsystem**

Partitioner · buffers · sorting · spill · shuffle blocks

Reduce 0

Reduce 1

Reduce 2

## **Reusable Lesson 15 prompt**

Start Lesson 15 — Spark Partitioning, Data Distribution & Shuffle Internals.

Follow our Databricks Data Engineering Master Roadmap v2.0 and established 12-section learning standard. Continue Phase 03 — Spark Architecture and Execution.

Teach me in full technical detail, including input partitions, file splitting, partition sizing, hash partitioning, range partitioning, round-robin partitioning, partitioners, repartition, coalesce, partition pruning, data locality, narrow and wide dependencies, ShuffleDependency, ShuffleMapTask, SortShuffleManager, shuffle writers and readers, map-side aggregation, ExternalSorter, shuffle data and index files, MapOutputTracker, BlockManager, shuffle block fetching, serialization, compression, network transfer, memory buffering, disk spill, shuffle fetch failures, shuffle recovery, data skew, hot keys, salting, Adaptive Query Execution and shuffle partition coalescing.

Include internal architecture diagrams, sequence diagrams, worked mathematical calculations, shuffle cost models, Apache Spark source-code investigation, SQL Server exchange operator comparisons, actual standalone Python partitioning and shuffle implementations, practical PySpark and Databricks Free Edition laboratories and enterprise banking scenarios.

Carry forward our actual M01 banking fixtures, Lesson 09 parameterized notebook, Lesson 11 governed hierarchy, M02 integration package, Lesson 13 distributed-processing implementation and Lesson 14 scheduler implementation. Reuse the original 100-row golden baseline and 20,000-row normal workload. Include actual execution tests, deterministic shuffle routing, partition skew measurements, shuffle output recovery and exact financial reconciliation.

Distinguish actual implementation results from conceptual Spark architecture and pending Databricks experiments. No knowledge assessment.

&#x20;Copy Lesson 15 prompt
