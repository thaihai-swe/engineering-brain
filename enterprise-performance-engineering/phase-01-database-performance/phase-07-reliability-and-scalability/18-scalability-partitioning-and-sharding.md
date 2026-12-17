---
status: learning
tags: [databases, query-profiler, reliability-and-scalability]
updated: 2026-12
---

# **Lesson 18 — Advanced Database Scalability, Partitioning, Sharding & Distributed Query Processing**

Phase 8 — Distributed Database Engineering & Enterprise Scalability

In Lessons 01–17, we investigated how individual database systems execute queries, optimize physical plans, manage memory, schedule workers, maintain indexes, coordinate transactions and diagnose production performance problems.

Now we move beyond the boundaries of a single database instance.

Imagine that you are responsible for an enterprise banking platform with the following workload:

| Workload characteristic   | Illustrative scale |
| ------------------------- | ------------------ |
| Customer accounts         | 50 million         |
| Payment transactions      | 5 billion          |
| Ledger entries            | 20 billion         |
| Peak payment throughput   | 100,000 TPS        |
| Daily data ingestion      | 2 TB               |
| Historical retention      | 7 years            |
| Operational regions       | 5                  |
| Payment latency objective | p99 below 100 ms   |

Even with excellent execution plans, carefully designed indexes and optimized transactions, a single database instance may eventually encounter architectural limits.

These limits include CPU capacity, memory bandwidth, storage throughput, transaction-log throughput, network capacity and contention over shared resources.

The fundamental question of Lesson 18 is:

**How do we distribute data and computation across physical resources while preserving query performance, transaction correctness and operational reliability?**

## **Lesson roadmap**

| Section | Topic                                            |
| ------- | ------------------------------------------------ |
| 01      | Vertical and horizontal scaling                  |
| 02      | Scalability theory and Amdahl's Law              |
| 03      | Universal Scalability Law                        |
| 04      | Partitioning versus sharding versus replication  |
| 05      | Range, list and hash partitioning                |
| 06      | SQL Server partition functions and schemes       |
| 07      | PostgreSQL declarative partitioning              |
| 08      | MySQL partitioning                               |
| 09      | Partition pruning and elimination                |
| 10      | Partition-wise joins and aggregation             |
| 11      | Local, global and aligned indexes                |
| 12      | Partition switching and sliding-window retention |
| 13      | Sharding architecture                            |
| 14      | Shard-key engineering                            |
| 15      | Consistent hashing and virtual nodes             |
| 16      | Data skew and hot shards                         |
| 17      | Distributed query execution                      |
| 18      | Scatter-gather execution                         |
| 19      | Broadcast, repartition and colocated joins       |
| 20      | Network shuffle and distributed costs            |
| 21      | Distributed aggregation                          |
| 22      | Distributed top-N and pagination                 |
| 23      | Replication and read scaling                     |
| 24      | Distributed consistency models                   |
| 25      | CAP and PACELC                                   |
| 26      | Distributed transactions and two-phase commit    |
| 27      | Saga patterns                                    |
| 28      | Resharding and online migration                  |
| 29      | Multi-tenant banking architecture                |
| 30      | Distributed observability                        |
| 31      | Before-and-after optimization                    |
| 32      | Enterprise banking case study                    |
| 33      | Practical laboratories                           |
| 34      | Production readiness and technical references    |

Reference platforms:

| Engine              | Version / scope                                                       |
| ------------------- | --------------------------------------------------------------------- |
| SQL Server          | 2022 / 2025                                                           |
| PostgreSQL          | 18                                                                    |
| MySQL               | 8.4 InnoDB                                                            |
| Distributed systems | General architecture and explicitly identified extensions or products |

An important distinction throughout this lesson: native table partitioning in these three engines does not automatically provide a shared-nothing distributed database. Multi-node execution requires additional architecture, middleware, extensions or a distributed database product.

The execution plans and performance figures used for calculations are illustrative. There is no knowledge assessment; the practical laboratories are implementation exercises.

# **1. Vertical and horizontal scaling**

## **1.1 Vertical scaling — scale up**

Vertical scaling increases the capacity of an existing server.

Examples:

| Resource           | Before    | After       |
| ------------------ | --------- | ----------- |
| CPU                | 16 cores  | 64 cores    |
| RAM                | 64 GiB    | 512 GiB     |
| Storage IOPS       | 10,000    | 100,000     |
| Storage throughput | 500 MiB/s | 2,000 MiB/s |
| Network            | 1 Gbps    | 25 Gbps     |

The database remains primarily within the same instance boundary.

## **1.2 Horizontal scaling — scale out**

Horizontal scaling adds nodes and distributes work across them.

**Vertical scaling**

One more powerful database server.

**Horizontal scaling**

Multiple servers sharing workload.

## **1.3 Engineering comparison**

| Dimension               | Vertical scaling      | Horizontal scaling                   |
| ----------------------- | --------------------- | ------------------------------------ |
| Application complexity  | Usually lower         | Usually higher                       |
| Local ACID transactions | Straightforward       | More difficult across nodes          |
| Network coordination    | Limited               | Potentially substantial              |
| Capacity limit          | Maximum node capacity | Distribution and coordination limits |
| Data placement          | Centralized           | Distributed                          |
| Failure blast radius    | Potentially large     | Can be localized                     |
| Operational complexity  | Lower                 | Higher                               |
| Query execution         | Mostly local          | May require distributed operators    |
| Scaling granularity     | Hardware/service tier | Additional nodes or shards           |

Horizontal scaling does not guarantee linear throughput growth. A poorly chosen shard key can cause most requests to reach one node while the others remain underutilized.

## **1.4 Why adding resources sometimes fails**

Recall the hot-account example from Lesson 16.

If every payment modifies the same settlement-balance record, and its serialized critical section lasts 5 ms:

\\[ TPS\_{\max}=\frac{1000}{5}=200 \\]

Adding 100 database servers does not remove that logical serialization requirement.

The architecture must reduce the critical-section duration, distribute independent state safely or redesign the business coordination mechanism.

# **2. Scalability theory and Amdahl's Law**

## **2.1 Speedup and efficiency**

Let:

\\[ S(N)=\frac{T(1)}{T(N)} \\]

Where:

- \\(T(1)\\) is the original execution time.
- \\(T(N)\\) is execution time with N processing units.
- \\(S(N)\\) is achieved speedup.

Parallel efficiency is:

\\[ E(N)=\frac{S(N)}{N} \\]

If eight nodes accelerate a query by six times:

\\[ E(8)=6/8=75\\% \\]

The remaining capacity is consumed by serial processing, coordination, communication, skew or other overhead.

## **2.2 Amdahl's Law**

If fraction \\(f\\) of an operation is serial, the theoretical speedup is:

\\[ S(N)=\frac{1}{f+\frac{1-f}{N}} \\]

Suppose a distributed analytical query has:

```
Serial coordinator processing: 10%
Parallelizable worker processing: 90%
```

With eight nodes:

\\[ S(8)=\frac{1}{0.1+0.9/8}=4.706 \\]

With infinitely many nodes:

\\[ S(\infty)=1/0.1=10 \\]

The serial portion establishes an upper speedup bound.

### **Amdahl's Law simulator**

Serial fraction

**10%**

Processing nodes

**8**

Speedup

# **4.71×**

Efficiency

# **58.8%**

Maximum speedup

# **10.0×**

Fixed-size workload model. Network communication, replication and additional coordination costs are not included.

## **2.3 Strong scaling versus weak scaling**

| Concept        | Fixed quantity      | Engineering question                                                       |
| -------------- | ------------------- | -------------------------------------------------------------------------- |
| Strong scaling | Total workload size | Can more nodes finish the same query faster?                               |
| Weak scaling   | Workload per node   | Can more nodes handle proportionally more data without increasing latency? |

Example strong scaling:

```
1 node processes 1 billion rows.
8 nodes process the same 1 billion rows.
```

Example weak scaling:

```
1 node processes 1 billion rows.
8 nodes process 8 billion rows.
```

For a rapidly growing banking platform, weak scaling is often especially important because the workload and dataset increase over time.

# **3. Universal Scalability Law (USL)**

Amdahl's Law explains why scalability eventually reaches a limit due to serial work.

The Universal Scalability Law goes further: it models how contention and coordination overhead can cause throughput to decline as more processing units or concurrent clients are added.

This is particularly relevant to distributed databases.

## **3.1 USL equation**

\\[ C(N)= \frac{N} {1+\alpha(N-1)+\beta N(N-1)} \\]

Where:

| Symbol       | Meaning                                                  |
| ------------ | -------------------------------------------------------- |
| \\(N\\)      | Number of processing units or modeled concurrent clients |
| \\(C(N)\\)   | Relative capacity compared with one unit                 |
| \\(\alpha\\) | Contention coefficient                                   |
| \\(\beta\\)  | Coherency or coordination coefficient                    |

The contention term grows linearly with N.

The coherency term grows quadratically with N.

This provides a useful empirical capacity model for systems with synchronization and coordination overhead.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://bioconductor.case.edu\&sz=32)

bioconductor.case.edu



## **3.2 Database interpretation**

| Source of overhead | Example                                         |
| ------------------ | ----------------------------------------------- |
| Contention         | Multiple transactions modifying one hot account |
| Contention         | Workers competing for a shared latch            |
| Contention         | A centralized query coordinator                 |
| Coherency          | Maintaining distributed cache consistency       |
| Coherency          | Cross-node transaction coordination             |
| Coherency          | Communication and state synchronization         |

These mechanisms are illustrative interpretations of fitted coefficients. The coefficients themselves do not identify a specific database wait type.

## **3.3 Worked example**

Assume:

\\[ \alpha=0.02,\qquad\beta=0.001 \\]

For 16 nodes:

\\[ C(16)= \frac{16} {1+0.02(15)+0.001(16)(15)} \\]

\\[ =\frac{16}{1.54}=10.39 \\]

For 64 nodes:

\\[ C(64)= \frac{64} {1+1.26+4.032} =10.17 \\]

Despite adding four times as many nodes, relative capacity becomes slightly lower.

| Nodes | Relative capacity | Efficiency |
| ----- | ----------------- | ---------- |
| 1     | 1.00×             | 100%       |
| 4     | 3.73×             | 93.3%      |
| 8     | 6.69×             | 83.6%      |
| 16    | 10.39×            | 64.9%      |
| 32    | 12.25×            | 38.3%      |
| 64    | 10.17×            | 15.9%      |
| 128   | 6.47×             | 5.1%       |

0×4×8×12×16×13671106128

## **3.4 Theoretical optimal concurrency**

For a suitable USL model with positive β and α below 1, the continuous maximum occurs at:

\\[ N\_{\text{peak}}= \sqrt{\frac{1-\alpha}{\beta}} \\]

For our example:

\\[ N\_{\text{peak}} = \sqrt{\frac{0.98}{0.001}} \approx31.3 \\]

The modeled peak occurs around 31 processing units.

Real systems require experimental validation rather than blindly deploying the calculated node count.

## **3.5 Interactive scalability simulator**

### **Universal Scalability Law calculator**

Contention coefficient α

**0.020**

Coherency coefficient β

**0.0010**

Processing units

**32**

Single-unit capacity

**1,000 TPS**

Modeled throughput

# **12,251 TPS**

Scaling efficiency

# **38.3%**

Relative capacity

# **12.25×**

Continuous peak position

# **31.3**

Illustrative USL model. In production, estimate the coefficients from repeated workload benchmarks rather than treating the selected values as measured properties.

## **3.6 Amdahl versus USL**

| Model                     | Best use                                                    |
| ------------------------- | ----------------------------------------------------------- |
| Amdahl's Law              | Fixed-workload parallel execution and serial bottlenecks    |
| Universal Scalability Law | Capacity curves including contention and coordination costs |
| Little's Law              | Relationship between throughput, latency and concurrency    |
| Queueing models           | Saturation and waiting behavior                             |

These are complementary models.

# **4. Partitioning versus sharding versus replication**

These terms are frequently confused.

## **4.1 Table partitioning**

A logical table is divided into physical subsets.

```
payments
├── payments_2026_01
├── payments_2026_02
├── payments_2026_03
└── payments_2026_04
```

Ordinary SQL still references the logical table.

Native table partitioning usually remains within one database instance and transaction-management domain.

## **4.2 Sharding**

Different subsets of a dataset are assigned to different independently operated database nodes.

```
Shard A: Tenants 1–1000
Shard B: Tenants 1001–2000
Shard C: Tenants 2001–3000
```

A router or distributed coordinator determines where data resides.

## **4.3 Replication**

Copies of the same logical data are maintained on multiple nodes.

Replication can support availability, disaster recovery, read scaling or other architectural requirements.

### **Three different data-distribution mechanisms**

## **4.4 Comparison**

| Requirement                       | Partitioning        | Sharding          | Replication                              |
| --------------------------------- | ------------------- | ----------------- | ---------------------------------------- |
| Divide a large table              | Yes                 | Yes, across nodes | No                                       |
| Efficient historical retention    | Often excellent     | Depends on design | Not its primary purpose                  |
| Scale write capacity across nodes | Not inherently      | Potentially       | Not ordinary primary/replica replication |
| Scale read capacity               | Limited by instance | Potentially       | Potentially                              |
| Preserve local joins              | Usually             | If colocated      | Yes, for replicated dataset              |
| Independent failure domains       | Not inherently      | Possible          | Possible                                 |
| Cross-node consistency concerns   | Usually no          | Yes               | Yes                                      |

## **4.5 Combining the three**

A mature banking database might implement:

```
Shard 01 — Tenant group A
    Primary database
        Monthly payment partitions
        Monthly ledger partitions
    High-availability replica
    Reporting replica

Shard 02 — Tenant group B
    Primary database
        Monthly payment partitions
        Monthly ledger partitions
    High-availability replica
    Reporting replica
```

The shard distributes ownership.

The partitions manage time-oriented physical storage.

The replicas provide redundancy or additional read capacity.

# **5. Range, list and hash partitioning**

## **5.1 Range partitioning**

Range partitioning assigns records according to ordered boundaries.

For a payment date:

```
P1: before 2026-01-01
P2: 2026-01-01 through 2026-01-31
P3: 2026-02-01 through 2026-02-28
P4: 2026-03-01 through 2026-03-31
P5: on or after 2026-04-01
```

Prefer half-open interval reasoning:

\\[ lower\le x\<upper \\]

This works well for timestamps because it avoids ambiguous end-of-day precision.

### **Typical uses**

| Dataset              | Partition key   |
| -------------------- | --------------- |
| Payments             | Posting date    |
| Financial ledger     | Accounting date |
| Audit records        | Event timestamp |
| Orders               | Order date      |
| Historical telemetry | Collection date |

Range partitioning is especially valuable when query filters and retention policies use the same chronological dimension.

## **5.2 List partitioning**

List partitioning assigns records to explicitly defined value groups.

```
P1: country_code IN ('SG', 'MY')
P2: country_code IN ('JP', 'KR')
P3: country_code IN ('GB', 'FR', 'DE')
```

Useful for relatively stable categories, business regions or selected tenant groups.

Do not confuse logical regional partitioning with physical data residency across different countries. A native partition can remain on the same server as every other partition.

## **5.3 Hash partitioning**

Hash partitioning distributes records using a hash-based rule.

Conceptually:

\\[ partition=H(key)\bmod N \\]

The objective is often to spread distinct keys across multiple physical subsets.

This is useful when chronological range partitioning would concentrate most writes in the newest partition.

## **5.4 Interactive partition-routing explorer**

### **Conceptual partition-routing simulator**

RangeListHash

Input key

**37**

**Selected partition: P1**

Uses four consecutive numeric intervals.

## **5.5 Native engine support**

| Partitioning method       | SQL Server                         | PostgreSQL                             | MySQL                               |
| ------------------------- | ---------------------------------- | -------------------------------------- | ----------------------------------- |
| Range                     | Native partition functions         | Native                                 | Native                              |
| List                      | No native list partition function  | Native                                 | Native                              |
| Hash                      | No native hash partition function  | Native                                 | Native HASH / KEY                   |
| Multilevel partitioning   | Not general native subpartitioning | Supported through partitioned children | Supported combinations              |
| Explicit physical mapping | Filegroups                         | Tablespaces where applicable           | Storage-engine partition structures |

In SQL Server, list-like or hash-like routing can be modeled using a suitable persisted computed partitioning column and range boundaries, subject to applicable restrictions. That is not equivalent to native LIST or HASH syntax.

# **6. SQL Server partition functions and partition schemes**

SQL Server separates the logical partitioning rule from the physical storage mapping.

This architecture is important when designing large transactional and historical tables.

## **6.1 Internal architecture**

Multiple partitions can map to the same filegroup. Separate filegroups are not mandatory, and separate filegroups do not necessarily mean separate physical storage devices.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **6.2 RANGE LEFT versus RANGE RIGHT**

Given boundaries:

```
2026-01-01
2026-02-01
2026-03-01
```

### **RANGE RIGHT**

Each boundary belongs to the partition on its right.

| Partition | Values                         |
| --------- | ------------------------------ |
| 1         | Before January 1               |
| 2         | January 1 through January 31   |
| 3         | February 1 through February 28 |
| 4         | March 1 onward                 |

### **RANGE LEFT**

Each boundary belongs to the partition on its left.

| Partition | Values                             |
| --------- | ---------------------------------- |
| 1         | January 1 and earlier              |
| 2         | After January 1 through February 1 |
| 3         | After February 1 through March 1   |
| 4         | After March 1                      |

For monthly date partitions, RANGE RIGHT often makes beginning-of-month boundaries easier to reason about.

## **6.3 Create a partition function**

Use a disposable database.

```
CREATE PARTITION FUNCTION pf_PaymentDate (DATE)

AS RANGE RIGHT

FOR VALUES
(
    '20260101',
    '20260201',
    '20260301',
    '20260401'
);
```

Four boundary values create five partitions.

\\[ PartitionCount=BoundaryCount+1 \\]

## **6.4 Create a partition scheme**

For the laboratory, place all partitions on the same filegroup:

```
CREATE PARTITION SCHEME ps_PaymentDate

AS PARTITION pf_PaymentDate

ALL TO ([PRIMARY]);
```

This provides partition-management and elimination opportunities without requiring additional filegroups.

## **6.5 Create a partitioned payment table**

```
CREATE TABLE dbo.PaymentFact
(
    payment_date DATE NOT NULL,

    payment_id BIGINT NOT NULL,

    tenant_id BIGINT NOT NULL,

    account_id BIGINT NOT NULL,

    amount DECIMAL(19,4) NOT NULL,

    currency_code CHAR(3) NOT NULL,

    payment_status VARCHAR(20) NOT NULL,

    CONSTRAINT PK_PaymentFact

        PRIMARY KEY CLUSTERED
        (
            payment_date,
            payment_id
        )

        ON ps_PaymentDate(payment_date)
)

ON ps_PaymentDate(payment_date);
```

The clustered primary key contains the partitioning column, allowing it to be unique and aligned with this partitioning design.

## **6.6 Create an aligned nonclustered index**

```
CREATE INDEX IX_PaymentFact_TenantDate

ON dbo.PaymentFact
(
    tenant_id,
    payment_date
)

INCLUDE
(
    amount,
    currency_code,
    payment_status
)

ON ps_PaymentDate(payment_date);
```

This index supports tenant-specific date-range access within the relevant partitions.

## **6.7 Determine the partition number**

```
SELECT
    $PARTITION.pf_PaymentDate
    (
        CAST('2026-02-15' AS DATE)
    )
    AS partition_number;
```

Expected:

```
partition_number = 3
```

Inspect population distribution:

```
SELECT
    $PARTITION.pf_PaymentDate(payment_date)
        AS partition_number,

    COUNT_BIG(*) AS row_count,

    MIN(payment_date) AS minimum_date,

    MAX(payment_date) AS maximum_date

FROM dbo.PaymentFact

GROUP BY
    $PARTITION.pf_PaymentDate(payment_date)

ORDER BY partition_number;
```

## **6.8 Inspect partition metadata**

```
SELECT
    OBJECT_NAME(p.object_id) AS table_name,

    i.name AS index_name,

    p.index_id,

    p.partition_number,

    p.rows AS approximate_rows,

    p.data_compression_desc

FROM sys.partitions p

JOIN sys.indexes i

    ON i.object_id = p.object_id

   AND i.index_id = p.index_id

WHERE p.object_id =
      OBJECT_ID('dbo.PaymentFact')

ORDER BY
    p.index_id,
    p.partition_number;
```

Useful catalog views include:

| View                        | Purpose                             |
| --------------------------- | ----------------------------------- |
| sys.partition_functions     | Partition function definitions      |
| sys.partition_range_values  | Boundary values                     |
| sys.partition_schemes       | Scheme definitions                  |
| sys.destination_data_spaces | Partition-to-data-space mapping     |
| sys.partitions              | Physical partition information      |
| sys.dm_db_partition_stats   | Approximate row and page statistics |

# **7. PostgreSQL declarative partitioning**

PostgreSQL models a partitioned parent as a logical relation with individual child relations.

## **7.1 Internal architecture**

