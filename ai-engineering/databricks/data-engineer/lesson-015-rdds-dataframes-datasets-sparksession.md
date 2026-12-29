# **Lesson 15 — Spark Partitioning, Data Distribution & Shuffle Internals**

**Phase 03 — Spark Architecture and Execution**

Databricks Data Engineering Master Roadmap v2.0

# **1. Learning objectives and engineering context**

In Lesson 13, we studied Spark's distributed computing architecture. In Lesson 14, we investigated how the driver constructs stages, schedules tasks, tracks task attempts and recovers failed computations.

In Lesson 15, we investigate one of the most important performance engineering topics in Apache Spark: **how data is partitioned, redistributed, transferred, buffered and reconstructed across distributed execution resources.**

Many expensive Spark operations involve a shuffle. Understanding shuffle internals is fundamental to optimizing joins, aggregations, window functions, deduplication and enterprise-scale data pipelines.

## **1.1 Learning objectives**

| Engineering domain        | Technical coverage                                        |
| ------------------------- | --------------------------------------------------------- |
| Input partitioning        | File splitting, partition sizing, scan parallelism        |
| Distribution algorithms   | Hash, range and round-robin partitioning                  |
| Partition transformations | `repartition`, `coalesce`, partition pruning              |
| Dependency internals      | Narrow dependencies, wide dependencies, ShuffleDependency |
| Shuffle execution         | ShuffleMapTask, SortShuffleManager, writers and readers   |
| Storage internals         | Shuffle data files, index files, BlockManager             |
| Network internals         | Block fetching, serialization, compression                |
| Memory management         | Buffering, sorting, aggregation, disk spill               |
| Reliability               | Fetch failures, output invalidation, recomputation        |
| Performance               | Data skew, hot keys, salting, partition sizing            |
| Adaptive execution        | AQE, shuffle partition coalescing, skew join optimization |
| Implementation            | Standalone Python partitioning and shuffle engine         |
| Financial correctness     | Exact reconciliation across distribution strategies       |

## **1.2 Carry forward our banking engineering assets**

| Existing asset                    | Lesson 15 application                        |
| --------------------------------- | -------------------------------------------- |
| M01 golden baseline — 100 rows    | Independent financial correctness controls   |
| M01 normal workload — 20,000 rows | Partition distribution and skew analysis     |
| Lesson 09 parameterized notebook  | Source selection and reproducibility         |
| Lesson 11 governed hierarchy      | Unity Catalog storage and access boundaries  |
| M02 integration package           | Source integrity verification                |
| Lesson 13 distributed processing  | Exact partition-level aggregation            |
| Lesson 14 scheduler               | Task acceptance, retries and output recovery |

Our original golden financial controls remain unchanged.

| Business date | Currency | Transactions | Net amount |
| ------------- | -------- | ------------ | ---------- |
| 2026-12-25    | SGD      | 25           | 115.0000   |
| 2026-12-25    | USD      | 25           | -140.0000  |
| 2026-12-26    | SGD      | 25           | 365.0000   |
| 2026-12-26    | USD      | 25           | -390.0000  |

The financial results must remain identical regardless of the partitioning algorithm, partition count, shuffle order or successful recovery from lost intermediate outputs.

## **1.3 Position within our curriculum**

**Lesson 13 — Distributed computing**

Driver, executors, partitions, lineage and distributed execution.

**Lesson 14 — Execution scheduling**

DAGs, stages, tasks, attempts and failure recovery.

**Lesson 15 — Partitioning and shuffle**

Data placement, redistribution, network transfer, buffering, skew and shuffle recovery.

**Subsequent Spark engineering**

Execution memory, caching, serialization and structured query optimization.

# **2. Partitioning fundamentals and terminology**

## **2.1 What is a partition?**

A partition is a logical subdivision of a distributed dataset that represents a unit of computation.

Consider a banking dataset containing 20,000 transactions.

# **20,000 transactions**

Distributed dataset

**P0**

2,500 rows

**P1**

2,500 rows

**P2**

2,500 rows

**P3**

2,500 rows

**P4**

2,500 rows

**P5**

2,500 rows

**P6**

2,500 rows

**P7**

2,500 rows

**Executor 1**

Processes assigned partitions

**Executor 2**

Processes assigned partitions

A partition is not necessarily:

- A physical file.
- A database table partition.
- A CPU core.
- An executor.
- A fixed memory region.
- A permanently assigned collection of records.

Partitions are logical execution units. Their physical representation depends on the source, transformation and execution stage.

## **2.2 Different meanings of partitioning**

One of the most common misunderstandings in Spark engineering is treating every type of partition as the same thing.

| Partition type                | Purpose                                                         |
| ----------------------------- | --------------------------------------------------------------- |
| Storage partition             | Organize persistent data by directory or table partition values |
| Input partition               | Define the data processed by a scan task                        |
| RDD partition                 | Define a logical RDD computation unit                           |
| DataFrame execution partition | Represent a subdivision of distributed execution                |
| Shuffle partition             | Define a destination for redistributed intermediate data        |
| Output partition              | Represent a partition processed by a write task                 |
| Kafka partition               | Define an ordered subdivision of a Kafka topic                  |

Consider a Delta table physically partitioned by `business_date`.

```plaintext
transactions/
├── business_date=2026-12-25/
│   ├── part-000.parquet
│   └── part-001.parquet
└── business_date=2026-12-26/
    ├── part-002.parquet
    └── part-003.parquet
```

This table has two storage partition values and four data files.

However, Spark might construct a different number of input partitions depending on file sizes, scan configuration and available parallelism.

A later aggregation might create another set of shuffle partitions.

These partition counts are independent concepts.

## **2.3 Partitioning across the execution lifecycle**

**Persistent storage**

File 1

File 2

File 3

File 4

**Input scan partitions**

P0

P1

P2

P3

P4

P5

P6

P7

Shuffle exchange

**Shuffle destination partitions**

R0

R1

R2

R3

Persistent output files

Conceptual example: four source files, eight scan partitions and four shuffle partitions.

## **2.4 Partitioning versus parallelism**

Let:

- \\(N\\) represent the number of partitions.
- \\(S\\) represent available task slots.

The maximum number of concurrently executing ordinary tasks is bounded by:

\\[ Concurrency\leq\min(N,S) \\]

If a stage has eight partitions and 32 available slots, it cannot use all 32 slots for that stage's eight ordinary tasks.

If a stage has 128 partitions and eight slots:

\\[ Waves=\left\lceil\frac{128}{8}\right\rceil=16 \\]

Actual scheduling is asynchronous, so tasks do not necessarily execute in synchronized waves.

## **2.5 Partition sizing trade-offs**

| Too few partitions                  | Too many partitions           |
| ----------------------------------- | ----------------------------- |
| Insufficient parallelism            | Excessive task scheduling     |
| Large per-task memory demand        | Small-task overhead           |
| Increased spill risk                | Increased metadata            |
| Expensive failed-task recomputation | Potential small-file problems |
| Long-running stragglers             | Inefficient I/O operations    |

The objective is not to maximize the partition count. It is to find a partition distribution appropriate for the workload, available resources and execution operators.

# **3. Problem statement — Distributed banking aggregation**

Suppose our bank needs to calculate daily net transaction amounts by currency.

```python
from pyspark.sql import functions as F

daily_totals = (
    transactions
    .groupBy("business_date", "currency")
    .agg(
        F.count("*").alias("transaction_count"),
        F.sum("signed_amount").alias("net_amount")
    )
)
```

The input records are distributed across multiple partitions.

Records belonging to the same business-date and currency group may initially reside on different executors.

For example:

| Input partition | SGD partial total | USD partial total |
| --------------- | ----------------- | ----------------- |
| P0              | 100.0000          | -20.0000          |
| P1              | -35.0000          | -70.0000          |
| P2              | 50.0000           | -50.0000          |
| Final result    | 115.0000          | -140.0000         |

To produce the final aggregation, the partial contributions for each group must be brought together.

## **3.1 Why a shuffle is necessary**

Illustrative all-to-all redistribution of partial aggregation states.

The distribution algorithm must ensure that every contribution belonging to the same aggregation key reaches the same logical destination.

Formally, for partitioning function \\(h\\):

\\[ k_1=k_2\implies h(k_1)=h(k_2) \\]

Different keys can share the same destination partition.

However, equal keys must not be assigned to different destinations unless the computation includes an additional merging stage.

## **3.2 Shuffle correctness invariants**

A reliable distributed shuffle must preserve several invariants.

| Invariant             | Requirement                                                                 |
| --------------------- | --------------------------------------------------------------------------- |
| Conservation          | No required record or partial contribution is lost                          |
| Routing               | Equal keys reach the required destination                                   |
| Uniqueness            | Failed or redundant attempts do not create duplicate accepted contributions |
| Integrity             | Corrupted or truncated blocks are not silently accepted                     |
| Recoverability        | Missing intermediate outputs can be reconstructed                           |
| Financial correctness | Final monetary totals match independent controls                            |

For our exact monetary aggregation:

\\[ \sum\_{p=0}^{P-1}Net(p)=Net\_{reference} \\]

This comparison must be performed separately for each currency and business grouping.

Adding SGD, USD and JPY into a single monetary total without currency conversion would be financially meaningless.

# **4. Input partitions, file splitting and data locality**

## **4.1 File scan architecture**

Spark's file-based structured execution can organize files or file ranges into input partitions.

Relevant implementation concepts include:

| Component                      | Responsibility                                         |
| ------------------------------ | ------------------------------------------------------ |
| `FileIndex`                    | Discover and organize source files                     |
| `PartitionedFile`              | Describe a file or file range                          |
| `FilePartition`                | Group file ranges into a scan partition                |
| `FileScanRDD`                  | Execute file-based partition scans in applicable paths |
| DataSource V2 `InputPartition` | Describe input partitions for compatible connectors    |
| `PartitionReader`              | Read records or batches from an input partition        |

The precise implementation depends on the data source, Spark version and physical execution path.

## **4.2 Large-file splitting**

Consider a splittable source file of 512 MiB.

Assume a simplified target split size of 128 MiB.

### **512 MiB source file**

**Split 0**

128 MiB

**Split 1**

128 MiB

**Split 2**

128 MiB

**Split 3**

128 MiB

0128256384512 MiB

Task 0

Task 1

Task 2

Task 3

The idealized number of splits is:

\\[ P=\left\lceil\frac{512}{128}\right\rceil=4 \\]

Real scan planning also considers file-format boundaries, file grouping, compression, connector behavior and configuration.

## **4.3 Splittable versus non-splittable formats**

| File format           | Typical splitting behavior                                  |
| --------------------- | ----------------------------------------------------------- |
| Uncompressed CSV      | Often splittable for ordinary line-oriented input           |
| JSON Lines            | Often splittable                                            |
| Multiline JSON        | May require whole-file processing                           |
| Gzip-compressed text  | Generally non-splittable as an individual gzip stream       |
| Parquet               | Supports parallel reading using file and row-group metadata |
| ORC                   | Supports parallel reading using stripe metadata             |
| Avro object container | Supports splitting using synchronization markers            |

Parquet is particularly suitable for distributed analytical processing because of its columnar layout, metadata, compression and ability to read selected columns.

Recall our Lesson 05 file-format engineering principles: the choice of storage format affects execution parallelism as well as storage efficiency.

## **4.4 Small-file grouping**

Suppose a source directory contains 10,000 files, each approximately 1 MiB.

Creating one task per file would produce 10,000 tasks.

Spark can group multiple small files into a single scan partition.

Relevant conventional Spark SQL settings include:

| Configuration                       | Common Apache Spark default              |
| ----------------------------------- | ---------------------------------------- |
| `spark.sql.files.maxPartitionBytes` | 128 MiB                                  |
| `spark.sql.files.openCostInBytes`   | 4 MiB                                    |
| `spark.sql.files.minPartitionNum`   | Suggested minimum, environment dependent |
| `spark.sql.files.maxPartitionNum`   | Optional suggested maximum               |

