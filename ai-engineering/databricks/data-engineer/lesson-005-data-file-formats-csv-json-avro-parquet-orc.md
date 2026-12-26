# **Lesson 05 — Data File Formats: CSV, JSON, Avro, Parquet & ORC Internals**

Phase 01 — Data Engineering Fundamentals

Lesson 05 / 80

Master Roadmap v2.0

| Learning information    | Details                                          |
| ----------------------- | ------------------------------------------------ |
| Difficulty              | Foundational to advanced engineering             |
| Prerequisites           | Lessons 01–04                                    |
| Estimated study time    | 8–12 hours, including laboratories               |
| Primary technologies    | Apache Parquet, Apache Avro, Apache ORC, PyArrow |
| Additional technologies | Apache Spark, Databricks, Delta Lake             |
| Database reference      | SQL Server rowstore and columnstore              |
| Capstone                | Unified Banking Lakehouse                        |
| Certification relevance | FND — D2: Data Ingestion and Loading             |
| Knowledge assessment    | None                                             |

In Lesson 03, we learned how databases, warehouses and lakehouses organize analytical data.

In Lesson 04, we investigated distributed object storage, including ADLS, Amazon S3 and Google Cloud Storage.

In this lesson, we move **inside the data files themselves**.

Our central engineering question is:

> How can different files represent exactly the same data, yet differ significantly in storage size, query performance, CPU consumption and network bandwidth?

To answer this, we need to understand physical serialization, data encoding, compression, columnar storage, metadata and scan optimization.

This lesson establishes the storage fundamentals needed for our later Spark and Delta Lake internals lessons.

# **1. Learning objectives, prerequisites and certification relevance**

## **1.1 Learning objectives**

By the end of this lesson, you should understand:

| Knowledge area             | Detailed objectives                                                  |
| -------------------------- | -------------------------------------------------------------------- |
| Serialization              | Converting logical values into physical bytes                        |
| Text formats               | CSV parsing, JSON structure, schema inference                        |
| Binary formats             | Avro schemas, binary encoding and container files                    |
| Columnar storage           | Parquet and ORC physical organization                                |
| Compression                | Snappy, Gzip, Zstandard, LZ4 and compression trade-offs              |
| Data encoding              | Dictionary encoding, RLE, bit packing, delta encoding                |
| Parquet internals          | Row groups, column chunks, pages, footer metadata and statistics     |
| Nested data                | Definition levels, repetition levels and reconstructing arrays       |
| ORC internals              | Stripes, streams, row indexes and file metadata                      |
| Avro schema management     | Writer schema, reader schema and evolution                           |
| Query optimization         | Projection, predicate pushdown, file pruning and vectorization       |
| Database comparison        | SQL Server columnstore versus Parquet                                |
| Engineering implementation | PyArrow metadata inspection, benchmarks and financial reconciliation |

## **1.2 Prerequisites**

| Previous lesson                                       | Application today                                                  |
| ----------------------------------------------------- | ------------------------------------------------------------------ |
| Lesson 01 — Data Engineering Ecosystem                | Understanding where file formats participate in the data lifecycle |
| Lesson 02 — OLTP, OLAP, Batch & Streaming             | Matching serialization formats to access patterns                  |
| Lesson 03 — Databases, Warehouses, Lakes & Lakehouses | Understanding row and column storage, Delta Lake                   |
| Lesson 04 — Cloud Object Storage                      | Understanding objects, byte-range reads and network I/O            |

Given your previous SQL Server storage engine and analytical query processing studies, we will connect Parquet internals with database pages, columnstore segments, compression and vectorized execution.

## **1.3 Certification relevance**

Our master roadmap classifies this lesson as **FND D2**.

The direct relevance includes:

- Selecting suitable source file formats.
- Ingesting structured and semi-structured datasets.
- Understanding schema handling.
- Processing data efficiently using Spark.
- Understanding the distinction between Delta tables and ordinary data files.

The detailed binary-layout mathematics and nested encoding mechanisms go beyond basic certification memorization.

# **2. Fundamental concepts and terminology**

## **2.1 Five major data engineering file formats**

## **CSV**

Text · row-oriented

Delimited text

Simple tabular exchanges and legacy extracts

## **JSON**

Text · record-oriented

Structured text

API responses, application events and nested messages

## **Avro**

Binary · row-oriented

Schema-driven binary

Event serialization, streaming and record exchange

## **Parquet**

Binary · column-oriented

Columnar binary

Lakehouse storage and large analytical scans

## **ORC**

Binary · column-oriented

Optimized columnar binary

Large-scale SQL analytics and Hive-compatible workloads

## **2.2 Serialization**

Serialization converts logical data structures into a sequence of bytes that can be stored or transmitted.

Deserialization reconstructs logical data from those bytes.

\#chatgpt-mermaid-\_r_7a6\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7a6\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7a6\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7a6\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7a6\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7a6\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7a6\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7a6\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7a6\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7a6\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7a6\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7a6\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7a6\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7a6\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7a6\_ p{margin:0;}#chatgpt-mermaid-\_r_7a6\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7a6\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7a6\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7a6\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7a6\_ .label text,#chatgpt-mermaid-\_r_7a6\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7a6\_ .node rect,#chatgpt-mermaid-\_r_7a6\_ .node circle,#chatgpt-mermaid-\_r_7a6\_ .node ellipse,#chatgpt-mermaid-\_r_7a6\_ .node polygon,#chatgpt-mermaid-\_r_7a6\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7a6\_ .rough-node .label text,#chatgpt-mermaid-\_r_7a6\_ .node .label text,#chatgpt-mermaid-\_r_7a6\_ .image-shape .label,#chatgpt-mermaid-\_r_7a6\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7a6\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7a6\_ .rough-node .label,#chatgpt-mermaid-\_r_7a6\_ .node .label,#chatgpt-mermaid-\_r_7a6\_ .image-shape .label,#chatgpt-mermaid-\_r_7a6\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7a6\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7a6\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7a6\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7a6\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_7a6\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_7a6\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7a6\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7a6\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7a6\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_7a6\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_7a6\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7a6\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7a6\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7a6\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7a6\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7a6\_ .icon-shape,#chatgpt-mermaid-\_r_7a6\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7a6\_ .icon-shape p,#chatgpt-mermaid-\_r_7a6\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_7a6\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7a6\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7a6\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7a6\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7a6\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7a6\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7a6\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7a6\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7a6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7a6\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7a6\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7a6\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7a6\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7a6\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7a6\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7a6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7a6\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7a6\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7a6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7a6\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7a6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7a6\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7a6\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7a6\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7a6\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7a6\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_7a6\_ .node rect,#chatgpt-mermaid-\_r_7a6\_ .node circle,#chatgpt-mermaid-\_r_7a6\_ .node ellipse,#chatgpt-mermaid-\_r_7a6\_ .node polygon,#chatgpt-mermaid-\_r_7a6\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7a6\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7a6\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7a6\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7a6\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7a6\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Logical recordSerializationEncoded bytesFile or networkDeserializationLogical record

For example, a banking record:

```python
transaction = {
    "transaction_id": "T001",
    "amount_units": 1250000,
    "currency": "SGD"
}
```

Here, the amount uses integer units of 0.0001, so 1,250,000 units represents SGD 125.0000.

CSV representation:

```csv
transaction_id,amount_units,currency
T001,1250000,SGD
```

JSON representation:

```json
{
  "transaction_id": "T001",
  "amount_units": 1250000,
  "currency": "SGD"
}
```

Avro, Parquet and ORC represent equivalent values in binary structures according to their respective schemas and physical encoding rules.

## **2.3 Serialization, encoding and compression are different**

| Concept       | Purpose                                                  | Example                       |
| ------------- | -------------------------------------------------------- | ----------------------------- |
| Serialization | Represent logical structures as bytes                    | JSON or Avro records          |
| Encoding      | Represent values efficiently according to specific rules | Dictionary encoding           |
| Compression   | Reduce the byte size of encoded data                     | Zstandard                     |
| Encryption    | Protect confidentiality                                  | Provider-supported encryption |
| Checksum      | Detect certain corruption                                | CRC32 or SHA-256              |
| File format   | Organize serialized data and metadata                    | Parquet                       |
| Table format  | Define the logical table across files                    | Delta Lake                    |

A Parquet column might undergo the following transformations:

```plaintext
Original currency strings
        ↓
Dictionary encoding
        ↓
Integer identifiers
        ↓
Run-length / bit-packed encoding
        ↓
Compression
        ↓
Physical Parquet pages
```

Each stage serves a different purpose.

A compressed JSON file does not become a columnar file simply because its size is reduced.

## **2.4 The fundamental row-versus-column distinction**

Consider four banking transactions.

| ID   | Account | Currency | Amount | Status |
| ---- | ------- | -------- | ------ | ------ |
| T001 | A001    | SGD      | 100    | POSTED |
| T002 | A002    | SGD      | 200    | POSTED |
| T003 | A001    | SGD      | 300    | POSTED |
| T004 | A003    | USD      | 400    | POSTED |

### **Row-oriented physical layout**

T001

A001

SGD

100

POSTED

T002

A002

SGD

200

POSTED

T003

A001

SGD

300

POSTED

T004

A003

USD

400

POSTED

Related field values from the same record are adjacent.

### **Column-oriented physical layout**

ID

T001

T002

T003

T004

Account

A001

A002

A001

A003

Currency

SGD

SGD

SGD

USD

Amount

100

200

300

400

Status

POSTED

POSTED

POSTED

POSTED

Values of the same column are grouped together within a columnar storage unit.

Row-oriented formats are naturally suited to reconstructing complete records.

Column-oriented formats are naturally suited to processing selected attributes across many records.

Neither arrangement is universally optimal.

# **3. Problem statement — Why multiple file formats exist**

## **3.1 The cost of processing unnecessary data**

Suppose our bank retains a transaction fact dataset containing:

- 500 million records.
- 50 columns.
- Average uncompressed logical width of 8 bytes per column.

Total logical data:

\\[ 500,000,000\times50\times8=200\text{ GB} \\]

A report needs only five columns.

The idealized projected logical volume is:

\\[ 500,000,000\times5\times8=20\text{ GB} \\]

A columnar representation can potentially avoid reading the other 45 columns.

If useful compression reduces those selected columns by a factor of four:

\\[ 20/4=5\text{ GB} \\]

If row-group or file pruning then eliminates 80% of the remaining candidate data:

\\[ 5\times0.2=1\text{ GB} \\]

### **Illustrative analytical scan reduction**

Full logical dataset

200 GB

Column projection

20 GB

Compression

5 GB

Pruning

1 GB

# **200×**

Hypothetical reduction relative to a full, uncompressed scan. This is a worked calculation, not an observed benchmark.

Actual data consumption depends on column widths, encoding effectiveness, metadata, physical sorting and execution behavior.

## **3.2 Why not use Parquet everywhere?**

Different consumers need different properties.

| Workload                        | Important characteristics                        | Suitable starting format              |
| ------------------------------- | ------------------------------------------------ | ------------------------------------- |
| Exporting to a spreadsheet      | Human-readable tabular data                      | CSV                                   |
| REST API payload                | Flexible nested representation                   | JSON                                  |
| Payment event exchange          | Compact typed records and schema evolution       | Avro                                  |
| Large analytical aggregation    | Column projection and compression                | Parquet or ORC                        |
| Databricks analytical tables    | Transactional table management and columnar data | Delta Lake with Parquet               |
| Archiving original API messages | Faithful preservation of source payload          | Original JSON or source-native format |

For our banking capstone, the objective is not to force every source system into one format.

The objective is to choose the right representation at each processing stage.

\#chatgpt-mermaid-\_r_7dc\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7dc\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7dc\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7dc\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7dc\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7dc\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7dc\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7dc\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7dc\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7dc\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7dc\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7dc\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7dc\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7dc\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7dc\_ p{margin:0;}#chatgpt-mermaid-\_r_7dc\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7dc\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7dc\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7dc\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7dc\_ .label text,#chatgpt-mermaid-\_r_7dc\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7dc\_ .node rect,#chatgpt-mermaid-\_r_7dc\_ .node circle,#chatgpt-mermaid-\_r_7dc\_ .node ellipse,#chatgpt-mermaid-\_r_7dc\_ .node polygon,#chatgpt-mermaid-\_r_7dc\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7dc\_ .rough-node .label text,#chatgpt-mermaid-\_r_7dc\_ .node .label text,#chatgpt-mermaid-\_r_7dc\_ .image-shape .label,#chatgpt-mermaid-\_r_7dc\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7dc\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7dc\_ .rough-node .label,#chatgpt-mermaid-\_r_7dc\_ .node .label,#chatgpt-mermaid-\_r_7dc\_ .image-shape .label,#chatgpt-mermaid-\_r_7dc\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7dc\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7dc\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7dc\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7dc\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_7dc\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_7dc\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7dc\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7dc\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7dc\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_7dc\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_7dc\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7dc\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7dc\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7dc\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7dc\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7dc\_ .icon-shape,#chatgpt-mermaid-\_r_7dc\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7dc\_ .icon-shape p,#chatgpt-mermaid-\_r_7dc\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_7dc\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7dc\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7dc\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7dc\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7dc\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7dc\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7dc\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7dc\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7dc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7dc\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7dc\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7dc\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7dc\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7dc\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7dc\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7dc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7dc\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7dc\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7dc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7dc\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7dc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7dc\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7dc\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7dc\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7dc\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7dc\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_7dc\_ .node rect,#chatgpt-mermaid-\_r_7dc\_ .node circle,#chatgpt-mermaid-\_r_7dc\_ .node ellipse,#chatgpt-mermaid-\_r_7dc\_ .node polygon,#chatgpt-mermaid-\_r_7dc\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7dc\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7dc\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7dc\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7dc\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7dc\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL Server exports: CSV ortyped connectorRaw ingestionPayment events: Avro orJSONExternal APIs: JSONBronze: source-preservingDeltaSilver: typed Delta tablesGold: analytical facts anddimensionsSQL and BIData science and ML

# **4. Architecture and internal mechanisms**

# **4.1 CSV internals**

CSV stands for comma-separated values.

It is fundamentally a text representation of tabular data.

```csv
transaction_id,account_id,amount,currency
T001,A001,100.2500,SGD
T002,A002,200.0000,USD
T003,A001,50.5000,SGD
```

## **4.1.1 Physical representation**

Consider the record:

```plaintext
T001,A001,100.2500,SGD
```

For UTF-8 ASCII-compatible characters, the physical bytes resemble:

```plaintext
54 30 30 31 2C 41 30 30 31 2C
31 30 30 2E 32 35 30 30 2C
53 47 44 0A
```

The comma is byte `0x2C`.

The line feed is `0x0A`.

The amount is represented by characters, not an internally typed fixed-point decimal.

A CSV reader must interpret these characters according to an external or inferred schema.

## **4.1.2 CSV parser state machine**

A reliable parser cannot simply split every row on commas.

Consider:

```csv
T001,"PAYMENT, CARD",100.25
```

The comma within the quoted description is part of the field.

Consider another example:

```csv
T002,"Customer said ""approved""",200.00
```

The doubled quote represents a literal quote within the quoted field.

A simplified parser requires several states.

