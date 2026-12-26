# **Lesson 02 — OLTP, OLAP, Batch & Streaming Processing**

**Phase 01 — Data Engineering Fundamentals**

| Attribute               | Details                                                    |
| ----------------------- | ---------------------------------------------------------- |
| Master roadmap          | Databricks Data Engineering v2.0                           |
| Lesson                  | 02 of 80                                                   |
| Prerequisite            | Lesson 01 — Introduction to Data Engineering               |
| Difficulty              | Fundamentals to advanced engineering concepts              |
| Certification relevance | D2 — Data Ingestion and Loading                            |
| Primary technologies    | SQL Server, Apache Spark, Azure Databricks                 |
| Enterprise capstone     | Unified Banking Lakehouse                                  |
| Practical environment   | Local Python, SQL Server, PySpark, Databricks Free Edition |
| Knowledge assessment    | None                                                       |

In Lesson 01, we learned why data engineering platforms exist and how data moves from operational applications into analytical systems.

In Lesson 02, we need to answer two fundamental architectural questions:

1. **What kind of workload are we processing?** — OLTP or OLAP.
2. **When and how are we processing the data?** — Batch, incremental batch or streaming.

These are two independent architectural dimensions. Understanding their differences is essential before learning Apache Spark, Delta Lake, Auto Loader and Lakeflow.

# **1. Learning objectives**

By the end of this lesson, you will understand:

- OLTP and OLAP workload characteristics.
- Transactional versus analytical database architecture.
- Row-oriented versus column-oriented storage.
- SQL Server B-tree indexes and columnstore indexes.
- Row-based, batch-mode and vectorized execution.
- How Apache Spark processes distributed analytical workloads.
- Bounded and unbounded datasets.
- Full batch, incremental batch, micro-batch and continuous processing.
- Event time, ingestion time and processing time.
- Streaming offsets, checkpoints, state and watermarks.
- At-most-once, at-least-once and exactly-once semantics.
- Throughput, latency, backlog and capacity calculations.
- Lambda, Kappa and hybrid transactional/analytical architectures.
- How to select processing architectures for enterprise banking scenarios.

## **1.1. The two dimensions of data processing**

### **Workload and processing architecture**

Conceptual classification. An OLTP application handling a continuous sequence of requests is not necessarily using a stream-processing framework.

A common misconception is that OLTP means real-time processing and OLAP means batch processing.

That is incorrect.

Analytical workloads can be real-time or streaming, and transactional workloads can execute scheduled batches.

# **2. Fundamental concepts and terminology**

## **2.1. What is OLTP?**

**OLTP — Online Transaction Processing** — describes systems designed to execute and record individual business operations reliably.

Examples include:

- Transferring money between accounts.
- Authorizing a payment.
- Opening a bank account.
- Updating a customer's personal information.
- Recording a purchase.
- Checking the available account balance.

A typical OLTP workload consists of many relatively small operations occurring concurrently.

```sql
SELECT
    account_id,
    available_balance
FROM dbo.Accounts
WHERE account_id = 1001;
```

Or:

```sql
UPDATE dbo.Accounts
SET available_balance = available_balance - 100
WHERE account_id = 1001;
```

The second example illustrates a database update, not a complete production payment implementation. A real transfer requires atomic debit and credit posting, concurrency controls, idempotency and other business invariants.

OLTP architectures prioritize reliable transaction execution and access to current operational state.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **Common OLTP characteristics**

| Characteristic       | Typical behavior                                     |
| -------------------- | ---------------------------------------------------- |
| Query scope          | Small number of records                              |
| Read/write ratio     | Mixed, frequently write-intensive                    |
| Concurrent users     | Potentially very high                                |
| Response time        | Often milliseconds                                   |
| Data model           | Frequently normalized                                |
| Access pattern       | Primary key, indexed lookups and short range queries |
| Consistency          | Strong transactional requirements                    |
| Historical scope     | Often current and recent business data               |
| Performance priority | Low latency and high transaction throughput          |

## **2.2. What is OLAP?**

**OLAP — Online Analytical Processing** — describes systems designed to analyze data, identify trends and calculate business metrics.

Examples include:

- Daily transaction volume by branch.
- Monthly customer acquisition.
- Historical account balance trends.
- Product profitability.
- Currency exposure.
- Customer segmentation.

```sql
SELECT
    business_date,
    currency,
    COUNT(*) AS transaction_count,
    SUM(amount) AS gross_transaction_value
FROM dbo.Transactions
WHERE status = 'POSTED'
GROUP BY business_date, currency;
```

An analytical query often needs to read many records, perform joins, calculate aggregates and produce relatively small result sets.

### **Common OLAP characteristics**

| Characteristic       | Typical behavior                                     |
| -------------------- | ---------------------------------------------------- |
| Query scope          | Thousands to billions of records                     |
| Read/write ratio     | Commonly read-dominant, with ingestion workloads     |
| Concurrent users     | Analysts, dashboards and scheduled jobs              |
| Response time        | Milliseconds to minutes, depending on complexity     |
| Data model           | Dimensional, denormalized or other analytical models |
| Access pattern       | Scans, aggregations, joins and filters               |
| Consistency          | Consistent snapshots and correct analytical results  |
| Historical scope     | Frequently months or years                           |
| Performance priority | Scan throughput and computation efficiency           |

## **2.3. OLTP versus OLAP — visual comparison**

## **OLTP**

Find and modify a specific account.

## **OLAP**

Aggregate relevant fields across many records.

Conceptual access patterns. OLTP databases may scan data, and analytical databases may support selective lookups.

## **2.4. Important terminology**

| Term                   | Meaning                                                                                  |
| ---------------------- | ---------------------------------------------------------------------------------------- |
| Transaction            | A logical unit of database or business work                                              |
| TPS                    | Transactions per second                                                                  |
| QPS                    | Queries per second                                                                       |
| Rowstore               | Physical representation organized primarily by rows                                      |
| Columnstore            | Physical representation organized primarily by columns                                   |
| Batch processing       | Processing a defined, bounded collection of data                                         |
| Incremental processing | Processing only new or changed data relative to tracked progress                         |
| Streaming              | Processing an ongoing sequence of arriving events                                        |
| Micro-batch            | A small bounded group of events processed within a streaming workload                    |
| Bounded dataset        | A dataset with a defined endpoint                                                        |
| Unbounded dataset      | A logically ongoing dataset without a predetermined endpoint                             |
| Window                 | A defined time interval or other grouping boundary                                       |
| Offset                 | A source-specific position used to track processing progress                             |
| Watermark              | A time-progress threshold used in event-time streaming operations                        |
| State                  | Information retained across processing operations                                        |
| Backpressure           | Mechanisms that regulate ingestion or processing when downstream capacity is constrained |
| HTAP                   | Hybrid Transactional and Analytical Processing                                           |

# **3. Problem statement — Why different processing models exist**

## **3.1. Banking workload comparison**

Consider four banking requirements.

| Requirement                                  | Data processed                            | Required response                    |
| -------------------------------------------- | ----------------------------------------- | ------------------------------------ |
| Authorize a card payment                     | One account, payment and related controls | Immediate                            |
| Calculate daily branch balances              | Millions of transactions                  | Scheduled report deadline            |
| Detect unusual transaction frequency         | Recent event stream                       | Seconds or less, depending on design |
| Recalculate five years of historical metrics | Historical transactions                   | Minutes or hours                     |

Using the same processing architecture for all four workloads is usually inefficient.

### **Example A — Payment processing**

```plaintext
Customer payment request
        ↓
Banking API
        ↓
Validate transaction
        ↓
Check and update operational state
        ↓
Commit
        ↓
Return result
```

The transaction must have an authoritative outcome before the application reports success.

### **Example B — Daily report generation**

```plaintext
Daily transaction snapshot
        ↓
Read and filter millions of records
        ↓
Join customers, accounts and branches
        ↓
Aggregate by reporting grain
        ↓
Reconcile totals
        ↓
Publish report
```

The result depends on processing a large collection of data correctly and completing before the reporting deadline.

### **Example C — Streaming analytics**

```plaintext
Continuously arriving payment events
        ↓
Broker or durable source
        ↓
Streaming processor
        ↓
Maintain recent event state
        ↓
Publish updated risk features or alerts
```

This workload emphasizes freshness, continuous progress and event ordering.

## **3.2. Why not process everything with OLTP?**

Imagine a bank has 500 million historical transactions.

An operational account lookup may need to retrieve a few records:

```sql
SELECT *
FROM dbo.Accounts
WHERE account_id = 1001;
```

An analytical query may need to examine a much larger percentage of transaction history:

```sql
SELECT currency, SUM(amount)
FROM dbo.Transactions
GROUP BY currency;
```

Even if both queries use the same SQL database, their resource requirements are very different.

The account lookup primarily benefits from efficient selective access.

The analytical query primarily benefits from:

- High scan throughput.
- Column elimination.
- Compression.
- Parallel execution.
- Efficient aggregation.
- Sufficient working memory.

Using indexes to accelerate every analytical query creates additional storage and maintenance costs. Conversely, designing every access path around large scans can make selective transactional operations inefficient.

## **3.3. Why not process everything with streaming?**

Streaming introduces additional engineering complexity:

- Durable source progress.
- Checkpoint management.
- Late-arriving data.
- State storage.
- Duplicate handling.
- Backpressure.
- Operational monitoring.
- Long-running workload costs.

If a report only needs to be refreshed every morning, a reliable scheduled batch may be simpler and more economical than an always-running stream.

**The correct choice depends on business latency requirements, data volume and failure semantics—not on whether a technology is considered modern.**

# **4. Architecture and internal mechanisms**

## **4.1. SQL Server OLTP internal architecture**

**Application / T-SQL request**

**Query processor**

Parsing · Binding · Optimization · Execution

**Storage engine**

Pages · Indexes · Buffer pool

**Transaction manager**

Locks · Versions · Log records

**Data files**

MDF / NDF

**Transaction log**

LDF

### **Point lookup execution**

Assume `Accounts` is a disk-based rowstore table with a clustered index on `account_id`.

The database can navigate the index hierarchy to locate the target record.

SQL Server stores disk-based data in pages, typically 8 KiB per page. Efficient index navigation avoids scanning the entire table for a selective lookup.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Key concepts from your database internals training apply directly:

- B+ tree fan-out.
- Buffer pool hit ratio.
- Logical versus physical reads.
- Latches.
- Locking.
- Query plan caching.
- Transaction log flushing.

## **4.2. Transaction execution and ACID**

OLTP systems must maintain business invariants even when concurrent operations and failures occur.

ACID provides four fundamental transaction properties.

| Property    | Meaning                                          | Banking example                                         |
| ----------- | ------------------------------------------------ | ------------------------------------------------------- |
| Atomicity   | All operations commit or none do                 | Debit and credit succeed together                       |
| Consistency | Enforced invariants remain valid                 | Posted monetary entries satisfy constraints             |
| Isolation   | Concurrent transactions observe permitted states | Two transfers must not incorrectly spend the same funds |
| Durability  | Committed results survive covered failures       | A successful payment remains recorded                   |

Consistency also depends on correctly designed application logic and database constraints. A database engine cannot infer every financial invariant automatically.

### **Write-ahead logging**

A simplified SQL Server durable transaction follows this pattern:

\#chatgpt-mermaid-\_r_3gi\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3gi\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3gi\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3gi\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3gi\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3gi\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3gi\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3gi\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3gi\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3gi\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3gi\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3gi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3gi\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3gi\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3gi\_ p{margin:0;}#chatgpt-mermaid-\_r_3gi\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3gi\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3gi\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3gi\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3gi\_ .label text,#chatgpt-mermaid-\_r_3gi\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3gi\_ .node rect,#chatgpt-mermaid-\_r_3gi\_ .node circle,#chatgpt-mermaid-\_r_3gi\_ .node ellipse,#chatgpt-mermaid-\_r_3gi\_ .node polygon,#chatgpt-mermaid-\_r_3gi\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3gi\_ .rough-node .label text,#chatgpt-mermaid-\_r_3gi\_ .node .label text,#chatgpt-mermaid-\_r_3gi\_ .image-shape .label,#chatgpt-mermaid-\_r_3gi\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3gi\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3gi\_ .rough-node .label,#chatgpt-mermaid-\_r_3gi\_ .node .label,#chatgpt-mermaid-\_r_3gi\_ .image-shape .label,#chatgpt-mermaid-\_r_3gi\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3gi\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3gi\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3gi\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3gi\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3gi\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3gi\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3gi\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3gi\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3gi\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3gi\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3gi\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3gi\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3gi\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3gi\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3gi\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3gi\_ .icon-shape,#chatgpt-mermaid-\_r_3gi\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3gi\_ .icon-shape p,#chatgpt-mermaid-\_r_3gi\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3gi\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3gi\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3gi\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3gi\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3gi\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3gi\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3gi\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3gi\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3gi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3gi\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3gi\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3gi\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3gi\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3gi\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3gi\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3gi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3gi\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3gi\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3gi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3gi\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3gi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3gi\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3gi\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3gi\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3gi\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3gi\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3gi\_ .node rect,#chatgpt-mermaid-\_r_3gi\_ .node circle,#chatgpt-mermaid-\_r_3gi\_ .node ellipse,#chatgpt-mermaid-\_r_3gi\_ .node polygon,#chatgpt-mermaid-\_r_3gi\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3gi\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3gi\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3gi\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3gi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3gi\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Begin transactionLocate account pagesModify pages in buffer poolGenerate transaction logrecordsFlush required log records fordurable commitReturn successful commitData filesLater page flush

SQL Server's write-ahead logging protocol requires the corresponding log records to be persisted before modified database pages are written to durable storage.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Notice that committing an ordinary fully durable transaction does not require immediately writing every modified data page to disk. Data page flushing is coordinated separately.

## **4.3. Row-oriented storage**

A row-oriented representation places related column values for a record close together.

Consider four transactions.

| Transaction ID | Branch | Amount | Currency |
| -------------- | ------ | ------ | -------- |
| T001           | B01    | 100    | SGD      |
| T002           | B02    | 150    | USD      |
| T003           | B01    | 200    | SGD      |
| T004           | B03    | 75     | SGD      |

### **Row-oriented physical layout**

T001

B01

100

SGD

T002

B02

150

USD

T003

B01

200

SGD

T004

B03

75

SGD

Illustrative layout: each row's fields are logically grouped together.

This layout is advantageous when an application needs most columns from a specific record.

For example:

```sql
SELECT transaction_id, branch_id, amount, currency
FROM dbo.Transactions
WHERE transaction_id = 'T003';
```

An index can locate the row, and its relevant fields can be retrieved.

## **4.4. Column-oriented storage**

Columnar storage organizes values belonging to the same column into physically grouped structures.

### **Column-oriented physical layout**

Transaction ID

T001

T002

T003

T004

Branch

B01

B02

B01

B03

Amount

Required by query

100

150

200

75

Currency

Required by query

SGD

USD

SGD

SGD

For SUM(amount) GROUP BY currency, the two unneeded business columns need not be read from an efficient columnar layout.

A columnar design offers several important advantages:

- Read only relevant columns.
- Compress values with similar data types and distributions.
- Skip eligible data regions using metadata.
- Efficiently process groups of values together.
- Reduce memory and storage bandwidth consumption.

SQL Server columnstore indexes and Parquet both use columnar principles, but their physical formats, transaction models and maintenance mechanisms are different.

## **4.5. SQL Server columnstore internal architecture**

A simplified clustered columnstore contains rowgroups, with each compressed rowgroup storing separate column segments.

### **Clustered columnstore index**

**Compressed rowgroup 1**

Column segments

Date

Branch

Amount

Currency

**Compressed rowgroup 2**

Column segments

Date

Branch

Amount

Currency

**Delta store and delete tracking**

Supports changes to the compressed representation.

The terminology is important:

| Component            | Responsibility                                                                         |
| -------------------- | -------------------------------------------------------------------------------------- |
| Rowgroup             | Group of rows processed into columnar storage                                          |
| Column segment       | Physical representation of one column within a rowgroup                                |
| Delta store          | Rowstore structures used for certain incoming modifications                            |
| Tuple mover          | Background processing that helps convert eligible delta rowgroups into compressed form |
| Segment metadata     | Information that can help eliminate unnecessary reads                                  |
| Deleted-row tracking | Tracks rows that have been logically deleted from compressed storage                   |

SQL Server columnstore supports analytical workloads as well as operational analytics scenarios.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



**SQL Server's columnstore delta store is unrelated to Delta Lake.**

The similar name is coincidental:

- Delta store is part of SQL Server's columnstore storage architecture.
- Delta Lake is a transactional table format and storage-management technology for lakehouse data.

## **4.6. Row mode versus batch mode execution**

Storage layout and execution mode are separate concepts.

### **Row mode execution**

```plaintext
Read row 1 → Filter → Transform → Aggregate
Read row 2 → Filter → Transform → Aggregate
Read row 3 → Filter → Transform → Aggregate
...
```

Individual rows are passed through execution operators according to the engine's implementation.

### **Batch mode execution**

```plaintext
Read a group of values
        ↓
Evaluate predicates for the group
        ↓
Transform qualifying values
        ↓
Update aggregation state
```

**Row-at-a-time illustration**

**Batch/vector-oriented illustration**

Batch-oriented operators can reduce per-row dispatch overhead and make better use of modern processors.

SQL Server can use batch mode with columnstore and, for eligible queries on supported versions, with rowstore as well.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



There are three different uses of the word *batch* that we must not confuse:

| Concept                           | Meaning                                           |
| --------------------------------- | ------------------------------------------------- |
| SQL Server batch mode             | A query operator execution technique              |
| Data engineering batch processing | Processing a bounded dataset                      |
| Streaming micro-batch             | Processing a bounded portion of an ongoing stream |

A scheduled batch job can use row-mode operators. A streaming micro-batch can use vectorized operators.

## **4.7. Apache Spark distributed processing architecture**

Apache Spark approaches large-scale computation using distributed execution.

**Spark driver**

Construct plans · Coordinate jobs · Schedule work

Executor 1

Task 1

Task 2

Task 3

Task 4

Partitions

Executor 2

Task 1

Task 2

Task 3

Task 4

Partitions

Executor 3

Task 1

Task 2

Task 3

Task 4

Partitions

**Delta / Parquet in cloud storage**

Conceptual classic Spark architecture. Managed and serverless implementations abstract many infrastructure details.

### **Main components**

| Component   | Responsibility                                         |
| ----------- | ------------------------------------------------------ |
| Driver      | Coordinates the application and plans execution        |
| Executor    | Runs computations assigned to it                       |
| Worker node | Provides resources for executor processes              |
| Partition   | Logical subset of a distributed dataset                |
| Task        | Unit of work scheduled against a partition             |
| Stage       | Group of tasks with compatible dependency requirements |
| Job         | Execution initiated by operations that require results |

Apache Spark coordinates work through driver and executor processes, distributing tasks across available resources.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://spark.apache.org\&sz=32)

Spark 4.2.0 Documentation



### **Example: Distributed aggregation**

```python
from pyspark.sql import functions as F

result = (
    transactions
    .filter(F.col("status") == "POSTED")
    .groupBy("currency")
    .agg(F.sum("amount").alias("gross_amount"))
)
```

Conceptually, Spark can perform:

1. Parallel file or partition reads.
2. Local filtering.
3. Partial aggregation.
4. Redistribution of intermediate records where needed.
5. Final aggregation.

The resulting calculation resembles SQL Server's parallel aggregation capabilities, but Spark can distribute computation across processes and machines.

## **4.8. SQL Server parallel execution versus Spark distributed execution**

| Dimension              | SQL Server                                | Apache Spark                                                            |
| ---------------------- | ----------------------------------------- | ----------------------------------------------------------------------- |
| Query planning         | SQL Server optimizer                      | Catalyst and Spark SQL planning                                         |
| Execution resources    | SQL Server instance and scheduled workers | Driver and executors                                                    |
| Parallel data movement | Exchange operators                        | Exchange and shuffle                                                    |
| Join strategies        | Nested loops, hash, merge                 | Broadcast hash, sort-merge, shuffled hash and other eligible strategies |
| Runtime adaptation     | Engine-specific adaptive features         | Adaptive Query Execution                                                |
| Main storage context   | Database pages and table structures       | Files, partitions and supported table formats                           |
| Diagnostics            | Actual plans, STATISTICS IO/TIME, DMVs    | Explain plans, Spark UI or platform query profiles                      |

Your SQL Server knowledge gives you a strong foundation for Spark, particularly in query execution, join algorithms, partitioning and resource management.

However, the distributed environment introduces additional costs that you will need to reason about, especially network traffic, shuffle, partition skew and task scheduling.

# **5. Detailed technical concepts**

## **5.1. Quantifying the difference between rowstore and columnstore**

Assume our bank has a historical transaction table with:

| Parameter                          | Assumption    |
| ---------------------------------- | ------------- |
| Number of records                  | 1,000,000,000 |
| Average logical row width          | 200 bytes     |
| Required analytical columns        | Two columns   |
| Combined width of required columns | 16 bytes      |

An uncompressed full-row scan would conceptually process:

\\[ V\_{\text{row}}=10^9\times200 \\]

\\[ V\_{\text{row}}=200\text{ GB} \\]

An ideal column-pruned scan would process:

\\[ V\_{\text{column}}=10^9\times16=16\text{ GB} \\]

### **Illustrative scan volume**

Full-row scan

**200 GB**

Column-pruned scan

**16 GB**

Scan volume reduction

# **92%**

Theoretical volume ratio

# **12.5×**

Uncompressed logical-byte model. It excludes indexes, metadata, compression, caching, row-group pruning and execution overhead.

The analytical query reads far less data when irrelevant columns can be eliminated.

In reality, a covering SQL Server rowstore index might also avoid reading the full base rows. Therefore, this example compares a simplified full-row scan with column-pruned access rather than claiming that columnstore always outperforms rowstore.

### **Interactive scan-volume calculator**

Number of rows (millions)

1,000M

Logical row width

200 bytes

Required column width

16 bytes

Assumed column compression

3×

Aggregate effective read bandwidth

800 MB/s

Uncompressed full-row volume

# **200.00 GB**

Compressed selected-column volume

# **5.33 GB**

Ideal full-row read time

# **250.0 s**

Ideal selected-column read time

# **6.7 s**

Educational model using decimal GB and MB. Not a measured SQL Server or Spark benchmark. Compression is assumed only for the selected-column path.

## **5.2. Bounded versus unbounded datasets**

This distinction is fundamental to distributed data processing.

### **Bounded dataset**

A bounded dataset has a defined logical endpoint.

Examples:

- A CSV file containing yesterday's transactions.
- A database snapshot at midnight.
- All transactions between January 1 and January 31.
- A finite collection of Parquet files.

The processor knows which body of data it needs to complete.

### **Unbounded dataset**

An unbounded dataset represents an ongoing sequence of data arrivals.

Examples:

- Payment events continuously arriving from Kafka.
- ATM telemetry.
- Application logs.
- Files arriving throughout the day.
- Database change events.

**Bounded dataset**

**Unbounded dataset**

An important nuance: an unbounded source can still be processed in bounded portions.

For example, a streaming application can process events received from midnight through 9:00 AM, stop, and resume from its saved progress at 10:00 AM.

## **5.3. Full batch processing**

Full batch processing reads the entire selected dataset for each execution.