These settings are not guaranteed to be user-configurable on Databricks serverless compute.

The file-open cost is a planning heuristic, not an actual extra four MiB read from storage.

A simplified packing estimate for a 1 MiB file is:

\\[ EffectiveSize=1+4=5\ MiB \\]

Approximately:

\\[ \left\lfloor\frac{128}{5}\right\rfloor=25 \\]

files could fit into a modeled scan partition.

The resulting estimate is:

\\[ P\approx\left\lceil\frac{10000}{25}\right\rceil=400 \\]

The actual Spark file packing algorithm may produce a different result.

## **4.5 Interactive partition sizing calculator**

### **Input partition sizing laboratory**

Input data size

128 GiB

Target partition size

64 MiB

128 MiB

256 MiB

512 MiB

Available task slots64

Illustrative overhead per task

20 ms

Estimated partitions

# **1,024**

Idealized task waves

# **16**

Aggregate scheduling overhead

# **20.48 s**

Average partition size

# **128.0 MiB**

Planning model only. Does not account for compression expansion, small-file packing, skew, scan pruning or provisioning delays.

## **4.6 Partition pruning**

Partition pruning avoids reading storage partitions that cannot satisfy a query predicate.

Consider:

```sql
SELECT
    currency,
    SUM(signed_amount)
FROM banking.silver.transactions
WHERE business_date = DATE '2026-12-25'
GROUP BY currency;
```

If the table is physically partitioned by `business_date`, Spark can potentially eliminate unrelated storage partitions.

business_date=2026-12-24

Excluded by partition predicate

business_date=2026-12-25

Selected for scan

business_date=2026-12-26

Excluded by partition predicate

business_date=2026-12-27

Excluded by partition predicate

Partition pruning is distinct from:

| Optimization              | Function                                        |
| ------------------------- | ----------------------------------------------- |
| Partition pruning         | Eliminate storage partitions                    |
| Predicate pushdown        | Pass filters to the data reader                 |
| Data skipping             | Eliminate files using metadata statistics       |
| Column pruning            | Read only required columns                      |
| Dynamic partition pruning | Use runtime information to eliminate partitions |
| AQE coalescing            | Combine small post-shuffle execution partitions |

Modern Delta table design may use liquid clustering rather than traditional directory partitioning. The appropriate storage optimization depends on the workload and supported table features.

## **4.7 Data locality in cloud environments**

Traditional Hadoop environments often place compute near HDFS blocks.

Databricks commonly uses cloud object storage, where storage and compute are separated.

Consequently, locality can involve:

- Executor-local cached data.
- Local disk cache.
- Shuffle blocks on the same executor or host.
- Network proximity.
- Cloud storage region placement.

The goal is to minimize unnecessary data movement, but cloud storage locality does not behave exactly like HDFS block locality.

# **5. Partitioning algorithms and Spark partition transformations**

## **5.1 Hash partitioning**

Hash partitioning assigns a key to a destination using a hash function.

\\[ Partition(k)=h(k)\bmod P \\]

Where:

- \\(k\\) is the partitioning key.
- \\(h(k)\\) is a deterministic hash.
- \\(P\\) is the number of destination partitions.

For an illustrative integer-key partitioner with four partitions:

| Account ID | Hash value | Destination |
| ---------- | ---------- | ----------- |
| 1001       | 1001       | 1           |
| 1002       | 1002       | 2           |
| 1003       | 1003       | 3           |
| 1004       | 1004       | 0           |
| 1005       | 1005       | 1           |
| 1006       | 1006       | 2           |
| 1007       | 1007       | 3           |
| 1008       | 1008       | 0           |

### **Hash partitioning**

1001 · 1002 · 1003 · 1004 · 1005 · 1006 · 1007 · 1008

hash(account_id) mod 4

**P0**

1004

1008

**P1**

1001

1005

**P2**

1002

1006

**P3**

1003

1007

Hash partitioning is suitable for:

- Equi-joins.
- Grouped aggregations.
- Key-based deduplication.
- Distributed key-value processing.

However, hashing does not guarantee balanced data distribution when key frequencies are unequal.

## **5.2 Standalone Python hash partitioner**

```python
import zlib

def hash_partition(key, partitions):

    if partitions <= 0:
        raise ValueError("Invalid partition count")

    encoded = str(key).encode("utf-8")

    return (
        zlib.crc32(encoded) % partitions
    )
```

Example:

```python
accounts = [
    "A001",
    "A002",
    "A003",
    "A004",
    "A005"
]

for account in accounts:

    print(
        account,
        hash_partition(account, 4)
    )
```

CRC32 provides deterministic routing for this educational implementation.

It does not reproduce Spark SQL's hash partitioning algorithm.

Avoid using Python's built-in `hash()` for cross-process persistent partition assignments unless its process-dependent behavior is explicitly controlled.

## **5.3 Spark hash partitioning internals**

Traditional Spark RDDs can use `HashPartitioner`.

Spark SQL physical plans can use `HashPartitioning`.

These are related but distinct abstractions.

Conceptually, RDD hash partitioning uses a key hash and a nonnegative modulo operation.

Spark SQL commonly uses Murmur3-based hashing expressions for ordinary hash partitioning.

For example:

```python
distributed = transactions.repartition(
    16,
    "account_id"
)
```

A representative physical plan contains:

```plaintext
Exchange hashpartitioning(account_id, 16)
```

The exact physical hash expression and partition identifiers depend on Spark's implementation and data types.

## **5.4 Range partitioning**

Range partitioning assigns records according to ordered boundaries.

For account IDs:

```plaintext
P0: account_id < 2500

P1: 2500 <= account_id < 5000

P2: 5000 <= account_id < 7500

P3: account_id >= 7500
```

### **Range partitioning**

Illustrative boundaries over an ordered integer-key domain.

Range partitioning is useful for ordered processing, range-oriented distribution and distributed sorting.

Spark typically derives boundaries using sampling rather than performing a complete global sort merely to discover exact quantiles.

## **5.5 Standalone Python range partitioner**

```python
from bisect import bisect_right

def range_partition(key, boundaries):

    return bisect_right(
        boundaries,
        key
    )
```

Example:

```python
boundaries = [
    2500,
    5000,
    7500
]

for key in [1000, 3000, 6000, 9000]:

    print(
        key,
        range_partition(
            key,
            boundaries
        )
    )
```

Expected result:

```plaintext
1000 0
3000 1
6000 2
9000 3
```

With \\(P-1\\) sorted boundaries, binary-search routing has complexity:

\\[ O(\log P) \\]

A production implementation must also handle duplicate boundaries, null values, composite keys, comparison semantics and sampling accuracy.

## **5.6 Range partitioning does not guarantee sorted partitions**

Consider:

```python
distributed = transactions.repartitionByRange(
    16,
    "posted_at"
)
```

The resulting partitions have range-oriented distribution.

However, records inside each partition are not necessarily sorted.

To request sorting within partitions:

```python
ordered = (
    transactions
    .repartitionByRange(
        16,
        "posted_at"
    )
    .sortWithinPartitions(
        "posted_at"
    )
)
```

For globally ordered query results, use the appropriate global ordering operation rather than relying on implicit partition order.

## **5.7 Round-robin partitioning**

Round-robin partitioning distributes records across destinations in a cyclic manner.

For a simplified sequential input:

\\[ Partition(i)=i\bmod P \\]

### **Round-robin distribution**

**P0**

R1

R5

R9

**P1**

R2

R6

R10

**P2**

R3

R7

R11

**P3**

R4

R8

R12

Twelve records distributed evenly across four destinations.

Standalone implementation:

```python
def round_robin_partition(records, partitions):

    if partitions <= 0:
        raise ValueError("Invalid partition count")

    buckets = [
        []
        for _ in range(partitions)
    ]

    for index, record in enumerate(records):

        destination = index % partitions

        buckets[destination].append(record)

    return buckets
```

Round-robin distribution can balance record counts but does not preserve key co-location.

Spark's actual round-robin implementation uses partition-specific behavior and is not equivalent to globally enumerating every record.

## **5.8 Comparing partitioning algorithms**

| Property                          | Hash                        | Range                                 | Round-robin                       |
| --------------------------------- | --------------------------- | ------------------------------------- | --------------------------------- |
| Equal keys co-located             | Yes                         | Yes, under consistent boundaries      | Not guaranteed                    |
| Ordered key ranges                | No                          | Yes                                   | No                                |
| Record-count balance              | Depends on key distribution | Depends on boundaries and frequencies | Often good                        |
| Supports key aggregation directly | Yes                         | Yes                                   | Usually requires another exchange |
| Requires boundary discovery       | No                          | Yes                                   | No                                |
| Routing complexity                | Typically O(1)              | O(log P)                              | O(1)                              |
| Vulnerable to hot keys            | Yes                         | Yes                                   | Less for row-count distribution   |

No partitioning algorithm is universally optimal.

## **5.9 Interactive partition distribution experiment**

### **Partition distribution and hot-key simulator**

HashRangeRound-robin

Destination partitions

4

8

16

Records belonging to one hot key40%

Total records

# **10,000**

Largest partition

# **5,495**

Max / mean

# **2.20×**

P0

5,495

P1

1,502

P2

1,502

P3

1,501

Deterministic synthetic experiment. Hash and range functions are educational models, not Spark's production implementations.

Observe that increasing the partition count does not split a single hot key when the partitioner must preserve key co-location.

## **5.10 Spark repartition()**

`repartition()` redistributes a DataFrame into a requested number of partitions, optionally using partitioning expressions.

```python
df1 = transactions.repartition(16)
```

Typically produces round-robin redistribution.

```python
df2 = transactions.repartition(
    16,
    "account_id"
)
```

Typically produces hash-based redistribution.

```python
df3 = transactions.repartition(
    16,
    "business_date",
    "currency"
)
```

Uses a composite partitioning expression.

These operations generally introduce a shuffle, although optimizer rules can eliminate redundant exchanges in some plans.

## **5.11 Spark coalesce()**

`coalesce()` is commonly used to reduce the number of DataFrame partitions without introducing a full redistribution shuffle.

### **Coalesce from eight to four partitions**

Simplified narrow coalescing example. Actual parent partition grouping can differ.

```python
smaller = transactions.coalesce(4)
```

Coalescing can preserve existing imbalance because it combines partitions rather than fully redistributing individual records.

## **5.12 Repartition versus coalesce**

| Characteristic             | `repartition()`            | `coalesce()`                        |
| -------------------------- | -------------------------- | ----------------------------------- |
| Increase partition count   | Yes                        | Normally no for DataFrames          |
| Decrease partition count   | Yes                        | Yes                                 |
| Full redistribution        | Generally yes              | Generally no                        |
| Shuffle cost               | Usually higher             | Usually lower                       |
| Improve existing imbalance | Potentially                | Not guaranteed                      |
| Key-based distribution     | Supported                  | Not its purpose                     |
| Common application         | Prepare joins or rebalance | Reduce excessive output parallelism |

Avoid:

```python
transactions.coalesce(1).write.parquet(path)
```

for large production datasets.

This can concentrate the final write into one task and create a major throughput bottleneck.

Also remember that one execution partition does not universally guarantee one persistent output file. Writer behavior, dynamic partitioning and file-size controls can affect the final file count.

# **6. Apache Spark shuffle internal architecture**

## **6.1 Narrow versus wide dependencies**

A narrow dependency allows a downstream partition to compute from a limited subset of parent partitions without requiring a general all-to-all redistribution.

Examples:

```python
df.filter("status = 'POSTED'")
```

```python
df.select("account_id", "amount")
```

A wide dependency generally requires data from multiple parent partitions to be redistributed.

Examples:

```python
df.groupBy("account_id").sum("amount")
```

```python
df.repartition(32, "account_id")
```

