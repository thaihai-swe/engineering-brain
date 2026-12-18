---
status: learning
tags: [databases, query-profiler, analytical-and-htap]
updated: 2026-12
---

# **Lesson 19 — Advanced Analytical Query Processing, Columnar Storage, OLAP & HTAP Architecture**

Phase 9 — Analytical Database Internals & Enterprise Data Engineering

In Lessons 01–18, we studied how database engines execute SQL, select physical execution plans, manage computational resources, maintain indexes, coordinate transactions and distribute workloads across multiple nodes.

Lesson 19 introduces another dimension of database performance engineering: **how to efficiently process billions of records for analytical workloads without compromising transactional performance.**

Imagine an enterprise banking platform with the following requirements:

| Business operation     | Workload                                   |
| ---------------------- | ------------------------------------------ |
| Account balance lookup | Retrieve one account                       |
| Payment authorization  | Validate and modify several records        |
| Fund transfer          | Atomic debit and credit                    |
| Daily reconciliation   | Aggregate 100 million ledger entries       |
| Fraud analytics        | Analyze billions of payment events         |
| Regulatory reporting   | Process seven years of financial history   |
| Risk exposure analysis | Join and aggregate multiple large datasets |
| Real-time dashboard    | Continuously summarize recent transactions |

A conventional B-tree index may be excellent for retrieving one account, but insufficient for computing an aggregate over billions of transactions.

Modern analytical engines combine several techniques:

- Column-oriented storage and compression.
- Vectorized execution and CPU-efficient processing.
- Metadata-driven data skipping.
- Partial aggregation and distributed processing.
- Materialized analytical results.
- Workload isolation and CDC-based replication.

## **Lesson roadmap**

| Section | Topic                                         |
| ------- | --------------------------------------------- |
| 01      | OLTP, OLAP and HTAP architecture              |
| 02      | Rowstore versus columnstore                   |
| 03      | Columnar physical storage                     |
| 04      | Dictionary compression                        |
| 05      | Run-length encoding                           |
| 06      | Bit packing and delta encoding                |
| 07      | SQL Server columnstore architecture           |
| 08      | Rowgroups, delta stores and tuple mover       |
| 09      | Segment elimination and ordered columnstore   |
| 10      | Batch-mode and vectorized execution           |
| 11      | SIMD, CPU cache locality and memory bandwidth |
| 12      | Late materialization                          |
| 13      | Zone maps and data skipping                   |
| 14      | Predicate and aggregation pushdown            |
| 15      | PostgreSQL analytical execution and BRIN      |
| 16      | PostgreSQL columnar extensions                |
| 17      | MySQL analytical execution and HeatWave       |
| 18      | Star and snowflake schemas                    |
| 19      | Star joins and bitmap filters                 |
| 20      | GROUPING SETS, ROLLUP and CUBE                |
| 21      | Approximate aggregation and HyperLogLog       |
| 22      | Analytical window functions                   |
| 23      | Materialized views and preaggregation         |
| 24      | Distributed analytical execution              |
| 25      | Apache Parquet internals                      |
| 26      | Data warehouse and lakehouse architecture     |
| 27      | HTAP and workload isolation                   |
| 28      | CDC-based analytical pipelines                |
| 29      | Analytical memory and scan-cost calculations  |
| 30      | Enterprise banking case studies               |
| 31      | Before-and-after execution plans              |
| 32      | Practical laboratories                        |
| 33      | Production readiness and technical references |

Our reference platforms remain SQL Server 2022/2025, PostgreSQL 18 and MySQL 8.4 InnoDB. External analytical extensions, cloud services and file formats will be explicitly distinguished from native database features.

All hypothetical plans, performance measurements and capacity models are illustrative unless otherwise stated. There is no knowledge assessment.

# **1. OLTP, OLAP and HTAP architecture**

## **1.1 OLTP — Online Transaction Processing**

OLTP systems optimize short, concurrent transactions that typically access relatively small record populations.

Example:

```
UPDATE accounts
SET balance = balance - 100
WHERE account_id = 1001
  AND balance >= 100;
```

A well-designed access path might require:

```
B-tree traversal
    ↓
Locate account
    ↓
Acquire required lock
    ↓
Validate balance
    ↓
Modify record
    ↓
Generate transaction log
    ↓
Commit
```

Important optimization objectives include transaction latency, concurrency, durability and correctness.

## **1.2 OLAP — Online Analytical Processing**

OLAP systems optimize large-scale filtering, joining, grouping, aggregation and statistical analysis.

Example:

```
SELECT
    merchant_id,
    currency_code,
    COUNT(*) AS payment_count,
    SUM(amount) AS total_amount

FROM payments

WHERE payment_date >= '2026-01-01'
  AND payment_date < '2027-01-01'
  AND payment_status = 'completed'

GROUP BY
    merchant_id,
    currency_code;
```

Instead of accessing one or two records, the query might process hundreds of millions of payments.

The bottleneck shifts toward scan throughput, memory bandwidth, CPU efficiency, compression, grouping and network movement.

## **1.3 HTAP — Hybrid Transactional and Analytical Processing**

HTAP architecture supports transactional and analytical workloads against sufficiently current data, often using separate physical representations or execution resources.

\#chatgpt-mermaid-\_r_7rr\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7rr\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7rr\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7rr\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7rr\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7rr\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7rr\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7rr\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7rr\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7rr\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7rr\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7rr\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7rr\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7rr\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7rr\_ p{margin:0;}#chatgpt-mermaid-\_r_7rr\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7rr\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7rr\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7rr\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7rr\_ .label text,#chatgpt-mermaid-\_r_7rr\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7rr\_ .node rect,#chatgpt-mermaid-\_r_7rr\_ .node circle,#chatgpt-mermaid-\_r_7rr\_ .node ellipse,#chatgpt-mermaid-\_r_7rr\_ .node polygon,#chatgpt-mermaid-\_r_7rr\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7rr\_ .rough-node .label text,#chatgpt-mermaid-\_r_7rr\_ .node .label text,#chatgpt-mermaid-\_r_7rr\_ .image-shape .label,#chatgpt-mermaid-\_r_7rr\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7rr\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7rr\_ .rough-node .label,#chatgpt-mermaid-\_r_7rr\_ .node .label,#chatgpt-mermaid-\_r_7rr\_ .image-shape .label,#chatgpt-mermaid-\_r_7rr\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7rr\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7rr\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7rr\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7rr\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_7rr\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_7rr\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_7rr\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_7rr\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_7rr\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_7rr\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_7rr\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7rr\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7rr\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7rr\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7rr\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7rr\_ .icon-shape,#chatgpt-mermaid-\_r_7rr\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_7rr\_ .icon-shape p,#chatgpt-mermaid-\_r_7rr\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_7rr\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7rr\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_7rr\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7rr\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7rr\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7rr\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7rr\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7rr\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7rr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7rr\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7rr\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7rr\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7rr\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7rr\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7rr\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7rr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7rr\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7rr\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7rr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7rr\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7rr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7rr\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7rr\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7rr\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7rr\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7rr\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_7rr\_ .node rect,#chatgpt-mermaid-\_r_7rr\_ .node circle,#chatgpt-mermaid-\_r_7rr\_ .node ellipse,#chatgpt-mermaid-\_r_7rr\_ .node polygon,#chatgpt-mermaid-\_r_7rr\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7rr\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7rr\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7rr\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7rr\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7rr\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transactional applicationsOLTP executionRow-oriented transactionalstorageChange propagation ormaintained analyticalrepresentationColumn-oriented analyticalstorageAnalytical executionReports and dashboards

HTAP does not necessarily mean that both workloads execute through the same physical operators or compete for the same memory allocation.

The architecture must protect transaction performance while providing the analytical freshness required by the business.

## **1.4 Workload comparison**

| Characteristic             | OLTP                      | OLAP                                 | HTAP                    |
| -------------------------- | ------------------------- | ------------------------------------ | ----------------------- |
| Primary operation          | Read/write transactions   | Analytical queries                   | Both                    |
| Rows accessed              | Usually small populations | Often millions or billions           | Mixed                   |
| Typical physical layout    | Rowstore                  | Columnstore                          | Hybrid                  |
| Index strategy             | Selective B-tree access   | Data skipping and analytical scans   | Both                    |
| Main performance objective | Low transaction latency   | High scan and aggregation throughput | Isolation and freshness |
| Concurrency pattern        | Many short operations     | Fewer resource-intensive operations  | Mixed                   |
| Data freshness             | Transactional             | Depends on pipeline                  | Often near-real-time    |
| Main risk                  | Contention                | Resource saturation                  | Workload interference   |

## **1.5 Why OLTP optimization alone is insufficient**

Consider a table containing one billion payments and 40 columns.

A report requires only:

```
payment_status
merchant_id
currency_code
amount
```

A conventional rowstore scan may need to access pages containing all 40 columns, even though the executor ultimately projects only four.

A column-oriented representation can access the required columns much more selectively.

That is the fundamental motivation for columnar storage.

# **2. Rowstore versus columnstore**

This is the fundamental physical-storage distinction in analytical database engineering.

## **2.1 Logical relational table**

Consider six payment records:

| Payment ID | Merchant | Status    | Currency | Amount |
| ---------- | -------- | --------- | -------- | ------ |
| 101        | 1001     | Completed | SGD      | 100    |
| 102        | 1001     | Completed | SGD      | 200    |
| 103        | 1002     | Pending   | USD      | 150    |
| 104        | 1002     | Completed | USD      | 300    |
| 105        | 1003     | Failed    | SGD      | 50     |
| 106        | 1003     | Completed | SGD      | 400    |

The logical SQL representation is identical regardless of how the storage engine physically organizes the data.

## **2.2 Row-oriented physical representation**

```
Record 101:
[101 | 1001 | Completed | SGD | 100]

Record 102:
[102 | 1001 | Completed | SGD | 200]

Record 103:
[103 | 1002 | Pending   | USD | 150]
```

The attributes belonging to one record are stored together.

This is advantageous for operations such as:

```
SELECT *
FROM payments
WHERE payment_id = 101;
```

The engine can retrieve the record's attributes using a relatively small number of page accesses.

## **2.3 Column-oriented physical representation**

```
payment_id:
[101, 102, 103, 104, 105, 106]

merchant_id:
[1001, 1001, 1002, 1002, 1003, 1003]

payment_status:
[Completed, Completed, Pending, Completed, Failed, Completed]

currency:
[SGD, SGD, USD, USD, SGD, SGD]

amount:
[100, 200, 150, 300, 50, 400]
```

Values belonging to the same attribute are grouped together within the applicable storage unit.

This is advantageous for:

```
SELECT SUM(amount)
FROM payments;
```

The analytical scan primarily requires the amount column and whatever metadata is needed to establish record visibility.

## **2.4 Physical access visualization**

### **Rowstore versus columnstore access**

RowstoreColumnstore

SUM(amount)One complete record

**Scan only the relevant amount column.**

Conceptual layout. Actual engines use pages, compressed segments, position mappings, indexes and visibility metadata.

## **2.5 Storage comparison**

| Operation                            | Rowstore                           | Columnstore                                     |
| ------------------------------------ | ---------------------------------- | ----------------------------------------------- |
| Retrieve one complete row            | Usually excellent                  | May require reconstruction                      |
| Insert individual records            | Natural representation             | May require delta or write-optimized structures |
| Update many attributes in one record | Generally suitable                 | Can introduce delete/insert or rewrite work     |
| Scan one column                      | Potential unnecessary page payload | Efficient column projection                     |
| Aggregate billions of records        | More data movement                 | Often substantially reduced data movement       |
| Compress repeated values             | Possible                           | Particularly effective                          |
| Vectorized filtering                 | Engine-dependent                   | Natural fit                                     |
| Historical append-only data          | Supported                          | Often excellent                                 |

Columnstore is not universally faster. The correct choice depends on the workload's access granularity and modification patterns.

## **2.6 Column projection cost calculation**

Suppose:

```
Table population: 1 billion rows
Average row width: 256 bytes
Required analytical columns: 24 bytes per row
Column compression ratio: 4:1
```

Modeled rowstore scan payload:

\\[ 1B\times256=256\text{ GB} \\]

Uncompressed projected column payload:

\\[ 1B\times24=24\text{ GB} \\]

Compressed projected payload:

\\[ 24/4=6\text{ GB} \\]

Modeled reduction:

\\[ 256/6\approx42.67 \\]

### **Logical scan-payload comparison**

Rowstore scan

**256 GB**

Projected columns

**24 GB**

Compressed columns

**6 GB**

Modeled payload reduction

# **42.67×**

Assumes full rowstore scanning, selected-column reads and a 4:1 compression ratio. A covering rowstore index, caching or rowstore compression can change the comparison.

# **3. Columnar physical storage internals**

Most columnar systems do not store an entire billion-row column as one indivisible object.

Instead, they divide the dataset into independently manageable row populations.

## **3.1 Rowgroups and column segments**

Terminology differs across engines:

| Concept                     | SQL Server columnstore      | Apache Parquet                       |
| --------------------------- | --------------------------- | ------------------------------------ |
| Horizontal record subset    | Rowgroup                    | Row group                            |
| Column values within subset | Column segment              | Column chunk                         |
| Smaller encoded unit        | Internal storage structures | Data page                            |
| Dictionary                  | Compression dictionary      | Dictionary page                      |
| Skipping metadata           | Segment metadata            | Statistics and optional page indexes |

These concepts are similar but not identical implementations.

## **3.2 Why divide data into rowgroups?**

Smaller independent storage units enable:

- Parallel scan scheduling.
- Local compression decisions.
- Metadata-based skipping.
- Incremental loading.
- Independent maintenance.
- Bounded decompression and memory requirements.

Large units often improve compression and reduce metadata overhead. Smaller units can improve pruning granularity but may reduce compression efficiency.

This is a recurring physical-design trade-off.

## **3.3 Position alignment**

Suppose a rowgroup contains:

```
Position:       0      1      2      3

Merchant:    1001   1002   1001   1003
Amount:       100    250    300    400
Currency:     SGD    USD    SGD    EUR
```

Position 2 in each column refers to the same logical record.

A filtering operator can produce a selection vector of matching positions and use it to access corresponding values in other columns.

This enables late materialization, which we will investigate in Section 12.

## **3.4 Why columnar compression works**

A rowstore page might contain a mixture of:

```
Dates
Numbers
Strings
Identifiers
Status values
Monetary amounts
```

A column segment contains values from one attribute domain.

That creates patterns such as:

```
Repeated currency codes
Repeated payment statuses
Increasing timestamps
Small integer ranges
Long runs of identical values
```

Compression algorithms exploit these patterns.

# **4. Dictionary compression**

Dictionary compression replaces repeated values with compact identifiers.

## **4.1 Internal mechanism**

Consider:

```
SGD, SGD, USD, SGD, EUR, USD, SGD, EUR
```

Build a dictionary:

| Dictionary ID | Value |
| ------------- | ----- |
| 0             | SGD   |
| 1             | USD   |
| 2             | EUR   |

The encoded values become:

```
0, 0, 1, 0, 2, 1, 0, 2
```

### **Dictionary encoding**

Original string values

SGD

SGD

USD

SGD

EUR

USD

SGD

EUR

**0**SGD

**1**USD

**2**EUR

Encoded column

**0**

**0**

**1**

**0**

**2**

**1**

**0**

**2**

## **4.2 Minimum bits required**

If a dictionary contains D distinct values, an ideal fixed-width identifier requires:

\\[ b=\lceil\log_2 D\rceil \\]

Examples:

| Distinct values | Minimum ID width |
| --------------- | ---------------- |
| 2               | 1 bit            |
| 3               | 2 bits           |
| 4               | 2 bits           |
| 16              | 4 bits           |
| 256             | 8 bits           |
| 1,000           | 10 bits          |
| 65,536          | 16 bits          |

Actual storage may include additional encoding overhead, null representation and dictionary metadata.

## **4.3 Worked compression calculation**

Suppose one million payment-status values each occupy an assumed 12 bytes before encoding.

Distinct statuses:

```
Pending
Processing
Completed
Failed
Reversed
```

Original payload:

\\[ 1000000\times12=12\text{ MB} \\]

Five dictionary entries require:

\\[ \lceil\log_2 5\rceil=3\text{ bits} \\]

Packed identifier payload:

\\[ 1000000\times3/8=375000\text{ bytes} \\]

Approximate dictionary value payload:

\\[ 5\times12=60\text{ bytes} \\]

Modeled compression:

\\[ 12000000/(375000+60)\approx31.99 \\]

Approximately 32:1 before additional storage overhead.

## **4.4 Interactive dictionary compression calculator**

### **Dictionary encoding model**

Column values

**1,000,000**

Distinct values

**16**

Original bytes per value

**12**

Encoded identifier width

# **4 bits**

Compression ratio

# **23.99:1**

Original payload

# **12.00 MB**

Encoded payload

# **0.500 MB**

Ideal packed identifiers plus raw dictionary values. Excludes metadata, offsets, null information and engine-specific compression decisions.

## **4.5 Predicate evaluation on encoded values**

Original predicate:

```
WHERE payment_status = 'completed'
```

If a segment dictionary maps `completed` to identifier 2, an eligible execution implementation can compare compact identifiers rather than repeatedly comparing strings.

However, dictionary IDs may differ between segments.

A value represented by ID 2 in one segment is not necessarily ID 2 in another.

Dictionary-aware joins, grouping and comparisons must account for this mapping.

## **4.6 When dictionary compression is less effective**

Consider a payment identifier column containing nearly one unique value per record.

The dictionary might become almost as large as the original data, with additional encoded identifier overhead.

An effective storage engine therefore chooses among different encodings rather than applying dictionary compression indiscriminately.

# **5. Run-length encoding (RLE)**

Run-length encoding compresses consecutive repeated values.

## **5.1 Example**

Original:

```
SGD SGD SGD SGD SGD USD USD USD EUR EUR
```

RLE:

```
(SGD, 5)
(USD, 3)
(EUR, 2)
```

### **Run-length encoding**

S

S

S

S

S

U

U

U

E

E

**SGD × 5**

**USD × 3**

**EUR × 2**

## **5.2 Worked calculation**

Suppose:

```
Rows: 1,000,000
Raw value width: 4 bytes
Average repeated run length: 100
Encoded value: 4 bytes
Encoded run length: 4 bytes
```

Raw payload:

\\[ 1000000\times4=4\text{ MB} \\]

Number of runs:

\\[ 1000000/100=10000 \\]

RLE payload:

\\[ 10000\times8=80000\text{ bytes} \\]

Compression ratio:

\\[ 4000000/80000=50 \\]

Approximately 50:1.

If the average run length is only one, the same assumed representation expands the data rather than compressing it.

## **5.3 Sorted versus random data**

Consider one million records containing five statuses.

When records are randomly interleaved, consecutive repeated values may be relatively uncommon.

When data is organized by status, longer runs become possible.

This creates a connection between physical ordering and compression effectiveness.

However, sorting by status might worsen date-based data skipping.

Physical ordering is a multi-objective decision involving:

| Objective                   | Candidate ordering                       |
| --------------------------- | ---------------------------------------- |
| Date-range elimination      | Posting date                             |
| Tenant-specific reports     | Tenant ID, posting date                  |
| Long status runs            | Payment status                           |
| Merchant-specific analytics | Merchant ID                              |
| Historical lifecycle        | Partition date, then analytical ordering |

There is no universally optimal columnstore ordering.

# **6. Bit packing and delta encoding**

## **6.1 Bit packing**

Suppose a numeric column contains values from zero through seven.

An ordinary 32-bit integer representation requires four bytes per value.

Only three bits are theoretically necessary to represent this range.

```
0 → 000
1 → 001
2 → 010
3 → 011
4 → 100
5 → 101
6 → 110
7 → 111
```

Eight 32-bit values consume:

\\[ 8\times32=256\text{ bits} \\]

Packed:

\\[ 8\times3=24\text{ bits} \\]

Modeled ratio:

\\[ 256/24=10.67 \\]

## **6.2 Frame-of-reference encoding**

A segment contains:

```
1,000,000
1,000,001
1,000,004
1,000,007
```

Store a base:

```
Base = 1,000,000
```

Encode offsets:

```
0, 1, 4, 7
```

Only three bits per offset are needed in this small example.

For numeric segments with narrow value ranges, this can be much more economical than storing full-width integers.

## **6.3 Delta encoding**

Suppose timestamps or sequence numbers are ordered.

```
1,000,000
1,000,003
1,000,006
1,000,010
1,000,013
```

Store an initial value followed by differences:

```
Initial value: 1,000,000

Deltas:
3, 3, 4, 3
```

The differences may require substantially fewer bits than the original values.

## **6.4 Delta-of-delta encoding**

For regularly spaced observations:

```
1000, 1010, 1020, 1030, 1040
```

First-order deltas:

```
10, 10, 10, 10
```

Second-order deltas:

```
0, 0, 0
```

This is particularly useful as a conceptual model for regularly sampled time-series data.

It is not a claim that SQL Server, PostgreSQL or MySQL applies this encoding to every timestamp column.

## **6.5 Compression strategy comparison**

| Encoding                    | Suitable pattern                             |
| --------------------------- | -------------------------------------------- |
| Dictionary                  | Repeated strings and categorical values      |
| RLE                         | Long consecutive runs                        |
| Bit packing                 | Small integer ranges                         |
| Frame of reference          | Narrow numeric ranges with large base values |
| Delta encoding              | Ordered values with small differences        |
| General-purpose compression | Broader repeated byte patterns               |

Real columnar formats can combine encodings and compression codecs.

Apache Parquet, for example, specifies dictionary encoding, hybrid run-length/bit-packed representation and several delta encodings.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://parquet.apache.org\&sz=32)

Parquet



## **6.6 Compression versus CPU trade-off**

Compression reduces bytes transferred but introduces encoding or decoding work.

Suppose:

```
Uncompressed input: 100 GB
Compressed input: 20 GB
Storage throughput: 2 GB/sec
Additional decoding cost: 8 seconds
```

Uncompressed storage component:

\\[ 100/2=50\text{ seconds} \\]

Compressed storage component:

\\[ 20/2=10\text{ seconds} \\]

Conservative nonoverlapping compressed model:

\\[ 10+8=18\text{ seconds} \\]

Even with decoding cost, the modeled operation is substantially faster.

However, when data is already memory-resident and the workload is CPU-bound, expensive compression can provide a different trade-off.

Measure compressed scan performance rather than optimizing only the compression ratio.

# **7. SQL Server columnstore architecture**

Among our three reference database engines, SQL Server provides a native columnstore index implementation integrated with its relational optimizer and execution engine.

## **7.1 Clustered columnstore index (CCI)**

A clustered columnstore index becomes the primary storage representation of the table.

```
CREATE CLUSTERED COLUMNSTORE INDEX CCI_PaymentFact

ON dbo.PaymentFact;
```

Conceptually:

```
PaymentFact
    ├── Compressed rowgroup 1
    ├── Compressed rowgroup 2
    ├── Compressed rowgroup 3
    ├── Delta rowgroups
    └── Deleted-row tracking
```

Typical use cases:

- Large analytical fact tables.
- Historical financial ledger reporting.
- Data warehouses.
- Bulk-loaded transaction history.
- Scan-intensive analytical workloads.

A table cannot simultaneously have a clustered B-tree index and a clustered columnstore index as its primary storage structure.

However, supported SQL Server versions allow secondary rowstore B-tree indexes on a CCI table.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **7.2 Nonclustered columnstore index (NCCI)**

A nonclustered columnstore index maintains an additional column-oriented representation of selected table columns.

```
CREATE NONCLUSTERED COLUMNSTORE INDEX NCCI_PaymentAnalytics

ON dbo.Payments
(
    payment_date,
    merchant_id,
    currency_code,
    payment_status,
    amount
);
```

The base table retains its rowstore structure.

This is a native SQL Server approach to operational analytics.

## **7.3 CCI versus NCCI**

| Characteristic                   | CCI                               | NCCI                                      |
| -------------------------------- | --------------------------------- | ----------------------------------------- |
| Primary table storage            | Column-oriented                   | Row-oriented base table                   |
| Additional copy of selected data | Not in the same sense             | Yes                                       |
| Point lookups                    | May benefit from secondary B-tree | Base B-tree remains available             |
| Analytical scans                 | Excellent candidate               | Excellent when needed columns are covered |
| Transaction maintenance overhead | Depends on modification pattern   | Base table plus NCCI maintenance          |
| Typical workload                 | Warehouse fact table              | Mixed OLTP and operational analytics      |

## **7.4 Filtered nonclustered columnstore**

Suppose completed payments are rarely modified, while pending payments change frequently.

```
CREATE NONCLUSTERED COLUMNSTORE INDEX NCCI_CompletedPayments

ON dbo.Payments
(
    payment_date,
    merchant_id,
    currency_code,
    amount,
    payment_status
)

WHERE payment_status = 'completed';
```

This creates an analytical representation of the completed population.

Potential advantages:

```
Smaller analytical index
Reduced maintenance for excluded records
Better isolation of mutable transaction states
Efficient historical reporting
```

The optimizer must establish that the query can be answered using the filtered population.

A report that requires all payment statuses cannot simply use this filtered index as its complete source.

## **7.5 Cross-engine comparison**

| Feature                             | SQL Server                 | PostgreSQL 18 core                            | MySQL 8.4 InnoDB                               |
| ----------------------------------- | -------------------------- | --------------------------------------------- | ---------------------------------------------- |
| Native clustered columnstore index  | Yes                        | No                                            | No                                             |
| Native additional columnstore index | Yes                        | No                                            | No                                             |
| Native rowstore B-tree              | Yes                        | Yes                                           | Yes                                            |
| Analytical acceleration             | Columnstore and batch mode | Parallel execution, BRIN and other mechanisms | Rowstore optimization                          |
| Additional columnar options         | Integrated                 | Extensions and external engines               | HeatWave secondary engine in supported service |

PostgreSQL extensions and MySQL HeatWave must not be confused with native SQL Server columnstore indexes.

# **8. Rowgroups, delta stores, tuple mover and deleted rows**

SQL Server columnstore must reconcile two opposing requirements:

```
Efficient compressed analytical storage
                 versus
Frequent individual INSERT, UPDATE and DELETE operations
```

## **8.1 Rowgroup size**

A SQL Server columnstore rowgroup can contain up to:

\\[ 1,048,576=2^{20}\text{ rows} \\]

The actual compressed rowgroup can be smaller due to load boundaries, memory limitations, dictionary limitations and other engine decisions.

For one billion rows, the theoretical minimum number of rowgroups at maximum capacity is:

\\[ \left\lceil\frac{1000000000}{1048576}\right\rceil=954 \\]

If the average compressed rowgroup contains only 100,000 rows:

\\[ 1000000000/100000=10000 \\]