\#chatgpt-mermaid-\_r_3ni\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3ni\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ni\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ni\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3ni\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ni\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3ni\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3ni\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3ni\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3ni\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3ni\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3ni\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ni\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ni\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3ni\_ p{margin:0;}#chatgpt-mermaid-\_r_3ni\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ni\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ni\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ni\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3ni\_ .label text,#chatgpt-mermaid-\_r_3ni\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ni\_ .node rect,#chatgpt-mermaid-\_r_3ni\_ .node circle,#chatgpt-mermaid-\_r_3ni\_ .node ellipse,#chatgpt-mermaid-\_r_3ni\_ .node polygon,#chatgpt-mermaid-\_r_3ni\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3ni\_ .rough-node .label text,#chatgpt-mermaid-\_r_3ni\_ .node .label text,#chatgpt-mermaid-\_r_3ni\_ .image-shape .label,#chatgpt-mermaid-\_r_3ni\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3ni\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3ni\_ .rough-node .label,#chatgpt-mermaid-\_r_3ni\_ .node .label,#chatgpt-mermaid-\_r_3ni\_ .image-shape .label,#chatgpt-mermaid-\_r_3ni\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3ni\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3ni\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ni\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ni\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3ni\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3ni\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3ni\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3ni\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3ni\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3ni\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3ni\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ni\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ni\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3ni\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ni\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3ni\_ .icon-shape,#chatgpt-mermaid-\_r_3ni\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3ni\_ .icon-shape p,#chatgpt-mermaid-\_r_3ni\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3ni\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3ni\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3ni\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3ni\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3ni\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3ni\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3ni\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3ni\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3ni\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ni\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3ni\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3ni\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3ni\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ni\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3ni\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3ni\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ni\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3ni\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3ni\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ni\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3ni\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ni\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3ni\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3ni\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3ni\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3ni\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3ni\_ .node rect,#chatgpt-mermaid-\_r_3ni\_ .node circle,#chatgpt-mermaid-\_r_3ni\_ .node ellipse,#chatgpt-mermaid-\_r_3ni\_ .node polygon,#chatgpt-mermaid-\_r_3ni\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3ni\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3ni\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3ni\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3ni\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ni\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Complete datasetRead all relevant recordsTransformRebuild analytical output

### **Example**

Every midnight:

```sql
SELECT
    business_date,
    currency,
    COUNT(*) AS transaction_count,
    SUM(amount) AS gross_amount
FROM silver_transactions
WHERE status = 'POSTED'
GROUP BY business_date, currency;
```

The resulting report can be recomputed from the source.

### **Advantages**

- Relatively simple recovery.
- Easy to reason about deterministic recomputation.
- No complex streaming state.
- Useful for historical backfills and reconciliation.
- Can correct previously generated results by rebuilding them.

### **Disadvantages**

- Repeatedly processes existing records.
- Can create substantial scan and compute costs.
- Historical data growth increases processing demand.
- Freshness depends on scheduling frequency.
- Rebuilding outputs can create publication-consistency challenges.

A batch job does not necessarily read *all* historical data. It may process a specific bounded date range. Full reload means re-reading the complete dataset within its chosen scope.

## **5.4. Incremental batch processing**

Incremental processing uses saved progress to identify relevant new or changed data.

Suppose the bank initially loads 100 million transactions and receives 500,000 additional records each day.

Initial load

100,000,000

Day 1 incremental load

500,000

Day 2 incremental load

500,000

Conceptual representation; incremental portions are enlarged for readability and are not drawn to record-count scale.

Previously processed

New input

An incremental pipeline typically needs:

1. A source identity or change sequence.
2. A saved processing boundary.
3. A way to identify inserts, updates and deletes where applicable.
4. Idempotent target operations.
5. Recovery and reconciliation procedures.

### **Fundamental incremental processing pattern**

```plaintext
Read last successful source position
        ↓
Identify current source boundary
        ↓
Read new or changed records
        ↓
Transform and validate
        ↓
Commit target updates
        ↓
Record successful progress
```

The last two steps should be coordinated so that failure and recovery do not create duplicate business effects.

## **5.5. Streaming processing**

Streaming processes a sequence of arriving events rather than waiting for a final complete dataset.

In Apache Spark Structured Streaming, an incoming stream can be modeled conceptually as an input table that continues receiving rows. Queries update their results incrementally.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://spark.apache.org\&sz=32)

Spark 4.3.0 Documentation



Event source

E01

E02

E03

E04

E05

E06

E07

**Streaming processor**

Filter · Enrich · Group · Aggregate · Deduplicate

**Durable output**

Delta table or another supported sink

**State and progress**

Checkpoint and state store where required

### **Stateless processing**

A stateless transformation can process a record without retaining earlier observations.

Example:

```python
valid_events = events.filter("amount > 0")
```

The classification of an individual event depends only on its fields.

### **Stateful processing**

A stateful transformation needs information from earlier events.

Example:

> Count the number of posted transactions per account during the previous five-minute event-time window.

The processor must retain enough state to update the result as new events arrive.

| Operation                          | State typically required? |
| ---------------------------------- | ------------------------- |
| Filtering individual events        | No                        |
| Casting a field                    | No                        |
| Selecting columns                  | No                        |
| Running aggregation across batches | Yes                       |
| Windowed aggregation               | Yes                       |
| Streaming deduplication            | Yes                       |
| Stream-to-stream join              | Yes                       |

## **5.6. Micro-batch processing**

Structured Streaming normally uses a micro-batch execution model.

Instead of processing every record as an independent distributed job, it groups available records into successive bounded execution units.

A trigger may define when the processing engine checks available data.

The number of records per micro-batch can depend on:

- Arrival rate.
- Trigger interval.
- Source limits.
- Available resources.
- Rate-control settings.
- Previous processing duration.

A ten-second trigger does not guarantee that every micro-batch completes within ten seconds.

If processing takes longer than the desired interval, subsequent work may start late and backlog may accumulate.

## **5.7. Event time, ingestion time and processing time**

Streaming systems deal with several notions of time.

| Time             | Meaning                                                                       |
| ---------------- | ----------------------------------------------------------------------------- |
| Event time       | When the business event occurred                                              |
| Posted time      | When the source considers the transaction posted, under its business contract |
| Ingestion time   | When the platform received or recorded the event                              |
| Processing time  | When the processing engine handled the event                                  |
| Publication time | When the analytical result became available                                   |

Consider a transaction created at 10:00:05.

End-to-end freshness delay for this event

## **40 sec**

### **Why event time matters**

Suppose two events arrive at the platform in the following order:

| Event | Business event time | Arrival time |
| ----- | ------------------- | ------------ |
| T002  | 10:02:00            | 10:02:05     |
| T001  | 10:01:00            | 10:03:00     |

T001 occurred first but arrived second.

If you group transactions by arrival time, the analytical result may differ from grouping transactions by business event time.

In banking, we often need additional distinctions between:

- Transaction initiation.
- Authorization.
- Posting.
- Settlement.
- Reporting business date.

They should not be treated as interchangeable timestamps.

## **5.8. Streaming windows**

A window groups events according to a defined time interval.

### **Tumbling windows**

Non-overlapping intervals:

Five-minute windows without overlap. Each event belongs to one window.

### **Sliding windows**

Overlapping intervals:

Three-minute windows advancing each minute. An event can contribute to multiple windows intentionally.

### **Session windows**

Session windows group related events separated by less than a defined inactivity gap.

For example:

- Group mobile banking events belonging to one customer activity session.
- End the session after an inactivity period under the chosen session model.

Window selection determines analytical meaning.

Do not sum overlapping sliding-window aggregates as though they are disjoint measurements; events may be counted more than once.

## **5.9. Watermarks and late-arriving data**

A processor cannot necessarily retain every historical window in memory forever.

It needs a policy for how long to keep state available for late events.

A simplified event-time watermark calculation is:

\\[ W=\max(\text{observed event time})-\Delta \\]

Where:

- \\(W\\) is the conceptual watermark.
- \\(\Delta\\) is the configured lateness allowance.

Assume:

- Maximum observed event time is 10:20.
- Configured lateness allowance is five minutes.

The conceptual watermark is 10:15.

### **Explore event-time watermarks**

Latest observed event time

**10:20**

Configured lateness allowance

**5 min**

Incoming event time

**10:17**

Conceptual watermark

## **10:15**

Within configured event-time allowance

Illustrative single-stream model. Spark's actual watermark advancement, state eviction and handling of very late records depend on the query, operator, trigger and output mode.

In Spark, watermarks help bound state and determine when eligible windows can be considered final. Events beyond the allowed lateness are not promised to be processed; they are not necessarily dropped immediately simply because the conceptual formula suggests so.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



A watermark is not:

- A transaction commit timestamp.
- An ingestion offset.
- An exact wall-clock timer.
- A guarantee that no older event will ever arrive.
- Permission to permanently discard financial source records.

For authoritative financial analytics, a suitable late-data correction or reconciliation strategy is required even when streaming dashboards use bounded state.

## **5.10. Checkpoints and source offsets**

Consider three consecutive micro-batches from an event source partition.

| Micro-batch | Illustrative offset range | Next offset |
| ----------- | ------------------------- | ----------- |
| 1           | 0–99                      | 100         |
| 2           | 100–199                   | 200         |
| 3           | 200–299                   | 300         |

The processing engine needs to identify its progress so that it can resume correctly after failure.

Batch 1

0–99

Process source records

**100**

Progress

Batch 2

100–199

Process source records

**200**

Progress

Batch 3

200–299

Process source records

**300**

Progress

An actual Kafka offset is partition-specific; streaming progress may be a vector of offsets rather than a single number.

### **Spark checkpoint responsibilities**

Depending on the query, a checkpoint may retain:

- Source offset logs.
- Batch commit information.
- Query identity and associated metadata.
- Intermediate state for stateful processing.

A Spark streaming checkpoint and a Delta table transaction log are distinct mechanisms.

| Mechanism                  | Purpose                                        |
| -------------------------- | ---------------------------------------------- |
| SQL Server transaction log | Transactional database recovery and durability |
| Delta transaction log      | Versioned table commits and snapshots          |
| Streaming checkpoint       | Streaming query progress and state recovery    |
| Event broker offset        | Position within an event-source partition      |

We will study these mechanisms separately throughout the roadmap.

## **5.11. Delivery and processing guarantees**

Distributed systems can experience failures after an operation succeeds but before acknowledgment reaches the caller.

Consider this failure sequence:

Read event T001

Write SGD 100 to destination

Process fails before recording progress

Restart and replay T001

Non-idempotent append

# **SGD 200**

Correct replay-safe effect

# **SGD 100**

| Guarantee            | Meaning                                                             | Possible consequence                             |
| -------------------- | ------------------------------------------------------------------- | ------------------------------------------------ |
| At-most-once         | Event is handled zero or one time                                   | Data loss is possible                            |
| At-least-once        | Event processing is retried as required under the guarantee         | Duplicate processing is possible                 |
| Exactly-once effects | A logical event has one committed effect within the stated boundary | Requires coordinated progress and sink semantics |

Structured Streaming's exactly-once design depends on replayable sources and appropriate sink behavior. An arbitrary external API call made inside a streaming transformation does not automatically acquire exactly-once semantics.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://spark.apache.org\&sz=32)

Spark 4.3.0 Documentation



A production design must explicitly identify the boundary of any guarantee.

For example:

- File ingestion exactly once.
- Stream offset processing exactly once.
- Delta sink commit exactly once.
- Business transaction applied exactly once.

These claims are related, but they are not identical.

## **5.12. Output modes**

Structured Streaming supports different ways of publishing a result table.

| Mode     | Conceptual behavior                                       |
| -------- | --------------------------------------------------------- |
| Append   | Publish newly available result records                    |
| Update   | Publish result records changed since the previous trigger |
| Complete | Publish the entire current result table                   |