\#chatgpt-mermaid-\_r_7g5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7g5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7g5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7g5\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7g5\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7g5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7g5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7g5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7g5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7g5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7g5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7g5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7g5\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7g5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7g5\_ p{margin:0;}#chatgpt-mermaid-\_r_7g5\_ defs [id$="-barbEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7g5\_ g.stateGroup text{fill:rgb(31, 78, 148);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_7g5\_ g.stateGroup text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_7g5\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7g5\_ g.stateGroup rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7g5\_ g.stateGroup line{stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_7g5\_ .transition{stroke:rgb(175, 175, 175);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_7g5\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_7g5\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_7g5\_ .state-note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7g5\_ .state-note text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_7g5\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_7g5\_ .edgeLabel .label rect{fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_7g5\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7g5\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7g5\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7g5\_ .edgeLabel .label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7g5\_ .label div .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7g5\_ .stateLabel text{fill:rgb(237, 237, 237);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_7g5\_ .node circle.state-start{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7g5\_ .node .fork-join{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7g5\_ .node circle.state-end{fill:rgb(31, 78, 148);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_7g5\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_7g5\_ .node rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7g5\_ .node polygon{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7g5\_ [id$="-barbEnd"]{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7g5\_ .statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7g5\_ .cluster-label,#chatgpt-mermaid-\_r_7g5\_ .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7g5\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_7g5\_ .statediagram-state .divider{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7g5\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_7g5\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_7g5\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7g5\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_7g5\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_7g5\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7g5\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_7g5\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_7g5\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_7g5\_ .statediagram-note text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7g5\_ .statediagram-note .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7g5\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_7g5\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_7g5\_ [id$="-dependencyEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_7g5\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7g5\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:url(#chatgpt-mermaid-\_r_7g5\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_7g5\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7g5\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7g5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7g5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7g5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7g5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7g5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7g5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7g5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7g5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7g5\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7g5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7g5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7g5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7g5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7g5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7g5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7g5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7g5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}FieldStartUnquotedQuotedRecordEndAfterQuoteErrorordinary characteropening quotedelimiter, emit empty fielddelimiter, emit fieldrecord separatorordinary character ordelimiterquoteescaped double quotedelimiter, emit fieldrecord separatorinvalid character understrict dialect

Quoted fields may also contain line breaks according to the applicable CSV dialect.

RFC 4180 documents a widely used CSV convention, but real systems use variations in delimiters, quoting, escaping and line termination.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.rfc-editor.org\&sz=32)

rfc-editor.org



## **4.1.3 Internal parsing costs**

A CSV analytical scan generally involves:

```plaintext
Read bytes
    ↓
Decode character encoding
    ↓
Recognize record boundaries
    ↓
Identify fields
    ↓
Interpret quoting and escapes
    ↓
Convert selected values to typed values
    ↓
Build the execution engine's data representation
```

For a wide CSV dataset, selecting three columns does not generally allow the reader to skip all the physical bytes belonging to the other columns.

It still needs to identify the relevant field boundaries.

A capable parser can avoid converting or materializing unnecessary fields, which reduces CPU and memory costs, but this is different from columnar physical projection.

## **4.1.4 Schema ambiguity**

Consider:

```csv
customer_id,account_id,amount
00001234,00056789,10.0000
```

Automatic type inference might interpret identifiers as integers:

```plaintext
customer_id: 1234
account_id: 56789
```

The leading zeros are lost.

The same problem occurs with:

- Empty field versus null.
- Date interpretation.
- Decimal separators.
- Scientific notation.
- Boolean representations.
- Character encodings.
- Locale-dependent monetary formats.

For enterprise ingestion, these are data contracts, not incidental parsing details.

# **4.2 JSON internals**

JSON represents structured data using text.

A nested banking payment event might look like:

```json
{
  "transaction_id": "T001",
  "amount": "125.0000",
  "currency": "SGD",
  "customer": {
    "customer_id": "C001",
    "segment": "RETAIL"
  },
  "payment": {
    "channel": "MOBILE",
    "merchant": {
      "merchant_id": "M001",
      "country": "SG"
    }
  },
  "fees": [
    {
      "type": "PROCESSING",
      "amount": "0.5000"
    },
    {
      "type": "NETWORK",
      "amount": "0.1000"
    }
  ]
}
```

The monetary amounts are strings here intentionally, so the receiving application can apply an explicit decimal interpretation.

## **4.2.1 JSON logical tree**

\#chatgpt-mermaid-\_r_7h1\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7h1\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7h1\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7h1\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7h1\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7h1\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7h1\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7h1\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7h1\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7h1\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7h1\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7h1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7h1\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7h1\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7h1\_ p{margin:0;}#chatgpt-mermaid-\_r_7h1\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7h1\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7h1\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7h1\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7h1\_ .label text,#chatgpt-mermaid-\_r_7h1\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7h1\_ .node rect,#chatgpt-mermaid-\_r_7h1\_ .node circle,#chatgpt-mermaid-\_r_7h1\_ .node ellipse,#chatgpt-mermaid-\_r_7h1\_ .node polygon,#chatgpt-mermaid-\_r_7h1\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7h1\_ .rough-node .label text,#chatgpt-mermaid-\_r_7h1\_ .node .label text,#chatgpt-mermaid-\_r_7h1\_ .image-shape .label,#chatgpt-mermaid-\_r_7h1\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7h1\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7h1\_ .rough-node .label,#chatgpt-mermaid-\_r_7h1\_ .node .label,#chatgpt-mermaid-\_r_7h1\_ .image-shape .label,#chatgpt-mermaid-\_r_7h1\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7h1\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7h1\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7h1\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7h1\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_7h1\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_7h1\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7h1\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7h1\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7h1\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_7h1\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_7h1\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7h1\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7h1\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7h1\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7h1\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7h1\_ .icon-shape,#chatgpt-mermaid-\_r_7h1\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7h1\_ .icon-shape p,#chatgpt-mermaid-\_r_7h1\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_7h1\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7h1\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7h1\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7h1\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7h1\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7h1\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7h1\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7h1\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7h1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7h1\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7h1\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7h1\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7h1\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7h1\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7h1\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7h1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7h1\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7h1\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7h1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7h1\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7h1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7h1\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7h1\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7h1\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7h1\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7h1\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_7h1\_ .node rect,#chatgpt-mermaid-\_r_7h1\_ .node circle,#chatgpt-mermaid-\_r_7h1\_ .node ellipse,#chatgpt-mermaid-\_r_7h1\_ .node polygon,#chatgpt-mermaid-\_r_7h1\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7h1\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7h1\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7h1\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7h1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7h1\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transaction objecttransaction_id: T001amount: 125.0000currency: SGDcustomer objectcustomer_idsegmentpayment objectchannelmerchant objectmerchant_idcountryfees arrayProcessing fee objectNetwork fee object

JSON naturally represents:

- Objects.
- Arrays.
- Nested objects.
- Strings.
- Numbers.
- Booleans.
- Null values.

These are part of its interchange model. JSON itself does not define database-style fixed-point decimal precision or a native timestamp data type.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.rfc-editor.org\&sz=32)

RFC Editor



## **4.2.2 JSON parsing internals**

A conventional JSON parsing pipeline includes:

1. Identifying tokens such as braces, brackets and strings.
2. Validating structural nesting.
3. Handling string escapes.
4. Converting numbers.
5. Resolving object members.
6. Materializing the selected fields or record structure.

Implementations vary. Modern parsers can employ SIMD, vectorization, incremental parsing and other CPU optimizations.

Logical JSON structure does not require the implementation to build a large in-memory object tree for every record.

## **4.2.3 JSON array versus JSON Lines**

### **JSON array**

```json
[
  {"transaction_id":"T001","amount":100},
  {"transaction_id":"T002","amount":200},
  {"transaction_id":"T003","amount":300}
]
```

### **JSON Lines (JSONL)**

```json
{"transaction_id":"T001","amount":100}
{"transaction_id":"T002","amount":200}
{"transaction_id":"T003","amount":300}
```

JSON Lines stores a JSON value per line and is commonly used for analytical event ingestion.

An entire JSONL file is not necessarily one valid JSON document according to the JSON standard; its record framing is a separate convention.

| Feature              | JSON array                      | JSON Lines                                       |
| -------------------- | ------------------------------- | ------------------------------------------------ |
| Record boundaries    | Structural JSON parsing         | Independent line framing                         |
| Appending records    | Requires collection management  | Relatively straightforward when writing a stream |
| Parallel processing  | Can require special handling    | Generally easier                                 |
| Large event datasets | Less convenient in some engines | Common                                           |
| Human readability    | Good                            | Good per record                                  |

Spark's standard line-oriented JSON reading is useful for JSONL files. A multiline JSON document requires the appropriate reader configuration.

## **4.2.4 Why JSON is often larger than CSV**

JSON commonly repeats field names for every record.

Suppose an event contains 20 attributes and each serialized key, delimiter and accompanying structural overhead averages 15 bytes.

Additional field-name and structure overhead:

\\[ 20\times15=300\text{ bytes per record} \\]

For 10 million events:

\\[ 10,000,000\times300=3\text{ GB} \\]

This is a simplified illustration.

Compression may dramatically reduce repetitive keys, so raw JSON size should not be confused with compressed JSON size.

## **4.2.5 Schema problems in financial JSON**

These records are not equivalent:

```json
{"amount": 100.25}
```

```json
{"amount": "100.25"}
```

```json
{"amount": null}
```

```json
{}
```

They represent:

- A numeric value.
- A string requiring conversion.
- An explicitly null value.
- An absent field.

An enterprise ingestion contract must specify the business meaning of each.

# **4.3 Apache Avro internals**

Apache Avro is a schema-driven serialization system that also defines an object container file format.

It is common in streaming and event-driven architectures because a reader can interpret compact binary records using an associated schema.

## **4.3.1 Avro schema**

A simplified transaction event schema:

```json
{
  "type": "record",
  "name": "TransactionEvent",
  "namespace": "banking.events",
  "fields": [
    {
      "name": "transaction_id",
      "type": "string"
    },
    {
      "name": "amount_units",
      "type": "long"
    },
    {
      "name": "currency",
      "type": "string"
    },
    {
      "name": "description",
      "type": ["null", "string"],
      "default": null
    }
  ]
}
```

The schema defines:

- Record name.
- Field order for binary encoding.
- Primitive and complex types.
- Optional values through unions.
- Defaults used in schema resolution.
- Relationships to other named schemas when applicable.

In an Avro binary record, it is not necessary to repeat the field name `amount_units` for every transaction.

The writer schema already defines it.

## **4.3.2 Logical and physical types**

Avro provides primitive types such as:

| Type      | Meaning                         |
| --------- | ------------------------------- |
| `null`    | Null value                      |
| `boolean` | True or false                   |
| `int`     | Signed 32-bit integer           |
| `long`    | Signed 64-bit integer           |
| `float`   | Single-precision floating point |
| `double`  | Double-precision floating point |
| `bytes`   | Byte sequence                   |
| `string`  | UTF-8 string                    |

It also supports complex types, including records, arrays, maps, enumerations, unions and fixed-size byte sequences.

Logical types give additional meaning to underlying physical types.

For financial amounts, an Avro schema can declare a decimal logical type over a supported `bytes` or `fixed` representation, including appropriate precision and scale.

## **4.3.3 Avro object container file**

An Avro container stores the writer schema and synchronization information, followed by blocks of encoded records. Blocks may be compressed. This layout supports splitting large files at valid synchronization boundaries.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://avro.apache.org\&sz=32)

Apache Avro



An individual Avro-encoded event transmitted through a messaging system need not include this complete container-file header.

A messaging integration may use a schema registry or another framing protocol to associate each payload with its writer schema.

## **4.3.4 ZigZag encoding**

Avro encodes signed integer values using ZigZag encoding followed by variable-length integer encoding.

The purpose is to map small negative and positive values to small nonnegative integers.

For a signed 64-bit integer:

\\[ Z(n)=(n\ll1)\oplus(n\gg63) \\]

Equivalent mathematical interpretation:

\\[ Z(n)= \begin{cases} 2n & n\geq0\\\ -2n-1 & n<0 \end{cases} \\]

### **ZigZag integer encoding simulator**

Signed input

## **-2**

Original

# **-2**

Encoded unsigned value

# **3**

All inputs in this demonstration fit into a single subsequent variable-length integer byte.

Example mappings:

| Signed input | ZigZag result | Encoded byte |
| ------------ | ------------- | ------------ |
| 0            | 0             | `00`         |
| −1           | 1             | `01`         |
| 1            | 2             | `02`         |
| −2           | 3             | `03`         |
| 2            | 4             | `04`         |
| 64           | 128           | `80 01`      |

The variable-length encoding represents seven payload bits per byte, using the remaining bit to indicate whether additional bytes follow.

Small signed values therefore often require fewer bytes than a fixed eight-byte integer.

## **4.3.5 Worked Avro binary encoding**

Take a record with this schema:

```plaintext
transaction_id: string
amount_units: long
currency: string
```

And these values:

```plaintext
transaction_id = "T01"
amount_units   = 150
currency       = "SGD"
```

String length 3 is encoded as an Avro long.

ZigZag:

\\[ 3\rightarrow 6 \\]

The first string becomes:

```plaintext
06 54 30 31
```

The amount 150 becomes:

\\[ 150\rightarrow300 \\]

Variable-length encoded:

```plaintext
AC 02
```

The currency string becomes:

```plaintext
06 53 47 44
```

Complete binary record:

```plaintext
06 54 30 31 AC 02 06 53 47 44
```

Only 10 bytes are required for this record payload.

This excludes:

- Container metadata.
- Synchronization markers.
- Block overhead.
- Schema registry framing, if applicable.
- Compression.

Avro achieves this compact representation because the writer and reader share knowledge of the schema.

## **4.3.6 Avro writer schema and reader schema**

Avro schema resolution is one of its central features.

The **writer schema** describes how existing bytes were encoded.

The **reader schema** describes how the application wants to interpret them.

\#chatgpt-mermaid-\_r_7jh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7jh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7jh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7jh\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7jh\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7jh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7jh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7jh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7jh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7jh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7jh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7jh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7jh\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7jh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7jh\_ p{margin:0;}#chatgpt-mermaid-\_r_7jh\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7jh\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7jh\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7jh\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7jh\_ .label text,#chatgpt-mermaid-\_r_7jh\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7jh\_ .node rect,#chatgpt-mermaid-\_r_7jh\_ .node circle,#chatgpt-mermaid-\_r_7jh\_ .node ellipse,#chatgpt-mermaid-\_r_7jh\_ .node polygon,#chatgpt-mermaid-\_r_7jh\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7jh\_ .rough-node .label text,#chatgpt-mermaid-\_r_7jh\_ .node .label text,#chatgpt-mermaid-\_r_7jh\_ .image-shape .label,#chatgpt-mermaid-\_r_7jh\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7jh\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7jh\_ .rough-node .label,#chatgpt-mermaid-\_r_7jh\_ .node .label,#chatgpt-mermaid-\_r_7jh\_ .image-shape .label,#chatgpt-mermaid-\_r_7jh\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7jh\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7jh\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7jh\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7jh\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_7jh\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_7jh\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7jh\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7jh\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7jh\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_7jh\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_7jh\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7jh\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7jh\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7jh\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7jh\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7jh\_ .icon-shape,#chatgpt-mermaid-\_r_7jh\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7jh\_ .icon-shape p,#chatgpt-mermaid-\_r_7jh\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_7jh\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7jh\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7jh\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7jh\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7jh\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7jh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7jh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7jh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7jh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7jh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7jh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7jh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7jh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7jh\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7jh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7jh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7jh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7jh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7jh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7jh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7jh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7jh\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7jh\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7jh\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7jh\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7jh\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_7jh\_ .node rect,#chatgpt-mermaid-\_r_7jh\_ .node circle,#chatgpt-mermaid-\_r_7jh\_ .node ellipse,#chatgpt-mermaid-\_r_7jh\_ .node polygon,#chatgpt-mermaid-\_r_7jh\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7jh\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7jh\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7jh\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7jh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7jh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Writer schema v1Serialized event bytesSchema resolutionReader schema v2Record in readerrepresentation

Suppose the original writer schema contains:

```json
{
  "name": "Transaction",
  "type": "record",
  "fields": [
    {"name": "transaction_id", "type": "string"},
    {"name": "amount_units", "type": "long"}
  ]
}
```

A new reader adds a field with a default:

```json
{
  "name": "Transaction",
  "type": "record",
  "fields": [
    {"name": "transaction_id", "type": "string"},
    {"name": "amount_units", "type": "long"},
    {
      "name": "channel",
      "type": "string",
      "default": "UNKNOWN"
    }
  ]
}
```

When the reader processes an older record, it can supply the new default field.

```json
{
  "transaction_id": "T001",
  "amount_units": 1000000,
  "channel": "UNKNOWN"
}
```

## **4.3.7 Schema compatibility**

| Evolution                                           | Effect to investigate                                       |
| --------------------------------------------------- | ----------------------------------------------------------- |
| Reader adds a field with a suitable default         | Historical records may be readable                          |
| Reader adds a required field without a default      | Historical records may fail resolution                      |
| Writer adds a field not requested by the reader     | Reader can ignore the extra field                           |
| Compatible numeric type promotion                   | Supported when schema resolution permits it                 |
| Change string to an unrelated numeric type          | Generally incompatible without explicit transformation      |
| Rename a field                                      | Requires appropriate aliases or compatibility handling      |
| Change business monetary units without type changes | Can be semantically incompatible even if structurally valid |

An Avro default is principally a schema-resolution mechanism. It should not automatically be interpreted as permission for a producer to omit required writer-schema fields.

The exact resolution rules depend on the schemas involved.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://avro.apache.org\&sz=32)

Apache Avro



### **Banking risk**

If an event producer changes `amount_units` from units of 0.0001 to units of 0.01 without changing the field's type, a schema compatibility check might not detect the financial error.

Technical schema compatibility is not the same as business-semantic compatibility.

# **4.4 Apache Parquet internals**

Parquet is the most important analytical file format in our Databricks roadmap.

It organizes data into column-oriented storage units with embedded schemas, encodings, compression and optional statistics and indexes.

Delta Lake adds transactional table semantics over Parquet data files.

## **4.4.1 Parquet physical file hierarchy**

### **Parquet file**

PAR1 — 4-byte magic marker

**Row group 1**

transaction_id

Column chunk

Dictionary\*

Data page 1

Data page 2

currency

Column chunk

Dictionary\*

Data page 1

Data page 2

amount

Column chunk

Dictionary\*

Data page 1

Data page 2

**Row group 2**

transaction_id

Column chunk

Dictionary\*

Data page 1

Data page 2

currency

Column chunk

Dictionary\*

Data page 1

Data page 2

amount

Column chunk

Dictionary\*

Data page 1

Data page 2

**File metadata footer**

Schema, row groups, column chunk locations, encodings, statistics and related metadata.

4-byte footer length · PAR1

\*Dictionary pages are optional. This shows the conventional unencrypted-footer layout; optional indexes and other features may add structures.

The hierarchy:

```plaintext
Parquet file
    ├── Row group
    │    ├── Column chunk
    │    │    ├── Dictionary page, when used
    │    │    ├── Data page
    │    │    └── Data page
    │    └── Column chunk
    └── File metadata
```

## **4.4.2 Why the file metadata is at the end**

A Parquet writer can progressively write column chunks and gather information about the data as it proceeds.

After writing the data, it knows:

- Actual row counts.
- Column offsets.
- Encodings used.
- Compressed and uncompressed sizes.
- Available statistics.

It can then serialize the file metadata at the end.

The footer length is stored immediately before the closing magic marker in the conventional layout.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://parquet.apache.org\&sz=32)

Parquet



## **4.4.3 Parquet footer offset calculation**

Suppose a file has:

- Total size: 5,000,000 bytes.
- Metadata length: 20,000 bytes.
- Footer-length field: 4 bytes.
- Closing magic marker: 4 bytes.

Metadata start offset:

\\[ M\_{\text{start}}=F-8-M\_{\text{length}} \\]

\\[ =5,000,000-8-20,000 \\]

\\[ =4,979,992 \\]

A reader can first retrieve the last eight bytes, obtain the metadata size, and then retrieve the metadata region.

It does not need to scan the entire file simply to discover its schema and column locations.

In practice, readers often read a larger tail range to reduce the number of storage requests.

This connects directly to our byte-range reading discussion in Lesson 04.

## **4.4.4 Row group**

A row group is a horizontal subset of the logical table.

For 1 million transactions and a row group target of 100,000 rows:

\\[ \text{Row groups}= \left\lceil \frac{1,000,000}{100,000} \right\rceil=10 \\]

Each row group contains column chunks representing its rows.

### **1 million records divided into 10 row groups**

RG 0

100k

RG 1

100k

RG 2

100k

RG 3

100k

RG 4

100k

RG 5

100k

RG 6

100k

RG 7

100k

RG 8

100k

RG 9

100k

Example: a selective query might only need row group 6 when its statistics exclude other groups.

Row group size influences:

- Compression opportunities.
- Query planning overhead.
- Pruning granularity.
- Reader memory use.
- Useful scan parallelism.
- Remote storage access patterns.

A row group is not automatically equivalent to a Spark partition, a physical storage object or a SQL Server extent.

## **4.4.5 Column chunk**

A column chunk contains the values of one physical leaf column within one row group.

For a wide table containing 50 primitive columns and 10 row groups:

\\[ 50\times10=500\text{ column chunks} \\]

Nested fields can create multiple physical leaf columns for one logical top-level field.

A column chunk has metadata that may include:

| Metadata               | Purpose                                                                 |
| ---------------------- | ----------------------------------------------------------------------- |
| Column path            | Identifies the leaf field                                               |
| Compression codec      | Specifies decompression method                                          |
| Encodings              | Specifies value representations                                         |
| Value count            | Number of represented values or level entries                           |
| Compressed size        | Physical chunk size                                                     |
| Uncompressed size      | Encoded size before compression, with implementation-defined accounting |
| Data page offset       | Location information                                                    |
| Dictionary page offset | Dictionary location when present                                        |
| Statistics             | Available information about values                                      |
| Index locations        | Optional page or other index metadata                                   |

Column chunks may use dictionary encoding for some pages and fall back to another supported encoding for others.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://parquet.apache.org\&sz=32)

Parquet



## **4.4.6 Data page**

Column chunks are divided into pages.

The page is an important unit of encoding, compression and decoding.

For an illustrative page of data:

```plaintext
Page header
    ↓
Repetition levels, when needed
    ↓
Definition levels, when needed
    ↓
Encoded values
```

Parquet data page versions differ in their framing and compression treatment. In particular, Data Page V2 handles level sections separately from the compressed value section where applicable.

A reader needs to interpret the page version and associated metadata correctly.

For a required, primitive, non-nested field, the repetition and definition information is unnecessary.

# **4.5 Apache ORC internals**

ORC stands for Optimized Row Columnar.

It combines columnar data, compact binary streams, compression and indexes in a file layout designed for large analytical workloads.

## **4.5.1 ORC physical structure**

The main components:

- File header.
- Multiple stripes.
- Stripe indexes.
- Stripe data streams.
- Stripe footers.
- File metadata.
- File footer.
- Postscript.

ORC file metadata describes the schema, physical stripe locations, row counts and statistical information.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://orc.apache.org\&sz=32)

orc.apache.org



## **4.5.2 ORC streams**

An ORC column can be represented by multiple streams.

For example:

| Stream          | Purpose                                                  |
| --------------- | -------------------------------------------------------- |
| PRESENT         | Indicates whether a value is null                        |
| DATA            | Encoded values                                           |
| LENGTH          | Lengths of variable-size values                          |
| DICTIONARY_DATA | Dictionary string bytes when dictionary encoding is used |
| SECONDARY       | Additional components of certain types                   |
| ROW_INDEX       | Row-index positions and statistics                       |
| BLOOM_FILTER    | Optional membership-filter information                   |

Not every column uses every stream.

A string column with dictionary encoding may store a dictionary of unique values and a data stream of dictionary identifiers.

## **4.5.3 ORC indexes**

ORC can maintain statistics at several levels:

1. File level.
2. Stripe level.
3. Row-index group level within a stripe.

A commonly used row-index stride is 10,000 rows, although it is configurable.

The reader can use these statistics and seek positions to avoid unnecessary processing for supported filters. Optional bloom filters can further improve the selectivity of applicable equality predicates.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://orc.apache.org\&sz=32)

orc.apache.org



## **4.5.4 ORC run-length encoding**

ORC's RLEv2 integer encoding can select among different representations, including:

- Short repeated values.
- Direct encoding.
- Patched-base encoding.
- Delta encoding.

The choice depends on the value patterns.

ORC and Parquet both seek efficient analytical storage, but their internal physical structures and encoding decisions are not identical.

## **4.5.5 Parquet versus ORC terminology**

| Parquet               | ORC                                                         |
| --------------------- | ----------------------------------------------------------- |
| Row group             | Stripe, approximately analogous horizontal storage unit     |
| Column chunk          | Column streams within a stripe                              |
| Data page             | Encoded/compressed stream structures and compression blocks |
| File footer           | File metadata, footer and postscript                        |
| Row-group statistics  | File and stripe statistics                                  |
| Optional page indexes | Row indexes and optional bloom filters                      |

These are useful analogies, not one-to-one physical equivalences.

# **5. Detailed technical explanation**

# **5.1 Data encoding algorithms**

Encoding converts values into alternative physical representations.

Encoding is especially effective when related values have regular patterns.

## **5.1.1 Plain encoding**

Consider eight integers:

```plaintext
10, 10, 10, 10, 20, 20, 20, 30
```

Using fixed-width 32-bit integers:

\\[ 8\times4=32\text{ bytes} \\]

Plain encoding is simple and direct.

But it does not take advantage of repeated values or small value ranges.

## **5.1.2 Dictionary encoding**

Consider:

```plaintext
SGD, SGD, SGD, USD, EUR, SGD, USD, SGD
```

Create a dictionary:

| ID | Value |
| -- | ----- |
| 0  | SGD   |
| 1  | USD   |
| 2  | EUR   |

The data becomes:

```plaintext
0, 0, 0, 1, 2, 0, 1, 0
```

### **Dictionary encoding**

SGD

SGD

USD

SGD

EUR

USD

0 → SGD

1 → USD

2 → EUR

0

0

1

0

2

1

Readers reconstruct the original strings using dictionary identifiers.

If a column has \\(K\\) distinct values, the minimum idealized number of bits needed for a dictionary identifier is:

\\[ b=\lceil\log_2K\rceil \\]

For three currencies:

\\[ b=\lceil\log_2 3\rceil=2 \\]

### **Worked calculation**

Suppose a million records contain three-character ASCII currency codes, with eight distinct currencies.

Raw character payload:

\\[ 1,000,000\times3=3,000,000\text{ bytes} \\]

Dictionary identifiers require at least:

\\[ \lceil\log_2 8\rceil=3\text{ bits} \\]

\\[ 1,000,000\times3/8=375,000\text{ bytes} \\]

Dictionary character payload:

\\[ 8\times3=24\text{ bytes} \\]

Approximate idealized result:

\\[ 375,024\text{ bytes} \\]

Approximately an 8× reduction before considering string-length representations, page headers, identifier framing and compression.

### **Dictionary encoding calculator**

Records

1,000,000

Distinct 8-byte values

Raw payload

# **8.000 MB**

Idealized dictionary payload

# **0.375 MB**

Minimum identifier width: **3 bits**

Assumes requested distinct values can occur within the record count. Ignores format-specific framing and compression overhead.

High-cardinality columns, such as unique transaction IDs, may derive little benefit from dictionary encoding and can cause dictionary overhead or encoding fallback.

## **5.1.3 Run-length encoding (RLE)**

Suppose a status column contains:

```plaintext
POSTED, POSTED, POSTED, POSTED,
FAILED, FAILED,
POSTED, POSTED
```

An RLE representation is:

```plaintext
(POSTED, 4)
(FAILED, 2)
(POSTED, 2)
```

RLE is most effective when identical values occur consecutively.

Consider 1,000,000 values, each represented by a four-byte integer, all having the same value.

Plain payload:

\\[ 1,000,000\times4=4,000,000\text{ bytes} \\]

An illustrative RLE representation stores a run length and one value.

Actual formats use specialized headers and value encodings, but the reduction can be enormous.

Data ordering matters.

```plaintext
Sorted:
AAAABBBBCCCC

Alternating:
ABCABCABCABC
```

Both sequences have identical value frequencies, but the sorted sequence contains much longer runs.

## **5.1.4 Bit packing**

Suppose a column contains values from 0 through 15.

A normal 32-bit integer requires four bytes.

But only four bits are needed to represent 16 possible values:

\\[ \lceil\log_2(16)\rceil=4 \\]

For one million entries:

\\[ \frac{1,000,000\times4}{8}=500,000\text{ bytes} \\]

Instead of:

\\[ 1,000,000\times4=4,000,000\text{ bytes} \\]

The idealized reduction is 8×.

Parquet uses supported bit-packed and run-length-based representations in several encoding contexts.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://parquet.apache.org\&sz=32)

Parquet



## **5.1.5 Delta encoding**

Suppose transaction sequence numbers are:

```plaintext
1000001
1000002
1000003
1000004
1000005
```

Encode an initial value and the differences:

```plaintext
Base: 1000001
Deltas: 1, 1, 1, 1
```

If a timestamp column contains frequent, regularly spaced events:

```plaintext
1000000
1000100
1000200
1000300
1000400
```

The differences are:

```plaintext
100, 100, 100, 100
```

A delta representation can have more regularity and a smaller range than the original values.

Parquet's `DELTA_BINARY_PACKED` encoding uses additional block and miniblock structures, minimum-delta adjustments and bit-packed representations.

Other supported encodings can exploit similarities in variable-length byte arrays.

## **5.1.6 Common Parquet encodings**

| Encoding                | Main idea                                   | Useful data patterns                        |
| ----------------------- | ------------------------------------------- | ------------------------------------------- |
| PLAIN                   | Direct physical representation              | General fallback                            |
| RLE_DICTIONARY          | Dictionary identifiers with RLE/bit-packing | Repeated strings or discrete values         |
| RLE                     | Compress repeated values or level sequences | Long runs                                   |
| DELTA_BINARY_PACKED     | Encode differences and small ranges         | Sorted integers or timestamps               |
| DELTA_LENGTH_BYTE_ARRAY | Encode lengths efficiently                  | Variable-length values                      |
| DELTA_BYTE_ARRAY        | Exploit common prefixes                     | Sorted strings                              |
| BYTE_STREAM_SPLIT       | Reorganize bytes for better compression     | Appropriate numeric data with codec support |

Writers do not necessarily choose every available encoding automatically.

The selected encoding depends on writer implementation, configuration, column type and characteristics of the data.

# **5.2 Compression algorithms**

Encoding reduces redundancy at the representation level. Compression codecs reduce the stored byte sequence further.

## **5.2.1 Compression pipeline**

