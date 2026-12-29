# **Lesson 16 — Spark Memory Management, Caching, Persistence & Serialization**

**Phase 03 — Spark Architecture and Execution**

In Lessons 13–15, we established how Spark distributes computations, constructs execution stages, schedules tasks, partitions data and transfers intermediate results through shuffle operations.

We now investigate the resource-management subsystem that makes those operations possible: **Spark memory management**.

Understanding memory management is essential for diagnosing slow Spark applications, excessive garbage collection, disk spilling, executor failures, inefficient caching, shuffle bottlenecks and out-of-memory errors.

This lesson follows our established 12-section learning standard, retaining our enterprise banking context and exact financial reconciliation requirements.

# **1. Learning objectives, prerequisites and certification relevance**

## **1.1 Learning objectives**

By the end of this lesson, you should understand the relationships between the following engineering layers.

**Application layer**

DataFrames, SQL, RDDs, cache and persist

**Physical execution layer**

Hash aggregation, sorting, joins and shuffle

**Memory management layer**

UnifiedMemoryManager, TaskMemoryManager and MemoryConsumer

**Data representation layer**

UnsafeRow, Tungsten, serialization and Arrow

**Storage management layer**

BlockManager, MemoryStore, DiskStore and spill

**Operating system layer**

JVM heap, native memory, processes, disk and network

The major engineering objectives are to understand:

- JVM heap, off-heap allocation and executor container memory.
- Spark's unified execution and storage memory model.
- Task-level memory acquisition, page allocation and spilling.
- Tungsten binary representations and serialization boundaries.
- Cache persistence, eviction, recomputation and checkpointing.
- Driver and executor out-of-memory failures.
- Memory sizing and performance cost models.
- Exact financial processing under bounded-memory conditions.

## **1.2 Relationship to previous lessons**

| Lesson                         | Engineering foundation                                |
| ------------------------------ | ----------------------------------------------------- |
| 05 — Data file formats         | Physical data encoding and compression                |
| 08 — Databricks architecture   | Driver, worker and compute boundaries                 |
| 10 — Compute types             | CPU, memory and resource sizing                       |
| 13 — Spark fundamentals        | Distributed computation                               |
| 14 — Spark execution internals | Jobs, stages, tasks and recovery                      |
| 15 — Partitioning and shuffle  | Data movement, aggregation and intermediate files     |
| **16 — Memory management**     | Resource allocation, caching, serialization and spill |

Our previous indexed shuffle implementation provides a useful foundation for understanding why intermediate execution state cannot always remain in memory.

## **1.3 Certification relevance**

This lesson primarily supports Databricks platform understanding, Spark-based data processing and production troubleshooting.

The detailed JVM, memory allocator and Apache Spark source-code material goes beyond ordinary Data Engineer Associate examination depth. It is included because our objective is engineering mastery before certification preparation.

# **2. Memory fundamentals and terminology**

## **2.1 Memory hierarchy**

Spark operates across several storage and memory technologies with different latency, capacity and durability characteristics.

Higher levels: faster, smallerLower levels: larger capacity

Representative hardware latency orders of magnitude:

| Technology                    | Illustrative latency   |
| ----------------------------- | ---------------------- |
| CPU L1 cache                  | Approximately 1 ns     |
| CPU L3 cache                  | 10–50 ns               |
| DRAM                          | 50–150 ns              |
| Local NVMe random read        | Tens to hundreds of µs |
| Remote object storage request | Milliseconds or more   |

These are illustrative hardware ranges, not measured Databricks service latencies.

Sequential bandwidth, concurrency, caching and request size can substantially change effective performance.

## **2.2 Important memory concepts**

| Term             | Meaning                                                                           |
| ---------------- | --------------------------------------------------------------------------------- |
| JVM heap         | Memory managed by the Java virtual machine's heap allocator and garbage collector |
| Off-heap memory  | Memory allocated outside the managed JVM heap                                     |
| Native memory    | Memory used by native libraries, direct buffers and runtime components            |
| Execution memory | Spark-managed working memory for supported execution operators                    |
| Storage memory   | Spark-managed memory for cached blocks and related storage                        |
| Memory overhead  | Resource allowance beyond the configured executor heap                            |
| Spill            | Writing intermediate execution state to disk to relieve memory pressure           |
| Eviction         | Removing cached blocks to reclaim storage capacity                                |
| Serialization    | Encoding logical objects or rows into a byte representation                       |
| Persistence      | Retaining computed partitions for possible reuse                                  |
| Checkpoint       | Materializing data or state to support recovery or truncate lineage               |

These concepts are related but not interchangeable.

For example, eviction removes reusable cached data, while spilling preserves intermediate execution state required by an active computation.

## **2.3 Memory capacity versus memory bandwidth**

Capacity answers:

> How much data can be retained simultaneously?

Bandwidth answers:

> How quickly can data be transferred through memory?

A workload can fit entirely in RAM and still perform poorly because of:

- Random memory access.
- CPU cache misses.
- Pointer-heavy object structures.
- Serialization overhead.
- Garbage collection.
- Memory bandwidth saturation.

This distinction is central to Spark's Tungsten execution architecture.

# **3. Engineering problem: memory pressure in distributed banking workloads**

Consider a banking pipeline that reads transactions, enriches them with account information, deduplicates records and produces daily financial totals.

```python
result = (
    transactions
    .filter("status = 'POSTED'")
    .join(accounts, "account_id")
    .groupBy("business_date", "currency")
    .agg(
        F.sum("signed_amount").alias("net_amount"),
        F.count("*").alias("transaction_count")
    )
)
```

Several operators may consume memory simultaneously.

Scan

File decoding and input buffers

Filter and projection

Row or columnar processing batches

Join

Hash tables or sort buffers

Partial aggregation

Group keys and aggregate states

Shuffle exchange

Serialization, sorting and transfer buffers

Final aggregation

Fetched blocks and final aggregate states

Output

File encoding and write buffers

A poorly sized executor may experience the following progression.

Large execution partitionGrowing operator stateMemory acquisition pressureCache evictionExecution spillAdditional disk I/OLonger task durationUnmanaged or unsatisfiedallocationPossible out-of-memoryfailure

Spilling is often an intentional protective mechanism. An out-of-memory failure occurs when the relevant memory demand cannot be satisfied or handled safely.

The banking correctness invariant remains unchanged:

\\[ Result\_{bounded\ memory}=Result\_{reference} \\]

Changing memory limits, caching strategies or spill frequency must not change financial results.

# **4. Spark memory architecture and resource boundaries**

## **4.1 Driver and executor memory**

Spark applications have distinct driver and executor memory requirements.

**Driver process**

Logical and physical plans

Scheduler metadata

Collected results

Broadcast preparation

**Executor 1**

JVM heap

Execution memory

Storage memory

Native and Python memory

Local cache and spill

**Executor 2**

JVM heap

Execution memory

Storage memory

Native and Python memory

Local cache and spill

The driver does not normally hold the complete distributed dataset.

However, operations such as `collect()` and `toPandas()` can transfer substantial data to the driver or Spark Connect client.

The executors hold the working state of distributed tasks.

Increasing executor memory does not automatically solve driver memory problems.

## **4.2 Executor process memory**

A conventional Spark executor resource envelope can contain several categories of memory.

### **Executor resource envelope**

**JVM heap**

Execution memory

Storage memory

User and other heap memory

Reserved memory

**Spark-managed off-heap memory**

Optional managed execution and storage allocation outside the heap

**Memory overhead**

Native libraries, JVM non-heap structures, direct buffers, thread stacks and applicable process memory

**Python worker processes**

Python objects, libraries, Arrow buffers and UDF working state

Conceptual resource accounting. Python memory may be included in overhead or separately requested, depending on configuration and cluster manager.

## **4.3 JVM heap memory**

The JVM heap contains managed Java and Scala objects, including applicable:

- Spark internal objects.
- Deserialized records.
- Aggregation state.
- Cached RDD blocks.
- Byte arrays.
- User-defined JVM objects.
- Query execution structures.

Relevant configuration:

```plaintext
spark.executor.memory
spark.driver.memory
```

Example classic Spark submission:

```bash
spark-submit \
  --executor-memory 8g \
  --driver-memory 4g \
  --executor-cores 4 \
  banking_job.py
```

These are launch-time resource configurations. Changing them inside an already running notebook does not generally resize the existing processes.

## **4.4 JVM non-heap memory**

Not all JVM memory is part of the heap.

Other categories include:

| Component          | Purpose                                  |
| ------------------ | ---------------------------------------- |
| Metaspace          | Class metadata                           |
| Code cache         | JIT-compiled machine code                |
| Thread stacks      | Method frames and thread execution       |
| Direct buffers     | Native or direct byte-buffer storage     |
| JNI allocations    | Native-library memory                    |
| Runtime structures | Garbage collector and JVM internal state |

An executor with an 8 GiB heap can therefore consume substantially more than 8 GiB of process memory.

## **4.5 Spark-managed off-heap memory**

Spark can allocate certain execution and storage memory outside the managed JVM heap.

```plaintext
spark.memory.offHeap.enabled=true
spark.memory.offHeap.size=2g
```

Potential advantages include reduced JVM object overhead and garbage-collection pressure for applicable data structures.

However, off-heap allocation:

- Still consumes physical memory.
- Requires explicit lifetime management.
- Can introduce native allocation failures.
- Does not eliminate every heap allocation.
- Must be included in total resource sizing.

Off-heap memory is not free additional capacity.

## **4.6 Executor memory overhead**

For conventional Spark deployments on supported cluster managers, an illustrative executor resource request is:

\\[ C=H+O+F+P \\]

Where:

- \\(H\\): executor JVM heap.
- \\(O\\): executor memory overhead.
- \\(F\\): separately configured Spark off-heap memory.
- \\(P\\): separately configured PySpark memory.

If PySpark memory is not separately configured, applicable Python memory consumption must fit within the remaining resource envelope, commonly the overhead allowance.

For example:

| Component                   | Capacity   |
| --------------------------- | ---------- |
| Executor heap               | 8 GiB      |
| Memory overhead             | 2 GiB      |
| Spark-managed off-heap      | 2 GiB      |
| Explicit PySpark allocation | 1 GiB      |
| Total requested memory      | **13 GiB** |

This resource-request model is particularly relevant to conventional YARN and Kubernetes deployments. Databricks-managed compute can use different resource-accounting mechanisms.

## **4.7 Interactive executor memory sizing**

### **Executor resource sizing calculator**

JVM heap

8 GiB

Memory overhead

2 GiB

Managed off-heap

2 GiB

Separate Python allocation

1 GiB

Executors4

Memory per executor

# **13 GiB**

Total executor allocation

# **52 GiB**

Analytical resource model. Excludes driver resources, operating system requirements and cluster-manager overhead.

## **4.8 Python worker memory**

PySpark does not execute all DataFrame operations inside Python.

Built-in expressions such as:

```python
df.groupBy("currency").sum("signed_amount")
```

can be planned and executed by the structured engine without invoking a Python function for every record.

Python UDFs introduce a separate execution boundary.

Executor JVM / structured execution engine

Serialized rows or Arrow batches

**Python worker process**

Python objects

Pandas / NumPy

Arrow buffers

UDF state

A four-core executor running four concurrent Python tasks may have multiple active Python workers.

If each worker consumes 500 MiB, their combined memory demand is approximately:

\\[ 4\times500=2000\ MiB \\]

This demand is additional to JVM heap usage.

Prefer built-in SQL and DataFrame expressions when they provide the required semantics.

# **5. UnifiedMemoryManager and task-level memory allocation**

## **5.1 Unified memory architecture**

Apache Spark's conventional `UnifiedMemoryManager` allows execution and storage memory to share a managed region.

Let:

- \\(H\\): JVM heap capacity.
- \\(R\\): reserved memory.
- \\(f\\): `spark.memory.fraction`.
- \\(s\\): `spark.memory.storageFraction`.

The approximate on-heap unified memory region is:

\\[ M=(H-R)f \\]

The initial storage region boundary is:

\\[ S=Ms \\]

Common upstream defaults are:

| Parameter                      | Conventional default |
| ------------------------------ | -------------------- |
| Reserved memory                | 300 MiB              |
| `spark.memory.fraction`        | 0.6                  |
| `spark.memory.storageFraction` | 0.5                  |

The reserved amount is an internal implementation detail, not an ordinary production tuning parameter.