\#chatgpt-mermaid-\_r_afs\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_afs\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_afs\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_afs\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_afs\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afs\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_afs\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_afs\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_afs\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_afs\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_afs\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_afs\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afs\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afs\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_afs\_ p{margin:0;}#chatgpt-mermaid-\_r_afs\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afs\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afs\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afs\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_afs\_ .label text,#chatgpt-mermaid-\_r_afs\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afs\_ .node rect,#chatgpt-mermaid-\_r_afs\_ .node circle,#chatgpt-mermaid-\_r_afs\_ .node ellipse,#chatgpt-mermaid-\_r_afs\_ .node polygon,#chatgpt-mermaid-\_r_afs\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_afs\_ .rough-node .label text,#chatgpt-mermaid-\_r_afs\_ .node .label text,#chatgpt-mermaid-\_r_afs\_ .image-shape .label,#chatgpt-mermaid-\_r_afs\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_afs\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_afs\_ .rough-node .label,#chatgpt-mermaid-\_r_afs\_ .node .label,#chatgpt-mermaid-\_r_afs\_ .image-shape .label,#chatgpt-mermaid-\_r_afs\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_afs\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_afs\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afs\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afs\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_afs\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_afs\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_afs\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_afs\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_afs\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_afs\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_afs\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afs\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afs\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_afs\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afs\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_afs\_ .icon-shape,#chatgpt-mermaid-\_r_afs\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_afs\_ .icon-shape p,#chatgpt-mermaid-\_r_afs\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_afs\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_afs\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_afs\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_afs\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_afs\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_afs\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_afs\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_afs\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_afs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afs\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_afs\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_afs\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_afs\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afs\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_afs\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_afs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afs\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_afs\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_afs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afs\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_afs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afs\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_afs\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_afs\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_afs\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_afs\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_afs\_ .node rect,#chatgpt-mermaid-\_r_afs\_ .node circle,#chatgpt-mermaid-\_r_afs\_ .node ellipse,#chatgpt-mermaid-\_r_afs\_ .node polygon,#chatgpt-mermaid-\_r_afs\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_afs\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_afs\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_afs\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_afs\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afs\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Parent table: payment_factJanuary partitionFebruary partitionMarch partitionJanuary local indexesFebruary local indexesMarch local indexes

The ordinary partitioned parent does not contain its own heap records. Data resides in its partitions.

PostgreSQL supports declarative range, list and hash partitioning, including partitioned children for multilevel designs.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **7.2 Range partitioning**

```
CREATE TABLE payment_fact
(
    payment_date DATE NOT NULL,

    payment_id BIGINT NOT NULL,

    tenant_id BIGINT NOT NULL,

    account_id BIGINT NOT NULL,

    amount NUMERIC(19,4) NOT NULL,

    currency_code CHAR(3) NOT NULL,

    payment_status VARCHAR(20) NOT NULL,

    PRIMARY KEY
    (
        payment_date,
        payment_id
    )
)

PARTITION BY RANGE(payment_date);
```

Create monthly partitions:

```
CREATE TABLE payment_fact_2026_01

PARTITION OF payment_fact

FOR VALUES FROM ('2026-01-01')

TO ('2026-02-01');
```

```
CREATE TABLE payment_fact_2026_02

PARTITION OF payment_fact

FOR VALUES FROM ('2026-02-01')

TO ('2026-03-01');
```

```
CREATE TABLE payment_fact_2026_03

PARTITION OF payment_fact

FOR VALUES FROM ('2026-03-01')

TO ('2026-04-01');
```

The lower bound is inclusive and the upper bound exclusive.

Unlike the SQL Server scheme above, these definitions do not automatically provide partitions for every date outside the declared ranges.

An insert without a matching partition fails unless an applicable default partition exists.

## **7.3 Create partitioned indexes**

```
CREATE INDEX ix_payment_fact_tenant_date

ON payment_fact
(
    tenant_id,
    payment_date
)

INCLUDE
(
    amount,
    currency_code,
    payment_status
);
```

The parent index represents a partitioned index structure with corresponding child indexes.

It is not one global B-tree containing records from every partition.

## **7.4 List partitioning**

```
CREATE TABLE regional_payments
(
    region_code VARCHAR(10) NOT NULL,

    payment_id BIGINT NOT NULL,

    amount NUMERIC(19,4) NOT NULL,

    PRIMARY KEY
    (
        region_code,
        payment_id
    )
)

PARTITION BY LIST(region_code);
```

```
CREATE TABLE regional_payments_sea

PARTITION OF regional_payments

FOR VALUES IN ('SG', 'MY', 'TH');
```

```
CREATE TABLE regional_payments_eu

PARTITION OF regional_payments

FOR VALUES IN ('DE', 'FR', 'NL');
```

```
CREATE TABLE regional_payments_other

PARTITION OF regional_payments

DEFAULT;
```

Default partitions can be operationally useful, but they also require monitoring. Adding a new explicit partition can require validating that the default partition contains no conflicting records.

## **7.5 Hash partitioning**

```
CREATE TABLE tenant_payments
(
    tenant_id BIGINT NOT NULL,

    payment_id BIGINT NOT NULL,

    amount NUMERIC(19,4) NOT NULL,

    PRIMARY KEY
    (
        tenant_id,
        payment_id
    )
)

PARTITION BY HASH(tenant_id);
```

```
CREATE TABLE tenant_payments_p0

PARTITION OF tenant_payments

FOR VALUES WITH
(
    MODULUS 4,
    REMAINDER 0
);
```

```
CREATE TABLE tenant_payments_p1

PARTITION OF tenant_payments

FOR VALUES WITH
(
    MODULUS 4,
    REMAINDER 1
);
```

```
CREATE TABLE tenant_payments_p2

PARTITION OF tenant_payments

FOR VALUES WITH
(
    MODULUS 4,
    REMAINDER 2
);
```

```
CREATE TABLE tenant_payments_p3

PARTITION OF tenant_payments

FOR VALUES WITH
(
    MODULUS 4,
    REMAINDER 3
);
```

PostgreSQL applies its partition hashing mechanism. Do not assume that a tenant's partition number is simply its numeric tenant ID modulo four.

## **7.6 Inspect physical record placement**

```
SELECT
    tableoid::regclass AS physical_partition,

    COUNT(*) AS rows

FROM payment_fact

GROUP BY tableoid

ORDER BY physical_partition;
```

Inspect the partition tree:

```
SELECT
    relid,

    parentrelid,

    isleaf,

    level

FROM pg_partition_tree('payment_fact');
```

This is especially useful when investigating multilevel partition hierarchies.

# **8. MySQL InnoDB partitioning**

MySQL supports native partitioning through the relevant storage-engine implementation.

For this course, we focus on InnoDB rather than MySQL NDB Cluster.

## **8.1 Range partitioning**

```
CREATE TABLE payment_fact
(
    payment_date DATE NOT NULL,

    payment_id BIGINT NOT NULL,

    tenant_id BIGINT NOT NULL,

    account_id BIGINT NOT NULL,

    amount DECIMAL(19,4) NOT NULL,

    currency_code CHAR(3) NOT NULL,

    payment_status VARCHAR(20) NOT NULL,

    PRIMARY KEY
    (
        payment_date,
        payment_id
    ),

    INDEX ix_payment_fact_tenant_date
    (
        tenant_id,
        payment_date
    )
)

ENGINE = InnoDB

PARTITION BY RANGE COLUMNS(payment_date)
(
    PARTITION p_before

        VALUES LESS THAN ('2026-01-01'),

    PARTITION p202601

        VALUES LESS THAN ('2026-02-01'),

    PARTITION p202602

        VALUES LESS THAN ('2026-03-01'),

    PARTITION p202603

        VALUES LESS THAN ('2026-04-01'),

    PARTITION p_future

        VALUES LESS THAN (MAXVALUE)
);
```

`RANGE COLUMNS` allows direct partitioning on supported date and other column types without requiring a date-to-integer conversion expression.

## **8.2 List partitioning**

```
CREATE TABLE regional_payments
(
    region_code CHAR(2) NOT NULL,

    payment_id BIGINT NOT NULL,

    amount DECIMAL(19,4) NOT NULL,

    PRIMARY KEY
    (
        region_code,
        payment_id
    )
)

ENGINE = InnoDB

PARTITION BY LIST COLUMNS(region_code)
(
    PARTITION p_sea

        VALUES IN ('SG', 'MY', 'TH'),

    PARTITION p_eu

        VALUES IN ('DE', 'FR', 'NL')
);
```

An unsupported region value cannot be inserted into this specific design without a corresponding partition.

## **8.3 Hash partitioning**

```
CREATE TABLE tenant_payments
(
    tenant_id BIGINT NOT NULL,

    payment_id BIGINT NOT NULL,

    amount DECIMAL(19,4) NOT NULL,

    PRIMARY KEY
    (
        tenant_id,
        payment_id
    )
)

ENGINE = InnoDB

PARTITION BY HASH(tenant_id)

PARTITIONS 8;
```

MySQL also supports `KEY` partitioning, which uses an engine-provided hashing mechanism.

## **8.4 Critical MySQL restrictions**

MySQL partitioning introduces important schema-design constraints.

| Restriction                                                                             | Engineering consequence                                                       |
| --------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------- |
| Partitioning columns must be included in every unique key                               | Global uniqueness by payment ID alone may require a different design          |
| User-partitioned InnoDB tables cannot participate in ordinary foreign-key relationships | Partitioning a relational OLTP schema may require substantial reconsideration |
| Partition indexes are local physical structures                                         | A lookup without the partition key may require multiple partition accesses    |

These restrictions are particularly significant in banking systems, where referential integrity and global transaction identity may be mandatory.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone+2



Do not remove important foreign-key constraints merely to introduce partitioning without designing and validating an equivalent integrity mechanism.

## **8.5 Inspect partition metadata**

```
SELECT
    TABLE_NAME,

    PARTITION_NAME,

    PARTITION_ORDINAL_POSITION,

    PARTITION_METHOD,

    PARTITION_EXPRESSION,

    PARTITION_DESCRIPTION,

    TABLE_ROWS,

    DATA_LENGTH,

    INDEX_LENGTH

FROM information_schema.PARTITIONS

WHERE TABLE_SCHEMA = DATABASE()

  AND TABLE_NAME = 'payment_fact'

ORDER BY PARTITION_ORDINAL_POSITION;
```

For InnoDB, `TABLE_ROWS` can be an estimate.

Use actual counts when exact record population is required.

# **9. Partition pruning and partition elimination**

This is the most important execution-plan concept in native table partitioning.

Partition pruning, also called partition elimination in SQL Server, removes partitions that cannot satisfy a query predicate.

## **9.1 Internal mechanism**

Suppose a payment table contains 12 monthly partitions.

The query requests only March.

### **Partition elimination**

Predicate: payment_date ≥ March 1 and before April 1

**Jan**

Pruned

**Feb**

Pruned

**Mar**

Accessed

**Apr**

Pruned

**May**

Pruned

**Jun**

Pruned

**Jul**

Pruned

**Aug**

Pruned

**Sep**

Pruned

**Oct**

Pruned

**Nov**

Pruned

**Dec**

Pruned

Partitions accessed

**1 / 12**

The optimizer does not need to inspect every partition when it can prove that only a subset can contain qualifying records.

## **9.2 Worked I/O calculation**

Suppose:

```
Total partitions: 84
Rows per partition: 100 million
Logical row payload: 128 bytes
Query scope: 1 month
```

Without elimination:

\\[ 84\times100M=8.4B\text{ candidate rows} \\]

With elimination:

\\[ 1\times100M=100M\text{ candidate rows} \\]

Modeled scan-population reduction:

\\[ 1-\frac{1}{84}=98.81\\% \\]

The corresponding logical payload:

| Strategy              | Modeled payload |
| --------------------- | --------------- |
| Full historical scan  | 1,075.2 GB      |
| One monthly partition | 12.8 GB         |

These figures describe logical row payload, not guaranteed physical I/O. Compression, indexes, page density and cache state affect actual access.

## **9.3 Interactive partition-pruning calculator**

### **Partition-elimination cost model**

Total partitions

**84**

Required partitions

**1**

Rows per partition

**100 million**

Modeled row width

**128 bytes**

Full scan payload

# **1075.20 GB**

Pruned scan payload

# **12.80 GB**

Population reduction

# **98.81%**

Idealized scan-work ratio

# **84.0×**

Assumes equal partition populations and full scans within selected partitions. Actual speedup can be smaller or larger depending on the physical plan.

## **9.4 SQL Server execution-plan evidence**

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
SET STATISTICS XML ON;

SELECT
    SUM(amount)

FROM dbo.PaymentFact

WHERE payment_date >= '20260201'

  AND payment_date < '20260301';

SET STATISTICS XML OFF;
```

Illustrative plan:

```
Stream Aggregate
    |
Clustered Index Seek
    Partitioned: True

    Actual Partition Count: 1

    Partitions Accessed: 3
```

Inspect the actual execution-plan properties and XML for:

- Partition ID predicates.
- Actual partition count.
- Actual partitions accessed.
- Actual rows read.
- Logical reads.

SQL Server represents partition access through an internal partition identifier in its query-processing architecture.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



A partitioned index seek can still examine a large population inside the selected partition.

## **9.5 PostgreSQL execution-plan evidence**

```
EXPLAIN
(
    ANALYZE,
    BUFFERS,
    VERBOSE
)

SELECT SUM(amount)

FROM payment_fact

WHERE payment_date >= DATE '2026-02-01'

  AND payment_date < DATE '2026-03-01';
```

Illustrative plan:

```
Aggregate
  -> Seq Scan on payment_fact_2026_02
       Filter:
         payment_date >= '2026-02-01'
         AND payment_date < '2026-03-01'
```

Only the February relation remains in the plan.

If several partitions are required, the plan may contain:

```
Append
  -> Seq Scan on payment_fact_2026_01
  -> Seq Scan on payment_fact_2026_02
```

Important distinction: an `Append` operator does not automatically mean all table partitions are accessed.

Inspect its actual children.

## **9.6 PostgreSQL runtime pruning**

Partition pruning can also occur during execution when suitable parameter values become available.

```
PREPARE monthly_payment_total(DATE, DATE) AS

SELECT SUM(amount)

FROM payment_fact

WHERE payment_date >= $1

  AND payment_date < $2;
```

For a diagnostic experiment:

```
SET plan_cache_mode = force_generic_plan;

EXPLAIN
(
    ANALYZE,
    BUFFERS
)

EXECUTE monthly_payment_total
(
    '2026-02-01',
    '2026-03-01'
);
```

Possible evidence:

```
Aggregate
  -> Append
       Subplans Removed: 2

       -> Seq Scan on payment_fact_2026_02
```

Other runtime-pruning scenarios may expose child plans that are never executed or execute different numbers of loops.

PostgreSQL supports pruning during planning, initialization and applicable execution phases.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



Cleanup:

```
DEALLOCATE monthly_payment_total;

RESET plan_cache_mode;
```

## **9.7 MySQL execution-plan evidence**

```
EXPLAIN

SELECT SUM(amount)

FROM payment_fact

WHERE payment_date >= '2026-02-01'

  AND payment_date < '2026-03-01';
```

Illustrative traditional EXPLAIN output:

| table        | partitions | type |
| ------------ | ---------- | ---- |
| payment_fact | p202602    | ALL  |

`type = ALL` here can indicate a full scan of the selected partition, not necessarily the complete logical table.

Also inspect:

```
EXPLAIN ANALYZE

SELECT SUM(amount)

FROM payment_fact

WHERE payment_date >= '2026-02-01'

  AND payment_date < '2026-03-01';
```

Use traditional or JSON EXPLAIN for partition-selection information and actual iterator execution to assess runtime work.

## **9.8 Partition-pruning anti-patterns**

Less desirable:

```
WHERE YEAR(payment_date) = 2026
  AND MONTH(payment_date) = 2
```

Generally preferable:

```
WHERE payment_date >= '2026-02-01'

  AND payment_date < '2026-03-01'
```

Certain expressions can still be optimized depending on the engine and partition definition. However, direct predicates compatible with the partition key make elimination easier to reason about and verify.

A query such as:

```
WHERE tenant_id = 1001
```

May still access every monthly date partition if no date constraint or other provable pruning condition is available.

## **9.9 Partition pruning versus indexing**

| Mechanism               | Reduces                                      |
| ----------------------- | -------------------------------------------- |
| Partition pruning       | Number of physical subsets accessed          |
| Index seek/range access | Records examined within the selected subsets |
| Covering index          | Additional base-table lookup work            |
| Compression             | Physical storage and potentially I/O         |
| Relational rewrite      | Unnecessary intermediate processing          |

The strongest physical design often combines these mechanisms.

# **10. Partition-wise joins and aggregation**

Partition-wise execution allows compatible partitions to be processed together rather than combining every record into one large intermediate operation.

## **10.1 Example architecture**

Suppose both payment headers and payment items are partitioned by payment date.

Their relationship includes:

```
payment_date
payment_id
```

A conventional execution strategy might concatenate all relevant partitions before joining.

A partition-wise strategy can join corresponding partition pairs independently.

**Conventional join**

**Partition-wise join**

## **10.2 Memory calculation**

Assume three partitions, each containing five million hash-build records.

Assumed hash-entry footprint:

```
80 bytes per record
```

A combined hash table:

\\[ 15M\times80=1.2\text{ GB} \\]

A single partition-local hash table:

\\[ 5M\times80=400\text{ MB} \\]

If the partition pairs are processed sequentially, peak hash-table demand may fall substantially.

However, if all three partition-local joins execute concurrently, their combined memory demand could approach or exceed the original amount.

**Partition-wise processing does not automatically reduce total memory consumption.**

## **10.3 PostgreSQL partition-wise join**

Create compatible partitioned payment-item relations.

```
CREATE TABLE payment_items
(
    payment_date DATE NOT NULL,

    payment_id BIGINT NOT NULL,

    line_no INT NOT NULL,

    line_amount NUMERIC(19,4) NOT NULL,

    PRIMARY KEY
    (
        payment_date,
        payment_id,
        line_no
    )
)

PARTITION BY RANGE(payment_date);
```

Create January, February and March children using exactly the corresponding date ranges from Section 7.

Enable a controlled experiment:

```
SET enable_partitionwise_join = on;

SET enable_partitionwise_aggregate = on;
```

Query:

```
EXPLAIN
(
    ANALYZE,
    BUFFERS
)

SELECT
    p.currency_code,

    SUM(i.line_amount)

FROM payment_fact p

JOIN payment_items i

    ON i.payment_date = p.payment_date

   AND i.payment_id = p.payment_id

GROUP BY p.currency_code;
```

Possible physical structure:

```
Finalize / Upper Aggregate
  -> Append

       -> Partial Aggregate
            -> Hash Join
                 -> January payments
                 -> January items

       -> Partial Aggregate
            -> Hash Join
                 -> February payments
                 -> February items

       -> Partial Aggregate
            -> Hash Join
                 -> March payments
                 -> March items
```

The exact plan depends on costs, aggregation eligibility, partition compatibility and parallelism.

PostgreSQL partition-wise execution can increase planning overhead and the number of memory-consuming operators. Test both settings rather than assuming that enabling them universally is beneficial.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



Cleanup:

```
RESET enable_partitionwise_join;

RESET enable_partitionwise_aggregate;
```

## **10.4 SQL Server and MySQL comparison**

SQL Server and MySQL can exploit partition-aware access and pruning. However, they do not provide the same explicit PostgreSQL partition-wise join planner settings.

| Engine       | Investigation                                                                     |
| ------------ | --------------------------------------------------------------------------------- |
| SQL Server   | Inspect partition-aware seeks, join predicates, partition access and actual plans |
| PostgreSQL   | Compare partition-wise join/aggregate settings and Append subtrees                |
| MySQL InnoDB | Inspect partition pruning, join order and individual access paths                 |

Native local partitioning should not be mistaken for distributed colocated execution. The latter involves data placement across independent nodes.

# **11. Local, global and aligned indexes**

Partitioning creates important choices around index organization.

## **11.1 Local index**

A local index covers records belonging to one physical partition.

```
January data  → January index
February data → February index
March data    → March index
```

Advantages include independent maintenance and natural compatibility with partition-level lifecycle operations.

## **11.2 Global index**

A global index conceptually spans records across multiple partitions.

```
Global payment_id index
    ├── January payment records
    ├── February payment records
    └── March payment records
```

**Local indexes**

January index

January rows

February index

February rows

March index

March rows

Independent index structures.

**Global index**

One index

Jan

Feb

Mar

Lookup structure spans the partitioned data.

## **11.3 SQL Server aligned versus nonaligned indexes**

An aligned index follows a compatible partition layout with its base table.

A nonaligned index uses a different partition layout or is not partitioned.

For example:

```
CREATE UNIQUE NONCLUSTERED INDEX UX_PaymentFact_GlobalID

ON dbo.PaymentFact(payment_id)