\#chatgpt-mermaid-\_r_7pa\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7pa\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7pa\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7pa\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7pa\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7pa\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7pa\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7pa\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7pa\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7pa\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7pa\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7pa\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7pa\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7pa\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7pa\_ p{margin:0;}#chatgpt-mermaid-\_r_7pa\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7pa\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7pa\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7pa\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7pa\_ .label text,#chatgpt-mermaid-\_r_7pa\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7pa\_ .node rect,#chatgpt-mermaid-\_r_7pa\_ .node circle,#chatgpt-mermaid-\_r_7pa\_ .node ellipse,#chatgpt-mermaid-\_r_7pa\_ .node polygon,#chatgpt-mermaid-\_r_7pa\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7pa\_ .rough-node .label text,#chatgpt-mermaid-\_r_7pa\_ .node .label text,#chatgpt-mermaid-\_r_7pa\_ .image-shape .label,#chatgpt-mermaid-\_r_7pa\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7pa\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7pa\_ .rough-node .label,#chatgpt-mermaid-\_r_7pa\_ .node .label,#chatgpt-mermaid-\_r_7pa\_ .image-shape .label,#chatgpt-mermaid-\_r_7pa\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7pa\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7pa\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7pa\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7pa\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_7pa\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_7pa\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7pa\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7pa\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7pa\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_7pa\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_7pa\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7pa\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7pa\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7pa\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7pa\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7pa\_ .icon-shape,#chatgpt-mermaid-\_r_7pa\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7pa\_ .icon-shape p,#chatgpt-mermaid-\_r_7pa\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_7pa\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7pa\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7pa\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7pa\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7pa\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7pa\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7pa\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7pa\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7pa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7pa\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7pa\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7pa\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7pa\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7pa\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7pa\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7pa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7pa\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7pa\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7pa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7pa\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7pa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7pa\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7pa\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7pa\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7pa\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7pa\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_7pa\_ .node rect,#chatgpt-mermaid-\_r_7pa\_ .node circle,#chatgpt-mermaid-\_r_7pa\_ .node ellipse,#chatgpt-mermaid-\_r_7pa\_ .node polygon,#chatgpt-mermaid-\_r_7pa\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7pa\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7pa\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7pa\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7pa\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7pa\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Logical column valuesFormat-specific encodingEncoded bytesCompression codecStored data pagesDecompressionDecodingTyped execution values

Compression must be lossless for normal financial fact storage.

A transaction amount must reconstruct exactly, not approximately.

## **5.2.2 Snappy**

Snappy is designed for fast compression and decompression with modest compression ratios.

It uses literal sequences and references to repeated byte sequences.

Typical considerations:

- Low compression/decompression CPU overhead.
- Useful for repeated reads and throughput-oriented processing.
- Often produces larger files than stronger codecs.

## **5.2.3 Gzip**

Gzip commonly contains compressed data using DEFLATE.

DEFLATE combines techniques derived from:

- LZ77-style repeated-sequence references.
- Huffman coding.

Gzip can significantly reduce storage size, but compression and decompression costs may be higher for some workloads.

A single ordinary gzip-compressed text file is generally not independently splittable at arbitrary byte offsets.

This is different from Parquet compressing separate column pages with Gzip.

## **5.2.4 Zstandard**

Zstandard (Zstd) provides configurable compression levels and supports efficient decoding.

Its compression mechanisms combine sequence matching with entropy coding, including techniques such as Huffman coding and finite-state entropy.

It can provide a useful balance between:

- Stored size.
- Transfer bandwidth.
- Decompression throughput.
- Compression CPU cost.

It must still be measured on the relevant data and workload.

## **5.2.5 LZ4**

LZ4 prioritizes fast compression and decompression.

Its relatively simple repeated-sequence representation can offload less work onto the CPU for throughput-oriented workloads.

The resulting storage size is often larger than with more aggressive codecs.

## **5.2.6 Codec comparison**

| Codec        | Compression CPU cost          | Decompression emphasis           | Typical design preference                     |
| ------------ | ----------------------------- | -------------------------------- | --------------------------------------------- |
| Uncompressed | Minimal codec overhead        | No decompression                 | Fast local access or diagnostic comparison    |
| Snappy       | Generally low                 | Fast                             | Frequent analytical reads                     |
| LZ4          | Generally low                 | Very fast                        | Throughput-sensitive processing               |
| Gzip         | Often greater                 | Moderate                         | Smaller serialized data                       |
| Zstd         | Tunable                       | Fast for its compression profile | Balanced analytical storage                   |
| Brotli       | Level-dependent, often higher | Workload-dependent               | Strong compression in compatible environments |

These are tendencies, not universal rankings.

Format support and exact codec variants can differ. A codec available through PyArrow is not necessarily supported in every Spark or Databricks runtime and file format.

## **5.2.7 Compression ratio and space saving**

Two different metrics are commonly confused.

Compression ratio:

\\[ CR=\frac{S\_{\text{original}}}{S\_{\text{compressed}}} \\]

Space reduction:

\\[ R=1-\frac{S\_{\text{compressed}}}{S\_{\text{original}}} \\]

If a dataset goes from 100 GB to 25 GB:

\\[ CR=4:1 \\]

\\[ R=75\\% \\]

A fourfold compression ratio does not mean a 400% reduction in storage.

## **5.2.8 Worked calculation — network versus CPU trade-off**

For an illustrative 100 GiB uncompressed scan:

- Network throughput: 1 GiB/s.
- Compression ratio: 4:1.
- Decoder throughput: 2 GiB/s of uncompressed output.

Compressed data size:

\\[ 100/4=25\text{ GiB} \\]

Network time:

\\[ 25/1=25\text{ seconds} \\]

Decompression time:

\\[ 100/2=50\text{ seconds} \\]

If transfer and decompression occur sequentially:

\\[ T=25+50=75\text{ seconds} \\]

If the stages overlap completely in a well-pipelined execution:

\\[ T\approx\max(25,50)=50\text{ seconds} \\]

A real execution may fall between these simplified models or be influenced by further bottlenecks.

The important insight is that stronger compression can reduce network I/O while making CPU execution the dominant bottleneck.

# **5.3 Parquet nested encoding — definition and repetition levels**

This is one of the most technically interesting parts of Parquet.

A columnar format must be able to represent nested structures without losing their original relationships.

Consider a payment transaction containing multiple fees.

```json
{
  "transaction_id": "T001",
  "fees": [100, 200, 300]
}
```

Another transaction might contain no fees:

```json
{
  "transaction_id": "T002",
  "fees": []
}
```

And a third transaction might have missing fee information:

```json
{
  "transaction_id": "T003",
  "fees": null
}
```

These are distinct values.

- represents a known empty collection.
- `null` represents an absent or unknown collection.
- `[null]` represents a collection containing one null element.

Flattening all three into a single null value would lose information.

## **5.3.1 Dremel-style nested encoding**

Parquet uses definition levels and repetition levels to encode nested column structures.

| Level            | Responsibility                                           |
| ---------------- | -------------------------------------------------------- |
| Definition level | Indicates how much of the nested path is defined         |
| Repetition level | Indicates where a repeated portion of the path continues |
| Encoded values   | Contain the actual present physical leaf values          |

The maximum levels are determined by the schema.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://parquet.apache.org\&sz=32)

Parquet



Consider this logical Parquet schema:

```plaintext
message transaction {
    required binary transaction_id (STRING);

    optional group fees (LIST) {
        repeated group list {
            optional int64 element;
        }
    }
}
```

The nested leaf is:

```plaintext
fees.list.element
```

For this particular schema:

- Maximum definition level: 3.
- Maximum repetition level: 1.

## **5.3.2 Definition levels**

### **Definition levels for a nullable list with nullable elements**

# **0**

**fees is null**

No list

# **1**

**fees is an empty list**

List exists, no element

# **2**

**fees contains a null element**

Element position exists, value absent

# **3**

**fees contains a defined value**

Physical amount is present

A required primitive column without optional ancestors does not need a definition-level stream.

## **5.3.3 Repetition levels**

A repetition level of zero starts a new top-level record.

For this single repeated list structure, a repetition level of one continues the same list.

Consider four transactions:

| Transaction | Logical fee value  |
| ----------- | ------------------ |
| T001        | `null`             |
| T002        | `[]`               |
| T003        | `[100, null, 200]` |
| T004        | `[300]`            |

The corresponding conceptual physical representation:

| Transaction | Repetition level | Definition level | Physical leaf value |
| ----------- | ---------------- | ---------------- | ------------------- |
| T001        | 0                | 0                | —                   |
| T002        | 0                | 1                | —                   |
| T003        | 0                | 3                | 100                 |
| T003        | 1                | 2                | —                   |
| T003        | 1                | 3                | 200                 |
| T004        | 0                | 3                | 300                 |

The values stream can contain only the defined leaf values:

```plaintext
100, 200, 300
```

The accompanying level streams preserve the information necessary to reconstruct the original four records.

For more complex arrays nested inside other arrays, repetition levels can be greater than one.

The schema determines which repeated ancestor is continuing.

## **5.3.4 Why this matters to banking data engineering**

Consider an application event:

```json
{
  "transaction_id": "T001",
  "merchant": {
    "name": "Example Merchant",
    "addresses": [
      {"country": "SG", "city": "Singapore"},
      {"country": "MY", "city": "Johor Bahru"}
    ]
  },
  "fees": [100, 200]
}
```

Parquet can store physical leaf columns such as:

```plaintext
transaction_id
merchant.name
merchant.addresses.list.element.country
merchant.addresses.list.element.city
fees.list.element
```

An analytical reader may retrieve only selected leaf columns, provided its nested projection capabilities support the request.

This avoids converting every nested structure into a massive flattened relational table.

However, when designing Gold dimensions and facts, we may still choose to normalize or explode some structures to establish appropriate analytical grain.

# **5.4 Parquet statistics and data pruning**

## **5.4.1 Min/max statistics**

Consider four row groups sorted by transaction date.

| Row group | Minimum date | Maximum date |
| --------- | ------------ | ------------ |
| RG 0      | December 01  | December 07  |
| RG 1      | December 08  | December 14  |
| RG 2      | December 15  | December 21  |
| RG 3      | December 22  | December 31  |

The query:

```sql
SELECT SUM(amount)
FROM transactions
WHERE transaction_date = '2026-12-26';
```

does not need row groups 0, 1 or 2 if their available statistics prove that no matching value can occur.

### **Row-group pruning simulator**

Query date — December

## **26**

Row group 0

Min: Dec 1 · Max: Dec 7

Skip

Row group 1

Min: Dec 8 · Max: Dec 14

Skip

Row group 2

Min: Dec 15 · Max: Dec 21

Skip

Row group 3

Min: Dec 22 · Max: Dec 31

Read candidate

Candidate groups

# **1 / 4**

Row groups eliminated

# **75%**

Assumes the illustrated complete and valid statistics. A candidate can still contain no matching rows.

## **5.4.2 Pruning rule mathematics**

For an equality predicate:

\\[ x=q \\]

A row group with minimum \\(m\\) and maximum \\(M\\) can be safely excluded when:

\\[ q\<m \quad\lor\quad q>M \\]

For a half-open query range:

\\[ a\leq x\<b \\]

A group can be excluded using reliable min/max bounds when:

\\[ M\<a\quad\lor\quad m\geq b \\]

Possible nulls and the exact comparison semantics must also be handled correctly.

## **5.4.3 Why sorting matters**

Suppose one million transactions are randomly distributed across ten row groups.

| Row group | Minimum date | Maximum date |
| --------- | ------------ | ------------ |
| 0         | January 01   | December 31  |
| 1         | January 01   | December 31  |
| 2         | January 01   | December 31  |
| ...       | ...          | ...          |

A query for December transactions may need to inspect every row group because all ranges overlap.

A better-organized dataset may contain:

| Row group | Minimum date | Maximum date |
| --------- | ------------ | ------------ |
| 0         | January 01   | February 06  |
| 1         | February 06  | March 15     |
| 2         | March 15     | April 21     |
| ...       | ...          | ...          |

Clustering related values can make statistics more selective.

This connects to Databricks data skipping, liquid clustering and file layout optimization, which we will study in detail in later phases.

## **5.4.4 Page indexes**

Row-group pruning is relatively coarse.

Parquet also defines optional page index structures.

- Column index: helps identify candidate pages using value metadata.
- Offset index: helps identify corresponding row positions and page locations.

### **Page-level elimination within a candidate row group**

Page 1

1–1000

Skip

Page 2

1001–2000

Skip

Page 3

2001–3000

Read

Page 4

3001–4000

Skip

Example equality filter: account_id = 2500.

The indexes provide optional selective navigation; they are not general-purpose secondary B+ tree indexes. Reader support and whether the writer generated the indexes matter.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://parquet.apache.org\&sz=32)

Parquet



## **5.4.5 Bloom filters**

A bloom filter is a probabilistic structure for membership checking.

It can indicate:

- A value is definitely absent.
- A value may be present.

Under normal correct construction and use, a standard bloom filter does not produce false negatives, although false positives are possible.

Approximate false-positive probability:

\\[ p\approx(1-e^{-kn/m})^k \\]

Where:

- \\(m\\) = number of bits.
- \\(n\\) = number of inserted values.
- \\(k\\) = number of hash functions.

For:

- 1,000,000 bits.
- 100,000 inserted values.
- Seven hash functions.

\\[ p\approx(1-e^{-0.7})^7 \\]

\\[ p\approx0.0082 \\]

Approximately 0.82% false-positive probability under the simplified ideal model.

The actual block-based bloom-filter design used by a format can differ from this textbook calculation.

The engineering benefit is that an equality query for a particular transaction ID may eliminate candidate storage units that min/max statistics alone cannot exclude.

Bloom-filter support must be verified for the writer, reader and file format.

# **5.5 Four levels of analytical scan optimization**

A lakehouse scan can employ several distinct elimination mechanisms.

Table snapshot

Resolve the files belonging to the committed Delta version

Partition pruning

Avoid irrelevant physical table partitions or partition values

File skipping

Eliminate candidate data files using appropriate metadata

Row-group / stripe pruning

Avoid horizontal groups that cannot satisfy predicates

Page pruning and column projection

Retrieve relevant pages and physical leaf columns when supported

Residual record filtering

Evaluate predicate conditions against remaining decoded data

These mechanisms can be combined, and their precise execution order is engine-dependent.

| Mechanism                 | Unit avoided              | Metadata or information source       |
| ------------------------- | ------------------------- | ------------------------------------ |
| Table snapshot resolution | Inactive files            | Delta transaction metadata           |
| Partition pruning         | Partitions                | Catalog, table or path metadata      |
| File skipping             | Data files                | Table-level or file-level statistics |
| Row-group pruning         | Horizontal row subsets    | Parquet footer statistics            |
| Stripe pruning            | ORC stripes               | ORC statistics                       |
| Page pruning              | Data-page ranges          | Optional page index information      |
| Column projection         | Unneeded physical columns | Query plan and file schema           |
| Predicate evaluation      | Nonmatching records       | Decoded values                       |

## **5.5.1 Predicate pushdown is not the same as pruning**

Predicate pushdown means the query engine passes a filtering condition into the data-source layer.

For example:

```sql
WHERE reporting_date = '2026-12-26'
```

A Parquet reader may use statistics to avoid row groups.

It may also evaluate supported predicates at another reader level.

However:

- A pushed predicate may not eliminate any row groups.
- Statistics may be too broad.
- Page indexes may be absent.
- The engine may still need residual filtering for correctness.

Never infer the exact number of bytes skipped merely because an execution plan contains `PushedFilters`.

## **5.5.2 Non-sargable expressions and filtering**

Consider:

```sql
WHERE YEAR(posted_at) = 2026
```

A direct range expression may be easier for certain engines to convert into storage-level filters:

```sql
WHERE posted_at >= TIMESTAMP '2026-01-01 00:00:00'
  AND posted_at <  TIMESTAMP '2027-01-01 00:00:00'
```

Modern optimizers can sometimes rewrite expressions into useful range predicates, but this depends on the engine, expression and data type.

Inspect the actual query plan and scan metrics rather than assuming every expression is pushed down.

# **5.6 SQL Server columnstore versus Apache Parquet**

Your previous SQL Server analytical engineering knowledge provides an excellent comparison.

### **SQL Server columnstore**

SQL table

**Compressed rowgroup**

ID

Amount

Date

Column segments

Deltastore and deletion tracking

Managed within a relational database engine.

### **Parquet**

Parquet file

**Row group**

ID

Amount

Date

Column chunks and pages

File footer and optional indexes

Portable analytical storage format, separate from the query engine.