## **5.2 Worked memory calculation**

For an 8 GiB executor heap:

\\[ H=8192\ MiB \\]

Subtract reserved memory:

\\[ 8192-300=7892\ MiB \\]

Unified memory:

\\[ M=7892\times0.6=4735.2\ MiB \\]

Initial storage boundary:

\\[ S=4735.2\times0.5=2367.6\ MiB \\]

Remaining user and other heap region:

\\[ U=7892-4735.2=3156.8\ MiB \\]

### **8 GiB JVM heap — conventional unified memory model**

Execution

2,367.6

Storage

2,367.6

Other heap

3,156.8

All values in MiB. The execution/storage boundary is flexible, not a permanently fixed division.

The user-memory region is not an independently enforced pool that prevents arbitrary application allocations from exhausting the JVM heap.

## **5.3 Interactive unified memory calculator**

### **UnifiedMemoryManager sizing model**

Executor heap

8 GiB

Memory fraction0.60

Storage fraction0.50

Initial execution region

2,367.6 MiB

Storage boundary

2,367.6 MiB

Other heap

3,156.8 MiB

Reserved memory

300 MiB

Unified managed memory

# **4,735.2 MiB**

Increasing the managed memory fraction reduces the nominal capacity available for other heap objects. It should not be used as a universal solution for memory pressure.

## **5.4 Execution memory versus storage memory**

| Execution memory           | Storage memory              |
| -------------------------- | --------------------------- |
| Hash aggregation           | Cached partitions           |
| Sort buffers               | Persisted blocks            |
| Applicable join structures | Applicable broadcast blocks |
| Shuffle sorting            | Reusable computed data      |
| Short-lived working state  | Data retained for reuse     |
| Can trigger spill          | Can trigger eviction        |

Not every execution allocation is managed through Spark's unified memory pools.

Python objects, some native operators, JVM metadata and other allocations require separate consideration.

## **5.5 Execution-memory borrowing**

Suppose the unified region contains 1,000 MiB, with an initial storage boundary of 500 MiB.

Current allocations:

```plaintext
Execution: 200 MiB
Storage:   700 MiB
Free:      100 MiB
```

An execution operator requests another 250 MiB.

The memory manager can use the 100 MiB of free space and reclaim 150 MiB of eligible storage memory above the protected boundary.

### **Execution borrowing from storage**

**Before allocation**

200

700

100

Request 250 MiB; evict 150 MiB of eligible storage

**After allocation**

450

550

Execution

Storage

Free

Idealized byte-level example. Real eviction operates on blocks and is subject to eligibility and locking.

Important asymmetry:

- Execution can reclaim eligible storage memory above the storage boundary.
- Storage cannot evict active execution state merely to cache more data.
- Storage may borrow unused execution capacity.
- Storage memory can still be evicted for other storage-management reasons.

## **5.6 TaskMemoryManager**

`UnifiedMemoryManager` coordinates shared memory pools at the executor level.

`TaskMemoryManager` manages applicable execution-memory allocation for an individual task.

UnifiedMemoryManager

ExecutionMemoryPool

StorageMemoryPool

**Task 1**

TaskMemoryManager

MemoryConsumer

Page 1

Page 2

Page 3

**Task 2**

TaskMemoryManager

MemoryConsumer

Page 1

Page 2

Page 3

Its responsibilities include tracking execution-memory consumption, coordinating memory consumers, allocating pages and releasing task-owned memory.

## **5.7 MemoryConsumer**

`MemoryConsumer` is an abstraction used by applicable Spark execution components that require managed memory.

Conceptually:

```java
abstract class MemoryConsumer {

    long used;

    long acquireMemory(long bytes);

    void freeMemory(long bytes);

    long spill(long bytes, MemoryConsumer trigger);
}
```

This is simplified pseudocode, not a verbatim upstream class definition.

A consumer may represent a sorting structure or another execution structure capable of releasing memory through spilling.

## **5.8 Memory acquisition sequence**

Storage poolUnifiedMemoryManagerTaskMemoryManagerMemoryConsumerExecution operatorStorage poolUnifiedMemoryManagerTaskMemoryManagerMemoryConsumerExecution operatoropt[Reclaim eligiblestorage]alt[Sufficient allocation][Insufficient allocation]Request memoryAcquire execution memoryRequest bytesEvict cached blocksReclaimed capacityGranted bytesMemory availableContinue processingRequest applicable spillRelease memoryRetry acquisition

Actual Spark memory acquisition also considers active tasks, memory mode, consumer eligibility, synchronization and allocation failures.

## **5.9 Memory fairness between concurrent tasks**

Suppose an executor has 4 GiB of managed execution memory and four active tasks.

A simple fair-share estimate is:

\\[ M\_{task}\approx\frac{4}{4}=1\ GiB \\]

However, Spark does not permanently reserve exactly 1 GiB for every task.

The execution pool uses dynamic accounting and fairness mechanisms that depend on the number of active tasks and available memory.

The practical consequence is that increasing executor cores without increasing memory can increase spill pressure.

For example:

| Executor cores | Concurrent tasks | Approximate share of 4 GiB |
| -------------- | ---------------- | -------------------------- |
| 2              | 2                | 2 GiB                      |
| 4              | 4                | 1 GiB                      |
| 8              | 8                | 512 MiB                    |
| 16             | 16               | 256 MiB                    |

This simplified calculation assumes one core per task and equal demand.

## **5.10 Memory pages**

Instead of allocating a separate JVM object for every field or record, applicable Spark structures can allocate larger memory pages and place multiple records within them.

### **Page-oriented allocation**

Conceptual contiguous records inside allocated pages. Real page sizes, record headers and alignment vary.

Page-oriented allocation can improve locality and reduce per-object overhead.

Spark's task memory manager supports page identifiers and encoded addresses for applicable data structures. On-heap pages can be backed by managed JVM arrays; off-heap pages use native allocations.

## **5.11 On-heap versus off-heap allocation**

| Property                         | On-heap                         | Off-heap                          |
| -------------------------------- | ------------------------------- | --------------------------------- |
| Managed by JVM garbage collector | Yes                             | No, not directly                  |
| Consumes physical memory         | Yes                             | Yes                               |
| Supports managed Spark pages     | Yes                             | Yes                               |
| Allocation lifetime              | JVM and Spark management        | Explicit native-memory management |
| GC pressure                      | Potentially higher              | Potentially reduced               |
| Native memory failure risk       | Lower for the allocation itself | Present                           |
| Resource accounting              | JVM heap                        | Separate native/off-heap envelope |

An off-heap workload can still fail because of insufficient JVM heap for metadata or other objects.

# **6. Execution memory, sorting, aggregation and spilling**

## **6.1 Hash aggregation memory**

Consider:

```python
transactions.groupBy(
    "account_id",
    "currency"
).agg(
    F.sum("signed_amount"),
    F.count("*")
)
```

A hash aggregation operator conceptually maintains a mapping from grouping keys to aggregation states.

Incoming transaction

Hash(account_id, currency)

| **Hash slot** | **Key**    | **Sum** | **Count** |
| ------------- | ---------- | ------- | --------- |
| 0             | A001 · SGD | 120.50  | 12        |
| 1             | A008 · USD | -40.25  | 4         |
| 2             | Empty      | —       | —         |
| 3             | A014 · SGD | 980.00  | 31        |

Conceptual hash aggregation state. Spark's actual binary hash-map representation differs.

For each incoming record:

1. Evaluate the grouping key.
2. Compute its hash.
3. Locate or allocate the corresponding aggregate state.
4. Update the sum and count.
5. Continue until input is exhausted or memory pressure requires another execution strategy.

## **6.2 Hash aggregation memory mathematics**

Let:

- \\(G\\): distinct groups in a task.
- \\(K\\): average key bytes.
- \\(A\\): aggregation-state bytes.
- \\(O\\): per-entry metadata and alignment overhead.
- \\(\alpha\\): hash-table load factor.

A rough sizing model is:

\\[ M\_{hash}\approx\frac{G(K+A+O)}{\alpha} \\]

Assume:

| Parameter       | Value     |
| --------------- | --------- |
| Distinct groups | 2,000,000 |
| Average key     | 24 bytes  |
| Aggregate state | 24 bytes  |
| Entry overhead  | 16 bytes  |
| Load factor     | 0.75      |

Then:

\\[ M\_{hash}\approx \frac{2,000,000\times64}{0.75} \\]

\\[ M\_{hash}\approx162.76\ MiB \\]

This is a simplified model. Actual Spark structures may store hash slots, pointers, keys and values in different regions with different growth and allocation behavior.

High-cardinality aggregations generally require more memory than low-cardinality aggregations over the same number of input records.

For our original normal banking workload, 20,000 transactions produce only 75 business-date and currency groups. That is a comparatively compact aggregation state.

Grouping by unique transaction ID would have very different memory requirements.

## **6.3 Sorting memory**

A sorting operator may retain:

- Serialized record data.
- Pointers or encoded addresses.
- Sort prefixes.
- Comparison metadata.
- Temporary sorting arrays.

A simplified sorting memory model is:

\\[ M\_{sort}\approx N(B_r+B_p+B_o) \\]

Suppose a task sorts five million records.

| Component          | Bytes per record |
| ------------------ | ---------------- |
| Serialized record  | 64               |
| Pointer and prefix | 16               |
| Other overhead     | 8                |
| Total              | 88               |

Estimated working memory:

\\[ 5,000,000\times88 =440,000,000\ bytes \\]

Approximately 419.62 MiB.

Additional temporary arrays, allocator growth and execution state can increase the peak requirement.

## **6.4 External sorting**

When the working dataset cannot fit into available memory, external sorting processes it in runs.

Large input stream

Bounded in-memory sorting buffer

Sorted run 1

Sorted run 2

Sorted run 3

Streaming merge

Sorted output

The algorithm:

1. Read a bounded amount of input.
2. Sort it in memory.
3. Write a sorted run to disk.
4. Repeat until the input is exhausted.
5. Merge sorted runs.
6. Produce the final ordered result.

## **6.5 ExternalSorter versus UnsafeExternalSorter**

| Component               | General role                                                                   |
| ----------------------- | ------------------------------------------------------------------------------ |
| `ExternalSorter`        | Generic sorting, partitioning and optional aggregation with spill support      |
| `UnsafeExternalSorter`  | Binary-record external sorting using managed memory pages and encoded pointers |
| `UnsafeInMemorySorter`  | In-memory sorting of record pointers and prefixes                              |
| `ShuffleExternalSorter` | Specialized serialized shuffle sorting and spilling                            |
| `TaskMemoryManager`     | Memory accounting and page allocation                                          |
| `MemoryConsumer`        | Consumer-level acquisition, release and spill interface                        |

These are related components, not different names for the same class.

The selected implementation depends on the physical operator, serializer, shuffle writer and runtime.

## **6.6 UnsafeExternalSorter conceptual architecture**

UnsafeExternalSorter

**Pointer array**

Prefix 10 → P0:48

Prefix 20 → P1:16

Prefix 30 → P0:00

**Record pages**

Page 0

Page 1

Binary record payloads

Spill sorted records when required

Sorting pointers instead of repeatedly moving entire records can reduce memory movement.

Sort prefixes can accelerate comparisons, with full comparisons used when necessary to establish the correct ordering.

## **6.7 Spill cost mathematics**

Suppose a task processes 4 GiB of sortable data using a 512 MiB working buffer.

Approximate initial runs:

\\[ R=\left\lceil\frac{4096}{512}\right\rceil=8 \\]

If all runs are materialized and then read once for a final merge:

\\[ InitialWrite=4\ GiB \\]

\\[ MergeRead=4\ GiB \\]

Total intermediate I/O:

\\[ 8\ GiB \\]

If the final merged output is also materialized, another 4 GiB of writes is required.

With limited merge fan-in, additional merge passes may be necessary.

For fan-in \\(F\\), an idealized number of merge levels is:

\\[ L=\lceil\log_F R\rceil \\]

For eight runs and pairwise merging:

\\[ L=\lceil\log_2 8\rceil=3 \\]

For an eight-way merge:

\\[ L=\lceil\log_8 8\rceil=1 \\]

Larger fan-in reduces merge levels but increases concurrent input streams and buffering requirements.

## **6.8 Shuffle buffering and memory pressure**

From Lesson 15, reduce tasks fetch blocks produced by upstream map tasks.