ON [PRIMARY];
```

This illustrates a nonpartitioned index capable of enforcing uniqueness across the table.

It also changes the table's partition-maintenance characteristics.

For the earlier aligned design, introducing this nonaligned index can prevent otherwise straightforward partition switching.

## **11.4 PostgreSQL and MySQL uniqueness constraints**

PostgreSQL's ordinary declarative partitioned-table indexes and MySQL InnoDB partitioned-table indexes are composed of local structures rather than native global B-trees.

Consequently, unique-key enforcement on partitioned tables has partition-key-related restrictions.

Consider:

```
PRIMARY KEY (payment_date, payment_id)
```

This enforces uniqueness of the combination.

It does not establish that the same `payment_id` cannot occur in two different months.

## **11.5 Global financial transaction identity**

For systems requiring a globally unique payment identifier, possible designs include:

| Strategy                                 | Trade-off                                               |
| ---------------------------------------- | ------------------------------------------------------- |
| SQL Server nonaligned unique index       | Strong uniqueness but partition-management restrictions |
| Separate unpartitioned identity registry | Additional lookup and transactional work                |
| Globally allocated identifiers           | Avoids collisions if allocation protocol is correct     |
| Tenant-scoped unique identity            | Simpler when business identity is tenant-specific       |
| Distributed identity directory           | Cross-node availability and consistency requirements    |

Example registry:

```
CREATE TABLE payment_identity_registry
(
    payment_id BIGINT PRIMARY KEY,

    tenant_id BIGINT NOT NULL,

    payment_date DATE NOT NULL
);
```

In a single transactional database, registering the identity and inserting the partitioned payment record can occur within one transaction.

In a sharded architecture, the registry itself may become a distributed coordination problem.

Never confuse statistically collision-resistant IDs with database-enforced uniqueness.

# **12. Partition switching and sliding-window retention**

One of the strongest reasons to introduce time-based partitioning is operational data lifecycle management.

## **12.1 The large-delete problem**

Suppose a financial institution must remove one expired month containing 100 million payment records.

Traditional deletion:

```
DELETE FROM payment_fact

WHERE payment_date >= '2019-01-01'

  AND payment_date < '2019-02-01';
```

Potential consequences:

```
100 million row modifications
Index maintenance
Transaction log / WAL / undo generation
Long rollback exposure
Lock contention
Version retention
Replication backlog
Post-delete cleanup
```

Partition-oriented removal can avoid much of the ordinary row-by-row deletion work.

## **12.2 Sliding-window architecture**

### **Monthly partition lifecycle**

Before monthly rollover

**Jan**Expired

**Feb**Retained

**Mar**Retained

**Apr**Future

After monthly rollover

**Feb**Retained

**Mar**Retained

**Apr**Retained

**May**Future

Retire the oldest eligible partition and provision the next partition before new data arrives.

## **12.3 SQL Server partition switching**

Using the aligned `dbo.PaymentFact` design from Section 6, create a compatible archive table:

```
CREATE TABLE dbo.PaymentFact_Archive_202601
(
    payment_date DATE NOT NULL,

    payment_id BIGINT NOT NULL,

    tenant_id BIGINT NOT NULL,

    account_id BIGINT NOT NULL,

    amount DECIMAL(19,4) NOT NULL,

    currency_code CHAR(3) NOT NULL,

    payment_status VARCHAR(20) NOT NULL,

    CONSTRAINT PK_PaymentFact_Archive_202601

        PRIMARY KEY CLUSTERED
        (
            payment_date,
            payment_id
        )
        ON [PRIMARY],

    CONSTRAINT CK_PaymentFact_Archive_202601

        CHECK
        (
            payment_date >= '20260101'

            AND payment_date < '20260201'
        )
)

ON [PRIMARY];
```

Create the matching nonclustered index:

```
CREATE INDEX IX_PaymentFact_Archive_TenantDate

ON dbo.PaymentFact_Archive_202601
(
    tenant_id,
    payment_date
)

INCLUDE
(
    amount,
    currency_code,
    payment_status
)

ON [PRIMARY];
```

Switch January, which is partition 2 in the original definition:

```
ALTER TABLE dbo.PaymentFact

SWITCH PARTITION 2

TO dbo.PaymentFact_Archive_202601;
```

Conceptually:

```
Before:
    PaymentFact partition 2 owns January storage.

After:
    Archive table owns January storage.
    PaymentFact partition 2 is empty.
```

When the tables satisfy switching requirements, the operation can avoid copying the underlying row population.

Requirements include compatible schemas and indexes, appropriate constraints and placement, and an empty target. Switching still requires applicable locks and can wait behind active transactions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



This example assumes that the nonaligned global unique index demonstrated in Section 11 has not been created.

## **12.4 SQL Server partition truncation**

If retention and legal requirements permit permanent removal rather than archiving:

```
TRUNCATE TABLE dbo.PaymentFact

WITH
(
    PARTITIONS (2)
);
```

This can remove an eligible partition without individually deleting each row, subject to table and index restrictions.

Unlike switching out, truncation does not retain the removed records in an archive table.

Never execute retention operations before checking the exact partition boundaries and legal retention requirements.

## **12.5 Add the next SQL Server boundary**

The existing partition function has an open-ended range beginning April 1.

Provision May 1:

```
ALTER PARTITION SCHEME ps_PaymentDate

NEXT USED [PRIMARY];
```

```
ALTER PARTITION FUNCTION pf_PaymentDate()

SPLIT RANGE ('20260501');
```

Perform this operation before the open-ended partition contains a large population that must be redistributed.

Splitting a populated partition can be expensive.

After January is switched out, and after confirming that the adjacent boundary partitions are empty as intended:

```
ALTER PARTITION FUNCTION pf_PaymentDate()

MERGE RANGE ('20260101');
```

This removes that boundary.

Partition numbers can change after merges and splits. Determine partition identity dynamically instead of permanently hardcoding partition numbers.

Also remember that modifying a partition function can affect every table or index sharing that function.

## **12.6 PostgreSQL detach and attach**

Detach January:

```
ALTER TABLE payment_fact

DETACH PARTITION payment_fact_2026_01;
```

The detached relation remains available as an ordinary standalone table.

Inspect:

```
SELECT COUNT(*)

FROM payment_fact_2026_01;
```

Provision April:

```
CREATE TABLE payment_fact_2026_04

PARTITION OF payment_fact

FOR VALUES FROM ('2026-04-01')

TO ('2026-05-01');
```

PostgreSQL also provides an applicable concurrent detach form:

```
ALTER TABLE payment_fact

DETACH PARTITION payment_fact_2026_02

CONCURRENTLY;
```

This has restrictions, including transaction-block limitations and applicable default-partition restrictions. It is not universally available for every partition configuration.

When attaching an existing table, appropriate validated constraints can reduce the validation work required to establish its partition bounds.

## **12.7 MySQL EXCHANGE PARTITION**

Create an unpartitioned compatible archive table:

```
CREATE TABLE payment_fact_archive_202601

LIKE payment_fact;
```

The copied definition includes partitioning, so remove it from the empty staging table:

```
ALTER TABLE payment_fact_archive_202601

REMOVE PARTITIONING;
```

Exchange:

```
ALTER TABLE payment_fact

EXCHANGE PARTITION p202601

WITH TABLE payment_fact_archive_202601

WITH VALIDATION;
```

Exchange is subject to compatible definitions and engine-specific restrictions. Validation can add work; do not disable it without establishing the necessary invariant independently.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **12.8 MySQL sliding-window maintenance**

Split the future partition:

```
ALTER TABLE payment_fact

REORGANIZE PARTITION p_future

INTO
(
    PARTITION p202604

        VALUES LESS THAN ('2026-05-01'),

    PARTITION p_future

        VALUES LESS THAN (MAXVALUE)
);
```

After the January data has been safely exchanged or is otherwise eligible for destruction:

```
ALTER TABLE payment_fact

DROP PARTITION p202601;
```

Dropping a populated partition destroys the records in that partition.

MySQL DDL also has implicit-commit implications. Do not assume a multi-step retention procedure behaves like an ordinary rollback-capable DML transaction.

## **12.9 Comparison matrix**

| Operation                      | SQL Server                  | PostgreSQL              | MySQL                    |
| ------------------------------ | --------------------------- | ----------------------- | ------------------------ |
| Create partition boundary      | SPLIT RANGE                 | CREATE/ATTACH PARTITION | ADD/REORGANIZE PARTITION |
| Remove boundary/partition      | MERGE RANGE                 | DETACH/DROP             | DROP/REORGANIZE          |
| Archive through reassignment   | SWITCH                      | DETACH                  | EXCHANGE PARTITION       |
| Selective partition truncation | Supported with restrictions | Truncate child table    | TRUNCATE PARTITION       |
| Retain extracted table         | Yes, through switch         | Yes, through detach     | Yes, through exchange    |

## **12.10 When not to partition**

Partitioning introduces extra metadata, planning, maintenance and access-path considerations.

It may be unsuitable when:

- The table is small.
- Queries rarely constrain the partition key.
- Global uniqueness and foreign keys are incompatible with the proposed implementation.
- The number of partitions becomes excessive.
- The operational team cannot maintain boundaries reliably.
- The real bottleneck is unrelated to table size or retention.

Partitioning is a physical design decision, not a universal query-optimization technique.

# **13. Sharding architecture**

Now we cross the single-instance boundary.

A shard owns a subset of the logical dataset. A distributed system must know how to locate that subset, coordinate operations and handle failures.

## **13.1 Shared-nothing architecture**

\#chatgpt-mermaid-\_r_ath\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ath\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ath\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ath\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ath\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ath\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ath\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ath\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ath\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ath\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ath\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ath\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ath\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ath\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ath\_ p{margin:0;}#chatgpt-mermaid-\_r_ath\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ath\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ath\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ath\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ath\_ .label text,#chatgpt-mermaid-\_r_ath\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ath\_ .node rect,#chatgpt-mermaid-\_r_ath\_ .node circle,#chatgpt-mermaid-\_r_ath\_ .node ellipse,#chatgpt-mermaid-\_r_ath\_ .node polygon,#chatgpt-mermaid-\_r_ath\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ath\_ .rough-node .label text,#chatgpt-mermaid-\_r_ath\_ .node .label text,#chatgpt-mermaid-\_r_ath\_ .image-shape .label,#chatgpt-mermaid-\_r_ath\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ath\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ath\_ .rough-node .label,#chatgpt-mermaid-\_r_ath\_ .node .label,#chatgpt-mermaid-\_r_ath\_ .image-shape .label,#chatgpt-mermaid-\_r_ath\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ath\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ath\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ath\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ath\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ath\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ath\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_ath\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_ath\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_ath\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_ath\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ath\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ath\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ath\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ath\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ath\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ath\_ .icon-shape,#chatgpt-mermaid-\_r_ath\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_ath\_ .icon-shape p,#chatgpt-mermaid-\_r_ath\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_ath\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ath\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_ath\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ath\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ath\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ath\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ath\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ath\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ath\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ath\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ath\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ath\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ath\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ath\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ath\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ath\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ath\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ath\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ath\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ath\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ath\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ath\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ath\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ath\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ath\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ath\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ath\_ .node rect,#chatgpt-mermaid-\_r_ath\_ .node circle,#chatgpt-mermaid-\_r_ath\_ .node ellipse,#chatgpt-mermaid-\_r_ath\_ .node polygon,#chatgpt-mermaid-\_r_ath\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ath\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ath\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ath\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ath\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ath\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment APIShard routerShard directoryShard 1Shard 2Shard 3Shard 1 storage and replicaShard 2 storage and replicaShard 3 storage and replica

Each shard can have its own:

```
CPU
Memory
Buffer cache
Transaction log
Storage
Transaction manager
Replication group
```

This can distribute write demand across nodes, provided the workload can be routed effectively.

## **13.2 Sharding implementation approaches**

| Approach                   | Description                                                              |
| -------------------------- | ------------------------------------------------------------------------ |
| Application-level sharding | Application selects a database connection from a routing key             |
| Middleware routing         | Proxy or service performs shard routing                                  |
| Database extension         | Extends a relational engine with distributed planning and execution      |
| Distributed SQL product    | Provides integrated distribution, replication and transaction mechanisms |

## **13.3 SQL Server, PostgreSQL and MySQL distribution options**

| Platform   | Examples of approaches                                                                                   |
| ---------- | -------------------------------------------------------------------------------------------------------- |
| SQL Server | Application-managed shards, Azure SQL database sharding patterns, linked-server access where appropriate |
| PostgreSQL | Application-managed shards, postgres_fdw, distributed extensions such as Citus                           |
| MySQL      | Application-managed shards, middleware such as Vitess, or distinct distributed products                  |

These are not interchangeable feature sets.

For example, PostgreSQL `postgres_fdw` can push eligible work to foreign PostgreSQL servers, but it is not by itself a complete transparent sharding, rebalance and distributed-transaction system.

Similarly, MySQL InnoDB partitioning, MySQL Group Replication and MySQL NDB Cluster solve different problems.

## **13.4 Shard directory**

A simple directory:

```
CREATE TABLE tenant_shard_directory
(
    tenant_id BIGINT PRIMARY KEY,

    shard_id INT NOT NULL,

    routing_epoch BIGINT NOT NULL,

    migration_state VARCHAR(30) NOT NULL
);
```

Example:

| Tenant | Shard    | Routing epoch |
| ------ | -------- | ------------- |
| 1001   | shard_01 | 17            |
| 1002   | shard_02 | 11            |
| 1003   | shard_01 | 21            |
| 1004   | shard_03 | 5             |

The routing epoch becomes important during resharding and cutover.

It can help prevent an application using stale routing information from continuing to write to an old owner.

## **13.5 Simple application routing**

Conceptual Python:

```
def get_payment(tenant_id, payment_id):    placement = shard_directory.lookup(tenant_id)    engine = connection_pools[placement.shard_id]    with engine.connect() as connection:        return connection.execute(            text("""                SELECT                    payment_id,                    amount,                    payment_status                FROM payments                WHERE tenant_id = :tenant_id                  AND payment_id = :payment_id            """),            {                "tenant_id": tenant_id,                "payment_id": payment_id            }        ).fetchone()
```

This illustrates the routing principle.

Production implementations also need:

```
Routing-cache invalidation
Authorization
Failure handling
Connection lifecycle
Epoch/fencing validation
Retry and idempotency policy
Observability
```

A client-supplied tenant ID must never be accepted as sufficient authorization to access a shard.

# **14. Shard-key engineering**

The shard key is one of the most consequential decisions in a distributed database design.

## **14.1 What makes a good shard key?**

| Property                  | Desired behavior                               |
| ------------------------- | ---------------------------------------------- |
| High cardinality          | Many possible placement keys                   |
| Balanced distribution     | Avoid concentrating most records on one shard  |
| Balanced access frequency | Avoid concentrating most requests on one shard |
| Stable identity           | Minimize movement caused by key changes        |
| Query locality            | Common queries can be routed to one shard      |
| Transaction locality      | Common atomic operations remain local          |
| Operational flexibility   | Support tenant movement and rebalancing        |
| Security/compliance       | Respect data placement requirements            |

High cardinality alone does not guarantee a balanced workload.

## **14.2 Banking shard-key candidates**

| Candidate       | Strength                              | Risk                                              |
| --------------- | ------------------------------------- | ------------------------------------------------- |
| account_id      | Local account operations              | Transfers between accounts may become distributed |
| customer_id     | Customer relationships can colocate   | Very large customers create hotspots              |
| tenant_id       | Tenant-level isolation and locality   | Large institutional tenants may exceed one shard  |
| merchant_id     | Merchant payment operations local     | Highly active merchants become hot                |
| payment_id      | Often distributes independent records | Account-level joins and lookups scatter           |
| payment_date    | Easy time-based placement             | New writes concentrate in current range           |
| region + tenant | Supports geographic placement         | Region and tenant imbalance                       |

## **14.3 Transaction locality**

Suppose 95% of bank transactions access only accounts belonging to the same customer.

Sharding by customer may preserve most transaction locality.

Suppose instead that 80% of transfers are intercustomer.

The same shard key may generate substantial cross-shard coordination.

The correct decision depends on the actual relationship graph of the workload.

## **14.4 Probability of a same-shard transfer**

Assume source and destination accounts are independently and uniformly assigned across N shards.

\\[ P(\text{same shard})=\frac{1}{N} \\]

\\[ P(\text{cross shard})=1-\frac{1}{N} \\]

For 16 shards:

\\[ P(\text{cross shard})=93.75\\% \\]

This demonstrates why random account-level placement can be expensive for transfer-heavy workloads.

The uniform independent assumption is not appropriate when accounts belong to strongly correlated business groups.

## **14.5 Interactive transaction-locality model**

### **Shard-key locality and coordination demand**

Physical shards

**16**

Transactions guaranteed colocated by business design

**80%**

Total transaction rate

**10,000 TPS**

Cross-shard transactions

# **18.75%**

Coordination demand

# **1,875**

Transactions/sec

Assumes the remaining transactions involve two independently and uniformly placed records.

## **14.6 Compound routing keys**

A design might combine:

```
Region
    → Tenant
        → Account bucket
```

This supports multiple architectural objectives:

- Region-based placement.
- Tenant-level isolation.
- Subdivision of unusually large tenants.

However, subdividing one tenant can reintroduce cross-shard joins and transactions within that tenant.

Large-tenant splitting must be designed around actual business access patterns.

# **15. Consistent hashing and virtual nodes**

## **15.1 Ordinary modulo routing**

A simple shard assignment:

\\[ shard=H(key)\bmod N \\]

When the number of shards changes, many keys can change destination.

Example with an identity hash:

| Key | Modulo 4 | Modulo 5 |
| --- | -------- | -------- |
| 10  | 2        | 0        |
| 11  | 3        | 1        |
| 12  | 0        | 2        |
| 13  | 1        | 3        |
| 14  | 2        | 4        |
| 15  | 3        | 0        |

Changing the modulus can require significant data movement.

Under a uniform hash distribution, when increasing from N to N+1 using ordinary modulo routing, the expected fraction of keys that change numbered destinations is approximately:

\\[ \frac{N}{N+1} \\]

From four to five shards:

\\[ 4/5=80\\% \\]

## **15.2 Consistent hashing**

Consistent hashing maps both data keys and node positions into a shared circular hash space.

A key is assigned to its next eligible node clockwise.

Adding a node changes ownership primarily for the interval assigned to the new node.

Under ideal uniform distribution, adding one equal-capacity node to N nodes moves approximately:

\\[ \frac{1}{N+1} \\]

of the data.

For four to five nodes, approximately 20%.

## **15.3 Virtual nodes**

One physical node with one ring position can receive an unusually large interval.

Virtual nodes assign multiple token positions to each physical node.

```
Physical shard A
    A1, A2, A3, A4, ...

Physical shard B
    B1, B2, B3, B4, ...