Many undersized rowgroups can introduce additional metadata, scheduling and compression overhead.

## **8.2 Rowgroup lifecycle**

\#chatgpt-mermaid-\_r_802\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_802\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_802\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_802\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_802\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_802\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_802\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_802\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_802\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_802\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_802\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_802\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_802\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_802\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_802\_ p{margin:0;}#chatgpt-mermaid-\_r_802\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_802\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_802\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_802\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_802\_ .label text,#chatgpt-mermaid-\_r_802\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_802\_ .node rect,#chatgpt-mermaid-\_r_802\_ .node circle,#chatgpt-mermaid-\_r_802\_ .node ellipse,#chatgpt-mermaid-\_r_802\_ .node polygon,#chatgpt-mermaid-\_r_802\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_802\_ .rough-node .label text,#chatgpt-mermaid-\_r_802\_ .node .label text,#chatgpt-mermaid-\_r_802\_ .image-shape .label,#chatgpt-mermaid-\_r_802\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_802\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_802\_ .rough-node .label,#chatgpt-mermaid-\_r_802\_ .node .label,#chatgpt-mermaid-\_r_802\_ .image-shape .label,#chatgpt-mermaid-\_r_802\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_802\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_802\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_802\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_802\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_802\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_802\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_802\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_802\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_802\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_802\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_802\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_802\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_802\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_802\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_802\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_802\_ .icon-shape,#chatgpt-mermaid-\_r_802\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_802\_ .icon-shape p,#chatgpt-mermaid-\_r_802\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_802\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_802\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_802\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_802\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_802\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_802\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_802\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_802\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_802\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_802\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_802\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_802\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_802\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_802\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_802\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_802\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_802\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_802\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_802\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_802\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_802\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_802\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_802\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_802\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_802\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_802\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_802\_ .node rect,#chatgpt-mermaid-\_r_802\_ .node circle,#chatgpt-mermaid-\_r_802\_ .node ellipse,#chatgpt-mermaid-\_r_802\_ .node polygon,#chatgpt-mermaid-\_r_802\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_802\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_802\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_802\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_802\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_802\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Individual or small-batchinsertsOPEN delta rowgroupCLOSED delta rowgroupTuple mover or eligiblemaintenanceCOMPRESSED rowgroupEligible bulk loadDeleted-row trackingMerge or rebuild whereappropriateReorganized compressedrepresentation

The delta store is a write-friendly rowstore structure that temporarily holds data before compression.

The tuple mover processes eligible delta rowgroups.

Newer SQL Server releases also provide background merge behavior for qualifying rowgroups.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **8.3 Delta stores**

Suppose an application inserts a single payment:

```
INSERT INTO dbo.PaymentFact
(
    payment_id,
    merchant_id,
    payment_date,
    currency_code,
    amount
)
VALUES
(
    90001,
    1001,
    '20261201',
    'SGD',
    250.00
);
```

For a CCI table, a small insert generally enters an applicable delta rowgroup instead of immediately creating a compressed one-row columnar segment.

Why?

Compressing every individual record independently would be highly inefficient.

The engine accumulates a suitable population before performing compression.

## **8.4 Bulk loading**

For eligible clustered columnstore bulk-loading paths, sufficiently large batches can load directly into compressed rowgroups.

An important SQL Server threshold is 102,400 rows, subject to applicable loading conditions.

| Load pattern                                   | Potential physical result                         |
| ---------------------------------------------- | ------------------------------------------------- |
| Individual inserts                             | Delta-store accumulation                          |
| Small batches                                  | Delta-store accumulation                          |
| Eligible bulk batches of at least 102,400 rows | Direct compressed loading possible                |
| Batches near rowgroup capacity                 | Better opportunity for large compressed rowgroups |

Parallel workers, partitions and load distribution can affect the effective batch sizes received by individual rowgroups.

For example, a 400,000-row import split across eight partitions might deliver only 50,000 rows to each partition.

The total import size alone does not guarantee direct compression.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **8.5 DELETE and UPDATE behavior**

Compressed columnstore records are not necessarily physically removed immediately when deleted.

The engine maintains deleted-row information to exclude logically deleted records from query results.

Updates to compressed records generally involve delete/insert-style maintenance.

### **Compressed rowgroup with deleted records**

Live records

Logically deleted

Logical deletion does not necessarily reclaim compressed storage immediately. Queries must respect visibility and deletion information.

## **8.6 Deleted-row percentage calculation**

Suppose a compressed rowgroup contains:

```
Total rows: 1,000,000
Deleted rows: 300,000
```

Live records:

\\[ 1000000-300000=700000 \\]

Deleted percentage:

\\[ 300000/1000000=30\\% \\]

The rowgroup may require processing or storage work associated with its original physical population while returning only live records.

The performance impact depends on the physical implementation, scan behavior and other rowgroup conditions.

## **8.7 SQL Server physical rowgroup diagnostics**

```
SELECT
    OBJECT_NAME(object_id) AS table_name,

    index_id,
    partition_number,
    row_group_id,
    state_desc,
    total_rows,
    deleted_rows,

    100.0 * deleted_rows
        / NULLIF(total_rows, 0)
        AS deleted_percent,

    size_in_bytes / 1048576.0
        AS size_mib,

    trim_reason_desc

FROM sys.dm_db_column_store_row_group_physical_stats

WHERE object_id =
      OBJECT_ID('dbo.PaymentFact')

ORDER BY
    partition_number,
    row_group_id;
```

Illustrative result:

| Rowgroup | State      | Total rows | Deleted | Trim reason     |
| -------- | ---------- | ---------- | ------- | --------------- |
| 0        | COMPRESSED | 1,048,576  | 1,000   | NO_TRIM         |
| 1        | COMPRESSED | 820,000    | 350,000 | BULKLOAD        |
| 2        | COMPRESSED | 95,000     | 0       | DICTIONARY_SIZE |
| 3        | CLOSED     | 1,048,576  | 0       | —               |
| 4        | OPEN       | 25,000     | 0       | —               |

Important investigations:

- Why did compressed rowgroups remain small?
- Are many rows logically deleted?
- Are closed delta groups accumulating?
- Does one partition have significantly worse rowgroup quality?
- Is loading activity fragmented into small batches?

The DMV exposes these states and compression-trimming reasons.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **8.8 Rowgroup summary query**

```
SELECT
    partition_number,

    state_desc,

    COUNT(*) AS rowgroup_count,

    SUM(total_rows) AS physical_rows,

    SUM(deleted_rows) AS deleted_rows,

    AVG(CONVERT(FLOAT, total_rows))
        AS average_rows_per_group,

    SUM(size_in_bytes) / 1048576.0
        AS total_mib

FROM sys.dm_db_column_store_row_group_physical_stats

WHERE object_id =
      OBJECT_ID('dbo.PaymentFact')

GROUP BY
    partition_number,
    state_desc

ORDER BY
    partition_number,
    state_desc;
```

This provides a better fleet-level view than examining individual rowgroups one at a time.

## **8.9 Columnstore maintenance**

For a controlled SQL Server laboratory:

```
ALTER INDEX CCI_PaymentFact

ON dbo.PaymentFact

REORGANIZE

WITH
(
    COMPRESS_ALL_ROW_GROUPS = ON
);
```

This requests compression of eligible delta rowgroups in addition to applicable reorganize behavior.

Another option:

```
ALTER INDEX CCI_PaymentFact

ON dbo.PaymentFact

REBUILD;
```

Rebuilding is potentially resource-intensive.

Evaluate:

| Factor                 | Why it matters                   |
| ---------------------- | -------------------------------- |
| Deleted-row population | Compression and scan efficiency  |
| Rowgroup fill          | Metadata and compression quality |
| Delta-rowgroup backlog | Uncompressed analytical access   |
| Partition size         | Maintenance scope                |
| Maintenance workspace  | Memory and storage capacity      |
| Log generation         | Recovery and replication load    |
| Concurrent OLTP        | Transaction latency impact       |

Do not apply ordinary B-tree fragmentation thresholds mechanically to columnstore indexes.

Columnstore quality requires different physical measurements.

# **9. Segment elimination and ordered columnstore indexes**

Columnar projection reduces the number of columns read.

Segment elimination reduces the number of horizontal row populations that need to be examined.

These optimizations are multiplicative when both apply.

## **9.1 Min/max metadata**

Consider four rowgroups organized by payment date.

| Rowgroup | Minimum date | Maximum date |
| -------- | ------------ | ------------ |
| RG1      | January 1    | January 31   |
| RG2      | February 1   | February 28  |
| RG3      | March 1      | March 31     |
| RG4      | April 1      | April 30     |

Query:

```
SELECT SUM(amount)
FROM dbo.PaymentFact
WHERE payment_date >= '20260301'
  AND payment_date < '20260401';
```

The engine can potentially eliminate RG1, RG2 and RG4 using applicable metadata.

### **Segment elimination by date range**

**January**Jan 01 – Jan 31

Eliminated

**February**Feb 01 – Feb 28

Eliminated

**March**Mar 01 – Mar 31

Read

**April**Apr 01 – Apr 30

Eliminated

Only the rowgroup whose date range overlaps the query needs further examination.

## **9.2 Overlapping segment ranges**

Now consider randomly ordered records.

| Rowgroup | Minimum date | Maximum date |
| -------- | ------------ | ------------ |
| RG1      | January 1    | December 31  |
| RG2      | January 2    | December 30  |
| RG3      | January 1    | December 30  |
| RG4      | January 3    | December 31  |

Every rowgroup overlaps March.

Min/max metadata cannot establish that any of these rowgroups is irrelevant.

The individual records can still be filtered, but segment elimination becomes ineffective.

## **9.3 Why random ordering destroys range skipping**

Under a simplified model with N independent values uniformly distributed between zero and one:

\\[ E[\min]=\frac{1}{N+1} \\]

\\[ E[\max]=\frac{N}{N+1} \\]

For a rowgroup containing one million randomly distributed dates, the expected minimum approaches the beginning of the overall date range, while the maximum approaches its end.

Each segment therefore tends to cover almost the entire range.

This explains mathematically why clustering related values improves min/max pruning.

## **9.4 Ordered SQL Server columnstore**

SQL Server 2022 introduced ordered clustered columnstore indexes. SQL Server 2025 also expands ordered-columnstore capabilities to supported nonclustered designs.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



Example:

```
CREATE CLUSTERED COLUMNSTORE INDEX CCI_PaymentFact

ON dbo.PaymentFact

ORDER
(
    payment_date,
    merchant_id
);
```

Run this on a suitable table without an incompatible existing clustered index, or use the applicable index conversion/rebuild syntax.

Ordering improves the opportunity for segment elimination, particularly on the leading ordering column.

Important: an ordered columnstore index is not a B-tree providing an unconditional globally sorted query result.

Parallel creation, incremental loads and subsequent modifications can produce overlapping segment ranges.

Always use `ORDER BY` when SQL result ordering is required.

## **9.5 Inspect column segments**

```
SELECT
    p.partition_number,

    s.segment_id,

    c.name AS column_name,

    s.row_count,

    s.encoding_type,

    s.min_data_id,

    s.max_data_id,

    s.on_disk_size / 1048576.0
        AS segment_mib

FROM sys.column_store_segments s

JOIN sys.partitions p
    ON p.partition_id = s.partition_id

JOIN sys.columns c
    ON c.object_id = p.object_id
   AND c.column_id = s.column_id

WHERE p.object_id =
      OBJECT_ID('dbo.PaymentFact')

ORDER BY
    p.partition_number,
    s.segment_id,
    c.column_id;
```

`min_data_id` and `max_data_id` represent internal metadata values. They should not always be interpreted directly as the original application-domain value without considering encoding and data type.

The catalog exposes one segment entry for each applicable column within a compressed rowgroup.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **9.6 Inspect actual query elimination**

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT
    SUM(amount)

FROM dbo.PaymentFact

WHERE payment_date >= '20260301'

  AND payment_date < '20260401';
```

Illustrative statistics:

```
Before ordering:
    Segment reads: 960
    Segment skipped: 0

After ordering:
    Segment reads: 83
    Segment skipped: 877
```

Modeled elimination ratio:

\\[ 877/960=91.35\\% \\]

Use actual execution-plan properties and the relevant `STATISTICS IO` evidence to establish what occurred.

## **9.7 Interactive segment-elimination simulator**

### **Physical ordering and segment elimination**

Date-ordered dataRandomly ordered data

First month

**3**

Requested months

**1**

RG 1

Jan

Skip

RG 2

Feb

Skip

RG 3

Mar

Read

RG 4

Apr

Skip

RG 5

May

Skip

RG 6

Jun

Skip

RG 7

Jul

Skip

RG 8

Aug

Skip

RG 9

Sep

Skip

RG 10

Oct

Skip

RG 11

Nov

Skip

RG 12

Dec

Skip

Rowgroups read

# **1/12**

Rowgroups eliminated

# **91.7%**

Teaching model with one perfectly ordered rowgroup per month versus fully overlapping rowgroup metadata.

## **9.8 Partition pruning versus segment elimination**

Recall Lesson 18:

```
Table partition pruning
        ↓
Selected monthly partitions
        ↓
Columnstore rowgroup elimination
        ↓
Selected column segments
        ↓
Predicate filtering
        ↓
Final qualifying rows
```

Each level reduces a different category of work.

| Optimization        | Physical scope                   |
| ------------------- | -------------------------------- |
| Partition pruning   | Table partitions                 |
| Segment elimination | Compressed rowgroups or segments |
| Column projection   | Required attributes              |
| Predicate pushdown  | Qualifying records               |
| Aggregate pushdown  | Intermediate result population   |

The best analytical plans combine several of these mechanisms.

# **10. Batch-mode execution and vectorization**

Columnstore describes how data is physically stored.

Batch mode describes how execution operators process data.

These are related but independent concepts.

A rowstore table can benefit from vectorized execution, and a columnar table can still participate in operators that execute in row mode.

## **10.1 Traditional row-at-a-time execution**

Recall the Volcano iterator model from Lesson 02.

A simplified row-oriented execution pipeline:

```
Aggregate.Next()
    ↓
Filter.Next()
    ↓
Scan.Next()
    ↓
Return one qualifying record
```

Conceptual implementation:

```
total = 0while True:    row = scan.next()    if row is None:        break    if row.status == "completed":        total += row.amount
```

For large scans, potential overhead includes:

```
Repeated function calls
Repeated operator transitions
Per-row branching
Tuple interpretation
Expression evaluation
Memory access
```

Some of this overhead can be optimized by the engine, but the row-at-a-time abstraction creates opportunities for batch processing.

## **10.2 Batch-oriented execution**

Instead of returning one record per operator call, a batch-oriented operator returns a collection of values.

```
Aggregate.NextBatch()
    ↓
Filter.NextBatch()
    ↓
Scan.NextBatch()
    ↓
Return a batch of qualifying values
```

Conceptual implementation:

```
total = 0while True:    batch = scan.next_batch()    if batch is None:        break    mask = batch.status == COMPLETED    total += sum(batch.amount[mask])
```

This enables the engine to amortize operator overhead across many values.

## **10.3 Internal operator diagram**

**Row mode**

Row Scan

One row

Filter

One row

Aggregate

Repeated operator interactions.

**Batch mode**

Batch Scan

Many values

Batch Filter

Many values

Batch Aggregate

Amortized operator interactions.

## **10.4 Batch-processing calculation**

Suppose a scan processes 100 million rows.

Assume:

```
Modeled per-operator invocation overhead: 30 ns
Batch capacity: 900 rows
```

Row mode:

\\[ 100M\times30ns=3\text{ seconds} \\]

Batch mode invocation count:

\\[ \left\lceil100000000/900\right\rceil =111112 \\]

Modeled batch invocation overhead:

\\[ 111112\times30ns\approx0.00333\text{ seconds} \\]

This does not mean the complete query becomes 900 times faster.

The actual engine still performs decoding, filtering, aggregation, memory access and other computation. This calculation isolates only one modeled source of operator overhead.

## **10.5 SQL Server batch mode**

SQL Server supports batch-mode execution for eligible analytical operators.

Common examples include:

| Operator               | Batch-mode opportunity         |
| ---------------------- | ------------------------------ |
| Columnstore Index Scan | Column-oriented scan           |
| Filter                 | Evaluate groups of values      |
| Hash Match Join        | Batch-oriented build/probe     |
| Hash Match Aggregate   | Group-state updates            |
| Sort                   | Applicable batch sorting       |
| Window Aggregate       | Analytical window calculations |

Beginning with SQL Server 2019, eligible queries can also use batch mode on rowstore under suitable compatibility settings, including compatibility level 150 and later.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **10.6 Inspect execution mode in SQL Server**

Consider:

```
SELECT
    merchant_id,

    SUM(amount) AS total_amount

FROM dbo.PaymentFact

GROUP BY merchant_id;
```

Illustrative row-mode plan:

```
Hash Match (Aggregate)
    Actual Execution Mode: Row

    -> Table Scan
         Actual Execution Mode: Row
```

Illustrative batch-mode plan:

```
Hash Match (Aggregate)
    Actual Execution Mode: Batch

    -> Columnstore Index Scan
         Actual Execution Mode: Batch
```

Inspect the following properties in SSMS:

| Property                 | Interpretation                     |
| ------------------------ | ---------------------------------- |
| Actual Execution Mode    | Row or Batch                       |
| Estimated Execution Mode | Optimizer's anticipated mode       |
| Actual Number of Rows    | Operator output population         |
| Actual Number of Batches | Applicable batch-processing count  |
| Actual Rows Read         | Physical candidate population      |
| Actual CPU Time          | Applicable runtime CPU information |
| Spill warnings           | Workspace overflow evidence        |

Do not assume that an execution plan containing a columnstore scan runs every operator in batch mode.

## **10.7 Batch mode on rowstore experiment**

In a disposable SQL Server database with suitable compatibility level:

```
ALTER DATABASE SCOPED CONFIGURATION

SET BATCH_MODE_ON_ROWSTORE = ON;
```

Execute a large analytical aggregation against a rowstore table.

Then compare a query-specific disabled-batch-mode variant:

```
SELECT
    merchant_id,

    SUM(amount)

FROM dbo.PaymentFact_Row

GROUP BY merchant_id

OPTION
(
    USE HINT('DISALLOW_BATCH_MODE')
);
```

Compare actual execution modes, CPU, elapsed time and memory usage.

The optimizer may not choose batch mode for small or unsuitable queries even when the feature is enabled.

## **10.8 Cross-engine distinction**

| Engine                         | Execution architecture                                                         |
| ------------------------------ | ------------------------------------------------------------------------------ |
| SQL Server                     | Native row-mode and batch-mode operators                                       |
| PostgreSQL 18 core             | Primarily tuple-oriented execution with parallel query and other optimizations |
| MySQL 8.4 InnoDB               | Iterator-based execution with engine-specific optimizations                    |
| PostgreSQL columnar extensions | Depends on extension and executor integration                                  |
| MySQL HeatWave                 | Separate analytical execution engine                                           |

Do not equate PostgreSQL `Parallel Seq Scan` with SQL Server batch-mode execution.

Parallelism answers **how many workers process the query**. Vectorization answers **how each worker processes values**.

# **11. SIMD, CPU cache locality and memory bandwidth**

Analytical database performance is often constrained by how efficiently data reaches and moves through the CPU.

## **11.1 CPU memory hierarchy**

Conceptual hierarchy. Cache sizes, latency and bandwidth depend on the CPU and infrastructure configuration.

Database optimization should consider both the storage-device scan and the data movement inside the processor.

## **11.2 Cache-line utilization**

Assume:

```
CPU cache line: 64 bytes
Logical row width: 256 bytes
Required analytical value: 8 bytes
```

A row-oriented scan may touch one or more cache lines per record to access the required value.

If the amount values are stored contiguously in an array:

\\[ 64/8=8 \\]

One 64-byte cache line can contain eight amount values.

For a narrow analytical scan, contiguous layout can improve the useful-data fraction of cache-line transfers.

The exact benefit depends on row layout, access patterns, prefetching and cache reuse.

## **11.3 Array of structures versus structure of arrays**

Row-oriented representation resembles an array of structures:

```
struct Payment {
    long payment_id;
    long merchant_id;
    int status;
    double amount;
};

Payment rows[N];
```

Column-oriented representation resembles a structure of arrays:

```
struct PaymentColumns {
    long payment_ids[N];
    long merchant_ids[N];
    int statuses[N];
    double amounts[N];
};
```

For:

```
SUM(amount) WHERE status = completed
```

The second representation allows the processor to traverse contiguous status and amount arrays.

This is favorable for many vectorized execution strategies.

## **11.4 SIMD — Single Instruction, Multiple Data**

A scalar comparison processes individual values:

```
amount[0] > 100
amount[1] > 100
amount[2] > 100
amount[3] > 100
```

SIMD-capable execution can apply one vector comparison to multiple values.

### **Conceptual SIMD comparison: amount > 100**

Input vector

20

150

90

300

110

40

500

80

Vector compare against 100

Selection mask

0

1

0

1

1

0

1

0

The mask identifies matching positions. Actual vector width and instruction selection depend on hardware, data types and the execution engine.

## **11.5 SIMD width calculation**

For a hypothetical 256-bit SIMD instruction:

| Element width | Values per vector |
| ------------- | ----------------- |
| 8 bits        | 32                |
| 16 bits       | 16                |
| 32 bits       | 8                 |
| 64 bits       | 4                 |

For a 512-bit vector, these lane counts double.

This is not a guarantee of equivalent overall speedup. Branching, dependencies, decoding, memory bandwidth and unsupported operations can limit performance.

## **11.6 Financial decimal arithmetic**

Be particularly careful with analytical monetary values.

Changing:

```
DECIMAL(19,4)
```

to an approximate floating-point representation merely to improve SIMD throughput can change financial results.

A scaled-integer representation may be appropriate when the application precisely defines:

```
Currency and scale
Rounding rules
Maximum amount
Aggregate overflow behavior
Conversion semantics
```

Financial correctness must remain independent of the physical optimization.

## **11.7 Memory bandwidth bound**

Suppose an analytical scan processes 40 GB of memory-resident data.

Effective memory bandwidth:

```
20 GB/sec
```

Idealized memory-transfer lower bound:

\\[ 40/20=2\text{ seconds} \\]

If compression reduces the transferred data to 10 GB:

\\[ 10/20=0.5\text{ seconds} \\]

However, decompression may consume additional CPU.

Analytical engines must optimize both bytes transferred and cycles required per processed value.

## **11.8 Roofline-style analytical model**

Let:

```
Compute capacity: 20 billion operations/sec
Memory bandwidth: 10 GB/sec
Arithmetic intensity: operations per byte
```

Modeled operation throughput:

\\[ P=\min(P\_{\text{compute}},B\_{\text{memory}}\times I) \\]

### **Analytical memory-versus-compute model**

Arithmetic intensity

**0.5 ops/byte**

Effective memory bandwidth

**10 GB/s**

Compute throughput ceiling

**20 Gops/s**

Modeled operation throughput

# **5.0**

Gops/s

Dominant modeled limit

# **Memory bandwidth**

Conceptual roofline-style model. Database workloads also involve branching, decompression, synchronization and cache-level bandwidth limits.

# **12. Late materialization**

Late materialization postpones reconstruction or retrieval of unnecessary column values until after early filtering has reduced the candidate population.

## **12.1 Query example**

```
SELECT
    merchant_id,

    SUM(amount)

FROM payments

WHERE payment_status = 'completed'

  AND currency_code = 'SGD'

GROUP BY merchant_id;
```

The filtering predicates require:

```
payment_status
currency_code
```

The grouping and aggregation require:

```
merchant_id
amount
```

A column-oriented executor can potentially evaluate the filters before materializing all required output attributes.

## **12.2 Internal execution example**

### **Late materialization pipeline**

C = completed, P = pending, F = failed. This is a conceptual selection-vector implementation, not an assertion that every engine uses this exact structure.

## **12.3 Cost calculation**

Suppose:

```
Input rows: 100 million
Predicate columns: 4 bytes per row
Remaining required attributes: 32 bytes per row
Qualifying selectivity: 1%
```

Early materialization:

\\[ 100M(4+32)=3.6\text{ GB} \\]

Idealized late materialization:

\\[ 100M(4)+1M(32) \\]

\\[ =400MB+32MB=432MB \\]

Reduction:

\\[ 3.6/0.432=8.33 \\]

This models values materialized or processed, not guaranteed physical storage traffic.

Actual readers may still need to fetch and decode complete compressed pages or segments before extracting qualifying positions.

## **12.4 When late materialization is less useful**

Late materialization can become less effective when:

| Condition                            | Reason                                       |
| ------------------------------------ | -------------------------------------------- |
| Almost all records qualify           | Little population reduction                  |
| Random selected positions            | Poor locality during value gathering         |
| Very small row width                 | Reconstruction overhead may dominate         |
| Large portions of the table required | Most columns must eventually be processed    |
| Unsupported expressions              | Earlier decoding or materialization required |

The optimizer or execution engine must balance filtering benefit against deferred-access overhead.

# **13. Zone maps and data-skipping metadata**

A zone map summarizes the values contained in a physical storage region.

## **13.1 Example zone map**

| Storage unit | Minimum amount | Maximum amount |
| ------------ | -------------- | -------------- |
| Block A      | 1              | 100            |
| Block B      | 101            | 500            |
| Block C      | 501            | 1,000          |
| Block D      | 1,001          | 10,000         |

Query:

```
WHERE amount > 8000
```

Blocks A, B and C cannot qualify.

Block D must be examined further.

## **13.2 Overlap test**

For an inclusive stored interval \\([m,M]\\) and a query range \\([L,U)\\), the unit can be skipped if:

\\[ M\<L \\]

or:

\\[ m\ge U \\]

Otherwise, the intervals may overlap.

Overlap does not establish that qualifying records actually exist.

## **13.3 False-positive reads**

Consider a block containing:

```
Values: 1, 2, 3, 10000
```

Its metadata:

```
Minimum = 1
Maximum = 10000
```

Query:

```
WHERE amount = 5000
```

Min/max metadata cannot eliminate the block, even though no record equals 5,000.

The block is a false-positive candidate from the metadata filter.

This is a lossy elimination mechanism.

## **13.4 Comparison of skipping mechanisms**

| Mechanism                       | Summary scope                       |
| ------------------------------- | ----------------------------------- |
| SQL Server columnstore metadata | Compressed segments and rowgroups   |
| PostgreSQL BRIN min/max         | Heap-page ranges                    |
| Parquet row-group statistics    | Column chunks within row groups     |
| Parquet page indexes            | Applicable smaller page populations |
| Lakehouse manifest statistics   | Files and partitions                |

All share a common architectural idea: use a compact summary to avoid accessing data regions that cannot qualify.

They differ substantially in storage format, indexing behavior and execution integration.

# **14. Predicate pushdown and aggregation pushdown**

Pushdown is the principle of executing an operation as close to its underlying data as the architecture permits.

In analytical systems, pushdown can eliminate millions of unnecessary intermediate records.

## **14.1 Predicate pushdown**

Consider:

```
SELECT
    merchant_id,
    SUM(amount)