| Engineering concept | SQL Server columnstore            | Parquet                                            |
| ------------------- | --------------------------------- | -------------------------------------------------- |
| Horizontal grouping | Rowgroup                          | Row group                                          |
| Column storage      | Column segment                    | Column chunk                                       |
| Compression         | SQL Server internal algorithms    | Format encodings and codecs                        |
| Metadata pruning    | Rowgroup/segment elimination      | Row-group and optional page pruning                |
| Query execution     | Database query processor          | Spark, Arrow, Trino and other readers              |
| Point updates       | Database management mechanisms    | Not supplied by plain Parquet                      |
| Mutable row staging | Deltastore                        | No equivalent built-in transactional staging table |
| Deletion tracking   | Database-managed structures       | Table-format or external-engine responsibility     |
| Transaction logging | SQL Server transaction log        | No multi-file transaction log in plain Parquet     |
| Persistence         | SQL Server-managed database files | Portable files                                     |

SQL Server can combine compressed column segments with row-oriented deltastore structures to support incremental writes.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Its compressed rowgroups have a maximum capacity of 1,048,576 rows. Actual groups may contain fewer rows.

Parquet writers select row-group sizes according to their own configuration and implementation.

The term SQL Server *deltastore* must not be confused with Databricks *Delta Lake*.

## **5.6.1 SQL Server columnstore metadata inspection**

```sql
SELECT
    object_id,
    index_id,
    partition_number,
    row_group_id,
    state_desc,
    total_rows,
    deleted_rows,
    size_in_bytes
FROM sys.column_store_row_groups
WHERE object_id =
    OBJECT_ID('dbo.FactTransaction');
```

To investigate analytical performance:

```sql
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT
    currency,
    SUM(signed_amount)
FROM dbo.FactTransaction
WHERE reporting_date >= '2026-12-01'
  AND reporting_date < '2027-01-01'
GROUP BY currency;
```

SQL Server exposes segment and rowgroup elimination information through relevant execution diagnostics.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



This is conceptually related to Parquet pruning, although the physical structures and execution interfaces differ.

# **5.7 Financial decimal and timestamp representation**

## **5.7.1 Money must round-trip exactly**

A banking amount such as:

```plaintext
125.0001
```

should not silently become:

```plaintext
125.00009999999999
```

through inappropriate binary floating-point conversions.

Use a suitable fixed-point decimal type or a carefully defined integer minor-unit representation.

For the capstone:

```plaintext
DECIMAL(20,4)
```

The scale is four decimal places.

The unscaled integer representation of 125.0001 is:

\\[ 125.0001\times10^4=1,250,001 \\]

A format-aware reader reconstructs the decimal according to the logical type and corresponding physical representation.

## **5.7.2 Parquet decimal representation**

Parquet supports decimal logical annotations over compatible physical types.

Depending on valid precision requirements and writer behavior, these include:

- `INT32`.
- `INT64`.
- Fixed-length byte arrays.
- Byte arrays.

The precision and scale are part of the logical interpretation.

A precision of 20 exceeds the full decimal precision supported by a signed 64-bit integer representation.

In PyArrow and Spark, a larger precision may therefore be represented using a compatible byte-array physical encoding.

### **PyArrow example**

```python
import pyarrow as pa
from decimal import Decimal

amounts = pa.array(
    [
        Decimal("125.0001"),
        Decimal("0.0100"),
        Decimal("9999999999999999.9999")
    ],
    type=pa.decimal128(20, 4)
)

print(amounts)
```

Operations must also account for overflow and decimal precision expansion during aggregation.

## **5.7.3 Timestamp correctness**

A bank may need several distinct times:

| Timestamp         | Business meaning                                 |
| ----------------- | ------------------------------------------------ |
| `event_at_utc`    | When the transaction event occurred              |
| `posted_at_utc`   | When it was posted                               |
| `ingested_at_utc` | When it reached the data platform                |
| `effective_at`    | When an attribute change became valid            |
| `reporting_date`  | Business date in the approved reporting timezone |

Parquet supports timestamp logical annotations with units such as milliseconds, microseconds and nanoseconds, together with semantics describing whether they represent normalized UTC instants or local timestamps.

Legacy `INT96` timestamps also exist in older ecosystems.

The conversion behavior between SQL Server, Spark, Parquet and other engines must be checked explicitly.

For our Singapore banking reporting:

```plaintext
2026-12-25 17:00:00 UTC
        ↓
2026-12-26 01:00:00 Asia/Singapore
        ↓
Reporting date: 2026-12-26
```

Extracting a date from the UTC timestamp before applying the reporting timezone can misclassify transactions.

# **6. Implementation — PyArrow, Spark and Databricks**

# **6.1 Local Python environment**

For exploring physical file layouts, PyArrow is especially useful.

Unlike Spark, it allows us to directly inspect Parquet and ORC metadata without creating a distributed compute resource.

Typical local environment:

```bash
python -m venv .venv
```

Activate the environment using the appropriate command for your operating system.

Install the dependencies in your authorized learning environment:

```bash
python -m pip install pyarrow numpy
```

For the optional Avro laboratory:

```bash
python -m pip install fastavro
```

PyArrow and NumPy were already available in my execution environment. I did not install an additional Avro package, so its benchmark is intentionally excluded from the measured comparisons.

## **6.2 Generate a typed banking dataset**

```python
from decimal import Decimal
import pyarrow as pa

schema = pa.schema([
    ("transaction_id", pa.string()),
    ("account_id", pa.string()),
    ("currency", pa.string()),
    ("amount", pa.decimal128(20, 4)),
    ("direction", pa.string())
])

table = pa.Table.from_pylist(
    [
        {
            "transaction_id": "T001",
            "account_id": "A001",
            "currency": "SGD",
            "amount": Decimal("125.0001"),
            "direction": "CREDIT"
        },
        {
            "transaction_id": "T002",
            "account_id": "A002",
            "currency": "USD",
            "amount": Decimal("50.2500"),
            "direction": "DEBIT"
        }
    ],
    schema=schema
)

print(table.schema)
print(table)
```

Unlike a CSV header or JSON field name, the Arrow schema explicitly describes the logical amount precision and scale.

## **6.3 Write CSV, Parquet and ORC**

```python
import pyarrow.csv as csv
import pyarrow.parquet as pq
import pyarrow.orc as orc

csv.write_csv(
    table,
    "transactions.csv"
)

pq.write_table(
    table,
    "transactions.parquet",
    compression="zstd",
    write_statistics=True,
    use_dictionary=True
)

orc.write_table(
    table,
    "transactions.orc",
    compression="zstd"
)
```

The file formats contain equivalent business records, but they encode them differently.

CSV requires the interpreting application to apply the decimal schema. Parquet and ORC store typed schema metadata.

Codec and decimal support depend on the installed reader and writer versions.

## **6.4 Inspect Parquet file structure**

```python
parquet_file = pq.ParquetFile(
    "transactions.parquet"
)

print(parquet_file.schema)
print(parquet_file.schema_arrow)

metadata = parquet_file.metadata

print("Rows:", metadata.num_rows)
print("Row groups:", metadata.num_row_groups)
print("Leaf columns:", metadata.num_columns)
print("Footer bytes:", metadata.serialized_size)
```

`schema` provides Parquet-level schema information. `schema_arrow` provides the corresponding Arrow interpretation.

## **6.5 Inspect row groups and column chunks**

```python
for i in range(metadata.num_row_groups):

    row_group = metadata.row_group(i)

    print(
        "Row group:", i,
        "Rows:", row_group.num_rows
    )

    for j in range(row_group.num_columns):

        column = row_group.column(j)

        print(
            "Column:", column.path_in_schema,
            "Compression:", column.compression,
            "Encodings:", column.encodings,
            "Compressed bytes:",
            column.total_compressed_size
        )
```

PyArrow exposes row-group and column-chunk metadata for finer-grained inspection and reads.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://arrow.apache.org\&sz=32)

Apache Arrow v27.0.0



## **6.6 Inspect the physical footer**

For a locally created Parquet file using the conventional footer layout:

```python
from pathlib import Path

path = Path("transactions.parquet")

with path.open("rb") as file:

    start_magic = file.read(4)

    file.seek(-8, 2)

    footer_length = int.from_bytes(
        file.read(4),
        byteorder="little"
    )

    end_magic = file.read(4)

file_size = path.stat().st_size

footer_offset = file_size - 8 - footer_length

assert start_magic == b"PAR1"
assert end_magic == b"PAR1"

print("File size:", file_size)
print("Footer length:", footer_length)
print("Footer offset:", footer_offset)
```

This is an instructional inspection of standard Parquet file framing.

It does not itself deserialize the Thrift metadata or support every encrypted-footer configuration.

## **6.7 Project only selected columns**

```python
projected = pq.read_table(
    "transactions.parquet",
    columns=[
        "currency",
        "amount"
    ]
)

print(projected)
```

The reader can use the physical column metadata to identify the relevant column chunks.

Compare with a complete read:

```python
full = pq.read_table(
    "transactions.parquet"
)

print("Full Arrow bytes:", full.nbytes)
print("Projected Arrow bytes:", projected.nbytes)
```

`nbytes` describes Arrow array data-size accounting, not the physical bytes transferred from storage and not the process's complete peak memory consumption.

## **6.8 Filter data using PyArrow**

```python
filtered = pq.read_table(
    "transactions.parquet",
    columns=[
        "transaction_id",
        "amount"
    ],
    filters=[
        ("currency", "=", "SGD")
    ]
)

print(filtered)
```

The reader can evaluate predicates and use supported storage metadata to prune candidate data efficiently.

Column projection and filter options are provided by the PyArrow Parquet reader.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://arrow.apache.org\&sz=32)

Apache Arrow v27.0.0



# **6.9 Spark CSV ingestion**

For financial data, prefer explicit schema declarations rather than inference.

```python
from pyspark.sql.types import (
    StructType,
    StructField,
    StringType,
    DecimalType
)

schema = StructType([
    StructField(
        "transaction_id",
        StringType(),
        False
    ),
    StructField(
        "account_id",
        StringType(),
        False
    ),
    StructField(
        "amount",
        DecimalType(20, 4),
        True
    ),
    StructField(
        "currency",
        StringType(),
        True
    )
])
```

Read the dataset:

```python
transactions = (
    spark.read
    .schema(schema)
    .option("header", "true")
    .option("mode", "FAILFAST")
    .csv(
        "/Volumes/banking_lab/bronze/"
        "raw_transactions/"
    )
)
```

The `FAILFAST` option helps identify supported malformed-record parsing failures. It does not replace business-level checks for mandatory identifiers, valid currencies, uniqueness or monetary ranges.

## **6.10 Spark JSON ingestion**

```python
events = (
    spark.read
    .schema(event_schema)
    .json(
        "/Volumes/banking_lab/bronze/"
        "payment_events/"
    )
)
```

For a JSON document spanning multiple lines:

```python
events = (
    spark.read
    .schema(event_schema)
    .option("multiLine", "true")
    .json(json_path)
)
```

Multiline reading changes input handling and can affect splitting and parallelism.

Do not enable it unnecessarily for large JSON Lines datasets.

## **6.11 Spark Avro ingestion**

In a runtime with the appropriate Avro data-source integration:

```python
transactions = (
    spark.read
    .format("avro")
    .load(avro_path)
)
```

Write Avro:

```python
(
    transactions.write
    .format("avro")
    .mode("errorifexists")
    .save(avro_output_path)
)
```

For a self-managed Spark environment, the compatible Avro data-source module may need to be added separately.

Databricks runtime support and access permissions must be checked for the chosen environment.

## **6.12 Spark Parquet and ORC**

```python
parquet_df = spark.read.parquet(
    parquet_path
)

orc_df = spark.read.orc(
    orc_path
)
```

Write Parquet:

```python
(
    parquet_df.write
    .mode("errorifexists")
    .option("compression", "zstd")
    .parquet(parquet_output_path)
)
```

Write ORC:

```python
(
    orc_df.write
    .mode("errorifexists")
    .option("compression", "zstd")
    .orc(orc_output_path)
)
```

Validate codec support for the particular runtime before selecting a production codec.

## **6.13 Spark to Delta Lake**

After validating the incoming records:

```python
(
    transactions.write
    .format("delta")
    .mode("append")
    .saveAsTable(
        "banking_lab.bronze.transaction_events"
    )
)
```

This changes the storage abstraction.

```plaintext
Input files
    ↓
Format-specific reader
    ↓
Typed Spark DataFrame
    ↓
Delta writer
    ↓
Parquet data files + transaction metadata
```

An append example is not automatically idempotent.

Rerunning a job against the same input can duplicate deliveries unless there is an appropriate ingestion-progress or deduplication mechanism.

We'll examine exactly these problems in Lesson 06 and the later ingestion phases.

# **7. Internal diagrams and execution flows**

## **7.1 Spark analytical query over Parquet**

Consider:

```python
from pyspark.sql import functions as F

result = (
    spark.read.parquet(input_path)
    .filter(F.col("event_day") == 7)
    .groupBy("currency")
    .agg(
        F.sum("signed_amount_units")
        .alias("net_units")
    )
)
```

A representative execution path:

\#chatgpt-mermaid-\_r_84v\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_84v\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_84v\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_84v\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_84v\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_84v\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_84v\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_84v\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_84v\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_84v\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_84v\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_84v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_84v\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_84v\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_84v\_ p{margin:0;}#chatgpt-mermaid-\_r_84v\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_84v\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_84v\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_84v\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_84v\_ .label text,#chatgpt-mermaid-\_r_84v\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_84v\_ .node rect,#chatgpt-mermaid-\_r_84v\_ .node circle,#chatgpt-mermaid-\_r_84v\_ .node ellipse,#chatgpt-mermaid-\_r_84v\_ .node polygon,#chatgpt-mermaid-\_r_84v\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_84v\_ .rough-node .label text,#chatgpt-mermaid-\_r_84v\_ .node .label text,#chatgpt-mermaid-\_r_84v\_ .image-shape .label,#chatgpt-mermaid-\_r_84v\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_84v\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_84v\_ .rough-node .label,#chatgpt-mermaid-\_r_84v\_ .node .label,#chatgpt-mermaid-\_r_84v\_ .image-shape .label,#chatgpt-mermaid-\_r_84v\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_84v\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_84v\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_84v\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_84v\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_84v\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_84v\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_84v\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_84v\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_84v\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_84v\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_84v\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_84v\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_84v\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_84v\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_84v\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_84v\_ .icon-shape,#chatgpt-mermaid-\_r_84v\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_84v\_ .icon-shape p,#chatgpt-mermaid-\_r_84v\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_84v\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_84v\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_84v\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_84v\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_84v\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_84v\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_84v\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_84v\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_84v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_84v\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_84v\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_84v\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_84v\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_84v\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_84v\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_84v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_84v\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_84v\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_84v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_84v\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_84v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_84v\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_84v\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_84v\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_84v\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_84v\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_84v\_ .node rect,#chatgpt-mermaid-\_r_84v\_ .node circle,#chatgpt-mermaid-\_r_84v\_ .node ellipse,#chatgpt-mermaid-\_r_84v\_ .node polygon,#chatgpt-mermaid-\_r_84v\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_84v\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_84v\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_84v\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_84v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_84v\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}DataFrame operationsLogical planAnalysis and optimizationPhysical scan planIdentify candidate ParquetfilesRead file metadataPrune irrelevant row groupsProject required columnchunksRead and decompress pagesDecode columnar batchesResidual filter evaluationPartial aggregationExchange grouped valuesFinal aggregationReturn currency totals

The filter may require reading the `event_day` column even if it is not part of the final output.

Other selected columns:

- `currency`.
- `signed_amount_units`.

All remaining columns can potentially be excluded.

## **7.2 Inspect the execution plan**

```python
result.explain("formatted")
```

A schematic classic Spark plan could resemble:

```plaintext
AdaptiveSparkPlan
└── HashAggregate: final
    └── Exchange: hashpartitioning(currency)
        └── HashAggregate: partial
            └── Filter: event_day = 7
                └── ColumnarToRow
                    └── Scan parquet
```