```

Advantages:

```
More placement granularity
Improved statistical balance
Incremental ownership movement
Weighted capacity allocation
```

Costs:

```
Larger routing metadata
More complex migration management
More fragmented ownership
Potential operational overhead
```

## **15.4 Interactive consistent-hashing visualization**

### **Consistent hashing and virtual nodes**

Add physical shard E

Use multiple virtual nodes

Shard A

**29 keys**

Shard B

**30 keys**

Shard C

**31 keys**

Shard D

**30 keys**

Keys that changed owner when adding E

# **0 / 120 (0.0%)**

Deterministic teaching model. Token placement is illustrative, not an implementation of a production hashing algorithm.

## **15.5 Directory-based buckets versus hash rings**

Many relational sharding systems prefer fixed logical buckets.

For example:

\\[ bucket=H(tenant\\\_id)\bmod1024 \\]

A directory then maps the 1,024 logical buckets to physical shards.

```
Bucket 0–127    → Shard A
Bucket 128–255  → Shard B
...
```

Adding a shard changes selected bucket mappings rather than changing the underlying hash modulus.

This provides explicit control over which data moves and can simplify planned migrations.

# **16. Data skew and hot shards**

Even if data is evenly distributed, workload demand may not be.

## **16.1 Data skew versus workload skew**

| Skew type      | Example                                             |
| -------------- | --------------------------------------------------- |
| Data-size skew | One shard stores 40% of records                     |
| Request skew   | One merchant generates 60% of transactions          |
| Compute skew   | Certain queries require much more CPU               |
| Join-key skew  | One popular product dominates distributed join rows |
| Temporal skew  | Newest partition receives nearly all writes         |

These require different corrective strategies.

## **16.2 Worked hot-shard calculation**

Suppose eight shards each sustain 5,000 TPS.

Total theoretical uniform capacity:

\\[ 8\times5000=40000\ TPS \\]

But the hottest shard receives 40% of all requests.

Its capacity limits overall throughput:

\\[ TPS\_{\max}\le\frac{5000}{0.4}=12500 \\]

Only 31.25% of the aggregate nominal capacity is usable under this simplified workload distribution.

## **16.3 Interactive skew simulator**

### **Hot-shard throughput model**

Number of shards

**8**

Capacity per shard

**5,000 TPS**

Traffic share targeting hottest shard

**40.0%**

Shard 1

5,000

Shard 2

1,071

Shard 3

1,071

Shard 4

1,071

Shard 5

1,071

Shard 6

1,071

Shard 7

1,071

Shard 8

1,071

Nominal aggregate capacity

# **40,000 TPS**

Skew-limited capacity

# **12,500 TPS**

Assumes the remaining traffic is evenly distributed and every shard has the same capacity.

## **16.4 Hot-shard solutions**

| Cause                       | Candidate correction                                            |
| --------------------------- | --------------------------------------------------------------- |
| One very large tenant       | Isolate tenant on dedicated infrastructure                      |
| One tenant exceeds a server | Subshard using meaningful business boundaries                   |
| One hot account             | Reduce critical-section duration or redesign valid coordination |
| Time-based write hotspot    | Combine temporal lifecycle with another distribution dimension  |
| Read-only reference hotspot | Cache or replicate reference data                               |
| Distributed join skew       | Heavy-hitter handling or carefully designed key salting         |

Hashing the account ID cannot distribute concurrent modifications to the same account across independent owners without introducing a new consistency problem.

Data placement must respect authoritative ownership.

# **17. Distributed query execution**

A distributed query usually contains two levels of execution planning.

1. The distributed planner decides where work occurs.
2. Each worker's local SQL optimizer decides how to execute its assigned fragment.

## **17.1 Coordinator and worker architecture**

\#chatgpt-mermaid-\_r_b0l\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b0l\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b0l\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b0l\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b0l\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b0l\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b0l\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b0l\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b0l\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b0l\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b0l\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b0l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b0l\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b0l\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b0l\_ p{margin:0;}#chatgpt-mermaid-\_r_b0l\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b0l\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b0l\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b0l\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b0l\_ .label text,#chatgpt-mermaid-\_r_b0l\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b0l\_ .node rect,#chatgpt-mermaid-\_r_b0l\_ .node circle,#chatgpt-mermaid-\_r_b0l\_ .node ellipse,#chatgpt-mermaid-\_r_b0l\_ .node polygon,#chatgpt-mermaid-\_r_b0l\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b0l\_ .rough-node .label text,#chatgpt-mermaid-\_r_b0l\_ .node .label text,#chatgpt-mermaid-\_r_b0l\_ .image-shape .label,#chatgpt-mermaid-\_r_b0l\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b0l\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b0l\_ .rough-node .label,#chatgpt-mermaid-\_r_b0l\_ .node .label,#chatgpt-mermaid-\_r_b0l\_ .image-shape .label,#chatgpt-mermaid-\_r_b0l\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b0l\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b0l\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b0l\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b0l\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b0l\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b0l\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_b0l\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_b0l\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_b0l\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_b0l\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b0l\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b0l\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b0l\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b0l\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b0l\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b0l\_ .icon-shape,#chatgpt-mermaid-\_r_b0l\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_b0l\_ .icon-shape p,#chatgpt-mermaid-\_r_b0l\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_b0l\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b0l\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_b0l\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b0l\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b0l\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b0l\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b0l\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b0l\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b0l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b0l\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b0l\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b0l\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b0l\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b0l\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b0l\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b0l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b0l\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b0l\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b0l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b0l\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b0l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b0l\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b0l\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b0l\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b0l\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b0l\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b0l\_ .node rect,#chatgpt-mermaid-\_r_b0l\_ .node circle,#chatgpt-mermaid-\_r_b0l\_ .node ellipse,#chatgpt-mermaid-\_r_b0l\_ .node polygon,#chatgpt-mermaid-\_r_b0l\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b0l\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b0l\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b0l\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b0l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b0l\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Client SQLDistributed coordinatorShard discovery anddistributed planWorker 1 local planWorker 2 local planWorker 3 local planNetwork exchangeMerge or final aggregationReturn result

Each local fragment may use the operators we studied earlier:

```
Index Seek
Index Scan
Nested Loop
Hash Join
Merge Join
Sort
Aggregate
Window Function
```

Distributed execution adds operations such as:

```
Remote scan
Gather
Broadcast exchange
Repartition exchange
Remote subplan
Distributed sort
Final merge
```

Operator names differ by distributed engine.

## **17.2 Distributed query cost**

A simplified model:

\\[ T\_{\text{query}} \approx T\_{\text{routing}} + \max_i(T\_{\text{worker},i}) + T\_{\text{exchange}} + T\_{\text{final}} \\]

This assumes that the worker stage executes concurrently and that the represented phases are sufficiently distinct.

Actual pipelines can overlap local processing and network transfer.

The critical path, rather than the sum of every node's elapsed time, determines client-visible latency.

## **17.3 Native cross-server query examples**

### **SQL Server linked-server example**

Assume an authorized linked server named `Shard02` already exists.

```
SELECT *

FROM OPENQUERY
(
    Shard02,

    'SELECT tenant_id, SUM(amount) AS total
     FROM Banking.dbo.Payments
     WHERE tenant_id = 1001
     GROUP BY tenant_id'
);
```

This explicitly sends the inner query for remote execution.

Inspect remote access and row movement in the actual plan.

Linked servers are not automatically a balanced shared-nothing query-processing architecture.

### **PostgreSQL foreign data wrapper**

```
CREATE EXTENSION IF NOT EXISTS postgres_fdw;
```

```
CREATE SERVER shard02

FOREIGN DATA WRAPPER postgres_fdw

OPTIONS
(
    host 'shard02.internal',

    port '5432',

    dbname 'banking'
);
```

Configure an authorized user mapping using the environment's approved authentication mechanism.

```
CREATE FOREIGN TABLE remote_payments
(
    tenant_id BIGINT,

    payment_id BIGINT,

    amount NUMERIC(19,4)
)

SERVER shard02

OPTIONS
(
    schema_name 'public',

    table_name 'payments'
);
```

Inspect:

```
EXPLAIN
(
    VERBOSE,
    COSTS
)

SELECT
    tenant_id,

    SUM(amount)

FROM remote_payments

WHERE tenant_id = 1001

GROUP BY tenant_id;
```

An eligible plan can include a `Foreign Scan` representing remote aggregation and filtered retrieval.

PostgreSQL FDW supports applicable remote join and aggregate pushdown, but `postgres_fdw` does not automatically prepare remote transactions for two-phase commit.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



### **MySQL**

For ordinary independent InnoDB shards, the application or routing middleware commonly executes local SQL against each selected shard.

MySQL's native table partitioning does not transparently dispatch one InnoDB table query to independently operated MySQL servers.

# **18. Scatter-gather execution**

Scatter-gather sends one logical request to multiple shards and combines their results.

## **18.1 Routed query versus scatter-gather**

```
SELECT *
FROM payments
WHERE tenant_id = 1001
  AND payment_id = 90001;
```

If `tenant_id` is the shard key, this may require one node.

But:

```
SELECT *
FROM payments
WHERE payment_id = 90001;
```

Without a routing directory or encoded placement information, it may require searching every shard.

**Targeted routing**

Coordinator

One relevant shard.

**Scatter-gather**

Coordinator

Every relevant shard participates.

## **18.2 Fan-out amplification**

Suppose:

```
Incoming logical requests: 5,000/sec
Shard count: 32
Fraction requiring scatter-gather: 20%
```

Local fragment demand:

\\[ 5000(0.8)+5000(0.2)(32) \\]

\\[ =4000+32000=36000 \\]

The database cluster executes 36,000 shard fragments per second for 5,000 logical requests.

Fan-out amplification:

\\[ 36000/5000=7.2 \\]

## **18.3 Tail-latency amplification**

Suppose each shard independently has a 99% probability of completing within 100 ms.

For a query requiring all 32 shards:

\\[ P(\text{all complete within 100 ms})=0.99^{32} \\]

Approximately 72.5%.

Consequently, approximately 27.5% of such distributed queries encounter at least one shard exceeding 100 ms, under the independence assumption.

### **Scatter-gather tail-latency model**

Participating shards

**32**

Probability that each shard meets its deadline

**99.0%**

All shards meet deadline

# **72.50%**

At least one late shard

# **27.50%**

Assumes independent shard delays and completion requiring every participating shard. Shared infrastructure failures can produce correlated behavior.

This is why distributed query fan-out directly affects SLO engineering.

## **18.4 Partial result policy**

If one shard times out, the coordinator must decide whether to:

| Policy                                | Appropriate scenario            |
| ------------------------------------- | ------------------------------- |
| Fail entire query                     | Authoritative financial totals  |
| Retry failed fragment                 | Recoverable transient failure   |
| Return explicitly incomplete result   | Suitable exploratory dashboards |
| Use a bounded-staleness cached result | Workloads that permit it        |

An authoritative balance or settlement report must not silently omit an unavailable shard.

# **19. Broadcast, repartition and colocated joins**

Distributed joins are among the most expensive operations in shared-nothing database systems.

The central problem is that matching records must meet at the same execution location.

## **19.1 Colocated join**

Both relations are distributed using compatible placement on the join key.

```
Payments shard A ↔ Accounts shard A
Payments shard B ↔ Accounts shard B
Payments shard C ↔ Accounts shard C
```

If the join predicates and placement guarantees are compatible, each worker can execute its local join independently.

## **19.2 Broadcast join**

A small relation is copied to all workers containing the larger relation.

Example:

```
Large table: Payments
Small table: Currency reference
```

Every worker receives the currency reference data and joins locally.

## **19.3 Repartition join**

When matching rows reside on different nodes, both inputs can be redistributed according to a common hash of the join key.

### **Distributed join strategies**

Colocation avoids join-key redistribution; broadcast replicates a small input; repartition moves records to common join-key destinations.

## **19.4 Comparison matrix**

| Strategy         | Network movement                            | Best use                                         |
| ---------------- | ------------------------------------------- | ------------------------------------------------ |
| Colocated        | Minimal join-input exchange                 | Repeated joins on distribution key               |
| Broadcast        | Small relation replicated across workers    | Large-to-small joins                             |
| Repartition      | Potentially both large inputs redistributed | Large noncolocated equijoins                     |
| Coordinator join | Input moved to one node                     | Small final datasets                             |
| Remote lookup    | Many targeted remote operations             | Very selective relationships, preferably batched |

A distributed Nested Loop that performs one network request per outer row can be particularly expensive.

For 150,000 outer records and a modeled 2 ms sequential remote round trip:

\\[ 150000\times0.002=300\text{ seconds} \\]

Batching, colocating records or switching to a set-oriented distributed join can eliminate much of that round-trip amplification.

# **20. Network shuffle and distributed cost calculations**

Network cost becomes a first-class optimizer consideration in distributed systems.

## **20.1 Data-movement cost**

For a relation containing N records of width W:

\\[ B=N\times W \\]

Suppose:

```
Payments: 100 million records
Projected record width: 100 bytes
```

Payload:

\\[ 100M\times100=10\text{ GB} \\]

This excludes network protocol overhead, serialization metadata and compression.

## **20.2 Broadcast cost**

Assume one small relation initially exists on one node and must be copied to the other N−1 nodes.

\\[ B\_{\text{broadcast}}=(N-1)B\_{\text{small}} \\]

For eight nodes and a 20 MB relation:

\\[ 7\times20=140\text{ MB} \\]

Each receiving worker also needs memory for its copy and any applicable hash structure.

## **20.3 Repartition cost**

Under a uniform redistribution model, approximately \\(1/N\\) of records already reside on their destination node.

For two inputs:

\\[ B\_{\text{shuffle}} \approx (B_L+B_R)\left(1-\frac1N\right) \\]

Suppose:

```
Left relation: 10 GB
Right relation: 4 GB
Nodes: 8
```

\\[ (10+4)(1-1/8)=12.25\text{ GB} \\]

If total effective exchange bandwidth is modeled as 1 GB/sec, the data-transfer component alone has an idealized lower bound of approximately 12.25 seconds.

Actual runtime includes worker processing, skew, serialization, buffering, congestion and pipeline behavior.

## **20.4 Broadcast versus repartition crossover**

Under these simplified assumptions, if the right relation is the broadcast input:

\\[ (N-1)B_R < \left(1-\frac1N\right)(B_L+B_R) \\]

Simplifying for N greater than one:

\\[ B_R<\frac{B_L}{N-1} \\]

For eight nodes and a 10 GB left input:

\\[ B_R<10/7\approx1.43\text{ GB} \\]

This compares network-byte demand only.

Broadcast can still be inappropriate if the small relation does not fit comfortably in each worker's memory or if distributing it creates a network hotspot.

## **20.5 Interactive distributed join-cost calculator**

### **Distributed network exchange cost**

Participating workers

**8**

Left input size

**10.0 GB**

Right input size

**0.2 GB**

Aggregate effective transfer bandwidth

**1.0 GB/s**

Broadcast smaller input

**1.40 GB**

Modeled transfer component: 1.40 seconds

Repartition both inputs

**8.92 GB**

Modeled transfer component: 8.92 secondsNetwork-only comparison assuming uniform repartitioning and a single original broadcast copy. Excludes result gathering and other execution costs.

## **20.6 Projection and predicate pushdown**

Suppose 100 million records each contain 512 bytes.

Original input movement:

\\[ 100M\times512=51.2\text{ GB} \\]

If filtering reduces the population to 10 million records and projection reduces row width to 64 bytes:

\\[ 10M\times64=640\text{ MB} \\]

Reduction:

\\[ 51.2/0.64=80 \\]

An 80-fold reduction in modeled network payload.

This is why the relational transformations from Lesson 15 become even more valuable in distributed systems.

# **21. Distributed aggregation**

Aggregation can often be performed in stages to avoid transferring every detailed record.

## **21.1 Partial and final aggregation**

Query:

```
SELECT
    tenant_id,
    SUM(amount) AS total_amount

FROM payments

GROUP BY tenant_id;
```

Instead of sending all payments to the coordinator:

\#chatgpt-mermaid-\_r_b41\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b41\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b41\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b41\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b41\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b41\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b41\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b41\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b41\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b41\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b41\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b41\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b41\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b41\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b41\_ p{margin:0;}#chatgpt-mermaid-\_r_b41\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b41\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b41\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b41\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b41\_ .label text,#chatgpt-mermaid-\_r_b41\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b41\_ .node rect,#chatgpt-mermaid-\_r_b41\_ .node circle,#chatgpt-mermaid-\_r_b41\_ .node ellipse,#chatgpt-mermaid-\_r_b41\_ .node polygon,#chatgpt-mermaid-\_r_b41\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b41\_ .rough-node .label text,#chatgpt-mermaid-\_r_b41\_ .node .label text,#chatgpt-mermaid-\_r_b41\_ .image-shape .label,#chatgpt-mermaid-\_r_b41\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b41\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b41\_ .rough-node .label,#chatgpt-mermaid-\_r_b41\_ .node .label,#chatgpt-mermaid-\_r_b41\_ .image-shape .label,#chatgpt-mermaid-\_r_b41\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b41\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b41\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b41\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b41\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b41\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b41\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_b41\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_b41\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_b41\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_b41\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b41\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b41\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b41\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b41\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b41\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b41\_ .icon-shape,#chatgpt-mermaid-\_r_b41\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_b41\_ .icon-shape p,#chatgpt-mermaid-\_r_b41\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_b41\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b41\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_b41\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b41\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b41\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b41\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b41\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b41\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b41\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b41\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b41\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b41\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b41\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b41\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b41\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b41\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b41\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b41\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b41\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b41\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b41\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b41\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b41\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b41\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b41\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b41\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b41\_ .node rect,#chatgpt-mermaid-\_r_b41\_ .node circle,#chatgpt-mermaid-\_r_b41\_ .node ellipse,#chatgpt-mermaid-\_r_b41\_ .node polygon,#chatgpt-mermaid-\_r_b41\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b41\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b41\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b41\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b41\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b41\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Shard 1 paymentsPartial aggregateShard 2 paymentsPartial aggregateShard 3 paymentsPartial aggregateExchange compact groupstatesFinal SUM by tenant

The coordinator receives grouped states rather than detail records.

## **21.2 Aggregate decomposition**

| Aggregate      | Partial state                                          | Final operation                           |
| -------------- | ------------------------------------------------------ | ----------------------------------------- |
| SUM            | Local sum                                              | SUM of sums                               |
| COUNT          | Local count                                            | SUM of counts                             |
| MIN            | Local minimum                                          | MIN of minima                             |
| MAX            | Local maximum                                          | MAX of maxima                             |
| AVG            | Local sum and non-NULL count                           | Total sum / total count                   |
| Variance       | Appropriate mergeable statistical state                | Merge states                              |
| COUNT DISTINCT | Sets, repartitioned distinct keys or suitable sketches | Global deduplication or approximate merge |
| Median         | Requires richer state or exact distributed selection   | Not generally median of medians           |

## **21.3 Why AVG of averages is incorrect**

Suppose:

| Shard | Payment count | Total amount | Average |
| ----- | ------------- | ------------ | ------- |
| A     | 100           | 10,000       | 100     |
| B     | 900           | 18,000       | 20      |

Incorrect average:

\\[ (100+20)/2=60 \\]

Correct global average:

\\[ (10000+18000)/(100+900)=28 \\]

Always retain the sum and non-NULL count needed to reconstruct SQL AVG semantics.

## **21.4 Network reduction calculation**

Suppose:

```
Workers: 16
Total detailed records: 160 million
Detail row width: 80 bytes
Groups per worker: 10,000
Partial aggregate state: 48 bytes
```

Without pushdown:

\\[ 160M\times80=12.8\text{ GB} \\]

With partial aggregation:

\\[ 16\times10000\times48=7.68\text{ MB} \\]

Modeled payload reduction:

\\[ 12800/7.68\approx1666.7 \\]

### **Detailed rows versus partial aggregate states**

Raw movement

# **12.8 GB**

Partial states

# **7.68 MB**

The lower bar is enlarged slightly for visibility. The modeled data-transfer reduction is approximately 1,667×.

## **21.5 Global COUNT DISTINCT challenge**

Suppose:

```
Shard A distinct customers: 100
Shard B distinct customers: 100
Overlap: 80 customers
```

The global distinct count is:

\\[ 100+100-80=120 \\]

Not 200.

Exact distributed distinct counting may require:

```
Transferring distinct keys
Repartitioning by distinct identity
Global deduplication
```

An approximate sketch can reduce communication, but approximate results are not automatically suitable for regulated financial reporting.

## **21.6 Financial aggregation correctness**

Never aggregate monetary values from different currencies without an explicit conversion policy.

```
SELECT
    currency_code,

    SUM(amount)

FROM payments

GROUP BY currency_code;
```

For distributed execution, preserve currency in both the local grouping and final grouping.

Also establish a consistent reporting cutoff or snapshot mechanism. Correct arithmetic applied to incompatible shard snapshots can still produce an incorrect global financial report.

# **22. Distributed top-N and pagination**

## **22.1 Distributed top-N**

Suppose a query requests the 100 largest individual payments across 32 shards.

Each shard can produce its local top 100 using the same deterministic ordering.

The coordinator then merges those candidates and returns the global top 100.

SQL Server local fragment:

```
SELECT TOP (100)

    tenant_id,
    payment_id,
    amount

FROM dbo.Payments

ORDER BY
    amount DESC,
    tenant_id,
    payment_id;
```

PostgreSQL and MySQL:

```
SELECT
    tenant_id,
    payment_id,
    amount

FROM payments

ORDER BY
    amount DESC,
    tenant_id,
    payment_id

LIMIT 100;
```

Assume the ordering uniquely identifies each candidate and all shards provide the required consistent dataset.

## **22.2 Communication reduction**

Without local top-N, suppose 100 million records must be transferred.

With 32 local top-100 queries:

\\[ 32\times100=3200 \\]

Only 3,200 candidate records need to reach the coordinator.

## **22.3 Why the local top-N strategy works**

If a record is not in its own shard's top 100, at least 100 records on that shard rank ahead of it.

Therefore, it cannot appear in the global top 100 under the same total ordering.

This reasoning does not apply unchanged to ranking groups whose totals must first be combined across shards.

## **22.4 Grouped top-N counterexample**

Suppose you want the top merchant by total revenue.

| Merchant | Shard A | Shard B | Global total |
| -------- | ------- | ------- | ------------ |
| A        | 100     | 0       | 100          |
| B        | 0       | 100     | 100          |
| C        | 90      | 90      | 180          |

If each shard returns only its locally highest-revenue merchant, merchant C disappears.

But merchant C is the global winner.

For distributed grouped top-N:

```
Local partial aggregation
    ↓
Global combination by group
    ↓
Global ranking
```

Local candidate pruning requires a proof or a suitable distributed top-k algorithm.

## **22.5 Distributed pagination**

Deep offset pagination can amplify network work.

For:

```
OFFSET 100000
LIMIT 50
Shards: 16
```

A naive implementation may retrieve up to:

\\[ 16\times100050=1,600,800 \\]

candidate records.

Use deterministic keyset pagination where appropriate.

```
WHERE created_at < :last_created_at

   OR
   (
       created_at = :last_created_at

       AND payment_id < :last_payment_id
   )

ORDER BY
    created_at DESC,
    payment_id DESC