A reduce task can simultaneously hold:

- Incoming serialized blocks.
- Decompression buffers.
- Deserialized records.
- Hash aggregation state.
- Join or sort state.

For an illustrative four-task executor:

| Component                  | Per task |
| -------------------------- | -------- |
| Shuffle fetch buffering    | 48 MiB   |
| Aggregation state          | 300 MiB  |
| Decompression and decoding | 32 MiB   |
| Other execution state      | 100 MiB  |
| Total                      | 480 MiB  |

Total concurrent demand:

\\[ 4\times480=1920\ MiB \\]

Some allocations may be outside the managed execution pool.

`spark.reducer.maxSizeInFlight` is a relevant conventional shuffle-fetch setting, but it is not a complete upper bound on all reduce-task memory consumption.

## **6.9 Spill is not necessarily a failure**

| Condition                               | Interpretation                                |
| --------------------------------------- | --------------------------------------------- |
| Occasional spill                        | Normal bounded-memory behavior                |
| Frequent spill with acceptable latency  | Possibly reasonable resource trade-off        |
| Large spill and slow tasks              | Investigate partition size and operator state |
| Repeated allocation failures            | Potential memory exhaustion                   |
| Disk-full failure during spill          | Local storage capacity problem                |
| One task spilling much more than others | Potential data skew                           |

A production system should optimize total workload cost and correctness, rather than pursue zero spill at any cost.

# **7. Tungsten, binary representation and serialization internals**

## **7.1 Why ordinary objects can be expensive**

Consider a transaction record represented using individual JVM objects.

**Object-oriented layout**

References, object headers and pointer traversal.

**Binary row layout**

Compact fields and fewer independent objects.

Object-heavy representations can increase:

- Heap consumption.
- Garbage-collector workload.
- Pointer chasing.
- CPU cache misses.
- Serialization cost.

## **7.2 Tungsten execution**

Tungsten refers to Spark SQL execution-engine improvements involving efficient binary data representations, memory management and CPU-efficient processing.

It is not a single operator or one separately enabled memory pool.

Important related concepts include:

| Technology                  | Responsibility                                   |
| --------------------------- | ------------------------------------------------ |
| `UnsafeRow`                 | Binary representation of an internal row         |
| `UnsafeProjection`          | Produce applicable binary row representations    |
| `BytesToBytesMap`           | Binary key-value storage                         |
| `UnsafeExternalSorter`      | Binary external sorting                          |
| Whole-stage code generation | Fuse supported operators into generated JVM code |
| Columnar processing         | Process values in batches where supported        |

These technologies reduce overhead but do not eliminate the need for execution memory.

## **7.3 UnsafeRow internal layout**

A conventional `UnsafeRow` contains three major regions.

### **UnsafeRow — conceptual binary layout**

Null bits

Fixed-width fields

Variable data

Fixed-width slots contain primitive values or offset-and-length information for applicable variable-width fields.

Null bitmap

One bit per field, rounded to 64-bit words

Fixed region

Eight bytes per field

Variable region

Strings and other variable-length values

For \\(N\\) fields, the fixed structural size is approximately:

\\[ B\_{fixed} = 8\left\lceil\frac{N}{64}\right\rceil+8N \\]

For six fields:

\\[ B\_{fixed}=8+48=56\ bytes \\]

Variable-length values and alignment padding are additional.

For an illustrative schema:

```plaintext
account_id     STRING
currency       STRING
business_date  DATE
amount         DECIMAL(18,4)
status_code    INT
source_version LONG
```

If the account ID and currency require one eight-byte aligned variable allocation each, the row could occupy approximately:

\\[ 56+8+8=72\ bytes \\]

This excludes surrounding container, page and execution metadata.

A decimal with precision greater than 18 can require variable-region storage in `UnsafeRow`. This is relevant to our banking pipeline's monetary precision requirements.

Do not reduce financial decimal precision solely to obtain a smaller binary representation.

## **7.4 Compact decimal representation**

A decimal amount can be represented using an unscaled integer and a scale.

\\[ Value=Unscaled\times10^{-Scale} \\]

For:

```plaintext
123.4567
```

At scale four:

\\[ Unscaled=1,234,567 \\]

Our earlier banking implementations use this exact scaled-integer principle.

Python example:

```python
from decimal import Decimal

amount = Decimal("123.4567")
units = int(amount * 10000)

assert units == 1234567
assert Decimal(units) / 10000 == amount
```

Spark SQL decimal arithmetic has bounded precision and explicit type rules. Python integers have arbitrary precision, so the local implementation must not be treated as an exact model of Spark decimal overflow behavior.

## **7.5 Serialization versus compression**

Serialization changes representation.

Compression reduces the number of bytes required to represent data.

Logical recordsSerializeCompressStore or transferDecompressDeserializeLogical records

They solve different engineering problems.

A compact binary representation can reduce the need for additional compression, although compression may still be beneficial.

## **7.6 Java serialization**

Java serialization supports applicable serializable JVM object graphs.

It can encode object metadata, class information and references.

Conventional Spark configuration:

```plaintext
spark.serializer=org.apache.spark.serializer.JavaSerializer
```

Its general-purpose flexibility can introduce size and CPU overhead.

It is not the representation used for every Spark SQL row.

## **7.7 Kryo serialization**

Kryo provides a more compact and often faster serialization mechanism for applicable JVM objects.

```plaintext
spark.serializer=org.apache.spark.serializer.KryoSerializer
```

Optional class registration can reduce metadata overhead.

```scala
val conf = new SparkConf()
  .set(
    "spark.serializer",
    "org.apache.spark.serializer.KryoSerializer"
  )
  .registerKryoClasses(
    Array(classOf[BankTransaction])
  )
```

Kryo tuning is particularly relevant to applicable RDD and JVM object workloads.

Changing the serializer does not automatically replace Spark SQL's internal `UnsafeRow` representation or Python serialization mechanisms.

## **7.8 Python pickle**

Python pickle serializes Python object structures.

```python
import pickle

record = {
    "account_id": "A001",
    "currency": "SGD",
    "amount_units": 1234567
}

payload = pickle.dumps(
    record,
    protocol=pickle.HIGHEST_PROTOCOL
)

assert pickle.loads(payload) == record
```

PySpark uses Python serialization mechanisms, including pickle and cloudpickle, at applicable Python execution boundaries.

Never unpickle untrusted data. Pickle deserialization can execute arbitrary code.

For governed banking interchange, prefer explicit data formats and schemas over arbitrary Python object serialization.

## **7.9 Apache Arrow**

Apache Arrow defines a standardized columnar in-memory representation that facilitates efficient data exchange between compatible systems.

### **Row-oriented versus column-oriented memory**

**Row-oriented**

A001

SGD

100

A002

USD

200

A003

SGD

300

**Column-oriented**

Account

A001

A002

A003

Currency

SGD

USD

SGD

Amount

100

200

300

Arrow can reduce per-row conversion overhead for supported Pandas UDF and DataFrame conversion paths.

Relevant configuration:

```python
spark.conf.set(
    "spark.sql.execution.arrow.pyspark.enabled",
    "true"
)
```

This setting affects supported conversion paths; Pandas UDFs have their own Arrow-based execution requirements.

Arrow does not guarantee zero-copy transfer in every operation.

Memory may temporarily contain both source and destination representations, particularly during conversion.

## **7.10 Arrow batch sizing**

Suppose a batch contains 10,000 rows with an average encoded size of 512 bytes.

\\[ B=10,000\times512 =5,120,000\ bytes \\]

Approximately 4.88 MiB per batch.

If four Python workers each hold three comparable batches or representations:

\\[ 4\times3\times4.88 \approx58.6\ MiB \\]

This excludes Python object overhead, UDF state, Pandas allocations and temporary conversion buffers.

A record-count batch limit is not a byte limit. Wide records and variable-length strings can substantially increase memory consumption.

## **7.11 Serialization comparison**

| Representation     | Typical scope               | Important consideration               |
| ------------------ | --------------------------- | ------------------------------------- |
| Java serialization | JVM objects                 | General object-graph overhead         |
| Kryo               | Applicable JVM objects      | Registration and buffer sizing        |
| UnsafeRow          | Spark SQL internal rows     | Compact binary execution              |
| Pickle             | Python objects              | Python-specific overhead and security |
| Arrow              | Columnar interchange        | Batch memory and type compatibility   |
| Parquet            | Persistent columnar files   | Storage encoding and compression      |
| Delta Lake         | Transactional table storage | Data files plus transaction metadata  |

Parquet and Delta Lake are not substitutes for an executor's in-memory execution representation.

## **7.12 Garbage collection**

The JVM garbage collector identifies unreachable managed objects and reclaims heap memory.

High allocation rates can increase collection frequency and CPU overhead.

### **Illustrative heap occupancy over time**

Conceptual sawtooth allocation pattern with increasing retained memory. Not an actual GC trace.

Common engineering symptoms include high GC time, long pauses, low useful CPU throughput and allocation failures.

GC tuning should follow workload diagnosis.

Reducing object creation, controlling partition size and avoiding unnecessarily retained objects may be more effective than changing collector parameters.

The active collector and supported JVM options depend on the Spark and Databricks Runtime versions.

# **8. BlockManager, caching, persistence and checkpointing**

## **8.1 BlockManager architecture**

`BlockManager` participates in managing and retrieving distributed blocks.

It coordinates applicable memory, disk and remote storage operations.

Driver — BlockManagerMaster

Block metadata and locations

**Executor**

BlockManager

**MemoryStore**

Cached blocks

Serialized or deserialized data

**DiskStore**

&#x20;Disk-backed blocks

Local block files

Block transfer services

Representative conventional Spark block-management architecture. Shuffle files also use specialized shuffle resolvers and transport components.

## **8.2 MemoryStore**

`MemoryStore` manages applicable blocks retained in Spark storage memory.

Depending on the block and persistence level, data can be represented as serialized bytes or deserialized objects.

Its responsibilities include:

- Storing blocks.
- Tracking memory consumption.
- Accessing cached blocks.
- Coordinating memory acquisition.
- Selecting eligible blocks for eviction.
- Supporting applicable on-heap and off-heap storage.

Spark uses access-order-based eviction mechanisms with additional eligibility, locking and dataset-specific considerations.

It is more sophisticated than a simple textbook LRU cache.

## **8.3 DiskStore**

`DiskStore` supports local disk-backed block storage.

For persistence levels that permit disk storage, blocks may be retained on disk when they cannot remain in memory.

Local disk persistence is not equivalent to durable cloud object storage.

Executor loss, worker replacement or local storage failure can remove those blocks.

Spark may then recompute the required partitions from lineage.

## **8.4 Lazy caching**

Consider:

```python
cached = transactions.cache()
```

Calling `cache()` generally marks the DataFrame for caching.

It does not immediately guarantee that every partition has been computed and stored.

An action materializes applicable cached data.

```python
cached.count()
```

### **Cache materialization lifecycle**

**Define DataFrame**

Logical computation exists

**Call cache()**

Register persistence intent

**Execute action**

Compute required partitions

**Store eligible blocks**

Memory and/or disk

**Execute later action**

Reuse available cached blocks

Some actions may only materialize a subset of partitions.

An action such as `count()` is commonly used to materialize all required partitions for a full DataFrame computation.

## **8.5 Cache versus persist**

```python
df.cache()
```

Uses the default persistence level for the relevant API.

```python
from pyspark import StorageLevel

df.persist(
    StorageLevel.MEMORY_AND_DISK_DESER
)
```

Allows explicit persistence-level selection.

Common defaults differ:

| API                      | Typical default cache level |
| ------------------------ | --------------------------- |
| Traditional RDD          | `MEMORY_ONLY`               |
| Modern PySpark DataFrame | `MEMORY_AND_DISK_DESER`     |

The DataFrame default changed in PySpark 3.0 to align with Scala behavior.

Runtime-specific restrictions can apply, particularly in managed serverless environments.

## **8.6 StorageLevel internals**

A storage level describes properties such as:

```plaintext
useDisk
useMemory
useOffHeap
deserialized
replication
```

Common levels include:

| Storage level           | Behavior                                                        |
| ----------------------- | --------------------------------------------------------------- |
| `MEMORY_ONLY`           | Retain eligible blocks in memory                                |
| `MEMORY_AND_DISK`       | Use memory and permit disk-backed retention                     |
| `MEMORY_AND_DISK_DESER` | Permit memory and disk, with deserialized memory representation |
| `DISK_ONLY`             | Retain blocks on local disk                                     |
| `OFF_HEAP`              | Applicable off-heap persistence with disk support               |
| Replicated levels       | Maintain additional block replicas where supported              |

Python RDDs have Python serialization behavior that differs from JVM object RDDs.

Do not infer the precise physical representation solely from the storage-level name.

## **8.7 DataFrame caching versus RDD caching**

Spark SQL can cache DataFrames using an internal columnar representation.

Potential benefits include:

- Column pruning when reading cached data.
- Compression of cached columnar batches.
- Efficient repeated structured queries.
- Reduced repeated source decoding.

Relevant conventional settings include:

```plaintext
spark.sql.inMemoryColumnarStorage.compressed
spark.sql.inMemoryColumnarStorage.batchSize
```

The ordinary upstream batch-size default is commonly 10,000 rows.

Increasing the batch size may improve compression but increase temporary memory requirements.

## **8.8 Cache hit and miss execution**

Dataset lineageDiskStoreMemoryStoreBlockManagerSpark taskDataset lineageDiskStoreMemoryStoreBlockManagerSpark taskalt[Disk hit][Block unavailable]alt[Memory hit][Memory miss]Request persisted partitionLook up memory blockCached dataLook up eligible disk blockDisk-backed dataCompute required partitionComputed dataReturn data and attempt persistence

A missing cache block does not automatically imply a failed application.

Spark can recompute the block if the lineage and source data remain available.

## **8.9 Cache eviction example**

Consider a 400 MiB storage cache with four 100 MiB blocks.

Initial access order:

```plaintext
Least recent → A, B, C, D ← Most recent
```

Access block A:

```plaintext
Least recent → B, C, D, A ← Most recent
```

Insert block E:

```plaintext
Evict B
```

**Before accessing A**

**A**100 MiB

**B**100 MiB

**C**100 MiB

**D**100 MiB

Access A, then insert E

**After eviction**

**C**100 MiB

**D**100 MiB

**A**100 MiB

**E**100 MiB

Textbook LRU illustration. Actual Spark block eviction includes additional constraints.

## **8.10 Cache performance mathematics**

Let:

- \\(C\\): cost of computing a dataset.
- \\(W\\): additional cache materialization cost.
- \\(R\\): cost of reading the cached dataset.
- \\(N\\): number of uses.

Without caching:

\\[ T\_{uncached}=NC \\]

With caching:

\\[ T\_{cached}=C+W+(N-1)R \\]

Caching is beneficial when:

\\[ (N-1)(C-R)>W \\]

For example:

```plaintext
Compute cost:          30 seconds
Cache write overhead:   5 seconds
Cached read cost:       4 seconds
Number of uses:         5
```

Without cache:

\\[ 5\times30=150s \\]

With cache:

\\[ 30+5+4\times4=51s \\]

Modeled speedup:

\\[ \frac{150}{51}=2.94 \\]

This assumes the cached data remains available and excludes contention with other workloads.

## **8.11 Interactive caching cost model**

### **Cache reuse and break-even calculator**

Recompute cost30s

Initial cache overhead5s

Cached read cost4s

Dataset uses5

Effective cache hit rate100%

Without caching

150.0 s

With caching

51.0 s

Modeled speedup

# **2.94×**

Modeled time saved

# **99.0 s**

Expected-cost model. Cache misses are modeled as recomputation without additional recaching overhead.

## **8.12 Unpersist**

Remove persistence when the dataset is no longer needed.

```python
cached.unpersist()
```

For supported APIs:

```python
cached.unpersist(blocking=True)
```

The blocking option waits for applicable block removal operations to complete.

Example lifecycle:

```python
cached = validated_transactions.persist(
    StorageLevel.MEMORY_AND_DISK_DESER
)

try:
    cached.count()

    daily = cached.groupBy(
        "business_date",
        "currency"
    ).sum("signed_amount")

    accounts = cached.groupBy(
        "account_id"
    ).count()

    daily.show()
    accounts.show()

finally:
    cached.unpersist(blocking=True)
```

The `finally` block ensures cleanup is attempted even when downstream processing fails.

## **8.13 Checkpointing and lineage truncation**

Caching retains computed data but normally preserves the original computation lineage.

Checkpointing can materialize a new recovery boundary and truncate the applicable lineage.

**Without checkpoint**

Source

Transform A

Transform B

Transform C

Transform D

**With checkpoint**

Earlier lineage

Checkpoint

New recovery boundary

Transform D

Traditional Spark example:

```python
spark.sparkContext.setCheckpointDir(
    "/path/to/reliable/checkpoints"
)

checkpointed = df.checkpoint(
    eager=True
)
```

Use a supported durable filesystem for reliable distributed checkpoints.

Direct SparkContext access and checkpoint APIs may be restricted in Spark Connect and Databricks serverless environments.

## **8.14 Reliable checkpoint versus local checkpoint**

| Property                        | Reliable checkpoint            | Local checkpoint                  |
| ------------------------------- | ------------------------------ | --------------------------------- |
| Storage                         | Configured reliable filesystem | Executor-local storage mechanisms |
| Truncates lineage               | Yes                            | Yes                               |
| Survives executor loss          | Subject to storage reliability | Not guaranteed                    |
| Intended for durable recovery   | More suitable                  | No                                |
| Cost                            | Additional durable I/O         | Generally lower                   |
| Production financial durability | Requires broader controls      | Insufficient                      |

Local checkpointing can be dangerous when the original lineage is truncated and local blocks subsequently disappear.

## **8.15 Batch checkpoint versus streaming checkpoint**

These are distinct mechanisms.

| Batch DataFrame checkpoint                             | Structured Streaming checkpoint              |
| ------------------------------------------------------ | -------------------------------------------- |
| Materializes an intermediate dataset                   | Tracks streaming progress and recovery state |
| Can truncate logical lineage                           | Stores offsets, commits and applicable state |
| Used for complex or iterative computations             | Used for restart and progress recovery       |
| Does not independently track source ingestion progress | Supports streaming progress tracking         |

Neither mechanism alone guarantees complete end-to-end financial exactly-once semantics. Sink behavior, source semantics, idempotency and transactional publication also matter.

## **8.16 Databricks disk caching**

Databricks disk caching is distinct from Spark DataFrame caching.

Cloud object storage — Delta / Parquet data

**Databricks disk cache**

Local copies of applicable remote file data

Scan, decode and transform

**Spark persistence**

Retained computed partitions where supported

| Spark persistence                  | Databricks disk caching                 |
| ---------------------------------- | --------------------------------------- |
| Retains computed dataset blocks    | Caches applicable remote file data      |
| Explicit `cache()` or `persist()`  | Often automatically managed             |
| Can avoid repeated transformations | Primarily reduces repeated remote reads |
| Uses Spark storage mechanisms      | Uses local disk caching mechanisms      |
| Can involve memory and disk        | Primarily local storage                 |

Availability, configuration and management depend on compute type and runtime.

## **8.17 Photon memory considerations**

Photon uses a native vectorized execution engine for supported operations.

Consequently, JVM heap metrics alone may not describe its total execution-memory consumption.

Spark SQL planning and orchestration

**JVM execution**

Supported JVM operators

Heap and managed memory

**Photon execution**

Supported native operators

Native execution state and buffers

Total worker resource envelope

Conceptual execution boundary. Photon allocator internals are not equivalent to the open-source JVM memory manager.

Do not apply every upstream JVM memory formula directly to Photon operators.

Use the available Databricks query profiles, operator metrics and supported compute diagnostics.

# **9. SQL Server comparisons, memory cost models and enterprise banking scenarios**

## **9.1 SQL Server memory architecture versus Spark**

Your database performance engineering knowledge provides a useful foundation for understanding Spark memory behavior.

**SQL Server instance**

Memory management

Buffer pool

Query execution memory

Plan cache and other memory

Data files

TempDB

**Spark executor**

Memory management

Storage memory

Execution memory

Other heap and native memory

Object storage

Local spill

## **9.2 Detailed comparison**

| SQL Server                    | Apache Spark                                              |
| ----------------------------- | --------------------------------------------------------- |
| Buffer pool                   | Related to caching and storage memory, but not equivalent |
| Query memory grant            | Dynamic execution-memory acquisition                      |
| Hash Match memory             | Hash aggregation and join working state                   |
| Sort memory grant             | Sort working memory                                       |
| TempDB spill                  | Local execution spill                                     |
| Memory clerks                 | Memory accounting and diagnostics                         |
| Resource Governor             | Related workload resource-management concepts             |
| MAXDOP                        | Related to task concurrency, not directly equivalent      |
| RESOURCE_SEMAPHORE waits      | Memory contention has different mechanisms                |
| Buffer cache eviction         | Persisted block eviction                                  |
| Columnstore batch mode        | Related vectorized execution concepts                     |
| Execution plan spill warnings | Spark task and operator spill metrics                     |
| SQL Server process memory     | Driver and distributed executor memory                    |

The key architectural difference is that SQL Server typically manages query memory within a database instance, while Spark distributes working memory across multiple executor processes.

## **9.3 SQL Server memory grants**

SQL Server can estimate the memory required by operators such as sorts and hash joins before execution.

A simplified conceptual model is:

\\[ Grant=f(EstimatedRows,RowWidth,Operators,DOP) \\]

An underestimated cardinality can lead to insufficient memory and spilling.

An overestimated cardinality can lead to excessive grants and reduced concurrency.

Spark's conventional execution-memory management is more dynamically associated with task and consumer allocations.

Spark can still suffer from poor estimates, especially when selecting join strategies or constructing physical execution plans.

## **9.4 SQL Server diagnostic example**

The following query inspects active SQL Server query memory grants.

```sql
SELECT
    session_id,
    request_id,
    requested_memory_kb,
    granted_memory_kb,
    required_memory_kb,
    used_memory_kb,
    max_used_memory_kb,
    wait_time_ms,
    dop
FROM sys.dm_exec_query_memory_grants
ORDER BY requested_memory_kb DESC;
```

This is a prepared diagnostic query, not an executed SQL Server experiment.

Spark diagnostics instead commonly inspect task peak execution memory, spill bytes, shuffle metrics, executor resource usage and garbage-collection time.

## **9.5 Executor sizing for banking workloads**

Suppose an enterprise settlement pipeline processes 200 million transactions.

Assumptions:

| Parameter                      | Value       |
| ------------------------------ | ----------- |
| Transactions                   | 200 million |
| Decoded working size per row   | 160 bytes   |
| Execution partitions           | 400         |
| Executors                      | 10          |
| Concurrent tasks per executor  | 4           |
| Maximum-to-mean partition skew | 3×          |

Total decoded data:

\\[ 200,000,000\times160 =32,000,000,000\ bytes \\]

Approximately 29.8 GiB.

Average decoded partition:

\\[ \frac{32,000,000,000}{400} =80,000,000\ bytes \\]

Approximately 76.3 MiB.

Largest modeled partition:

\\[ 76.3\times3=228.9\ MiB \\]

If the operator requires approximately 2.5 times the decoded input size in working state:

\\[ 228.9\times2.5=572.25\ MiB \\]

For four concurrent tasks:

\\[ 572.25\times4=2289\ MiB \\]

Approximately 2.24 GiB of modeled concurrent operator memory.

An 8 GiB JVM heap provides approximately 4.62 GiB of conventional unified on-heap memory under the earlier default assumptions.

This may be a reasonable initial experimental configuration, but it is not sufficient evidence for production sizing.

The estimate must account for cached blocks, Python workers, native memory, broadcast data, fetch buffers, skew variability and concurrent workloads.

## **9.6 Interactive partition memory-sizing model**

### **Banking executor memory-sizing laboratory**

Input transactions200 million

Decoded bytes per row160 B

Execution partitions400

Maximum partition skew3×

Operator memory amplification2.5×

Concurrent tasks per executor4

Executor JVM heap8 GiB

Average partition

# **76.3 MiB**

Largest modeled partition

# **228.9 MiB**

Modeled execution demand

2.24 GiB

Total unified memory

4.62 GiB

Modeled demand fits within total unified memory before other competing allocations.

Analytical worst-case concurrency model, not a Spark benchmark or a guarantee against out-of-memory failures.

## **9.7 Memory versus disk cost model**