**Narrow dependency**

Partition-local processing can be pipelined.

**Wide dependency**

Data redistribution creates a shuffle boundary.

A wide dependency is an execution relationship, not a statement that every parent partition must physically send nonempty data to every destination.

## **6.2 Shuffle subsystem components**

Driver — DAGScheduler

ShuffleDependency

Partitioner and shuffle definition

MapOutputTrackerMaster

Map output locations and sizes

**Map-side executor**

ShuffleMapTask

ShuffleWriter · aggregation · partition routing

Shuffle data

Shuffle index

Local reads or remote block transfer

**Reduce-side executor**

ShuffleBlockFetcherIterator

ShuffleReader · deserialize · merge · aggregate

Representative conventional Spark sort-based shuffle architecture. Databricks Photon and alternative shuffle implementations can differ.

## **6.3 ShuffleDependency**

A `ShuffleDependency` describes the relationship between an upstream distributed dataset and a downstream shuffled computation.

Important conceptual attributes include:

```scala
class ShuffleDependency {

    val rdd: RDD[_]

    val partitioner: Partitioner

    val serializer: Serializer

    val aggregator: Option[Aggregator]

    val mapSideCombine: Boolean

    val shuffleId: Int

}
```

This is simplified Scala pseudocode.

The dependency defines how upstream records must be redistributed and, where applicable, combined.

The DAGScheduler recognizes shuffle dependencies when constructing stage boundaries.

## **6.4 ShuffleMapTask**

A `ShuffleMapTask` processes an upstream partition and produces shuffle output for downstream destinations.

Conceptual execution:

```plaintext
Read upstream partition
    ↓
Execute pipelined transformations
    ↓
Obtain shuffle writer
    ↓
Assign records to destination partitions
    ↓
Aggregate or sort where applicable
    ↓
Serialize and write shuffle data
    ↓
Commit map output
    ↓
Return MapStatus
```

The returned `MapStatus` contains metadata needed to locate and retrieve the map output.

It is not the complete shuffled dataset.

## **6.5 SortShuffleManager**

`SortShuffleManager` is the conventional sort-based shuffle manager in Apache Spark.

It coordinates shuffle registration and the selection of applicable shuffle writer and reader implementations.

Representative writer paths include:

| Writer                         | Typical purpose                                                            |
| ------------------------------ | -------------------------------------------------------------------------- |
| `SortShuffleWriter`            | General sort-based shuffle path, including supported aggregation           |
| `UnsafeShuffleWriter`          | Serialized-record sorting path under applicable conditions                 |
| `BypassMergeSortShuffleWriter` | Avoid merge sorting for eligible shuffles with relatively few destinations |

The writer selection depends on the shuffle dependency, serializer capabilities, map-side combine requirements, partition count and runtime implementation.

For the bypass path, a commonly relevant configuration is:

```plaintext
spark.shuffle.sort.bypassMergeThreshold
```

The conventional default is 200, subject to runtime changes.

The bypass writer is not selected merely because a shuffle has fewer than 200 partitions; other eligibility conditions must also be satisfied.

## **6.6 Shuffle writer comparison**

**General sort shuffle**

Records

Sort / aggregate

Spill runs if needed

Merge output

**Bypass merge-sort path**

Records

Partition routing

R0

R1

R2

Concatenate outputs

The bypass path can avoid sorting records by partition ID through the general sorter, but temporary file and stream management introduces its own overhead.

## **6.7 Map-side aggregation**

Consider 1,000 transactions for the same account.

Without local aggregation, the map task could emit 1,000 key-value records.

With map-side aggregation, it can emit a compact partial state.

### **Map-side aggregation reduction**

Without combining

# **1,000**

Individual records

With combining

# **1**

Partial aggregate state

Illustrative record-count reduction. Byte reduction depends on key and aggregation-state sizes.

The reduction ratio is:

\\[ Reduction= 1-\frac{1}{1000}=99.9\\% \\]

Spark SQL commonly performs partial aggregation before an exchange.

For example:

```plaintext
HashAggregate (final)
    Exchange hashpartitioning(...)
        HashAggregate (partial)
            Scan
```

RDD map-side combine and Spark SQL partial aggregation are related concepts, but SQL partial aggregation is implemented through physical operators and does not necessarily use the RDD shuffle dependency's `mapSideCombine` flag.

## **6.8 Aggregation algebra**

Efficient partial aggregation requires a mergeable state.

For sum:

\\[ SUM(A\cup B)=SUM(A)+SUM(B) \\]

For count:

\\[ COUNT(A\cup B)=COUNT(A)+COUNT(B) \\]

For average, maintain a pair:

\\[ State=(sum,count) \\]

Merge:

\\[ (s_1,c_1)\oplus(s_2,c_2) = (s_1+s_2,c_1+c_2) \\]

Final average:

\\[ AVG=\frac{\sum_i s_i}{\sum_i c_i} \\]

Do not average partition averages unless the partition sizes are equal or the averages are correctly weighted.

For banking calculations, exact decimal or validated scaled-integer arithmetic is preferable to binary floating-point monetary accumulation.

## **6.9 ExternalSorter**

`ExternalSorter` supports sorting and aggregation with the ability to spill intermediate state to disk.

Its conceptual responsibilities include:

- Accepting records.
- Computing destination partition IDs.
- Maintaining in-memory collections.
- Combining values where applicable.
- Sorting records or aggregation states.
- Spilling when required.
- Merging spilled and in-memory data.
- Producing partition-organized output.

Incoming key-value records

In-memory map or sorting buffer

Spill run 1

Spill run 2

Spill run 3

Merge spill runs and remaining memory state

Final shuffle output

Spilling is a controlled mechanism for processing data that exceeds available execution memory.

It is not automatically an execution failure.

# **7. Shuffle files, block transfer, memory and recovery**

## **7.1 Shuffle data and index files**

Conventional Spark sort-based shuffle can store the output of one map task in a consolidated data file accompanied by an index file.

Suppose map task 7 produces data for four reduce partitions.

| Destination | Serialized bytes | Starting offset |
| ----------- | ---------------- | --------------- |
| R0          | 100              | 0               |
| R1          | 150              | 100             |
| R2          | 0                | 250             |
| R3          | 200              | 250             |

The final offset is 450.

**Shuffle data file**

R0

100 B

R1

150 B

R3

200 B

**Shuffle index file**

Index 0

0

Index 1

100

Index 2

250

Index 3

250

Index 4

450

R2 has zero bytes, represented by two equal adjacent offsets.

For destination \\(r\\):

\\[ Start=Index[r] \\]

\\[ Length=Index[r+1]-Index[r] \\]

To retrieve R1:

\\[ Start=100,\quad Length=250-100=150 \\]

This permits reading the required block without scanning the complete map-output data file.

## **7.2 Shuffle file-count mathematics**

Suppose:

- \\(M=1000\\) map tasks.
- \\(R=200\\) reduce partitions.

The number of possible logical map-to-reduce blocks is:

\\[ Blocks=M\times R=200,000 \\]

With consolidated data and index files, a simplified physical file estimate is:

\\[ Files\approx2M=2,000 \\]

Additional checksum files, temporary files, spill files, merged outputs and implementation-specific artifacts may exist.

The critical distinction is:

**Logical shuffle blocks are not necessarily separate physical files.**

## **7.3 MapOutputTracker**

`MapOutputTracker` manages metadata describing available shuffle outputs.

The driver-side tracker maintains information needed to locate map outputs.

Executor-side components can retrieve and cache the relevant metadata.

A conceptual metadata entry:

```plaintext
Shuffle ID: 12
Map index: 7
Output location: Executor 3
Destination block sizes:
    R0: 100 bytes
    R1: 150 bytes
    R2: 0 bytes
    R3: 200 bytes
```

The actual representation may use compressed size metadata and specialized map-status structures.

## **7.4 BlockManager**

`BlockManager` participates in managing distributed data blocks and accessing local or remote data.

Its responsibilities relate to:

| Block category          | Example                                |
| ----------------------- | -------------------------------------- |
| Cached RDD data         | Persisted partition                    |
| Broadcast data          | Distributed lookup object              |
| Shuffle data            | Intermediate map output                |
| Local disk data         | Persisted or temporary blocks          |
| Block location metadata | Coordination with driver-side services |

Shuffle retrieval also involves dedicated shuffle block resolvers, clients and transport components.

Do not assume all shuffle data is stored in the same memory structures as cached DataFrame partitions.

## **7.5 Shuffle block fetching**

Local shuffle filesMap executor or shuffle serviceShuffle block fetcherMapOutputTrackerReduce taskLocal shuffle filesMap executor or shuffle serviceShuffle block fetcherMapOutputTrackerReduce taskRequest required map output locationsLocations and block sizesFetch required blocksRequest shuffle blockRead indexed file rangeSerialized block bytesTransfer blockDeliver block streamDeserialize and merge records

Not every block requires network transfer.

A required block may be available locally, on the same host or remotely.

## **7.6 ShuffleBlockFetcherIterator**

The shuffle block fetcher coordinates the retrieval of blocks needed by downstream computation.

Relevant responsibilities include:

- Organizing fetch requests.
- Tracking outstanding requests.
- Handling local and remote blocks.
- Limiting concurrent data transfer.
- Receiving and buffering fetched data.
- Reporting fetch failures.
- Supporting disk-backed handling for applicable large blocks.

Relevant conventional Spark settings include:

| Configuration                                | Purpose                                                                |
| -------------------------------------------- | ---------------------------------------------------------------------- |
| `spark.reducer.maxSizeInFlight`              | Bound the volume of map outputs fetched simultaneously per reduce task |
| `spark.reducer.maxReqsInFlight`              | Limit concurrent remote fetch requests                                 |
| `spark.reducer.maxBlocksInFlightPerAddress`  | Limit concurrent blocks fetched from an address                        |
| `spark.shuffle.io.maxRetries`                | Retry applicable shuffle I/O failures                                  |
| `spark.shuffle.io.retryWait`                 | Delay between applicable I/O retries                                   |
| `spark.network.maxRemoteBlockSizeFetchToMem` | Threshold affecting remote block fetching to memory versus disk        |

These are not universal tuning recommendations. Changing them requires measuring executor memory, network pressure and shuffle behavior.

## **7.7 Serialization and compression**

Shuffle records must be represented as transferable bytes.

The processing sequence is conceptually:

```plaintext
Logical records
    ↓
Serialize
    ↓
Compress
    ↓
Store or transfer
    ↓
Decompress
    ↓
Deserialize
    ↓
Consume records
```

Spark can use different serializers and internal binary representations depending on the execution path.

Examples include:

- Java serialization for applicable JVM objects.
- Kryo serialization.
- Spark SQL internal binary row representations.
- Python serialization at Python execution boundaries.
- Native execution representations in Photon.

Common Spark compression codecs include LZ4, LZF, Snappy and Zstandard, depending on configuration and version.

Compression reduces bytes at the cost of CPU work.

## **7.8 Shuffle compression mathematics**

Suppose:

- Uncompressed shuffle volume: 100 GiB.
- Compression ratio: 0.35.
- Effective aggregate network bandwidth: 2 GiB/s.

Compressed volume:

\\[ 100\times0.35=35\ GiB \\]

Without compression:

\\[ T\_{network}=\frac{100}{2}=50s \\]

With compression:

\\[ T\_{network}=\frac{35}{2}=17.5s \\]

Potential network-time reduction:

\\[ 50-17.5=32.5s \\]

Compression is beneficial in this simplified model if its additional CPU cost does not outweigh the saved transfer and storage costs.

### **Shuffle compression cost model**

Uncompressed shuffle volume

100 GiB

Compressed size percentage35%

Effective network bandwidth

2 GiB/s

Additional codec processing time

8s

Uncompressed transfer

50.0s

Compressed transfer + codec

25.5s

Compressed volume