```

If payment IDs are not globally unique, include an additional unique tie-breaker such as tenant ID or another globally identifying field.

Distributed pagination also needs a defined consistency policy when records are inserted, removed or moved between pages.

# **23. Replication and read scaling**

Sharding distributes different data subsets. Replication maintains copies of those subsets.

## **23.1 Primary-replica architecture**

## **23.2 Synchronous versus asynchronous replication**

| Mode            | Commit behavior                                                   | Trade-off                                                                |
| --------------- | ----------------------------------------------------------------- | ------------------------------------------------------------------------ |
| Asynchronous    | Primary can acknowledge without waiting for remote acknowledgment | Lower commit dependency, possible replication lag and failover data loss |
| Synchronous     | Commit waits for configured remote acknowledgment                 | Stronger durability behavior, additional latency and failure dependency  |
| Semisynchronous | Waits for an applicable receipt/logging acknowledgment            | Intermediate trade-off; application visibility can still lag             |

A synchronous durable acknowledgment does not universally imply that every replica has already applied the change and can return it through a read.

## **23.3 SQL Server Always On availability groups**

Availability groups can provide:

```
Availability replicas
Synchronous or asynchronous commit modes
Readable secondary replicas
Applicable read-only routing
Failover capabilities
```

Configured read-intent connections can be routed to readable secondary replicas.

However, the secondary's redo progress determines whether a recently committed change has become visible there.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



Monitor:

```
SELECT
    database_id,

    is_local,

    synchronization_state_desc,

    log_send_queue_size,

    log_send_rate,

    redo_queue_size,

    redo_rate,

    last_hardened_lsn,

    last_redone_lsn

FROM sys.dm_hadr_database_replica_states;
```

Queue sizes and rates help distinguish network/log-send backlog from redo/apply backlog.

## **23.4 PostgreSQL replication**

PostgreSQL supports physical streaming replication and logical replication with different purposes and behavior.

On a primary:

```
SELECT
    application_name,

    state,

    sync_state,

    sent_lsn,

    write_lsn,

    flush_lsn,

    replay_lsn,

    write_lag,

    flush_lag,

    replay_lag

FROM pg_stat_replication;
```

On a physical standby:

```
SELECT
    pg_last_wal_receive_lsn(),

    pg_last_wal_replay_lsn(),

    pg_last_xact_replay_timestamp();
```

The time since the most recently replayed transaction is not necessarily actual replication delay during an idle workload.

Inspect WAL positions and active workload together.

PostgreSQL provides configurable replication acknowledgment behavior; `remote_apply` can be useful where the configured synchronous standby must apply changes before the primary reports completion.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **23.5 MySQL replication**

MySQL supports ordinary asynchronous replication, semisynchronous replication and Group Replication.

Semisynchronous replication acknowledges applicable receipt and logging at a replica, not necessarily immediate execution and visibility of the transaction.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



Inspect:

```
SHOW REPLICA STATUS;
```

Also:

```
SELECT *

FROM performance_schema
    .replication_connection_status;
```

```
SELECT *

FROM performance_schema
    .replication_applier_status_by_worker;
```

Group Replication provides additional transaction-ordering and configurable consistency mechanisms.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **23.6 Replica backlog calculation**

Suppose:

```
Primary generates replication data: 100 MB/sec
Replica applies equivalent data: 80 MB/sec
```

Backlog growth:

\\[ 100-80=20\text{ MB/sec} \\]

After ten minutes:

\\[ 20\times600=12000\text{ MB} \\]

The backlog grows by approximately 12 GB.

If generation later falls to 40 MB/sec while apply capacity remains 80 MB/sec:

\\[ 12000/(80-40)=300\text{ seconds} \\]

Approximately five minutes to clear the modeled backlog.

## **23.7 Read scaling policy**

| Operation                            | Suitable routing candidate                                |
| ------------------------------------ | --------------------------------------------------------- |
| Newly submitted payment confirmation | Primary or verified sufficiently current replica          |
| Available balance validation         | Authoritative transaction owner                           |
| Historical account statement         | Replica if required freshness is satisfied                |
| Exploratory analytics                | Replica or analytical platform                            |
| Regulatory reconciliation            | Controlled consistent cutoff across relevant data sources |

Replication policy should be determined by the business operation, not by whether its SQL statement starts with `SELECT`.

# **24. Distributed consistency models**

Consistency describes which values clients can observe across operations and replicas.

## **24.1 Linearizability**

A linearizable operation appears to take effect at one point between its invocation and response, respecting real-time ordering of nonoverlapping operations.

Example:

```
Client A writes balance = 800.
Write returns successfully.

Client B subsequently reads balance.
```

A linearizable read must reflect that completed write or a later valid write.

## **24.2 Linearizability versus serializability**

| Guarantee              | Focus                                                       |
| ---------------------- | ----------------------------------------------------------- |
| Linearizability        | Real-time behavior of operations                            |
| Serializability        | Equivalence of committed transactions to a serial execution |
| Strict serializability | Serializability plus applicable real-time ordering          |

A distributed database may expose different guarantees for individual key operations, reads and multi-record transactions.

## **24.3 Causal consistency**

Causally related operations must be observed in the appropriate dependency order.

Example:

```
Create payment
    ↓
Publish payment-completed notification
```

An observer should not see the causally dependent completion notification without the relevant preceding state when the system promises that causal relationship.

Independent operations need not share one global total order under causal consistency.

## **24.4 Eventual consistency**

If updates stop and applicable delivery and recovery conditions are satisfied, replicas eventually converge.

This does not inherently provide a fixed maximum staleness bound.

## **24.5 Read-your-writes consistency**

A client that writes a payment should be able to observe that payment through its subsequent reads when the service promises read-your-writes behavior.

A common failure:

Possible corrections:

```
Route subsequent reads to primary.
Wait for a replica to reach a required replication position.
Carry a session consistency token.
Use an engine-specific stronger read guarantee.
```

## **24.6 Quorum consistency model**

For a simplified replicated register:

```
N = total replicas
W = replicas required for write acknowledgment
R = replicas consulted for read
```

An overlap condition is:

\\[ R+W>N \\]

For N=3, R=2 and W=2:

\\[ 2+2>3 \\]

Read and write quorums must overlap.

However, overlap alone does not guarantee linearizability. Correct version ordering, conflict resolution, failure handling and protocol design are also necessary.

Do not treat a quorum formula as a complete distributed consistency implementation.

# **25. CAP theorem and PACELC**

## **25.1 CAP theorem**

CAP examines three properties:

| Property            | Meaning in the theorem                                               |
| ------------------- | -------------------------------------------------------------------- |
| Consistency         | A strong single-copy/linearizable consistency model                  |
| Availability        | Requests to nonfailed nodes receive responses according to the model |
| Partition tolerance | The system continues operating despite communication partitions      |

A distributed system facing a communication partition cannot guarantee both the theorem's strong consistency and availability simultaneously.

It is misleading to interpret CAP simply as an unrestricted instruction to choose any two letters.

## **25.2 Banking network-partition scenario**

Two regions lose communication.

Both have a copy of an account showing SGD 1,000.

Two independent withdrawals of SGD 800 arrive, one in each region.

**Prioritize consistency**

Region A: authorized owner

Region B: cannot verify ownership

Reject, delay or redirect the uncertain operation according to the authority protocol.

Some requests may become unavailable.

**Prioritize availability**

Region A accepts withdrawal

Region B accepts withdrawal

Conflicting operations require later resolution.

Strong single-copy consistency can be lost.

For financial invariants, blindly allowing both regions to modify the same authoritative balance is unsafe.

A valid architecture might use single-writer ownership, consensus-based authority or rigorously allocated spending rights.

## **25.3 PACELC**

PACELC extends the discussion to normal operation.

\#chatgpt-mermaid-\_r_b86\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b86\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b86\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b86\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b86\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b86\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b86\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b86\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b86\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b86\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b86\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b86\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b86\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b86\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b86\_ p{margin:0;}#chatgpt-mermaid-\_r_b86\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b86\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b86\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b86\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b86\_ .label text,#chatgpt-mermaid-\_r_b86\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b86\_ .node rect,#chatgpt-mermaid-\_r_b86\_ .node circle,#chatgpt-mermaid-\_r_b86\_ .node ellipse,#chatgpt-mermaid-\_r_b86\_ .node polygon,#chatgpt-mermaid-\_r_b86\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b86\_ .rough-node .label text,#chatgpt-mermaid-\_r_b86\_ .node .label text,#chatgpt-mermaid-\_r_b86\_ .image-shape .label,#chatgpt-mermaid-\_r_b86\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b86\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b86\_ .rough-node .label,#chatgpt-mermaid-\_r_b86\_ .node .label,#chatgpt-mermaid-\_r_b86\_ .image-shape .label,#chatgpt-mermaid-\_r_b86\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b86\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b86\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b86\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b86\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b86\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b86\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_b86\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_b86\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_b86\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_b86\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b86\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b86\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b86\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b86\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b86\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b86\_ .icon-shape,#chatgpt-mermaid-\_r_b86\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_b86\_ .icon-shape p,#chatgpt-mermaid-\_r_b86\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_b86\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b86\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_b86\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b86\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b86\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b86\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b86\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b86\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b86\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b86\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b86\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b86\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b86\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b86\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b86\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b86\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b86\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b86\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b86\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b86\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b86\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b86\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b86\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b86\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b86\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b86\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b86\_ .node rect,#chatgpt-mermaid-\_r_b86\_ .node circle,#chatgpt-mermaid-\_r_b86\_ .node ellipse,#chatgpt-mermaid-\_r_b86\_ .node polygon,#chatgpt-mermaid-\_r_b86\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b86\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b86\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b86\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b86\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b86\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Distributed operationCommunication partition?Availability versusconsistencyLatency versus consistencyYesNo

Even without a network failure, stronger coordination across distant regions can add latency.

## **25.4 Cross-region latency calculation**

Suppose a transaction requires two sequential cross-region coordination round trips.

Round-trip network latency:

```
80 ms
```

Network coordination component:

\\[ 2\times80=160\text{ ms} \\]

This already exceeds a 100 ms payment SLO, before local processing and durable storage work.

Architectural responses may include:

```
Place authoritative operations in the same region.
Preserve local transaction boundaries.
Separate remote reporting from local payment posting.
Use asynchronous workflows where business semantics permit.
```

Do not weaken a required financial invariant merely to meet a geographically unrealistic latency target.

# **26. Distributed transactions and two-phase commit**

Distributed transactions arise when one atomic business operation spans independently managed transactional resources.

## **26.1 Example**

```
Shard A: Source account
Shard B: Destination account
```

A transfer requires both debit and credit.

Local transactions on the two shards cannot, by themselves, guarantee atomic commitment across both.

## **26.2 Two-phase commit (2PC)**

Two-phase commit introduces a transaction coordinator.

### **Phase 1 — Prepare**

The coordinator asks each participant whether it can commit.

Each participant durably establishes its prepared state or rejects the request.

### **Phase 2 — Decision**

If every required participant prepares successfully, the coordinator records and communicates the commit decision.

Otherwise, it communicates the appropriate abort decision.

## **26.3 Failure scenarios**

| Failure                                        | Required handling                                                |
| ---------------------------------------------- | ---------------------------------------------------------------- |
| Participant rejects prepare                    | Coordinator decides abort                                        |
| Participant crashes before preparation         | Recover or abort according to protocol                           |
| Coordinator crashes after participants prepare | Recover authoritative decision; participants may remain in doubt |
| Commit message is lost                         | Retry decision delivery safely                                   |
| Participant crashes after commit               | Recover durable local outcome                                    |
| Client loses acknowledgment                    | Resolve logical transaction identity                             |

Prepared transactions can retain locks and other resources while waiting for resolution.

Two-phase commit is an atomic-commit protocol. It does not automatically establish distributed serializability, consensus-based leader election or business correctness.

## **26.4 SQL Server distributed transactions**

On a supported and configured SQL Server environment, distributed transactions can use Microsoft Distributed Transaction Coordinator.

Illustrative syntax:

```
BEGIN DISTRIBUTED TRANSACTION;

UPDATE dbo.Accounts

SET balance = balance - 200

WHERE account_id = 101

  AND balance >= 200;

-- Validate the affected-row count.

UPDATE [Shard02].[Banking].[dbo].[Accounts]

SET balance = balance + 200

WHERE account_id = 202;

-- Validate the destination update.

COMMIT TRANSACTION;
```

This is a syntax illustration, not a complete safe transfer implementation.

The environment must support and correctly configure distributed transaction enlistment, authentication, network communication and recovery.

Availability-group and platform-specific distributed transaction support must also be verified.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **26.5 PostgreSQL prepared transactions**

PostgreSQL provides two-phase transaction primitives that an external transaction manager can coordinate.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



An appropriate `max_prepared_transactions` configuration is required.

On Shard A:

```
BEGIN;

UPDATE accounts

SET balance = balance - 200

WHERE account_id = 101

  AND balance >= 200;
```

After validating the update:

```
PREPARE TRANSACTION 'transfer-5001-shard-a';
```

On Shard B:

```
BEGIN;

UPDATE accounts

SET balance = balance + 200

WHERE account_id = 202;
```

After validation:

```
PREPARE TRANSACTION 'transfer-5001-shard-b';
```

A durable external coordinator must now determine the global outcome.

For a committed outcome:

```
-- On Shard A
COMMIT PREPARED 'transfer-5001-shard-a';
```

```
-- On Shard B
COMMIT PREPARED 'transfer-5001-shard-b';
```

Inspect unresolved transactions:

```
SELECT
    transaction,

    gid,

    prepared,

    owner,

    database

FROM pg_prepared_xacts;
```

These commands must not be treated as a complete transaction-manager implementation.

In particular, manually rolling back one prepared participant after another has already committed can violate global atomicity.

## **26.6 MySQL XA transactions**

MySQL InnoDB supports applicable XA transaction mechanisms.

Conceptual participant A:

```
XA START 'transfer-5001', 'shard-a';

UPDATE accounts

SET balance = balance - 200

WHERE account_id = 101

  AND balance >= 200;
```

Validate affected rows through the coordinating application.

```
XA END 'transfer-5001', 'shard-a';

XA PREPARE 'transfer-5001', 'shard-a';
```

Participant B uses the same global transaction identity with a different branch identifier.

After the durable coordinator decision:

```
XA COMMIT 'transfer-5001', 'shard-a';
```

Inspect recoverable prepared branches:

```
XA RECOVER;
```

XA has engine, replication and operational restrictions that must be considered when designing coordinator recovery.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **26.7 Distributed commit latency model**

Suppose:

```
Local transaction work: 5 ms
Prepare round trip: 20 ms
Coordinator durable decision: 3 ms
Decision-delivery round trip: 20 ms
```

Modeled acknowledgment latency:

\\[ 5+20+3+20=48\text{ ms} \\]

This assumes the coordinator waits for the represented participant acknowledgments and phases execute sequentially.

Protocols with different acknowledgment semantics can expose different client-visible completion points.

# **27. Saga patterns**

Sagas coordinate long-running business workflows through multiple locally committed transactions and explicit compensating actions.

## **27.1 Saga architecture**

Instead of holding a distributed transaction open across a payment provider, settlement service and ledger database:

\#chatgpt-mermaid-\_r_bb6\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bb6\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bb6\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bb6\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bb6\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bb6\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bb6\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bb6\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bb6\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bb6\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bb6\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bb6\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bb6\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bb6\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bb6\_ p{margin:0;}#chatgpt-mermaid-\_r_bb6\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bb6\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bb6\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bb6\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bb6\_ .label text,#chatgpt-mermaid-\_r_bb6\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bb6\_ .node rect,#chatgpt-mermaid-\_r_bb6\_ .node circle,#chatgpt-mermaid-\_r_bb6\_ .node ellipse,#chatgpt-mermaid-\_r_bb6\_ .node polygon,#chatgpt-mermaid-\_r_bb6\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bb6\_ .rough-node .label text,#chatgpt-mermaid-\_r_bb6\_ .node .label text,#chatgpt-mermaid-\_r_bb6\_ .image-shape .label,#chatgpt-mermaid-\_r_bb6\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bb6\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bb6\_ .rough-node .label,#chatgpt-mermaid-\_r_bb6\_ .node .label,#chatgpt-mermaid-\_r_bb6\_ .image-shape .label,#chatgpt-mermaid-\_r_bb6\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bb6\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bb6\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bb6\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bb6\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bb6\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bb6\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_bb6\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_bb6\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_bb6\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_bb6\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bb6\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bb6\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bb6\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bb6\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bb6\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bb6\_ .icon-shape,#chatgpt-mermaid-\_r_bb6\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_bb6\_ .icon-shape p,#chatgpt-mermaid-\_r_bb6\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_bb6\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bb6\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_bb6\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bb6\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bb6\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bb6\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bb6\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bb6\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bb6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bb6\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bb6\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bb6\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bb6\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bb6\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bb6\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bb6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bb6\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bb6\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bb6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bb6\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bb6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bb6\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bb6\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bb6\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bb6\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bb6\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bb6\_ .node rect,#chatgpt-mermaid-\_r_bb6\_ .node circle,#chatgpt-mermaid-\_r_bb6\_ .node ellipse,#chatgpt-mermaid-\_r_bb6\_ .node polygon,#chatgpt-mermaid-\_r_bb6\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bb6\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bb6\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bb6\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bb6\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bb6\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Create transfer requestReserve source fundsSend destination creditinstructionDestination outcomeFinalize source debitRelease reservationResolve outcome usingstable identityTransfer completedTransfer rejectedConfirmedDefinitive failureUnknown

This is a conceptual workflow, not a universal accounting protocol.

For an actual ledger, specify precisely when reservations, pending postings and final postings are created.

## **27.2 Orchestration versus choreography**

| Pattern       | Coordination                                           |
| ------------- | ------------------------------------------------------ |
| Orchestration | Explicit workflow coordinator directs transitions      |
| Choreography  | Services react to events and produce subsequent events |

Orchestration often makes complex financial state transitions easier to audit.

Choreography can reduce central coupling but may make end-to-end recovery and dependency reasoning more difficult.

## **27.3 Compensation is not rollback**

Suppose a payment has already settled externally.

A compensating refund is a new financial operation.

It can have:

```
Different transaction identity
Different accounting date
Different fees
Different external failure modes
Different authorization requirements
```

You cannot assume that every committed external effect can be undone.

## **27.4 Durable saga state**

```
CREATE TABLE transfer_workflow
(
    transfer_id VARCHAR(64) PRIMARY KEY,

    source_account BIGINT NOT NULL,

    destination_account BIGINT NOT NULL,

    amount DECIMAL(19,4) NOT NULL,

    currency_code CHAR(3) NOT NULL,

    workflow_state VARCHAR(30) NOT NULL,

    state_version BIGINT NOT NULL,

    last_error VARCHAR(500)
);
```

Apply guarded state transitions:

```
UPDATE transfer_workflow

SET workflow_state = 'FUNDS_RESERVED',

    state_version = state_version + 1

WHERE transfer_id = :transfer_id

  AND workflow_state = 'REQUESTED'

  AND state_version = :expected_version;
```

Check the affected-row count and record any corresponding outbox event in the same local transaction.

## **27.5 Saga versus two-phase commit**

| Dimension             | 2PC                                                            | Saga                                    |
| --------------------- | -------------------------------------------------------------- | --------------------------------------- |
| Global atomic outcome | Protocol provides atomic commitment when correctly implemented | Not general global ACID atomicity       |
| Long-running workflow | Often unsuitable                                               | Common use                              |
| Intermediate states   | Can remain prepared/uncommitted                                | Locally committed states visible        |
| Resource retention    | Prepared transactions may hold resources                       | Short local transactions preferred      |
| Failure handling      | Commit/abort decision recovery                                 | Retry, reconciliation and compensation  |
| External systems      | Requires compatible enlistment                                 | Can integrate heterogeneous systems     |
| Complexity            | Coordinator and transaction recovery                           | Business state machine and compensation |

Neither approach is universally preferable.

A saga is not a substitute for atomic transactions when the business requires immediate indivisible multi-record changes.

# **28. Resharding and online data migration**

A scalable architecture must eventually change data placement.

Reasons include tenant growth, infrastructure upgrades, regulatory placement changes or uneven demand.

## **28.1 Offline migration**

```
Stop writes
Copy data
Validate
Update routing
Resume writes
```

This is easier to reason about but can create unacceptable downtime.

## **28.2 Online migration**

A common conceptual workflow:

1. **Create destination shard.** Provision compatible schema, indexes, security and capacity.
2. **Establish a replication or CDC position.** Preserve a consistent relationship between the initial data copy and subsequent changes.
3. **Copy historical data.** Transfer the selected tenant or bucket population in controlled batches.
4. **Apply ongoing changes.** Catch up using durable, ordered and appropriately idempotent change processing.
5. **Validate destination.** Compare keys, counts, financial totals and transaction state.
6. **Fence old ownership.** Prevent new writes to the source and drain or reconcile in-flight operations.
7. **Complete final catch-up and routing cutover.** Publish a new routing epoch and enable the destination as the authoritative owner.
8. **Monitor and retire source.** Maintain a defined recovery or reverse-migration procedure during the verification period.

## **28.3 Migration bandwidth calculation**

Suppose:

```
Tenant data to move: 2 TB
Effective copy throughput: 200 MB/sec
```

Idealized bulk-copy time:

\\[ 2000000/200=10000\text{ seconds} \\]

Approximately 2.78 hours.

But the source is still changing.

Suppose:

```
Source change generation: 30 MB/sec
Destination apply capacity: 50 MB/sec
```

If changes accumulated during the 10,000-second initial copy without being applied:

\\[ 30\times10000=300000\text{ MB} \\]

Backlog:

```
300 GB
```

Net catch-up capacity:

\\[ 50-30=20\text{ MB/sec} \\]

Catch-up time:

\\[ 300000/20=15000\text{ seconds} \\]

Approximately 4.17 hours.

Concurrent copying and applying can change this result substantially.

If apply capacity is persistently less than change generation, the destination cannot catch up without reducing demand or increasing capacity.

## **28.4 Routing epoch and fencing**

Before migration:

```
Tenant 1001
Owner: Shard A
Epoch: 17
```

After migration:

```
Tenant 1001
Owner: Shard B
Epoch: 18
```

An old client holding epoch 17 must not continue writing to Shard A.

A routing-cache update alone is insufficient if stale clients can bypass it.

Use an authoritative ownership or fencing protocol enforced at the appropriate write boundary.

## **28.5 Dual-write anti-pattern**

A tempting migration strategy:

```
Application writes to old shard.
Application writes to new shard.
```

If one succeeds and the other fails, the copies diverge.

Unless the dual-write operation is protected by a correct distributed coordination and recovery protocol, it is not safe migration.

Prefer proven replication/CDC mechanisms or explicitly designed transactional migration workflows.

## **28.6 Migration validation**

For each migrated population:

```
SELECT
    currency_code,

    COUNT(*) AS entry_count,

    SUM(amount) AS total_amount