Suppose an execution stage spills 100 GiB.

Assume:

```plaintext
Effective disk write bandwidth: 1 GiB/s
Effective disk read bandwidth:  2 GiB/s
```

A simple additive spill model gives:

\\[ T\_{spill}= \frac{100}{1}+\frac{100}{2} =150s \\]

If a memory-sizing improvement reduces spill to 20 GiB:

\\[ T\_{spill,new}= \frac{20}{1}+\frac{20}{2} =30s \\]

Modeled I/O savings:

\\[ 150-30=120s \\]

Actual wall-clock savings can be smaller because CPU work, I/O and distributed tasks can overlap.

The engineering decision is whether additional compute memory costs less than the repeated execution time and operational risk caused by spilling.

## **9.8 Enterprise banking memory strategy**

**Bronze — Raw ingestion**

Stream or batch bounded input, preserve source metadata, avoid caching large raw datasets without reuse.

**Silver — Validated transactions**

Use compact schemas, exact decimals, appropriate partitioning, controlled joins and deduplication.

**Gold — Financial aggregates**

Exploit partial aggregation, cache reusable intermediates selectively, persist accepted outputs to Delta.

Independent reconciliation and publication controls

For a regulated banking workload, memory optimization must never silently change:

- Monetary precision.
- Transaction inclusion rules.
- Business-date conversion.
- Duplicate handling.
- Currency grouping.
- Recovery and publication semantics.

# **10. Actual Python implementation and practical laboratories**

## **10.1 Lesson 16 implementation package**

I recovered and used the actual previous implementation packages available in this conversation, including M01, M02 and Lessons 13–15.

I implemented and executed a local memory-management and external-spill laboratory against the original banking fixtures.

**Download Lesson 16 — Memory Management and Spill Laboratory**

Python source code, actual execution results and reproduction instructions.

The original M01 fixture bytes were also compared directly with the copies embedded in M02. They matched.

## **10.2 Actual implementation architecture**

Original M01 banking fixtures

M02 integrity verification

**Memory manager**

Byte-accounted cache

Execution allocation

LRU eviction

**External aggregation**

Bounded input records

Lesson 13 partial states

Sorted spill runs

**Pairwise streaming merge**

Two input streams and one output stream per merge

Exact reconciliation against original M01 manifest

The cache simulator and bounded-input external aggregation are separate experimental components. They are not yet integrated into one production-style executor memory allocator.

## **10.3 Previous implementation reuse**

| Previous component               | Actual reuse                                        |
| -------------------------------- | --------------------------------------------------- |
| M01 original fixtures            | Byte-for-byte comparison and processing             |
| Lesson 09 notebook package       | Original Python golden reconciliation function      |
| Lesson 11 governed hierarchy     | Existing M02 setup SQL and cloud laboratory paths   |
| M02 integration package          | Manifest integrity verification                     |
| Lesson 13 implementation         | Exact partial aggregation and reference calculation |
| Lesson 14 scheduler              | Indirectly reused through Lesson 15 regression      |
| Lesson 15 shuffle implementation | Executed missing-output recovery regression         |

The original packages were not modified.

## **10.4 Actual standalone memory manager**

The following implementation models a unified capacity shared between execution memory and cached byte payloads.

```python
from collections import OrderedDict


class Memory:

    def __init__(self, capacity, protected):

        assert 0 <= protected <= capacity

        self.capacity = capacity
        self.protected = protected
        self.execution = 0

        self.cache = OrderedDict()

        self.evictions = 0
        self.evicted_bytes = 0
        self.hits = 0
        self.misses = 0

    @property
    def storage(self):

        return sum(
            map(len, self.cache.values())
        )

    def evict(self):

        _, value = self.cache.popitem(
            last=False
        )

        self.evictions += 1
        self.evicted_bytes += len(value)
```

The implementation uses actual byte arrays as cached payloads.

However, its accounting excludes Python dictionary overhead, object headers and interpreter memory.

It therefore models payload capacity, not actual process RSS.

## **10.5 Actual execution-memory acquisition**

```python
def acquire(self, n):

    if n < 0:
        raise ValueError("negative request")

    while (
        self.execution
        + self.storage
        + n
        > self.capacity
        and self.cache
    ):

        value = next(
            iter(self.cache.values())
        )

        if (
            self.storage - len(value)
            < self.protected
        ):
            break

        self.evict()

    grant = min(
        n,
        self.capacity
        - self.execution
        - self.storage
    )

    self.execution += grant

    return grant
```

This implementation:

1. Determines whether the requested allocation fits.
2. Attempts to reclaim eligible storage blocks.
3. Preserves its modeled protected storage boundary.
4. Returns the actual granted amount.
5. Updates execution-memory accounting.

The simulator stops if evicting its oldest block would cross the protected boundary. It does not search all other possible eviction candidates.

That is an intentional simplification.

## **10.6 Actual release implementation**

```python
def release(self, n):

    if not 0 <= n <= self.execution:

        raise ValueError(
            "invalid release"
        )

    self.execution -= n
```

The fundamental capacity invariant is:

\\[ Execution+Storage\leq Capacity \\]

Execution allocation and release are modeled numerically; they do not allocate or free real native memory pages.

## **10.7 Actual cache retrieval and eviction**

```python
def get(self, key, loader):

    if key in self.cache:

        self.hits += 1

        self.cache.move_to_end(key)

        return self.cache[key]

    self.misses += 1

    value = loader()

    if (
        len(value)
        <= self.capacity - self.execution
    ):

        while (
            self.execution
            + self.storage
            + len(value)
            > self.capacity
        ):

            self.evict()

        self.cache[key] = value

    return value
```

The cache uses an access-ordered dictionary.

The least recently accessed entry is the first eviction candidate.

Expected average lookup complexity is \\(O(1)\\) for the dictionary lookup, but this educational implementation recalculates storage usage by summing payload sizes. Consequently, allocation and eviction accounting is less efficient than a production constant-time byte counter.

## **Laboratory 1 — Actual memory borrowing and cache eviction**

Executed scenario:

```python
m = Memory(
    capacity=1000,
    protected=500
)

for i in range(7):

    m.get(
        i,
        lambda: bytes(100)
    )

assert m.acquire(200) == 200

assert m.acquire(250) == 250

assert m.storage == 500
assert m.evictions == 2

m.release(450)

m.get(6, lambda: bytes(100))
m.get(0, lambda: bytes(100))

assert m.hits == 1
assert m.misses == 8
```

### **Actual execution trace**

Cache seven blocks

700/1000 B

700

Acquire 200 bytes

900/1000 B

200

700

Acquire another 250 bytes

950/1000 B

450

500

Release execution memory

500/1000 B

500

Access cached and evicted blocks

600/1000 B

600

Execution

Storage

Free

Actual results:

Cache evictions

# **2**

Evicted payload

# **200 B**

Cache hits

# **1**

Cache misses

# **8**

Final storage usage was 600 bytes, and final execution usage was zero.

The cache-hit ratio, including initial population requests, was:

\\[ \frac{1}{1+8}=11.11\\% \\]

This is a controlled eviction experiment, not a representative production cache-hit benchmark.

## **Laboratory 2 — Actual bounded-input external aggregation**

The external aggregation implementation reads a limited number of original transactions at a time.

Each chunk is aggregated using our existing Lesson 13 exact financial aggregation function.

The resulting partial states are sorted by business date and currency and written to an actual local spill file.

Core implementation:

```python
def write(i, rows):

    counts, units, _ = partial(rows)

    payload = "".join(
        json.dumps([
            key,
            counts[key],
            units[key]
        ]) + "\n"
        for key in sorted(counts)
    ).encode()

    path = root / f"{i}.run"

    path.write_bytes(payload)

    return (
        path,
        hashlib.sha256(payload).hexdigest()
    )
```

Each spill record contains:

```plaintext
[grouping_key, transaction_count, scaled_amount]
```

For example, an illustrative partial state:

```json
["2026-12-25|SGD", 10, 450000]
```

Represents ten transactions with an exact net amount of 45.0000 SGD.

## **Laboratory 3 — Actual bounded input processing**

```python
with path.open("rb") as file:

    chunk = []

    for line in file:

        chunk.append(line)

        peak = max(
            peak,
            len(chunk)
        )

        if len(chunk) == limit:

            runs.append(
                write(len(runs), chunk)
            )

            chunk = []

    if chunk:

        runs.append(
            write(len(runs), chunk)
        )
```

The experiment uses input limits of:

```plaintext
64 records
256 records
1,024 records
```

This is a bounded record-count implementation, not a strict byte-bounded process memory manager.

The distinction matters because variable-length input records and aggregation states can consume different amounts of memory.

## **Laboratory 4 — Actual pairwise streaming merge**

The implementation merges two sorted run files at a time.

```python
import heapq


def rows(path):

    with path.open() as file:

        for line in file:

            yield json.loads(line)
```

Core merge logic:

```python
with output.open("w") as file:

    key = None
    count = 0
    units = 0

    for k, n, value in heapq.merge(
        rows(left),
        rows(right),
        key=lambda item: item[0]
    ):

        if key is not None and k != key:

            file.write(
                json.dumps([
                    key,
                    count,
                    units
                ]) + "\n"
            )

            count = 0
            units = 0

        key = k
        count += n
        units += value

    if key is not None:

        file.write(
            json.dumps([
                key,
                count,
                units
            ]) + "\n"
        )
```

This performs streaming aggregation during the merge rather than loading both complete runs into memory.

### **Pairwise merge and aggregation**

**Run A**

EUR: count 5, units 100SGD: count 7, units 200

**Run B**

EUR: count 3, units 50USD: count 4, units 300

**Merged run**

EUR: count 8, units 150

SGD: count 7, units 200

USD: count 4, units 300

The original input chunks are no longer required in memory during the merge.

The implementation retains run metadata and materializes the small final aggregation result separately.

## **Laboratory 5 — Actual spill measurements**

The original 20,000-row normal banking workload was processed using all three input buffer limits.

08517025534064 rows256 rows1,024 rows

| Input buffer limit | Peak buffered rows | Initial runs |
| ------------------ | ------------------ | ------------ |
| 64                 | 64                 | 313          |
| 256                | 256                | 79           |
| 1,024              | 1,024              | 20           |

The run count follows:

\\[ Runs=\left\lceil\frac{N}{B}\right\rceil \\]

For 20,000 rows and a buffer of 64:

\\[ \left\lceil\frac{20000}{64}\right\rceil=313 \\]

All observed run counts matched the expected chunking behavior.

### **Actual spill bytes**

Initial spill writes

Merge writes

0 B20K B40K B60K B80K B64 rows256 rows1,024 rows

| Buffer limit | Initial spill bytes | Merge-write bytes | Total modeled-path writes |
| ------------ | ------------------- | ----------------- | ------------------------- |
| 64           | 52,527              | 71,326            | 123,853                   |
| 256          | 15,171              | 28,587            | 43,758                    |
| 1,024        | 5,630               | 14,223            | 19,853                    |

These are actual file-payload byte counts from the executed local Python implementation.

They exclude filesystem allocation overhead, input reads, integrity-verification reads and recovery rewrites.

Increasing the input buffer from 64 to 1,024 rows reduced the recorded spill and merge writes by:

\\[ 1-\frac{19853}{123853} \approx83.97\\% \\]

Recorded write volume — 64-row buffer

123,853 B

Recorded write volume — 1,024-row buffer

19,853 B

The improvement comes partly from fewer runs and partly from greater partial aggregation within each input chunk.

It is not a measured Spark execution speedup.

## **Laboratory 6 — Actual golden workload spill measurements**

For the original 100-row golden baseline:

| Buffer limit | Peak buffered rows | Initial runs | Initial bytes | Merge bytes |
| ------------ | ------------------ | ------------ | ------------- | ----------- |
| 64           | 64                 | 2            | 191           | 130         |
| 256          | 100                | 1            | 130           | 0           |
| 1,024        | 100                | 1            | 130           | 0           |

The implementation intentionally materializes the final run even when the input fits within one buffer.

This makes the storage and recovery behavior observable.

A production execution engine might avoid unnecessary spill materialization when sufficient memory is available.

## **Laboratory 7 — Actual missing spill-file recovery**

The implementation deliberately removes the first completed spill run.

```python
runs[0][0].unlink()
```

It then rereads the corresponding original input chunk and reconstructs the missing run.