Possible scan planning information:

```plaintext
Batched: true

ReadSchema:
    event_day: integer
    currency: string
    signed_amount_units: bigint

PushedFilters:
    IsNotNull(event_day)
    EqualTo(event_day, 7)
```

This is an illustrative plan, not an actual execution plan captured from my workspace.

Spark version, Data Source V1/V2 interfaces, adaptive execution and Databricks Photon can change the physical operators and their displayed names.

## **7.3 Classic row-at-a-time processing**

A simplified row-oriented aggregation:

```python
total = 0

for row in transactions:
    total += row.amount
```

A query engine may use an iterator interface that conceptually retrieves successive records.

```plaintext
Open operator
Next record
Next record
Next record
...
Close operator
```

The execution itself can still be optimized using compiled code or specialized storage techniques.

## **7.4 Vectorized processing**

Instead of materializing one record at a time, a columnar reader can produce batches of values.

### **Row-oriented versus vectorized decoding**

Row-oriented processing

Record 1: 100

Process

Record 2: 200

Process

Record 3: 300

Process

Record 4: 400

Process

Columnar batch processing

100

200

300

400

Process batch of values

Vectorization reduces some per-record processing overhead and can improve memory locality. SIMD is an additional optimization that an implementation may use.

Columnar batches can help improve:

- CPU cache locality.
- Contiguous memory access.
- Reduced object allocations.
- Lower interpreted dispatch overhead.
- SIMD opportunities.
- Reduced materialization of unused data.

Spark exposes Parquet vectorized-reading and predicate-pushdown settings, with some features having specific compatibility constraints.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://spark.apache.org\&sz=32)

Spark 4.2.0 Documentation



## **7.5 Why row groups do not equal Spark partitions**

Consider:

```plaintext
Parquet file A
    Row group 0
    Row group 1

Parquet file B
    Row group 0
    Row group 1
```

Depending on input splitting and execution configuration:

- Multiple files can contribute to one Spark input partition.
- A file can contribute to multiple scan tasks.
- Row-group boundaries affect useful splitting.
- A large file may have many independently readable row groups.
- Shuffle partitions are independently determined after transformations.

A physical data file is simply one component of distributed execution planning.

We will examine input partitioning, tasks, stages and shuffle boundaries in Phase 03.

# **8. Comparisons and architectural decisions**

## **8.1 Complete data-format comparison**

| Characteristic                        | CSV                               | JSON                              | Avro                               | Parquet                         | ORC                             |
| ------------------------------------- | --------------------------------- | --------------------------------- | ---------------------------------- | ------------------------------- | ------------------------------- |
| Representation                        | Text                              | Text                              | Binary                             | Binary                          | Binary                          |
| Main orientation                      | Row                               | Record                            | Record                             | Column                          | Column                          |
| Schema embedded in ordinary file      | No typed schema                   | No formal typed schema            | Yes, for container files           | Yes                             | Yes                             |
| Nested data                           | Poor native support               | Yes                               | Yes                                | Yes                             | Yes                             |
| Human-readable                        | Yes                               | Yes                               | No                                 | No                              | No                              |
| Efficient record exchange             | Moderate                          | Good                              | Excellent                          | Less natural                    | Less natural                    |
| Physical column projection            | No                                | Generally no                      | Generally no                       | Yes                             | Yes                             |
| Analytical statistics                 | Not inherent                      | Not inherent                      | Limited general analytics metadata | Yes, when present               | Yes                             |
| High analytical compression potential | External codec                    | External codec                    | Block compression                  | Column encoding and compression | Column encoding and compression |
| Schema evolution                      | Application-managed               | Application-managed               | Strong resolution model            | Engine and dataset dependent    | Engine and dataset dependent    |
| Distributed splitting                 | Dialect and compression dependent | Framing and compression dependent | Container blocks                   | Row groups and file splits      | Stripes and file splits         |
| Primary capstone use                  | Legacy extract                    | Raw events                        | Event contracts                    | Delta data files                | Interoperability comparison     |

## **8.2 Workload selection matrix**

| Workload                                  | Recommended starting format | Rationale                                    |
| ----------------------------------------- | --------------------------- | -------------------------------------------- |
| Export for an external legacy application | CSV                         | Broad compatibility                          |
| API response capture                      | JSON                        | Faithful nested structure                    |
| Payment event exchange                    | Avro                        | Typed compact records and schema evolution   |
| Raw audit evidence                        | Original source format      | Preserve source fidelity                     |
| Large historical transaction analytics    | Parquet                     | Columnar scans and statistics                |
| Hive-oriented analytical integration      | ORC                         | Native ecosystem compatibility               |
| Governed Databricks analytical table      | Delta                       | Transactional metadata plus Parquet          |
| ML training with selected features        | Parquet / Delta             | Efficient projection and repeatable datasets |

## **8.3 Delta versus Parquet**

| Aspect                            | Plain Parquet                    | Delta Lake                                    |
| --------------------------------- | -------------------------------- | --------------------------------------------- |
| Type                              | Physical file format             | Transactional table format                    |
| Columnar encoding                 | Yes                              | Via Parquet data files                        |
| Schema in data files              | Yes                              | Yes, plus table-level metadata                |
| Atomic multi-file table updates   | Not inherent                     | Supported through the transaction protocol    |
| Logical deletes and updates       | Not inherent                     | Table-format and engine mechanisms            |
| Snapshot versions                 | Not inherent                     | Yes                                           |
| Concurrent write coordination     | External responsibility          | Transaction-protocol responsibility           |
| Table-wide data skipping metadata | External implementation required | Available through table metadata and features |

The important Databricks distinction remains:

> Parquet represents the data. Delta Lake defines the committed analytical table state.

# **9. Enterprise banking scenarios**

## **9.1 Unified Banking Lakehouse — format selection**

Using our six canonical source datasets:

| Dataset        | Possible source representation   | Proposed analytical representation  |
| -------------- | -------------------------------- | ----------------------------------- |
| Customers      | SQL Server extracts or JSON      | Typed Delta tables                  |
| Accounts       | SQL Server extracts              | Typed Delta tables                  |
| Transactions   | CDC records, Avro or JSON events | Historical and current Delta tables |
| Branches       | CSV reference files              | Conformed Delta dimensions          |
| Products       | CSV or JSON API data             | Conformed Delta dimensions          |
| Exchange rates | CSV or JSON feed                 | Time-effective typed Delta tables   |

\#chatgpt-mermaid-\_r_86s\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_86s\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_86s\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_86s\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_86s\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_86s\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_86s\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_86s\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_86s\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_86s\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_86s\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_86s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_86s\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_86s\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_86s\_ p{margin:0;}#chatgpt-mermaid-\_r_86s\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_86s\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_86s\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_86s\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_86s\_ .label text,#chatgpt-mermaid-\_r_86s\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_86s\_ .node rect,#chatgpt-mermaid-\_r_86s\_ .node circle,#chatgpt-mermaid-\_r_86s\_ .node ellipse,#chatgpt-mermaid-\_r_86s\_ .node polygon,#chatgpt-mermaid-\_r_86s\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_86s\_ .rough-node .label text,#chatgpt-mermaid-\_r_86s\_ .node .label text,#chatgpt-mermaid-\_r_86s\_ .image-shape .label,#chatgpt-mermaid-\_r_86s\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_86s\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_86s\_ .rough-node .label,#chatgpt-mermaid-\_r_86s\_ .node .label,#chatgpt-mermaid-\_r_86s\_ .image-shape .label,#chatgpt-mermaid-\_r_86s\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_86s\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_86s\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_86s\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_86s\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_86s\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_86s\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_86s\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_86s\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_86s\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_86s\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_86s\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_86s\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_86s\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_86s\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_86s\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_86s\_ .icon-shape,#chatgpt-mermaid-\_r_86s\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_86s\_ .icon-shape p,#chatgpt-mermaid-\_r_86s\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_86s\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_86s\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_86s\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_86s\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_86s\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_86s\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_86s\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_86s\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_86s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_86s\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_86s\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_86s\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_86s\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_86s\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_86s\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_86s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_86s\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_86s\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_86s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_86s\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_86s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_86s\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_86s\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_86s\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_86s\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_86s\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_86s\_ .node rect,#chatgpt-mermaid-\_r_86s\_ .node circle,#chatgpt-mermaid-\_r_86s\_ .node ellipse,#chatgpt-mermaid-\_r_86s\_ .node polygon,#chatgpt-mermaid-\_r_86s\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_86s\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_86s\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_86s\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_86s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_86s\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL ServerSource extractsEvent brokerAvro / JSON paymentmessagesExternal reference feedsCSV / JSON filesGoverned raw storageBronze: source records andingestion metadataSilver: validated typedentitiesGold: facts and dimensionsDatabricks SQL and reportingFraud model featuresQuarantine and replay

The raw source files and event representations can remain important evidence even after data is normalized into Delta.

## **9.2 Scenario A — Schema changes in payment events**

Original event:

```json
{
  "transaction_id": "T001",
  "amount_units": 1000000,
  "currency": "SGD"
}
```

A producer introduces an extra field:

```json
{
  "transaction_id": "T001",
  "amount_units": 1000000,
  "currency": "SGD",
  "payment_channel": "MOBILE"
}
```

A reliable pipeline must distinguish:

1. Additive schema evolution.
2. Incompatible type changes.
3. Missing required attributes.
4. Business-semantic changes.
5. Unexpected sensitive information.

The recommended initial treatment is:

- Preserve the raw incoming event when permitted.
- Record schema and source context.
- Validate against the accepted contract.
- Adopt additive changes deliberately.
- Quarantine incompatible records.
- Monitor downstream transformations.

Do not automatically infer that every unexpected field belongs in an approved Silver or Gold schema.

## **9.3 Scenario B — Nested payment fees**

Consider:

```json
{
  "transaction_id": "T001",
  "amount": "100.0000",
  "fees": [
    {"type": "PROCESSING", "amount": "0.5000"},
    {"type": "NETWORK", "amount": "0.1000"}
  ]
}
```

After exploding the array:

| Transaction | Principal amount | Fee type   | Fee amount |
| ----------- | ---------------- | ---------- | ---------- |
| T001        | 100.0000         | PROCESSING | 0.5000     |
| T001        | 100.0000         | NETWORK    | 0.1000     |

If the analytical query sums the principal amount after exploding:

\\[ 100+100=200 \\]

This is incorrect for a transaction originally worth 100.

A suitable dimensional model could use:

```plaintext
fact_transaction
    Grain: one accepted posted transaction

fact_transaction_fee
    Grain: one fee component for an accepted transaction
```

Parquet's nested storage preserves the input relationship. It does not determine the correct accounting aggregation.

## **9.4 Scenario C — Corrupted source files**

A financial extract could be:

- Truncated.
- Incorrectly encoded.
- Missing its header.
- Containing malformed nested data.
- Declaring an unexpected schema.
- Containing a valid schema but incorrect values.

Different failures require different treatments.

| Failure                         | Response                                                      |
| ------------------------------- | ------------------------------------------------------------- |
| Invalid UTF-8                   | Quarantine or apply approved encoding recovery                |
| Malformed CSV quote sequence    | Reject or isolate affected data according to ingestion policy |
| Invalid Parquet footer          | Treat the file as structurally unreadable                     |
| Unexpected Avro writer schema   | Verify compatibility and source contract                      |
| Wrong decimal scale             | Reject or explicitly transform using approved semantics       |
| Valid file but incorrect totals | Investigate source-to-target reconciliation                   |

File-format validation is necessary but insufficient.

Financial correctness also requires business controls.

## **9.5 Scenario D — Quarterly regulatory report**

Assume a transaction fact table has many columns, but a regulatory report requires only:

- Reporting date.
- Currency.
- Transaction type.
- Signed amount.
- Account classification.

Columnar storage allows the engine to retrieve the relevant columns instead of reconstructing every source event.

A reliable reporting process must additionally preserve:

- Reporting time-zone convention.
- Registered table versions.
- Source extraction boundaries.
- Transformation version.
- Currency conversion rules.
- Reconciliation evidence.
- Approved historical dimension resolution.

These requirements are independent of whether the underlying file is compressed with Snappy or Zstd.

# **10. Hands-on practical laboratories and actual benchmarks**

This section contains our implementation evidence.

I executed a local benchmark using 200,000 deterministic banking transaction records, wrote them in multiple formats and codecs, measured materialized reads, inspected Parquet metadata and verified exact financial reconciliation.

## **10.1 Download the reproducible benchmark**

**Executable benchmark**

lesson05_file_format_benchmark.py

Generates synthetic data, measures reads and verifies round-trip equality.

**Actual benchmark results**

lesson05_benchmark_results.txt

File sizes, five timing samples per operation, metadata and validation results.

Both files have been saved.

The benchmark creates data in a temporary directory and removes it afterward, so you can rerun it without retaining large test datasets.

# **Lab 01 — Compare physical serialization sizes and read performance**

## **Objective**

Measure how file format, compression and column projection influence analytical storage and local processing.

### **Benchmark methodology**

| Parameter                      | Actual configuration                             |
| ------------------------------ | ------------------------------------------------ |
| Python                         | 3.12.16                                          |
| PyArrow                        | 25.0.1                                           |
| Machine architecture           | x86-64                                           |
| Records                        | 200,000                                          |
| Columns                        | 10                                               |
| Currency values                | SGD, USD                                         |
| Monetary encoding              | Signed integer units of 0.0001                   |
| Parquet row-group size         | 20,000 rows                                      |
| Timing repetitions             | 5 per tested operation                           |
| Aggregation of timings         | Median                                           |
| Warm-up                        | One untimed materialized read                    |
| Arrow processing configuration | CPU and I/O thread pools set to 2                |
| Storage                        | Local temporary files                            |
| Full-read measurement          | Materialize all 10 columns                       |
| Projected-read measurement     | Materialize currency and signed amount columns   |
| Correctness                    | Exact full-table and projected-table comparisons |
| Avro                           | Not measured; no Avro library installed          |
| Spark / Databricks             | Not used in local benchmark                      |

An Arrow thread-pool setting is not a guarantee that every library or codec implementation uses exactly two operating-system threads.

The test is mainly a warm-cache local parsing and decoding benchmark, not a controlled cold-disk or distributed object-storage throughput test.

### **Dataset schema**

```plaintext
transaction_id      STRING
account_id          BIGINT
event_day           INT
currency            STRING
direction           STRING
amount_units        BIGINT
signed_amount_units BIGINT
channel             STRING
status              STRING
reference           STRING
```

This is a separate, larger synthetic benchmark fixture. It does not replace the 100-transaction dataset used in Lessons 02–04.

## **Step 1 — Run the benchmark**

```bash
python lesson05_file_format_benchmark.py
```

## **Step 2 — Compare measured physical file sizes**

Records processed

# **200,000**

Successful full-format round trips

# **7 / 7**

### **Actual physical file size**

Same records and logical values; sizes use decimal MB.

JSON Lines

44.48 MB

CSV

17.48 MB

Parquet uncompressed

8.78 MB

Parquet Snappy

5.04 MB

Parquet Gzip

2.97 MB

Parquet Zstd

2.36 MB

ORC Zstd

0.93 MB

Parquet Zstd versus CSV

# **86.5%**

Smaller

ORC Zstd versus CSV

# **94.7%**

Smaller

Exact measured values:

| Format and codec      | Measured bytes | Size     |
| --------------------- | -------------- | -------- |
| CSV, uncompressed     | 17,475,803     | 17.48 MB |
| JSONL, uncompressed   | 44,475,670     | 44.48 MB |
| Parquet, uncompressed | 8,783,666      | 8.78 MB  |
| Parquet, Snappy       | 5,039,031      | 5.04 MB  |
| Parquet, Gzip         | 2,966,456      | 2.97 MB  |
| Parquet, Zstd         | 2,362,274      | 2.36 MB  |
| ORC, Zstd             | 934,221        | 0.93 MB  |