FROM payments

WHERE tenant_id = 1001

GROUP BY currency_code;
```

Compare source and destination at the same logical cutoff.

Also validate:

```
Exact primary-key populations
Relevant column values or canonical hashes
Ledger balances
Open payment states
Idempotency records
Outbox and inbox positions
Outstanding reservations
Routing ownership
```

Matching row counts alone cannot prove correct financial migration.

# **29. Multi-tenant banking architecture**

Multi-tenancy combines data isolation, distribution, transaction correctness and operational governance.

## **29.1 Tenancy models**

| Model                                         | Advantages                                     | Disadvantages                                 |
| --------------------------------------------- | ---------------------------------------------- | --------------------------------------------- |
| Shared database and tables                    | Efficient pooling and simpler fleet            | Greater isolation and noisy-neighbor concerns |
| Schema per tenant                             | Namespace separation                           | Large schema-management burden                |
| Database per tenant                           | Stronger administrative separation             | More databases to provision and monitor       |
| Shard per tenant group                        | Horizontal capacity with shared infrastructure | Routing and migration complexity              |
| Dedicated infrastructure for selected tenants | Predictable isolation                          | Higher cost                                   |

A mature system may use several models.

## **29.2 Reference banking architecture**

\#chatgpt-mermaid-\_r_bgd\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bgd\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bgd\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bgd\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bgd\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bgd\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bgd\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bgd\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bgd\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bgd\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bgd\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bgd\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bgd\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bgd\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bgd\_ p{margin:0;}#chatgpt-mermaid-\_r_bgd\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bgd\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bgd\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bgd\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bgd\_ .label text,#chatgpt-mermaid-\_r_bgd\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bgd\_ .node rect,#chatgpt-mermaid-\_r_bgd\_ .node circle,#chatgpt-mermaid-\_r_bgd\_ .node ellipse,#chatgpt-mermaid-\_r_bgd\_ .node polygon,#chatgpt-mermaid-\_r_bgd\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bgd\_ .rough-node .label text,#chatgpt-mermaid-\_r_bgd\_ .node .label text,#chatgpt-mermaid-\_r_bgd\_ .image-shape .label,#chatgpt-mermaid-\_r_bgd\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bgd\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bgd\_ .rough-node .label,#chatgpt-mermaid-\_r_bgd\_ .node .label,#chatgpt-mermaid-\_r_bgd\_ .image-shape .label,#chatgpt-mermaid-\_r_bgd\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bgd\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bgd\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bgd\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bgd\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bgd\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bgd\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_bgd\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_bgd\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_bgd\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_bgd\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bgd\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bgd\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bgd\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bgd\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bgd\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bgd\_ .icon-shape,#chatgpt-mermaid-\_r_bgd\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_bgd\_ .icon-shape p,#chatgpt-mermaid-\_r_bgd\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_bgd\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bgd\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_bgd\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bgd\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bgd\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bgd\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bgd\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bgd\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bgd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bgd\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bgd\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bgd\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bgd\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bgd\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bgd\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bgd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bgd\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bgd\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bgd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bgd\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bgd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bgd\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bgd\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bgd\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bgd\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bgd\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bgd\_ .node rect,#chatgpt-mermaid-\_r_bgd\_ .node circle,#chatgpt-mermaid-\_r_bgd\_ .node ellipse,#chatgpt-mermaid-\_r_bgd\_ .node polygon,#chatgpt-mermaid-\_r_bgd\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bgd\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bgd\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bgd\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bgd\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bgd\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}API gatewayAuthentication andauthorizationTenant and region routerAuthoritative placementdirectoryRegional shard group ARegional shard group BDedicated institutionaltenantAccounts and paymentsAccounts and paymentsAccounts and paymentsLocal ledger and outboxLocal ledger and outboxLocal ledger and outboxEvent and CDC pipelineReconciliation and analyticsplatform

## **29.3 Tenant-local schema**

```
CREATE TABLE accounts
(
    tenant_id BIGINT NOT NULL,

    account_id BIGINT NOT NULL,

    currency_code CHAR(3) NOT NULL,

    balance DECIMAL(19,4) NOT NULL,

    version_no BIGINT NOT NULL DEFAULT 0,

    PRIMARY KEY
    (
        tenant_id,
        account_id
    )
);
```

```
CREATE TABLE payments
(
    tenant_id BIGINT NOT NULL,

    payment_id BIGINT NOT NULL,

    account_id BIGINT NOT NULL,

    amount DECIMAL(19,4) NOT NULL,

    currency_code CHAR(3) NOT NULL,

    payment_status VARCHAR(20) NOT NULL,

    PRIMARY KEY
    (
        tenant_id,
        payment_id
    ),

    FOREIGN KEY
    (
        tenant_id,
        account_id
    )

    REFERENCES accounts
    (
        tenant_id,
        account_id
    )
);
```

This example is an unpartitioned local shard schema, suitable for illustrating tenant-aware referential integrity in all three engines.

For native MySQL InnoDB partitioning, the foreign-key restriction discussed earlier means this specific relational design cannot simply be converted into user-partitioned tables unchanged.

## **29.4 Tenant-aware access pattern**

```
SELECT
    balance,
    currency_code

FROM accounts

WHERE tenant_id = :tenant_id

  AND account_id = :account_id;
```

The tenant key serves several purposes:

```
Routing
Authorization scope
Composite identity
Physical access
Relationship integrity
```

These are complementary protections. Shard routing itself is not a security boundary unless appropriately enforced.

## **29.5 Cross-shard analytical architecture**

Avoid making every payment shard participate in large financial analytics during peak OLTP periods.

Use an appropriate CDC or event-driven pipeline into a reporting platform.

Important guarantees:

| Requirement              | Design concern                                 |
| ------------------------ | ---------------------------------------------- |
| Duplicate event handling | Idempotent ingestion                           |
| Ordering                 | Per-aggregate or transaction ordering          |
| Freshness                | Watermarks and lag                             |
| Financial completeness   | All expected partitions/shards represented     |
| Reconciliation           | Source-to-target count and amount verification |
| Historical corrections   | Replay and version handling                    |
| Consistent cutoff        | Defined global reporting boundary              |

For financial reporting, a dashboard's freshness timestamp should reflect the actual completeness policy, not simply when the dashboard was rendered.

# **30. Distributed observability**

Lesson 17 introduced query-level and instance-level observability.

Distributed systems require additional dimensions.

## **30.1 Distributed trace architecture**

\#chatgpt-mermaid-\_r_bh1\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bh1\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bh1\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bh1\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bh1\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bh1\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bh1\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bh1\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bh1\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bh1\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bh1\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bh1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bh1\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bh1\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bh1\_ p{margin:0;}#chatgpt-mermaid-\_r_bh1\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bh1\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bh1\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bh1\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bh1\_ .label text,#chatgpt-mermaid-\_r_bh1\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bh1\_ .node rect,#chatgpt-mermaid-\_r_bh1\_ .node circle,#chatgpt-mermaid-\_r_bh1\_ .node ellipse,#chatgpt-mermaid-\_r_bh1\_ .node polygon,#chatgpt-mermaid-\_r_bh1\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bh1\_ .rough-node .label text,#chatgpt-mermaid-\_r_bh1\_ .node .label text,#chatgpt-mermaid-\_r_bh1\_ .image-shape .label,#chatgpt-mermaid-\_r_bh1\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bh1\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bh1\_ .rough-node .label,#chatgpt-mermaid-\_r_bh1\_ .node .label,#chatgpt-mermaid-\_r_bh1\_ .image-shape .label,#chatgpt-mermaid-\_r_bh1\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bh1\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bh1\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bh1\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bh1\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bh1\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bh1\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_bh1\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_bh1\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_bh1\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_bh1\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bh1\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bh1\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bh1\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bh1\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bh1\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bh1\_ .icon-shape,#chatgpt-mermaid-\_r_bh1\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_bh1\_ .icon-shape p,#chatgpt-mermaid-\_r_bh1\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_bh1\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bh1\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_bh1\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bh1\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bh1\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bh1\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bh1\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bh1\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bh1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bh1\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bh1\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bh1\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bh1\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bh1\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bh1\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bh1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bh1\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bh1\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bh1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bh1\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bh1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bh1\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bh1\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bh1\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bh1\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bh1\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bh1\_ .node rect,#chatgpt-mermaid-\_r_bh1\_ .node circle,#chatgpt-mermaid-\_r_bh1\_ .node ellipse,#chatgpt-mermaid-\_r_bh1\_ .node polygon,#chatgpt-mermaid-\_r_bh1\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bh1\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bh1\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bh1\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bh1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bh1\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application request traceRouter spanShard A fragment spanShard B fragment spanShard C fragment spanNetwork exchange spanCoordinator merge spanResponse

Capture:

```
Trace ID
Query fingerprint
Shard ID
Region
Routing epoch
Fragment ID
Parent query ID
Rows processed
Bytes transferred
Retry attempts
Replica role
```

## **30.2 Distributed query timeline**

### **Illustrative distributed query — 620 ms**

Shard C determines the worker-stage critical path. Optimizing Shard A further may have no effect on the final response time.

## **30.3 Distributed metrics**

| Metric                       | Purpose                                |
| ---------------------------- | -------------------------------------- |
| Per-shard successful TPS     | Identify workload imbalance            |
| Per-shard p99 latency        | Identify stragglers                    |
| Fan-out per request          | Identify routing inefficiency          |
| Exchange bytes               | Quantify network movement              |
| Exchange wait duration       | Detect communication bottlenecks       |
| Cross-shard transaction rate | Quantify coordination demand           |
| Prepared transaction age     | Detect unresolved distributed commits  |
| Replication lag              | Identify stale-read and recovery risks |
| Shard storage growth         | Capacity planning                      |
| Migration backlog            | Monitor resharding progress            |
| Routing-cache failures       | Identify directory inconsistency       |
| Retry amplification          | Detect distributed failure cascades    |

## **30.4 Skew calculation**

Suppose worker durations are:

```
100 ms, 110 ms, 120 ms, 900 ms
```

Mean:

\\[ (100+110+120+900)/4=307.5\text{ ms} \\]

Maximum-to-mean ratio:

\\[ 900/307.5\approx2.93 \\]

The stage is dominated by its slowest worker.

Investigate:

```
Data distribution
Join-key heavy hitters
Different local execution plans
Storage performance differences
Blocking
Memory spills
Replica lag
Hardware differences
```

## **30.5 Cross-engine diagnostic strategy**

| Engine                  | Local evidence on each shard                              |
| ----------------------- | --------------------------------------------------------- |
| SQL Server              | Query Store, DMVs, actual plans, Extended Events          |
| PostgreSQL              | pg_stat_statements, pg_stat_activity, EXPLAIN, pg_stat_io |
| MySQL                   | Performance Schema, sys schema, EXPLAIN ANALYZE           |
| Distributed coordinator | Routing, remote fragments, exchange volume, retries       |
| Application             | End-to-end latency and trace correlation                  |

Distributed performance investigation should not stop at the coordinator's statement duration.

Retrieve the local execution-plan and resource evidence from the worker responsible for the critical path.

# **31. Before-and-after optimization investigations**

All measurements in this section are illustrative scenarios, not live benchmarks.

## **31.1 Case A — Monthly partition pruning**

Original query:

```
SELECT SUM(amount)

FROM payments

WHERE YEAR(payment_date) = 2026

  AND MONTH(payment_date) = 2;
```

Alternative:

```
SELECT SUM(amount)

FROM payments

WHERE payment_date >= '2026-02-01'

  AND payment_date < '2026-03-01';
```

Assume the original expression prevents effective elimination on the selected engine and partitioning definition.

| Metric                | Original   | Alternative |
| --------------------- | ---------- | ----------- |
| Partitions accessed   | 84         | 1           |
| Candidate records     | 8.4B       | 100M        |
| Logical scan payload  | 1,075.2 GB | 12.8 GB     |
| Illustrative duration | 420 s      | 8 s         |

The actual engine may already optimize some date expressions. Confirm partition selection rather than assuming the rewrite changes the plan.

## **31.2 Case B — Missing shard routing key**

Original:

```
SELECT *
FROM payments
WHERE payment_id = :payment_id;
```

Alternative:

```
SELECT *
FROM payments
WHERE tenant_id = :tenant_id
  AND payment_id = :payment_id;
```

Assume tenant identity is known, authorized and the intended lookup is tenant-scoped.

| Metric                          | Scatter-gather | Targeted |
| ------------------------------- | -------------- | -------- |
| Participating shards            | 32             | 1        |
| Remote fragments/request        | 32             | 1        |
| Fragments at 5,000 requests/sec | 160,000        | 5,000    |
| Illustrative p99                | 250 ms         | 12 ms    |

The improvement comes from reducing distributed work rather than changing a local index algorithm.

## **31.3 Case C — Distributed aggregation pushdown**

Original execution:

```
All payment detail records
    ↓
Network gather
    ↓
Coordinator aggregation
```

Alternative:

```
Local aggregate on every shard
    ↓
Compact partial states
    ↓
Coordinator final aggregation
```

| Metric                 | Original | Alternative |
| ---------------------- | -------- | ----------- |
| Network payload        | 12.8 GB  | 7.68 MB     |
| Coordinator input rows | 160M     | 160K        |
| Illustrative elapsed   | 95 s     | 4 s         |

## **31.4 Case D — Cross-shard join**

Original physical placement:

```
Accounts distributed by account_id
Payments distributed by payment_id
```

Repartitioning is required for the selected account-payment join.

Alternative:

```
Accounts and payments colocated by tenant/account ownership
```

| Metric                     | Original                     | Alternative                                |
| -------------------------- | ---------------------------- | ------------------------------------------ |
| Join-input shuffle         | 12.25 GB                     | Approximately zero for the colocated stage |
| Join type                  | Distributed repartition join | Local joins                                |
| Coordinator responsibility | Redistribute and gather      | Gather relevant results                    |
| Illustrative duration      | 24 s                         | 3.5 s                                      |

Final result transfer may still be required.

## **31.5 Case E — Hot-shard correction**

Original eight-shard workload:

```
Hottest shard receives 40% of traffic.
```

After isolating a large tenant and rebalancing:

```
Hottest shard receives 15% of traffic.
```

With equal 5,000 TPS capacity per shard:

\\[ TPS\_{\text{before}}\le12500 \\]

\\[ TPS\_{\text{after}}\le33333 \\]

Modeled capacity increase:

\\[ 33333/12500\approx2.67 \\]

This assumes no other bottleneck becomes dominant.

015K30K45KSkewedRebalancedPerfect uniform

# **32. Complete enterprise banking scalability case study**

Now let us apply everything from Lessons 01–18 to one architecture problem.

## **32.1 Business requirements**

Consider an illustrative global payment platform.

```
Peak payment throughput: 100,000 TPS
Historical ledger entries: 20 billion
Retention: 7 years
Payment p99 latency target: 100 ms
Financial invariants: No unauthorized negative balances
Duplicate posting tolerance: Zero
Reporting: Multi-tenant and multi-region
```

The original single-database platform can sustainably process 25,000 TPS within its target latency.

## **32.2 First investigate whether sharding is necessary**

Before introducing distributed architecture:

| Investigation                   | Relevant lesson |
| ------------------------------- | --------------- |
| Inefficient scans and lookups   | Lesson 03       |
| Bad join algorithms             | Lesson 04       |
| Sort/hash spills                | Lesson 05       |
| Repeated computation            | Lesson 06       |
| Parallelism                     | Lesson 07       |
| Incorrect cardinality estimates | Lesson 08       |
| Plan selection                  | Lesson 09       |
| Parameter sensitivity           | Lesson 10       |
| Memory and CPU                  | Lessons 11–12   |
| Storage and log capacity        | Lesson 13       |
| Physical indexes                | Lesson 14       |
| Query transformations           | Lesson 15       |
| Transaction contention          | Lesson 16       |
| Production evidence             | Lesson 17       |

Suppose controlled tuning increases sustainable capacity from 25,000 to 35,000 TPS.

The service still needs 100,000 TPS plus operational headroom.

Sharding becomes a reasonable architecture candidate.

## **32.3 Capacity planning**

Suppose each shard is benchmarked to 15,000 TPS at acceptable latency.

For a planned 60% utilization target:

\\[ 15000\times0.6=9000\ TPS \\]

Effective planned capacity per shard.

For 100,000 TPS:

\\[ N=\left\lceil\frac{100000}{9000}\right\rceil=12 \\]

Twelve shards under the simplified balanced workload assumption.

But this does not account for failover capacity, skew, regional traffic distribution, background maintenance or shard-local hotspots.

## **32.4 Storage planning**

Suppose:

```
Ledger entries: 20 billion
Modeled row payload: 160 bytes
Index and other data overhead factor: 1.8
Copies: 3
```

Primary logical payload:

\\[ 20B\times160=3.2\text{ TB} \\]

Modeled primary footprint:

\\[ 3.2\times1.8=5.76\text{ TB} \\]

Replicated footprint:

\\[ 5.76\times3=17.28\text{ TB} \\]

This excludes additional backup retention, temporary storage, logs, migration duplication and capacity reserve.

## **32.5 Interactive banking capacity worksheet**

### **Enterprise shard capacity model**

Peak transaction demand

**100,000 TPS**

Benchmarked capacity per primary shard

**15,000 TPS**

Planned utilization

**60%**

Ledger records

**20 billion**

Copies per shard, including primary

**3**

Additional storage reserve

**20%**

Modeled primary shards

# **12**

Total database copies

# **36**

Replicated storage with reserve

# **20.74 TB**

Planned primary capacity

# **108,000 TPS**

Uses balanced placement, 160-byte ledger payloads and a modeled 1.8× data/index overhead. Failover performance, logs, backups, network and other resources require separate sizing.

## **32.6 Proposed architecture**

\#chatgpt-mermaid-\_r_bjq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bjq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bjq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bjq\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bjq\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bjq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bjq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bjq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bjq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bjq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bjq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bjq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bjq\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bjq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bjq\_ p{margin:0;}#chatgpt-mermaid-\_r_bjq\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bjq\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bjq\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bjq\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bjq\_ .label text,#chatgpt-mermaid-\_r_bjq\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bjq\_ .node rect,#chatgpt-mermaid-\_r_bjq\_ .node circle,#chatgpt-mermaid-\_r_bjq\_ .node ellipse,#chatgpt-mermaid-\_r_bjq\_ .node polygon,#chatgpt-mermaid-\_r_bjq\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bjq\_ .rough-node .label text,#chatgpt-mermaid-\_r_bjq\_ .node .label text,#chatgpt-mermaid-\_r_bjq\_ .image-shape .label,#chatgpt-mermaid-\_r_bjq\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bjq\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bjq\_ .rough-node .label,#chatgpt-mermaid-\_r_bjq\_ .node .label,#chatgpt-mermaid-\_r_bjq\_ .image-shape .label,#chatgpt-mermaid-\_r_bjq\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bjq\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bjq\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bjq\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bjq\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bjq\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bjq\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_bjq\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_bjq\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_bjq\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_bjq\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bjq\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bjq\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bjq\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bjq\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bjq\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bjq\_ .icon-shape,#chatgpt-mermaid-\_r_bjq\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_bjq\_ .icon-shape p,#chatgpt-mermaid-\_r_bjq\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_bjq\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bjq\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_bjq\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bjq\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bjq\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bjq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bjq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bjq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bjq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bjq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bjq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bjq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bjq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bjq\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bjq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bjq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bjq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bjq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bjq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bjq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bjq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bjq\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bjq\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bjq\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bjq\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bjq\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bjq\_ .node rect,#chatgpt-mermaid-\_r_bjq\_ .node circle,#chatgpt-mermaid-\_r_bjq\_ .node ellipse,#chatgpt-mermaid-\_r_bjq\_ .node polygon,#chatgpt-mermaid-\_r_bjq\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bjq\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bjq\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bjq\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bjq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bjq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Global payment entry pointRegional routingAuthoritative tenantplacementShard group 1Shard group 2Shard group NLocal accountsLocal accountsLocal accountsPayments and partitionedledgerPayments and partitionedledgerPayments and partitionedledgerReplicas and outboxReplicas and outboxReplicas and outboxEvent processing andanalyticsGlobal reconciliation

## **32.7 Architecture decisions**

| Decision                                                | Rationale                              |
| ------------------------------------------------------- | -------------------------------------- |
| Shard by stable tenant/business ownership               | Preserve common transaction locality   |
| Further subdivide very large tenants where justified    | Avoid single-tenant capacity limits    |
| Partition local ledger by posting date where compatible | Manage retention and time-range access |
| Maintain authoritative write ownership                  | Prevent conflicting regional updates   |
| Use replicas for approved read workloads                | Offload historical reads               |
| Keep ordinary financial posting local                   | Reduce coordination latency            |
| Use distributed coordination only where required        | Preserve necessary atomicity           |
| Use durable sagas for suitable asynchronous workflows   | Avoid long-lived distributed locks     |
| Maintain transactional outbox                           | Reliable event publication             |
| Perform global analytics outside peak OLTP path         | Reduce scatter-gather pressure         |
| Preserve idempotency and reconciliation                 | Protect financial correctness          |

## **32.8 Illustrative outcome**

| Metric                     | Original architecture | Target distributed architecture    |
| -------------------------- | --------------------- | ---------------------------------- |
| Sustainable TPS            | 25,000                | 100,000+                           |
| Primary database instances | 1                     | 12 or more, subject to validation  |
| Peak payment p99           | 450 ms                | Target below 100 ms                |
| Historical retention       | Large delete jobs     | Partition-oriented where supported |
| Cross-tenant analytics     | OLTP database         | Dedicated analytical processing    |
| Tenant movement            | Manual redesign       | Managed migration protocol         |

This is a conceptual capacity target, not a measured claim that 12 shards will achieve the specified workload.

The final architecture requires concurrency benchmarks, failure testing, regulatory review and financial invariant validation.

# **33. Practical laboratories**

These exercises consolidate native partitioning, distributed execution and architecture engineering.

Use disposable databases. Laboratories involving destructive DDL, replication, distributed transactions and network failures must remain isolated from production environments.

## **33.1 Common partitioning fixture**

Create the `payment_fact` table using the engine-specific definitions from Sections 6–8.

Insert records across three months:

```
INSERT INTO payment_fact
(
    payment_date,
    payment_id,
    tenant_id,
    account_id,
    amount,
    currency_code,
    payment_status
)
VALUES
    ('2026-01-15', 101, 1001, 1, 100.00, 'SGD', 'completed'),

    ('2026-01-20', 102, 1002, 2, 200.00, 'SGD', 'completed'),

    ('2026-02-10', 103, 1001, 1, 300.00, 'SGD', 'completed'),

    ('2026-02-18', 104, 1002, 2, 400.00, 'SGD', 'pending'),

    ('2026-03-10', 105, 1001, 1, 500.00, 'SGD', 'completed'),

    ('2026-03-20', 106, 1003, 3, 600.00, 'SGD', 'completed');