FROM payment_fact

WHERE payment_status = 'completed'

GROUP BY merchant_id;
```

A less efficient physical pipeline could produce a large population from the scan and evaluate the predicate in a separate operator.

A more efficient implementation may evaluate eligible predicates during the scan itself.

**Separate filtering**

Scan

100M rows

Filter

5M rows

Aggregate

**Predicate pushdown**

Scan + Filter

5M rows

Aggregate

Fewer records leave the scan operator.

Both plans can produce the same relational result.

The difference is the volume of work transferred between operators.

## **14.2 Aggregation pushdown**

SQL Server columnstore supports eligible aggregate processing within the scan operator.

Example:

```
SELECT
    SUM(amount_minor) AS total_amount_minor

FROM dbo.PaymentFact;
```

Without local aggregation:

```
Stream / Hash Aggregate
    ↑
100 million values
    ↑
Columnstore Index Scan
```

With eligible aggregate pushdown:

```
Final Aggregate
    ↑
Compact partial results
    ↑
Columnstore Index Scan
    └── Local aggregate processing
```

This can reduce operator-to-operator data movement and exploit the physical representation more effectively.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Aggregate pushdown is subject to eligibility conditions, including supported aggregate functions, data types, expressions and execution strategies.

## **14.3 SQL Server aggregate-pushdown example**

Use a scaled-integer analytical amount for this experiment:

```
SELECT
    MIN(amount_minor) AS minimum_amount,

    MAX(amount_minor) AS maximum_amount,

    SUM(amount_minor) AS total_amount,

    COUNT_BIG(amount_minor) AS amount_count

FROM dbo.PaymentFact_Column;
```

Inspect the actual Columnstore Index Scan properties.

Look for:

```
Actual Number of Locally Aggregated Rows
Actual Number of Rows
Actual Execution Mode
Actual Number of Rows Read
```

A scan that processes 100 million physical values but returns compact partial aggregation state can be substantially more efficient than forwarding every individual value.

Do not infer aggregate pushdown solely from the existence of a columnstore scan.

## **14.4 Pushdown limitations**

Compare:

```
SELECT SUM(amount_minor)
FROM dbo.PaymentFact_Column;
```

With:

```
SELECT SUM
(
    CASE
        WHEN amount_minor > 100000
        THEN amount_minor
        ELSE 0
    END
)
FROM dbo.PaymentFact_Column;
```

The second expression introduces conditional scalar computation.

Depending on the engine and execution plan, it may not qualify for the same low-level aggregate optimization.

This does not mean conditional aggregation is bad SQL. It means that physical operator eligibility depends on the specific expression.

## **14.5 Distinguish four different optimization levels**

| Optimization         | Primary effect                                |
| -------------------- | --------------------------------------------- |
| Metadata elimination | Avoid reading irrelevant storage units        |
| Predicate pushdown   | Reject unwanted records near the data         |
| Late materialization | Delay processing of unneeded attributes       |
| Aggregate pushdown   | Reduce intermediate records to compact states |

These mechanisms can work together.

# **15. PostgreSQL analytical execution and BRIN indexes**

PostgreSQL 18 does not provide a native general-purpose columnstore table implementation comparable to SQL Server CCI.

Nevertheless, its native rowstore architecture offers several important analytical optimization mechanisms.

## **15.1 Native analytical tools**

| Mechanism                | Purpose                                                |
| ------------------------ | ------------------------------------------------------ |
| Parallel Sequential Scan | Distribute heap scanning across workers                |
| Parallel Hash Join       | Parallelize eligible join processing                   |
| Partial Aggregate        | Compute worker-local aggregate states                  |
| Gather / Gather Merge    | Combine worker results                                 |
| Finalize Aggregate       | Merge aggregate states                                 |
| BRIN                     | Skip irrelevant physical block ranges                  |
| Partition pruning        | Exclude irrelevant table partitions                    |
| Materialized views       | Persist expensive relational results                   |
| JIT compilation          | Reduce expression-evaluation overhead where beneficial |

These mechanisms address different resource bottlenecks.

## **15.2 BRIN — Block Range Index**

Recall the BRIN introduction from Lesson 14.

BRIN stores summaries for ranges of physically adjacent heap pages instead of maintaining one conventional B-tree entry for every indexed record.

### **BRIN internal architecture**

BRIN identifies candidate heap ranges. Records from those ranges still require applicable predicate rechecking.

BRIN is particularly economical for very large append-oriented tables whose indexed values correlate with physical record placement.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **15.3 Create a BRIN index**

```
CREATE INDEX ix_payment_fact_date_brin

ON payment_fact

USING BRIN(payment_date)

WITH
(
    pages_per_range = 128,

    autosummarize = on
);
```

Assuming PostgreSQL's usual 8 KiB page size:

\\[ 128\times8192=1048576\text{ bytes} \\]

Each summary represents approximately 1 MiB of logical heap-page capacity.

The actual data population per range depends on row width and page utilization.

## **15.4 BRIN size calculation**

Suppose:

```
Heap size: 128 GiB
Heap page size: 8 KiB
Pages per BRIN range: 128
```

Heap-page count:

\\[ 128\times2^{30}/8192 =16,777,216 \\]

Number of summarized ranges:

\\[ 16777216/128=131072 \\]

If a teaching model assumes 40 bytes of summary state per range:

\\[ 131072\times40 =5,242,880\text{ bytes} \\]

Approximately 5 MiB of modeled summary payload before index-page and metadata overhead.

That is why BRIN can be dramatically smaller than a conventional per-record B-tree index.

This does not imply that BRIN retrieves individual records as precisely as a B-tree.

## **15.5 BRIN execution-plan investigation**

```
EXPLAIN
(
    ANALYZE,
    BUFFERS
)

SELECT
    SUM(amount)

FROM payment_fact

WHERE payment_date >= DATE '2026-03-01'

  AND payment_date < DATE '2026-04-01';
```

Illustrative plan:

```
Aggregate
  -> Bitmap Heap Scan on payment_fact
       Recheck Cond:
         payment_date >= '2026-03-01'
         AND payment_date < '2026-04-01'

       Rows Removed by Index Recheck: 12000

       Heap Blocks: lossy=18000

       -> Bitmap Index Scan
            on ix_payment_fact_date_brin
```

Interpretation:

| Property                      | Meaning                                     |
| ----------------------------- | ------------------------------------------- |
| Bitmap Index Scan             | BRIN identifies candidate ranges            |
| Bitmap Heap Scan              | Read applicable heap pages                  |
| Recheck Cond                  | Verify exact predicate on candidate records |
| Rows Removed by Index Recheck | False-positive candidate records            |
| Heap Blocks: lossy            | Block-level bitmap representation           |

A lossy bitmap is expected with BRIN. It is not necessarily evidence of insufficient `work_mem`.

This distinguishes BRIN's naturally lossy range summaries from bitmap lossification caused by memory pressure in other access paths.

## **15.6 Physical correlation**

Inspect PostgreSQL statistics:

```
SELECT
    attname,

    correlation,

    n_distinct

FROM pg_stats

WHERE schemaname = 'public'

  AND tablename = 'payment_fact'

  AND attname = 'payment_date';
```

A correlation close to +1 or −1 indicates strong physical-order correlation for the sampled attribute.

A value close to zero suggests weak linear physical correlation.

The statistic is useful for investigation, although it does not fully describe every local range's min/max quality.

## **15.7 BRIN maintenance**

Manually summarize previously unsummarized ranges:

```
SELECT brin_summarize_new_values
(
    'ix_payment_fact_date_brin'::regclass
);
```

New heap ranges must receive appropriate summaries for effective skipping. PostgreSQL provides automatic and manual summarization mechanisms.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **15.8 BRIN versus B-tree versus columnstore**

| Characteristic         | B-tree                  | BRIN                                   | Columnstore                            |
| ---------------------- | ----------------------- | -------------------------------------- | -------------------------------------- |
| Point lookup           | Excellent               | Usually unsuitable                     | Depends on secondary access            |
| Narrow range scan      | Excellent candidate     | Suitable with physical correlation     | Suitable with data skipping            |
| Index/storage overhead | Per-record entries      | Compact range summaries                | Compressed analytical representation   |
| Column projection      | Covering index possible | Heap pages still accessed              | Native column-oriented access          |
| Exact versus lossy     | Precise index entries   | Range candidates require recheck       | Metadata pruning followed by filtering |
| Broad aggregation      | Can be expensive        | Useful only if substantial ranges skip | Major analytical use case              |

**BRIN provides data skipping, not columnar storage.**

That distinction matters when comparing PostgreSQL with SQL Server columnstore.

## **15.9 PostgreSQL parallel aggregation**

```
EXPLAIN
(
    ANALYZE,
    BUFFERS,
    SETTINGS
)

SELECT
    merchant_id,

    SUM(amount)

FROM payment_fact

GROUP BY merchant_id;
```

Possible plan:

```
Finalize HashAggregate
    -> Gather
         Workers Planned: 4
         Workers Launched: 4

         -> Partial HashAggregate
              -> Parallel Seq Scan
                   on payment_fact
```

Each eligible worker computes local aggregate states.

The final aggregate combines the worker states into the required result.

Parallel aggregation depends on the aggregate and query shape. For example, PostgreSQL 18 documents restrictions involving aggregate `DISTINCT`, aggregate-local ordering and grouping sets.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **15.10 Parallel analytical workload trade-off**

Suppose four workers each process 25 million records.

Under perfect distribution:

```
Total records: 100 million
Records per worker: 25 million
```

But if the workers compete for the same saturated memory bandwidth or storage device, adding workers may provide little further improvement.

The principles from Lessons 07, 11, 12 and 18 still apply:

```
CPU efficiency
+ memory workspace
+ storage throughput
+ worker coordination
+ skew
= realized analytical performance
```

# **16. PostgreSQL columnar extensions**

PostgreSQL supports extensibility through table access methods, foreign data wrappers and planner/executor extensions.

This allows additional analytical storage or execution mechanisms to be integrated with a PostgreSQL environment.

## **16.1 Architectural options**

| Option                       | Approach                                                  |
| ---------------------------- | --------------------------------------------------------- |
| PostgreSQL core              | Heap tables, BRIN, parallel execution                     |
| Citus Columnar               | Extension-provided column-oriented table access           |
| Timescale analytical storage | Extension-managed time-oriented analytical representation |
| External analytical engine   | Query or replicate data into a separate engine            |
| Foreign data wrapper         | Access externally stored data through SQL                 |

Extension capabilities vary by release, supported PostgreSQL version, workload and deployment model.

## **16.2 Citus Columnar**

Citus provides a columnar table access method through its extension ecosystem.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://github.com\&sz=32)

GitHub+1



A basic example in an environment where the compatible extension is installed and configured:

```
CREATE EXTENSION IF NOT EXISTS citus;
```

```
CREATE TABLE payment_fact_columnar
(
    payment_id BIGINT,

    payment_date DATE,

    merchant_id BIGINT,

    currency_code CHAR(3),

    amount NUMERIC(19,4),

    payment_status VARCHAR(20)
)

USING columnar;
```

Load historical records:

```
INSERT INTO payment_fact_columnar

SELECT
    payment_id,
    payment_date,
    merchant_id,
    currency_code,
    amount,
    payment_status

FROM payment_fact;
```

Inspect:

```
EXPLAIN
(
    ANALYZE,
    BUFFERS
)

SELECT
    merchant_id,

    SUM(amount)

FROM payment_fact_columnar

WHERE payment_date >= DATE '2026-03-01'

  AND payment_date < DATE '2026-04-01'

GROUP BY merchant_id;
```

The exact plan nodes and diagnostic fields depend on the installed extension.

## **16.3 Extension storage versus execution**

An important engineering distinction:

```
Installing columnar storage
    does not necessarily imply
a completely vectorized distributed query executor.
```

An extension can provide compressed column-oriented storage while retaining some parts of PostgreSQL's ordinary tuple-oriented execution.

Therefore, benchmark:

```
Storage footprint
Column projection
Predicate skipping
Execution CPU
Parallel execution
Supported DML
Transaction behavior
Index availability
Backup and recovery
```

Do not assume that every PostgreSQL columnar extension implements the same capabilities as SQL Server columnstore.

## **16.4 Hot and cold historical data**

A useful architectural pattern is:

Recent payment records may require frequent modifications. Historical settled records may be more suitable for compressed analytical storage.

This strategy must account for reversals, historical corrections and legal retention requirements.

# **17. MySQL analytical execution and HeatWave**

MySQL InnoDB is fundamentally a row-oriented transactional storage engine.

Native MySQL can execute analytical SQL, but ordinary InnoDB does not provide the same native columnstore index and batch-mode architecture as SQL Server.

## **17.1 Native MySQL analytical optimization**

Consider:

```
SELECT
    merchant_id,

    SUM(amount)

FROM payment_fact

WHERE payment_date >= '2026-03-01'

  AND payment_date < '2026-04-01'

GROUP BY merchant_id;
```

Candidate covering index:

```
CREATE INDEX ix_payment_fact_date_merchant_amount

ON payment_fact
(
    payment_date,
    merchant_id,
    amount
);
```

Possible actual plan:

```
Aggregate using temporary table
    -> Covering index range scan
         on payment_fact
         using ix_payment_fact_date_merchant_amount
```

The optimizer may instead choose a full scan or another access strategy if the selected date population is sufficiently broad.

## **17.2 Why covering indexes are not columnstore**

A covering secondary index can provide a narrow row-oriented representation containing only the required attributes.

This can significantly reduce access work.

However, its storage still differs from a collection of independently encoded column arrays.

| Property                        | Covering B-tree                  | Columnar storage                 |
| ------------------------------- | -------------------------------- | -------------------------------- |
| Narrow physical projection      | Yes                              | Yes                              |
| Independent per-column encoding | Not its fundamental architecture | Fundamental capability           |
| Point/range navigation          | Natural strength                 | Depends on implementation        |
| Vectorized compressed scan      | Not guaranteed                   | Common analytical optimization   |
| Maintain ordered key access     | Yes                              | Not necessarily globally ordered |

## **17.3 MySQL HeatWave architecture**

HeatWave provides an additional analytical query-processing engine in supported MySQL HeatWave environments.

It uses the secondary engine name `RAPID`.

\#chatgpt-mermaid-\_r_89j\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_89j\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_89j\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_89j\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_89j\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89j\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_89j\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_89j\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_89j\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_89j\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_89j\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_89j\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_89j\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_89j\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_89j\_ p{margin:0;}#chatgpt-mermaid-\_r_89j\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89j\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89j\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89j\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_89j\_ .label text,#chatgpt-mermaid-\_r_89j\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89j\_ .node rect,#chatgpt-mermaid-\_r_89j\_ .node circle,#chatgpt-mermaid-\_r_89j\_ .node ellipse,#chatgpt-mermaid-\_r_89j\_ .node polygon,#chatgpt-mermaid-\_r_89j\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_89j\_ .rough-node .label text,#chatgpt-mermaid-\_r_89j\_ .node .label text,#chatgpt-mermaid-\_r_89j\_ .image-shape .label,#chatgpt-mermaid-\_r_89j\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_89j\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_89j\_ .rough-node .label,#chatgpt-mermaid-\_r_89j\_ .node .label,#chatgpt-mermaid-\_r_89j\_ .image-shape .label,#chatgpt-mermaid-\_r_89j\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_89j\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_89j\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_89j\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_89j\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_89j\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_89j\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_89j\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_89j\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_89j\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_89j\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_89j\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89j\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89j\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_89j\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89j\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_89j\_ .icon-shape,#chatgpt-mermaid-\_r_89j\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_89j\_ .icon-shape p,#chatgpt-mermaid-\_r_89j\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_89j\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_89j\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_89j\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_89j\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_89j\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_89j\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_89j\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_89j\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_89j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_89j\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_89j\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_89j\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_89j\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_89j\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_89j\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_89j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_89j\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_89j\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_89j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_89j\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_89j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_89j\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_89j\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_89j\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_89j\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_89j\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_89j\_ .node rect,#chatgpt-mermaid-\_r_89j\_ .node circle,#chatgpt-mermaid-\_r_89j\_ .node ellipse,#chatgpt-mermaid-\_r_89j\_ .node polygon,#chatgpt-mermaid-\_r_89j\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_89j\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_89j\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_89j\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_89j\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_89j\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application SQLMySQL DB SystemEligible for analytical offload?InnoDB executionHeatWave analytical engineInnoDB dataInitial loading and changepropagationDistributed analyticalprocessingResultNoYes

The InnoDB system remains the transactional source. The additional analytical representation is loaded and maintained through the service's supported mechanisms.

This is an example of HTAP through physically differentiated execution resources.

## **17.4 Define the HeatWave secondary engine**

In a compatible and provisioned HeatWave environment:

```
ALTER TABLE payment_fact

SECONDARY_ENGINE = RAPID;
```

Load:

```
ALTER TABLE payment_fact

SECONDARY_LOAD;
```

Newer guided-load mechanisms may perform some configuration automatically.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



These commands require a supported HeatWave service. They are not expected to work on an ordinary standalone MySQL Community Server installation.

## **17.5 Verify query offload**

```
SET SESSION use_secondary_engine = ON;
```

```
EXPLAIN

SELECT
    merchant_id,

    SUM(amount)

FROM payment_fact

GROUP BY merchant_id;
```

Relevant output:

```
Using secondary engine RAPID
```

The HeatWave documentation identifies this as evidence that the query is eligible for secondary-engine processing.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



For stricter testing:

```
SET SESSION use_secondary_engine = FORCED;
```

In this mode, an eligible query must use the secondary engine or fail rather than silently falling back.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **17.6 InnoDB versus HeatWave benchmark**

Baseline:

```
SET SESSION use_secondary_engine = OFF;
```

Execute and time:

```
SELECT
    merchant_id,
    currency_code,

    SUM(amount) AS total_amount

FROM payment_fact

WHERE payment_date >= '2026-01-01'

GROUP BY
    merchant_id,
    currency_code;
```

Analytical-engine experiment:

```
SET SESSION use_secondary_engine = FORCED;
```

Execute the same query and compare:

| Metric                   | InnoDB                     | HeatWave                             |
| ------------------------ | -------------------------- | ------------------------------------ |
| Result correctness       | Validate                   | Validate                             |
| Execution duration       | Measure                    | Measure                              |
| Transactional-server CPU | Measure                    | Measure                              |
| Analytical capacity      | Not applicable in same way | Measure                              |
| Data freshness           | Transactional snapshot     | Verify applicable service guarantees |
| Query offload            | No                         | Confirm                              |

Use equivalent source data and comparable measurement conditions.

## **17.7 Change propagation**

HeatWave maintains the analytical representation using its supported data-loading and change-propagation facilities.

If propagation fails, analytical data can become stale and applicable queries may no longer be offloaded.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



Therefore, monitor more than analytical execution duration.

Also monitor:

```
Table loading state
Change-propagation status
Offload eligibility
Fallback frequency
Source transaction latency
Analytical memory capacity
Query errors
```

A query completing successfully does not establish that it used the intended analytical engine.

# **18. Star schema and snowflake schema**

Analytical performance is not determined by storage format alone.

The logical data model determines join complexity, intermediate cardinality and aggregation correctness.

## **18.1 Fact table**

A fact table represents business events or measurements at a defined grain.

For a payment warehouse:

```
One fact row = one recorded payment transaction
```

Possible measures:

```
Gross payment amount
Processing fee
Settlement amount
Exchange-rate-adjusted amount
Payment count
```

The grain must be explicitly established before defining dimensions and aggregates.

For example, one payment transaction is not necessarily the same business event as one ledger entry or one settlement line.

## **18.2 Dimension tables**

Dimensions describe the context of fact records.

| Dimension       | Example attributes                |
| --------------- | --------------------------------- |
| Date            | Year, month, accounting period    |
| Merchant        | Industry, region, merchant tier   |
| Customer        | Segment, residency classification |
| Currency        | Currency code, minor-unit scale   |
| Payment channel | Card, transfer, mobile            |
| Product         | Product category, product family  |
| Status          | Completed, reversed, failed       |

## **18.3 Star schema architecture**

The star model makes analytical filtering and grouping predictable.

## **18.4 Snowflake schema**

A snowflake schema further normalizes dimension hierarchies.

\#chatgpt-mermaid-\_r_8bc\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8bc\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8bc\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8bc\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8bc\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8bc\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8bc\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8bc\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8bc\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8bc\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8bc\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8bc\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8bc\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8bc\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8bc\_ p{margin:0;}#chatgpt-mermaid-\_r_8bc\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8bc\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8bc\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8bc\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8bc\_ .label text,#chatgpt-mermaid-\_r_8bc\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8bc\_ .node rect,#chatgpt-mermaid-\_r_8bc\_ .node circle,#chatgpt-mermaid-\_r_8bc\_ .node ellipse,#chatgpt-mermaid-\_r_8bc\_ .node polygon,#chatgpt-mermaid-\_r_8bc\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8bc\_ .rough-node .label text,#chatgpt-mermaid-\_r_8bc\_ .node .label text,#chatgpt-mermaid-\_r_8bc\_ .image-shape .label,#chatgpt-mermaid-\_r_8bc\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8bc\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8bc\_ .rough-node .label,#chatgpt-mermaid-\_r_8bc\_ .node .label,#chatgpt-mermaid-\_r_8bc\_ .image-shape .label,#chatgpt-mermaid-\_r_8bc\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8bc\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8bc\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8bc\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8bc\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8bc\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8bc\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8bc\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8bc\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8bc\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8bc\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8bc\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8bc\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8bc\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8bc\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8bc\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8bc\_ .icon-shape,#chatgpt-mermaid-\_r_8bc\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8bc\_ .icon-shape p,#chatgpt-mermaid-\_r_8bc\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8bc\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8bc\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8bc\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8bc\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8bc\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8bc\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8bc\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8bc\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8bc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8bc\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8bc\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8bc\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8bc\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8bc\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8bc\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8bc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8bc\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8bc\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8bc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8bc\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8bc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8bc\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8bc\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8bc\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8bc\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8bc\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8bc\_ .node rect,#chatgpt-mermaid-\_r_8bc\_ .node circle,#chatgpt-mermaid-\_r_8bc\_ .node ellipse,#chatgpt-mermaid-\_r_8bc\_ .node polygon,#chatgpt-mermaid-\_r_8bc\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8bc\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8bc\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8bc\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8bc\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8bc\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}FactPaymentDimMerchantDimIndustryDimCityDimCountryDimDateDimCurrency

Advantages include reduced dimension redundancy and explicit hierarchy relationships.

Trade-offs include additional joins and potentially more complex optimizer decisions.

## **18.5 Star versus snowflake**

| Dimension               | Star                     | Snowflake                     |
| ----------------------- | ------------------------ | ----------------------------- |
| Dimension normalization | Often denormalized       | More normalized               |
| Query simplicity        | Higher                   | Lower                         |
| Join count              | Usually lower            | Usually higher                |
| Dimension storage       | Potential redundancy     | Reduced redundancy            |
| Hierarchy maintenance   | Can duplicate attributes | Explicit relationships        |
| BI usability            | Often easier             | May require semantic modeling |

Do not denormalize blindly. Large dimensions, frequently changing attributes and complex hierarchies may justify a normalized structure.

## **18.6 Portable warehouse schema**

The following logical schema works with modest engine-specific adjustments:

```
CREATE TABLE dim_merchant
(
    merchant_key BIGINT PRIMARY KEY,
    merchant_id BIGINT NOT NULL,
    merchant_name VARCHAR(100) NOT NULL,
    region_code VARCHAR(10) NOT NULL,
    industry_code VARCHAR(20) NOT NULL
);
```

```
CREATE TABLE fact_payment
(
    payment_id BIGINT NOT NULL,
    merchant_key BIGINT NOT NULL,
    payment_date DATE NOT NULL,
    customer_id BIGINT NOT NULL,
    currency_code CHAR(3) NOT NULL,
    payment_status VARCHAR(20) NOT NULL,
    amount DECIMAL(19,4) NOT NULL,
    fee DECIMAL(19,4) NOT NULL
);
```

For SQL Server, create a CCI on the fact table and suitable B-tree access on dimensions.

For PostgreSQL, evaluate range partitioning, BRIN and suitable dimension-key indexes.

For MySQL InnoDB, evaluate covering indexes, partition pruning where compatible and analytical offloading where available.

The example intentionally separates logical fact grain from the physical index and constraint design.

## **18.7 Slowly changing dimensions**

Suppose merchant 1001 changes region from Singapore to Malaysia.

Two possible reporting policies:

| Policy | Result                                                                     |
| ------ | -------------------------------------------------------------------------- |
| Type 1 | Overwrite dimension attribute; history uses current region                 |
| Type 2 | Maintain historical dimension versions; facts reference applicable version |

Type 2 conceptual dimension:

```
CREATE TABLE dim_merchant_history
(
    merchant_key BIGINT PRIMARY KEY,
    merchant_id BIGINT NOT NULL,
    region_code VARCHAR(10) NOT NULL,
    valid_from DATE NOT NULL,
    valid_to DATE NOT NULL,
    is_current SMALLINT NOT NULL
);
```

Example records:

| Merchant key | Merchant ID | Region | Valid from | Valid to   |
| ------------ | ----------- | ------ | ---------- | ---------- |
| 501          | 1001        | SG     | 2025-01-01 | 2026-07-01 |
| 502          | 1001        | MY     | 2026-07-01 | 9999-12-31 |

A payment from March 2026 should reference key 501 if the report requires historical attribution.

Joining facts to merchant business ID without accounting for dimension versions can duplicate fact records.

This is another example of the many-to-many fan-out problem from Lesson 15.

# **19. Star joins and bitmap filters**

A star join commonly combines a very large fact table with much smaller dimensions.

## **19.1 Example query**

```
SELECT
    m.industry_code,

    f.currency_code,

    SUM(f.amount) AS total_amount

FROM fact_payment f

JOIN dim_merchant m

    ON m.merchant_key = f.merchant_key

WHERE m.region_code = 'SG'

  AND f.payment_date >= '2026-01-01'

  AND f.payment_date < '2027-01-01'

  AND f.payment_status = 'completed'

GROUP BY
    m.industry_code,
    f.currency_code;