# **35.0 GiB**

Modeled time saved

# **24.5s**

Serial additive cost model. Actual compression, disk I/O and network operations may overlap.

## **7.9 Shuffle memory buffering**

A shuffle writer may need memory for:

- Serialized records.
- Sorting pointers.
- Aggregation hash tables.
- Partition buffers.
- Compression buffers.
- Temporary execution state.

A shuffle reader may need memory for:

- Incoming blocks.
- Decompression.
- Deserialization.
- Aggregation state.
- Sorting or join structures.

A simplified executor-level memory estimate:

\\[ M\_{required}\approx T\times(M\_{fetch}+M\_{aggregation}+M\_{other}) \\]

Suppose four concurrent tasks each require:

| Component             | Per-task estimate |
| --------------------- | ----------------- |
| Fetch buffers         | 48 MiB            |
| Aggregation state     | 200 MiB           |
| Other execution state | 100 MiB           |
| Total                 | 348 MiB           |

Then:

\\[ M\_{required}\approx4\times348=1392\ MiB \\]

This excludes JVM overhead, shared data, native memory, Python worker memory and other executor allocations.

## **7.10 Disk spill**

Suppose an aggregation or sort operation needs to process 1 GiB of intermediate data but has only 256 MiB of effective working memory.

A simplified external sorting algorithm might produce four sorted spill runs.

```plaintext
Run 0: 256 MiB
Run 1: 256 MiB
Run 2: 256 MiB
Run 3: 256 MiB
```

These runs can subsequently be merged.

For a single complete spill-and-merge pass, temporary spill I/O might involve:

\\[ SpillWrite=1\ GiB \\]

\\[ SpillRead=1\ GiB \\]

Total temporary spill I/O:

\\[ 2\ GiB \\]

Final shuffle output writes are additional.

Actual Spark spill behavior depends on memory acquisition, record representation, aggregation, compression and sorter implementation.

### **Educational external merge-sort implementation**

```python
import heapq
import tempfile
from pathlib import Path

def external_sort(values, capacity=1000):

    if capacity <= 0:
        raise ValueError("Invalid capacity")

    with tempfile.TemporaryDirectory() as tmp:

        root = Path(tmp)
        runs = []
        buffer = []

        def spill():

            path = root / f"run-{len(runs)}.txt"

            with path.open("w") as file:

                for value in sorted(buffer):
                    file.write(f"{value}\n")

            runs.append(path)
            buffer.clear()

        for value in values:

            buffer.append(value)

            if len(buffer) >= capacity:
                spill()

        if buffer:
            spill()

        files = [
            path.open()
            for path in runs
        ]

        try:

            iterators = [
                map(int, file)
                for file in files
            ]

            yield from heapq.merge(*iterators)

        finally:

            for file in files:
                file.close()
```

This illustrates bounded record-count buffering, sorted runs and streaming merge.

It is not Spark's byte-aware memory manager and has not been separately execution-tested in this lesson.

## **7.11 Shuffle fetch failure and recovery**

Recall Lesson 14's stage-recomputation model.

When a required shuffle block becomes unavailable, the downstream computation cannot safely finish using incomplete data.

**Completed map outputs**

Map 0

Map 1

Map 2

Map 3

Downstream fetch cannot retrieve Map 1

Invalidate missing output metadata

Recompute required map partition

Resume required downstream computation

A production Spark recovery can involve task retries, failed stage attempts, output metadata updates and upstream recomputation.

The exact recovery scope depends on which outputs remain available.

# **8. Shuffle cost models, data skew and Adaptive Query Execution**

## **8.1 A simplified shuffle cost model**

Let:

- \\(B\\): serialized shuffle volume.
- \\(r\\): compression ratio.
- \\(f\\): fraction requiring remote transfer.
- \\(W_d\\): effective disk-write bandwidth.
- \\(R_d\\): effective disk-read bandwidth.
- \\(W_n\\): effective network bandwidth.

A simplified additive model is:

\\[ T\_{shuffle}\approx T\_{serialize}+T\_{compress} +\frac{Br}{W_d} +\frac{Br}{R_d} +\frac{Brf}{W_n} +T\_{deserialize}+T\_{spill} \\]

This model is useful for reasoning about cost components.

It is not an exact Spark wall-clock prediction because operations may overlap and resources are distributed.

## **8.2 Worked enterprise shuffle calculation**

Assume:

| Parameter                      | Value    |
| ------------------------------ | -------- |
| Uncompressed shuffle           | 400 GiB  |
| Compression ratio              | 0.40     |
| Remote fraction                | 75%      |
| Aggregate disk-write bandwidth | 8 GiB/s  |
| Aggregate disk-read bandwidth  | 10 GiB/s |
| Aggregate network bandwidth    | 4 GiB/s  |

Compressed shuffle:

\\[ 400\times0.40=160\ GiB \\]

Remote transfer:

\\[ 160\times0.75=120\ GiB \\]

Modeled costs:

| Component                    | Calculation | Duration |
| ---------------------------- | ----------- | -------- |
| Disk write                   | 160 / 8     | 20 s     |
| Disk read                    | 160 / 10    | 16 s     |
| Network                      | 120 / 4     | 30 s     |
| Serialization and codec work | Assumed     | 12 s     |
| Additional spill             | Assumed     | 8 s      |
| Total additive estimate      |             | 86 s     |

0 s8 s16 s24 s32 sWriteReadNetworkCodecSpill

Network transfer is the largest modeled component.

A possible optimization is to reduce the shuffle volume through filtering, projection or partial aggregation before adding more network capacity.

## **8.3 Data skew**

Data skew occurs when partitions contain unequal amounts of data or require unequal amounts of computation.

Consider eight shuffle partitions containing one million records.

0200K400K600K800KP0P1P2P3P4P5P6P7

Average:

\\[ \mu=\frac{1,000,000}{8}=125,000 \\]

Maximum-to-mean ratio:

\\[ Skew\_{mean}=\frac{650,000}{125,000}=5.2 \\]

Maximum-to-median ratio:

\\[ Skew\_{median}=\frac{650,000}{50,000}=13 \\]

A single large partition can dominate the stage completion time.

## **8.4 Skew measurement techniques**

| Metric                     | Interpretation                                  |
| -------------------------- | ----------------------------------------------- |
| Maximum / mean             | Largest partition relative to average           |
| Maximum / median           | Largest partition relative to typical partition |
| Coefficient of variation   | Relative variability                            |
| P95 / median               | Upper-tail imbalance                            |
| Empty partition percentage | Underutilized partition destinations            |
| Maximum task duration      | Potential stage straggler                       |
| Maximum shuffle read bytes | Potential data-volume imbalance                 |
| Maximum spill bytes        | Potential execution-memory imbalance            |

Coefficient of variation:

\\[ CV=\frac{\sigma}{\mu} \\]

Where:

\\[ \sigma= \sqrt{\frac{1}{P} \sum\_{i=1}^{P}(x_i-\mu)^2} \\]

Python implementation:

```python
from statistics import mean, median, pstdev

def skew_metrics(loads):

    if not loads or sum(loads) == 0:
        raise ValueError("No measurable workload")

    avg = mean(loads)
    med = median(loads)

    return {
        "partitions": len(loads),
        "total": sum(loads),
        "minimum": min(loads),
        "maximum": max(loads),
        "mean": avg,
        "median": med,
        "max_mean": max(loads) / avg,
        "max_median": (
            max(loads) / med
            if med else None
        ),
        "cv": pstdev(loads) / avg,
        "empty_partitions": sum(
            n == 0 for n in loads
        )
    }
```

These metrics should be computed for the appropriate workload unit: rows, serialized bytes, aggregation states or task duration.

A balanced row count does not necessarily imply balanced computational cost.

## **8.5 Hot keys**

A hot key is a key associated with a disproportionately large amount of data.

Enterprise banking examples include:

| Hot key                  | Possible cause                             |
| ------------------------ | ------------------------------------------ |
| Settlement account       | Many transactions share a clearing account |
| Large corporate account  | High transaction volume                    |
| Major currency           | SGD or USD dominates the dataset           |
| Popular branch           | Central processing location                |
| Null customer identifier | Missing-key data-quality issue             |
| Current business date    | Recent data dominates historical data      |

Suppose a single key represents 60% of all records.

With 16 hash partitions, the largest partition must contain at least 60% of the input records before any applicable partial aggregation.

Therefore:

\\[ Skew\_{mean}\geq0.60\times16=9.6 \\]

Increasing the partition count to 32 gives:

\\[ Skew\_{mean}\geq0.60\times32=19.2 \\]

More partitions cannot independently split an indivisible hot key.

## **8.6 Salting**

Salting introduces a secondary key to distribute records belonging to a hot key across multiple intermediate partitions.

**Hot account A001**

# **800,000 records**

Assign deterministic salt from 0 to 7

A001:0

\~100k rows

A001:1

\~100k rows

A001:2

\~100k rows

A001:3

\~100k rows

A001:4

\~100k rows

A001:5

\~100k rows

A001:6

\~100k rows

A001:7

\~100k rows

Compute eight partial aggregates

Remove salt and merge by A001

The salted aggregation requires two logical aggregation levels.

First:

\\[ Partial(k,s)= \sum\_{i:key_i=k,\ salt_i=s} amount_i \\]

Then:

\\[ Final(k)=\sum_s Partial(k,s) \\]

## **8.7 PySpark salted banking aggregation**

```python
from pyspark.sql import functions as F

salt_buckets = 8

salted = transactions.withColumn(
    "salt",
    F.pmod(
        F.xxhash64("transaction_id"),
        F.lit(salt_buckets)
    )
)
```

First aggregation:

```python
partial = (
    salted
    .groupBy(
        "account_id",
        "currency",
        "salt"
    )
    .agg(
        F.sum("signed_amount").alias("partial_net"),
        F.count("*").alias("partial_count")
    )
)
```

Final aggregation:

```python
final = (
    partial
    .groupBy(
        "account_id",
        "currency"
    )
    .agg(
        F.sum("partial_net").alias("net_amount"),
        F.sum("partial_count").alias("transaction_count")
    )
)
```

The salt is derived from the transaction identifier rather than an uncontrolled random value.

This improves reproducibility.

Salting does not guarantee that all salt values reach different physical partitions; the composite keys are still subject to partition routing.

It also introduces additional aggregation and potentially additional shuffle work.

For ordinary sums and counts, Spark SQL's existing partial aggregation may already reduce hot-key shuffle volume sufficiently. Measure before introducing salting.

## **8.8 Salting cost calculator**

### **Hot-key salting model**

Records belonging to hot key800,000

Salt buckets8

Unsplit hot-key records

# **800,000**

Ideal records per salt

# **100,000**

Ideal hot-key subdivision

# **8×**

Partial states to merge

# **8**

Assumes uniformly distributed salts. Does not account for hash collisions, existing map-side aggregation or additional shuffle costs.

## **8.9 Skewed joins**

Consider a large transactions table joined to an accounts table.

```python
joined = transactions.join(
    accounts,
    "account_id"
)
```

If a single account has millions of transactions, a shuffle join can create an expensive hot-key partition.

Possible strategies include:

| Strategy                | Appropriate circumstances                            |
| ----------------------- | ---------------------------------------------------- |
| Broadcast join          | One side is sufficiently small                       |
| AQE skew join handling  | Supported skewed shuffle join                        |
| Selective salting       | Severe hot-key imbalance remains                     |
| Pre-aggregation         | Business semantics permit aggregation before joining |
| Hot-key isolation       | A small set of known keys dominates the workload     |
| Data-quality correction | Skew originates from invalid or missing keys         |

For salted joins, matching records from the smaller side may need to be replicated across salt values. This introduces additional data volume and must preserve join semantics.

## **8.10 Adaptive Query Execution**

Adaptive Query Execution, or AQE, uses runtime execution statistics to modify supported portions of a Spark SQL physical plan.