```

Use `dbo.PaymentFact` for the SQL Server table created in Section 6.

Expected:

| Month      | Records | Total amount |
| ---------- | ------- | ------------ |
| January    | 2       | 300          |
| February   | 2       | 700          |
| March      | 2       | 1,100        |
| All months | 6       | 2,100        |

## **Laboratory 01 — SQL Server partition boundary routing**

Create both RANGE LEFT and RANGE RIGHT test functions.

Evaluate boundary values using `$PARTITION`.

Test:

```
2025-12-31
2026-01-01
2026-01-02
2026-02-01
2026-03-01
```

Compare the returned partition numbers.

The boundary itself is the most important test case.

## **Laboratory 02 — SQL Server partition metadata**

Create the partitioned fixture and aligned nonclustered index.

Inspect:

```
SELECT *

FROM sys.partitions

WHERE object_id = OBJECT_ID('dbo.PaymentFact');
```

Identify index ID, partition number and approximate record population.

Compare against actual grouped counts.

## **Laboratory 03 — SQL Server partition elimination**

Run:

```
SELECT SUM(amount)

FROM dbo.PaymentFact

WHERE payment_date >= '20260201'

  AND payment_date < '20260301';
```

Expected total: 700.

Capture actual execution plan and `STATISTICS IO`.

Compare against the unrestricted sum of 2,100.

Inspect actual partition access rather than relying on elapsed time from the tiny fixture.

## **Laboratory 04 — SQL Server aligned versus nonaligned indexes**

Create the nonaligned unique payment-ID index from Section 11.

Compare metadata and access plans.

Investigate whether switching remains permitted under this physical design.

Remove the experimental index before proceeding with the aligned switching laboratory.

## **Laboratory 05 — SQL Server partition switching**

Create the compatible archive table from Section 12.

Switch January partition 2.

Verify:

```
Main table total: 1,800
Archive total: 300
Combined total: 2,100
```

Confirm that the archived records still exist.

Measure metadata-operation duration and applicable locks using a larger dataset.

## **Laboratory 06 — SQL Server sliding-window lifecycle**

After verifying boundary populations:

```
Provision a future boundary.
Switch out an eligible historical partition.
Merge an obsolete empty boundary.
Inspect changed partition numbers.
```

Use the partition-function and scheme commands from Section 12.

Do not assume partition number 2 always refers to January after modifications.

## **Laboratory 07 — PostgreSQL range partitioning**

Create the three monthly partitions.

Execute:

```
SELECT
    tableoid::regclass,

    COUNT(*),

    SUM(amount)

FROM payment_fact

GROUP BY tableoid;
```

Verify that the data is stored in the expected child relations.

## **Laboratory 08 — PostgreSQL list partitioning**

Create the `regional_payments` structure.

Insert:

```
INSERT INTO regional_payments

VALUES
    ('SG', 1, 100),

    ('DE', 2, 200),

    ('US', 3, 300);
```

Inspect `tableoid::regclass`.

Expected placement:

```
SG → Southeast Asia partition
DE → European partition
US → Default partition
```

## **Laboratory 09 — PostgreSQL hash partitioning**

Create the four hash partitions.

Populate 100,000 different tenant IDs:

```
INSERT INTO tenant_payments
(
    tenant_id,

    payment_id,

    amount
)

SELECT
    n,

    n,

    100.00

FROM generate_series(1, 100000) AS g(n);
```

Inspect distribution:

```
SELECT
    tableoid::regclass,

    COUNT(*)

FROM tenant_payments

GROUP BY tableoid;
```

Expect reasonably distributed populations, not necessarily exactly 25,000 records per partition.

## **Laboratory 10 — PostgreSQL runtime pruning**

Use the prepared query from Section 9.

Compare:

```
SET plan_cache_mode = force_generic_plan;
```

With:

```
SET plan_cache_mode = force_custom_plan;
```

Inspect removed subplans and actual execution behavior.

Restore the session setting.

## **Laboratory 11 — PostgreSQL partition-wise join**

Create matching partitions for `payment_items`.

Populate one item per payment.

Compare:

```
SET enable_partitionwise_join = off;
```

With:

```
SET enable_partitionwise_join = on;
```

Use actual plans and inspect child join operators.

A small fixture may not produce the desired plan change. Scale the dataset before evaluating performance.

## **Laboratory 12 — PostgreSQL partition-wise aggregation**

Compare:

```
SET enable_partitionwise_aggregate = off;
```

And:

```
SET enable_partitionwise_aggregate = on;
```

Query:

```
SELECT
    payment_date,

    SUM(amount)

FROM payment_fact

GROUP BY payment_date;
```

Inspect planning duration, aggregate placement, execution memory and output correctness.

## **Laboratory 13 — PostgreSQL detach and attach**

Detach the January child:

```
ALTER TABLE payment_fact

DETACH PARTITION payment_fact_2026_01;
```

Validate its independent contents.

Reattach:

```
ALTER TABLE payment_fact

ATTACH PARTITION payment_fact_2026_01

FOR VALUES FROM ('2026-01-01')

TO ('2026-02-01');
```

Investigate locking and validation behavior.

## **Laboratory 14 — MySQL partition pruning**

Run:

```
EXPLAIN

SELECT SUM(amount)

FROM payment_fact

WHERE payment_date >= '2026-02-01'

  AND payment_date < '2026-03-01';
```

Inspect the `partitions` column.

Repeat without the date condition.

Expected: February query selects `p202602`; the broader query can access multiple partitions.

## **Laboratory 15 — MySQL partition uniqueness restriction**

In a disposable schema, attempt:

```
CREATE TABLE invalid_partition_test
(
    id BIGINT PRIMARY KEY,

    payment_date DATE NOT NULL
)

ENGINE = InnoDB

PARTITION BY RANGE COLUMNS(payment_date)
(
    PARTITION p0

        VALUES LESS THAN ('2027-01-01'),

    PARTITION p1

        VALUES LESS THAN (MAXVALUE)
);
```

Observe the rejection associated with the primary key omitting the partitioning column.

Then create a compatible primary key containing both columns.

Document the resulting change in uniqueness semantics.

## **Laboratory 16 — MySQL exchange partition**

Use the archive-table procedure from Section 12.

Exchange January.

Verify that:

```
Source partition is empty.
Archive table contains two records.
Total financial amount remains conserved across both tables.
```

## **Laboratory 17 — MySQL sliding-window management**

Create the April partition by reorganizing `p_future`.

Insert an April payment.

Verify physical partition placement.

Only after validating archived records and retention eligibility, remove the expired partition.

## **Laboratory 18 — Large-scale partition-pruning benchmark**

Generate at least one million payment records distributed across multiple months.

Use consistent population sizes for controlled comparison.

Compare:

```
WHERE payment_date >= '2026-02-01'
  AND payment_date < '2026-03-01'
```

Against a query that accesses all historical months.

Record:

```
Partitions accessed
Actual rows processed
Logical reads
Physical reads where available
CPU and elapsed duration
Planning duration
```

Different result populations imply different business queries. This experiment measures the effect of restricting data scope, not equivalent-query speedup.

## **Laboratory 19 — Partitioning plus covering indexes**

On each engine, compare:

```
Nonpartitioned table without supporting index
Partitioned table without supporting index
Partitioned table with suitable tenant/date index
Nonpartitioned table with suitable tenant/date index
```

Use equivalent data and query results.

This determines whether the benefit comes from indexing, partition elimination or both.

## **Laboratory 20 — Shard-routing simulation**

Use the following Python code:

```
import hashlibfrom collections import Counterdef stable_hash(key):    return int.from_bytes(        hashlib.sha256(str(key).encode()).digest()[:8],        "big"    )keys = range(1, 100001)for shard_count in [4, 8, 16]:    distribution = Counter(        stable_hash(key) % shard_count        for key in keys    )    print(shard_count, sorted(distribution.items()))
```

Observe distribution balance.

Use a stable hash rather than relying on Python's process-dependent hash behavior for string routing.

## **Laboratory 21 — Modulo versus consistent-hashing movement**

```
keys = range(1, 100001)moved = sum(    stable_hash(key) % 4    != stable_hash(key) % 5    for key in keys)print("Moved percentage:", moved / 100000 * 100)
```

Compare against the idealized 80% movement expectation.

Then implement a fixed-bucket directory or consistent-hash ring and measure the movement required when adding capacity.

## **Laboratory 22 — Workload skew**

Generate tenant request frequencies using a skewed distribution:

```
import randomfrom collections import Counterrandom.seed(42)tenant_ids = list(range(1, 101))weights = [1 / n for n in tenant_ids]requests = random.choices(    tenant_ids,    weights=weights,    k=100000)shard_requests = Counter(    stable_hash(tenant_id) % 8    for tenant_id in requests)print(shard_requests)
```

Compare tenant population balance against request balance.

Observe why equal data distribution does not imply equal resource consumption.

## **Laboratory 23 — Scatter-gather simulator**

Create four independent SQL databases containing disjoint tenant populations.

Run:

```
SELECT
    currency_code,

    SUM(amount)

FROM payments

GROUP BY currency_code;
```

On every shard.

Combine local results in the application.

Measure:

```
Number of remote calls
Rows returned
Per-shard elapsed time
Coordinator elapsed time
Slowest shard
```

Compare sequential and parallel dispatch.

## **Laboratory 24 — Distributed aggregate correctness**

Construct shards with different payment counts.

Calculate local:

```
SELECT
    SUM(amount),

    COUNT(amount),

    AVG(amount)

FROM payments;
```

Combine sums and counts in the coordinator.

Compare with incorrectly averaging local averages.

Include NULL values in a dedicated fixture to validate SQL aggregate semantics.

## **Laboratory 25 — Distributed distinct counts**

Place overlapping customer identities on two simulated shards.

Compare:

```
Sum of local distinct counts
Global union of distinct identities
```

Demonstrate duplicate-counting errors.

Then investigate how distribution by the distinct identity can simplify exact counting.

## **Laboratory 26 — Distributed top-N**

Generate 1,000 payments per shard.

Retrieve local top 10 from four shards.

Merge 40 candidate records and return global top 10.

Validate against a reference dataset containing the complete 4,000-record population.

Use a deterministic total ordering.

## **Laboratory 27 — Grouped top-N counterexample**

Implement the three-merchant example from Section 22.

Show that local top-one merchants do not necessarily include the globally highest-revenue merchant.

Correct the implementation using partial aggregation followed by final grouping and ranking.

## **Laboratory 28 — Distributed join network calculation**

Generate synthetic input-size scenarios:

```
Large table: 10 GB
Small table: 20 MB
Workers: 8, 16, 32, 64
```

Calculate broadcast and repartition costs.

Increase the smaller table until broadcast becomes unfavorable under the network-only model.

Also calculate per-worker build-side memory requirements.

## **Laboratory 29 — PostgreSQL foreign-server pushdown**

Configure two isolated PostgreSQL instances and `postgres_fdw`.

Compare:

```
SELECT *

FROM remote_payments;
```

With:

```
SELECT
    tenant_id,

    SUM(amount)

FROM remote_payments

WHERE tenant_id = 1001

GROUP BY tenant_id;
```

Inspect:

```
EXPLAIN (VERBOSE, COSTS)
```

Identify remote SQL and eligible pushdown.

Measure the result-row population transferred to the local server.

## **Laboratory 30 — SQL Server remote execution**

Configure an authorized linked server in an isolated environment.

Compare applicable four-part-name access with an `OPENQUERY` version that performs aggregation remotely.

Inspect remote execution and transferred data.

Do not assume that all predicates or aggregates are pushed automatically.

## **Laboratory 31 — Replica read-after-write behavior**

Configure an isolated primary and replica.

Submit a write to the primary.

Immediately read the record from the replica.

Capture:

```
Primary commit timestamp
Replica receive position
Replica apply position
First successful replica observation
```

Compare with primary-routed reads.

The expected outcome depends on replication mode, timing and actual configuration.

## **Laboratory 32 — PostgreSQL two-phase transaction**

In an isolated instance with prepared transactions enabled:

```
BEGIN;

UPDATE accounts

SET balance = balance + 10

WHERE account_id = 1;

PREPARE TRANSACTION 'lab-prepare-001';
```

Inspect:

```
SELECT * FROM pg_prepared_xacts;
```

From another connection, investigate applicable lock retention.

Resolve the laboratory transaction:

```
ROLLBACK PREPARED 'lab-prepare-001';
```

Do not leave unresolved prepared transactions after the experiment.

## **Laboratory 33 — MySQL XA lifecycle**

Using a dedicated InnoDB table:

```
XA START 'lab-xa-001';

UPDATE accounts

SET balance = balance + 10

WHERE account_id = 1;

XA END 'lab-xa-001';