Suppose a transaction aggregation initially produces:

| Account | Count |
| ------- | ----- |
| A001    | 2     |
| A002    | 1     |

One more event for A001 arrives.

The updated result is:

| Account | Count |
| ------- | ----- |
| A001    | 3     |
| A002    | 1     |

- Update-style output can publish the changed A001 result.
- Complete-style output can publish both current results.
- Append-style output requires semantics where newly published rows do not subsequently need to be changed, such as eligible finalized windows.

Not every output mode is supported by every source, query or sink. Always verify compatibility.

## **5.13. Structured Streaming triggers in Databricks**

| Trigger or processing mode    | Purpose                                                        |
| ----------------------------- | -------------------------------------------------------------- |
| `availableNow=True`           | Process available new data and terminate                       |
| `processingTime="10 seconds"` | Recurring time-based micro-batches where supported             |
| `once=True`                   | Older one-trigger processing pattern; deprecated in Databricks |
| Continuous Lakeflow pipeline  | Keep an eligible pipeline processing continuously              |
| Real-time processing mode     | Supported specialized low-latency workloads                    |

**Databricks Free Edition consideration:** current Databricks serverless notebook and job compute requires a supported streaming trigger. Use `availableNow=True` for our notebook-based incremental labs; ordinary processing-time and continuous Spark triggers are not supported there. These restrictions differ from eligible Lakeflow pipeline processing modes.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+2



Example:

```python
query = (
    streaming_df.writeStream
    .format("delta")
    .option("checkpointLocation", checkpoint_path)
    .trigger(availableNow=True)
    .toTable("banking_dev.bronze.transactions")
)

query.awaitTermination()
```

This illustrative code requires an existing compatible source, writable target catalog/schema and durable checkpoint location. An executable version is provided later in the lesson.

The key advantage of `AvailableNow` is that it lets you use streaming APIs and tracked incremental progress within a finite execution run.

## **5.14. Lambda architecture**

Lambda architecture separates historical batch computation from a low-latency processing path.

\#chatgpt-mermaid-\_r_3rh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3rh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3rh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3rh\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3rh\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3rh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3rh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3rh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3rh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3rh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3rh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3rh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3rh\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3rh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3rh\_ p{margin:0;}#chatgpt-mermaid-\_r_3rh\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3rh\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3rh\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3rh\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3rh\_ .label text,#chatgpt-mermaid-\_r_3rh\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3rh\_ .node rect,#chatgpt-mermaid-\_r_3rh\_ .node circle,#chatgpt-mermaid-\_r_3rh\_ .node ellipse,#chatgpt-mermaid-\_r_3rh\_ .node polygon,#chatgpt-mermaid-\_r_3rh\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3rh\_ .rough-node .label text,#chatgpt-mermaid-\_r_3rh\_ .node .label text,#chatgpt-mermaid-\_r_3rh\_ .image-shape .label,#chatgpt-mermaid-\_r_3rh\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3rh\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3rh\_ .rough-node .label,#chatgpt-mermaid-\_r_3rh\_ .node .label,#chatgpt-mermaid-\_r_3rh\_ .image-shape .label,#chatgpt-mermaid-\_r_3rh\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3rh\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3rh\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3rh\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3rh\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3rh\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3rh\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3rh\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3rh\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3rh\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3rh\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3rh\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3rh\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3rh\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3rh\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3rh\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3rh\_ .icon-shape,#chatgpt-mermaid-\_r_3rh\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3rh\_ .icon-shape p,#chatgpt-mermaid-\_r_3rh\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3rh\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3rh\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3rh\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3rh\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3rh\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3rh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3rh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3rh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3rh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3rh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3rh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3rh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rh\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3rh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3rh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3rh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3rh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3rh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rh\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3rh\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3rh\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3rh\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3rh\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3rh\_ .node rect,#chatgpt-mermaid-\_r_3rh\_ .node circle,#chatgpt-mermaid-\_r_3rh\_ .node ellipse,#chatgpt-mermaid-\_r_3rh\_ .node polygon,#chatgpt-mermaid-\_r_3rh\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3rh\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3rh\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3rh\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3rh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3rh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Durable source eventsBatch pathSpeed pathHistorical resultsRecent resultsServing layerConsumers

### **Benefits**

- Historical results can be recomputed.
- Recent events can be made available quickly.
- Batch and speed paths can be optimized separately.

### **Challenges**

- Duplicate transformation logic.
- Result discrepancies.
- Complex serving-layer merging.
- Overlap and double-counting risks.
- Additional operational resources.

## **5.15. Kappa architecture**

Kappa architecture emphasizes one stream-oriented transformation path, using retained events for replay when necessary.

\#chatgpt-mermaid-\_r_3ri\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3ri\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ri\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ri\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3ri\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ri\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3ri\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3ri\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3ri\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3ri\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3ri\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3ri\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ri\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ri\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3ri\_ p{margin:0;}#chatgpt-mermaid-\_r_3ri\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ri\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ri\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ri\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3ri\_ .label text,#chatgpt-mermaid-\_r_3ri\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ri\_ .node rect,#chatgpt-mermaid-\_r_3ri\_ .node circle,#chatgpt-mermaid-\_r_3ri\_ .node ellipse,#chatgpt-mermaid-\_r_3ri\_ .node polygon,#chatgpt-mermaid-\_r_3ri\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3ri\_ .rough-node .label text,#chatgpt-mermaid-\_r_3ri\_ .node .label text,#chatgpt-mermaid-\_r_3ri\_ .image-shape .label,#chatgpt-mermaid-\_r_3ri\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3ri\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3ri\_ .rough-node .label,#chatgpt-mermaid-\_r_3ri\_ .node .label,#chatgpt-mermaid-\_r_3ri\_ .image-shape .label,#chatgpt-mermaid-\_r_3ri\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3ri\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3ri\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ri\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ri\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3ri\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3ri\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3ri\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3ri\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3ri\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3ri\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3ri\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ri\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ri\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3ri\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ri\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3ri\_ .icon-shape,#chatgpt-mermaid-\_r_3ri\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3ri\_ .icon-shape p,#chatgpt-mermaid-\_r_3ri\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3ri\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3ri\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3ri\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3ri\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3ri\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3ri\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3ri\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3ri\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3ri\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ri\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3ri\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3ri\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3ri\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ri\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3ri\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3ri\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ri\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3ri\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3ri\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ri\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3ri\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ri\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3ri\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3ri\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3ri\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3ri\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3ri\_ .node rect,#chatgpt-mermaid-\_r_3ri\_ .node circle,#chatgpt-mermaid-\_r_3ri\_ .node ellipse,#chatgpt-mermaid-\_r_3ri\_ .node polygon,#chatgpt-mermaid-\_r_3ri\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3ri\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3ri\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3ri\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3ri\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ri\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Durable event historyStream processorMaterialized state and resultsConsumersHistorical replay

### **Benefits**

- Less duplicated processing logic.
- A unified model for new and replayed data.
- Potentially simpler handling of continuous updates.

### **Challenges**

- Requires sufficient event retention or accessible historical sources.
- Replay can be expensive.
- Stateful processing can be complex.
- Historical rebuilds may need additional isolated processing capacity.

Both architectures are useful design patterns. Modern systems may combine batch and streaming technologies without strictly conforming to either pattern.

# **6. Implementation examples and worked engineering calculations**

## **6.1. A transactional SQL Server operation**

To understand the difference between OLTP and OLAP, consider a simplified transfer between two accounts.

```sql
BEGIN TRANSACTION;

UPDATE dbo.Accounts
SET balance = balance - 100.0000
WHERE account_id = 'A001'
  AND balance >= 100.0000;

IF @@ROWCOUNT <> 1
BEGIN
    ROLLBACK TRANSACTION;
    THROW 50001, 'Insufficient funds or invalid account', 1;
END;

UPDATE dbo.Accounts
SET balance = balance + 100.0000
WHERE account_id = 'A002';

IF @@ROWCOUNT <> 1
BEGIN
    ROLLBACK TRANSACTION;
    THROW 50002, 'Destination account not found', 1;
END;

COMMIT TRANSACTION;
```

This is a conceptual T-SQL teaching example, not production transfer code. Production systems require robust exception handling, currency validation, ledger entries, transfer identities, authorization, lock-ordering strategies, reconciliation and additional business controls.

Its architectural significance is that the transaction must commit as one logical unit.

\#chatgpt-mermaid-\_r_3s7\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3s7\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3s7\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3s7\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3s7\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3s7\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3s7\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3s7\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3s7\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3s7\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3s7\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3s7\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3s7\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3s7\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3s7\_ p{margin:0;}#chatgpt-mermaid-\_r_3s7\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3s7\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3s7\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3s7\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3s7\_ .label text,#chatgpt-mermaid-\_r_3s7\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3s7\_ .node rect,#chatgpt-mermaid-\_r_3s7\_ .node circle,#chatgpt-mermaid-\_r_3s7\_ .node ellipse,#chatgpt-mermaid-\_r_3s7\_ .node polygon,#chatgpt-mermaid-\_r_3s7\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3s7\_ .rough-node .label text,#chatgpt-mermaid-\_r_3s7\_ .node .label text,#chatgpt-mermaid-\_r_3s7\_ .image-shape .label,#chatgpt-mermaid-\_r_3s7\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3s7\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3s7\_ .rough-node .label,#chatgpt-mermaid-\_r_3s7\_ .node .label,#chatgpt-mermaid-\_r_3s7\_ .image-shape .label,#chatgpt-mermaid-\_r_3s7\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3s7\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3s7\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3s7\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3s7\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3s7\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3s7\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3s7\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3s7\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3s7\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3s7\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3s7\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3s7\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3s7\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3s7\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3s7\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3s7\_ .icon-shape,#chatgpt-mermaid-\_r_3s7\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3s7\_ .icon-shape p,#chatgpt-mermaid-\_r_3s7\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3s7\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3s7\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3s7\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3s7\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3s7\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3s7\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3s7\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3s7\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3s7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s7\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3s7\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3s7\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3s7\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s7\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3s7\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3s7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s7\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3s7\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3s7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s7\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3s7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s7\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3s7\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3s7\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3s7\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3s7\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3s7\_ .node rect,#chatgpt-mermaid-\_r_3s7\_ .node circle,#chatgpt-mermaid-\_r_3s7\_ .node ellipse,#chatgpt-mermaid-\_r_3s7\_ .node polygon,#chatgpt-mermaid-\_r_3s7\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3s7\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3s7\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3s7\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3s7\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3s7\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Begin transactionDebit A001Debit successful?RollbackCredit A002Credit successful?CommitNoYesNoYes

This is not the type of workload we should implement as an ordinary distributed analytical Spark job.

## **6.2. Analytical SQL Server processing**

Now consider the reporting counterpart.

```sql
SELECT
    CAST(posted_at AS DATE) AS business_date,
    currency,
    COUNT_BIG(*) AS transaction_count,
    SUM(CASE
        WHEN direction = 'CREDIT' THEN amount
        WHEN direction = 'DEBIT' THEN -amount
    END) AS net_movement
FROM dbo.Transactions
WHERE status = 'POSTED'
GROUP BY
    CAST(posted_at AS DATE),
    currency;
```

This simplified example assumes that `posted_at` is already represented in the desired business time zone. In our actual capstone, UTC timestamps must be mapped explicitly to the Singapore reporting date.

The logical processing might involve:

```plaintext
Table/index scan
       ↓
Filter posted transactions
       ↓
Calculate business date and signed amount
       ↓
Group by business date and currency
       ↓
Produce analytical output
```

The physical plan may use:

- Index scans or seeks.
- Columnstore scans.
- Hash or stream aggregation.
- Parallel execution.
- Exchange operators.
- Batch-mode execution.

The optimizer chooses a physical implementation according to available statistics, access paths, configuration and costing.