Important capabilities include:

- Coalescing small post-shuffle partitions.
- Optimizing skewed shuffle joins.
- Changing applicable join strategies.
- Using local shuffle readers where appropriate.

Initial physical plan

Execute shuffle query stage

Collect actual runtime statistics

Coalesce partitions

Optimize skew

Change join strategy

Execute adapted physical plan

AQE operates within the structured execution engine.

It should not be confused with the DAGScheduler's ordinary task retry and stage-recovery mechanisms.

## **8.11 Shuffle partition coalescing**

Suppose the initial shuffle produces eight partitions:

```plaintext
8, 12, 5, 7, 90, 10, 9, 11 MiB
```

An illustrative advisory target is 64 MiB.

AQE may combine adjacent small shuffle partitions into fewer reader partitions.

**Before coalescing — eight partitions**

P0

**8 MiB**

P1

**12 MiB**

P2

**5 MiB**

P3

**7 MiB**

P4

**90 MiB**

P5

**10 MiB**

P6

**9 MiB**

P7

**11 MiB**

**Illustrative result — three reader partitions**

P0–P3

## **32 MiB**

P4

## **90 MiB**

P5–P7

## **30 MiB**

Conceptual grouping, not a prediction of Spark's exact coalescing algorithm.

Coalescing generally changes how downstream tasks read existing shuffle outputs. It does not necessarily rewrite all the original map-output files.

## **8.12 AQE configuration**

| Configuration                                                 | Purpose                                                       |
| ------------------------------------------------------------- | ------------------------------------------------------------- |
| `spark.sql.adaptive.enabled`                                  | Enable AQE                                                    |
| `spark.sql.adaptive.coalescePartitions.enabled`               | Enable supported partition coalescing                         |
| `spark.sql.adaptive.advisoryPartitionSizeInBytes`             | Advisory post-shuffle partition size                          |
| `spark.sql.adaptive.coalescePartitions.parallelismFirst`      | Influence the balance between parallelism and advisory sizing |
| `spark.sql.adaptive.skewJoin.enabled`                         | Enable supported skew join optimization                       |
| `spark.sql.adaptive.skewJoin.skewedPartitionFactor`           | Relative skew threshold                                       |
| `spark.sql.adaptive.skewJoin.skewedPartitionThresholdInBytes` | Absolute skew threshold                                       |
| `spark.sql.shuffle.partitions`                                | Initial or conventional SQL shuffle partition count           |

Common Apache Spark defaults include an advisory partition size of 64 MiB, a skew factor of five and an absolute skew threshold of 256 MiB.

Databricks Runtime can use different defaults, automatic optimization and managed configuration restrictions.

## **8.13 AQE skew detection mathematics**

Suppose shuffle partition sizes are:

```plaintext
20, 22, 18, 25, 21, 24, 800 MiB
```

Median:

\\[ Median=22\ MiB \\]

Relative threshold:

\\[ 5\times22=110\ MiB \\]

Absolute threshold:

\\[ 256\ MiB \\]

Under the illustrative conventional thresholds, a partition must exceed both:

\\[ Size>\max(110,256) \\]

The 800 MiB partition qualifies as skewed.

For eligible joins, AQE may split the skewed partition into smaller work units and replicate matching data from the other join side where required.

AQE does not universally split arbitrary hot-key aggregations.

# **9. SQL Server comparisons and enterprise banking architecture**

## **9.1 SQL Server parallel exchange operators**

SQL Server uses exchange operators to coordinate data movement between parallel execution branches.

Important logical exchange operations include:

- Distribute Streams.
- Repartition Streams.
- Gather Streams.

**SQL Server**

Parallel scan workers

Repartition Streams

Parallel hash aggregation

Gather Streams

**Apache Spark**

Distributed scan tasks

Shuffle Exchange

Distributed aggregation

Result or table write

## **9.2 Technical comparison**

| SQL Server           | Apache Spark                                                        |
| -------------------- | ------------------------------------------------------------------- |
| Repartition Streams  | Hash or other shuffle exchange                                      |
| Distribute Streams   | Related to distributing execution work                              |
| Gather Streams       | Related to combining parallel results                               |
| Worker thread        | Task execution thread                                               |
| MAXDOP               | Related to execution parallelism, not equivalent to partition count |
| Memory grant         | Execution-memory allocation mechanisms                              |
| TempDB spill         | Local execution or shuffle spill                                    |
| Parallel worker skew | Partition and task skew                                             |
| Exchange buffering   | Shuffle and transport buffering                                     |
| Execution plan       | Physical execution plan                                             |
| Query Store          | Historical execution diagnostics                                    |

Conventional SQL Server exchanges often pipeline data between workers within a database instance.

Conventional Spark shuffle commonly materializes intermediate map outputs and transfers them across executor processes.

This difference affects latency, fault recovery, network traffic and storage requirements.

## **9.3 SQL Server banking query example**

```sql
SELECT
    business_date,
    currency,
    COUNT_BIG(*) AS transaction_count,
    SUM(signed_amount) AS net_amount
FROM dbo.transactions
WHERE status = 'POSTED'
GROUP BY
    business_date,
    currency
OPTION (MAXDOP 8);
```

A possible parallel plan includes:

```plaintext
Parallel Scan
    ↓
Partial Aggregate
    ↓
Repartition Streams
    ↓
Final Aggregate
    ↓
Gather Streams
```

The actual execution plan depends on statistics, indexes, estimated costs, SQL Server version and available resources.

The equivalent Spark SQL computation:

```sql
SELECT
    business_date,
    currency,
    COUNT(*) AS transaction_count,
    SUM(signed_amount) AS net_amount
FROM banking.silver.transactions
WHERE status = 'POSTED'
GROUP BY
    business_date,
    currency;
```

A representative Spark plan includes:

```plaintext
Scan
    ↓
Filter
    ↓
Partial HashAggregate
    ↓
Exchange
    ↓
Final HashAggregate
```

The two engines share important relational execution concepts, but their resource and recovery architectures differ.

## **9.4 Proposed enterprise banking data distribution**

SQL Server banking systems · CDC · reference feeds

**Bronze — governed raw ingestion**

Preserve source records, source versions, arrival metadata and integrity evidence.

Validation · deduplication · key-based shuffle

**Silver — validated transactions**

Exact decimal amounts, normalized business dates, valid account relationships and governed schema.

Partial aggregation · shuffle · final aggregation

**Gold — financial reporting**

Daily reconciliation, settlement totals, branch analytics and regulatory reporting.

Independent financial reconciliation and publication controls

The architecture carries forward the governed Bronze, Silver and Gold design from Lesson 11.

This is a proposed production architecture, not a newly deployed Databricks environment.

## **9.5 Banking partition strategy decision matrix**

| Workload                  | Candidate execution distribution | Primary concern          |
| ------------------------- | -------------------------------- | ------------------------ |
| Transaction deduplication | Transaction ID                   | Duplicate identity       |
| Account enrichment        | Account ID                       | Join skew                |
| Daily settlement          | Business date and currency       | Hot date or currency     |
| Branch reporting          | Branch ID and date               | Unequal branch volume    |
| Time-ordered processing   | Range partitioning by timestamp  | Unequal time ranges      |
| Large table write         | Balanced execution partitions    | Small files              |
| Regulatory aggregation    | Partial and final aggregation    | Exact financial controls |

Execution partitioning and persistent Delta table organization should be designed separately.

For example, hashing by `transaction_id` may be useful for deduplication without being an appropriate persistent table partitioning strategy.

# **10. Actual Python shuffle implementation and practical laboratories**

## **10.1 Implementation package**

I recovered the actual M02, Lesson 13 and Lesson 14 packages and implemented an indexed, disk-backed shuffle simulator using their original banking fixtures and aggregation functions.

**Download Lesson 15 — Partitioning and Shuffle Engine**

Executable Python implementation and actual regression evidence.

The implementation extends our previous work from in-memory logical shuffle routing to actual local data files, index files, serialized blocks, compression, integrity verification and missing-output recovery.

## **10.2 Implementation architecture**

Original M01 fixtures

Lesson 14 Scheduler

**Map-side processing**

Lesson 13 exact partial aggregation

Hash or range partition routing

JSON serialization and optional zlib compression

Map data files

Serialized destination blocks

Map index files

Offsets and SHA-256 hashes

**Reduce-side processing**

Indexed reads · checksum verification · decompression · exact aggregation

Reference reconciliation equality

## **10.3 Actual implementation components**

| Component           | Implementation                                   |
| ------------------- | ------------------------------------------------ |
| Input partitioning  | Original Lesson 13 `partition()`                 |
| Partial aggregation | Original Lesson 13 `partial()`                   |
| Task scheduling     | Original Lesson 14 `Scheduler`                   |
| Hash routing        | CRC32                                            |
| Range routing       | Binary search over ordered key boundaries        |
| Serialization       | Compact JSON                                     |
| Compression         | Optional zlib                                    |
| Shuffle storage     | Actual local binary files                        |
| Shuffle index       | JSON offsets and hashes                          |
| Integrity           | SHA-256 per serialized block                     |
| Recovery            | Recompute a deliberately deleted map-output file |
| Reconciliation      | Exact scaled-integer financial comparison        |

## **10.4 Actual deterministic routing implementation**

```python
import bisect
import zlib

def route(key, n, mode, bounds=()):

    if mode == "hash":

        return (
            zlib.crc32(key.encode()) % n
        )

    if mode == "range":

        return bisect.bisect_right(
            bounds,
            key
        )

    raise ValueError(mode)
```

The range implementation derives boundaries from the sorted distinct aggregation keys.

Unlike production Spark, it uses complete knowledge of these keys rather than distributed sampling.

This was an intentional educational design decision to isolate routing correctness.

## **10.5 Actual shuffle writer**

The following is the core implementation from `shuffle.py`.

```python
import json
import hashlib
import zlib

def write_map(
    root,
    i,
    rows,
    n,
    mode,
    bounds,
    compressed
):

    c, u, _ = partial(rows)

    buckets = [
        []
        for _ in range(n)
    ]

    for k in sorted(c):

        destination = route(
            k,
            n,
            mode,
            bounds
        )

        buckets[destination].append(
            [k, c[k], u[k]]
        )

    offsets = [0]
    hashes = []
    raw_bytes = 0

    with (root / f"{i}.data").open("wb") as f:

        for bucket in buckets:

            raw = json.dumps(
                bucket,
                separators=(",", ":")
            ).encode()

            raw_bytes += len(raw)

            payload = (
                zlib.compress(raw)
                if compressed
                else raw
            )

            f.write(payload)

            offsets.append(
                offsets[-1] + len(payload)
            )

            hashes.append(
                hashlib.sha256(payload).hexdigest()
            )

    (root / f"{i}.index").write_text(
        json.dumps({
            "offsets": offsets,
            "hashes": hashes
        })
    )

    return {
        "records": sum(map(len, buckets)),
        "bytes": offsets[-1],
        "raw_bytes": raw_bytes
    }
```

Every map task creates:

```plaintext
<map-id>.data
<map-id>.index
```

Each destination block is serialized separately.

Unlike Spark's conventional binary index format, our index uses JSON for readability.

Even empty destination buckets have a serialized representation in this implementation.

## **10.6 Actual indexed shuffle reader**

```python
def read_block(root, i, j, compressed):

    idx = json.loads(
        (root / f"{i}.index").read_text()
    )

    a, b = idx["offsets"][j:j + 2]

    with (root / f"{i}.data").open("rb") as f:

        f.seek(a)

        payload = f.read(b - a)

    if (
        len(payload) != b - a
        or hashlib.sha256(payload).hexdigest()
        != idx["hashes"][j]
    ):

        raise ValueError("corrupt block")

    return json.loads(
        zlib.decompress(payload)
        if compressed
        else payload
    )
```

This performs actual indexed file-range reads.