```

Suppose:

```
Fact rows: 1 billion
Merchant dimension rows: 500,000
Merchants qualifying for SG: 10,000
```

The filtered dimension represents only:

\\[ 10000/500000=2\\% \\]

of merchant identities.

If fact distribution were uniform across merchant identities, approximately 2% of fact rows would match this dimension filter.

Real banking workloads are typically skewed, so this estimate must be checked against actual data.

## **19.2 Conventional hash join**

```
Filter merchant dimension
    ↓
Build hash table of qualifying merchants

Scan fact table
    ↓
Probe hash table
    ↓
Retain matching payments
    ↓
Aggregate
```

If the fact scan produces every candidate row before the join, significant data movement may occur.

## **19.3 Bitmap filtering**

A bitmap or probabilistic membership filter can be constructed from the qualifying dimension keys.

The fact scan or upstream operator uses that filter to reject many keys before the full join.

For an approximate membership filter, false positives are permitted because the exact join verifies them. False negatives would incorrectly eliminate qualifying rows and therefore are not acceptable in a correct implementation.

## **19.4 Bitmap-filter cost calculation**

Assume:

```
Fact population: 1 billion
True matching rows: 20 million
Nonmatching rows: 980 million
Modeled filter false-positive rate: 1%
```

False-positive candidates:

\\[ 980M\times0.01=9.8M \\]

Rows forwarded to exact join:

\\[ 20M+9.8M=29.8M \\]

Intermediate-population reduction:

\\[ 1-\frac{29.8M}{1B}=97.02\\% \\]

The filter itself still examines eligible keys. This primarily models reduced downstream join work, not elimination of all scan work.

## **19.5 Bloom-filter theory**

A commonly studied approximate membership structure is the Bloom filter.

Its modeled false-positive probability is:

\\[ p\approx(1-e^{-kn/m})^k \\]

Where:

| Symbol  | Meaning                          |
| ------- | -------------------------------- |
| \\(m\\) | Number of bits in the filter     |
| \\(n\\) | Number of inserted keys          |
| \\(k\\) | Number of hash positions per key |

For 10 bits per key and seven hash positions:

\\[ p\approx(1-e^{-0.7})^7 \approx0.82\\% \\]

This is general probabilistic-filter theory, not a claim that SQL Server's bitmap filters always use this exact Bloom-filter configuration.

## **19.6 SQL Server star-join plan**

Illustrative plan:

```
Hash Match (Aggregate) [Batch]
    |
Hash Match (Inner Join) [Batch]
    |
    +-- Dimension Index Scan
    |      Predicate: region_code = 'SG'
    |      Bitmap creation / build input
    |
    +-- Columnstore Index Scan
           FactPayment
           Date and status predicates
           Applicable bitmap predicate
```

Inspect:

```
Build-side cardinality
Probe-side cardinality
Bitmap-filter placement
Actual rows read
Rows emitted from scan
Execution mode
Hash join spill behavior
```

SQL Server can also use applicable batch-mode bitmap filtering on rowstore access paths.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **19.7 PostgreSQL and MySQL distinctions**

PostgreSQL `Bitmap Index Scan`, `BitmapAnd` and `BitmapOr` normally describe access-path bitmap operations over heap locations.

They are not simply equivalent to a dimension-key runtime filter in a distributed star join.

MySQL InnoDB's Index Merge and other access-path mechanisms are also different from an analytical engine's runtime join-filter implementation.

For PostgreSQL core and MySQL InnoDB, investigate:

- Filtered dimension access.
- Join order and build-side selection.
- Fact-table pruning.
- Covering access paths.
- Preaggregation.
- Actual input and output cardinalities.

# **20. GROUPING SETS, ROLLUP and CUBE**

Analytical systems often require multiple levels of aggregation from the same fact population.

For example:

```
Revenue by region and currency
Revenue by region
Revenue by currency
Grand total
```

A financial caveat: a grand total across currencies is meaningful only after conversion to a defined common reporting currency or when the query population contains one currency.

For the following examples, assume all values are denominated in SGD.

## **20.1 Example data**

| Region | Channel  | Amount (SGD) |
| ------ | -------- | ------------ |
| SG     | Card     | 100          |
| SG     | Transfer | 200          |
| MY     | Card     | 300          |
| MY     | Transfer | 400          |

## **20.2 Ordinary GROUP BY**

```
SELECT
    region_code,
    channel_code,
    SUM(amount) AS total_amount
FROM analytical_payments
GROUP BY
    region_code,
    channel_code;
```

Returns four detail groups.

## **20.3 GROUPING SETS**

SQL Server and PostgreSQL:

```
SELECT
    region_code,
    channel_code,

    SUM(amount) AS total_amount

FROM analytical_payments

GROUP BY GROUPING SETS
(
    (region_code, channel_code),

    (region_code),

    (channel_code),

    ()
);
```

Expected result, ignoring output order:

| Region | Channel  | Total (SGD) |
| ------ | -------- | ----------- |
| SG     | Card     | 100         |
| SG     | Transfer | 200         |
| MY     | Card     | 300         |
| MY     | Transfer | 400         |
| SG     | NULL     | 300         |
| MY     | NULL     | 700         |
| NULL   | Card     | 400         |
| NULL   | Transfer | 600         |
| NULL   | NULL     | 1,000       |

Each grouping set defines one requested aggregation level.

## **20.4 ROLLUP**

```
SELECT
    region_code,
    channel_code,

    SUM(amount)

FROM analytical_payments

GROUP BY ROLLUP
(
    region_code,
    channel_code
);
```

Conceptually equivalent to:

```
GROUP BY GROUPING SETS
(
    (region_code, channel_code),
    (region_code),
    ()
)
```

It produces:

```
Region + channel details
Region subtotals
Grand total
```

It does not produce independent channel subtotals.

## **20.5 CUBE**

```
SELECT
    region_code,
    channel_code,

    SUM(amount)

FROM analytical_payments

GROUP BY CUBE
(
    region_code,
    channel_code
);
```

A cube generates every subset of the specified grouping dimensions.

For D independent dimensions:

\\[ \text{Grouping sets}=2^D \\]

| Dimensions | ROLLUP levels | CUBE grouping sets |
| ---------- | ------------- | ------------------ |
| 2          | 3             | 4                  |
| 4          | 5             | 16                 |
| 8          | 9             | 256                |
| 10         | 11            | 1,024              |

The number of grouping sets can grow exponentially.

## **20.6 Cube internal structure**

## **20.7 Cardinality upper-bound calculation**

Assume a full cube over:

```
Regions: 10
Currencies: 8
Channels: 5
```

If every combination exists, the maximum total group population across all grouping sets is:

\\[ (10+1)(8+1)(5+1) =594 \\]

This is the product of each dimension's cardinality plus one, representing the aggregated-away dimension.

For high-cardinality dimensions, the population can become much larger.

Use only the grouping sets required by the reporting contract.

## **20.8 Distinguishing subtotal NULLs**

Suppose the original data itself contains a NULL region.

The NULL generated for a subtotal is not necessarily the same as a real data NULL.

Use `GROUPING`:

```
SELECT
    region_code,

    GROUPING(region_code) AS is_region_total,

    SUM(amount)

FROM analytical_payments

GROUP BY ROLLUP(region_code);
```

Conceptually:

```
GROUPING(region_code) = 0
    Actual grouping value, possibly NULL.

GROUPING(region_code) = 1
    Dimension aggregated away.
```

SQL Server also provides `GROUPING_ID` for multiple grouping attributes; PostgreSQL supports a multiargument `GROUPING` bitmask.

## **20.9 MySQL 8.4 syntax**

For ordinary MySQL InnoDB:

```
SELECT
    region_code,
    channel_code,

    SUM(amount) AS total_amount

FROM analytical_payments

GROUP BY
    region_code,
    channel_code

WITH ROLLUP;
```

MySQL 8.4 supports this rollup syntax.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



To construct the full two-dimensional cube portably in ordinary MySQL, use explicit aggregation branches:

```
SELECT
    region_code,
    channel_code,
    SUM(amount) AS total_amount,
    0 AS grouping_level

FROM analytical_payments

GROUP BY region_code, channel_code

UNION ALL

SELECT
    region_code,
    NULL,
    SUM(amount),
    1

FROM analytical_payments

GROUP BY region_code

UNION ALL

SELECT
    NULL,
    channel_code,
    SUM(amount),
    2

FROM analytical_payments

GROUP BY channel_code

UNION ALL

SELECT
    NULL,
    NULL,
    SUM(amount),
    3

FROM analytical_payments;
```

This can require multiple input scans unless intermediate results are materialized or preaggregated.

HeatWave supports additional grouping capabilities according to its service version and secondary-engine eligibility. Those should not be assumed to exist in ordinary MySQL InnoDB.

## **20.10 Execution-plan comparison**

| Engine     | Potential physical operators                                                      |
| ---------- | --------------------------------------------------------------------------------- |
| SQL Server | Hash Match Aggregate, Sort, Stream Aggregate and grouping-related plan structures |
| PostgreSQL | GroupAggregate, HashAggregate, MixedAggregate, Sort                               |
| MySQL      | Grouping/temporary-table processing, sorting, multiple UNION ALL branches         |

One native grouping-sets statement does not guarantee that the optimizer performs exactly one inexpensive aggregation pass.

Inspect the actual plan, memory requirements and intermediate group counts.

# **21. Approximate aggregation and HyperLogLog**

Exact analytical queries can become expensive when they require maintaining very large distinct sets.

## **21.1 Exact distinct counting**

```
SELECT COUNT(DISTINCT customer_id)
FROM fact_payment;
```

A common exact strategy involves:

```
Scan qualifying customer identifiers
    ↓
Build distinct hash set or sort
    ↓
Deduplicate
    ↓
Count unique values
```

Suppose:

```
Input records: 1 billion
Distinct customers: 50 million
Modeled hash-entry footprint: 40 bytes
```

Distinct-state memory:

\\[ 50M\times40=2\text{ GB} \\]

This excludes allocator overhead, resizing and other execution state.

Under memory pressure, exact distinct processing can spill or require multi-stage distributed deduplication.

## **21.2 HyperLogLog principle**

HyperLogLog (HLL) is a probabilistic cardinality-estimation algorithm.

It estimates the number of distinct values without retaining every value.

A conceptual algorithm:

1. Apply a suitable hash function to each input value.
2. Use some hash bits to select a register.
3. Use the remaining hash bits to observe a leading-zero pattern.
4. Retain a maximum observation per register.
5. Estimate cardinality from the register distribution.

The intuition is that unusually rare hash patterns become more likely as the distinct population grows.

## **21.3 Internal register diagram**

### **HyperLogLog teaching model**

Hashed identifier

0

1

1

0

0

0

0

1

0

1

1

0

First 3 bits: 011**Register 3**

Remaining leading zeros: 4**Rank 5**

Update register using maximum observed rank

**2**

0

**1**

1

**3**

2

**5**

3

**1**

4

**4**

5

**2**

6

**3**

7

Real HLL implementations include estimator corrections and representation optimizations.

## **21.4 Relative standard error**

The commonly used approximate asymptotic relative standard error for standard HLL is:

\\[ RSE\approx\frac{1.04}{\sqrt m} \\]

Where m is the number of registers.

For \\(m=16384\\):

\\[ RSE\approx\frac{1.04}{128}=0.008125 \\]

Approximately 0.8125%.

This is a statistical error measure, not a deterministic maximum error guarantee.

## **21.5 Interactive HLL memory and error model**

### **HyperLogLog precision calculator**

Register precision p

**14 bits**

True distinct population for comparison

**50,000,000**

Registers

# **16,384**

Relative standard error

# **0.813%**

Modeled register storage

# **12.00 KiB**

One-standard-error scale

# **±406,250**

Assumes six bits per register and the conventional HLL error approximation. Actual algorithms, bias corrections, small-cardinality behavior and physical representations differ.

At 16,384 registers and six bits per register:

\\[ 16384\times6/8=12288\text{ bytes} \\]

That is 12 KiB of modeled register storage compared with the earlier 2 GB exact-set model.

The important benefit is bounded sketch size rather than a promise of exact counts.

## **21.6 Distributed HLL merging**

Compatible HLL sketches can be combined by taking register-wise maxima.

```
Shard A registers: [2, 5, 1, 3]
Shard B registers: [4, 2, 6, 1]

Merged registers:  [4, 5, 6, 3]
```

This estimates the cardinality of the union.

It is substantially more useful than adding approximate distinct counts from separate shards, which would double-count overlapping identities.

Sketches must use compatible hashing, register configuration and encoding conventions.

## **21.7 SQL Server approximate distinct counting**

```
SELECT
    merchant_id,

    APPROX_COUNT_DISTINCT(customer_id)
        AS estimated_customers

FROM dbo.PaymentFact_Column

GROUP BY merchant_id;
```

Exact comparison:

```
SELECT
    merchant_id,

    COUNT_BIG(DISTINCT customer_id)
        AS exact_customers

FROM dbo.PaymentFact_Column

GROUP BY merchant_id;
```

Microsoft documents a 2% error bound with 97% probability for its `APPROX_COUNT_DISTINCT` implementation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



This function returns an estimate, not an exposed reusable HLL register state.

Do not sum its scalar outputs across overlapping populations.

## **21.8 PostgreSQL HLL extension**

An appropriately installed `hll` extension can provide reusable sketches.

Illustrative extension-specific SQL:

```
CREATE EXTENSION IF NOT EXISTS hll;
```

```
SELECT
    merchant_id,

    hll_cardinality
    (
        hll_add_agg
        (
            hll_hash_bigint(customer_id)
        )
    ) AS estimated_customers

FROM payment_fact

GROUP BY merchant_id;
```

Check the installed extension release and supported functions.

PostgreSQL core does not provide these `hll_*` functions automatically.

## **21.9 MySQL approximation**

Ordinary MySQL 8.4 InnoDB does not provide a general native HyperLogLog aggregate equivalent to SQL Server `APPROX_COUNT_DISTINCT`.

Options include:

```
Maintaining sketches in application or analytical services
Using a compatible external analytical engine
Implementing appropriate extension-specific functionality
```

Use exact `COUNT(DISTINCT ...)` when approximate computation is not available or not permitted.

## **21.10 Financial use-case decision matrix**

| Business operation                      | Approximation suitability                      |
| --------------------------------------- | ---------------------------------------------- |
| Exploratory monthly active users        | Often appropriate                              |
| Approximate customer reach              | Often appropriate                              |
| Capacity estimation                     | Often appropriate                              |
| Exploratory fraud-feature distributions | Potentially appropriate with validation        |
| Official account count                  | Depends on reporting requirements; often exact |
| Regulatory customer population          | Generally use required exact definition        |
| Reconciliation totals                   | Exact                                          |
| Ledger balance                          | Exact                                          |
| Payment settlement amount               | Exact                                          |

Approximation must be part of an explicit business accuracy contract.

# **22. Analytical window functions**

Recall Lesson 05: window functions compute values across related rows without necessarily collapsing the input into fewer output records.

They are particularly important in financial analytics.

## **22.1 Running ledger balance**

Assume:

```
One row represents one posted ledger entry.
signed_amount contains its accounting sign.
entry_id provides a deterministic tie-breaker.
```

Portable SQL:

```
SELECT
    account_id,

    posting_date,

    entry_id,

    signed_amount,

    SUM(signed_amount) OVER
    (
        PARTITION BY account_id

        ORDER BY posting_date, entry_id

        ROWS BETWEEN
            UNBOUNDED PRECEDING
            AND CURRENT ROW
    ) AS running_balance

FROM ledger_entries;
```

The explicit `ROWS` frame is important.

A default peer-sensitive `RANGE` frame may produce different results when multiple entries share the same ordering value.

## **22.2 Physical execution pipeline**

\#chatgpt-mermaid-\_r_8fv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8fv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8fv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8fv\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8fv\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8fv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8fv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8fv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8fv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8fv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8fv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8fv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8fv\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8fv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8fv\_ p{margin:0;}#chatgpt-mermaid-\_r_8fv\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8fv\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8fv\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8fv\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8fv\_ .label text,#chatgpt-mermaid-\_r_8fv\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8fv\_ .node rect,#chatgpt-mermaid-\_r_8fv\_ .node circle,#chatgpt-mermaid-\_r_8fv\_ .node ellipse,#chatgpt-mermaid-\_r_8fv\_ .node polygon,#chatgpt-mermaid-\_r_8fv\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8fv\_ .rough-node .label text,#chatgpt-mermaid-\_r_8fv\_ .node .label text,#chatgpt-mermaid-\_r_8fv\_ .image-shape .label,#chatgpt-mermaid-\_r_8fv\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8fv\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8fv\_ .rough-node .label,#chatgpt-mermaid-\_r_8fv\_ .node .label,#chatgpt-mermaid-\_r_8fv\_ .image-shape .label,#chatgpt-mermaid-\_r_8fv\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8fv\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8fv\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8fv\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8fv\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8fv\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8fv\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8fv\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8fv\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8fv\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8fv\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8fv\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8fv\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8fv\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8fv\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8fv\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8fv\_ .icon-shape,#chatgpt-mermaid-\_r_8fv\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8fv\_ .icon-shape p,#chatgpt-mermaid-\_r_8fv\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8fv\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8fv\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8fv\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8fv\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8fv\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8fv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8fv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8fv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8fv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8fv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8fv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8fv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8fv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8fv\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8fv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8fv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8fv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8fv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8fv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8fv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8fv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8fv\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8fv\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8fv\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8fv\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8fv\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8fv\_ .node rect,#chatgpt-mermaid-\_r_8fv\_ .node circle,#chatgpt-mermaid-\_r_8fv\_ .node ellipse,#chatgpt-mermaid-\_r_8fv\_ .node polygon,#chatgpt-mermaid-\_r_8fv\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8fv\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8fv\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8fv\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8fv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8fv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Columnstore or rowstorescanFilter eligible entriesSort by account and postingorderDetect account partitionboundariesWindow state accumulationOutput running balances

The sorting requirement can dominate the execution cost.

Even with efficient columnar scanning, the executor may need to produce the required window ordering.

## **22.3 Window execution comparison**

| Engine     | Potential operators                                                              |
| ---------- | -------------------------------------------------------------------------------- |
| SQL Server | Sort, Segment, Sequence Project, Window Aggregate, Window Spool                  |
| PostgreSQL | Sort, Incremental Sort, WindowAgg                                                |
| MySQL      | Sorting and window-iterator processing, applicable internal temporary structures |

The exact operator selection depends on the function, frame, access path and database version.

## **22.4 Running-balance correctness problem**

Consider:

```
SELECT
    account_id,

    posting_date,

    SUM(signed_amount) OVER
    (
        PARTITION BY account_id
        ORDER BY posting_date, entry_id
        ROWS UNBOUNDED PRECEDING
    )

FROM ledger_entries

WHERE posting_date >= '2026-12-01';
```

This computes a running sum over December entries only.

It does not include the account's opening balance from earlier history.

For an actual account-balance report, use a verified opening balance plus the period's cumulative movements, or compute the required historical window before applying the output date filter.

An optimization that changes the input window population can silently change financial results.

## **22.5 Reduce data before applying windows**

Suppose a report requests monthly account trends rather than an individual entry-by-entry balance.

Preaggregate at daily grain:

```
WITH daily_entries AS
(
    SELECT
        account_id,

        posting_date,

        SUM(signed_amount) AS daily_movement

    FROM ledger_entries

    GROUP BY
        account_id,
        posting_date
)
SELECT
    account_id,

    posting_date,

    SUM(daily_movement) OVER
    (
        PARTITION BY account_id

        ORDER BY posting_date

        ROWS UNBOUNDED PRECEDING
    ) AS cumulative_movement

FROM daily_entries;
```

Assume:

```
Original entries: 100 million
Daily account groups: 2 million
```

Potential window-input reduction:

\\[ 100M/2M=50 \\]

The rewrite is valid for the daily-grain report, but not for a report requiring every intraday transaction balance.

## **22.6 Window sort-memory model**

Suppose:

```
Rows to sort: 100 million
Modeled sort record: 48 bytes
```

Logical sort payload:

\\[ 100M\times48=4.8\text{ GB} \\]

After valid daily preaggregation:

\\[ 2M\times48=96\text{ MB} \\]

The sort may become substantially less memory-intensive.

Actual sort memory depends on implementation, pointers, key representation, parallelism and workspace management.

# **23. Materialized views and preaggregation**

The fastest analytical computation is sometimes one that has already been performed.

Materialized results trade storage, maintenance work and freshness constraints for lower query latency.

## **23.1 Ordinary versus materialized view**

```
CREATE VIEW daily_payment_summary AS

SELECT
    payment_date,
    merchant_id,
    currency_code,

    SUM(amount) AS total_amount

FROM payment_fact

GROUP BY
    payment_date,
    merchant_id,
    currency_code;
```

An ordinary view represents a stored relational definition.

It does not generally persist the result population.

When queried, the engine must execute the applicable relational computation.

A materialized representation stores the result itself.

**Ordinary view**

Query view

Read detailed facts

Execute aggregation

Return summary

Compute when queried.

**Materialized result**

Scheduled or incremental computation

Persist summary table

Query stored summary

Compute earlier and reuse.

## **23.2 PostgreSQL materialized view**

```
CREATE MATERIALIZED VIEW mv_daily_payment_summary

AS

SELECT
    payment_date,
    merchant_id,
    currency_code,

    COUNT(*) AS payment_count,

    SUM(amount) AS total_amount,

    SUM(fee) AS total_fee

FROM payment_fact

WHERE payment_status = 'completed'

GROUP BY
    payment_date,
    merchant_id,
    currency_code;
```

Create a suitable unique index:

```
CREATE UNIQUE INDEX ux_mv_daily_payment_summary

ON mv_daily_payment_summary
(
    payment_date,
    merchant_id,
    currency_code
);
```

Query:

```
SELECT
    merchant_id,

    currency_code,

    SUM(total_amount)

FROM mv_daily_payment_summary

WHERE payment_date >= DATE '2026-03-01'

  AND payment_date < DATE '2026-04-01'

GROUP BY
    merchant_id,
    currency_code;
```

Refresh:

```
REFRESH MATERIALIZED VIEW
    mv_daily_payment_summary;
```

Applicable concurrent refresh:

```
REFRESH MATERIALIZED VIEW CONCURRENTLY
    mv_daily_payment_summary;
```

Concurrent refresh requires an appropriate unique index on the populated view. It is not a general automatic incremental-maintenance mechanism.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



Only one refresh at a time can run against a given materialized view.

## **23.3 SQL Server indexed view**

SQL Server supports materialized indexed views subject to specific definition and session-setting requirements.

In a disposable database:

```
SET ANSI_NULLS ON;
SET ANSI_PADDING ON;
SET ANSI_WARNINGS ON;
SET ARITHABORT ON;
SET CONCAT_NULL_YIELDS_NULL ON;
SET QUOTED_IDENTIFIER ON;
SET NUMERIC_ROUNDABORT OFF;
GO
```

Assume a rowstore base table with nonnullable `amount` and compatible ownership:

```
CREATE VIEW dbo.vDailyPaymentSummary

WITH SCHEMABINDING

AS

SELECT
    payment_date,
    merchant_id,
    currency_code,

    COUNT_BIG(*) AS payment_count,

    SUM(amount) AS total_amount

FROM dbo.PaymentFact_Row

GROUP BY
    payment_date,
    merchant_id,
    currency_code;
GO
```

Create the first unique clustered index:

```
CREATE UNIQUE CLUSTERED INDEX UX_vDailyPaymentSummary

ON dbo.vDailyPaymentSummary
(
    payment_date,
    merchant_id,
    currency_code
);
```

Query explicitly:

```
SELECT
    merchant_id,

    currency_code,

    SUM(total_amount)

FROM dbo.vDailyPaymentSummary

WITH (NOEXPAND)

WHERE payment_date >= '20260301'

  AND payment_date < '20260401'

GROUP BY
    merchant_id,
    currency_code;
```

The indexed view is maintained as underlying records change.

This can accelerate analytical reads while increasing DML maintenance cost. Indexed-view definitions must satisfy SQL Server's restrictions, including `COUNT_BIG(*)` for applicable grouped definitions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Automatic indexed-view matching depends on the applicable platform, edition, query and configuration. Verify actual use rather than assuming it.

## **23.4 MySQL summary tables**

Ordinary MySQL does not provide a native general-purpose `CREATE MATERIALIZED VIEW` implementation comparable to PostgreSQL's.

Use an explicitly maintained summary table:

```
CREATE TABLE daily_payment_summary
(
    payment_date DATE NOT NULL,

    merchant_id BIGINT NOT NULL,

    currency_code CHAR(3) NOT NULL,

    payment_count BIGINT NOT NULL,

    total_amount DECIMAL(38,4) NOT NULL,

    total_fee DECIMAL(38,4) NOT NULL,

    PRIMARY KEY
    (
        payment_date,
        merchant_id,
        currency_code
    )
)
ENGINE = InnoDB;
```

Build one day's summary:

```
START TRANSACTION;

DELETE FROM daily_payment_summary

WHERE payment_date = '2026-03-01';
```

```
INSERT INTO daily_payment_summary
(
    payment_date,

    merchant_id,

    currency_code,

    payment_count,

    total_amount,

    total_fee
)
SELECT
    payment_date,

    merchant_id,

    currency_code,

    COUNT(*),

    SUM(amount),

    SUM(fee)

FROM payment_fact

WHERE payment_date = '2026-03-01'

  AND payment_status = 'completed'

GROUP BY
    payment_date,
    merchant_id,
    currency_code;