## **6.3. Equivalent Spark SQL implementation**

In Databricks or Apache Spark, the equivalent analytical logic could be:

```sql
SELECT
    TO_DATE(
        FROM_UTC_TIMESTAMP(
            posted_at,
            'Asia/Singapore'
        )
    ) AS business_date,
    currency,
    COUNT(*) AS transaction_count,
    SUM(
        CASE
            WHEN direction = 'CREDIT' THEN amount
            WHEN direction = 'DEBIT' THEN -amount
        END
    ) AS net_movement
FROM banking_dev.silver.transactions
WHERE status = 'POSTED'
GROUP BY
    TO_DATE(
        FROM_UTC_TIMESTAMP(
            posted_at,
            'Asia/Singapore'
        )
    ),
    currency;
```

For this example, assume the Spark session time zone is UTC, `posted_at` is a timestamp representing a UTC instant, and the table follows our validated transaction contract.

The essential relational logic is the same. However, Apache Spark may divide the scan, filter and aggregation across multiple execution partitions.

## **6.4. Equivalent PySpark implementation**

```python
from pyspark.sql import functions as F

gold = (
    transactions
    .filter(F.col("status") == "POSTED")
    .withColumn(
        "business_date",
        F.to_date(
            F.from_utc_timestamp(
                F.col("posted_at"),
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
    .groupBy("business_date", "currency")
    .agg(
        F.count("*").alias("transaction_count"),
        F.sum("signed_amount").alias("net_movement")
    )
)
```

Use:

```python
gold.explain("formatted")
```

to examine the physical execution plan available in your environment.

An illustrative plan may contain:

```plaintext
HashAggregate
  Exchange hashpartitioning
    HashAggregate (partial)
      Project
        Filter
          Scan
```

Reading from the bottom upward:

1. Read input records.
2. Filter.
3. Compute derived values.
4. Aggregate each partition locally.
5. Shuffle intermediate results by grouping key.
6. Perform the final aggregation.

The exact operators, partition counts and execution behavior depend on the runtime, statistics and optimizer. Adaptive Query Execution may revise eligible physical decisions using runtime information.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://spark.apache.org\&sz=32)

Spark 4.3.0 Documentation



## **6.5. Worked calculation — Daily data volume**

Assume the bank receives:

- 2,000 events per second on average.
- 750 bytes per event before compression.
- Continuous arrivals for 24 hours.

Number of daily events:

\\[ N=2{,}000\times60\times60\times24 \\]

\\[ N=172{,}800{,}000 \\]

Daily raw volume:

\\[ V=N\times750 \\]

\\[ V=129.6\text{ GB/day} \\]

Annual raw volume, assuming a constant rate for 365 days:

\\[ 129.6\times365=47{,}304\text{ GB} \\]

Approximately 47.3 TB before compression and additional storage copies.

Average arrival rate

# **2,000/s**

Daily events

# **172.8M**

Raw daily volume

# **129.6 GB**

Raw annual volume

# **47.3 TB**

This calculation excludes:

- Data compression.
- Bronze/Silver/Gold representations.
- Transaction metadata.
- Backups and replicas.
- Streaming checkpoints.
- Temporary shuffle data.
- Historical versions.
- Quarantine data.

A production capacity estimate must model those components separately.

## **6.6. Worked calculation — Micro-batch execution capacity**

Suppose:

- Input rate: 2,000 records/second.
- Trigger interval: 10 seconds.
- Processing capacity: 5,000 records/second.
- Fixed per-batch overhead: 2 seconds.

The number of records arriving during an interval is:

\\[ N_b=\lambda T \\]

\\[ N_b=2{,}000\times10=20{,}000 \\]

Estimated processing time:

\\[ D=O+\frac{N_b}{\mu} \\]

\\[ D=2+\frac{20{,}000}{5{,}000}=6\text{ seconds} \\]

The workload can theoretically complete within the desired interval, leaving four seconds of headroom.

### **10-second micro-batch interval**

0 sec2 sec6 sec10 sec

Overhead

Processing

4s headroom

Illustrative constant-rate model; actual Spark execution includes variable source, shuffle, state and sink costs.

### **Interactive micro-batch calculator**

Incoming records/sec

2,000

Desired batch interval

**10 sec**

Processing capacity/sec

5,000

Fixed overhead per batch

**2.0 sec**

Records per interval

# **20,000**

Estimated duration

# **6.00s**

Maximum modeled sustained input at this interval

## **4,000/s**

Interval consumed

# **60.0%**

Fits interval in this model

The effective capacity must account for overhead. For a fixed interval and the stated simplified model:

\\[ \lambda\_{\max}=\mu\left(1-\frac{O}{T}\right) \\]

With a 10-second interval, two seconds of overhead and 5,000 records/second variable processing capacity:

\\[ \lambda\_{\max}=5{,}000(1-0.2)=4{,}000 \\]

This is why sizing a workload using only the nominal records-per-second processing capacity can be misleading.

## **6.7. Worked calculation — Backlog accumulation and recovery**

Suppose transaction arrivals temporarily increase to 6,000 records/second.

The pipeline can sustain 4,500 records/second, including its operating overhead.

Peak lasts ten minutes.

Backlog accumulated:

\\[ B=(6{,}000-4{,}500)\times600 \\]

\\[ B=900{,}000\text{ records} \\]

After the peak, arrivals return to 2,000 records/second.

The remaining capacity for clearing the backlog is:

\\[ 4{,}500-2{,}000=2{,}500 \\]

Recovery time:

\\[ T\_{\text{recovery}}=\frac{900{,}000}{2{,}500}=360\text{ seconds} \\]

The backlog clears six minutes after normal traffic resumes, assuming constant capacity and no further disruptions.

### **Backlog growth and recovery**

0250K500K750K1M024681012141618

Peak backlog

# **900,000**

Time to clear after peak

# **6 min**

Deterministic worked example, not an observed production workload.

This is an important data engineering and reliability concept.

A pipeline can eventually catch up while still missing its freshness objective during and after the peak.

# **7. Architecture diagrams and execution flows**

## **7.1. End-to-end OLTP and analytical platform**

\#chatgpt-mermaid-\_r_3ul\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3ul\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ul\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ul\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3ul\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ul\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3ul\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3ul\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3ul\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3ul\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3ul\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3ul\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ul\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ul\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3ul\_ p{margin:0;}#chatgpt-mermaid-\_r_3ul\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ul\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ul\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ul\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3ul\_ .label text,#chatgpt-mermaid-\_r_3ul\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ul\_ .node rect,#chatgpt-mermaid-\_r_3ul\_ .node circle,#chatgpt-mermaid-\_r_3ul\_ .node ellipse,#chatgpt-mermaid-\_r_3ul\_ .node polygon,#chatgpt-mermaid-\_r_3ul\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3ul\_ .rough-node .label text,#chatgpt-mermaid-\_r_3ul\_ .node .label text,#chatgpt-mermaid-\_r_3ul\_ .image-shape .label,#chatgpt-mermaid-\_r_3ul\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3ul\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3ul\_ .rough-node .label,#chatgpt-mermaid-\_r_3ul\_ .node .label,#chatgpt-mermaid-\_r_3ul\_ .image-shape .label,#chatgpt-mermaid-\_r_3ul\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3ul\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3ul\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ul\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ul\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3ul\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3ul\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3ul\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3ul\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3ul\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3ul\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3ul\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ul\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ul\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3ul\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ul\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3ul\_ .icon-shape,#chatgpt-mermaid-\_r_3ul\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3ul\_ .icon-shape p,#chatgpt-mermaid-\_r_3ul\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3ul\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3ul\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3ul\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3ul\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3ul\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3ul\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3ul\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3ul\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3ul\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ul\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3ul\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3ul\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3ul\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ul\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3ul\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3ul\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ul\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3ul\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3ul\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ul\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3ul\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ul\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3ul\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3ul\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3ul\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3ul\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3ul\_ .node rect,#chatgpt-mermaid-\_r_3ul\_ .node circle,#chatgpt-mermaid-\_r_3ul\_ .node ellipse,#chatgpt-mermaid-\_r_3ul\_ .node polygon,#chatgpt-mermaid-\_r_3ul\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3ul\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3ul\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3ul\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3ul\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ul\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Mobile and Internet BankingASP.NET Core Banking APISQL Server OLTPCommitted transactionchangesCDC or controlled extractionEvent broker or landingstorageDatabricks ingestionBronze DeltaBatch or streamingtransformationsSilver DeltaAggregation andreconciliationGold DeltaDatabricks SQLPower BI and reporting

The operational and analytical workloads have different responsibilities:

- SQL Server commits the business operation.
- The extraction mechanism exposes approved committed data.
- Databricks processes the analytical copy.
- Gold tables support reports and analytics.
- Data freshness is monitored across the entire path.

## **7.2. Batch versus streaming execution timeline**

Batch processing does not necessarily have poor freshness: a frequent incremental batch may satisfy a near-real-time business requirement.

Streaming does not necessarily have low end-to-end latency: overloaded processing, delayed source events or stateful output finalization can significantly increase result latency.

## **7.3. Spark streaming restart and recovery**

\#chatgpt-mermaid-\_r_3ut\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3ut\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ut\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ut\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3ut\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ut\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3ut\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3ut\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3ut\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3ut\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3ut\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3ut\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ut\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ut\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3ut\_ p{margin:0;}#chatgpt-mermaid-\_r_3ut\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ut\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ut\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ut\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3ut\_ .label text,#chatgpt-mermaid-\_r_3ut\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ut\_ .node rect,#chatgpt-mermaid-\_r_3ut\_ .node circle,#chatgpt-mermaid-\_r_3ut\_ .node ellipse,#chatgpt-mermaid-\_r_3ut\_ .node polygon,#chatgpt-mermaid-\_r_3ut\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3ut\_ .rough-node .label text,#chatgpt-mermaid-\_r_3ut\_ .node .label text,#chatgpt-mermaid-\_r_3ut\_ .image-shape .label,#chatgpt-mermaid-\_r_3ut\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3ut\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3ut\_ .rough-node .label,#chatgpt-mermaid-\_r_3ut\_ .node .label,#chatgpt-mermaid-\_r_3ut\_ .image-shape .label,#chatgpt-mermaid-\_r_3ut\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3ut\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3ut\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ut\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ut\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3ut\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3ut\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3ut\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3ut\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3ut\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3ut\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3ut\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ut\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ut\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3ut\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ut\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3ut\_ .icon-shape,#chatgpt-mermaid-\_r_3ut\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3ut\_ .icon-shape p,#chatgpt-mermaid-\_r_3ut\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3ut\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3ut\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3ut\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3ut\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3ut\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3ut\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3ut\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3ut\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3ut\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3ut\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ut\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3ut\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3ut\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3ut\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3ut\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3ut\_ .node rect,#chatgpt-mermaid-\_r_3ut\_ .node circle,#chatgpt-mermaid-\_r_3ut\_ .node ellipse,#chatgpt-mermaid-\_r_3ut\_ .node polygon,#chatgpt-mermaid-\_r_3ut\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3ut\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3ut\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3ut\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3ut\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ut\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Start streaming queryRead checkpointDetermine source progressRead next eligible inputrangeExecute transformationsUpdate necessary state andsinkCommit successful?Record committed progressRecover and replay asneededWait for or read more inputYesNo or unknown

This is a conceptual recovery diagram, not the exact sequence of internal Spark checkpoint file writes. Actual commit coordination depends on the source, sink and query implementation.

# **8. Technology comparisons and engineering decisions**

## **8.1. Complete OLTP versus OLAP comparison matrix**