The checksum verifies that the bytes read match the expected block payload.

This educational integrity mechanism does not provide authenticated storage against a malicious party capable of modifying both the data and its index.

## **10.7 Actual reduce-side implementation**

```python
from collections import Counter

def reader(j):

    c = Counter()
    u = Counter()
    records = 0

    for i in range(n):

        for k, count, units in read_block(
            root,
            i,
            j,
            compressed
        ):

            assert route(
                k,
                r,
                mode,
                bounds
            ) == j

            c[k] += count
            u[k] += units

            records += 1

    return dict(c), dict(u), records
```

The final aggregation uses the existing Lesson 13 `combine()` function.

```python
outputs = scheduler.stage(
    Stage(1, (0,), r),
    reader
)

assert (
    combine(outputs.values())
    ==
    expected
)
```

This verifies both deterministic destination routing and exact financial reconciliation.

## **10.8 Actual missing-output recovery**

The implementation deliberately deletes a completed map-output data file.

```python
(root / "0.data").unlink()
```

It then attempts to retrieve a block from the missing output.

```python
try:

    read_block(
        root,
        0,
        0,
        compressed
    )

except FileNotFoundError:

    maps[0] = writer(0)

    recovered += 1

else:

    raise AssertionError(
        "expected missing block"
    )
```

The missing map output is reconstructed from its original input partition.

The downstream stage then executes against the recovered files.

This is actual local file deletion and reconstruction, rather than merely removing an entry from an in-memory dictionary as in Lesson 14.

It does not reproduce a live Spark fetch failure or asynchronous stage resubmission.

## **10.9 Actual block corruption test**

A separate test modifies a byte in a generated shuffle data file.

```python
path = root / "0.data"

payload = bytearray(
    path.read_bytes()
)

payload[0] ^= 1

path.write_bytes(payload)
```

The reader subsequently attempts to retrieve the affected block.

```python
try:

    read_block(
        root,
        0,
        0,
        True
    )

except ValueError:

    corruption_detected = True

else:

    raise AssertionError(
        "corruption not detected"
    )
```

**Actual result: corruption detected successfully.**

The test demonstrates detection, not automatic corruption recovery.

## **Laboratory 1 — Actual regression execution results**

The implementation was executed against the original recovered M01 datasets.

Original fixture integrity

# **11 / 11**

Manifest-listed files verified

Shuffle regression scenarios

# **48 / 48**

Exact reference equality

Missing-output recovery

# **24 / 24**

Actual local files reconstructed

Block corruption test

# **PASS**

Modified payload rejected

The test matrix includes:

| Dimension              | Values                     |
| ---------------------- | -------------------------- |
| Dataset                | Golden, normal             |
| Input partitions       | 1, 8, 32                   |
| Destination partitions | 4                          |
| Distribution           | Hash, range                |
| Compression            | Disabled, enabled          |
| Recovery               | Normal, deleted map output |

Total scenarios:

\\[ 2\times3\times2\times2\times2=48 \\]

All 48 scenarios completed with exact reconciliation equality.

## **Laboratory 2 — Actual golden baseline partition distribution**

Configuration:

- Original 100-row golden baseline.
- Eight input partitions.
- Four destination partitions.
- Compression enabled.

Actual results:

Hash routing

Range routing

015304560P0P1P2P3

| Metric                   | Hash | Range |
| ------------------------ | ---- | ----- |
| Destination P0           | 0    | 25    |
| Destination P1           | 50   | 25    |
| Destination P2           | 50   | 25    |
| Destination P3           | 0    | 25    |
| Maximum / mean           | 2.00 | 1.00  |
| Empty destinations       | 2    | 0     |
| Final aggregation groups | 4    | 4     |
| Financial reconciliation | PASS | PASS  |

The four golden aggregation keys collided into two destinations under our CRC32 hash function.

Range partitioning assigned one group to each destination.

This is a useful demonstration that even a deterministic hash function can produce imbalance when the number of distinct keys is small.

## **Laboratory 3 — Actual normal workload partition distribution**

Configuration:

- Original 20,000-row normal workload.
- Eight input partitions.
- Four destination partitions.
- Compression enabled.

Hash routing

Range routing

02.5K5K7.5K10KP0P1P2P3

| Partition      | Hash routing | Range routing |
| -------------- | ------------ | ------------- |
| P0             | 8,669        | 4,538         |
| P1             | 8,043        | 5,506         |
| P2             | 1,556        | 5,538         |
| P3             | 1,732        | 4,418         |
| Total          | 20,000       | 20,000        |
| Maximum        | 8,669        | 5,538         |
| Mean           | 5,000        | 5,000         |
| Maximum / mean | 1.7338       | 1.1076        |

Hash skew ratio

# **1.7338×**

Range skew ratio

# **1.1076×**

The largest destination's represented record count decreased by:

\\[ \frac{8669-5538}{8669}\times100 \approx36.12\\% \\]

This is an actual result for our original workload and educational routing algorithms.

It is not proof that Spark's production range partitioner will outperform its hash partitioner.

Also, these loads count the original records represented by partial aggregate states. They are not direct measurements of reduce-task CPU time or shuffle block bytes.

## **Laboratory 4 — Actual map-side aggregation reduction**

For the normal workload with eight input partitions, the map tasks produced 110 partial aggregation records representing 20,000 original transactions.

### **Actual partial aggregation reduction**

Original transactions

20,000

Shuffled partial states

110

# **99.45% fewer records**

Actual simulator record-count reduction. Serialized byte reduction is measured separately.

Calculation:

\\[ 1-\frac{110}{20,000}=0.9945 \\]

The final result contains 75 distinct business-date and currency groups.

The low shuffle record count is specific to this grouping and the distribution of the original fixture.

A high-cardinality grouping could produce much less reduction.

## **Laboratory 5 — Actual compression measurements**

The following values are from the executed eight-map, four-reducer scenarios.

| Dataset | Routing | Raw payload bytes | Compressed bytes | Size reduction |
| ------- | ------- | ----------------- | ---------------- | -------------- |
| Golden  | Hash    | 504               | 728              | -44.44%        |
| Golden  | Range   | 504               | 728              | -44.44%        |
| Normal  | Hash    | 3,581             | 2,067            | 42.28%         |
| Normal  | Range   | 3,586             | 1,941            | 45.87%         |

Uncompressed

Compressed

0 B950 B1.9K B2.8K B3.8K BGolden hashGolden rangeNormal hashNormal range

This reveals an important engineering result:

**Compression increased the payload size for the tiny golden dataset.**

The overhead of compressing many very small destination blocks exceeded the available compression benefit.

For the larger normal workload, compression reduced payload bytes substantially.

These measurements exclude index-file bytes and filesystem allocation overhead.

They are actual zlib measurements, not Spark codec benchmarks.

## **Laboratory 6 — Actual financial reconciliation**

Every tested configuration preserved the golden financial controls.

| Business date | Currency | Count | Net amount |
| ------------- | -------- | ----- | ---------- |
| 2026-12-25    | SGD      | 25    | 115.0000   |
| 2026-12-25    | USD      | 25    | -140.0000  |
| 2026-12-26    | SGD      | 25    | 365.0000   |
| 2026-12-26    | USD      | 25    | -390.0000  |

The normal workload was compared across all 75 business-date and currency groups against the original Lesson 13 sequential aggregation reference.

The established currency-level controls are:

| Currency | Transactions | Net amount   |
| -------- | ------------ | ------------ |
| EUR      | 3,183        | -15,941.9325 |
| GBP      | 3,083        | -16,388.5375 |
| JPY      | 3,225        | 8,315.2801   |
| SGD      | 7,221        | -16,593.9358 |
| USD      | 3,288        | 8,932.3016   |

The normal-workload reference uses the same underlying exact aggregation function as the simulator. It verifies distribution and recovery consistency but is not an independent external financial ledger.

The golden dataset additionally uses the original Lesson 09 reconciliation implementation.

## **Laboratory 7 — Reproduce the actual implementation**

Extract the existing packages into a common directory.

```plaintext
banking-labs/
├── m02/
│   ├── banking-m01/
│   ├── lesson09/
│   └── integrate.py
├── lesson13/
│   └── simulate.py
├── lesson14/
│   └── scheduler.py
└── lesson15/
    ├── shuffle.py
    └── results.json
```

Run:

```bash
python lesson15/shuffle.py
```

Save fresh execution evidence:

```bash
python lesson15/shuffle.py > lesson15-run.json
```

Inspect the results:

```python
import json

with open("lesson15/results.json") as file:

    evidence = json.load(file)

print(
    "Verified files:",
    evidence["verified_files"]
)

print(
    "Completed scenarios:",
    len(evidence["trials"])
)

print(
    "Corruption detected:",
    evidence["corruption_detected"]
)
```

Expected output from the completed run:

```plaintext
Verified files: 11
Completed scenarios: 48
Corruption detected: True
```

The implementation requires only Python's standard library and our existing lesson packages.

## **Laboratory 8 — Traditional PySpark partition inspection**

The following Spark and Databricks laboratories are prepared for execution but have not been run against a live Spark runtime in this lesson.

For a compatible traditional local Spark environment:

```python
from pyspark.sql import SparkSession

spark = (
    SparkSession.builder
    .master("local[4]")
    .appName("BankingLesson15")
    .getOrCreate()
)
```

Create a synthetic dataset:

```python
df = spark.range(
    0,
    20000,
    numPartitions=8
)
```

Inspect partition distribution using the structured API:

```python
from pyspark.sql import functions as F

distribution = (
    df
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

Expected structural result for this initial range dataset:

```plaintext
8 partitions
2,500 rows per partition
20,000 total rows
```

Capture actual results from the running environment.

## **Laboratory 9 — Compare partitioning strategies**

```python
hash_df = transactions.repartition(
    8,
    "account_id"
)

range_df = transactions.repartitionByRange(
    8,
    "account_id"
)

round_df = transactions.repartition(8)
```

Define a reusable inspection function:

```python
def partition_distribution(frame):

    return (
        frame
        .withColumn(
            "_partition",
            F.spark_partition_id()
        )
        .groupBy("_partition")
        .count()
        .orderBy("_partition")
    )
```

Execute:

```python
partition_distribution(hash_df).show()

partition_distribution(range_df).show()

partition_distribution(round_df).show()
```

Note that empty partitions do not appear in a grouped row-count result. Account for them separately when calculating skew metrics.

Adaptive execution can also influence observed partitioning in applicable plans.

## **Laboratory 10 — Inspect shuffle exchanges**

```python
transactions.repartition(
    16,
    "account_id"
).explain("formatted")
```

Representative exchange:

```plaintext
Exchange hashpartitioning(account_id, 16)
```

Range partitioning:

```python
transactions.repartitionByRange(
    16,
    "posted_at"
).explain("formatted")
```

Representative exchange:

```plaintext
Exchange rangepartitioning(posted_at ASC NULLS FIRST, 16)
```

Round-robin:

```python
transactions.repartition(
    16
).explain("formatted")
```

Representative exchange:

```plaintext
Exchange RoundRobinPartitioning(16)
```

Compare these physical plans with:

```python
transactions.coalesce(
    4
).explain("formatted")
```

Look for a `Coalesce` operator rather than a full redistribution exchange, where the plan supports it.

## **Laboratory 11 — Databricks Free Edition integration**

Reuse our Lesson 09 parameterized notebook and the original M02 source validation logic.

Add execution parameters:

```python
dbutils.widgets.dropdown(
    "distribution",
    "hash",
    [
        "hash",
        "range",
        "round_robin",
        "automatic"
    ]
)

dbutils.widgets.dropdown(
    "partitions",
    "8",
    ["4", "8", "16", "32"]
)
```

Retrieve parameters:

```python
mode = dbutils.widgets.get(
    "distribution"
)