COMMIT;
```

This illustrates a transactional replacement strategy for one date.

A production refresh procedure also needs controlled refresh concurrency, a consistent source cutoff, error handling, late-arriving data treatment and applicable locking analysis.

## **23.5 Materialization cost calculation**

Suppose:

```
Detailed payment records: 500 million
Daily merchant/currency groups: 2 million
Detailed projected record: 64 bytes
Summary record: 48 bytes
```

Detail-scan payload:

\\[ 500M\times64=32\text{ GB} \\]

Summary payload:

\\[ 2M\times48=96\text{ MB} \\]

Ratio:

\\[ 32000/96\approx333.33 \\]

The analytical query may process a much smaller stored population.

But the summary must first be built and maintained.

## **23.6 Materialization break-even calculation**

Assume:

```
Original analytical query CPU: 12 seconds
Summary-query CPU: 0.2 seconds
Summary refresh CPU: 120 seconds
```

Savings per report:

\\[ 12-0.2=11.8\text{ CPU-seconds} \\]

Break-even report count per refresh interval:

\\[ 120/11.8\approx10.17 \\]

Approximately 11 report executions are required to recover the modeled refresh CPU cost.

This ignores write amplification, storage, contention and freshness costs.

## **23.7 Interactive materialization economics**

### **Materialized-result cost model**

Original query CPU

**12 s**

Materialized query CPU

**0.2 s**

Refresh CPU per interval

**120 s**

Queries per refresh interval

**100**

Original CPU demand

# **1200.0 s**

Materialized CPU demand

# **140.0 s**

Net CPU savings

# **1060.0 s**

Minimum calls for positive savings

# **11**

CPU-only model. Freshness, storage, maintenance latency and transaction interference require separate validation.

# **24. Distributed analytical execution**

This section combines the distributed processing mechanisms from Lesson 18 with columnar storage and analytical aggregation.

## **24.1 MPP architecture**

MPP stands for Massively Parallel Processing.

A typical analytical architecture distributes both data and computation across workers.

\#chatgpt-mermaid-\_r_8ir\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8ir\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8ir\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8ir\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8ir\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ir\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8ir\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8ir\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8ir\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8ir\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8ir\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8ir\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ir\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ir\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8ir\_ p{margin:0;}#chatgpt-mermaid-\_r_8ir\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ir\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ir\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ir\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8ir\_ .label text,#chatgpt-mermaid-\_r_8ir\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ir\_ .node rect,#chatgpt-mermaid-\_r_8ir\_ .node circle,#chatgpt-mermaid-\_r_8ir\_ .node ellipse,#chatgpt-mermaid-\_r_8ir\_ .node polygon,#chatgpt-mermaid-\_r_8ir\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8ir\_ .rough-node .label text,#chatgpt-mermaid-\_r_8ir\_ .node .label text,#chatgpt-mermaid-\_r_8ir\_ .image-shape .label,#chatgpt-mermaid-\_r_8ir\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8ir\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8ir\_ .rough-node .label,#chatgpt-mermaid-\_r_8ir\_ .node .label,#chatgpt-mermaid-\_r_8ir\_ .image-shape .label,#chatgpt-mermaid-\_r_8ir\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8ir\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8ir\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ir\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ir\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8ir\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8ir\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8ir\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8ir\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8ir\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8ir\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8ir\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ir\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ir\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8ir\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ir\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8ir\_ .icon-shape,#chatgpt-mermaid-\_r_8ir\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8ir\_ .icon-shape p,#chatgpt-mermaid-\_r_8ir\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8ir\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8ir\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8ir\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8ir\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8ir\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8ir\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8ir\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8ir\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8ir\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ir\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8ir\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8ir\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8ir\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ir\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8ir\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8ir\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ir\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8ir\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8ir\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ir\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8ir\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ir\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8ir\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8ir\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8ir\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8ir\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8ir\_ .node rect,#chatgpt-mermaid-\_r_8ir\_ .node circle,#chatgpt-mermaid-\_r_8ir\_ .node ellipse,#chatgpt-mermaid-\_r_8ir\_ .node polygon,#chatgpt-mermaid-\_r_8ir\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8ir\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8ir\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8ir\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8ir\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ir\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Analytical SQLDistributed optimizerWorker 1 columnar scanWorker 2 columnar scanWorker 3 columnar scanWorker N columnar scanLocal filter and aggregateLocal filter and aggregateLocal filter and aggregateLocal filter and aggregateNetwork exchangeFinal aggregationGlobal ordering and result

Each worker benefits from:

```
Column projection
Compression
Local data skipping
Vectorized processing
Partial aggregation
```

The distributed optimizer then attempts to minimize communication and synchronization.

## **24.2 Native engine versus distributed platform**

| Platform                                                               | Architectural scope                                        |
| ---------------------------------------------------------------------- | ---------------------------------------------------------- |
| SQL Server Database Engine                                             | Primarily single-instance execution with local parallelism |
| Azure Synapse dedicated SQL pool / applicable Fabric warehouse engines | Separate distributed analytical products                   |
| PostgreSQL core                                                        | Single-server parallel execution                           |
| Citus or other compatible extensions                                   | Additional distributed execution                           |
| MySQL InnoDB                                                           | Local transactional execution                              |
| MySQL HeatWave                                                         | Additional distributed analytical processing               |

Do not confuse SQL Server `Repartition Streams` inside one instance with repartitioning records across independent distributed nodes.

Both perform exchange-like work, but their communication and failure boundaries differ.

## **24.3 Distributed analytical plan example**

Suppose one billion payment facts join a merchant dimension.

A possible conceptual plan:

```
Coordinator
  Global Top 100
    Final Aggregate by merchant/currency
      Gather partial aggregate states

Workers
  Partial Hash Aggregate
    Colocated or Broadcast Hash Join
      Filtered merchant dimension
      Vectorized columnar fact scan
        Partition elimination
        Segment elimination
        Predicate pushdown
```

This is a generic distributed physical plan, not an actual EXPLAIN output from all three reference engines.

## **24.4 End-to-end data-reduction calculation**

Suppose:

```
Fact rows: 1 billion
Raw record width: 256 bytes
Relevant partitions: 25%
Relevant rowgroups within those partitions: 20%
Required column width: 32 bytes
Compression ratio: 4:1
Residual predicate selectivity: 10%
```

Stage 1 — Raw full-table payload:

\\[ 1B\times256=256\text{ GB} \\]

Stage 2 — Partition pruning:

\\[ 1B\times0.25=250M\text{ rows} \\]

Stage 3 — Rowgroup elimination:

\\[ 250M\times0.2=50M\text{ candidate rows} \\]

Stage 4 — Projected compressed scan:

\\[ 50M\times32/4=400\text{ MB} \\]

Stage 5 — Predicate filtering:

\\[ 50M\times0.1=5M\text{ qualifying rows} \\]

Stage 6 — Local aggregation:

```
16 workers
1,000 partial groups per worker
48-byte partial state
```

\\[ 16\times1000\times48=768000\text{ bytes} \\]

Only 0.768 MB of modeled aggregate-state payload reaches the final combination stage.

### **Analytical data-reduction pipeline**

Logical source

1 billion rows

256 GB raw payload

Partition pruning

250 million rows

75% of partitions skipped

Segment elimination

50 million candidate rows

80% of remaining rowgroups skipped

Projection and compression

400 MB scan payload

Required column data only

Predicate filtering

5 million qualifying rows

Residual filters applied

Partial aggregation

16,000 states

0.768 MB exchange

Pipeline illustration, not a common-scale chart: different stages describe different physical quantities.

This demonstrates why modern analytical performance comes from combining multiple reduction mechanisms rather than relying on a faster storage device alone.

# **25. Apache Parquet internals**

Apache Parquet is a column-oriented data file format commonly used in data warehouses and lakehouses.

It is a storage format, not a transactional database engine.

## **25.1 Physical file architecture**

Simplified ordinary unencrypted Parquet file. Dictionary pages are optional; actual column chunks can contain many data pages and additional structures.

A row group contains one column chunk for each column in its schema. Column chunks are divided into encoded pages.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://parquet.apache.org\&sz=32)

Parquet+1



## **25.2 File reading sequence**

A suitable Parquet reader can:

1. Read file metadata.
2. Identify required columns.
3. Evaluate applicable row-group statistics.
4. Determine relevant column-chunk locations.
5. Retrieve and decompress relevant data.
6. Decode values.
7. Apply remaining predicates.
8. Forward records or aggregate states to execution operators.

This enables projection pushdown and metadata-based skipping even when the underlying storage is an object store.

## **25.3 Parquet data types and logical types**

Parquet distinguishes physical storage types from logical interpretation.

For example:

```
Physical integer representation
    ↓