| Dimension             | OLTP                                 | OLAP                                         |
| --------------------- | ------------------------------------ | -------------------------------------------- |
| Objective             | Execute business operations          | Analyze business information                 |
| Typical queries       | Point lookups and updates            | Scans, joins and aggregations                |
| Query frequency       | Numerous small operations            | Variable, often fewer heavier operations     |
| Transaction size      | Frequently small                     | May transform or consume large datasets      |
| Data orientation      | Often row-oriented                   | Often column-oriented                        |
| Data models           | Commonly normalized                  | Commonly dimensional or analytical           |
| Latency focus         | Individual transaction response      | Query time, refresh and freshness            |
| History               | Current/recent operational state     | Long-term history                            |
| Read/write behavior   | Mixed and often write-intensive      | Analytical reads plus data-loading writes    |
| Main bottlenecks      | Locks, logging, random I/O, hot keys | Scan bandwidth, joins, shuffle, skew, memory |
| Representative system | SQL Server core banking database     | Databricks analytical lakehouse              |

## **8.2. Batch versus incremental batch versus streaming**

| Dimension                 | Full batch                   | Incremental batch                     | Continuous streaming                            |
| ------------------------- | ---------------------------- | ------------------------------------- | ----------------------------------------------- |
| Input                     | Selected complete dataset    | New or changed data                   | Ongoing arrivals                                |
| Execution                 | Finite run                   | Finite repeated runs                  | Ongoing processing                              |
| Freshness                 | Schedule-dependent           | Schedule-dependent                    | Often lower, if adequately provisioned          |
| State complexity          | Usually lower                | Source progress and target state      | Potentially substantial                         |
| Historical rebuild        | Straightforward conceptually | Needs replay or reset plan            | Requires retained input and replay strategy     |
| Compute utilization       | Intermittent                 | Intermittent                          | Potentially always running                      |
| Duplicate handling        | Still necessary              | Essential                             | Essential                                       |
| Example                   | Monthly reconciliation       | Hourly transaction updates            | Live event analytics                            |
| Databricks implementation | Spark batch job              | Auto Loader/AvailableNow, batch MERGE | Eligible Structured Streaming/Lakeflow pipeline |

## **8.3. Hybrid transactional and analytical processing**

HTAP allows transactional and analytical workloads to operate within an architecture designed to support both.

For example, SQL Server can support operational analytics using an eligible rowstore table with a nonclustered columnstore index.

Transactional queries

Analytical queries

**SQL Server instance**

Rowstore access paths

Columnstore access path

Potentially shared CPU, memory, logging and storage resources.

This can be effective when:

- Analytical queries need very recent operational data.
- Workload size is manageable.
- Maintaining a separate analytical architecture is unnecessary.
- Resource contention can be controlled.

A dedicated lakehouse is often more appropriate when:

- Many heterogeneous data sources must be integrated.
- Historical retention is large.
- Analytical compute requires independent scaling.
- Teams need batch and streaming pipelines.
- The organization needs a governed data platform for multiple consumers.

These architectures can coexist.

## **8.4. Interactive processing architecture decision guide**

### **Choose a processing architecture**

Primary workload

Authorize or commit a business operation

Publish analytical data continuously or periodically

Recompute historical analytical data

Required analytical freshnessEvery hourSource characteristics

Finite source snapshots

Changes, incremental files or events

Suggested starting architecture

## **Scheduled incremental batch / AvailableNow**

Start with a simpler scheduled pattern; introduce always-on streaming only when justified by business requirements.

General decision aid. Availability, workload sizing, cost, consistency and regulatory requirements must be verified for a production deployment.

# **9. Enterprise banking use cases**

## **9.1. Unified Banking Lakehouse workload classification**

In Lesson 01, we established six canonical datasets: customers, accounts, transactions, branches, products and exchange rates.

We can now define how those datasets should conceptually be processed.

| Dataset        | Authoritative source         | Appropriate ingestion candidates          | Analytical purpose                             |
| -------------- | ---------------------------- | ----------------------------------------- | ---------------------------------------------- |
| Customers      | CRM/core banking             | Incremental snapshot or CDC               | Customer dimensions and historical changes     |
| Accounts       | Core banking SQL Server      | Snapshot or ordered CDC                   | Account status and balance analytics           |
| Transactions   | Payment/core banking systems | Incremental files, CDC or event streaming | Transaction facts and near-real-time analytics |
| Branches       | Reference data system        | Periodic batch                            | Branch dimension                               |
| Products       | Product management system    | Periodic batch or CDC                     | Product dimension                              |
| Exchange rates | Approved treasury source     | Scheduled or change-driven ingestion      | Currency-normalized reporting                  |

Not every dataset needs its own streaming pipeline.

For example, product definitions changing once per month may be better handled through a scheduled ingestion process, while transaction events can justify more frequent processing.

## **9.2. Use case — End-of-day account balance**

The operational database holds authoritative account state. The analytical lakehouse creates historical balance reports.

For one account and currency:

\\[ \text{Closing balance}= \text{Opening balance}+ \text{Posted credits}- \text{Posted debits} \\]

Assume:

| Description                     | SGD    |
| ------------------------------- | ------ |
| Opening balance                 | 10,000 |
| Posted credits                  | 2,500  |
| Posted debits                   | 1,800  |
| Expected closing balance        | 10,700 |
| Source-reported closing balance | 10,700 |
| Difference                      | 0      |

The balance report requires:

1. A defined opening boundary.
2. Complete posted transactions within the reporting interval.
3. Correct debit and credit semantics.
4. Account-currency consistency.
5. Reconciliation against approved source control totals.
6. A policy for reversals, corrections and late posting.

**Recommended starting processing model:** scheduled incremental batch followed by end-of-day reconciliation.

Streaming may improve intraday visibility, but it does not eliminate the requirement for an authoritative closing balance calculation.

## **9.3. Use case — Fraud detection**

Fraud-related analytics may require recent data.

Example feature:

> Number and total value of successful card transactions per customer over the preceding five minutes.

Transactions

# **6**

Gross transaction value

# **SGD 720**

Synthetic example. These metrics are features for analysis, not a determination that fraud occurred.

The streaming processor might:

- Receive payment events.
- Remove duplicate deliveries.
- Maintain recent customer-level state.
- Compute windowed metrics.
- Publish features or signals to an approved downstream system.

An important architectural distinction:

**Streaming analytics can support fraud investigations and decision services, but the critical payment authorization decision may require a separate operational service with appropriately validated latency and reliability.**

We should not automatically place a general-purpose Spark job directly inside a synchronous payment authorization path.

## **9.4. Use case — Late-arriving financial transactions**

Suppose the end-of-day analytical report has already been published.

| Transaction | Posted time | Arrival time   | Amount  |
| ----------- | ----------- | -------------- | ------- |
| T001        | 23:50       | 23:51          | SGD 100 |
| T002        | 23:55       | 23:56          | SGD 200 |
| T003        | 23:58       | 00:15 next day | SGD 75  |

The third transaction belongs to the previous business date but arrives after midnight.

If the original report included only T001 and T002, its gross value was SGD 300.

The complete value is SGD 375.

Initially published

# **SGD 300**

After approved correction

# **SGD 375**

A late-arriving transaction must be assigned according to its business posting semantics rather than blindly using its ingestion date.

We need to define whether the report:

- Remains provisional until a closing boundary.
- Is revised automatically under an approved correction policy.
- Requires a controlled adjustment or republication.
- Is treated as final and reconciled through a separate process.

These are business and governance decisions, not simply choices of Spark configuration.

## **9.5. Proposed processing strategy for the capstone**

| Workload                        | Proposed architecture                    | Illustrative freshness target     |
| ------------------------------- | ---------------------------------------- | --------------------------------- |
| Core account updates            | SQL Server OLTP                          | Immediate committed result        |
| Customer master replication     | Incremental batch or CDC                 | Hourly                            |
| Raw transaction ingestion       | Incremental files/AvailableNow initially | Every 5–15 minutes                |
| Intraday transaction analytics  | Incremental batch or streaming           | Minutes                           |
| Daily account balance reporting | Scheduled batch and reconciliation       | Agreed daily closing deadline     |
| Branch performance              | Batch aggregation                        | Hourly or daily                   |
| FX reference data               | Scheduled ingestion                      | According to rate publication     |
| Historical backfill             | Bounded batch processing                 | Completion window agreed per task |
| Fraud analytics                 | Eligible continuous event processing     | Defined by use case               |

These are proposed learning-project requirements, not claims about real banking SLAs. They can be revised as we build the capstone.

# **10. Hands-on laboratories**

For this lesson, we will extend our practical banking project from Lesson 01.

There are four laboratories:

| Lab | Objective                                                                      | Environment                                  |
| --- | ------------------------------------------------------------------------------ | -------------------------------------------- |
| 02A | Generate 100 synthetic transactions and compare batch with simulated streaming | Local Python                                 |
| 02B | Compare selective lookup and analytical aggregation plans                      | SQLite and optional SQL Server               |
| 02C | Execute the equivalent distributed analytical query                            | PySpark or Databricks                        |
| 02D | Observe incremental ingestion with a streaming checkpoint                      | Databricks or a compatible Spark environment |

The first two labs can be completed without a cloud subscription.

## **Lab 02A — Generate 100 transactions and simulate micro-batches**

I created and executed a Python implementation for this lesson.

**lesson02_banking_processing_lab.py**

Runnable Python laboratory · Standard library only

Executed and verified

- Generates 100 synthetic banking transactions.
- Processes the full batch.
- Simulates four out-of-order micro-batches.
- Replays duplicate events without changing the result.
- Detects conflicting event payloads.
- Compares indexed lookup with analytical aggregation using SQLite.
- Verifies that all processing paths produce identical financial totals.

### **Step 1 — Set up the lab**

Download the Python file and place it in your existing `banking-lakehouse` project, or create a separate Lesson 02 directory.

```bash
mkdir -p lesson02

cd lesson02
```

Run:

```bash
python3 lesson02_banking_processing_lab.py
```

No additional Python packages are required. The script uses Python's `csv`, `sqlite3`, `decimal`, `datetime` and `zoneinfo` modules.

### **Step 2 — Understand the generated dataset**

The script creates:

- 100 distinct transactions.
- 10 synthetic accounts.
- Two reporting dates.
- Two currencies: SGD and USD.
- Positive transaction magnitudes.
- Explicit CREDIT and DEBIT directions.
- Distinct transaction IDs prefixed with `L02-`.
- UTC event and posting timestamps.
- An explicit source version.

The file is saved locally under:

```plaintext
lesson02-fixture/
└── transactions.csv
```

Example fixture rows:

| Transaction | Account | Amount | Currency | Direction |
| ----------- | ------- | ------ | -------- | --------- |
| L02-T001    | A001    | 1      | SGD      | CREDIT    |
| L02-T002    | A002    | 2      | SGD      | DEBIT     |
| L02-T003    | A003    | 3      | SGD      | CREDIT    |
| L02-T004    | A004    | 4      | SGD      | DEBIT     |
| L02-T005    | A005    | 5      | SGD      | CREDIT    |
| L02-T006    | A006    | 6      | USD      | DEBIT     |

### **Step 3 — Full batch processing**

The program calculates the result for all 100 records.

**Actual execution results:**

| Business date | Currency | Count | Net movement |
| ------------- | -------- | ----- | ------------ |
| 2026-12-25    | SGD      | 25    | 115.0000     |
| 2026-12-25    | USD      | 25    | -140.0000    |
| 2026-12-26    | SGD      | 25    | 365.0000     |
| 2026-12-26    | USD      | 25    | -390.0000    |

SGD net movement

USD net movement

-400-2000200400Dec 25Dec 26

The two currency series are separate numeric measures in the chart. They must not be added together.

### **Step 4 — Simulate micro-batches**

Rather than process all 100 records at once, the program processes four bounded batches.

The third batch contains older event-time records than the second batch.

The final batch also contains a repeated delivery of the first transaction.

## **1**

**Batch 1: T001–T025**

25 delivered · 25 applied · 25 cumulative unique events