```python
with path.open("rb") as file:

    rebuilt = write(
        0,
        [
            line
            for _, line in zip(
                range(limit),
                file
            )
        ]
    )

assert rebuilt == runs[0]
```

The reconstructed file must have the same path and SHA-256 digest as the original.

Merge operatorRecovery logicSpill directorySpill writerImmutable inputMerge operatorRecovery logicSpill directorySpill writerImmutable inputRead bounded input chunkWrite sorted runRecord expected SHA-256Delete run for failure injectionReread original chunkOriginal recordsRebuild runReconstructed SHA-256Verify digest equalityContinue merging

Actual result: all six recovery scenarios reconstructed the deleted initial run and preserved exact financial results.

This is controlled local reconstruction from immutable input. It is not a live Spark executor recovery or a crash-safe production spill protocol.

## **Laboratory 8 — Actual exact financial reconciliation**

The implementation compares every result with the original M01 manifest.

```python
manifest = json.loads(
    (fixtures / "manifest.json").read_text()
)

reference = {
    key: tuple(value)
    for key, value in
    manifest["expected"]["normal_totals"].items()
}

assert actual == reference
```

For the golden dataset, the original Lesson 09 reconciliation function is also reused.

### **Golden baseline**

| Business date | Currency | Count | Net amount |
| ------------- | -------- | ----- | ---------- |
| 2026-12-25    | SGD      | 25    | 115.0000   |
| 2026-12-25    | USD      | 25    | -140.0000  |
| 2026-12-26    | SGD      | 25    | 365.0000   |
| 2026-12-26    | USD      | 25    | -390.0000  |

All six golden spill scenarios preserved these exact controls.

### **Normal workload**

Original transactions

# **20,000**

Reconciled date/currency groups

# **75**

All six normal-workload scenarios matched every manifest-listed group count and scaled-integer net amount.

The verification was not limited to aggregate row counts or a single global sum.

## **Laboratory 9 — Actual Lesson 15 shuffle regression**

The original indexed shuffle implementation was executed again for both datasets.

Configuration:

```plaintext
Input partitions: 8
Reduce partitions: 4
Distribution: deterministic hash
Compression: enabled
Missing-output recovery: enabled
```

| Metric                        | Golden | Normal  |
| ----------------------------- | ------ | ------- |
| Input records                 | 100    | 20,000  |
| Final groups                  | 4      | 75      |
| Shuffled partial states       | 16     | 110     |
| Compressed payload            | 728 B  | 2,067 B |
| Missing map outputs recovered | 1      | 1       |
| Exact reconciliation          | PASS   | PASS    |

The recovered normal-workload destination loads were:

02.5K5K7.5K10KP0P1P2P3

These results match the corresponding Lesson 15 hash-routing scenario.

This regression indirectly exercises the original Lesson 14 scheduler through the original Lesson 15 implementation.

It does not rerun the entire previous 48-scenario test matrix.

## **Laboratory 10 — Actual implementation execution summary**

### **Lesson 16 — Executed local software checks**

Python 3.13.5 · Standard-library implementation

Manifest files verified

# **11/11**

External aggregation scenarios

# **12/12**

Deleted spill runs recovered

# **6/6**

Previous shuffle regression scenarios

# **2/2**

Original M01 and M02 fixture bytes matched

Memory allocation assertions passed

Cache eviction assertions passed

Input record limits respected

Actual spill files generated

Pairwise streaming merge completed

Deleted spill runs reconstructed

Golden financial controls preserved

All 75 normal-workload groups reconciled

## **Laboratory 11 — Reproduce the actual implementation**

Extract the packages into a common directory:

```plaintext
banking-labs/
├── m02/
│   ├── banking-m01/
│   ├── lesson09/
│   ├── setup.sql
│   └── integrate.py
├── lesson13/
│   └── simulate.py
├── lesson14/
│   └── scheduler.py
├── lesson15/
│   └── shuffle.py
└── lesson16/
    ├── memory_lab.py
    ├── results.json
    └── README.md
```

Run:

```bash
python lesson16/memory_lab.py
```

Capture fresh evidence:

```bash
python lesson16/memory_lab.py > lesson16-run.json
```

Inspect the output:

```python
import json

with open("lesson16-run.json") as file:

    evidence = json.load(file)

print(evidence["verified_files"])
print(len(evidence["trials"]))
print(evidence["cache"])
```

Expected structural output from the completed run:

```plaintext
11
12

{
    'evictions': 2,
    'evicted_bytes': 200,
    'hits': 1,
    'misses': 8,
    'storage': 600,
    'execution': 0
}
```

## **Laboratory 12 — Traditional PySpark memory configuration**

The following Spark laboratories are prepared for execution but have not been run against a live Spark runtime in this lesson.

For a compatible local Spark environment:

```python
from pyspark.sql import SparkSession

spark = (
    SparkSession.builder
    .master("local[4]")
    .appName("BankingLesson16")
    .getOrCreate()
)
```

Inspect runtime configuration:

```python
settings = [
    "spark.executor.memory",
    "spark.driver.memory",
    "spark.memory.fraction",
    "spark.memory.storageFraction",
    "spark.memory.offHeap.enabled",
    "spark.memory.offHeap.size",
    "spark.serializer"
]

for key in settings:

    print(
        key,
        spark.sparkContext.getConf().get(
            key,
            "<not explicitly configured>"
        )
    )
```

An absent explicitly configured value does not imply that Spark has no effective default.

Local mode also does not reproduce separate distributed executor resource envelopes.

## **Laboratory 13 — Reuse the governed banking hierarchy**

The actual M02 setup SQL defines the following object hierarchy.

workspace

banking_bronze

m01_fixtures managed volume

banking_silver

Validated data layer

banking_gold

Financial reporting layer

banking_control

Operational and reconciliation controls

banking_lab12

reconciliation_snapshot Delta table

Recovered M02 SQL definitions. Live object creation and existence are not verified in this lesson.

The governed fixture path is:

```plaintext
/Volumes/workspace/banking_bronze/m01_fixtures/
```

Reuse the original Lesson 09 parameterized notebook and M02 notebook validation logic to obtain the validated transactions DataFrame.

Use the actual catalog name available in your workspace if it differs from `workspace`.

Do not replace the original golden fixture with the normal workload without updating the applicable fixture selection and integrity checks.

## **Laboratory 14 — DataFrame cache materialization**

For compute that supports DataFrame persistence:

```python
from pyspark import StorageLevel

base = (
    transactions
    .select(
        "transaction_id",
        "account_id",
        "business_date",
        "currency",
        "signed_amount"
    )
)
```

Cache the projected dataset:

```python
cached = base.persist(
    StorageLevel.MEMORY_AND_DISK_DESER
)

row_count = cached.count()

print(row_count)
print(cached.storageLevel)
```

Inspect the physical plan:

```python
cached.groupBy(
    "currency"
).count().explain("formatted")
```

Look for applicable cached-data operators such as:

```plaintext
InMemoryTableScan
InMemoryRelation
```

The exact physical plan depends on runtime and optimizer behavior.

## **Laboratory 15 — Compare cached and uncached execution**

```python
import time
from pyspark.sql import functions as F


def report(frame):

    return (
        frame
        .groupBy(
            "business_date",
            "currency"
        )
        .agg(
            F.count("*").alias("n"),
            F.sum("signed_amount").alias("net")
        )
        .orderBy(
            "business_date",
            "currency"
        )
        .collect()
    )


def timed(frame):

    start = time.perf_counter()

    result = report(frame)

    elapsed = (
        time.perf_counter() - start
    )

    return result, elapsed
```

Run the comparison:

```python
uncached_result, uncached_time = timed(base)

cached = base.persist(
    StorageLevel.MEMORY_AND_DISK_DESER
)

try:

    start = time.perf_counter()

    cached.count()

    materialization_time = (
        time.perf_counter() - start
    )

    cached_result, cached_time = timed(cached)

    assert cached_result == uncached_result

    print({
        "uncached_seconds": uncached_time,
        "materialization_seconds":
            materialization_time,
        "cached_seconds": cached_time
    })

finally:

    cached.unpersist(blocking=True)
```

For meaningful performance measurements, repeat runs, control cache state and record median and tail latencies.

The 100-row golden baseline is intended primarily for correctness verification, not performance benchmarking.

## **Laboratory 16 — Compare persistence levels**

```python
levels = [
    StorageLevel.MEMORY_ONLY,
    StorageLevel.MEMORY_AND_DISK_DESER,
    StorageLevel.DISK_ONLY
]

reference = report(base)

for level in levels:

    persisted = base.persist(level)

    try:

        persisted.count()

        actual = report(persisted)

        assert actual == reference

        print(
            level,
            persisted.storageLevel
        )

    finally:

        persisted.unpersist(
            blocking=True
        )
```

Record:

| Metric                | Observation to capture       |
| --------------------- | ---------------------------- |
| Materialization time  | Initial persistence overhead |
| Cached query time     | Reuse benefit                |
| Memory size           | Storage memory consumed      |
| Disk size             | Disk-backed block size       |
| Evicted blocks        | Cache retention behavior     |
| Recomputed partitions | Missing-block recovery       |
| Financial totals      | Exact equality               |

Do not assume the requested storage level is supported by every Databricks compute type.

## **Laboratory 17 — Databricks Free Edition alternative**

Databricks Free Edition uses managed serverless compute, where traditional Spark caching, SparkContext access and low-level configuration APIs can be unsupported or restricted.

If `cache()` or `persist()` is unavailable, use a governed temporary working Delta table to investigate materialization and reuse.

For example:

```python
target = (
    "workspace.banking_lab12."
    "lesson16_materialized_transactions"
)

(
    base.write
    .format("delta")
    .mode("overwrite")
    .saveAsTable(target)
)
```

Read the materialized result:

```python
materialized = spark.table(target)

assert report(materialized) == report(base)
```

Clean up the dedicated scratch table when no longer needed:

```sql
DROP TABLE IF EXISTS
workspace.banking_lab12.lesson16_materialized_transactions;
```

This is a durable table-materialization experiment, **not an equivalent implementation of Spark MemoryStore caching**.

It allows us to investigate reuse and exact financial reconciliation without requiring unsupported serverless APIs.

Only use the dedicated scratch table name after confirming that it does not contain unrelated work.

## **Laboratory 18 — Controlled aggregation-memory workload**

Generate a separate synthetic workload.

```python
synthetic = (
    spark.range(
        0,
        1000000,
        numPartitions=8
    )
    .withColumn(
        "amount_units",
        F.pmod(
            F.col("id"),
            F.lit(10000)
        )
    )
)
```

Low-cardinality aggregation:

```python
low = (
    synthetic
    .withColumn(
        "group_key",
        F.pmod(
            F.col("id"),
            F.lit(10)
        )
    )
    .groupBy("group_key")
    .sum("amount_units")
)
```

High-cardinality aggregation:

```python
high = (
    synthetic
    .groupBy("id")
    .sum("amount_units")
)
```

The low-cardinality computation produces ten groups.

The high-cardinality computation produces one million groups.

Inspect plans and execute bounded-output actions:

```python
low.explain("formatted")
high.explain("formatted")

print(low.count())
print(high.count())
```

Be aware that Catalyst may optimize away unused aggregate values when only counting output rows. To force consumption of the aggregate amounts, perform a final sum over those amounts or write the full results to a dedicated scratch destination.

Compare operator metrics rather than relying on output cardinality alone.

## **Laboratory 19 — Python UDF versus built-in expression**

Built-in expression:

```python
builtin = transactions.withColumn(
    "absolute_amount",
    F.abs("signed_amount")
)
```

Equivalent Python UDF:

```python
from pyspark.sql.types import DecimalType

@F.udf(DecimalType(20, 4))
def absolute_amount(value):

    if value is None:
        return None

    return abs(value)


python_udf = transactions.withColumn(
    "absolute_amount",
    absolute_amount("signed_amount")
)
```

Verify equality using a compatible schema and both directions of `exceptAll()`:

```python
a = builtin.select(
    "transaction_id",
    "absolute_amount"
)

b = python_udf.select(
    "transaction_id",
    "absolute_amount"
)

assert a.exceptAll(b).count() == 0
assert b.exceptAll(a).count() == 0
```

Inspect physical plans.

The Python UDF path may introduce a Python evaluation operator and serialization boundary.