partitions = int(
    dbutils.widgets.get(
        "partitions"
    )
)
```

Use the validated `transactions` DataFrame created by the previous notebook.

```python
if mode == "hash":

    distributed = transactions.repartition(
        partitions,
        "business_date",
        "currency"
    )

elif mode == "range":

    distributed = transactions.repartitionByRange(
        partitions,
        "business_date",
        "currency"
    )

elif mode == "round_robin":

    distributed = transactions.repartition(
        partitions
    )

else:

    distributed = transactions
```

Use the existing governed volume paths rather than legacy DBFS mounts.

For example, if the names exist in your workspace:

```plaintext
/Volumes/workspace/banking_bronze/m01_fixtures/
```

The actual catalog, schema and volume names must match your Lesson 11 hierarchy.

## **Laboratory 12 — Exact reconciliation across partition strategies**

```python
def aggregate(frame):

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
    )
```

Collect the small aggregate result:

```python
def result_map(frame):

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
```

Compare:

```python
reference = result_map(
    aggregate(transactions)
)

actual = result_map(
    aggregate(distributed)
)

assert actual == reference
```

For the golden baseline, additionally compare with the independent controls.

```python
from decimal import Decimal

golden = {
    ("2026-12-25", "SGD"):
        (25, Decimal("115.0000")),

    ("2026-12-25", "USD"):
        (25, Decimal("-140.0000")),

    ("2026-12-26", "SGD"):
        (25, Decimal("365.0000")),

    ("2026-12-26", "USD"):
        (25, Decimal("-390.0000"))
}

assert actual == golden
```

Use the original validated decimal schema and Asia/Singapore business-date conversion.

## **Laboratory 13 — Generate a controlled hot-key workload**

Create a separate synthetic workload rather than modifying the original banking fixtures.

```python
skewed = (
    spark.range(1000000)
    .withColumn(
        "account_id",
        F.when(
            F.col("id") < 600000,
            F.lit("HOT_ACCOUNT")
        )
        .otherwise(
            F.concat(
                F.lit("A"),
                F.pmod(
                    F.col("id"),
                    F.lit(10000)
                ).cast("string")
            )
        )
    )
)
```

Redistribute:

```python
distributed = skewed.repartition(
    16,
    "account_id"
)
```

Inspect:

```python
partition_distribution(
    distributed
).show(16)
```

At least one logical destination must represent the 600,000 hot-account records before aggregation.

Compare with round-robin distribution:

```python
partition_distribution(
    skewed.repartition(16)
).show(16)
```

Round-robin can distribute the rows more evenly but does not preserve hot-account co-location.

## **Laboratory 14 — Compare salted and unsalted aggregation**

```python
unsalted = (
    skewed
    .groupBy("account_id")
    .count()
)
```

Salt the synthetic records:

```python
salted = skewed.withColumn(
    "salt",
    F.pmod(
        F.xxhash64("id"),
        F.lit(8)
    )
)
```

Compute two-level aggregation:

```python
partial = (
    salted
    .groupBy(
        "account_id",
        "salt"
    )
    .count()
)

salted_result = (
    partial
    .groupBy("account_id")
    .agg(
        F.sum("count").alias("count")
    )
)
```

Verify exact equality:

```python
assert (
    unsalted.exceptAll(
        salted_result
    ).count() == 0
)

assert (
    salted_result.exceptAll(
        unsalted
    ).count() == 0
)
```

Compare physical plans and execution metrics.

Do not assume that salting improves this particular count workload. Ordinary partial aggregation can already be highly effective.

## **Laboratory 15 — Inspect AQE behavior**

Where supported:

```python
spark.conf.set(
    "spark.sql.adaptive.enabled",
    "true"
)

spark.conf.set(
    "spark.sql.adaptive.coalescePartitions.enabled",
    "true"
)

spark.conf.set(
    "spark.sql.shuffle.partitions",
    "64"
)
```

Execute:

```python
result = aggregate(
    transactions
)

result.explain("formatted")

rows = result.collect()

result.explain("formatted")
```

Inspect the final adaptive plan where exposed.

Look for operators such as:

```plaintext
AdaptiveSparkPlan

ShuffleQueryStage

AQEShuffleRead

coalesced
```

Operator names and plan visibility vary by runtime.

If Databricks Free Edition rejects a configuration change, retain the managed defaults and inspect the supported query profile instead.

## **Laboratory 16 — Spark execution diagnostics**

In a traditional Spark UI, inspect:

Spark UI — execution investigation

SQL / DataFrame

Physical plan, exchange operators, adaptive plan

Jobs

Job duration and stage dependencies

Stages

Task distribution, shuffle read and write

Executors

Memory, disk, executor failures and workload distribution

Storage

Persisted datasets and cached partitions

Conceptual diagnostic navigation, not a screenshot of a live Spark UI.

Important metrics:

| Metric                  | Diagnostic question                                                  |
| ----------------------- | -------------------------------------------------------------------- |
| Shuffle write bytes     | How much intermediate data was produced?                             |
| Shuffle read bytes      | How much data was consumed?                                          |
| Remote bytes read       | How much required network transfer?                                  |
| Fetch wait time         | Was block retrieval delaying tasks?                                  |
| Memory bytes spilled    | How much execution state spilled, measured in memory representation? |
| Disk bytes spilled      | How many serialized bytes were written as spill data?                |
| Task duration           | Is the stage dominated by stragglers?                                |
| Records read            | Are input workloads balanced?                                        |
| Shuffle records written | Is partial aggregation effective?                                    |

Memory bytes spilled and disk bytes spilled can differ because of serialization and compression.

## **Laboratory 17 — Cloud execution evidence checklist**

### **Lesson 15 — Databricks laboratory**

0/13

Verify original M01 source integrity

Execute Lesson 09 parameterized notebook

Inspect input partition distribution

Compare hash, range and round-robin distribution

Compare repartition and coalesce plans

Inspect shuffle exchange operators

Measure shuffle read and write bytes

Run controlled synthetic hot-key experiment

Compare salted and unsalted aggregation

Inspect AQE coalescing where supported

Verify golden financial reconciliation

Verify all normal-workload reconciliation groups

Record runtime, compute and configuration limitations

Pending cloud laboratory work. The actual local Python regression scenarios have been completed separately.

# **11. Troubleshooting, anti-patterns and best practices**

## **11.1 Shuffle troubleshooting decision tree**

Slow Spark stageHigh shuffle volume?Inspect joins, exchanges andpartial aggregationLarge task imbalance?Inspect skew, hot keys andpartition sizesHigh spill volume?Inspect execution memoryand partition sizingHigh fetch wait?Inspect network and shuffleblock availabilityInspect scheduling, CPU andsource I/OYesNoYesNoYesNoYesNo

## **11.2 Troubleshooting matrix**

| Symptom                  | Potential cause                              | Investigation                        |
| ------------------------ | -------------------------------------------- | ------------------------------------ |
| Excessive shuffle write  | Unnecessary exchange                         | Physical plan                        |
| Excessive shuffle read   | Large joins or aggregations                  | Exchange input size                  |
| High remote read         | Distributed block movement                   | Local versus remote metrics          |
| Many empty partitions    | Too many destinations or low key cardinality | Key distribution                     |
| One very large partition | Hot key or uneven ranges                     | Partition-level records and bytes    |
| High spill               | Insufficient working memory                  | Sort and aggregation metrics         |
| Repeated fetch failure   | Missing shuffle outputs or transport failure | Executor and stage events            |
| Too many small tasks     | Excessive partitioning                       | Task duration and scheduler overhead |
| Slow final write         | Excessive coalescing                         | Output task distribution             |
| Incorrect totals         | Invalid routing or duplicate contributions   | Exact reconciliation                 |

## **11.3 Anti-pattern — Repartitioning before every transformation**

Avoid:

```python
df = df.repartition(200)

df = df.filter("status = 'POSTED'")

df = df.repartition(200)

df = df.select(
    "account_id",
    "signed_amount"
)

df = df.repartition(200)
```

Filtering and projection are generally narrow operations.

Repeated repartitioning can introduce unnecessary shuffle exchanges.

Prefer allowing the optimizer to determine required distribution unless there is a measured reason to intervene.

## **11.4 Anti-pattern — Shuffling unnecessary columns**

Avoid:

```python
result = transactions.repartition(
    200,
    "account_id"
)
```

when downstream processing only needs a few columns.

Where semantically appropriate:

```python
result = (
    transactions
    .select(
        "account_id",
        "currency",
        "signed_amount"
    )
    .repartition(
        200,
        "account_id"
    )
)
```

Catalyst may already perform column pruning, but examining the physical plan confirms whether unnecessary data is being carried through the exchange.

## **11.5 Anti-pattern — Using groupByKey when aggregation is sufficient**

Traditional RDD example:

```python
rdd.groupByKey().mapValues(sum)
```

This can move and retain all individual values.

Prefer an applicable combining operation:

```python
from operator import add