## **2**

**Batch 2: T051–T075**

25 delivered · 25 applied · 50 cumulative unique events

## **3**

**Batch 3: T026–T050**

25 delivered · 25 applied · 75 cumulative unique events

## **4**

**Batch 4: T076–T100 + T001 replay**

26 delivered · 25 applied · 100 cumulative unique events

Total deliveries

# **101**

Applied unique events

# **100**

### **Step 5 — Examine the incremental processing code**

The central processing pattern in the supplied implementation is equivalent to:

```python
for event in incoming_batch:
    event_key = (
        event["transaction_id"],
        event["source_version"]
    )

    if event_key in seen:
        # Reject conflicting content or ignore identical replay
        continue

    seen[event_key] = event

    # Update the appropriate currency/business-date aggregate
```

The actual script also detects conflicting payloads for an identical event identity and raises an exception instead of silently treating a conflict as a harmless duplicate.

This is an in-memory educational model of incremental processing. It is not a durable stream-processing system or a general CDC implementation. For this lesson, all generated transactions are immutable version-1 events.

### **Step 6 — Inspect verification results**

The following checks actually passed when I executed the supplied script.

100 deterministic source transactions generated

Full batch and incremental outputs match exactly

Replaying the last batch applies zero new events

Conflicting payload for identical event key is rejected

Account A001 lookup returns ten transactions

SQLite aggregate output equals Python results

Implementation verification

All checks passed

These are software correctness checks, not a knowledge assessment.

## **Lab 02B — OLTP-style lookup versus analytical query**

### **Part A — SQLite experiment with actual execution plans**

The supplied Python lab creates an in-memory SQLite table containing the 100 transactions and an index on `account_id`.

It runs a selective query equivalent to:

```sql
SELECT *
FROM tx
WHERE account_id = 'A001';
```

The actual SQLite plan returned:

```plaintext
SEARCH tx USING INDEX ix_tx_account (account_id=?)
```

For the analytical query:

```sql
SELECT
    business_date,
    currency,
    COUNT(*),
    SUM(signed_units)
FROM tx
GROUP BY business_date, currency;
```

The actual SQLite plan returned:

```plaintext
SCAN tx
USE TEMP B-TREE FOR GROUP BY
```

**Selective access**

Index search

# **10**

Matching rows

**Analytical access**

Table scan

# **100**

Input rows

# **4**

Output groups

Actual SQLite access-path evidence from the supplied lab. SQLite is not SQL Server or Spark; the experiment illustrates the transferable workload distinction.

Account A001 returned ten transactions with a net movement of SGD 460.0000.

### **Part B — Repeat the exercise in SQL Server**

If you have a SQL Server learning instance, execute the following fixture.

```sql
CREATE TABLE #Lesson02Transactions
(
    transaction_id VARCHAR(20) NOT NULL PRIMARY KEY,
    account_id     VARCHAR(10) NOT NULL,
    business_date  DATE NOT NULL,
    currency       CHAR(3) NOT NULL,
    direction      VARCHAR(6) NOT NULL,
    amount         DECIMAL(20, 4) NOT NULL
);

WITH digits AS
(
    SELECT n
    FROM (VALUES
        (0), (1), (2), (3), (4),
        (5), (6), (7), (8), (9)
    ) AS v(n)
),
numbers AS
(
    SELECT a.n * 10 + b.n + 1 AS n
    FROM digits AS a
    CROSS JOIN digits AS b
)
INSERT INTO #Lesson02Transactions
SELECT
    CONCAT(
        'L02-T',
        RIGHT('000' + CAST(n AS VARCHAR(3)), 3)
    ),
    CONCAT(
        'A',
        RIGHT(
            '000' + CAST(((n - 1) % 10) + 1 AS VARCHAR(3)),
            3
        )
    ),
    DATEADD(
        DAY,
        CASE WHEN n <= 50 THEN 0 ELSE 1 END,
        CAST('20261225' AS DATE)
    ),
    CASE
        WHEN ((n - 1) % 10) + 1 <= 5 THEN 'SGD'
        ELSE 'USD'
    END,
    CASE
        WHEN n % 2 = 1 THEN 'CREDIT'
        ELSE 'DEBIT'
    END,
    CAST(n AS DECIMAL(20, 4))
FROM numbers;

CREATE INDEX IX_L02_Account
ON #Lesson02Transactions(account_id);
```

Enable diagnostic output:

```sql
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
```

Execute the selective query:

```sql
SELECT *
FROM #Lesson02Transactions
WHERE account_id = 'A001';
```

Execute the analytical query:

```sql
SELECT
    business_date,
    currency,
    COUNT(*) AS transaction_count,
    SUM(CASE
        WHEN direction = 'CREDIT' THEN amount
        ELSE -amount
    END) AS net_movement
FROM #Lesson02Transactions
GROUP BY business_date, currency
ORDER BY business_date, currency;
```

Turn off diagnostic output afterward:

```sql
SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

In SQL Server Management Studio or an equivalent compatible client, capture the actual execution plan.

For the selective workload, examine:

- Index Seek or Scan.
- Estimated versus actual row counts.
- Logical reads.
- Lookup operations, if present.

For the analytical workload, examine:

- Scan access.
- Hash Aggregate or Stream Aggregate.
- Sort operations.
- Memory grant.
- Actual versus estimated rows.

With only 100 rows, SQL Server may prefer a scan even for the account lookup. That is not an optimizer failure. A small table can be cheaper to scan than to navigate additional indexes.

This SQL Server variation has not been executed against a live SQL Server instance during this lesson.

## **Lab 02C — Process the same records using Spark**

### **Step 1 — Prepare the file**

Use the CSV generated by Lab 02A.

For local PySpark:

```python
csv_path = "lesson02-fixture/transactions.csv"
```

For Databricks, upload the file to a writable Unity Catalog volume. For example:

```python
csv_path = (
    "/Volumes/banking_dev/lesson02/files/"
    "transactions.csv"
)
```

Replace `banking_dev` with your assigned writable catalog if necessary. The schema and volume must exist before using that path.

### **Step 2 — Create a Spark session**

In a Databricks notebook, the session is normally available as `spark`.

For a compatible local PySpark setup:

```python
from pyspark.sql import SparkSession

spark = (
    SparkSession.builder
    .appName("BankingLesson02")
    .master("local[2]")
    .getOrCreate()
)
```

Set the session time zone for the fixture:

```python
spark.sql("SET TIME ZONE 'UTC'")
```

### **Step 3 — Read the structured dataset**

```python
schema = """
    transaction_id STRING,
    account_id STRING,
    source_version INT,
    event_at STRING,
    posted_at STRING,
    amount DECIMAL(20,4),
    currency STRING,
    direction STRING,
    status STRING,
    operation STRING
"""

transactions = (
    spark.read
    .option("header", "true")
    .schema(schema)
    .csv(csv_path)
)
```

Confirm the fixture contains 100 records:

```python
print(transactions.count())
```

Expected:

```plaintext
100
```

### **Step 4 — Selective analytical filtering**

```python
from pyspark.sql import functions as F

account_transactions = (
    transactions
    .filter(F.col("account_id") == "A001")
)

account_transactions.show()
account_transactions.explain("formatted")
```

Expected: ten matching records.

Notice that Spark will not automatically have a SQL Server-style B-tree access path for this ordinary CSV input.

The execution engine may need to examine the source records to determine which ones match. Columnar formats and appropriate table layout can help reduce reads in future lessons.

### **Step 5 — Perform distributed aggregation**

```python
gold = (
    transactions
    .filter(F.col("status") == "POSTED")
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
            F.col("amount")
        ).otherwise(-F.col("amount"))
    )
    .groupBy("business_date", "currency")
    .agg(
        F.count("*").alias("transaction_count"),
        F.sum("signed_amount").alias("net_movement")
    )
    .orderBy("business_date", "currency")
)

gold.show()
gold.explain("formatted")
```

Expected output:

```plaintext
+-------------+--------+-----------------+------------+
|business_date|currency|transaction_count|net_movement|
+-------------+--------+-----------------+------------+
|   2026-12-25|     SGD|               25|    115.0000|
|   2026-12-25|     USD|               25|   -140.0000|
|   2026-12-26|     SGD|               25|    365.0000|
|   2026-12-26|     USD|               25|   -390.0000|
+-------------+--------+-----------------+------------+
```

The calculation should reproduce the verified local Python result. The Spark example has been prepared for your environment, but it has not been executed in a live Spark or Databricks runtime here.

## **Lab 02D — Incremental ingestion using Structured Streaming**

This is an optional preview of material we will cover in depth in Phases 07 and 08.

### **Step 1 — Prepare incoming micro-batch files**

Take the generated CSV and create three new files with their original headers:

- `batch_001.csv`: first 50 transactions.
- `batch_002.csv`: remaining 50 transactions.
- `batch_003.csv`: a repeat delivery of transaction L02-T001.

This separates file-level ingestion progress from business event identity.

### **Step 2 — Configure governed learning storage**

If your Databricks workspace permits it, create a lesson-specific schema and volume.

```sql
CREATE SCHEMA IF NOT EXISTS banking_dev.lesson02;

CREATE VOLUME IF NOT EXISTS banking_dev.lesson02.files;
```

Substitute your writable catalog for `banking_dev`.

Use separate directories:

```plaintext
/Volumes/banking_dev/lesson02/files/
├── incoming/
└── checkpoints/raw_events/
```

Initially upload only `batch_001.csv` to the incoming directory.

### **Step 3 — Define the streaming source**

```python
source_path = (
    "/Volumes/banking_dev/lesson02/files/incoming"
)

checkpoint_path = (
    "/Volumes/banking_dev/lesson02/files/"
    "checkpoints/raw_events"
)

streaming_transactions = (
    spark.readStream
    .schema(schema)
    .option("header", "true")
    .csv(source_path)
)
```

Here, `schema` is the explicit schema defined in Lab 02C.

### **Step 4 — Execute a finite incremental streaming run**

```python
def ingest_available():
    query = (
        streaming_transactions.writeStream
        .format("delta")
        .outputMode("append")
        .option("checkpointLocation", checkpoint_path)
        .trigger(availableNow=True)
        .toTable("banking_dev.lesson02.raw_events")
    )

    query.awaitTermination()


ingest_available()
```

Check the results:

```sql
SELECT
    COUNT(*) AS raw_deliveries,
    COUNT(DISTINCT transaction_id) AS unique_transactions