Use the original financial decimal contract rather than blindly adopting the example UDF precision if the input schema differs.

## **Laboratory 20 — Arrow conversion**

For compatible environments with Pandas and PyArrow installed:

```python
spark.conf.set(
    "spark.sql.execution.arrow.pyspark.enabled",
    "true"
)
```

Convert only a deliberately bounded dataset:

```python
sample = (
    transactions
    .select(
        "transaction_id",
        "currency",
        "signed_amount"
    )
    .limit(100)
)

pdf = sample.toPandas()

print(
    pdf.memory_usage(
        index=True,
        deep=True
    ).sum()
)
```

The reported Pandas memory usage is not the complete peak process memory during conversion.

Avoid converting the complete production banking transaction dataset into a single Pandas DataFrame.

## **Laboratory 21 — Checkpoint and lineage experiment**

On traditional Spark with supported checkpoint storage:

```python
spark.sparkContext.setCheckpointDir(
    "/tmp/lesson16-checkpoints"
)
```

For a local-only experiment:

```python
complex_df = transactions

for i in range(10):

    complex_df = complex_df.withColumn(
        f"derived_{i}",
        F.col("signed_amount") + F.lit(i)
    )
```

Inspect:

```python
complex_df.explain("extended")
```

Create a checkpoint:

```python
checkpointed = complex_df.checkpoint(
    eager=True
)

checkpointed.explain("extended")
```

Verify equality:

```python
assert (
    complex_df.exceptAll(
        checkpointed
    ).count() == 0
)

assert (
    checkpointed.exceptAll(
        complex_df
    ).count() == 0
)
```

The `/tmp` example is appropriate only for a controlled local experiment. It is not a reliable distributed production checkpoint destination.

## **Laboratory 22 — Spark memory diagnostics**

Inspect the traditional Spark UI or available Databricks query profiles.

| Diagnostic area   | Metrics to examine                           |
| ----------------- | -------------------------------------------- |
| Stages            | Peak execution memory, task duration         |
| Executors         | JVM GC time, storage memory                  |
| Storage           | Cached partitions, memory and disk size      |
| Shuffle           | Read bytes, write bytes, fetch wait          |
| SQL execution     | Hash aggregation, sort and join operators    |
| Spill             | Memory bytes spilled, disk bytes spilled     |
| Environment       | Runtime and relevant configuration           |
| Worker monitoring | Process memory, native memory and disk usage |

Spark's peak execution-memory metric is not equivalent to peak total process memory.

Similarly, Spark UI storage-memory values do not describe every JVM or native allocation.

## **Laboratory 23 — Cloud execution checklist**

### **Lesson 16 — Cloud laboratory**

0/13

Verify governed fixture paths and original source hashes

Run the original Lesson 09 reconciliation notebook

Confirm the golden and normal reference totals

Inspect supported runtime memory settings

Test persistence levels on compatible compute

Compare cache materialization and repeated execution

Test serverless Delta materialization alternative

Compare low- and high-cardinality aggregation

Inspect shuffle and spill metrics

Compare built-in expressions with Python UDFs

Run bounded Arrow conversion

Inspect checkpoint lineage where supported

Reconcile all results and record environment limitations

These cloud experiments remain pending. The local Python implementation has been executed separately.

# **11. Troubleshooting, out-of-memory failures and best practices**

## **11.1 Executor versus driver out-of-memory failures**

**Driver OOM**

Distributed results

collect() / toPandas()

&#x20;Driver capacity exceeded

**Executor OOM**

Large or skewed partition

Growing operator state

&#x20;Executor capacity exceeded

## **11.2 Driver out-of-memory causes**

Common causes include:

| Cause                           | Engineering response                                     |
| ------------------------------- | -------------------------------------------------------- |
| Large `collect()`               | Keep results distributed                                 |
| Large `toPandas()`              | Limit or aggregate before conversion                     |
| Large broadcast preparation     | Review broadcast strategy                                |
| Excessive file or task metadata | Improve file organization and partition planning         |
| Very complex logical plans      | Simplify transformations or checkpoint where appropriate |
| Retained notebook objects       | Release references and restart sessions when necessary   |

`spark.driver.maxResultSize` can protect against certain oversized serialized action results.

Increasing this limit does not increase physical driver memory.

## **11.3 Executor out-of-memory causes**

| Cause                      | Engineering response                           |
| -------------------------- | ---------------------------------------------- |
| Oversized partitions       | Increase appropriate partitioning              |
| Hot keys                   | Diagnose skew, AQE or selective salting        |
| Large hash tables          | Reduce cardinality or change strategy          |
| Excessive task concurrency | Reduce cores per executor or increase capacity |
| Python worker memory       | Reduce batch size or UDF working state         |
| Native allocation pressure | Inspect total process memory                   |
| Excessive persistence      | Unpersist unused datasets                      |
| Large broadcast data       | Review broadcast size and join selection       |

## **11.4 JVM OOM versus container memory termination**

These failures require different investigations.

| Failure                                  | Possible interpretation                                           |
| ---------------------------------------- | ----------------------------------------------------------------- |
| `Java heap space`                        | JVM heap exhausted                                                |
| `GC overhead limit exceeded`             | Excessive GC with insufficient useful recovery, where applicable  |
| `Direct buffer memory`                   | Direct-memory allocation pressure                                 |
| `Metaspace`                              | Class metadata memory exhaustion                                  |
| Spark execution-memory acquisition error | Managed execution allocation could not be satisfied               |
| Python worker crash                      | Python process failure, potentially memory-related                |
| Container `OOMKilled`                    | Operating-system or container memory limit exceeded               |
| Exit code 137                            | Process received SIGKILL; memory exhaustion is one possible cause |
| No space left on device                  | Spill or local storage capacity exhausted                         |

Do not diagnose every executor loss as a JVM heap failure.

## **11.5 Troubleshooting decision tree**

Memory-related Spark failureDriver or executor?Inspect collected results,metadata and broadcastsHeap or total process limit?Inspect GC, object retentionand operator stateInspect native, Python andoverhead memoryUneven task memory?Investigate skew andoversized partitionsInspect concurrency andaggregation cardinalityReview worker resourceenvelopeRepartition or changeexecution strategyReconcile and benchmarkagainDriverExecutorHeapProcess limitYesNo

## **11.6 Spill troubleshooting**

| Observation                                    | Potential explanation                               |
| ---------------------------------------------- | --------------------------------------------------- |
| High spill in all tasks                        | Insufficient working memory or oversized partitions |
| High spill in one task                         | Skew or unusual record sizes                        |
| High memory bytes spilled but lower disk bytes | Different in-memory and serialized representations  |
| High spill with low CPU usage                  | Potential disk bottleneck                           |
| Frequent GC and low spill                      | Unmanaged heap pressure or object-heavy processing  |
| Cache eviction during aggregation              | Competition between execution and storage memory    |
| Repeated source scans after caching            | Cache misses, eviction or ineffective persistence   |

## **11.7 Anti-pattern — Collecting the entire dataset**

Avoid:

```python
rows = transactions.collect()
```

for a large distributed dataset.

Prefer distributed computation:

```python
summary = (
    transactions
    .groupBy("currency")
    .agg(
        F.sum("signed_amount").alias("net")
    )
)
```

Collect only the bounded aggregate result if its size is known to be safe.

## **11.8 Anti-pattern — Caching every intermediate DataFrame**

Avoid:

```python
bronze.cache()
silver.cache()
joined.cache()
aggregated.cache()
final.cache()
```

This can create unnecessary storage competition.

Cache selectively when:

- The dataset is expensive to recompute.
- Multiple downstream operations reuse it.
- The representation fits the available resource budget.
- The measured reuse benefit exceeds materialization and retention costs.

## **11.9 Anti-pattern — Assuming cache guarantees durability**

The following is not a durable banking publication operation:

```python
gold.cache()
gold.count()
```

Use a governed transactional table write with appropriate reconciliation and publication controls.

```python
(
    gold.write
    .format("delta")
    .mode("append")
    .saveAsTable(
        "workspace.banking_gold.daily_totals"
    )
)
```

This example demonstrates the durability boundary, not a complete idempotent production publication strategy. Blind append can create duplicates on retry.

## **11.10 Anti-pattern — Increasing memory before investigating skew**

Suppose one partition is ten times larger than the median.

Increasing memory for every executor can reduce spill, but it may also increase infrastructure cost while leaving the fundamental workload imbalance unchanged.

Investigate:

- Partition-level input bytes.
- Grouping-key frequencies.
- Join-key distribution.
- Shuffle partition sizes.
- AQE behavior.
- Task-duration distributions.

Memory sizing and partition sizing should be designed together.

## **11.11 Recommended optimization sequence**

1

Preserve correctness

Exact decimals, stable keys and reference reconciliation.

2

Inspect the execution plan

Identify joins, sorts, aggregation and Python boundaries.

3

Measure actual memory pressure

Heap, native memory, spill, GC and cache behavior.

4

Reduce unnecessary data

Projection, filtering and compact representations.

5

Improve distribution

Appropriate partitions and skew handling.

6

Reduce object overhead

Prefer structured expressions and suitable binary processing.

7

Control caching

Persist only reusable datasets and unpersist promptly.

8

Adjust resources

Heap, overhead, task concurrency and applicable off-heap settings.

9

Repeat controlled experiments

Verify performance improvements and unchanged financial results.

# **12. Technical summary, source-code investigation and progression**

## **12.1 Apache Spark source-code investigation**

For a reproducible source-reading exercise, use a specific Apache Spark release tag corresponding to your runtime rather than relying exclusively on the moving `master` branch.

The following references use Apache Spark 3.5.2 as a concrete investigation baseline.

They are source-reading entry points; I have not freshly retrieved and inspected the upstream repository during this lesson.

### **Memory management subsystem**