rdd.reduceByKey(add)
```

This enables local combining before redistribution.

For structured banking workloads, prefer DataFrame or SQL aggregation with appropriate decimal types.

## **11.6 Anti-pattern — Assuming more shuffle partitions always improve performance**

Increasing partitions can reduce average partition size.

However, it can also increase:

- Task scheduling overhead.
- Logical shuffle block counts.
- Fetch-request pressure.
- Empty partitions.
- Small-file output.
- Metadata overhead.

If a single hot key dominates the workload, increasing partition count alone may not resolve the bottleneck.

## **11.7 Anti-pattern — Applying salting universally**

Salting can introduce an additional exchange and additional aggregation work.

For joins, it can require data replication.

Apply it only when:

1. Skew is measured.
2. The affected keys are understood.
3. Existing AQE or partial aggregation is insufficient.
4. Correctness is verified.
5. The improvement exceeds the additional cost.

## **11.8 Anti-pattern — Treating shuffle outputs as durable banking data**

Shuffle files are intermediate execution artifacts.

They are not a replacement for:

- Delta transaction logs.
- Durable table commits.
- CDC checkpoints.
- Audit records.
- Reconciliation evidence.

A successful shuffle does not mean a financial dataset has been durably published.

## **11.9 Recommended optimization order**

1

Validate the business result

Preserve financial semantics and exact controls.

2

Inspect the physical plan

Identify expensive exchanges and join strategies.

3

Reduce input data

Filter rows and prune unnecessary columns.

4

Reduce shuffle volume

Use appropriate partial aggregation and join strategies.

5

Measure distribution

Inspect records, bytes, skew and task duration.

6

Adjust partitioning

Select an appropriate partition count and distribution.

7

Address persistent skew

Consider AQE, broadcast, selective salting or hot-key isolation.

8

Tune resources

Adjust memory, CPU and network capacity based on evidence.

9

Reconcile and benchmark again

Verify correctness and compare repeatable measurements.

# **12. Key takeaways, source-code investigation and progression**

## **12.1 Shuffle architecture consolidated**

| Component                   | Engineering responsibility                   |
| --------------------------- | -------------------------------------------- |
| Partitioner                 | Determine destination partition              |
| ShuffleDependency           | Define redistribution dependency             |
| ShuffleMapTask              | Produce map-side shuffle output              |
| SortShuffleManager          | Coordinate applicable shuffle implementation |
| ShuffleWriter               | Serialize and materialize map output         |
| ExternalSorter              | Sort, combine and spill intermediate data    |
| IndexShuffleBlockResolver   | Resolve indexed shuffle data blocks          |
| MapOutputTracker            | Locate available map outputs                 |
| BlockManager                | Participate in block storage and access      |
| ShuffleBlockFetcherIterator | Retrieve required shuffle blocks             |
| ShuffleReader               | Consume and reconstruct shuffled records     |
| DAGScheduler                | Coordinate applicable shuffle recovery       |
| AQE                         | Adapt supported structured execution plans   |

## **12.2 Apache Spark source-code investigation**

The following are the relevant upstream source-code entry points.

For detailed investigation, select the release tag corresponding to your Spark version.

| Source file                                                                                                                                                                                           | Investigation focus                       |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------- |
| [Partitioner.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/Partitioner.scala?utm_source=chatgpt.com)                                                        | HashPartitioner, RangePartitioner         |
| [Dependency.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/Dependency.scala?utm_source=chatgpt.com)                                                          | Narrow and shuffle dependencies           |
| [ShuffleMapTask.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/scheduler/ShuffleMapTask.scala?utm_source=chatgpt.com)                                        | Map task execution                        |
| [SortShuffleManager.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/shuffle/sort/SortShuffleManager.scala?utm_source=chatgpt.com)                             | Shuffle registration and writer selection |
| [SortShuffleWriter.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/shuffle/sort/SortShuffleWriter.scala?utm_source=chatgpt.com)                               | General sort shuffle writing              |
| [UnsafeShuffleWriter.java](https://github.com/apache/spark/blob/master/core/src/main/java/org/apache/spark/shuffle/sort/UnsafeShuffleWriter.java?utm_source=chatgpt.com)                              | Serialized shuffle path                   |
| [BypassMergeSortShuffleWriter.java](https://github.com/apache/spark/blob/master/core/src/main/java/org/apache/spark/shuffle/sort/BypassMergeSortShuffleWriter.java?utm_source=chatgpt.com)            | Bypass writer                             |
| [ExternalSorter.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/util/collection/ExternalSorter.scala?utm_source=chatgpt.com)                                  | Sorting, aggregation and spilling         |
| [IndexShuffleBlockResolver.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/shuffle/IndexShuffleBlockResolver.scala?utm_source=chatgpt.com)                    | Shuffle data and index files              |
| [MapOutputTracker.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/MapOutputTracker.scala?utm_source=chatgpt.com)                                              | Shuffle metadata                          |
| [BlockManager.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/storage/BlockManager.scala?utm_source=chatgpt.com)                                              | Distributed block management              |
| [ShuffleBlockFetcherIterator.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/storage/ShuffleBlockFetcherIterator.scala?utm_source=chatgpt.com)                | Shuffle block retrieval                   |
| [BlockStoreShuffleReader.scala](https://github.com/apache/spark/blob/master/core/src/main/scala/org/apache/spark/shuffle/BlockStoreShuffleReader.scala?utm_source=chatgpt.com)                        | Reduce-side shuffle reading               |
| [ShuffleExchangeExec.scala](https://github.com/apache/spark/blob/master/sql/core/src/main/scala/org/apache/spark/sql/execution/exchange/ShuffleExchangeExec.scala?utm_source=chatgpt.com)             | SQL physical shuffle exchange             |
| [AdaptiveSparkPlanExec.scala](https://github.com/apache/spark/blob/master/sql/core/src/main/scala/org/apache/spark/sql/execution/adaptive/AdaptiveSparkPlanExec.scala?utm_source=chatgpt.com)         | Adaptive execution                        |
| [CoalesceShufflePartitions.scala](https://github.com/apache/spark/blob/master/sql/core/src/main/scala/org/apache/spark/sql/execution/adaptive/CoalesceShufflePartitions.scala?utm_source=chatgpt.com) | Adaptive partition coalescing             |
| [OptimizeSkewedJoin.scala](https://github.com/apache/spark/blob/master/sql/core/src/main/scala/org/apache/spark/sql/execution/adaptive/OptimizeSkewedJoin.scala?utm_source=chatgpt.com)               | Skew join optimization                    |

These are source-reading references. I have not freshly fetched and inspected the upstream files during this lesson.

### **Recommended source-code reading sequence**

```plaintext
ShuffleExchangeExec
    ↓
ShuffleDependency
    ↓
DAGScheduler
    ↓
ShuffleMapTask
    ↓
SortShuffleManager
    ↓
ShuffleWriter
    ↓
ExternalSorter / serialized sorting
    ↓
IndexShuffleBlockResolver
    ↓
MapOutputTracker
    ↓
ShuffleBlockFetcherIterator
    ↓
BlockStoreShuffleReader
    ↓
Downstream physical operator
```

For AQE investigation:

```plaintext
AdaptiveSparkPlanExec
    ↓
Shuffle query stage statistics
    ↓
CoalesceShufflePartitions
    ↓
OptimizeSkewedJoin
    ↓
Adapted physical execution
```

## **12.3 Official references**

| Documentation                                                                                                                                                                 | Subject                                     |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------- |
| [Apache Spark RDD programming guide](https://spark.apache.org/docs/latest/rdd-programming-guide.html?utm_source=chatgpt.com)                                                  | Partitions, dependencies and shuffle        |
| [Apache Spark SQL performance tuning](https://spark.apache.org/docs/latest/sql-performance-tuning.html?utm_source=chatgpt.com)                                                | Partition sizing, AQE and join optimization |
| [Apache Spark configuration](https://spark.apache.org/docs/latest/configuration.html?utm_source=chatgpt.com)                                                                  | Shuffle, compression and execution settings |
| [Apache Spark tuning guide](https://spark.apache.org/docs/latest/tuning.html?utm_source=chatgpt.com)                                                                          | Serialization and memory engineering        |
| [Apache Spark monitoring](https://spark.apache.org/docs/latest/monitoring.html?utm_source=chatgpt.com)                                                                        | Shuffle metrics and event logs              |
| [Databricks Adaptive Query Execution](https://docs.databricks.com/aws/en/optimizations/aqe?utm_source=chatgpt.com)                                                            | Databricks adaptive optimization            |
| [Azure Databricks documentation](https://learn.microsoft.com/en-us/azure/databricks/?utm_source=chatgpt.com)                                                                  | Platform-specific engineering               |
| [SQL Server showplan operator reference](https://learn.microsoft.com/en-us/sql/relational-databases/showplan-logical-and-physical-operators-reference?utm_source=chatgpt.com) | Parallel exchange operators                 |

## **12.4 Actual implementation report**

Lesson 15 — Local execution evidence

# **Indexed shuffle and financial reconciliation verified**

Source integrity

# **11/11**

Regression scenarios

# **48/48**

Missing-output recoveries

# **24/24**

Corruption detection

# **PASS**

Original M01 fixtures recovered and verified

Original Lesson 09 golden reference reused

M02 integration code reused

Lesson 13 exact aggregation reused

Lesson 14 scheduler reused

Deterministic hash and range routing executed

Actual indexed shuffle files generated

Actual compression measurements collected

Partition skew measured

Missing shuffle files reconstructed

Corrupted shuffle payload rejected

Exact financial reconciliation preserved

## **12.5 Implementation decisions and limitations**

| Engineering component                  | Status                                            |
| -------------------------------------- | ------------------------------------------------- |
| Original fixture recovery              | Performed                                         |
| Source manifest verification           | Performed                                         |
| Hash partition routing                 | Implemented and executed                          |
| Range partition routing                | Implemented and executed                          |
| Round-robin routing                    | Standalone teaching example                       |
| Actual local shuffle data files        | Implemented and executed                          |
| Indexed block reads                    | Implemented and executed                          |
| Compression                            | Implemented and measured                          |
| Partition skew measurements            | Performed                                         |
| Missing map-output recovery            | Executed                                          |
| Block corruption detection             | Executed                                          |
| External merge sorting                 | Educational implementation, not separately tested |
| Actual network shuffle                 | Not performed                                     |
| Spark-compatible binary shuffle format | Not implemented                                   |
| Spark memory-manager integration       | Not implemented                                   |
| Live AQE execution                     | Pending                                           |
| Live PySpark and Databricks execution  | Pending                                           |
| Complete previous regression suites    | Not rerun                                         |
| Current upstream source inspection     | Reference links only                              |

I selected four destination partitions, CRC32 hash routing, exact distinct-key range boundaries, JSON serialization and zlib compression to make the local implementation deterministic and inspectable.

These are educational choices, not recommendations to replace Spark's production shuffle algorithms.

The simulator reuses validated original fixtures but does not independently implement the entire M01 CDC validation pipeline. Its shuffle writer also does not implement Spark-style atomic attempt commits or production memory spilling.

The original packages were not modified.

## **12.6 Implementation package**

Download Lesson 15 — Python Shuffle Engine and Actual Execution Evidence

| File                    | Purpose                                   |
| ----------------------- | ----------------------------------------- |
| `lesson15/shuffle.py`   | Executable indexed shuffle implementation |
| `lesson15/results.json` | Actual results for all 48 scenarios       |

The package requires our existing M02, Lesson 13 and Lesson 14 directories.

# **Curriculum progression**

Master roadmap lesson coverage

# **15 / 80 lessons**

# **18.75%**

Phase 01 — Data Engineering Foundations

M01 completed

Phase 02 — Databricks Platform Fundamentals

M02 local integration completed; cloud acceptance pending

Phase 03 — Spark Architecture and Execution

Lessons 13–15 covered; local execution verified

Phase 04 — SQL and PySpark Transformations

Phase 05 — Delta Lake

Phase 06 — Medallion Architecture and Data Modeling

Phase 07 — Batch Data Ingestion

Phase 08 — Streaming Data Ingestion

Phase 09 — Pipeline Development and Orchestration

Phase 10 — Governance and Security

Phase 11 — Production Engineering and Deployment

Phase 12 — Certification Preparation

Lesson coverage is separate from cloud laboratory acceptance. Progress follows our established 80-lesson curriculum sequence.

# **Next lesson**

## **Lesson 16 — Spark Memory Management, Caching, Persistence & Serialization**

Having established how Spark schedules tasks and redistributes data, the proposed next lesson investigates how execution resources manage the data being processed.

### **Next engineering focus — Executor memory**

**Executor process**

JVM heap

Unified memory region

Execution memory

Storage memory

User memory and reserved memory

Off-heap / native memory

Python worker memory

&#x20;Local disk cache and spill

Conceptual executor memory layout. Detailed accounting and resource boundaries will be covered in Lesson 16.

## **Reusable Lesson 16 prompt**

Start Lesson 16 — Spark Memory Management, Caching, Persistence & Serialization.

Follow our Databricks Data Engineering Master Roadmap v2.0 and established 12-section learning standard. Continue Phase 03 — Spark Architecture and Execution.

Teach me in full technical detail, including JVM heap and off-heap memory, executor memory overhead, driver memory, Python worker memory, UnifiedMemoryManager, execution memory, storage memory, reserved memory, user memory, TaskMemoryManager, MemoryConsumer, memory pages, on-heap and off-heap allocation, memory acquisition, eviction, execution-memory borrowing, hash aggregation memory, sorting memory, shuffle buffering, disk spill, ExternalSorter, UnsafeExternalSorter, Tungsten binary representations, UnsafeRow, Java serialization, Kryo serialization, Python pickle, Arrow, compression, garbage collection, executor out-of-memory failures, driver out-of-memory failures, BlockManager, MemoryStore, DiskStore, cache, persist, StorageLevel, unpersist, checkpointing, lineage truncation, Databricks disk caching and Photon memory considerations.

Include internal architecture diagrams, sequence diagrams, worked memory-sizing calculations, memory cost models, Apache Spark source-code investigation, SQL Server buffer pool and query memory grant comparisons, actual standalone Python memory manager, cache eviction and external spill implementations, practical PySpark and Databricks Free Edition laboratories and enterprise banking scenarios.

Carry forward our actual M01 banking fixtures, Lesson 09 parameterized notebook, Lesson 11 governed hierarchy, M02 integration package, Lesson 13 distributed-processing implementation, Lesson 14 scheduler and Lesson 15 indexed shuffle implementation.

Reuse the original 100-row golden baseline and 20,000-row normal workload. Include actual execution tests, bounded-memory processing, cache eviction measurements, spill-file generation, recovery and exact financial reconciliation.

Distinguish actual implementation results from conceptual Spark architecture and pending Databricks experiments. No knowledge assessment.

&#x20;Copy Lesson 16 prompt