FROM banking_dev.lesson02.raw_events;
```

### **Step 5 — Add successive files and re-run**

| Execution | Files newly added                  | Expected raw deliveries | Expected unique transactions |
| --------- | ---------------------------------- | ----------------------- | ---------------------------- |
| Run 1     | Batch 001                          | 50                      | 50                           |
| Run 2     | Batch 002                          | 100 cumulative          | 100                          |
| Run 3     | No new file                        | 100 cumulative          | 100                          |
| Run 4     | Batch 003, repeated business event | 101 cumulative          | 100                          |

### **Expected file-ingestion behavior**

Raw deliveries

Unique transaction IDs

03060901201234

Expected results with a fresh learning table, unchanged checkpoint, unique source file paths and normal successful append processing.

The fourth run demonstrates a critical distinction:

**Remembering which files were processed is not the same as ensuring every business transaction appears only once.**

We preserve the repeat delivery in Bronze and implement the appropriate business deduplication logic in Silver.

Avoid deleting the checkpoint or independently replacing the target table to experiment with recovery. Use a separate scratch source, checkpoint and target for destructive tests.

For this first demonstration, Spark's built-in file streaming source is sufficient. We will introduce Databricks Auto Loader and its `cloudFiles` source properly in the later dedicated lessons.

# **11. Troubleshooting, anti-patterns and production best practices**

## **11.1. Common anti-patterns**

| Anti-pattern                                                  | Consequence                                   | Better practice                                                  |
| ------------------------------------------------------------- | --------------------------------------------- | ---------------------------------------------------------------- |
| Treat OLAP as inherently batch-only                           | Incorrect architectural choices               | Separate workload type from processing model                     |
| Treat streaming as inherently real-time                       | Freshness expectations may be missed          | Measure end-to-end latency                                       |
| Use Spark for every small transactional operation             | Startup, scheduling and coordination overhead | Keep authoritative transactions in a suitable operational system |
| Assume row-mode always means rowstore                         | Incorrect execution-plan interpretation       | Inspect execution mode independently of storage format           |
| Assume every point lookup uses an index seek                  | Misinterpret optimizer choices                | Compare costs, cardinality and actual reads                      |
| Confuse SQL batch mode with data engineering batch processing | Conceptual confusion                          | Distinguish the three meanings of batch                          |
| Reload all history for every run without justification        | Excessive scan and compute cost               | Incremental processing or bounded recomputation                  |
| Use a timestamp-only extraction boundary without tie handling | Missing or duplicated updates                 | Defined ordering, sequence and replay policy                     |
| Add more workers without investigating skew                   | Poor return on increased compute cost         | Measure partition/task distributions                             |
| Assume checkpointing removes business duplicates              | Incorrect financial aggregates                | Stable business identity and idempotent writes                   |
| Use arrival time for historical business reporting            | Records assigned to wrong reporting periods   | Explicit posting/event-time semantics                            |
| Use indefinitely growing streaming state                      | Memory, storage and latency problems          | Bound state where appropriate                                    |
| Discard all very late financial events                        | Missing analytical history                    | Retain raw evidence and reconcile corrections                    |
| Restart streams with a new checkpoint casually                | Reprocessing or progress loss                 | Document and control recovery                                    |

## **11.2. Troubleshooting matrix**

| Symptom                                         | Investigate                                                 | Likely remediation                                         |
| ----------------------------------------------- | ----------------------------------------------------------- | ---------------------------------------------------------- |
| OLTP requests become slower during reports      | CPU, buffer pool, locks, I/O, execution plans               | Tune or isolate analytical work                            |
| Spark aggregation runs slowly                   | Scan bytes, shuffle size, skew and spill                    | Improve projection, data layout or aggregation strategy    |
| Stream backlog keeps growing                    | Input rate versus sustained processing rate                 | Increase effective capacity or reduce processing overhead  |
| Frequent batches are mostly empty               | Trigger interval versus data arrival pattern                | Adjust schedule or use supported incremental triggers      |
| Micro-batches exceed their desired interval     | Per-batch size and duration                                 | Tune source rate, operations and compute                   |
| Late records no longer update recent aggregates | Watermark and output semantics                              | Review policy and implement correction workflows           |
| Streaming job fails on serverless compute       | Trigger and API compatibility                               | Use a supported trigger such as AvailableNow for notebooks |
| Memory consumption grows over time              | Streaming state size and retention                          | Optimize stateful operations and watermark design          |
| Duplicate transactions after restart            | Source progress and target idempotency                      | Investigate checkpoint and deduplication boundaries        |
| Batch and streaming totals differ               | Grain, source boundaries, late data and duplicate semantics | Reconcile identical logical input ranges                   |

## **11.3. Operational metrics to monitor**

**Input rate**

Records arriving per second

**Processing rate**

Records successfully processed per second

**Backlog**

Input not yet processed

**Freshness**

Age of data available to consumers

**Batch duration**

Time from batch start to completion

**State size**

Retained streaming data and memory

**Quality**

Invalid and duplicate record rates

**Reconciliation**

Business counts and financial discrepancies

Do not rely on a single metric to diagnose a pipeline.

For example, increasing input processing rate while error rates grow is not a successful performance improvement.

Similarly, a stream with zero backlog may still have missing source events, invalid values or incorrect aggregation logic.

## **11.4. Production design principles**

1. **Choose the authoritative system deliberately.** Do not treat an analytical copy as the operational banking ledger.
2. **Define business semantics before scheduling.** A near-real-time report that uses the wrong transaction status is still wrong.
3. **Use bounded batch processing when sufficient.** Avoid unnecessary always-running infrastructure.
4. **Design incremental processing around reliable progress and replay.**
5. **Measure latency and throughput independently.**
6. **Preserve approved raw data for recovery and investigation.**
7. **Keep checkpoints durable and unique to their intended query.**
8. **Distinguish late-data policies from source retention policies.**
9. **Reconcile financial results independently of job status.**
10. **Verify platform compatibility rather than assuming every open-source feature exists in every Databricks compute mode.**

# **12. Key takeaways, references and next lesson**

## **12.1. The most important distinctions**

| Concept A          | Concept B              | Difference                                                       |
| ------------------ | ---------------------- | ---------------------------------------------------------------- |
| OLTP               | OLAP                   | Transactional versus analytical objectives                       |
| Rowstore           | Columnstore            | Physical organization of stored values                           |
| Row mode           | Batch mode             | Execution-operator processing techniques                         |
| Batch              | Streaming              | Bounded processing versus ongoing input processing               |
| Full batch         | Incremental batch      | Recompute selected input versus process tracked changes          |
| Event time         | Processing time        | Business occurrence versus engine execution                      |
| Offset             | Watermark              | Source read position versus event-time progress threshold        |
| Checkpoint         | Transaction log        | Streaming query recovery versus transactional storage history    |
| Throughput         | Latency                | Processing capacity versus individual delay                      |
| File deduplication | Business deduplication | Delivery identity versus business event identity                 |
| At-least-once      | Exactly-once effects   | Possible repeated processing versus one committed logical effect |

## **12.2. Overall mental model**

**SQL Server OLTP**

Capture authoritative business transactions

**Batch**

Snapshots and scheduled changes

**Streaming**

Ongoing event arrivals

**Apache Spark / Databricks**

Distributed processing, validation and transformation

**Delta Lakehouse**

Transactional analytical tables

**OLAP and data products**

BI, historical reporting, analytics and ML

The technologies in this diagram solve different problems and cooperate to form a modern data engineering platform.

## **12.3. Official references**

The following references provide the foundation for this lesson. Check the runtime-specific documentation when you execute Databricks labs.

### **Microsoft SQL Server and Azure architecture**

| Official reference                                                                                                                                                                        | Focus                                            |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------ |
| [Online Transaction Processing](https://learn.microsoft.com/azure/architecture/data-guide/relational-data/online-transaction-processing?utm_source=chatgpt.com)                           | OLTP workloads                                   |
| [Online Analytical Processing](https://learn.microsoft.com/azure/architecture/data-guide/relational-data/online-analytical-processing/?utm_source=chatgpt.com)                            | OLAP workloads                                   |
| [SQL Server Columnstore Indexes Overview](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/columnstore-indexes-overview?utm_source=chatgpt.com)                         | Columnstore, rowgroups and operational analytics |
| [SQL Server Query Processing Architecture](https://learn.microsoft.com/en-us/sql/relational-databases/query-processing-architecture-guide?utm_source=chatgpt.com)                         | Execution modes and query processing             |
| [SQL Server Page and Extent Architecture](https://learn.microsoft.com/en-us/sql/relational-databases/pages-and-extents-architecture-guide?utm_source=chatgpt.com)                         | Physical database storage                        |
| [SQL Server Transaction Log Architecture](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-log-architecture-and-management-guide?utm_source=chatgpt.com) | WAL, logging and recovery                        |
| [ETL and streaming architecture](https://learn.microsoft.com/azure/architecture/data-guide/relational-data/etl?utm_source=chatgpt.com)                                                    | Batch and hot-path architecture patterns         |

### **Apache Spark**

| Official reference                                                                                                                   | Focus                                           |
| ------------------------------------------------------------------------------------------------------------------------------------ | ----------------------------------------------- |
| [Spark cluster mode overview](https://spark.apache.org/docs/latest/cluster-overview.html?utm_source=chatgpt.com)                     | Drivers, executors and distributed execution    |
| [Spark SQL performance tuning](https://spark.apache.org/docs/latest/sql-performance-tuning.html?utm_source=chatgpt.com)              | Query execution and optimization                |
| [Structured Streaming programming guide](https://spark.apache.org/docs/latest/streaming/index.html?utm_source=chatgpt.com)           | Streaming execution fundamentals                |
| [Structured Streaming programming model](https://spark.apache.org/docs/latest/streaming/getting-started.html?utm_source=chatgpt.com) | Input tables, result tables and fault tolerance |
| [PySpark documentation](https://spark.apache.org/docs/latest/api/python/?utm_source=chatgpt.com)                                     | DataFrame API                                   |

### **Azure Databricks**

| Official reference                                                                                                                                | Focus                                 |
| ------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------- |
| [Streaming trigger intervals](https://learn.microsoft.com/en-us/azure/databricks/structured-streaming/triggers?utm_source=chatgpt.com)            | AvailableNow and processing frequency |
| [Structured Streaming watermarks](https://learn.microsoft.com/en-us/azure/databricks/structured-streaming/watermarks?utm_source=chatgpt.com)      | Late data and state management        |
| [Streaming on serverless compute](https://learn.microsoft.com/en-us/azure/databricks/compute/serverless/streaming?utm_source=chatgpt.com)         | Supported streaming patterns          |
| [Serverless compute limitations](https://learn.microsoft.com/en-us/azure/databricks/compute/serverless/limitations?utm_source=chatgpt.com)        | Runtime and trigger restrictions      |
| [Databricks Data Engineer Associate certification](https://www.databricks.com/learn/certification/data-engineer-associate?utm_source=chatgpt.com) | Official certification requirements   |

## **12.4. Lesson 02 progress checklist**

## **Practical learning progress**

## **0/9**

Understand the OLTP and OLAP workload distinction

Review SQL Server rowstore and columnstore architecture

Understand batch, incremental batch and streaming models

Execute the 100-transaction Python lab

Inspect the actual indexed lookup and aggregation plans

Verify replay-safe simulated micro-batch output

Run the optional Spark analytical lab

Run the optional checkpointed file-ingestion lab

Extend the capstone architecture with processing choices

&#x20;Copy progress as Markdown

The two Spark labs are optional previews at this point in the course. We will implement those concepts in much greater detail when we reach the relevant platform and streaming phases.

## **12.5. Master roadmap progress**

## **Databricks Master Roadmap v2.0**

Phase 01 — Data Engineering Fundamentals

# **2/80**

Lesson 01 — Introduction to Data Engineering & the Modern Data Ecosystem

Delivered

Lesson 02 — OLTP, OLAP, Batch & Streaming Processing

Delivered

Lesson 03 — Databases, Data Warehouses, Data Lakes & Lakehouses

Next

Lesson 04 — Cloud Object Storage Architecture

Lesson 05 — Data File Formats & Internals

Lesson 06 — ETL, ELT, CDC & Pipeline Fundamentals

Lesson material delivered: 2. Your hands-on completion is tracked separately.

## **12.6. Next lesson**

# **Lesson 03 — Databases, Data Warehouses, Data Lakes & Lakehouses**

This is one of the most important architectural lessons for understanding why Databricks exists.

We will cover:

- Traditional relational database architecture.
- Operational data stores.
- Enterprise data warehouses.
- Data marts.
- Inmon and Kimball architecture.
- Star and snowflake schemas.
- Fact and dimension tables.
- Data lake architecture.
- Schema-on-read versus schema-on-write.
- Data lake governance and the data swamp problem.
- Lakehouse architecture.
- Separation of storage and compute.
- Open table formats: Delta Lake, Apache Iceberg and Apache Hudi.
- Databricks, Microsoft Fabric, Snowflake and Azure Synapse architectural comparisons.
- Medallion architecture.
- Enterprise banking reference architecture.
- Storage architecture decision matrices.
- Practical laboratories and architectural decision records.

Start Lesson 03&#x20;