| Source file                                                                                                                                                             | Investigation focus                       |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------- |
| [MemoryManager.scala](https://github.com/apache/spark/blob/v3.5.2/core/src/main/scala/org/apache/spark/memory/MemoryManager.scala?utm_source=chatgpt.com)               | Shared memory-management abstractions     |
| [UnifiedMemoryManager.scala](https://github.com/apache/spark/blob/v3.5.2/core/src/main/scala/org/apache/spark/memory/UnifiedMemoryManager.scala?utm_source=chatgpt.com) | Execution and storage sharing             |
| [ExecutionMemoryPool.scala](https://github.com/apache/spark/blob/v3.5.2/core/src/main/scala/org/apache/spark/memory/ExecutionMemoryPool.scala?utm_source=chatgpt.com)   | Task allocation and fairness              |
| [StorageMemoryPool.scala](https://github.com/apache/spark/blob/v3.5.2/core/src/main/scala/org/apache/spark/memory/StorageMemoryPool.scala?utm_source=chatgpt.com)       | Storage acquisition and eviction          |
| [TaskMemoryManager.java](https://github.com/apache/spark/blob/v3.5.2/core/src/main/java/org/apache/spark/memory/TaskMemoryManager.java?utm_source=chatgpt.com)          | Task memory, pages and spill coordination |
| [MemoryConsumer.java](https://github.com/apache/spark/blob/v3.5.2/core/src/main/java/org/apache/spark/memory/MemoryConsumer.java?utm_source=chatgpt.com)                | Consumer acquisition and release          |

### **Sorting and binary execution**

| Source file                                                                                                                                                                               | Investigation focus               |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------- |
| [ExternalSorter.scala](https://github.com/apache/spark/blob/v3.5.2/core/src/main/scala/org/apache/spark/util/collection/ExternalSorter.scala?utm_source=chatgpt.com)                      | Generic sorting and spilling      |
| [UnsafeExternalSorter.java](https://github.com/apache/spark/blob/v3.5.2/core/src/main/java/org/apache/spark/util/collection/unsafe/sort/UnsafeExternalSorter.java?utm_source=chatgpt.com) | Binary sorting and external spill |
| [UnsafeInMemorySorter.java](https://github.com/apache/spark/blob/v3.5.2/core/src/main/java/org/apache/spark/util/collection/unsafe/sort/UnsafeInMemorySorter.java?utm_source=chatgpt.com) | Pointer and prefix sorting        |
| [UnsafeRow.java](https://github.com/apache/spark/blob/v3.5.2/sql/catalyst/src/main/java/org/apache/spark/sql/catalyst/expressions/UnsafeRow.java?utm_source=chatgpt.com)                  | Binary row representation         |
| [BytesToBytesMap.java](https://github.com/apache/spark/blob/v3.5.2/core/src/main/java/org/apache/spark/unsafe/map/BytesToBytesMap.java?utm_source=chatgpt.com)                            | Binary hash-map storage           |

### **Storage and serialization**

| Source file                                                                                                                                                     | Investigation focus        |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------- |
| [BlockManager.scala](https://github.com/apache/spark/blob/v3.5.2/core/src/main/scala/org/apache/spark/storage/BlockManager.scala?utm_source=chatgpt.com)        | Block lifecycle            |
| [MemoryStore.scala](https://github.com/apache/spark/blob/v3.5.2/core/src/main/scala/org/apache/spark/storage/memory/MemoryStore.scala?utm_source=chatgpt.com)   | Cached blocks and eviction |
| [DiskStore.scala](https://github.com/apache/spark/blob/v3.5.2/core/src/main/scala/org/apache/spark/storage/DiskStore.scala?utm_source=chatgpt.com)              | Disk-backed block storage  |
| [StorageLevel.scala](https://github.com/apache/spark/blob/v3.5.2/core/src/main/scala/org/apache/spark/storage/StorageLevel.scala?utm_source=chatgpt.com)        | Persistence properties     |
| [JavaSerializer.scala](https://github.com/apache/spark/blob/v3.5.2/core/src/main/scala/org/apache/spark/serializer/JavaSerializer.scala?utm_source=chatgpt.com) | JVM serialization          |
| [KryoSerializer.scala](https://github.com/apache/spark/blob/v3.5.2/core/src/main/scala/org/apache/spark/serializer/KryoSerializer.scala?utm_source=chatgpt.com) | Kryo integration           |

## **12.2 Recommended source-code reading sequence**

Physical execution operator

MemoryConsumer

TaskMemoryManager

UnifiedMemoryManager

ExecutionMemoryPool / StorageMemoryPool

MemoryStore eviction or execution spill

Memory release and task cleanup

For sorting:

```plaintext
SortExec
    ↓
UnsafeExternalRowSorter
    ↓
UnsafeExternalSorter
    ↓
UnsafeInMemorySorter
    ↓
TaskMemoryManager
    ↓
Memory pages / spill files
    ↓
Sorted output
```

For persistence:

```plaintext
DataFrame.cache()
    ↓
Spark SQL CacheManager
    ↓
Cached representation
    ↓
BlockManager
    ↓
MemoryStore / DiskStore
    ↓
Reuse, eviction or recomputation
```

These are conceptual investigation paths rather than guaranteed exact call stacks for every Spark version.

## **12.3 Official references**

| Reference                                                                                                                                                           | Subject                                       |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------- |
| [Apache Spark tuning guide](https://spark.apache.org/docs/latest/tuning.html?utm_source=chatgpt.com)                                                                | Memory management, serialization and GC       |
| [Apache Spark configuration](https://spark.apache.org/docs/latest/configuration.html?utm_source=chatgpt.com)                                                        | Heap, overhead, off-heap and shuffle settings |
| [Spark SQL performance tuning](https://spark.apache.org/docs/latest/sql-performance-tuning.html?utm_source=chatgpt.com)                                             | DataFrame caching and optimization            |
| [Spark RDD programming guide](https://spark.apache.org/docs/latest/rdd-programming-guide.html?utm_source=chatgpt.com)                                               | Persistence and lineage                       |
| [Spark monitoring guide](https://spark.apache.org/docs/latest/monitoring.html?utm_source=chatgpt.com)                                                               | Memory and execution metrics                  |
| [PySpark Arrow and Pandas guide](https://spark.apache.org/docs/latest/api/python/tutorial/sql/arrow_pandas.html?utm_source=chatgpt.com)                             | Arrow-based conversion                        |
| [Apache Arrow columnar format](https://arrow.apache.org/docs/format/Columnar.html?utm_source=chatgpt.com)                                                           | Columnar memory layout                        |
| [Databricks disk caching](https://docs.databricks.com/aws/en/optimizations/disk-cache?utm_source=chatgpt.com)                                                       | Local file caching                            |
| [Databricks Photon](https://docs.databricks.com/aws/en/compute/photon?utm_source=chatgpt.com)                                                                       | Native vectorized execution                   |
| [Databricks serverless limitations](https://docs.databricks.com/aws/en/compute/serverless/limitations?utm_source=chatgpt.com)                                       | Managed compute restrictions                  |
| [SQL Server memory management architecture](https://learn.microsoft.com/en-us/sql/relational-databases/memory-management-architecture-guide?utm_source=chatgpt.com) | Database memory architecture                  |

## **12.4 Consolidated engineering reference**

| Component            | Responsibility                                      |
| -------------------- | --------------------------------------------------- |
| JVM heap             | Managed JVM object memory                           |
| Memory overhead      | Additional process-resource allowance               |
| Off-heap memory      | Allocations outside the managed heap                |
| UnifiedMemoryManager | Shared execution and storage memory                 |
| ExecutionMemoryPool  | Dynamic execution allocation                        |
| StorageMemoryPool    | Cached-block capacity                               |
| TaskMemoryManager    | Task-level memory and pages                         |
| MemoryConsumer       | Consumer-level allocation and spill                 |
| ExternalSorter       | Generic external sorting                            |
| UnsafeExternalSorter | Binary external sorting                             |
| UnsafeRow            | Compact internal row representation                 |
| BlockManager         | Block storage and retrieval coordination            |
| MemoryStore          | Memory-resident cached blocks                       |
| DiskStore            | Local disk-backed blocks                            |
| StorageLevel         | Persistence policy                                  |
| Checkpoint           | Materialized lineage or recovery boundary           |
| Arrow                | Columnar memory interchange                         |
| Photon               | Native vectorized execution for supported operators |

## **12.5 Key mathematical formulas**

Unified memory:

\\[ M=(H-R)f \\]

Initial storage boundary:

\\[ S=Ms \\]

Simplified executor resource request:

\\[ C=H+O+F+P \\]

Approximate hash aggregation memory:

\\[ M\_{hash}\approx\frac{G(K+A+O)}{\alpha} \\]

Initial spill runs:

\\[ Runs=\left\lceil\frac{N}{B}\right\rceil \\]

Idealized merge levels:

\\[ L=\lceil\log_F Runs\rceil \\]

Cache break-even condition:

\\[ (N-1)(C-R)>W \\]

Financial correctness invariant:

\\[ Result\_{optimized}=Result\_{reference} \\]

The final invariant is the most important one for our banking engineering work.

## **12.6 Actual implementation status and limitations**

| Engineering component                      | Status                   |
| ------------------------------------------ | ------------------------ |
| Original M01 fixture recovery              | Completed                |
| M01 and M02 byte comparison                | Passed                   |
| Manifest integrity verification            | 11/11 passed             |
| Memory allocation model                    | Implemented and executed |
| LRU cache eviction                         | Implemented and executed |
| Bounded input buffering                    | Implemented and executed |
| Actual spill-file generation               | Implemented and executed |
| Pairwise streaming merge                   | Implemented and executed |
| Spill recovery                             | 6/6 passed               |
| Exact golden reconciliation                | Passed                   |
| All 75 normal-workload groups              | Passed                   |
| Lesson 15 selected regression              | 2/2 passed               |
| Actual native memory allocator             | Not implemented          |
| Actual JVM garbage-collection measurements | Not performed            |
| Strict process-wide memory limit           | Not implemented          |
| Java, Kryo and Arrow benchmarks            | Not executed             |
| Live PySpark execution                     | Pending                  |
| Databricks Free Edition execution          | Pending                  |
| Fresh upstream source inspection           | Not performed            |

The implementation decisions I made were to use a byte-accounted LRU cache, record-count-limited input chunks, sorted JSON partial states, pairwise streaming merge and SHA-256 recovery verification.

These choices make the algorithms deterministic and observable without requiring a live Spark cluster.

Important limitations:

- The reference calculation loads the full dataset outside the bounded-input processing path.
- Run metadata and final aggregate results consume additional memory.
- Cache accounting excludes Python object overhead.
- Execution-memory allocation is simulated rather than backed by native pages.
- Recovery reconstructs a deliberately deleted initial run; it does not provide a production crash-consistent commit protocol.
- The full regression suites of all earlier packages were not rerun.

The actual software checks establish exact reconciliation and the implemented buffering, eviction and recovery behavior, not production Spark memory performance.

## **12.7 Downloadable implementation**

Download Lesson 16 — Memory Management, Cache Eviction and External Spill

| File                     | Purpose                                               |
| ------------------------ | ----------------------------------------------------- |
| `lesson16/memory_lab.py` | Executable memory and external aggregation laboratory |
| `lesson16/results.json`  | Actual execution evidence                             |
| `lesson16/README.md`     | Reproduction instructions and limitations             |

# **Curriculum progression**

Master roadmap lesson coverage

# **16 / 80 lessons**

# **20%**

Phase 01 — Data Engineering Foundations

M01 completed

Phase 02 — Databricks Platform Fundamentals

M02 local integration completed; cloud acceptance pending

Phase 03 — Spark Architecture and Execution

Lessons 13–16 covered

Phase 04 — SQL and PySpark Transformations

Phase 05 — Delta Lake

Phase 06 — Medallion Architecture and Data Modeling

Phase 07 — Batch Data Ingestion

Phase 08 — Streaming Data Ingestion

Phase 09 — Pipeline Development and Orchestration

Phase 10 — Governance and Security

Phase 11 — Production Engineering and Deployment

Phase 12 — Certification Preparation

The roadmap file recovered from the Library contains a different Phase 03 lesson ordering from our recent lesson sequence. I followed your explicitly requested Lesson 16 title and the sequence established in this conversation rather than silently changing the curriculum. The original roadmap has not been modified.

M03 execution-analysis acceptance remains pending.

# **Next lesson**

## **Proposed Lesson 17 — Spark SQL Architecture, Catalyst Optimizer & Query Planning**

Having covered distributed execution, scheduling, shuffle and memory management, the next logical engineering topic is how Spark converts declarative SQL and DataFrame expressions into executable physical plans.

### **Spark SQL query compilation pipeline**

SQL / DataFrame expressions

Unresolved logical plan

Analyzer and catalog resolution

Analyzed logical plan

Catalyst logical optimization

Optimized logical plan

Physical planning and strategy selection

Physical execution plan

Code generation / Photon / AQE

Distributed execution

## **Reusable Lesson 17 prompt**

Start Lesson 17 — Spark SQL Architecture, Catalyst Optimizer & Query Planning.

Follow our Databricks Data Engineering Master Roadmap v2.0 and established 12-section learning standard. Continue Phase 03 — Spark Architecture and Execution, following our established lesson sequence.

Teach me in full technical detail, including Spark SQL architecture, SparkSession, SQL parsing, ANTLR, Catalyst TreeNode, expressions, logical plans, unresolved logical plans, Analyzer, catalog and attribute resolution, expression IDs, type coercion, analyzed logical plans, RuleExecutor, optimization batches, fixed-point execution, predicate pushdown, column pruning, constant folding, null propagation, projection elimination, constraint propagation, logical plan optimization, statistics, cardinality estimation, cost-based optimization, physical planning, SparkStrategy, physical operators, SparkPlan, EnsureRequirements, exchange insertion, distribution and ordering requirements, WholeStageCodegen, generated Java code, Tungsten, Photon, Adaptive Query Execution and EXPLAIN modes.

Include internal architecture diagrams, sequence diagrams, worked mathematical calculations, query cost models, Apache Spark source-code investigation, SQL Server query optimizer comparisons, actual standalone Python relational algebra and rule-based query optimizer implementations, practical PySpark and Databricks Free Edition laboratories and enterprise banking scenarios.

Carry forward our actual M01 banking fixtures, Lesson 09 parameterized notebook, Lesson 11 governed hierarchy, M02 integration package, Lesson 13 distributed-processing implementation, Lesson 14 scheduler, Lesson 15 indexed shuffle implementation and Lesson 16 memory management and external spill implementation.

Reuse the original 100-row golden baseline and 20,000-row normal workload. Include actual execution tests, logical plan rewrites, predicate pushdown, column pruning, optimization rule convergence, before-and-after execution work measurements and exact financial reconciliation.

Distinguish actual implementation results from conceptual Spark architecture and pending Databricks experiments. No knowledge assessment.