XA PREPARE 'lab-xa-001';
```

Inspect:

```
XA RECOVER;
```

Resolve:

```
XA ROLLBACK 'lab-xa-001';
```

Compare ordinary transaction rollback with prepared XA recovery.

## **Laboratory 34 — Saga failure injection**

Implement a simulated transfer state machine.

Inject:

```
Reservation failure
Destination rejection
Duplicate event
Lost acknowledgment
Timeout with unknown outcome
Compensation failure
```

Verify that the workflow never blindly interprets an unknown external outcome as a definitive failure.

Validate durable state, idempotency and reconciliation.

## **Laboratory 35 — Resharding simulation**

Create:

```
Source database
Destination database
Tenant placement directory
Routing epoch
Change capture or simulated change stream
```

Move one tenant while other tenants continue operating.

Validate:

```
Historical copy
Ongoing change catch-up
Final write fencing
Routing switch
No duplicate posting
No lost updates
```

The initial simulation can deliberately stop writes during final cutover before progressing to more advanced migration protocols.

## **Laboratory 36 — Distributed observability**

Instrument a coordinator with OpenTelemetry.

Generate one span per shard fragment.

Introduce a controlled slow shard.

Observe:

```
Critical-path worker
Network transfer duration
Coordinator merge time
Application response latency
```

Correlate the slow worker with its actual local execution plan and wait evidence.

## **Laboratory 37 — Complete six-table distributed query**

Return to our established workload:

| Table       | Population |
| ----------- | ---------- |
| users       | 5M         |
| orders      | 50M        |
| order_items | 150M       |
| products    | 500K       |
| reviews     | 20M        |
| categories  | 5K         |

Design an initial distribution:

```
Users and orders: customer ownership key
Order items: colocated with orders using an explicit ownership key
Products and categories: replicated or otherwise accessible reference data
Reviews: placement determined by dominant access requirements
```

Compare:

```
A. Gather all detail to coordinator.
B. Push predicates and projections to workers.
C. Colocate order and order-item joins.
D. Broadcast eligible small reference data.
E. Preaggregate review state.
F. Perform partial category aggregation.
G. Final aggregate, HAVING and global top-N.
```

Remember the Lesson 15 distinction: factorizing the original sales/review join preserves its original weighting, including inflated revenue, whereas aggregating actual sales and review ratings independently implements a different business definition.

For the equivalent-result performance benchmark, preserve the original semantics. Validate the business-corrected version separately.

Record network bytes, per-worker memory, cardinality, CPU, final result correctness and critical-path duration.

## **Laboratory 38 — Enterprise capacity and failover experiment**

Benchmark one shard to establish sustainable capacity under your chosen SLO.

Then model multiple shards with:

```
Uniform requests
Skewed requests
One unavailable replica
One slow shard
Migration activity
Cross-shard transactions
```

Compare achieved throughput, p99 latency and failure behavior.

Do not assume that total capacity equals the sum of isolated benchmark maximums.

## **Laboratory completion tracker**

### **Lesson 18 practical laboratories**

0 / 38

01 — SQL Server boundary routing

02 — SQL Server partition metadata

03 — SQL Server elimination

04 — Aligned and nonaligned indexes

05 — SQL Server switching

06 — SQL Server sliding window

07 — PostgreSQL range partitions

08 — PostgreSQL list partitions

09 — PostgreSQL hash partitions

10 — Runtime pruning

11 — Partition-wise join

12 — Partition-wise aggregation

13 — PostgreSQL detach and attach

14 — MySQL pruning

15 — MySQL uniqueness restrictions

16 — MySQL exchange

17 — MySQL sliding window

18 — Large-scale pruning benchmark

19 — Partitioning and covering indexes

20 — Shard-routing simulation

21 — Hash movement comparison

22 — Workload skew

23 — Scatter-gather

24 — Distributed aggregation

25 — Global distinct counts

26 — Distributed top-N

27 — Grouped top-N counterexample

28 — Network join costs

29 — PostgreSQL FDW pushdown

30 — SQL Server remote execution

31 — Replica read-after-write

32 — PostgreSQL prepared transactions

33 — MySQL XA

34 — Saga failure injection

35 — Resharding

36 — Distributed observability

37 — Six-table distributed query

38 — Capacity and failover

&#x20;Copy laboratory checklist

# **34. Scalability engineering decision framework**

## **34.1 Architecture decision tree**

\#chatgpt-mermaid-\_r_bsl\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bsl\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bsl\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bsl\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bsl\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsl\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bsl\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bsl\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bsl\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bsl\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bsl\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bsl\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bsl\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bsl\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bsl\_ p{margin:0;}#chatgpt-mermaid-\_r_bsl\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsl\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsl\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsl\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bsl\_ .label text,#chatgpt-mermaid-\_r_bsl\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsl\_ .node rect,#chatgpt-mermaid-\_r_bsl\_ .node circle,#chatgpt-mermaid-\_r_bsl\_ .node ellipse,#chatgpt-mermaid-\_r_bsl\_ .node polygon,#chatgpt-mermaid-\_r_bsl\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bsl\_ .rough-node .label text,#chatgpt-mermaid-\_r_bsl\_ .node .label text,#chatgpt-mermaid-\_r_bsl\_ .image-shape .label,#chatgpt-mermaid-\_r_bsl\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bsl\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bsl\_ .rough-node .label,#chatgpt-mermaid-\_r_bsl\_ .node .label,#chatgpt-mermaid-\_r_bsl\_ .image-shape .label,#chatgpt-mermaid-\_r_bsl\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bsl\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bsl\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bsl\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bsl\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bsl\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bsl\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_bsl\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_bsl\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_bsl\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_bsl\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bsl\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsl\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsl\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bsl\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsl\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bsl\_ .icon-shape,#chatgpt-mermaid-\_r_bsl\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_bsl\_ .icon-shape p,#chatgpt-mermaid-\_r_bsl\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_bsl\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bsl\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_bsl\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bsl\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bsl\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bsl\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bsl\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bsl\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bsl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsl\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bsl\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bsl\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bsl\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsl\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bsl\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bsl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsl\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bsl\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bsl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsl\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bsl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsl\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bsl\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bsl\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bsl\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bsl\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bsl\_ .node rect,#chatgpt-mermaid-\_r_bsl\_ .node circle,#chatgpt-mermaid-\_r_bsl\_ .node ellipse,#chatgpt-mermaid-\_r_bsl\_ .node polygon,#chatgpt-mermaid-\_r_bsl\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bsl\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bsl\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bsl\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bsl\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bsl\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database capacity ormaintenance problemUnnecessary query work?Optimize SQL, statistics andindexesHistorical retentionbottleneck?Evaluate time-basedpartitioningRead-dominated capacityproblem?Evaluate replicas, cachingand analytical offloadSingle-node write capacityexhausted?Evaluate vertical scaling andcontentionEvaluate shardingCommon transactions canremain local?Choose locality-preservingshard keyEvaluate distributedtransaction or workflowredesignBenchmark skew, failoverand migrationYesNoYesNoYesNoNoYesYesNo

## **34.2 Decision matrix**

| Problem                         | Candidate solution            | Important caution                    |
| ------------------------------- | ----------------------------- | ------------------------------------ |
| Large historical deletes        | Range partitioning            | Retention and switching restrictions |
| Queries scan unnecessary months | Partition pruning             | Predicate compatibility              |
| Very large local indexes        | Partition-aligned design      | Global uniqueness requirements       |
| Read-heavy workload             | Read replicas                 | Freshness and consistency            |
| Single-node write capacity      | Sharding                      | Transaction locality                 |
| Large institutional tenant      | Dedicated shard               | Operational cost                     |
| Hot account                     | Shorter critical section      | Authoritative balance correctness    |
| Cross-shard joins               | Colocation                    | Distribution-key compatibility       |
| Small reference-table joins     | Broadcast or replication      | Per-worker memory and freshness      |
| Large distributed aggregations  | Partial aggregation           | Merge-state correctness              |
| Fan-out tail latency            | Better routing                | Identity and authorization           |
| Frequent cross-shard transfers  | Transaction/workflow redesign | Atomicity requirements               |
| Online placement changes        | CDC and fenced migration      | Single authoritative writer          |
| Global reporting pressure       | Analytical offload            | Consistent cutoff and reconciliation |

# **35. Production scalability anti-patterns**

| Anti-pattern                                                  | Correct engineering approach                             |
| ------------------------------------------------------------- | -------------------------------------------------------- |
| Shard before optimizing queries                               | Establish efficient single-node baseline                 |
| Assume partitioning scales writes across servers              | Distinguish local and distributed storage                |
| Partition by a column absent from common filters              | Align physical design with workload                      |
| Assume every partitioned query is faster                      | Inspect actual elimination and access                    |
| Use too many small partitions                                 | Measure planning and maintenance overhead                |
| Split populated partitions unnecessarily                      | Provision future empty ranges                            |
| Delete a large month row by row automatically                 | Evaluate partition lifecycle alternatives                |
| Ignore unique-key restrictions                                | Preserve required identity semantics                     |
| Remove foreign keys simply to enable partitioning             | Design and validate integrity requirements               |
| Shard only by record-count balance                            | Analyze traffic and transaction locality                 |
| Assume hash distribution removes hot keys                     | Distinguish distinct-key balance from per-key contention |
| Increase modulo shard count without migration planning        | Use controlled placement and redistribution              |
| Scatter every point lookup                                    | Include routing keys or a suitable directory             |
| Execute one remote lookup per detail row                      | Batch, colocate or use distributed joins                 |
| Move wide unfiltered records across the network               | Push filters and projections down                        |
| Broadcast large relations indiscriminately                    | Model network and worker memory                          |
| Average local averages                                        | Merge sums and counts                                    |
| Sum local distinct counts blindly                             | Account for global duplicate identities                  |
| Rank incomplete distributed group totals                      | Combine groups before final ranking                      |
| Read any replica after a write                                | Enforce required freshness                               |
| Treat synchronous acknowledgment as universal read visibility | Understand apply semantics                               |
| Assume 2PC provides all consistency guarantees                | Design isolation and recovery separately                 |
| Treat sagas as globally atomic rollback                       | Define compensation and intermediate states              |
| Dual-write during migration without recovery                  | Use controlled CDC or proven coordination                |
| Route to both old and new shard owners                        | Enforce ownership fencing                                |
| Report incomplete financial totals as authoritative           | Require explicit completeness validation                 |

# **36. Production readiness checklist**

### **Enterprise scalability readiness**

0/22

Single-node performance baseline established

Capacity limits supported by measurements

Partition key matches access and lifecycle requirements

Partition boundaries and retention policy validated

Global uniqueness requirements preserved

Foreign-key and index restrictions reviewed

Shard key validated against transaction locality

Data and workload skew measured

Routing and authorization independently enforced

Cross-shard transaction rate quantified

Distributed join and network costs modeled

Partial aggregation semantics validated

Replica freshness policy documented

Consistency guarantees mapped to business operations

Distributed commit recovery tested

Saga compensation and ambiguous outcomes tested

Resharding and ownership fencing tested

Financial reconciliation covers all shards

Distributed trace and worker diagnostics available

Benchmark includes overload and failure scenarios

Storage, backup and migration headroom established

Disaster recovery and operational rollback procedures validated

&#x20;Copy readiness checklist

# **37. Cross-engine scalability cheat sheet**

## **37.1 Physical design comparison**

| Feature                                                         | SQL Server                               | PostgreSQL                              | MySQL InnoDB                      |
| --------------------------------------------------------------- | ---------------------------------------- | --------------------------------------- | --------------------------------- |
| Native range partitioning                                       | Yes                                      | Yes                                     | Yes                               |
| Native list partitioning                                        | No                                       | Yes                                     | Yes                               |
| Native hash partitioning                                        | No                                       | Yes                                     | Yes                               |
| Partition function/scheme separation                            | Yes                                      | No equivalent                           | No equivalent                     |
| Partition pruning/elimination                                   | Yes                                      | Yes                                     | Yes                               |
| Native partition-wise planner settings                          | Different mechanisms                     | Yes                                     | No equivalent                     |
| Partitioned local indexes                                       | Aligned indexes                          | Child indexes                           | Local structures                  |
| Nonpartitioned global lookup index on partitioned table         | Supported in applicable design           | No ordinary native equivalent           | No ordinary native equivalent     |
| Metadata-oriented archive operation                             | SWITCH                                   | DETACH                                  | EXCHANGE                          |
| Native transparent shared-nothing InnoDB/rowstore/heap sharding | No                                       | No                                      | No                                |
| Cross-server access                                             | Linked servers                           | FDW                                     | Application/middleware approaches |
| Distributed atomic commit primitives                            | Supported DTC configurations             | Prepared transactions                   | XA                                |
| Read replicas                                                   | Availability groups and other mechanisms | Physical/logical replication approaches | Replication and Group Replication |

## **37.2 Distributed execution reference**

| Operation                               | Preferred strategy where applicable                     |
| --------------------------------------- | ------------------------------------------------------- |
| Tenant point lookup                     | Single-shard routing                                    |
| Join on compatible distribution key     | Colocated join                                          |
| Large fact to small dimension           | Broadcast/replicated dimension                          |
| Noncolocated large equijoin             | Repartition or redesign placement                       |
| SUM and COUNT                           | Local partial aggregate plus final merge                |
| AVG                                     | Partial SUM and COUNT                                   |
| COUNT DISTINCT                          | Global deduplication or proven partition-local identity |
| Individual-record top-N                 | Local top-N plus global merge                           |
| Grouped top-N                           | Finalize group totals before ranking                    |
| Long-running external workflow          | Durable state machine and appropriate saga              |
| Mandatory atomic cross-node transaction | Validated distributed transaction mechanism             |

## **37.3 Essential formulas**

| Concept                                    | Formula                                        |
| ------------------------------------------ | ---------------------------------------------- |
| Speedup                                    | \\(T_1/T_N\\)                                  |
| Efficiency                                 | \\(S(N)/N\\)                                   |
| Amdahl's Law                               | \\(1/[f+(1-f)/N]\\)                            |
| USL                                        | \\(N/[1+\alpha(N-1)+\beta N(N-1)]\\)           |
| USL peak position                          | \\(\sqrt{(1-\alpha)/\beta}\\)                  |
| Range partition count                      | Number of boundaries + 1                       |
| Equal-size partition reduction             | \\(1-P\_{\text{accessed}}/P\_{\text{total}}\\) |
| Uniform independent same-shard probability | \\(1/N\\)                                      |
| Ordinary modulo movement, N to N+1         | Approximately \\(N/(N+1)\\)                    |
| Ideal consistent-hash added-node movement  | Approximately \\(1/(N+1)\\)                    |
| Hot-shard throughput ceiling               | Shard capacity / hottest traffic fraction      |
| Fan-out fragment demand                    | Logical requests × average fan-out             |
| Independent all-shard deadline probability | \\(p^N\\)                                      |
| Broadcast bytes                            | \\((N-1)B\_{\text{small}}\\)                   |
| Uniform repartition bytes                  | \\((B_L+B_R)(1-1/N)\\)                         |
| Distributed AVG                            | Total sum / total non-NULL count               |
| Replica backlog growth                     | Generation rate − apply rate                   |
| Migration catch-up time                    | Backlog / net catch-up rate                    |
| Planned shard count                        | Ceiling of demand / planned per-shard capacity |

These are modeling tools. Each requires the assumptions established in its corresponding section.

# **38. Technical references**

## **Microsoft SQL Server**

| Official documentation                                                                                                                                                                                                                      | Subject                                    |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------ |
| [Partitioned tables and indexes](https://learn.microsoft.com/en-us/sql/relational-databases/partitions/partitioned-tables-and-indexes?view=sql-server-ver16\&utm_source=chatgpt.com)                                                        | Partition architecture and index alignment |
| [Create partitioned tables and indexes](https://learn.microsoft.com/en-us/sql/relational-databases/partitions/create-partitioned-tables-and-indexes?utm_source=chatgpt.com)                                                                 | Functions, schemes and filegroups          |
| [Query processing architecture](https://learn.microsoft.com/el-gr/sql/relational-databases/query-processing-architecture-guide?view=fabric\&utm_source=chatgpt.com)                                                                         | Partition-aware access                     |
| [Modify a partition function](https://learn.microsoft.com/en-us/sql/relational-databases/partitions/modify-a-partition-function?view=sql-server-ver17\&utm_source=chatgpt.com)                                                              | SPLIT and MERGE                            |
| [ALTER TABLE](https://learn.microsoft.com/en-us/Sql/t-sql/statements/alter-table-transact-sql?view=sql-server-2017\&utm_source=chatgpt.com)                                                                                                 | Partition switching                        |
| [Readable secondary replicas](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/active-secondaries-readable-secondary-replicas-always-on-availability-groups?view=sql-server-ver16\&utm_source=chatgpt.com) | Read scaling                               |
| [Distributed transactions with availability groups](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/configure-availability-group-for-distributed-transactions?utm_source=chatgpt.com)                     | DTC configuration                          |

## **PostgreSQL 18**

| Official documentation                                                                                                | Subject                       |
| --------------------------------------------------------------------------------------------------------------------- | ----------------------------- |
| [Table partitioning](https://www.postgresql.org/docs/18/ddl-partitioning.html?utm_source=chatgpt.com)                 | Range, list, hash and pruning |
| [Query planning configuration](https://www.postgresql.org/docs/18/runtime-config-query.html?utm_source=chatgpt.com)   | Partition-wise execution      |
| [postgres_fdw](https://www.postgresql.org/docs/18/postgres-fdw.html?utm_source=chatgpt.com)                           | Remote execution and pushdown |
| [Two-phase transactions](https://www.postgresql.org/docs/18/two-phase.html?utm_source=chatgpt.com)                    | Prepared transactions         |
| [High availability and replication](https://www.postgresql.org/docs/18/high-availability.html?utm_source=chatgpt.com) | Replication architecture      |
| [Warm standby and streaming replication](https://www.postgresql.org/docs/18/warm-standby.html?utm_source=chatgpt.com) | Replica operation             |

## **MySQL 8.4**

| Official documentation                                                                                                                                               | Subject                                |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------- |
| [Partitioning](https://dev.mysql.com/doc/refman/8.4/en/partitioning.html?utm_source=chatgpt.com)                                                                     | Native partition architecture          |
| [Partitioning keys and unique keys](https://dev.mysql.com/doc/refman/8.4/en/partitioning-limitations-partitioning-keys-unique-keys.html?utm_source=chatgpt.com)      | Uniqueness restrictions                |
| [Storage-engine partitioning restrictions](https://dev.mysql.com/doc/refman/8.4/en/partitioning-limitations-storage-engines.html?utm_source=chatgpt.com)             | InnoDB limitations                     |
| [Exchange partitions](https://dev.mysql.com/doc/refman/8.4/en/partitioning-management-exchange.html?utm_source=chatgpt.com)                                          | Partition lifecycle                    |
| [Replication](https://dev.mysql.com/doc/refman/8.4/en/replication.html?utm_source=chatgpt.com)                                                                       | Asynchronous and semisynchronous modes |
| [Group Replication consistency guarantees](https://dev.mysql.com/doc/refman/8.4/en/group-replication-configuring-consistency-guarantees.html?utm_source=chatgpt.com) | Read/write synchronization             |
| [XA transactions](https://dev.mysql.com/doc/refman/8.4/en/xa.html?utm_source=chatgpt.com)                                                                            | Distributed transaction primitives     |

## **Distributed systems theory**

| Reference                                                                                                               | Subject                                                           |
| ----------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------- |
| Neil Gunther — *Guerrilla Capacity Planning*                                                                            | Universal Scalability Law                                         |
| Gilbert and Lynch — *Brewer's Conjecture and the Feasibility of Consistent, Available, Partition-Tolerant Web Services* | Formal CAP theorem                                                |
| Daniel Abadi — *Consistency Tradeoffs in Modern Distributed Database System Design*                                     | PACELC                                                            |
| Jim Gray and Andreas Reuter — *Transaction Processing: Concepts and Techniques*                                         | Transaction and distributed commit theory                         |
| Martin Kleppmann — *Designing Data-Intensive Applications*                                                              | Replication, partitioning, consistency and distributed processing |

**Validation scope:** I retained SQL Server 2022/2025, PostgreSQL 18 and MySQL 8.4 as the reference platforms. I checked important engine-specific partitioning, replication and transaction restrictions against official documentation. The distributed execution diagrams are architectural models, not claimed native execution plans from all three engines. The laboratory SQL, migration procedures and benchmark scenarios have not been executed against live database clusters. All performance figures and banking capacity targets are illustrative, and the selected shard keys, memory assumptions and financial workflows require independent workload and business validation.

# **39. What you must remember from Lesson 18**

| Fundamental principle                               | Essential understanding                                        |
| --------------------------------------------------- | -------------------------------------------------------------- |
| Scaling up and scaling out are different            | More resources do not remove every serialization bottleneck    |
| USL explains declining capacity                     | Coordination overhead can outweigh added processing units      |
| Partitioning is not sharding                        | Local physical organization differs from distributed ownership |
| Partition pruning reduces access scope              | Indexes still determine work within partitions                 |
| Partition switching simplifies lifecycle management | Schema and index compatibility matter                          |
| Shard keys determine locality                       | Poor placement creates distributed coordination                |
| Equal record counts do not imply equal load         | Hot tenants and hot keys matter                                |
| Colocation avoids unnecessary exchanges             | Network movement is a major distributed cost                   |
| Partial aggregation reduces transfer                | Merge states must preserve mathematical correctness            |
| Scatter-gather amplifies tail latency               | The slowest required shard can dominate                        |
| Replication does not guarantee immediate visibility | Commit acknowledgment and apply progress differ                |
| CAP concerns communication failures                 | Consistency and availability have precise meanings             |
| 2PC coordinates atomic commitment                   | It requires durable recovery                                   |
| Sagas coordinate business workflows                 | Compensation differs from rollback                             |
| Resharding is an ownership transfer                 | Copying records alone is insufficient                          |
| Financial invariants remain mandatory               | Distribution cannot justify incorrect balances                 |

**The most important principle of Lesson 18 is that the most efficient distributed database operation is often the one that can remain local.**

Keep common transactions, joins and aggregations close to their authoritative data. Move computation toward the data before moving large datasets toward computation. Introduce cross-node coordination only when the business operation genuinely requires it.

# **Learning progress — Lessons 01–18**

01

Execution Plan Fundamentals

02

Reading Execution Plan Trees

03

Physical Access Operators

04

Join Algorithms

05

Sort, Aggregate, DISTINCT & Window Operators

06

Spool, Materialize & Memoize

07

Parallelism & Exchange Operators

08

Cardinality Estimation & Statistics

09

Cost-Based Optimization & Plan Search

10

Plan Caching & Adaptive Query Processing

11

Memory Architecture & Disk Spill Internals

12

CPU Scheduling, Waits & Runtime Diagnostics

13

Storage Engine, Logging & Recovery Internals

14

Advanced Index Engineering & Physical Design

15

Advanced SQL Rewriting & Relational Transformations

16

Advanced Transaction Processing, Isolation & MVCC

17

Database Observability & Production Troubleshooting

18

Database Scalability & Distributed Query Processing

18 lessons covered. Practical laboratory completion and demonstrated proficiency remain separate.

**Execution engine**

Lessons 01–07

**Query optimizer**

Lessons 08–10

**Runtime resource engineering**

Lessons 11–12

**Storage and recovery**

Lesson 13

**Physical database design**

Lesson 14

**Relational transformations**

Lesson 15

**Concurrency engineering**

Lesson 16

**Database reliability engineering**

Lesson 17

**Distributed database engineering**

Lesson 18

# **Next lesson — Lesson 19**

## **Advanced Analytical Query Processing, Columnar Storage, OLAP & HTAP Architecture**

Lesson 18 introduced distributed execution, partial aggregation and analytical offloading.

The next logical subject is understanding how modern analytical databases execute queries over billions of records efficiently, and how their physical architecture differs from traditional row-oriented OLTP systems.

## **Proposed Lesson 19 roadmap**

| Topic                                       | Deep-dive focus                                                  |
| ------------------------------------------- | ---------------------------------------------------------------- |
| OLTP versus OLAP versus HTAP                | Workload and architecture differences                            |
| Row-oriented versus column-oriented storage | Physical data representation                                     |
| Columnstore architecture                    | Rowgroups, segments and dictionaries                             |
| SQL Server columnstore indexes              | Clustered and nonclustered columnstore                           |
| Delta stores                                | Tuple mover, compression and deleted rows                        |
| Segment elimination                         | Metadata-driven scan reduction                                   |
| Batch-mode execution                        | Vectorized operators and CPU efficiency                          |
| SIMD and CPU cache locality                 | Analytical execution internals                                   |
| Compression algorithms                      | Dictionary, RLE, bit packing and delta encoding                  |
| PostgreSQL analytical architecture          | BRIN, parallel scans, materialized views and columnar extensions |
| MySQL analytical architecture               | InnoDB limitations and HeatWave architecture                     |
| Late materialization                        | Avoiding unnecessary column reconstruction                       |
| Zone maps and min/max metadata              | Data skipping                                                    |
| Predicate and aggregation pushdown          | Reducing analytical scan work                                    |
| Star schema                                 | Fact and dimension design                                        |
| Snowflake schema                            | Normalization and analytical joins                               |
| Star-join optimization                      | Bitmap filters and semijoins                                     |
| GROUPING SETS, ROLLUP and CUBE              | Multi-dimensional aggregation                                    |
| Approximate query processing                | HyperLogLog and statistical sketches                             |
| OLAP window functions                       | Partitioning, sorting and frame evaluation                       |
| Materialized views                          | Precomputation and refresh strategy                              |
| Distributed columnar execution              | Local scans, exchanges and final aggregation                     |
| Data warehouse design                       | Partitioning, clustering and physical organization               |
| Data lakehouse integration                  | Parquet, row groups, predicate pushdown                          |
| HTAP workload isolation                     | Protect transactional latency                                    |
| CDC-based analytical pipelines              | Freshness and consistency                                        |
| Analytical cost calculations                | Compression, memory bandwidth and scan throughput                |
| Enterprise banking analytics                | Reconciliation, risk and regulatory reporting                    |
| Practical laboratories                      | Rowstore versus columnstore, aggregation and scan optimization   |

Start Lesson 19 — Analytical Query Processing & Columnar Storage&#x20;