Logical date, timestamp or decimal interpretation
```

For banking data, verify:

```
Decimal precision and scale
Timestamp unit
Time-zone semantics
NULL handling
Signed amount representation
Schema compatibility
```

Writing a monetary amount as a floating-point value because a file writer makes it convenient is not equivalent to preserving exact decimal semantics.

## **25.4 Encoding versus compression codec**

These are different layers.

| Layer             | Examples                              |
| ----------------- | ------------------------------------- |
| Value encoding    | Dictionary, delta, bit packing, RLE   |
| Compression codec | Snappy, Zstandard, Gzip, LZ4 variants |
| File organization | Row groups, column chunks, pages      |

A column might first be dictionary encoded, then compressed using a selected codec.

The best codec depends on scan speed, decompression cost, storage bandwidth and the value distribution.

## **25.5 Row-group sizing trade-offs**

Suppose a warehouse contains one billion records.

| Records per row group | Approximate row-group count |
| --------------------- | --------------------------- |
| 10,000                | 100,000                     |
| 100,000               | 10,000                      |
| 1,000,000             | 1,000                       |
| 10,000,000            | 100                         |

Small row groups may improve skipping granularity but create additional metadata and scheduling overhead.

Large row groups may improve sequential processing and compression but increase the amount of irrelevant data associated with each candidate unit.

The optimal choice depends on row width, file size, reader behavior, memory and workload predicates.

## **25.6 Small-files problem**

Consider 1 TB of analytical data.

| Average file size | Approximate file count |
| ----------------- | ---------------------- |
| 1 MB              | 1,000,000              |
| 10 MB             | 100,000                |
| 100 MB            | 10,000                 |
| 500 MB            | 2,000                  |

Suppose opening or scheduling one file requires a modeled 5 ms of overhead.

For one million files:

\\[ 1000000\times0.005=5000\text{ seconds} \\]

This is cumulative overhead, not necessarily elapsed time, because file operations may run concurrently.

Nevertheless, excessive file counts can impose significant metadata, network and coordinator pressure.

Compaction can be as important as SQL query optimization.

## **25.7 Practical Parquet example using Python**

Install a suitable PyArrow release:

```
pip install pyarrow
```

Create an exact-decimal payment fixture:

```
from datetime import date, timedeltafrom decimal import Decimalimport pyarrow as paimport pyarrow.parquet as pqn = 100_000schema = pa.schema([    ("payment_id", pa.int64()),    ("payment_date", pa.date32()),    ("merchant_id", pa.int64()),    ("currency_code", pa.string()),    ("amount", pa.decimal128(19, 4))])table = pa.Table.from_pydict(    {        "payment_id": list(range(1, n + 1)),        "payment_date": [            date(2026, 1, 1)            + timedelta(days=i // 1000)            for i in range(n)        ],        "merchant_id": [            1000 + i % 100            for i in range(n)        ],        "currency_code": ["SGD"] * n,        "amount": [            Decimal(i % 10000) / Decimal(100)            for i in range(n)
```

Inspect metadata:

```
file = pq.ParquetFile("payment_fact.parquet")print("Rows:", file.metadata.num_rows)print("Row groups:", file.metadata.num_row_groups)for i in range(file.metadata.num_row_groups):    group = file.metadata.row_group(i)    date_chunk = group.column(1)    stats = date_chunk.statistics    print(        i,        group.num_rows,        stats.min if stats else None,        stats.max if stats else None    )
```

Read selected columns and apply a filter:

```
result = pq.read_table(    "payment_fact.parquet",    columns=[        "merchant_id",        "amount"    ],    filters=[        (            "payment_date",            ">=",            date(2026, 2, 1)        ),        (            "payment_date",            "<",            date(2026, 3, 1)        )    ])print(result.num_rows)
```

Expected qualifying population: 28,000 records, because the fixture contains 1,000 rows for each date and February 2026 has 28 days.

This laboratory helps connect physical file metadata with the relational query's selected columns and date predicates.

# **26. Data warehouse and lakehouse architecture**

## **26.1 Conventional data warehouse**

A warehouse typically maintains analytical tables in a database-managed storage architecture.

\#chatgpt-mermaid-\_r_8k8\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8k8\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8k8\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8k8\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8k8\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8k8\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8k8\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8k8\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8k8\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8k8\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8k8\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8k8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8k8\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8k8\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8k8\_ p{margin:0;}#chatgpt-mermaid-\_r_8k8\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8k8\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8k8\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8k8\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8k8\_ .label text,#chatgpt-mermaid-\_r_8k8\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8k8\_ .node rect,#chatgpt-mermaid-\_r_8k8\_ .node circle,#chatgpt-mermaid-\_r_8k8\_ .node ellipse,#chatgpt-mermaid-\_r_8k8\_ .node polygon,#chatgpt-mermaid-\_r_8k8\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8k8\_ .rough-node .label text,#chatgpt-mermaid-\_r_8k8\_ .node .label text,#chatgpt-mermaid-\_r_8k8\_ .image-shape .label,#chatgpt-mermaid-\_r_8k8\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8k8\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8k8\_ .rough-node .label,#chatgpt-mermaid-\_r_8k8\_ .node .label,#chatgpt-mermaid-\_r_8k8\_ .image-shape .label,#chatgpt-mermaid-\_r_8k8\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8k8\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8k8\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8k8\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8k8\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8k8\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8k8\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8k8\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8k8\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8k8\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8k8\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8k8\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8k8\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8k8\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8k8\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8k8\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8k8\_ .icon-shape,#chatgpt-mermaid-\_r_8k8\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8k8\_ .icon-shape p,#chatgpt-mermaid-\_r_8k8\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8k8\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8k8\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8k8\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8k8\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8k8\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8k8\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8k8\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8k8\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8k8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8k8\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8k8\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8k8\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8k8\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8k8\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8k8\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8k8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8k8\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8k8\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8k8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8k8\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8k8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8k8\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8k8\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8k8\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8k8\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8k8\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8k8\_ .node rect,#chatgpt-mermaid-\_r_8k8\_ .node circle,#chatgpt-mermaid-\_r_8k8\_ .node ellipse,#chatgpt-mermaid-\_r_8k8\_ .node polygon,#chatgpt-mermaid-\_r_8k8\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8k8\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8k8\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8k8\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8k8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8k8\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Operational databasesIngestionStagingWarehouse fact anddimension tablesSemantic modelBI and regulatory reporting

Strengths include integrated query execution, governance, managed table metadata and predictable analytical access.

## **26.2 Data lake**

A data lake commonly stores datasets as files in distributed or object storage.

```
Object storage
├── payments/
│   ├── year=2026/
│   │   ├── month=01/
│   │   └── month=02/
├── customers/
└── ledger/
```

Parquet is a common analytical data-file format.

However, a directory of Parquet files does not inherently provide database-level transactions, consistent snapshots or reliable concurrent table modifications.

## **26.3 Lakehouse table format**

A lakehouse architecture adds table-management capabilities above analytical data files.

Examples include:

- Apache Iceberg.
- Delta Lake.
- Apache Hudi.

These formats differ in transaction protocols, metadata organization, supported engines and update mechanisms.

## **26.4 Iceberg-style metadata hierarchy**

\#chatgpt-mermaid-\_r_8kd\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8kd\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8kd\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8kd\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8kd\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8kd\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8kd\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8kd\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8kd\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8kd\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8kd\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8kd\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8kd\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8kd\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8kd\_ p{margin:0;}#chatgpt-mermaid-\_r_8kd\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8kd\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8kd\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8kd\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8kd\_ .label text,#chatgpt-mermaid-\_r_8kd\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8kd\_ .node rect,#chatgpt-mermaid-\_r_8kd\_ .node circle,#chatgpt-mermaid-\_r_8kd\_ .node ellipse,#chatgpt-mermaid-\_r_8kd\_ .node polygon,#chatgpt-mermaid-\_r_8kd\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8kd\_ .rough-node .label text,#chatgpt-mermaid-\_r_8kd\_ .node .label text,#chatgpt-mermaid-\_r_8kd\_ .image-shape .label,#chatgpt-mermaid-\_r_8kd\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8kd\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8kd\_ .rough-node .label,#chatgpt-mermaid-\_r_8kd\_ .node .label,#chatgpt-mermaid-\_r_8kd\_ .image-shape .label,#chatgpt-mermaid-\_r_8kd\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8kd\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8kd\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8kd\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8kd\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8kd\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8kd\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8kd\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8kd\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8kd\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8kd\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8kd\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8kd\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8kd\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8kd\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8kd\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8kd\_ .icon-shape,#chatgpt-mermaid-\_r_8kd\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8kd\_ .icon-shape p,#chatgpt-mermaid-\_r_8kd\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8kd\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8kd\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8kd\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8kd\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8kd\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8kd\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8kd\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8kd\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8kd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8kd\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8kd\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8kd\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8kd\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8kd\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8kd\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8kd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8kd\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8kd\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8kd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8kd\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8kd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8kd\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8kd\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8kd\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8kd\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8kd\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8kd\_ .node rect,#chatgpt-mermaid-\_r_8kd\_ .node circle,#chatgpt-mermaid-\_r_8kd\_ .node ellipse,#chatgpt-mermaid-\_r_8kd\_ .node polygon,#chatgpt-mermaid-\_r_8kd\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8kd\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8kd\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8kd\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8kd\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8kd\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Catalog table referenceCurrent table metadataSnapshot 100Snapshot 101Manifest listManifest AManifest BData filesData files and applicabledelete files

Iceberg uses snapshot and manifest metadata to describe table contents and provides mechanisms for schema and partition evolution.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://iceberg.apache.org\&sz=32)

Apache Iceberg™



An analytical engine can use metadata to determine which files belong to the chosen snapshot before scanning individual file contents.

## **26.5 Partition evolution**

Suppose the original warehouse table is partitioned by year.

As data grows, monthly partitioning becomes more appropriate.

A table format such as Iceberg can support evolution of the partition specification without requiring every historical file to be rewritten immediately.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://iceberg.apache.org\&sz=32)

Apache Iceberg™



Different historical files may retain different partition specifications.

The query engine must correctly derive applicable file filters.

## **26.6 Common lakehouse maintenance operations**

| Operation               | Purpose                                            |
| ----------------------- | -------------------------------------------------- |
| File compaction         | Reduce small-file overhead                         |
| Data clustering         | Improve file/row-group skipping                    |
| Snapshot expiration     | Remove obsolete snapshot history where permitted   |
| Metadata maintenance    | Limit planning overhead                            |
| Orphan-file cleanup     | Remove safely identified unreferenced files        |
| Delete-file maintenance | Reduce read amplification from accumulated deletes |
| Statistics collection   | Improve query planning and data skipping           |

Historical snapshot expiration must respect legal holds, audit requirements and recovery policies.

## **26.7 Warehouse versus lakehouse**

| Dimension                  | Conventional warehouse       | Lakehouse                                   |
| -------------------------- | ---------------------------- | ------------------------------------------- |
| Storage                    | Database-managed             | Often object storage                        |
| File access                | Usually abstracted           | Open analytical files commonly used         |
| Compute/storage separation | Product-dependent            | Common architectural feature                |
| Table metadata             | Integrated database catalogs | Table format and catalog                    |
| SQL optimization           | Integrated engine            | Depends on selected query engine            |
| Maintenance                | Engine-specific              | File, metadata and table-format maintenance |
| Cross-engine access        | Product-dependent            | Often a design goal                         |
| Transaction guarantees     | Engine-defined               | Table-format and engine-dependent           |

Neither architecture automatically guarantees a complete, consistent financial report across independently updated source tables.

## **26.8 Cross-engine integration**

| Source engine | Example analytical destination                                                     |
| ------------- | ---------------------------------------------------------------------------------- |
| SQL Server    | Columnstore warehouse, supported Fabric/Synapse integration, external lakehouse    |
| PostgreSQL    | Analytical PostgreSQL deployment, columnar extension, external warehouse/lakehouse |
| MySQL         | HeatWave, external analytical database, lakehouse                                  |

The exact data movement mechanism depends on the chosen platform.

Do not assume that every source database can natively query every lakehouse table format with equivalent pushdown and transactional behavior.

# **27. HTAP and workload isolation**

HTAP is not simply enabling analytical queries on an OLTP database.

It is an architectural discipline for supporting both workloads with acceptable performance and data freshness.

## **27.1 The fundamental resource conflict**

Consider a database with:

```
64 CPU cores
256 GiB RAM
4 GB/sec effective shared storage throughput
```

The payment-processing service requires:

```
Low p99 latency
Predictable CPU availability
Short lock durations
Reliable log flushes
```

A large analytical workload requires:

```
Parallel scans
Large memory workspaces
High storage throughput
CPU-intensive grouping
```

If both workloads share all resources without admission control, an expensive report can degrade payment authorization latency.

## **27.2 HTAP architectural patterns**

### **Three HTAP approaches**

## **27.3 SQL Server operational analytics**

Use a rowstore transactional table with an eligible NCCI.

```
CREATE NONCLUSTERED COLUMNSTORE INDEX NCCI_OperationalAnalytics

ON dbo.Payments
(
    payment_date,
    merchant_id,
    currency_code,
    payment_status,
    amount
)

WHERE payment_status = 'completed';
```

Potential workload benefits:

```
OLTP point operations continue using rowstore indexes.
Completed-payment analytics can use the columnstore.
Mutable pending records are excluded from the filtered population.
```

This pattern is described in Microsoft's operational analytics guidance.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



However, the representations still share the same underlying instance resources unless additional isolation is introduced.

## **27.4 PostgreSQL HTAP approaches**

A PostgreSQL architecture might use:

```
Primary PostgreSQL OLTP database
    ↓
Physical standby for suitable read-only queries
```

Or:

```
Primary PostgreSQL
    ↓
Logical replication / CDC
    ↓
Independent analytical PostgreSQL or columnar platform
```

Important distinctions:

- A physical standby retains the source's physical storage architecture.
- Logical replication can support a separately designed analytical representation, subject to destination compatibility.
- A read replica reduces some foreground pressure but introduces replay, recovery-conflict and freshness considerations.
- A standalone analytical database can provide stronger resource isolation at the cost of asynchronous data movement.

## **27.5 MySQL HTAP approaches**

Possible approaches include:

```
InnoDB primary + HeatWave analytical engine

InnoDB primary + read replicas

InnoDB primary + binary-log CDC + external warehouse
```

HeatWave is specifically designed to provide separate analytical processing capabilities, while ordinary replicas primarily replicate database state.

## **27.6 Workload interference model**

Suppose:

```
Transactional workload CPU demand: 40 cores
Available cores: 64
Analytical workload demand: 35 cores
```

Combined demand:

\\[ 40+35=75 \\]

Modeled excess demand:

\\[ 75-64=11\text{ core equivalents} \\]

Even if all analytical queries are individually efficient, the concurrent workload exceeds available processing capacity.

Candidate responses:

```
Limit analytical concurrency.
Reduce analytical scan and join demand.
Apply supported resource governance.
Schedule large maintenance and reporting jobs.
Offload analytical work.
Provision additional appropriate resources.
```

SQL Server Resource Governor, PostgreSQL session/workload policies and MySQL applicable resource-management facilities have different scopes and capabilities.

Do not assume identical isolation controls across engines.

## **27.7 HTAP freshness versus isolation**

| Architecture                            | Potential freshness                       | Isolation                       |
| --------------------------------------- | ----------------------------------------- | ------------------------------- |
| Maintained index on transactional table | Transactionally maintained representation | Shared resources                |
| Separate analytical engine              | Service-specific propagation semantics    | Greater execution separation    |
| Asynchronous replica                    | Replica replay-dependent                  | Separate server resources       |
| CDC-fed warehouse                       | Pipeline and transformation-dependent     | Strong architectural separation |
| Periodic batch warehouse                | Scheduled refresh-dependent               | Strong separation               |

The appropriate choice depends on the business freshness requirement.

A daily regulatory report may benefit from a rigorously controlled historical cutoff rather than the most recent available record.

## **27.8 HTAP acceptance criteria**

A successful HTAP architecture should simultaneously demonstrate:

| Metric                                    | Example target        |
| ----------------------------------------- | --------------------- |
| OLTP successful throughput                | 20,000 TPS            |
| OLTP p99 latency                          | Below 80 ms           |
| Analytical query duration                 | Below 10 seconds      |
| Analytical freshness                      | Below 30 seconds      |
| Reconciliation discrepancy                | Zero                  |
| Unplanned OLTP degradation during refresh | Within approved limit |

These are illustrative targets. They must be replaced with actual service objectives.

# **28. CDC-based analytical pipelines**

CDC stands for Change Data Capture.

It enables downstream systems to consume database changes rather than repeatedly scanning the full transactional dataset.

## **28.1 End-to-end architecture**

\#chatgpt-mermaid-\_r_8ln\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8ln\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8ln\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8ln\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8ln\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ln\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8ln\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8ln\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8ln\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8ln\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8ln\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8ln\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ln\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ln\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8ln\_ p{margin:0;}#chatgpt-mermaid-\_r_8ln\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ln\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ln\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ln\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8ln\_ .label text,#chatgpt-mermaid-\_r_8ln\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ln\_ .node rect,#chatgpt-mermaid-\_r_8ln\_ .node circle,#chatgpt-mermaid-\_r_8ln\_ .node ellipse,#chatgpt-mermaid-\_r_8ln\_ .node polygon,#chatgpt-mermaid-\_r_8ln\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8ln\_ .rough-node .label text,#chatgpt-mermaid-\_r_8ln\_ .node .label text,#chatgpt-mermaid-\_r_8ln\_ .image-shape .label,#chatgpt-mermaid-\_r_8ln\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8ln\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8ln\_ .rough-node .label,#chatgpt-mermaid-\_r_8ln\_ .node .label,#chatgpt-mermaid-\_r_8ln\_ .image-shape .label,#chatgpt-mermaid-\_r_8ln\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8ln\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8ln\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ln\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ln\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8ln\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8ln\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8ln\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8ln\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8ln\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8ln\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8ln\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ln\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ln\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8ln\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ln\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8ln\_ .icon-shape,#chatgpt-mermaid-\_r_8ln\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8ln\_ .icon-shape p,#chatgpt-mermaid-\_r_8ln\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8ln\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8ln\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8ln\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8ln\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8ln\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8ln\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8ln\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8ln\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8ln\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ln\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8ln\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8ln\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8ln\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ln\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8ln\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8ln\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ln\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8ln\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8ln\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ln\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8ln\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ln\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8ln\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8ln\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8ln\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8ln\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8ln\_ .node rect,#chatgpt-mermaid-\_r_8ln\_ .node circle,#chatgpt-mermaid-\_r_8ln\_ .node ellipse,#chatgpt-mermaid-\_r_8ln\_ .node polygon,#chatgpt-mermaid-\_r_8ln\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8ln\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8ln\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8ln\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8ln\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ln\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment serviceLocal database transactionAuthoritative fact or ledgerTransaction log / WAL /binlogCDC captureDurable event streamTransformation anddeduplicationAnalytical fact storageMaterialized summariesDashboards and regulatoryreportsCheckpoint and watermarktrackingReconciliation

A CDC pipeline must preserve the semantics of the source changes while providing reliable replay and recovery.

## **28.2 Engine-specific change sources**

| Engine      | Common change source                                 |
| ----------- | ---------------------------------------------------- |
| SQL Server  | CDC based on transaction-log capture                 |
| PostgreSQL  | Logical decoding and replication mechanisms over WAL |
| MySQL       | Row-based binary-log events                          |
| Application | Transactional outbox                                 |

These mechanisms expose different representations of change history.

PostgreSQL provides logical decoding interfaces for consuming database changes. MySQL row-based logging records row effects suitable for applicable replication and CDC processing.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



## **28.3 SQL Server CDC example**

In a disposable database with supported CDC configuration and privileges:

```
EXEC sys.sp_cdc_enable_db;
```

Enable a source table:

```
EXEC sys.sp_cdc_enable_table

    @source_schema = N'dbo',

    @source_name = N'Payments',

    @role_name = NULL,

    @supports_net_changes = 0;
```

For the default capture-instance naming convention:

```
DECLARE @from_lsn BINARY(10) =
    sys.fn_cdc_get_min_lsn('dbo_Payments');

DECLARE @to_lsn BINARY(10) =
    sys.fn_cdc_get_max_lsn();
```

Read applicable retained changes:

```
SELECT *

FROM cdc.fn_cdc_get_all_changes_dbo_Payments
(
    @from_lsn,

    @to_lsn,

    'all update old'
);
```

A production consumer should maintain a durable processed position, account for CDC retention and use the appropriate incremented LSN when advancing an inclusive range.

It must also handle source schema changes, capture-instance lifecycle and unavailable history.

The above example demonstrates change retrieval; it is not a complete CDC connector.

## **28.4 PostgreSQL logical replication example**

On an appropriately configured source:

```
SHOW wal_level;
```

Logical replication normally requires the appropriate logical WAL configuration.

Create a publication:

```
CREATE PUBLICATION payment_publication

FOR TABLE payments;
```

Inspect replication slots:

```
SELECT
    slot_name,

    slot_type,

    active,

    restart_lsn,

    confirmed_flush_lsn

FROM pg_replication_slots;
```

A suitable logical subscriber or connector consumes the published changes.

Configure authentication, replica identity, destination schema and replication-slot lifecycle.

Inactive or lagging logical slots can retain substantial WAL. Monitor retained WAL and source disk capacity.

Do not create persistent replication slots in production without assigning ownership and retention monitoring.

## **28.5 MySQL binary-log CDC example**

Inspect:

```
SHOW VARIABLES LIKE 'log_bin';

SHOW VARIABLES LIKE 'binlog_format';

SHOW VARIABLES LIKE 'binlog_row_image';

SHOW VARIABLES LIKE 'gtid_mode';
```

For MySQL 8.4:

```
SHOW BINARY LOG STATUS;
```

```
SHOW BINARY LOGS;
```

An authorized CDC connector can consume the relevant binary-log stream and persist its recovery position.

MySQL 8.4 normally enables binary logging and uses row-based logging by default, although server configuration can differ.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



The connector may require specific row-image and GTID configuration depending on its design.

## **28.6 CDC event model**

Illustrative event:

```
{
  "source": "payment-shard-01",
  "transaction_id": "txn-2026-90001",
  "event_id": "payment-1001-v7",
  "operation": "UPDATE",
  "payment_id": 1001,
  "source_version": 7,
  "before": {
    "status": "pending",
    "amount": "100.0000"
  },
  "after": {
    "status": "completed",
    "amount": "100.0000"
  },
  "source_position": "opaque-engine-position"
}
```

Use a source-specific durable position and identity model.

A PostgreSQL LSN, SQL Server LSN and MySQL GTID are not interchangeable sequence numbers.

## **28.7 Idempotent application**

Suppose a connector emits the same payment-completed event twice after a network failure.

An unsafe consumer:

```
Read event
Increment analytical total by SGD 100
Read duplicate event
Increment analytical total by SGD 100 again
```

The analytical total is inflated by SGD 100.

A safer design records and validates stable event identity or source state version within the relevant destination transaction.

For a current-state projection:

```
Apply incoming version 7 if stored version < 7.
Ignore duplicate version 7.
Reject or reconcile incompatible stale updates.
```

This assumes a valid monotonic per-record version contract.

The target must also handle deletions, missing versions and out-of-order changes appropriately.

## **28.8 CDC aggregation maintenance**

Suppose one completed payment changes from SGD 100 to SGD 150.

The correct incremental change to a completed-payment total is:

\\[ 150-100=50 \\]

Not 150.

If a payment moves from pending to completed:

```
Before contribution: 0
After contribution: SGD 150
Net change: SGD 150
```

If a completed payment is reassigned to another reporting dimension:

```
Remove previous contribution from old group.
Add new contribution to new group.
```

An incremental aggregate pipeline must support these retraction and addition semantics.

## **28.9 Watermarks and financial cutoffs**

Suppose four source shards have been processed through different business cutoffs:

| Source  | Verified complete through |
| ------- | ------------------------- |
| Shard A | 10:05                     |
| Shard B | 10:03                     |
| Shard C | 09:58                     |
| Shard D | 10:04                     |

If each watermark genuinely represents completeness for its corresponding stream, the simple common completeness cutoff is 09:58.

The latest event timestamp seen on one shard is not sufficient evidence that all earlier events have arrived.

A watermark must represent a defined completeness guarantee, not just maximum observed event time.

## **28.10 CDC backlog calculation**

Suppose:

```
Source event generation: 25,000 events/sec
Destination apply capacity: 20,000 events/sec
```

Backlog growth:

\\[ 25000-20000=5000\text{ events/sec} \\]

After 30 minutes:

\\[ 5000\times1800=9,000,000 \\]

If apply capacity increases to 35,000 events/sec while input remains unchanged:

\\[ 9000000/(35000-25000)=900\text{ seconds} \\]

The modeled backlog takes 15 minutes to clear.

### **Analytical CDC backlog calculator**

Source generation rate

**25,000/s**

Current apply capacity

**20,000/s**

Duration

**30 min**

Recovery apply capacity

**35,000/s**

Accumulated backlog

# **9,000,000**

Events

Modeled catch-up duration

# **15.0 min**

Assumes constant rates, no initial backlog and continued source generation during recovery.

## **28.11 CDC correctness and reliability**

For an enterprise financial pipeline, independently validate:

```
No lost source transactions
No duplicate financial postings
Correct update and delete handling
Preserved transaction boundaries where required
Compatible schema evolution
Durable checkpoint recovery
Complete shard participation
Exact monetary arithmetic
Reconciliation at a consistent cutoff
```

The transport's delivery guarantee alone does not establish exactly-once business effects.

# **29. Analytical memory and scan-cost calculations**

This section consolidates the mathematical models from earlier lessons into an analytical capacity model.

## **29.1 Scan payload model**

Let:

| Symbol | Meaning                                                |
| ------ | ------------------------------------------------------ |
| N      | Logical table population                               |
| W      | Original row width                                     |
| P      | Fraction of partitions selected                        |
| G      | Fraction of rowgroups selected within those partitions |
| C      | Required projected bytes per record                    |
| R      | Compression ratio                                      |

Original modeled scan payload:

\\[ B\_{\text{row}}=NW \\]

Optimized analytical payload:

\\[ B\_{\text{column}}\approx \frac{NPGC}{R} \\]

This assumes selected compressed columns are read and ignores metadata, delta stores, delete tracking and decompression intermediates.

## **29.2 Interactive analytical scan calculator**

### **Columnar analytical scan-cost model**

Table population

**1,000 million rows**

Original row width

**256 bytes**

Required column payload

**32 bytes/row**

Compression ratio

**4:1**

Partitions retained

**25%**

Rowgroups retained within selected partitions

**20%**

Effective scan bandwidth

**2.0 GB/s**

Original full scan

# **256.00 GB**

Optimized compressed scan

# **0.400 GB**

Modeled payload reduction

# **640.0×**

Candidate record population

# **50.00M**

Original transfer component

# **128.00 s**

Optimized transfer component

# **0.200 s**

Models logical payload and the data-transfer component only. Actual query execution includes CPU, metadata, decoding, joins, aggregates, concurrency and possible network work.

## **29.3 Hash aggregation workspace**

Recall the hash aggregation architecture from Lesson 05.

Let:

```
Distinct groups: 10 million
Group key: 24 bytes
Aggregate state: 32 bytes
Modeled hash and entry overhead: 24 bytes
```

Approximate entry size:

\\[ 24+32+24=80\text{ bytes} \\]

Hash-state demand:

\\[ 10M\times80=800\text{ MB} \\]

If the key is only an integer surrogate instead of a wide string combination, the key payload may be smaller.

Reducing key width can improve both memory utilization and hashing efficiency.

## **29.4 Parallel aggregate memory**

Suppose eight workers each independently maintain two million partial groups.

At 80 bytes per group:

\\[ 8\times2M\times80=1.28\text{ GB} \\]

A final aggregation stage may require additional workspace.

Partial aggregation reduces downstream data movement, but it can increase the total number of simultaneously maintained aggregate states.

## **29.5 Hash join memory**

Suppose a warehouse joins a fact table to a filtered dimension containing five million records.

Build-side model:

```
Join key: 8 bytes
Required dimension attributes: 24 bytes
Hash and bookkeeping: 32 bytes
```

\\[ 5M(8+24+32)=320\text{ MB} \\]

Broadcasting that build relation to 16 workers may require approximately:

\\[ 16\times320=5120\text{ MB} \\]

Across the workers, assuming each builds an independent hash table.

This excludes input copies and other execution allocations.

The distributed optimizer must compare network savings with worker memory capacity.

## **29.6 Analytical concurrency model**

Suppose:

```
Workspace budget: 32 GiB
Concurrent analytical queries: 20
Modeled workspace per query: 2 GiB
```

Requested workspace:

\\[ 20\times2=40\text{ GiB} \\]

The offered workspace exceeds the budget.

Depending on the engine, consequences may include:

```
Grant waiting
Additional disk spills
Reduced parallelism
OS memory pressure
Temporary storage saturation
```

For SQL Server, investigate memory grants and `RESOURCE_SEMAPHORE`.

For PostgreSQL, investigate active `work_mem` operations and worker-level allocations.

For MySQL, investigate temporary processing, per-session workspace and applicable analytical-engine memory.

## **29.7 Compression does not eliminate execution memory**

A compressed analytical table might occupy only 10 GB on disk.

An aggregate over that table could nevertheless require several gigabytes of hash state.

These are different memory categories:

| Storage or execution area | Purpose                           |
| ------------------------- | --------------------------------- |
| Compressed storage        | Persist column data               |
| Scan/decode buffers       | Process physical blocks           |
| Selection vectors         | Identify qualifying positions     |
| Hash tables               | Maintain join and aggregate state |
| Sort workspace            | Establish required order          |
| Exchange buffers          | Move data across workers/nodes    |
| Result buffers            | Deliver output                    |

Always measure the execution bottleneck independently from storage size.

## **29.8 Analytical plan diagnostic matrix**

| Symptom                        | Candidate cause                              | Evidence                             |
| ------------------------------ | -------------------------------------------- | ------------------------------------ |
| Large columnstore scan         | Poor segment elimination                     | Segment read/skipped counts          |
| Many delta rows                | Inappropriate loading or compression backlog | Rowgroup physical statistics         |
| High CPU with low I/O          | Decode, expression or join cost              | Operator CPU and execution mode      |
| Hash spill                     | Excess groups or insufficient workspace      | Spill warnings, batch counts         |
| Large external sort            | Required ordering on broad input             | Sort method and temp I/O             |
| Slow PostgreSQL BRIN           | Poor physical correlation                    | Lossy blocks and recheck population  |
| MySQL report remains expensive | Missing analytical offload                   | EXPLAIN secondary-engine evidence    |
| Slow distributed stage         | Skew or exchange volume                      | Worker timings and transferred bytes |
| Fast but stale report          | Propagation or refresh delay                 | Watermarks and apply lag             |

# **30. Enterprise banking analytical case studies**

All performance measurements in these case studies are illustrative teaching scenarios.

## **Case study 01 — Historical financial reconciliation**

### **Business environment**

```
Fact table: ledger entries
Population: 5 billion rows
Retention: 7 years
Monthly report: reconcile posted movements by account and currency
Required arithmetic: exact
```

Original query:

```
SELECT
    account_id,

    currency_code,

    SUM(signed_amount) AS movement

FROM ledger_entries

WHERE posting_date >= '2026-03-01'

  AND posting_date < '2026-04-01'

GROUP BY
    account_id,
    currency_code;
```

### **Original execution**

```
Large rowstore scan
    ↓
Date filtering
    ↓
Large hash aggregation
    ↓
Temporary I/O
    ↓
Financial summary
```

Potential bottlenecks:

```
Wide record access
Insufficient historical pruning
Large account-group cardinality
Hash-state memory
Shared OLTP storage
```

### **Candidate architecture**

SQL Server:

```
Monthly partitioned analytical ledger
Ordered clustered columnstore where appropriate
Batch-mode aggregation
Secondary B-tree only for justified point access
```

PostgreSQL:

```
Monthly partitions
Physically correlated date access
BRIN where applicable
Parallel aggregation
Historical materialized summaries
```

MySQL:

```
Appropriate date-based access
Compatible partitioning design
Preaggregated financial summaries
HeatWave or external warehouse for broad analytics
```

### **Illustrative results**

Original scan payload

# **480 GB**

Optimized scan payload

# **6 GB**

Original duration

# **420 s**

Optimized duration

# **15 s**

Modeled elapsed speedup:

\\[ 420/15=28 \\]

The result must be validated by comparing the exact per-account and per-currency financial movement, including reversals and corrections.

## **Case study 02 — Fraud analytics over billions of payment events**

### **Business requirement**

Identify patterns involving:

```
Large transaction amounts
Repeated payments
High merchant concentration
Unusual customer activity
Cross-channel frequency
Recent event windows
```

Example:

```
SELECT
    customer_id,

    COUNT(*) AS payment_count,

    SUM(amount) AS total_amount,

    MAX(amount) AS largest_payment

FROM fact_payment

WHERE payment_date >= '2026-12-01'

  AND payment_date < '2026-12-08'

  AND currency_code = 'SGD'

GROUP BY customer_id

HAVING COUNT(*) >= 20;
```

For SQL Server, consider `COUNT_BIG(*)` for queries whose group counts may exceed the integer range.

### **Analytical challenges**

```
High customer cardinality
Skew from very active customers
Large hash tables
Time-range elimination
Freshness requirements
```

### **Candidate optimization pipeline**

\#chatgpt-mermaid-\_r_8q1\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8q1\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8q1\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8q1\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8q1\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8q1\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8q1\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8q1\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8q1\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8q1\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8q1\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8q1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8q1\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8q1\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8q1\_ p{margin:0;}#chatgpt-mermaid-\_r_8q1\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8q1\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8q1\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8q1\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8q1\_ .label text,#chatgpt-mermaid-\_r_8q1\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8q1\_ .node rect,#chatgpt-mermaid-\_r_8q1\_ .node circle,#chatgpt-mermaid-\_r_8q1\_ .node ellipse,#chatgpt-mermaid-\_r_8q1\_ .node polygon,#chatgpt-mermaid-\_r_8q1\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8q1\_ .rough-node .label text,#chatgpt-mermaid-\_r_8q1\_ .node .label text,#chatgpt-mermaid-\_r_8q1\_ .image-shape .label,#chatgpt-mermaid-\_r_8q1\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8q1\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8q1\_ .rough-node .label,#chatgpt-mermaid-\_r_8q1\_ .node .label,#chatgpt-mermaid-\_r_8q1\_ .image-shape .label,#chatgpt-mermaid-\_r_8q1\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8q1\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8q1\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8q1\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8q1\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8q1\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8q1\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8q1\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8q1\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8q1\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8q1\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8q1\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8q1\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8q1\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8q1\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8q1\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8q1\_ .icon-shape,#chatgpt-mermaid-\_r_8q1\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8q1\_ .icon-shape p,#chatgpt-mermaid-\_r_8q1\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8q1\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8q1\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8q1\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8q1\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8q1\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8q1\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8q1\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8q1\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8q1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8q1\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8q1\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8q1\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8q1\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8q1\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8q1\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8q1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8q1\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8q1\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8q1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8q1\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8q1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8q1\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8q1\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8q1\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8q1\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8q1\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8q1\_ .node rect,#chatgpt-mermaid-\_r_8q1\_ .node circle,#chatgpt-mermaid-\_r_8q1\_ .node ellipse,#chatgpt-mermaid-\_r_8q1\_ .node polygon,#chatgpt-mermaid-\_r_8q1\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8q1\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8q1\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8q1\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8q1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8q1\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Recent payment eventsPartition and segmentskippingProject customer, amountand dateApply currency and eligibilityfiltersPartial customer aggregationCombine customer statesApply HAVINGFraud-feature results

Do not apply `HAVING COUNT(*) >= 20` independently to each shard before final combination unless customers are provably colocated or the algorithm otherwise guarantees correctness.

A customer with 12 payments on one shard and eight on another must still qualify globally.

### **Approximate features**

An exploratory distinct-customer feature may use HLL.

Exact settlement totals and authoritative fraud decisions requiring exact counts must use the required exact definition or a formally approved approximation policy.

## **Case study 03 — Operational analytics degrades payment latency**

### **Incident**

```
Database: SQL Server
Payment workload: 15,000 TPS
Reporting workload: broad hourly scans
```

Before reporting begins:

```
OLTP p99: 45 ms
CPU: 55%
```

During reporting:

```
OLTP p99: 600 ms
CPU: 95%
Grant waits and storage demand increase.
```

### **Investigation**

Use Lesson 17 diagnostics:

```
Query Store interval workload
Current memory grants
Scheduler runnable queues
Wait deltas
Actual analytical execution plans
Application connection-pool latency
```

The report accounts for a large fraction of new CPU and memory demand.

### **Alternative designs**

| Alternative                 | Benefit                             | Remaining risk                             |
| --------------------------- | ----------------------------------- | ------------------------------------------ |
| NCCI on transactional table | Reduce report scan/CPU demand       | Shared instance resources and DML overhead |
| Precomputed daily summary   | Avoid repeated detailed aggregation | Summary maintenance and freshness          |
| Reporting replica           | Separate foreground resources       | Replica lag and workload impact            |
| CDC-fed warehouse           | Stronger analytical isolation       | Pipeline correctness and freshness         |

The appropriate architecture depends on the required reporting freshness.

### **Illustrative outcome**

Original OLTP p99Isolated analytical architecture

0 ms200 ms400 ms600 ms800 ms09:0009:1509:3009:4510:0010:1510:30

A successful optimization protects transactional tail latency while continuing to satisfy analytical service objectives.

## **Case study 04 — Incorrect reporting caused by average-of-averages**

Suppose merchant A has:

| Period  | Payments | Total amount | Average |
| ------- | -------- | ------------ | ------- |
| Monday  | 10       | 1,000        | 100     |
| Tuesday | 990      | 19,800       | 20      |

Incorrect weekly average:

\\[ (100+20)/2=60 \\]

Correct:

\\[ (1000+19800)/(10+990)=20.8 \\]

The materialized summary should store:

```
SUM(amount)
COUNT(amount)
```

The higher-level report computes:

```
SUM(total_amount)
    / NULLIF(SUM(non_null_amount_count), 0)
```

Use suitable numeric types and explicitly controlled rounding.

This mistake is particularly easy to introduce when daily summary tables and distributed partial aggregation are combined.

## **Case study 05 — Revisit our six-table e-commerce analytical workload**

Recall the established six-table dataset:

| Table       | Population  |
| ----------- | ----------- |
| users       | 5 million   |
| products    | 500,000     |
| orders      | 50 million  |
| order_items | 150 million |
| reviews     | 20 million  |
| categories  | 5,000       |

The analytical query identifies leading product categories using recent completed orders, eligible premium customers, product publication status, revenue, buyer counts and review ratings.

A simplified row-flow model:

```
Eligible users: 150,000
    ↓
Completed qualifying orders: 600,000
    ↓
Order items: 1.8 million
    ↓
Join to reviews: 72 million
    ↓
Category aggregation
    ↓
HAVING and global top-N
```

The review join multiplies the sales population by an assumed average of 40 matching reviews.

Columnstore storage can make that workload faster, but it does not repair the incorrect financial grain.

### **Correct architectural approach**

\#chatgpt-mermaid-\_r_8r4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8r4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8r4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8r4\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8r4\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8r4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8r4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8r4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8r4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8r4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8r4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8r4\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8r4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8r4\_ p{margin:0;}#chatgpt-mermaid-\_r_8r4\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r4\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r4\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r4\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8r4\_ .label text,#chatgpt-mermaid-\_r_8r4\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r4\_ .node rect,#chatgpt-mermaid-\_r_8r4\_ .node circle,#chatgpt-mermaid-\_r_8r4\_ .node ellipse,#chatgpt-mermaid-\_r_8r4\_ .node polygon,#chatgpt-mermaid-\_r_8r4\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8r4\_ .rough-node .label text,#chatgpt-mermaid-\_r_8r4\_ .node .label text,#chatgpt-mermaid-\_r_8r4\_ .image-shape .label,#chatgpt-mermaid-\_r_8r4\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8r4\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8r4\_ .rough-node .label,#chatgpt-mermaid-\_r_8r4\_ .node .label,#chatgpt-mermaid-\_r_8r4\_ .image-shape .label,#chatgpt-mermaid-\_r_8r4\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8r4\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8r4\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8r4\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8r4\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8r4\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8r4\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8r4\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8r4\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8r4\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8r4\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8r4\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r4\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r4\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8r4\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r4\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8r4\_ .icon-shape,#chatgpt-mermaid-\_r_8r4\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8r4\_ .icon-shape p,#chatgpt-mermaid-\_r_8r4\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8r4\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8r4\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8r4\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8r4\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8r4\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8r4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8r4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8r4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8r4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8r4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8r4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8r4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r4\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8r4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8r4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8r4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8r4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8r4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r4\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8r4\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8r4\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8r4\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8r4\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8r4\_ .node rect,#chatgpt-mermaid-\_r_8r4\_ .node circle,#chatgpt-mermaid-\_r_8r4\_ .node ellipse,#chatgpt-mermaid-\_r_8r4\_ .node polygon,#chatgpt-mermaid-\_r_8r4\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8r4\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8r4\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8r4\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8r4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8r4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Eligible salesSales aggregation at requiredgrainProduct reviewsIndependent ratingaggregationCombine approvedcategory-level measuresHAVING and ranking

Two different objectives must be kept separate:

**Equivalent-result optimization:** preserve the original join semantics, including revenue multiplication and purchase-weighted rating behavior.

**Business-corrected optimization:** calculate actual sales independently from the intended review-rating measure and combine them only at an approved reporting grain.

The second is a business-definition correction, not simply a performance rewrite.

### **Modeled intermediate payload**

At 96 bytes per intermediate record:

\\[ 72M\times96=6.912\text{ GB} \\]

If a valid factorization keeps the principal sales-side population at 1.8 million records:

\\[ 1.8M\times96=172.8\text{ MB} \\]

Modeled reduction:

\\[ 6.912/0.1728=40 \\]

Combining grain-correct relational transformations with efficient analytical storage is often more valuable than applying columnstore alone.

# **31. Before-and-after execution plans**

We now connect the entire lesson to your primary learning objective: reading actual execution plans and understanding why one physical strategy is more efficient than another.

## **31.1 SQL Server — rowstore versus columnstore**

### **Analytical query**

```
SELECT
    merchant_id,

    currency_code,

    COUNT_BIG(*) AS payment_count,

    SUM(amount) AS total_amount

FROM dbo.PaymentFact_Row

WHERE payment_date >= '20260301'

  AND payment_date < '20260401'

  AND payment_status = 'completed'

GROUP BY
    merchant_id,
    currency_code;
```

Assume a large historical fact table without a suitable covering access path.

### **Before: illustrative actual plan**

```
Hash Match (Aggregate)
    Actual Execution Mode: Row
    Estimated Groups: 50,000
    Actual Groups: 220,000
    Warning: Spill to tempdb

    -> Filter
         Actual Rows: 25,000,000

         -> Clustered Index Scan
              Actual Rows Read: 300,000,000
              Actual Execution Mode: Row
```

Observed problems:

| Evidence                                | Interpretation                               |
| --------------------------------------- | -------------------------------------------- |
| 300M rows read                          | Broad physical access                        |
| 25M rows emitted                        | Large candidate rejection                    |
| Row execution mode                      | Potentially greater per-row CPU overhead     |
| Estimated groups 50K versus actual 220K | Aggregate-state underestimation              |
| Spill warning                           | Workspace insufficient for actual processing |

Cardinality Q-error at aggregation:

\\[ 220000/50000=4.4 \\]

### **Optimization**

Create an analytical copy or appropriate columnstore design:

```
CREATE CLUSTERED COLUMNSTORE INDEX CCI_PaymentFact

ON dbo.PaymentFact_Column

ORDER
(
    payment_date,
    merchant_id
);
```

Use the ordered CCI definition on SQL Server 2022 or later, with compatible schema and index configuration.

### **After: illustrative actual plan**

```
Hash Match (Aggregate)
    Actual Execution Mode: Batch
    Estimated Groups: 210,000
    Actual Groups: 220,000
    No spill observed

    -> Columnstore Index Scan
         Actual Execution Mode: Batch
         Predicate: date and status
         Applicable segment elimination
         Actual Output Rows: 25,000,000
```

Improved Q-error:

\\[ 220000/210000\approx1.048 \\]

The columnstore conversion alone does not guarantee better estimates; the scenario assumes that suitable statistics and physical-design changes have also improved estimation.

### **Before-and-after comparison**

| Metric                        | Rowstore | Optimized columnstore |
| ----------------------------- | -------- | --------------------- |
| Candidate physical population | 300M     | 35M                   |
| Qualifying records            | 25M      | 25M                   |
| Modeled scan payload          | 72 GB    | 900 MB                |
| CPU time                      | 180 s    | 24 s                  |
| Elapsed time                  | 65 s     | 8 s                   |
| Temporary I/O                 | 4 GB     | 0                     |
| Execution mode                | Row      | Batch                 |

### **Illustrative SQL Server optimization**

**Scan payload**

Before

72 GB

After

0.9 GB

**CPU time**

Before

180 s

After

24 s

**Elapsed time**

Before

65 s

After

8 s

**Temporary I/O**

Before

4 GB

After

0 GB

Elapsed speedup

# **8.13×**

CPU reduction

# **86.7%**

### **Diagnostic commands**

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
SET STATISTICS XML ON;

-- Execute the analytical query.

SET STATISTICS XML OFF;
```

Compare:

```
Actual Execution Mode
Actual Rows Read
Actual Rows
Segment reads and skipped segments
Locally aggregated rows, where applicable
MemoryGrantInfo
Spill warnings
CPU and elapsed time
```

## **31.2 PostgreSQL — heap scan versus BRIN and partition pruning**

### **Before: illustrative actual plan**

```
Finalize GroupAggregate
  -> Gather Merge
       Workers Planned: 4
       Workers Launched: 4

       -> Sort
            Sort Method: external merge
            Disk: 128000kB

            -> Partial HashAggregate
                 Batches: 17
                 Disk Usage: 256000kB

                 -> Parallel Seq Scan on payment_fact
                      Filter:
                        payment_date >= '2026-03-01'
                        AND payment_date < '2026-04-01'

Buffers:
  shared hit=120000
  shared read=2400000
  temp read=90000
  temp written=110000

Execution Time: 48000 ms
```

### **Analysis**

Logical shared-block access:

\\[ (120000+2400000)\times8192 \\]

Approximately 19.23 GiB.

Temporary-block transfer represented by the counters:

\\[ (90000+110000)\times8192 \\]

Approximately 1.53 GiB.

These are database-level block-access measurements, not necessarily physical device traffic.

### **Candidate optimization**

For a large, physically time-correlated heap:

```
CREATE INDEX ix_payment_fact_date_brin

ON payment_fact

USING BRIN(payment_date)

WITH
(
    pages_per_range = 128,

    autosummarize = on
);
```

Additionally evaluate:

```
Monthly partitioning
Group-key width
Preaggregation
Updated statistics
Appropriate analytical work_mem
```

### **After: illustrative actual plan**

```
HashAggregate
  Batches: 1
  Memory Usage: 49152kB

  -> Bitmap Heap Scan on payment_fact
       Recheck Cond:
         payment_date >= '2026-03-01'
         AND payment_date < '2026-04-01'

       Heap Blocks: lossy=180000

       -> Bitmap Index Scan
            on ix_payment_fact_date_brin

Buffers:
  shared hit=20000
  shared read=160000

Execution Time: 6200 ms
```

This alternative models a successful BRIN access path and an in-memory aggregate. A different PostgreSQL configuration may instead choose a pruned partition scan or parallel execution.

### **Before-and-after comparison**

| Metric                    | Before | After |
| ------------------------- | ------ | ----- |
| Shared-block accesses     | 2.52M  | 180K  |
| Temporary-block transfers | 200K   | 0     |
| Elapsed time              | 48 s   | 6.2 s |
| Aggregate spill           | Yes    | No    |

Shared-block reduction:

\\[ 1-180000/2520000=92.86\\% \\]

Elapsed speedup:

\\[ 48/6.2\approx7.74 \\]

### **Important conclusion**

PostgreSQL does not need native columnstore indexes to benefit from analytical optimization.

For time-selective queries, physical correlation and data skipping can eliminate much of the work.

For broad full-history analytics, a compatible columnar extension or external analytical engine may offer further benefits.

## **31.3 MySQL — full scan versus covering access versus HeatWave**

### **Before**

```
EXPLAIN ANALYZE

SELECT
    merchant_id,

    currency_code,

    SUM(amount)

FROM payment_fact

WHERE payment_date >= '2026-03-01'

  AND payment_date < '2026-04-01'

GROUP BY
    merchant_id,
    currency_code;
```

Illustrative iterator tree:

```
-> Table scan on temporary result
    -> Aggregate using temporary table
        -> Filter: payment_date range
            -> Table scan on payment_fact
                 rows=300000000 loops=1
```

### **Optimization A — covering index**

```
CREATE INDEX ix_payment_date_merchant_currency_amount

ON payment_fact
(
    payment_date,
    merchant_id,
    currency_code,
    amount
);
```

Illustrative after plan:

```
-> Table scan on temporary result
    -> Aggregate using temporary table
        -> Covering index range scan
             using ix_payment_date_merchant_currency_amount
             rows=25000000 loops=1
```

The index reduces access work and avoids additional base-table retrieval for the covered attributes.

However, because its leading key is a date range, it does not necessarily provide the required global merchant/currency grouping order.

A temporary aggregation strategy may remain appropriate.

### **Optimization B — supported analytical offload**

In a provisioned HeatWave environment with the relevant table loaded:

```
SET SESSION use_secondary_engine = FORCED;
```

```
EXPLAIN

SELECT
    merchant_id,

    currency_code,

    SUM(amount)

FROM payment_fact

WHERE payment_date >= '2026-03-01'

  AND payment_date < '2026-04-01'

GROUP BY
    merchant_id,
    currency_code;
```

Verify `Using secondary engine RAPID`.

### **Illustrative performance comparison**

0 s25 s50 s75 s100 sFull InnoDB scanCovering indexHeatWave offload

| Strategy        | Elapsed | Main improvement              |
| --------------- | ------- | ----------------------------- |
| Original InnoDB | 95 s    | Baseline                      |
| Covering index  | 23 s    | Reduced row-oriented access   |
| HeatWave        | 3.8 s   | Separate analytical execution |

These are not actual comparative benchmarks. The final strategy may use different compute resources, so this is an architectural comparison rather than an isolated storage-format experiment.

# **32. Practical laboratories**

The laboratories are organized into five tracks:

| Track                                         | Laboratories |
| --------------------------------------------- | ------------ |
| A — Storage and encoding                      | 01–07        |
| B — SQL Server analytics                      | 08–18        |
| C — PostgreSQL and MySQL                      | 19–28        |
| D — Distributed analytics and data modeling   | 29–36        |
| E — Lakehouse, HTAP and financial engineering | 37–44        |

All laboratories are implementation exercises, not knowledge assessments.

Use disposable databases and isolated infrastructure for index builds, memory experiments, CDC and replication.

## **32.1 Common reproducible analytical dataset**

We will generate one million payment records with controlled distributions.

### **Logical schema**

```
CREATE TABLE payment_fact_row
(
    payment_id BIGINT NOT NULL,

    payment_date DATE NOT NULL,

    merchant_id BIGINT NOT NULL,

    customer_id BIGINT NOT NULL,

    currency_code CHAR(3) NOT NULL,

    payment_status VARCHAR(20) NOT NULL,

    amount_minor BIGINT NOT NULL,

    amount DECIMAL(19,4) NOT NULL,

    fee DECIMAL(19,4) NOT NULL,

    payload VARCHAR(200) NOT NULL
);
```

Here, `amount_minor` is a scaled integer representing cents for this synthetic fixture. `amount` stores the exact decimal representation.

The `payload` column deliberately makes the rowstore wider, allowing us to measure column-projection benefits.

### **SQL Server data generation**

Use `dbo.PaymentFact_Row` as the table name for the SQL Server fixture.

```
WITH digits AS
(
    SELECT d

    FROM
    (
        VALUES
        (0), (1), (2), (3), (4),
        (5), (6), (7), (8), (9)
    ) v(d)
),
numbers AS
(
    SELECT
        a.d
        + b.d * 10
        + c.d * 100
        + e.d * 1000
        + f.d * 10000
        + g.d * 100000 AS n

    FROM digits a
    CROSS JOIN digits b
    CROSS JOIN digits c
    CROSS JOIN digits e
    CROSS JOIN digits f
    CROSS JOIN digits g
)
INSERT INTO dbo.PaymentFact_Row
(
    payment_id,
    payment_date,
    merchant_id,
    customer_id,
    currency_code,
    payment_status,
    amount_minor,
    amount,
    fee,
    payload
)
SELECT
    n + 1,

    DATEADD
    (
        DAY,
        n / 3000,
        CAST('20260101' AS DATE)
    ),

    1000 + n % 10000,

    100000 + n % 200000,

    CASE
        WHEN n % 4 = 0 THEN 'USD'
        ELSE 'SGD'
    END,

    CASE
        WHEN n % 10 = 0 THEN 'pending'
        ELSE 'completed'
    END,

    (n % 100000) + 1,

    CAST((n % 100000) + 1 AS DECIMAL(19,4))
        / 100,

    0.50,

    REPLICATE('X', 200)

FROM numbers;
```

### **PostgreSQL data generation**

```
INSERT INTO payment_fact_row
(
    payment_id,
    payment_date,
    merchant_id,
    customer_id,
    currency_code,
    payment_status,
    amount_minor,
    amount,
    fee,
    payload
)
SELECT
    n + 1,

    DATE '2026-01-01' + n / 3000,

    1000 + n % 10000,

    100000 + n % 200000,

    CASE
        WHEN n % 4 = 0 THEN 'USD'
        ELSE 'SGD'
    END,

    CASE
        WHEN n % 10 = 0 THEN 'pending'
        ELSE 'completed'
    END,

    (n % 100000) + 1,

    ((n % 100000) + 1)::NUMERIC / 100,

    0.50,

    repeat('X', 200)

FROM generate_series(0, 999999) AS g(n)

ORDER BY n;
```

Then:

```
ANALYZE payment_fact_row;
```

### **MySQL data generation**

Create a digit table:

```
CREATE TABLE lab_digits
(
    d INT PRIMARY KEY
);
```

```
INSERT INTO lab_digits

VALUES
    (0), (1), (2), (3), (4),
    (5), (6), (7), (8), (9);
```

Populate:

```
INSERT INTO payment_fact_row
(
    payment_id,
    payment_date,
    merchant_id,
    customer_id,
    currency_code,
    payment_status,
    amount_minor,
    amount,
    fee,
    payload
)
SELECT
    n + 1,

    DATE_ADD
    (
        '2026-01-01',
        INTERVAL (n DIV 3000) DAY
    ),

    1000 + MOD(n, 10000),

    100000 + MOD(n, 200000),

    CASE
        WHEN MOD(n, 4) = 0 THEN 'USD'
        ELSE 'SGD'
    END,

    CASE
        WHEN MOD(n, 10) = 0 THEN 'pending'
        ELSE 'completed'
    END,

    MOD(n, 100000) + 1,

    (MOD(n, 100000) + 1) / 100.0,

    0.50,

    REPEAT('X', 200)

FROM
(
    SELECT
        a.d
        + b.d * 10
        + c.d * 100
        + e.d * 1000
        + f.d * 10000
        + g.d * 100000 AS n

    FROM lab_digits a
    CROSS JOIN lab_digits b
    CROSS JOIN lab_digits c
    CROSS JOIN lab_digits e
    CROSS JOIN lab_digits f
    CROSS JOIN lab_digits g
) numbers;
```

Refresh applicable statistics:

```
ANALYZE TABLE payment_fact_row;
```

### **Expected dataset distribution**

| Property              | Expected value    |
| --------------------- | ----------------- |
| Total records         | 1,000,000         |
| Completed payments    | 900,000           |
| Pending payments      | 100,000           |
| Distinct merchants    | 10,000            |
| Distinct customers    | 200,000           |
| SGD records           | 750,000           |
| USD records           | 250,000           |
| First date            | January 1, 2026   |
| Last date             | November 30, 2026 |
| Full March population | 93,000            |

The fixture deliberately correlates some attributes through modulo expressions.

This produces useful analytical compression and selectivity experiments but is not intended to model realistic banking randomness.

### **Standard benchmark query**

```
SELECT
    merchant_id,

    currency_code,

    COUNT(*) AS payment_count,

    SUM(amount) AS total_amount

FROM payment_fact_row

WHERE payment_date >= '2026-03-01'

  AND payment_date < '2026-04-01'

  AND payment_status = 'completed'

GROUP BY
    merchant_id,
    currency_code;
```

Adapt the table name and use `COUNT_BIG` in SQL Server as appropriate.

Expected total completed records across the resulting groups:

\\[ 93000\times0.9=83700 \\]

This gives you a deterministic correctness baseline.

## **Track A — Storage and compression internals**

### **Laboratory 01 — Row-width projection**

Compare:

```
SELECT SUM(amount)
FROM payment_fact_row;
```

With a full-record retrieval:

```
SELECT *
FROM payment_fact_row;
```

Use server-side measurements separately from client transfer and rendering.

These queries return different results; the purpose is to study projection and result-transfer costs, not claim equivalent-query speedup.

### **Laboratory 02 — Dictionary encoding**

Implement a dictionary encoder:

```
values = [    "SGD", "USD", "SGD",    "EUR", "SGD", "USD"]dictionary = {}encoded = []for value in values:    if value not in dictionary:        dictionary[value] = len(dictionary)    encoded.append(dictionary[value])print(dictionary)print(encoded)
```

Calculate ideal identifier width and compare low-cardinality and high-cardinality inputs.

### **Laboratory 03 — Run-length encoding**

```
from itertools import groupbyvalues = [1] * 1000 + [2] * 1000 + [3] * 1000runs = [    (key, sum(1 for _ in group))    for key, group in groupby(values)]print(runs)
```

Shuffle the values using a reproducible random seed and repeat.

Compare run counts before and after shuffling.

### **Laboratory 04 — Bit-packing model**

```
import mathvalues = [1000, 1001, 1004, 1007]base = min(values)offsets = [x - base for x in values]bits = max(offsets).bit_length()print("Base:", base)print("Offsets:", offsets)print("Bits per offset:", bits)
```

The code calculates packing requirements; it does not implement a complete binary codec.

### **Laboratory 05 — Delta encoding**

Generate monotonically increasing timestamps and compare original values with successive differences.

Repeat with randomly ordered timestamps.

Observe why sorted sequences often compress more effectively.

### **Laboratory 06 — Scalar versus vectorized processing**

Using NumPy in a local Python environment:

```
import numpy as npimport timeamounts = np.arange(    1_000_000,    dtype=np.int64)start = time.perf_counter()scalar_total = sum(    int(x)    for x in amounts    if x > 500_000)scalar_time = time.perf_counter() - startstart = time.perf_counter()vector_total = amounts[    amounts > 500_000].sum()vector_time = time.perf_counter() - startassert scalar_total == int(vector_total)print(scalar_time, vector_time)
```

This illustrates array-oriented execution versus interpreted Python iteration. It is not an isolated measurement of SIMD hardware speedup.

### **Laboratory 07 — Late materialization**

Create arrays for status, currency, merchant and amount.

Build a Boolean selection mask from status and currency.

Gather merchant and amount only for matching positions.

Compare materialized populations at 1%, 10%, 50% and 100% selectivity.

## **Track B — SQL Server columnstore and batch mode**

### **Laboratory 08 — Establish rowstore baseline**

Create a clustered rowstore index:

```
CREATE UNIQUE CLUSTERED INDEX CX_PaymentFact_Row

ON dbo.PaymentFact_Row(payment_id);
```

Run the standard benchmark query with actual execution plans, `STATISTICS IO` and `STATISTICS TIME`.

Record the baseline.

### **Laboratory 09 — Create clustered columnstore**

```
SELECT *

INTO dbo.PaymentFact_Column

FROM dbo.PaymentFact_Row;
```

```
CREATE CLUSTERED COLUMNSTORE INDEX CCI_PaymentFact

ON dbo.PaymentFact_Column;
```

Repeat the same analytical query.

Validate group-level results against the rowstore table.

### **Laboratory 10 — Compare physical storage size**

```
EXEC sys.sp_spaceused N'dbo.PaymentFact_Row';

EXEC sys.sp_spaceused N'dbo.PaymentFact_Column';
```

Compare data and index storage.

Ensure the comparison includes equivalent logical data and identifies any additional indexes.

The repetitive synthetic payload may produce unusually favorable compression.

### **Laboratory 11 — Inspect rowgroup quality**

Use the physical-statistics query from Section 8.

Record:

```
Compressed group count
Open and closed groups
Average rows/group
Deleted rows
Trim reasons
Compressed bytes
```

### **Laboratory 12 — Delta-store accumulation**

Insert a small batch into the CCI table using new payment IDs.

Inspect rowgroup state before and after insertion.

Then execute:

```
ALTER INDEX CCI_PaymentFact

ON dbo.PaymentFact_Column

REORGANIZE

WITH
(
    COMPRESS_ALL_ROW_GROUPS = ON
);
```

Inspect resulting states.

### **Laboratory 13 — Deleted-row maintenance**

Delete a controlled subset from the columnstore laboratory copy.

Inspect deleted-row percentages.

Compare scan measurements before and after suitable maintenance.

Do not expect a small test to reproduce every background-merge behavior.

### **Laboratory 14 — Segment elimination**

Increase the fixture to several million records so that multiple compressed rowgroups exist.

Run date-selective analytical queries.

Capture segment reads and skips.

One million rows may occupy only one major rowgroup, which limits the ability to demonstrate meaningful rowgroup elimination.

### **Laboratory 15 — Ordered columnstore**

Create an appropriately sized analytical copy and an ordered CCI:

```
CREATE CLUSTERED COLUMNSTORE INDEX CCI_PaymentFact_Ordered

ON dbo.PaymentFact_Ordered

ORDER(payment_date);
```

Compare with an unordered CCI over equivalent data.

Inspect segment ranges, segment elimination, compression and index-build time.

### **Laboratory 16 — Batch mode on rowstore**

Compare the same rowstore aggregation with and without:

```
OPTION
(
    USE HINT('DISALLOW_BATCH_MODE')
);
```

Confirm that the unhinted plan actually uses batch mode before attributing a difference to execution mode.

### **Laboratory 17 — Aggregate pushdown**

Run:

```
SELECT
    MIN(amount_minor),
    MAX(amount_minor),
    SUM(amount_minor),
    COUNT_BIG(amount_minor)

FROM dbo.PaymentFact_Column;
```

Inspect applicable locally aggregated row counts.

Compare with more complex expressions and observe differences in execution eligibility.

### **Laboratory 18 — Nonclustered columnstore and OLTP overhead**

Create an NCCI on the rowstore laboratory table.

Measure:

```
Analytical query duration
Point-lookup latency
Insert throughput
Update throughput
Log generation
Index storage
```

Repeat with the NCCI removed.

This laboratory is important because analytical gains may introduce measurable write-maintenance costs.

## **Track C — PostgreSQL and MySQL analytical execution**

### **Laboratory 19 — PostgreSQL parallel aggregation**

Execute the standard query using:

```
EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
```

Compare session configurations:

```
SET max_parallel_workers_per_gather = 0;
```

```
SET max_parallel_workers_per_gather = 4;
```

Inspect worker launches, Partial Aggregate and Finalize Aggregate operators where selected.

Restore the setting afterward.

### **Laboratory 20 — PostgreSQL BRIN**

Create:

```
CREATE INDEX ix_lab_date_brin

ON payment_fact_row

USING BRIN(payment_date)

WITH (pages_per_range = 128);
```

Compare against the baseline date-range query.

Inspect heap blocks and rows removed by index recheck.

### **Laboratory 21 — BRIN range granularity**

Compare `pages_per_range` values of:

```
32
128
512
```

Test one index design at a time or otherwise isolate the chosen access path.

Measure index size, candidate heap ranges and query duration.

### **Laboratory 22 — BRIN physical correlation**

Create a randomly ordered copy:

```
CREATE TABLE payment_fact_random

AS

SELECT *

FROM payment_fact_row

ORDER BY random();
```

Create equivalent BRIN indexes on both copies and analyze both tables.

Compare:

```
pg_stats.correlation
Heap blocks accessed
False-positive rechecks
Execution duration
```

### **Laboratory 23 — PostgreSQL columnar extension**

If a compatible extension is available, create an equivalent columnar table using its supported access method.

Compare:

```
Storage footprint
Single-column scans
Multi-column scans
Selective date filters
Grouping performance
Supported update behavior
```

If no extension is installed, complete the native PostgreSQL BRIN and materialized-view exercises instead.

### **Laboratory 24 — PostgreSQL materialized view**

Build the daily summary from Section 23, adapting it to the fixture.

Compare exact results and query cost against aggregation from the detailed table.

Measure refresh cost and query savings.

### **Laboratory 25 — MySQL covering index**

```
CREATE INDEX ix_lab_date_merchant_currency_amount

ON payment_fact_row
(
    payment_date,
    merchant_id,
    currency_code,
    payment_status,
    amount
);
```

Compare traditional EXPLAIN and EXPLAIN ANALYZE.

Inspect range access, coverage and temporary aggregation behavior.

### **Laboratory 26 — MySQL analytical temporary processing**

Run a broad grouped and ordered query.

```
SELECT
    customer_id,

    SUM(amount_minor) AS total_minor

FROM payment_fact_row

GROUP BY customer_id

ORDER BY total_minor DESC;
```

Inspect Performance Schema digest statistics, temporary-table counters and sort activity.

A temporary table or filesort does not, by itself, prove physical disk spilling.

### **Laboratory 27 — MySQL summary-table maintenance**

Build a daily merchant/currency summary.

Compare:

```
Full fact aggregation
Summary-table access
Summary refresh cost
Late-arriving payment correction
```

Verify exact decimal results.

### **Laboratory 28 — MySQL HeatWave**

If you have a supported HeatWave environment:

```
SET SESSION use_secondary_engine = OFF;
```

Benchmark the query.

Then:

```
SET SESSION use_secondary_engine = FORCED;
```

Repeat and verify actual offload.

Measure source-system interference and freshness as well as analytical duration.

This is an optional service-dependent laboratory, not a feature available on every MySQL installation.

## **Track D — Analytical SQL and distributed processing**

### **Laboratory 29 — Star schema**

Create the merchant dimension from Section 18.

Populate one dimension record per distinct merchant.

Compare:

```
Fact-only aggregation
Fact-to-dimension join
Filtered dimension join
```

Record estimated and actual cardinalities at the join.

### **Laboratory 30 — Bitmap-filter investigation**

Use a sufficiently large SQL Server fact table and a selectively filtered dimension.

Inspect the actual plan for applicable bitmap-filter behavior.

Compare the fact-scan output population with exact join output.

Do not force the conclusion that a bitmap filter must appear.

### **Laboratory 31 — GROUPING SETS and ROLLUP**

Use the four-record region/channel fixture from Section 20.

Compare:

```
GROUP BY
ROLLUP
GROUPING SETS
CUBE
```

For ordinary MySQL, implement unavailable grouping combinations using explicit `UNION ALL` branches.

Verify totals and distinguish generated subtotal NULLs from data NULLs.

### **Laboratory 32 — Cube explosion**

Construct three dimensions with cardinalities 10, 8 and 5.

Measure the number of produced cube groups when all combinations exist.

Expected:

\\[ 11\times9\times6=594 \\]

Then increase cardinality and observe the effect on workspace and execution time.

### **Laboratory 33 — Exact versus approximate distinct**

For SQL Server:

```
SELECT
    COUNT_BIG(DISTINCT customer_id)
        AS exact_count,

    APPROX_COUNT_DISTINCT(customer_id)
        AS approximate_count

FROM dbo.PaymentFact_Column;
```

Calculate:

\\[ \text{Relative error} = \frac{|\text{estimate}-\text{exact}|}{\text{exact}} \\]

Compare duration and memory.

For PostgreSQL, use a compatible HLL extension if installed. For ordinary MySQL, use an external compatible sketch implementation or exact counting.

### **Laboratory 34 — Distributed HLL merge**

Construct overlapping identity sets for two simulated shards.

Calculate exact union cardinality.

Then build compatible sketches and merge them.

Compare with the incorrect sum of local cardinality estimates.

### **Laboratory 35 — Window aggregation rewrite**

Generate detailed ledger entries.

Compare:

```
Running balance per individual entry
Daily movement preaggregation
Cumulative movement per day
```

Verify daily closing values against the detailed calculation.

Do not compare the two result populations as if they were identical reports.

### **Laboratory 36 — Distributed partial aggregation**

Create four logical shard datasets.

Calculate local:

```
SELECT
    merchant_id,
    currency_code,
    SUM(amount),
    COUNT(amount)

FROM payment_fact_row

GROUP BY
    merchant_id,
    currency_code;
```

Merge partial states by merchant and currency.

Compare with a reference computation over all records.

Measure the raw detail payload versus partial-state payload.

## **Track E — Lakehouse, HTAP and financial engineering**

### **Laboratory 37 — Parquet file inspection**

Run the PyArrow example from Section 25.

Inspect:

```
Number of row groups
Column chunks
Min/max statistics
Compressed sizes
Encodings
Selected columns
```

### **Laboratory 38 — Ordered versus random Parquet**

Write two files containing equivalent data:

```
import pyarrow.compute as pcordered_indices = pc.sort_indices(    table,    sort_keys=[("payment_date", "ascending")])ordered = table.take(ordered_indices)
```

For the randomly ordered variant, use a reproducible shuffled row-index array.

Write both using the same codec and row-group size.

Compare date-range skipping opportunities and file sizes.

### **Laboratory 39 — Parquet row-group sizing**

Write equivalent files with:

```
1,000 rows/group
10,000 rows/group
100,000 rows/group
```

Compare metadata size, compression, selective-read duration and full-scan duration.

### **Laboratory 40 — Materialization break-even**

Measure:

```
Original detailed query CPU
Summary query CPU
Summary refresh CPU
Queries per reporting interval
```

Use the materialization calculator from Section 23 to evaluate resource economics.

Include refresh-related OLTP interference.

### **Laboratory 41 — HTAP concurrent workload**

Run a steady payment workload alongside a large analytical aggregation.

Capture:

```
OLTP successful TPS
OLTP p50/p95/p99
Analytical query duration
CPU and memory pressure
Storage throughput
Wait statistics
```

Repeat after adding the analytical optimization or introducing workload isolation.

### **Laboratory 42 — CDC replay and duplicate events**

Simulate:

```
Insert payment version 1
Update payment version 2
Replay version 2
Update payment version 3
Deliver stale version 1
```

Implement version-aware current-state maintenance.

Verify that the final analytical amount matches the authoritative payment state.

### **Laboratory 43 — Financial reconciliation and watermark**

Generate source and target data with:

```
A missing payment
A duplicate payment
A late-arriving reversal
An incorrect currency grouping
An incomplete source cutoff
```

Design validation queries that detect every discrepancy.

Reconcile by source identity, payment identity, currency and applicable accounting period.

### **Laboratory 44 — Complete analytical architecture benchmark**

Combine Lessons 01–19 into one end-to-end experiment.

Compare these architectures where available:

| Variant | Architecture                                  |
| ------- | --------------------------------------------- |
| A       | Unoptimized rowstore                          |
| B       | Optimized rowstore and covering indexes       |
| C       | Partitioned and data-skipping rowstore        |
| D       | Native or extension-provided columnar storage |
| E       | Materialized analytical summary               |
| F       | Isolated analytical or CDC-fed platform       |

For each, record:

```
Physical storage size
Scan population
Column projection
Partition and segment elimination
CPU and elapsed time
Memory workspace
Temporary I/O
Network bytes
OLTP interference
Data freshness
Financial correctness
```

The outcome should identify which architecture satisfies the complete workload requirements, not simply which one produces the fastest isolated SELECT.

## **32.2 Laboratory completion tracker**

### **Lesson 19 laboratories**

0 / 44

01 — Row-width projection

02 — Dictionary encoding

03 — Run-length encoding

04 — Bit-packing model

05 — Delta encoding

06 — Scalar versus vectorized processing

07 — Late materialization

08 — SQL Server rowstore baseline

09 — Clustered columnstore

10 — Storage size comparison

11 — Rowgroup quality

12 — Delta-store lifecycle

13 — Deleted-row maintenance

14 — Segment elimination

15 — Ordered columnstore

16 — Batch mode on rowstore

17 — Aggregate pushdown

18 — NCCI and OLTP overhead

19 — PostgreSQL parallel aggregation

20 — PostgreSQL BRIN

21 — BRIN range granularity

22 — BRIN physical correlation

23 — PostgreSQL columnar extension

24 — PostgreSQL materialized view

25 — MySQL covering access

26 — MySQL temporary processing

27 — MySQL summary maintenance

28 — MySQL HeatWave

29 — Star schema

30 — Bitmap-filter investigation

31 — Grouping sets and rollup

32 — Cube cardinality

33 — Exact versus approximate distinct

34 — Distributed HLL merge

35 — Window aggregation rewrite

36 — Distributed partial aggregation

37 — Parquet inspection

38 — Ordered versus random Parquet

39 — Parquet row-group sizing

40 — Materialization economics

41 — HTAP concurrency

42 — CDC replay

43 — Financial reconciliation

44 — Complete architecture benchmark

&#x20;Copy laboratory checklist

# **33. Analytical performance investigation framework**

When an analytical query is slow, follow a systematic investigation sequence.

## **33.1 Decision tree**

\#chatgpt-mermaid-\_r_951\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_951\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_951\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_951\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_951\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_951\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_951\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_951\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_951\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_951\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_951\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_951\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_951\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_951\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_951\_ p{margin:0;}#chatgpt-mermaid-\_r_951\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_951\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_951\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_951\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_951\_ .label text,#chatgpt-mermaid-\_r_951\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_951\_ .node rect,#chatgpt-mermaid-\_r_951\_ .node circle,#chatgpt-mermaid-\_r_951\_ .node ellipse,#chatgpt-mermaid-\_r_951\_ .node polygon,#chatgpt-mermaid-\_r_951\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_951\_ .rough-node .label text,#chatgpt-mermaid-\_r_951\_ .node .label text,#chatgpt-mermaid-\_r_951\_ .image-shape .label,#chatgpt-mermaid-\_r_951\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_951\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_951\_ .rough-node .label,#chatgpt-mermaid-\_r_951\_ .node .label,#chatgpt-mermaid-\_r_951\_ .image-shape .label,#chatgpt-mermaid-\_r_951\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_951\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_951\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_951\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_951\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_951\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_951\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_951\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_951\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_951\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_951\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_951\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_951\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_951\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_951\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_951\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_951\_ .icon-shape,#chatgpt-mermaid-\_r_951\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_951\_ .icon-shape p,#chatgpt-mermaid-\_r_951\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_951\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_951\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_951\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_951\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_951\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_951\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_951\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_951\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_951\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_951\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_951\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_951\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_951\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_951\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_951\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_951\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_951\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_951\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_951\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_951\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_951\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_951\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_951\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_951\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_951\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_951\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_951\_ .node rect,#chatgpt-mermaid-\_r_951\_ .node circle,#chatgpt-mermaid-\_r_951\_ .node ellipse,#chatgpt-mermaid-\_r_951\_ .node polygon,#chatgpt-mermaid-\_r_951\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_951\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_951\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_951\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_951\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_951\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Slow analytical queryIs the result grain correct?Correct joins andaggregation semanticsToo much physical datascanned?Partition pruning and dataskippingToo many columns or widerecords?Projection and physicallayoutCPU-bound execution?Vectorization and expressionoptimizationLarge hash or sort state?Preaggregation, memory andgroup cardinalityDistributed exchangebottleneck?Colocation and partialaggregationInvestigate waits andinfrastructureValidate equivalent orapproved resultsNoYesYesNoYesNoYesNoYesNoYesNo

The first question is correctness, not columnstore availability.

## **33.2 Analytical plan-reading checklist**

Inspect execution plans in this order:

| Step | Investigation                              |
| ---- | ------------------------------------------ |
| 1    | Logical fact grain and join correctness    |
| 2    | Total source cardinality                   |
| 3    | Partitions accessed                        |
| 4    | Segments or block ranges accessed          |
| 5    | Required columns and row width             |
| 6    | Rows read versus rows returned             |
| 7    | Predicate placement                        |
| 8    | Row mode versus batch mode                 |
| 9    | Join build-side and probe-side populations |
| 10   | Partial and final aggregation              |
| 11   | Actual versus estimated group cardinality  |
| 12   | Memory grant or operator workspace         |
| 13   | Hash and sort spills                       |
| 14   | Distributed exchange and worker skew       |
| 15   | Result correctness and reporting cutoff    |

## **33.3 What to collect from each engine**

| Diagnostic area          | SQL Server                                   | PostgreSQL                            | MySQL                                         |
| ------------------------ | -------------------------------------------- | ------------------------------------- | --------------------------------------------- |
| Actual plan              | Actual Showplan XML                          | EXPLAIN ANALYZE                       | EXPLAIN ANALYZE                               |
| Scan work                | Rows read, logical reads, segment statistics | BUFFERS, rows removed                 | Rows examined, iterator counts                |
| Physical columnar health | Rowgroup and segment DMVs                    | Extension-specific metrics            | HeatWave-specific metrics                     |
| Data skipping            | Segment and partition elimination            | BRIN and partition pruning            | Partition pruning; analytical-engine metadata |
| CPU and duration         | Query Store, DMVs                            | Statement and OS telemetry            | Performance Schema                            |
| Aggregate memory         | Grants and spill warnings                    | Memory Usage, Batches, Disk Usage     | Temporary-processing evidence                 |
| Analytical offload       | Physical index and execution mode            | Extension or external-plan evidence   | Secondary-engine EXPLAIN                      |
| Historical performance   | Query Store                                  | External pg_stat_statements snapshots | External digest snapshots                     |

# **34. Analytical architecture decision matrix**

| Business problem                   | Preferred candidate                     | Important caution                     |
| ---------------------------------- | --------------------------------------- | ------------------------------------- |
| Broad fact scans                   | Columnar representation                 | Check update workload                 |
| Narrow historical date filters     | Partitioning and data skipping          | Ensure physical correlation           |
| Rowstore CPU-intensive aggregation | Batch mode where supported              | Does not reduce all I/O               |
| Large repeated categorical values  | Dictionary compression                  | High-cardinality limitations          |
| Append-ordered historical data     | RLE, delta and range skipping           | Late changes can degrade organization |
| Large filtered star join           | Bitmap filtering or semijoin reduction  | Preserve exact join results           |
| Repeated expensive reports         | Materialized summary                    | Freshness and refresh overhead        |
| Exact high-cardinality distinct    | Hash/sort or distributed deduplication  | Workspace requirements                |
| Exploratory distinct population    | HyperLogLog                             | Statistical error contract            |
| Historical account windows         | Appropriate ordering and preaggregation | Preserve opening balances             |
| Large distributed fact aggregation | Worker-local partial states             | Correct merge semantics               |
| Data-lake analytics                | Parquet and appropriate table format    | File and metadata maintenance         |
| OLTP reporting interference        | HTAP or analytical offload              | Resource isolation must be measured   |
| Near-real-time reporting           | CDC-based pipeline                      | Replay and completeness guarantees    |
| Authoritative regulatory reporting | Exact, reconciled analytical dataset    | Consistent reporting cutoff           |

# **35. Production analytical anti-patterns**

| Anti-pattern                                                           | Correct engineering practice                   |
| ---------------------------------------------------------------------- | ---------------------------------------------- |
| Assume columnstore accelerates every operation                         | Match physical representation to workload      |
| Replace all transactional B-tree indexes                               | Preserve selective transactional access        |
| Treat columnstore and batch mode as identical                          | Distinguish storage from execution             |
| Build millions of tiny compressed groups                               | Optimize loading and group quality             |
| Ignore delta-store accumulation                                        | Monitor physical rowgroup states               |
| Apply B-tree fragmentation thresholds to CCI                           | Use deleted rows and rowgroup quality          |
| Load randomly ordered historical records                               | Evaluate ordering for skipping and compression |
| Assume ordered columnstore guarantees output order                     | Use explicit SQL ORDER BY                      |
| Assume SIMD width equals speedup                                       | Consider CPU and memory bottlenecks            |
| Read every column from an analytical dataset                           | Project only required attributes               |
| Confuse BRIN with columnstore                                          | BRIN summarizes rowstore block ranges          |
| Assume extension storage means fully vectorized execution              | Verify executor architecture                   |
| Assume HeatWave is installed in ordinary MySQL                         | Verify service and offload eligibility         |
| Join facts at incompatible grains                                      | Establish cardinality and business semantics   |
| Average local or daily averages                                        | Merge sums and counts                          |
| Sum distinct counts across overlapping populations                     | Deduplicate or merge compatible sketches       |
| Use full CUBE for high-cardinality dimensions indiscriminately         | Select required grouping sets                  |
| Filter historical records before calculating required running balances | Preserve window input semantics                |
| Approximate settlement totals                                          | Maintain exact financial arithmetic            |
| Treat ordinary views as persisted aggregates                           | Verify materialization                         |
| Refresh summary tables without cutoff control                          | Maintain consistent reporting boundaries       |
| Assume Parquet provides database transactions                          | Use suitable table-management mechanisms       |
| Ignore small-file overhead                                             | Compact and manage metadata                    |
| Run unrestricted OLAP on latency-critical OLTP                         | Implement workload isolation                   |
| Count duplicate CDC events as new payments                             | Apply idempotent change processing             |
| Treat maximum observed timestamp as completeness                       | Track verified watermarks                      |
| Compare different hardware as a storage-only benchmark                 | Control measurement conditions                 |

# **36. Production readiness checklist**

### **Analytical platform readiness**

0/24

Analytical fact grain is explicitly defined

Financial amounts preserve exact precision and currency semantics

Rowstore versus columnstore choice is workload-driven

Transactional access paths remain appropriate

Columnstore loading strategy is validated

Rowgroup and deleted-row health are observable

Physical ordering supports dominant analytical predicates

Partition and segment elimination are verified in plans

Batch-mode or vectorized execution is verified where applicable

Memory grants, hash states and spills are measured

Star-join cardinality and dimension uniqueness are validated

Grouping sets are restricted to required reporting levels

Approximation is governed by an explicit accuracy contract

Window functions preserve required historical inputs

Materialized summaries have a freshness and refresh policy

Distributed aggregates preserve correct merge state

Parquet schemas preserve decimal and timestamp semantics

File size, row groups and metadata maintenance are managed

HTAP interference is measured with concurrent OLTP

CDC updates, deletions and duplicate replay are handled

Change-retention and checkpoint recovery are tested

Verified source completeness watermarks are retained

Financial reconciliation is performed at a common cutoff

Performance gains are validated under comparable conditions

&#x20;Copy production checklist

# **37. Cross-engine analytical cheat sheet**

## **37.1 Feature comparison**

| Capability                            | SQL Server                                            | PostgreSQL 18 core                     | MySQL 8.4 InnoDB                           |
| ------------------------------------- | ----------------------------------------------------- | -------------------------------------- | ------------------------------------------ |
| Row-oriented storage                  | Yes                                                   | Yes                                    | Yes                                        |
| Native clustered columnstore          | Yes                                                   | No                                     | No                                         |
| Native nonclustered columnstore       | Yes                                                   | No                                     | No                                         |
| Native batch-mode operators           | Yes                                                   | No directly equivalent general feature | No directly equivalent general feature     |
| Batch mode on rowstore                | Supported on eligible queries                         | No equivalent                          | No equivalent                              |
| Native BRIN                           | No                                                    | Yes                                    | No                                         |
| Native partition pruning              | Yes                                                   | Yes                                    | Yes                                        |
| Columnar analytical extension/service | Native and separate products                          | Additional extensions                  | HeatWave service                           |
| Local parallel query                  | Yes                                                   | Yes                                    | More limited ordinary InnoDB SQL execution |
| Native GROUPING SETS                  | Yes                                                   | Yes                                    | No general equivalent                      |
| Native ROLLUP                         | Yes                                                   | Yes                                    | Yes                                        |
| Native CUBE                           | Yes                                                   | Yes                                    | No general equivalent                      |
| Native approximate distinct aggregate | Yes                                                   | No ordinary built-in equivalent        | No ordinary built-in equivalent            |
| Materialized results                  | Indexed views                                         | Materialized views                     | Explicit summary tables                    |
| Automatic materialized maintenance    | Indexed views, subject to restrictions                | No general core incremental refresh    | Application/ETL-managed summaries          |
| Window functions                      | Yes                                                   | Yes                                    | Yes                                        |
| CDC source                            | Transaction-log CDC                                   | WAL logical decoding                   | Binary-log events                          |
| HTAP                                  | Columnstore operational analytics and offload options | Replication and extensions             | HeatWave and replication                   |

Separate products, extensions and services can expand these capabilities.

## **37.2 Essential analytical formulas**

| Concept                           | Formula                                                   |
| --------------------------------- | --------------------------------------------------------- |
| Raw rowstore payload              | \\(N\times W\\)                                           |
| Projected column payload          | \\(N\times C\\)                                           |
| Compression ratio                 | Original bytes / encoded bytes                            |
| Dictionary ID width               | \\(\lceil\log_2 D\rceil\\)                                |
| RLE payload                       | Runs × bytes per run                                      |
| Frame-of-reference bits           | \\(\lceil\log_2(max-min+1)\rceil\\)                       |
| Minimum SQL Server CCI rowgroups  | \\(\lceil N/1048576\rceil\\)                              |
| Deleted-row percentage            | Deleted rows / physical rows                              |
| Segment-elimination ratio         | Skipped groups / total groups                             |
| BRIN range count                  | Ceiling of heap pages / pages per range                   |
| Batch count                       | Ceiling of records / batch capacity                       |
| SIMD lane capacity                | Vector bits / element bits                                |
| Memory-bandwidth lower bound      | Transferred bytes / effective bandwidth                   |
| Late-materialization payload      | \\(NP+NsC\\), for predicate width P and remaining width C |
| Bloom-filter false-positive model | \\((1-e^{-kn/m})^k\\)                                     |
| CUBE grouping-set count           | \\(2^D\\)                                                 |
| Full dense cube group population  | Product of each dimension cardinality + 1                 |
| HLL relative standard error       | \\(1.04/\sqrt m\\)                                        |
| Hash aggregate workspace          | Distinct groups × modeled bytes/group                     |
| Global AVG                        | Total sum / total non-NULL count                          |
| CDC backlog growth                | Generation rate − apply rate                              |
| Catch-up duration                 | Backlog / net recovery apply rate                         |
| Query speedup                     | Original duration / optimized duration                    |

# **38. Official technical references**

## **SQL Server**

| Documentation                                                                                                                                                                                                        | Subject                                   |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------- |
| [Columnstore indexes overview](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/columnstore-indexes-overview?view=sql-server-ver17\&utm_source=chatgpt.com)                                        | Native columnstore architecture           |
| [Columnstore query performance](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/columnstore-indexes-query-performance?view=sql-server-ver16\&utm_source=chatgpt.com)                              | Elimination, batch execution and pushdown |
| [Columnstore design guidance](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/columnstore-indexes-design-guidance?utm_source=chatgpt.com)                                                         | Physical design choices                   |
| [Columnstore data loading guidance](https://learn.microsoft.com/sql/relational-databases/indexes/columnstore-indexes-data-loading-guidance?view=sql-server-ver15\&utm_source=chatgpt.com)                            | Bulk loading and rowgroup compression     |
| [Columnstore in data warehousing](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/columnstore-indexes-data-warehouse?view=sql-server-ver17\&utm_source=chatgpt.com)                               | Analytical architecture                   |
| [CREATE COLUMNSTORE INDEX](https://learn.microsoft.com/en-us/sql/t-sql/statements/create-columnstore-index-transact-sql?view=sql-server-ver15\&utm_source=chatgpt.com)                                               | T-SQL syntax                              |
| [Rowgroup physical statistics](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-db-column-store-row-group-physical-stats-transact-sql?utm_source=chatgpt.com)       | Delta and compressed rowgroups            |
| [Columnstore segments](https://learn.microsoft.com/en-us/sql/relational-databases/system-catalog-views/sys-column-store-segments-transact-sql?view=azuresqldb-current\&utm_source=chatgpt.com)                       | Segment metadata                          |
| [Intelligent Query Processing](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing-details?utm_source=chatgpt.com)                                                   | Batch mode on rowstore                    |
| [APPROX_COUNT_DISTINCT](https://learn.microsoft.com/en-us/sql/t-sql/functions/approx-count-distinct-transact-sql?view=sql-server-ver17\&utm_source=chatgpt.com)                                                      | Approximate aggregation                   |
| [Create indexed views](https://learn.microsoft.com/en-us/sql/relational-databases/views/create-indexed-views?utm_source=chatgpt.com)                                                                                 | Maintained materialized results           |
| [Real-time operational analytics](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/get-started-with-columnstore-for-real-time-operational-analytics?view=sql-server-ver15\&utm_source=chatgpt.com) | SQL Server HTAP pattern                   |

## **PostgreSQL 18**

| Documentation                                                                                                                      | Subject                             |
| ---------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------- |
| [BRIN indexes](https://www.postgresql.org/docs/18/brin.html?utm_source=chatgpt.com)                                                | Block-range summaries               |
| [Parallel plans](https://www.postgresql.org/docs/18/parallel-plans.html?utm_source=chatgpt.com)                                    | Partial and final aggregation       |
| [CREATE INDEX](https://www.postgresql.org/docs/18/sql-createindex.html?utm_source=chatgpt.com)                                     | Physical index configuration        |
| [Table expressions](https://www.postgresql.org/docs/18/queries-table-expressions.html?utm_source=chatgpt.com)                      | Grouping sets, rollup and cube      |
| [CREATE MATERIALIZED VIEW](https://www.postgresql.org/docs/18/sql-creatematerializedview.html?utm_source=chatgpt.com)              | Persisted analytical results        |
| [REFRESH MATERIALIZED VIEW](https://www.postgresql.org/docs/18/sql-refreshmaterializedview.html?utm_source=chatgpt.com)            | Refresh behavior                    |
| [Logical decoding interface](https://www.postgresql.org/docs/18/logicaldecoding-sql.html?utm_source=chatgpt.com)                   | Change-data processing              |
| [Citus Columnar documentation](https://github.com/citusdata/citus/blob/main/src/backend/columnar/README.md?utm_source=chatgpt.com) | Extension-provided columnar storage |

## **MySQL 8.4 and HeatWave**

| Documentation                                                                                                                                      | Subject                           |
| -------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------- |
| [MySQL 8.4 Reference Manual](https://dev.mysql.com/doc/refman/8.4/en/?utm_source=chatgpt.com)                                                      | Native database architecture      |
| [GROUP BY modifiers](https://dev.mysql.com/doc/refman/8.4/en/group-by-modifiers.html?utm_source=chatgpt.com)                                       | ROLLUP                            |
| [Binary log format](https://dev.mysql.com/doc/refman/8.4/en/binary-log-setting.html?utm_source=chatgpt.com)                                        | CDC source configuration          |
| [Binary log](https://dev.mysql.com/doc/refman/8.4/en/binary-log.html?utm_source=chatgpt.com)                                                       | Change and replication records    |
| [Define HeatWave secondary engine](https://dev.mysql.com/doc/heatwave/en/mys-hw-defining-secondary-engine.html?ff=nopfpls\&utm_source=chatgpt.com) | RAPID configuration               |
| [Load tables into HeatWave](https://dev.mysql.com/doc/heatwave/en/mys-hw-secondary-load.html?utm_source=chatgpt.com)                               | Analytical representation loading |
| [Explain HeatWave queries](https://dev.mysql.com/doc/heatwave/en/mys-hw-run-query.html?utm_source=chatgpt.com)                                     | Offload verification              |
| [HeatWave loading architecture](https://dev.mysql.com/doc/heatwave/en/mys-hw-loading-data.html?utm_source=chatgpt.com)                             | Initial and incremental loading   |
| [HeatWave change propagation](https://dev.mysql.com/doc/heatwave/en/mys-hw-change-propagation.html?ff=nopfpls\&utm_source=chatgpt.com)             | Analytical freshness              |

## **Analytical file formats and theory**

| Reference                                                                                                                                                 | Subject                                         |
| --------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------- |
| [Apache Parquet concepts](https://parquet.apache.org/docs/concepts/?utm_source=chatgpt.com)                                                               | Row groups and column chunks                    |
| [Parquet encodings](https://parquet.apache.org/docs/file-format/data-pages/encodings/?utm_source=chatgpt.com)                                             | RLE, bit packing, dictionary and delta encoding |
| [Parquet column chunks](https://parquet.apache.org/docs/file-format/data-pages/columnchunks/?utm_source=chatgpt.com)                                      | Pages and chunk organization                    |
| [Apache Iceberg specification](https://iceberg.apache.org/spec/?h=snapshot\&utm_source=chatgpt.com)                                                       | Table metadata and snapshots                    |
| [Iceberg partition evolution](https://iceberg.apache.org/docs/latest/evolution/?trk=article-ssr-frontend-pulse_little-text-block\&utm_source=chatgpt.com) | Changing partition specifications               |
| [PyArrow documentation](https://arrow.apache.org/docs/python/?utm_source=chatgpt.com)                                                                     | Columnar data and Parquet processing            |
| Flajolet et al. — *HyperLogLog: the analysis of a near-optimal cardinality estimation algorithm*                                                          | Probabilistic distinct counting                 |
| Williams, Waterman and Patterson — *Roofline: An Insightful Visual Performance Model for Multicore Architectures*                                         | Compute and memory bandwidth modeling           |

**Validation scope:** I retained SQL Server 2022/2025, PostgreSQL 18 and MySQL 8.4 as the reference platforms for continuity with our course. Important version-dependent features were checked against official documentation. The execution plans, benchmark results, banking incidents, memory footprints and scan-cost calculations are illustrative. The database scripts and Python laboratories have not been executed in this lesson. Extension-dependent and HeatWave experiments require compatible installed infrastructure. The synthetic dataset also intentionally favors certain compression and correlation patterns, so it must not be treated as a realistic production benchmark.

# **39. What you must remember from Lesson 19**

| Fundamental principle                             | Essential understanding                                        |
| ------------------------------------------------- | -------------------------------------------------------------- |
| Columnstore changes physical access               | Read and compress relevant attributes efficiently              |
| Rowgroups define processing granularity           | Group quality affects compression and skipping                 |
| Ordered data improves skipping                    | Random values produce overlapping min/max ranges               |
| Batch mode changes execution behavior             | Storage and executor architecture are separate                 |
| SIMD improves selected operations                 | Lane count does not equal overall speedup                      |
| CPU cache locality matters                        | Analytical queries move data through memory hierarchies        |
| Late materialization delays unnecessary work      | Filter before reconstructing irrelevant values                 |
| BRIN provides compact skipping metadata           | It does not create columnar storage                            |
| HeatWave provides analytical offload              | Verify service capability and actual execution                 |
| Star schema requires defined fact grain           | Prevent duplicate monetary contributions                       |
| Grouping sets provide multiple aggregation levels | Group cardinality can grow rapidly                             |
| HLL trades accuracy for bounded memory            | It is not appropriate for every financial measure              |
| Materialized results trade freshness for reuse    | Refresh and maintenance must be included in cost               |
| Parquet is a file format                          | Lakehouse transactions require additional architecture         |
| Distributed analytics minimizes network movement  | Push computation toward the data                               |
| HTAP requires workload isolation                  | Efficient analytics alone do not guarantee OLTP stability      |
| CDC pipelines require recovery and reconciliation | Reliable transport alone does not ensure financial correctness |

**The most important principle of Lesson 19 is that analytical performance comes from avoiding unnecessary data movement at every layer of the system.**

A strong analytical engine reads fewer storage units, retrieves fewer columns, decodes fewer unnecessary values, processes data efficiently in batches, reduces intermediate records early and exchanges only the states required for the final result.

Every optimization must still preserve the intended mathematical and financial meaning of the query.

# **Learning progress — Lessons 01–19**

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

19

Analytical Query Processing, Columnar Storage & HTAP

19 lessons covered. Practical laboratory completion and demonstrated engineering proficiency remain separate.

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

**Analytical database engineering**

Lesson 19

# **Next lesson — Lesson 20**

## **Advanced Database Performance Engineering — End-to-End Execution Plan Forensics & Enterprise Optimization Masterclass**

We have now covered the major architectural components of relational database performance, from individual access operators to distributed analytical processing.

For Lesson 20, I recommend consolidating these subjects into a comprehensive execution-plan forensic methodology. Rather than learning another mechanism in isolation, we will investigate complex production queries and determine which combination of optimizer, execution-engine, storage, concurrency and architectural problems explains their performance.

## **Proposed Lesson 20 roadmap**

| Topic                                 | Deep-dive focus                                     |
| ------------------------------------- | --------------------------------------------------- |
| Execution-plan forensic methodology   | Systematic operator-by-operator investigation       |
| Actual versus estimated plans         | Evidence hierarchy and measurement limitations      |
| SQL Server Showplan XML               | Programmatic extraction of runtime properties       |
| PostgreSQL JSON EXPLAIN               | Recursive plan-tree analysis                        |
| MySQL TREE and JSON EXPLAIN           | Iterator behavior and optimizer decisions           |
| Operator timing                       | Inclusive/exclusive duration and critical paths     |
| Cardinality error propagation         | Identify the first significant estimation error     |
| Access amplification                  | Scans, seeks, residuals and repeated lookups        |
| Join forensics                        | Build/probe populations, loops and fan-out          |
| Memory-grant forensics                | Underestimation, overestimation and feedback        |
| Spill forensics                       | Hash, sort and temporary I/O                        |
| Parallel execution forensics          | Worker imbalance, exchange overhead and skew        |
| Parameter sensitivity                 | Compare representative parameter populations        |
| Plan regression investigation         | Historical and current execution evidence           |
| Blocking versus inefficient execution | Correlate plans, waits and transaction state        |
| Storage versus CPU bottlenecks        | Quantify resource demand                            |
| Distributed plan forensics            | Exchanges, coordinator and worker critical paths    |
| Analytical plan forensics             | Columnar scans, elimination and partial aggregation |
| Financial query correctness           | Grain, joins, aggregation and isolation             |
| Automated plan-analysis tooling       | Python parsers and normalized operator models       |
| Workload prioritization               | Cumulative impact and service-level objectives      |
| Optimization experiments              | Baseline, hypothesis, correction and validation     |
| Regression testing                    | Detect performance and correctness changes          |
| Enterprise banking case studies       | Payments, ledgers, settlement and risk              |
| Six-table capstone project            | Complete cross-engine optimization                  |
| Production performance runbook        | Reusable troubleshooting methodology                |
| Practical laboratories                | Full end-to-end execution-plan investigations       |

Start Lesson 20 — Execution Plan Forensics & Optimization Masterclass&#x20;