### **Important interpretation**

ORC Zstd produced the smallest physical dataset in this test.

That does not demonstrate that ORC is universally smaller than Parquet.

The benchmark includes:

- Sequential identifiers.
- Repetitive currencies.
- Repetitive account IDs.
- Regular monetary values.
- Repetitive status and channel attributes.
- Dates organized into contiguous groups.

These patterns favor certain encoding strategies.

Also, the Parquet files have ten row groups, while the ORC writer produced one stripe. Their physical layouts and metadata overhead differ.

The raw CSV and JSONL results are uncompressed. Externally compressed text files could be substantially smaller, but they were not included as benchmark cases.

## **Step 3 — Compare full scans versus projected scans**

### **Actual median read time**

Lower is better. All-column and two-column materialization results.

CSV

17.19 ms

9.49 ms

JSONL

106.08 ms

64.25 ms

Parquet uncompressed

14.66 ms

2.99 ms

Parquet Snappy

18.17 ms

3.97 ms

Parquet Gzip

22.88 ms

5.33 ms

Parquet Zstd

18.95 ms

4.62 ms

ORC Zstd

25.07 ms

4.38 ms

Full read

Projected read

| Format               | Full read | Two-column read | Full/projected ratio |
| -------------------- | --------- | --------------- | -------------------- |
| CSV                  | 17.19 ms  | 9.49 ms         | 1.81×                |
| JSONL                | 106.08 ms | 64.25 ms        | 1.65×                |
| Parquet uncompressed | 14.66 ms  | 2.99 ms         | 4.90×                |
| Parquet Snappy       | 18.17 ms  | 3.97 ms         | 4.58×                |
| Parquet Gzip         | 22.88 ms  | 5.33 ms         | 4.29×                |
| Parquet Zstd         | 18.95 ms  | 4.62 ms         | 4.10×                |
| ORC Zstd             | 25.07 ms  | 4.38 ms         | 5.72×                |

## **Step 4 — Understand the results**

Several interesting outcomes appear.

### **Observation 1 — JSONL was relatively expensive**

The JSON parser needs to process textual tokens, object structure and repeated field names.

JSONL's projected read was still substantially slower than the measured binary columnar projected reads.

### **Observation 2 — CSV performed well in the full scan**

CSV's full read was faster than several compressed columnar alternatives.

This is possible when:

- Data is small enough to be warm in the storage cache.
- The CSV reader is efficient and vectorized.
- Input is simple.
- Compression overhead matters more than the physical bytes saved.

It contradicts the overly simplistic claim that Parquet must always be faster.

### **Observation 3 — ORC was smallest but not fastest at full materialization**

ORC Zstd used the least storage in this fixture, but its full read took 25.07 ms.

Its physical compression advantage did not eliminate its decoding and materialization work.

### **Observation 4 — Column projection demonstrated the strongest columnar advantage**

The Parquet uncompressed projected read required only 2.99 ms.

Compared with JSONL's projected read:

\\[ 64.25/2.99\approx21.49 \\]

Approximately 21.5× lower measured read time for this particular comparison.

A cloud-scale comparison could differ significantly because object transfer, cache behavior, parallelism and runtime execution engines change the relative costs.

# **Lab 02 — Inspect actual Parquet metadata**

## **Objective**

Connect the physical structures we studied with a real generated Parquet file.

The benchmark's Parquet Zstd file contained:

Total records

# **200,000**

Row groups

# **10**

Physical leaf columns

# **10**

Serialized footer metadata

# **11,960 B**

Each row group contains 20,000 records. These values were retrieved from PyArrow metadata, not estimated.

## **Step 1 — Examine the Parquet footer**

Measured file size:

```plaintext
2,362,274 bytes
```

Measured serialized footer size:

```plaintext
11,960 bytes
```

The conventional metadata offset calculation gives:

\\[ 2,362,274-8-11,960=2,350,306 \\]

This illustrates how the footer can be addressed directly.

## **Step 2 — Inspect row-group statistics**

| Row group | Rows   | event_day min | event_day max |
| --------- | ------ | ------------- | ------------- |
| 0         | 20,000 | 1             | 1             |
| 1         | 20,000 | 2             | 2             |
| 2         | 20,000 | 3             | 3             |
| 3         | 20,000 | 4             | 4             |
| 4         | 20,000 | 5             | 5             |
| 5         | 20,000 | 6             | 6             |
| 6         | 20,000 | 7             | 7             |
| 7         | 20,000 | 8             | 8             |
| 8         | 20,000 | 9             | 9             |
| 9         | 20,000 | 10            | 10            |

The benchmark explicitly observed row groups 0, 1 and 9 in its printed metadata and evaluated all groups for the day-7 candidate calculation. The table reflects the deterministic layout created by the writer.

## **Step 3 — Examine actual column sizes**

The first row group reported:

| Column              | Compressed bytes | Uncompressed bytes |
| ------------------- | ---------------- | ------------------ |
| transaction_id      | 44,337           | 317,621            |
| event_day           | 98               | 80                 |
| currency            | 102              | 84                 |
| signed_amount_units | 82,498           | 197,638            |

### **Selected column-chunk sizes**

Actual reported bytes for the first Parquet row group.

Uncompressed chunk bytes

Compressed chunk bytes

085K170K255K340KTransaction IDEvent dayCurrencySigned amount

Notice the unusual result:

```plaintext
event_day:
    Uncompressed: 80 bytes
    Compressed:   98 bytes
```

Compression increased the physical chunk's reported size.

This can happen when data is already extremely compact after encoding, and additional codec framing overhead outweighs any further reduction.

The reported uncompressed size is the encoded chunk size before compression, with associated format accounting. It is not the original raw logical field width multiplied by its row count.

This demonstrates the distinction between **encoding and compression** using actual data.

# **Lab 03 — Verify actual predicate-pruning opportunities**

## **Objective**

Use metadata to identify which row groups can satisfy an analytical predicate.

The tested filter was:

```python
filters = [
    ("event_day", "=", 7)
]
```

We evaluated every row group's min/max statistics.

### **Actual row-group candidates for day 7**

RG 0

Day 1

RG 1

Day 2

RG 2

Day 3

RG 3

Day 4

RG 4

Day 5

RG 5

Day 6

RG 6

Day 7

RG 7

Day 8

RG 8

Day 9

RG 9

Day 10

Matching candidate groups

# **1 / 10**

Records returned

# **20,000**

Logical rows excluded

# **90%**

Filtered projected read

# **1.15 ms**

Actual local result. Candidate groups were determined from metadata, and the returned records were verified against an in-memory reference. Exact physical bytes transferred were not instrumented.

The complete two-column Parquet Zstd read took 4.62 ms.

The filtered projected read took 1.15 ms.

Measured ratio:

\\[ 4.62/1.15\approx4.02 \\]

About four times faster in this specific local run.

The query returned 90% fewer rows, but the wall-clock improvement was approximately fourfold rather than tenfold because metadata, planning, decoding and fixed overhead remain relevant.

# **Lab 04 — Financial data integrity validation**

The benchmark validated every tested file representation against the original typed Arrow table.

The 200,000-row fixture contains:

- 100,000 SGD transactions.
- 100,000 USD transactions.
- Deterministic positive and negative signed amount values.

## **Actual full-dataset reconciliation**

| Currency | Signed integer total | Scale | Signed net flow |
| -------- | -------------------- | ----- | --------------- |
| SGD      | −500,000,000         | 4     | −50,000.0000    |
| USD      | −500,000,000         | 4     | −50,000.0000    |

## **Actual day-7 filtered reconciliation**

| Currency | Signed integer total | Signed net flow |
| -------- | -------------------- | --------------- |
| SGD      | −50,000,000          | −5,000.0000     |
| USD      | −50,000,000          | −5,000.0000     |

These amounts must remain separated by currency until an approved conversion is performed.

### **Validation code**

```python
def totals(table):

    grouped = (
        table.group_by(
            "currency",
            use_threads=False
        )
        .aggregate([
            ("signed_amount_units", "sum")
        ])
    )

    return {
        row["currency"]: row["signed_amount_units_sum"]
        for row in grouped.to_pylist()
    }
```

For each format:

```python
assert full_result.equals(original)

assert projected_result.equals(
    original.select([
        "currency",
        "signed_amount_units"
    ])
)

assert totals(projected_result) == totals(original)
```

Actual execution results:

All seven file/codec combinations round-tripped the full table

All projected reads matched the original selected columns

Native-currency totals preserved exactly

Ten Parquet row groups identified

Day-7 metadata identified one candidate row group

Filtered result matched the in-memory reference

These are software and data-integrity checks, not a learner assessment.

# **Lab 05 — Investigate nested Parquet structures**

## **Objective**

Understand how Parquet preserves distinctions between null lists, empty lists and null elements.

```python
import pyarrow as pa
import pyarrow.parquet as pq

schema = pa.schema([
    ("transaction_id", pa.string()),
    ("fees", pa.list_(pa.int64()))
])

table = pa.Table.from_pylist(
    [
        {
            "transaction_id": "T001",
            "fees": None
        },
        {
            "transaction_id": "T002",
            "fees": []
        },
        {
            "transaction_id": "T003",
            "fees": [100, None, 200]
        },
        {
            "transaction_id": "T004",
            "fees": [300]
        }
    ],
    schema=schema
)

pq.write_table(
    table,
    "nested_fees.parquet"
)

file = pq.ParquetFile(
    "nested_fees.parquet"
)

print(file.schema)

for i in range(
    file.metadata.num_columns
):
    column = file.schema.column(i)

    print(
        column.path,
        column.max_definition_level,
        column.max_repetition_level
    )
```

Now read the complete table:

```python
restored = pq.read_table(
    "nested_fees.parquet"
)

assert restored.equals(table)

print(restored.to_pylist())
```

Expected logical result:

```python
[
    {"transaction_id": "T001", "fees": None},
    {"transaction_id": "T002", "fees": []},
    {"transaction_id": "T003", "fees": [100, None, 200]},
    {"transaction_id": "T004", "fees": [300]}
]
```

This is a guided laboratory. It is separate from the executed 200,000-record benchmark.

Inspecting the schema reveals the maximum definition and repetition levels. PyArrow's usual high-level reader returns reconstructed arrays; it does not automatically expose every raw encoded level value.

Investigating the actual page-level bytes requires a lower-level format-aware inspection approach.

# **Lab 06 — Avro schema evolution**

## **Objective**

Demonstrate historical event compatibility when a reader adds an optional or defaulted field.

Requires a compatible `fastavro` installation.

## **Step 1 — Define the original schema**

```python
from fastavro import writer, reader

writer_schema = {
    "type": "record",
    "name": "BankTransaction",
    "fields": [
        {
            "name": "transaction_id",
            "type": "string"
        },
        {
            "name": "amount_units",
            "type": "long"
        },
        {
            "name": "currency",
            "type": "string"
        }
    ]
}
```

## **Step 2 — Write historical events**

```python
records = [
    {
        "transaction_id": "T001",
        "amount_units": 1250000,
        "currency": "SGD"
    },
    {
        "transaction_id": "T002",
        "amount_units": 250000,
        "currency": "USD"
    }
]

with open("transactions_v1.avro", "wb") as output:

    writer(
        output,
        writer_schema,
        records,
        codec="deflate"
    )
```

## **Step 3 — Introduce a new reader schema**

```python
reader_schema = {
    "type": "record",
    "name": "BankTransaction",
    "fields": [
        *writer_schema["fields"],
        {
            "name": "channel",
            "type": "string",
            "default": "UNKNOWN"
        }
    ]
}
```

## **Step 4 — Read old events through the new schema**

```python
with open("transactions_v1.avro", "rb") as source:

    restored = list(
        reader(
            source,
            reader_schema=reader_schema
        )
    )

print(restored)
```

Expected result:

```python
[
    {
        "transaction_id": "T001",
        "amount_units": 1250000,
        "currency": "SGD",
        "channel": "UNKNOWN"
    },
    {
        "transaction_id": "T002",
        "amount_units": 250000,
        "currency": "USD",
        "channel": "UNKNOWN"
    }
]
```

This laboratory is not reported as executed because the required Avro library was unavailable in my local environment.

It is provided to complete the practical Avro schema-resolution portion of the lesson.

# **Lab 07 — Compare Spark scans over CSV and Parquet**

## **Objective**

Observe differences in physical scan planning and column projection in Databricks.

Use a writable Unity Catalog volume or another authorized development storage location.

## **Step 1 — Generate the same logical dataset**

```python
from pyspark.sql import functions as F

source = (
    spark.range(1, 200001)
    .withColumn(
        "event_day",
        (
            ((F.col("id") - 1) / 20000).cast("int")
            + 1
        )
    )
    .withColumn(
        "currency",
        F.when(
            F.col("id") % 2 == 0,
            "SGD"
        ).otherwise("USD")
    )
    .withColumn(
        "amount_units",
        F.col("id") * 10000
    )
    .withColumn(
        "status",
        F.lit("POSTED")
    )
)
```

This is a separate Spark comparison fixture; its currency assignment differs from the executed local benchmark.

## **Step 2 — Write equivalent datasets**

```python
(
    source.write
    .option("header", "true")
    .mode("errorifexists")
    .csv(csv_path)
)

(
    source.write
    .option("compression", "zstd")
    .mode("errorifexists")
    .parquet(parquet_path)
)
```

## **Step 3 — Compare execution plans**

```python
csv_df = (
    spark.read
    .schema(source.schema)
    .option("header", "true")
    .csv(csv_path)
)

parquet_df = spark.read.parquet(
    parquet_path
)
```

```python
def query(df):

    return (
        df.filter(
            F.col("event_day") == 7
        )
        .groupBy("currency")
        .agg(
            F.sum("amount_units")
            .alias("total_units")
        )
    )
```

```python
query(csv_df).explain("formatted")

query(parquet_df).explain("formatted")
```

Compare:

| Diagnostic                   | CSV                    | Parquet                |
| ---------------------------- | ---------------------- | ---------------------- |
| Physical scan operator       | Record actual plan     | Record actual plan     |
| Read schema                  | Record selected fields | Record selected fields |
| Pushed filters               | Inspect plan           | Inspect plan           |
| Batched/vectorized execution | Inspect plan           | Inspect plan           |
| Input records                | Inspect metrics        | Inspect metrics        |
| Bytes read                   | Inspect metrics        | Inspect metrics        |
| Execution time               | Measure                | Measure                |

## **Step 4 — Measure actual execution**

Spark transformations are generally lazy.

This does not measure full query execution:

```python
start = time.perf_counter()

result = query(parquet_df)

elapsed = time.perf_counter() - start
```

It mainly measures constructing the computation.

Trigger an action:

```python
import time

start = time.perf_counter()

result = query(parquet_df).collect()

elapsed = time.perf_counter() - start

print("Execution seconds:", elapsed)
print(result)
```

Repeat under comparable conditions.

Account for:

- Compute startup and JVM warm-up.
- Driver overhead.
- Cache state.
- Concurrent workloads.
- File layout.
- Query optimizer decisions.
- Adaptive execution.
- Output materialization.

Finally, confirm both representations produce exactly equivalent results.

This Databricks laboratory has not been run against a live workspace during this lesson.

# **11. Troubleshooting, anti-patterns and production best practices**

## **11.1 File-format troubleshooting matrix**

| Symptom                                          | Likely cause                                                | Engineering response                                 |
| ------------------------------------------------ | ----------------------------------------------------------- | ---------------------------------------------------- |
| Customer IDs lose leading zeros                  | Incorrect schema inference                                  | Define identifiers as strings                        |
| Financial amounts show tiny rounding differences | Floating-point conversion                                   | Use fixed-point decimal or defined integer units     |
| CSV rows have unexpected field counts            | Quoting, multiline content or dialect mismatch              | Configure the correct parser                         |
| JSON field becomes unexpectedly null             | Missing, invalid or differently typed input                 | Validate source contract and preserve error evidence |
| Avro reader rejects historical events            | Incompatible schema evolution                               | Inspect writer and reader schemas                    |
| Parquet footer cannot be read                    | File truncation or corruption                               | Quarantine and recover from an approved source       |
| Parquet query scans too much data                | Broad statistics, poor ordering or unsupported pruning      | Inspect metadata and execution plan                  |
| Reading only two columns remains slow            | Metadata overhead, compression CPU cost or many small files | Correlate storage and decoder performance            |
| ORC reader cannot interpret a feature            | Reader/writer version mismatch                              | Verify format compatibility                          |
| Delta table read misses data                     | Invalid direct file access or broken table metadata         | Use the table-aware access path                      |
| Timestamp changes between engines                | Different logical timestamp interpretation                  | Enforce explicit temporal contracts                  |
| File count increases rapidly                     | Overly frequent small batch writes                          | Improve batching and table layout                    |

## **11.2 Anti-pattern — using CSV for repeated large analytical processing**

Suppose 10 TB of raw CSV must be queried every day.

If queries repeatedly require just a few columns, CSV can impose unnecessary parsing and transfer work.

A reasonable architecture could be:

```plaintext
Raw CSV source
    ↓
Validated one-time conversion
    ↓
Parquet / Delta analytical table
    ↓
Repeated analytical queries
```

Retain the original CSV where source fidelity or audit requirements justify it.

The converted analytical format serves a different purpose.

## **11.3 Anti-pattern — treating schema inference as a contract**

```python
df = spark.read.option(
    "inferSchema",
    "true"
).csv(path)
```

This can be convenient for exploration.

It is risky as the sole contract for recurring financial ingestion because the inferred interpretation can change when the input data distribution changes.

Prefer explicit types, controlled schema evolution and documented validation.

## **11.4 Anti-pattern — one extremely large gzip file**

A single 100 GB gzip-compressed CSV or JSONL file may reduce storage cost.

However, arbitrary splitting of its compressed byte stream is generally difficult without additional framing or indexing.

The result can limit useful input parallelism.

Compare:

```plaintext
One large gzip stream
       ↓
Restricted splitting opportunities
```

Versus:

```plaintext
Multiple appropriately sized files
       ↓
Independent input processing
```

Or a splittable analytical format:

```plaintext
Parquet file
    ├── Row group 1
    ├── Row group 2
    └── Row group 3
```

Do not create millions of tiny files as the alternative. Choose the physical layout using workload measurements.

## **11.5 Anti-pattern — confusing read projection with actual storage bytes**

A query returns two columns from a 50-column CSV.

This can reduce the amount of data materialized in memory without reducing physical input bytes by 96%.

In Parquet, physical projection can avoid many unrelated column chunks, but metadata, filter columns and buffering requirements still influence actual I/O.

Use storage and query metrics rather than calculating physical bytes from column count alone.

## **11.6 Anti-pattern — optimizing compression ratio alone**

The smallest format is not necessarily the best format.

Our observed benchmark:

| Format               | Size    | Full read |
| -------------------- | ------- | --------- |
| Parquet uncompressed | 8.78 MB | 14.66 ms  |
| ORC Zstd             | 0.93 MB | 25.07 ms  |

ORC had approximately:

\\[ 8.78/0.93\approx9.4 \\]

times less stored data, but a slower complete local materialized read.

For a remote, bandwidth-constrained storage workload, the smaller representation may deliver a different result.

Evaluate total cost:

\\[ C\_{\text{total}}= C\_{\text{storage}}+ C\_{\text{network}}+ C\_{\text{read CPU}}+ C\_{\text{write CPU}}+ C\_{\text{operational overhead}} \\]

Include compatibility and correctness as non-negotiable requirements before optimizing the cost function.

## **11.7 Anti-pattern — inspecting only file size**

When writing or converting analytical formats, verify:

- Record counts.
- Business keys and grain.
- Monetary totals by currency.
- Nullability and null counts.
- Logical types.
- Decimal precision and scale.
- Timestamp units and timezone semantics.
- Nested-field structure.
- Historical schema compatibility.
- Required metadata and statistics.

A successful file conversion does not automatically prove business correctness.

## **11.8 Production engineering checklist**

### **Banking file-format readiness checklist**

0/20

**Source and schema contracts**

File format and compression explicitly identified

Source schema validated

Business identifiers preserved

Null and missing-value semantics defined

Decimal and timestamp contracts documented

**Physical layout and performance**

File sizes monitored

Row-group or stripe layout inspected

Column projection verified

Predicate pruning investigated

Compression choices benchmarked against representative data

**Financial integrity**

Record grain consistently enforced

Round-trip monetary precision verified

Totals reconciled by currency

Nested-data fan-out controlled

Malformed records quarantined

**Production operations**

Reader and writer compatibility verified

Schema evolution tested with historical data

Source replay and retention supported

Sensitive metadata protected

Transactional tables accessed through table-aware readers

# **12. Key takeaways, official references and next lesson**

## **12.1 Lesson summary**

| Concept             | Essential understanding                                                |
| ------------------- | ---------------------------------------------------------------------- |
| Serialization       | Converts logical records into stored or transmitted bytes              |
| CSV                 | Delimited text, requiring explicit interpretation of fields            |
| JSON                | Flexible nested text representation                                    |
| Avro                | Schema-driven binary record serialization and schema resolution        |
| Parquet             | Columnar analytical format organized into row groups and column chunks |
| ORC                 | Columnar analytical format organized into stripes and streams          |
| Dictionary encoding | Represents repeated values using identifiers                           |
| Run-length encoding | Represents consecutive repeated values efficiently                     |
| Bit packing         | Reduces fixed-width value representation                               |
| Delta encoding      | Exploits small differences or related sequences                        |
| Compression         | Reduces encoded byte volume with CPU and I/O trade-offs                |
| Definition level    | Preserves which nested fields and values are present                   |
| Repetition level    | Preserves continuation and boundaries of repeated structures           |
| Statistics          | Help identify storage units that cannot satisfy predicates             |
| Projection          | Avoids materializing and, where possible, reading unnecessary columns  |
| Predicate pushdown  | Passes supported filtering conditions into the data-source layer       |
| Vectorization       | Processes batches rather than relying entirely on per-record dispatch  |
| Delta Lake          | Supplies transactional table metadata over analytical data files       |

## **12.2 Essential engineering mental model**

Business record

Transaction, account, customer or event

Logical schema

Names, types, nullability and nested structure

Physical encoding

Dictionary, RLE, bit packing and delta encoding

Compression

Snappy, Zstd, Gzip or supported alternatives

File format

Parquet row groups, column chunks and pages

Transactional table format

Delta Lake snapshot and transaction metadata

Persistent storage

ADLS, S3 or GCS objects

Execution engine

Spark, Photon or another compatible reader

Remember that these are conceptual engineering layers. A real reader or writer may combine several responsibilities internally.

## **12.3 Implementation evidence**

Actual benchmark records

# **200,000**

File / codec cases

# **7**

Smallest measured file

# **0.93 MB**

ORC Zstd

Fastest measured projected read

# **2.99 ms**

Uncompressed Parquet

All measured format round trips preserved the exact typed records and currency totals.

| Validation or experiment              | Status                                 |
| ------------------------------------- | -------------------------------------- |
| CSV serialization and reading         | Passed actual execution                |
| JSONL serialization and reading       | Passed actual execution                |
| Parquet uncompressed round trip       | Passed actual execution                |
| Parquet Snappy round trip             | Passed actual execution                |
| Parquet Zstd round trip               | Passed actual execution                |
| Parquet Gzip round trip               | Passed actual execution                |
| ORC Zstd round trip                   | Passed actual execution                |
| Exact full-table equality             | Passed                                 |
| Exact projected-column equality       | Passed                                 |
| Currency reconciliation               | Passed                                 |
| Parquet row-group metadata inspection | Passed                                 |
| Filtered-read validation              | Passed                                 |
| Avro benchmark                        | Not performed — dependency unavailable |
| Nested Parquet laboratory             | Guided implementation                  |
| Live SQL Server execution             | Not performed                          |
| Live Spark / Databricks execution     | Not performed                          |

The benchmark's synthetic data distribution, warm-cache conditions and writer choices limit its applicability to production workloads.

Use it to learn the mechanisms and methodology, not to establish a universal provider or file-format ranking.

## **12.4 Official references**

### **CSV and JSON**

1. [RFC 4180 — CSV format](https://www.rfc-editor.org/rfc/rfc4180?utm_source=chatgpt.com)
2. [RFC 8259 — JSON data interchange format](https://www.rfc-editor.org/rfc/rfc8259?utm_source=chatgpt.com)

### **Apache Avro**

3\. [Apache Avro specification](https://avro.apache.org/docs/1.11.4/specification/?utm_source=chatgpt.com)

Study the sections covering:

- Binary encoding.
- Logical types.
- Object container files.
- Schema resolution.

### **Apache Parquet**

4. [Parquet file format](https://parquet.apache.org/docs/file-format/?utm_source=chatgpt.com)
5. [Parquet concepts](https://parquet.apache.org/docs/concepts/?utm_source=chatgpt.com)
6. [Parquet column chunks](https://parquet.apache.org/docs/file-format/data-pages/columnchunks/?utm_source=chatgpt.com)
7. [Parquet data pages](https://parquet.apache.org/docs/file-format/data-pages/?utm_source=chatgpt.com)
8. [Parquet encodings](https://parquet.apache.org/docs/file-format/data-pages/encodings/?utm_source=chatgpt.com)
9. [Parquet nested encoding](https://parquet.apache.org/docs/file-format/nestedencoding/?utm_source=chatgpt.com)
10. [Parquet page indexes](https://parquet.apache.org/docs/file-format/pageindex/?utm_source=chatgpt.com)
11. [Parquet format specification repository](https://github.com/apache/parquet-format?utm_source=chatgpt.com)

### **Apache ORC**

12. [Apache ORC format specification](https://orc.apache.org/specification/?utm_source=chatgpt.com)
13. [ORC v1 specification](https://orc.apache.org/specification/ORCv1/?utm_source=chatgpt.com)
14. [ORC indexes](https://orc.apache.org/docs/indexes.html?utm_source=chatgpt.com)

### **Apache Arrow**

15. [PyArrow Parquet documentation](https://arrow.apache.org/docs/python/parquet/parquet.html?utm_source=chatgpt.com)
16. [PyArrow Parquet read_table API](https://arrow.apache.org/docs/python/generated/pyarrow.parquet.read_table.html?utm_source=chatgpt.com)
17. [PyArrow ORC documentation](https://arrow.apache.org/docs/python/orc.html?utm_source=chatgpt.com)
18. [PyArrow CSV documentation](https://arrow.apache.org/docs/python/csv.html?utm_source=chatgpt.com)
19. [PyArrow JSON documentation](https://arrow.apache.org/docs/python/json.html?utm_source=chatgpt.com)

### **Apache Spark**

20. [Spark Parquet data source](https://spark.apache.org/docs/latest/sql-data-sources-parquet.html?utm_source=chatgpt.com)
21. [Spark ORC data source](https://spark.apache.org/docs/latest/sql-data-sources-orc.html?utm_source=chatgpt.com)
22. [Spark Avro data source](https://spark.apache.org/docs/latest/sql-data-sources-avro.html?utm_source=chatgpt.com)
23. [Spark CSV data source](https://spark.apache.org/docs/latest/sql-data-sources-csv.html?utm_source=chatgpt.com)
24. [Spark JSON data source](https://spark.apache.org/docs/latest/sql-data-sources-json.html?utm_source=chatgpt.com)
25. [Spark configuration reference](https://spark.apache.org/docs/latest/configuration.html?utm_source=chatgpt.com)

### **SQL Server and Databricks**

26. [SQL Server index architecture and design guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-index-design-guide?utm_source=chatgpt.com)
27. [SQL Server columnstore query performance](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/columnstore-indexes-query-performance?utm_source=chatgpt.com)
28. [SQL Server columnstore row-group metadata](https://learn.microsoft.com/en-us/sql/relational-databases/system-catalog-views/sys-column-store-row-groups-transact-sql?utm_source=chatgpt.com)
29. [Delta Lake transaction protocol](https://github.com/delta-io/delta/blob/master/PROTOCOL.md?utm_source=chatgpt.com)
30. [Databricks Data Engineer Associate certification](https://www.databricks.com/learn/certification/data-engineer-associate?utm_source=chatgpt.com)

Use the documentation matching your installed library and Databricks runtime when implementing specific features.

## **12.5 Roadmap progress**

## **Databricks Data Engineering Master Roadmap v2.0**

Phase 01

Master roadmap

# **5 / 80**

Phase 01

# **5 / 6**

6.25% of total lessons delivered · 83.3% of Phase 01 delivered

**Lesson 01 — Introduction to Data Engineering & the Modern Data Ecosystem**

Delivered

**Lesson 02 — OLTP, OLAP, Batch & Streaming Processing**

Delivered

**Lesson 03 — Databases, Data Warehouses, Data Lakes & Lakehouses**

Delivered

**Lesson 04 — Cloud Object Storage Architecture: ADLS, S3 & GCS**

Delivered

**Lesson 05 — Data File Formats: CSV, JSON, Avro, Parquet & ORC Internals**

Delivered

**Lesson 06 — ETL, ELT, CDC, Incremental Processing & Pipeline Fundamentals**

Next lesson

**Milestone M01 — Source Data Foundations**

Target: Lesson 06

# **Next lesson — Lesson 06**

## **ETL, ELT, CDC, Incremental Processing & Pipeline Fundamentals**

This is the final lesson in Phase 01.

Now that we understand data sources, OLTP and OLAP workloads, analytical architectures, object storage and physical file formats, we are ready to investigate how reliable data pipelines move and transform information.

### **Upcoming technical topics**

- ETL and ELT architectures.
- Full extraction and incremental extraction.
- SQL Server transaction log-based CDC.
- Change Tracking versus CDC.
- LSN and source transaction ordering.
- High-water marks.
- Initial snapshots and ongoing replication.
- Incremental query extraction.
- Insert, update and delete propagation.
- Idempotency.
- Deduplication.
- Retry and replay mechanisms.
- Late-arriving and out-of-order events.
- Exactly-once processing semantics and limitations.
- Pipeline state and checkpointing.
- Source-to-target mappings.
- Data contracts and schema evolution.
- Backfills and reconciliation.
- Data freshness and pipeline observability.
- SQL Server and Databricks integration.
- Enterprise banking CDC scenarios.
- Actual local pipeline implementations and testing.
- Completion of Milestone M01.

### **Reusable lesson-generation prompt**

Start Lesson 06 — ETL, ELT, CDC, Incremental Processing & Pipeline Fundamentals. Follow our Databricks Data Engineering Master Roadmap v2.0 and established 12-section learning standard. Teach me in full technical detail, including ETL and ELT architecture, SQL Server CDC internals, transaction logs, LSN ordering, initial snapshots, incremental loading, watermarks, change tracking, inserts, updates, deletes, idempotency, deduplication, checkpoints, replay, exactly-once semantics, schema evolution, Spark and Databricks integration, internal diagrams, worked calculations, enterprise banking scenarios, actual Python pipeline implementations, regression testing, reconciliation and official references. Complete Milestone M01. No knowledge assessment.

&#x20;Copy promptStart Lesson 06&#x20;

**Lesson 05 complete.**

The most important engineering principle from this lesson is that analytical performance begins long before Spark executes a query. The **physical representation, encoding, compression, ordering and metadata of the stored data** determine how much unnecessary work the execution engine can avoid.
