# **Lesson 03 — Databases, Data Warehouses, Data Lakes & Lakehouses**

Phase 01 — Data Engineering Fundamentals

Lesson 03 / 80

Master Roadmap v2.0

| Learning information    | Details                                                                 |
| ----------------------- | ----------------------------------------------------------------------- |
| Difficulty              | Foundational to advanced engineering                                    |
| Prerequisites           | Lessons 01–02, basic SQL and relational database concepts               |
| Estimated study time    | 6–8 hours, including laboratories                                       |
| Primary technologies    | SQL Server, Apache Spark, Databricks, Delta Lake                        |
| Additional technologies | Apache Iceberg, Apache Hudi, Azure Synapse, Microsoft Fabric, Snowflake |
| Certification relevance | Databricks platform and Lakehouse fundamentals                          |
| Capstone project        | Unified Banking Lakehouse                                               |
| Knowledge assessment    | None                                                                    |

In Lesson 01, we learned the purpose of data engineering and the modern data ecosystem.

In Lesson 02, we examined OLTP, OLAP, batch processing and stream processing, including their internal execution mechanisms.

In Lesson 03, we will investigate **where data is stored, how storage architectures work internally, how analytical data is modeled, and why Databricks adopted the lakehouse architecture.**

This lesson is particularly important because understanding Databricks without understanding databases, data warehouses and data lakes often results in knowing how to use the platform without knowing why it was designed that way.

# **1. Learning objectives, prerequisites and certification relevance**

## **1.1 Learning objectives**

By the end of this lesson, you should understand the engineering principles behind:

### **Traditional database systems**

- Relational databases and database management systems.
- Physical row-oriented storage.
- Database pages, extents, indexes and buffer pools.
- Transaction logs and ACID guarantees.
- Transactional and analytical workload isolation.

### **Data warehouses**

- Massively parallel processing (MPP).
- Column-oriented storage.
- Compression, dictionary encoding and segment elimination.
- Enterprise data warehouses and data marts.
- Inmon's top-down architecture.
- Kimball's dimensional modeling architecture.
- Fact tables, dimension tables and business grain.
- Star schemas and snowflake schemas.
- Slowly changing dimensions.

### **Data lakes**

- Cloud object storage.
- Open file formats, including Parquet, ORC, Avro and JSON.
- Schema-on-read and schema-on-write.
- Data lake limitations.
- Metadata management and data governance.

### **Lakehouses**

- Separation of storage and compute.
- Transactional table formats.
- Delta Lake transaction log architecture.
- Apache Iceberg metadata architecture.
- Apache Hudi timeline and file group architecture.
- Snapshot isolation, schema evolution and time travel.
- Databricks Lakehouse architecture.
- Unity Catalog, Spark, Photon and Databricks SQL.

### **Enterprise architecture**

- Choosing appropriate storage systems for different workloads.
- Integrating SQL Server with Databricks.
- Designing a banking data platform.
- Maintaining financial correctness and historical consistency.

## **1.2 Prerequisite knowledge**

This lesson builds upon the following concepts.

| Previous knowledge    | Application in this lesson                     |
| --------------------- | ---------------------------------------------- |
| OLTP                  | Understanding operational databases            |
| OLAP                  | Understanding analytical warehouses            |
| ACID                  | Understanding transactional table formats      |
| Batch processing      | Loading analytical datasets                    |
| Stream processing     | Continuous ingestion into lakehouse tables     |
| Distributed computing | MPP warehouses and Spark execution             |
| SQL joins             | Dimensional modeling                           |
| Database indexes      | Comparing indexed access with analytical scans |

Given your previous SQL Server and database internals studies, we will use SQL Server as a technical reference point throughout the lesson.

## **1.3 Certification relevance**

The primary roadmap classification is **FND — Engineering Fundamentals**, supporting Domain 1, Databricks platform knowledge.

The lesson also establishes prerequisites for later learning involving:

- Delta Lake operations.
- Data ingestion.
- Spark transformations.
- Medallion architecture.
- Data governance.
- Performance optimization.
- Production data pipelines.

We will prioritize engineering knowledge over examination memorization.

# **2. Fundamental concepts and terminology**

## **2.1 Four major data storage architectures**

## **Database**

Operational transactions and application state.

Example: SQL Server core banking system

## **Data warehouse**

Integrated, structured analytical data.

Example: Snowflake or Azure Synapse

## **Data lake**

Flexible storage of files and diverse datasets.

Example: Azure Data Lake Storage

## **Lakehouse**

Data lake storage combined with transactional tables and analytical processing.

Example: Databricks with Delta Lake

These architectures are not necessarily competitors. A mature enterprise frequently uses several of them together.

## **2.2 Essential terminology**

| Term                            | Definition                                                                                             |
| ------------------------------- | ------------------------------------------------------------------------------------------------------ |
| Database                        | An organized collection of data                                                                        |
| DBMS                            | Software responsible for storing, retrieving and managing database data                                |
| RDBMS                           | A DBMS based primarily on the relational model                                                         |
| Data warehouse                  | An integrated analytical data system designed for reporting and decision-making                        |
| Enterprise data warehouse (EDW) | An organization-wide integrated analytical warehouse                                                   |
| Data mart                       | An analytical dataset focused on a particular business process or department                           |
| Data lake                       | A repository that stores datasets in diverse file formats, often on object storage                     |
| Lakehouse                       | An architecture combining data lake storage with reliable table management and analytical capabilities |
| File format                     | Defines how data is physically encoded inside a file                                                   |
| Table format                    | Defines how a collection of data files and metadata represents a logical table                         |
| Storage engine                  | The component responsible for physically reading and writing data                                      |
| Query engine                    | The component responsible for planning and executing queries                                           |
| Catalog                         | A system containing object definitions, metadata and potentially governance controls                   |
| Metadata                        | Information describing data, such as its schema, file locations, statistics and ownership              |
| Snapshot                        | A consistent logical representation of a dataset at a particular version                               |
| Data lineage                    | The relationship between source data, transformations and derived datasets                             |

## **2.3 The distinction between file formats, table formats and platforms**

This distinction is fundamental to Databricks.

**Platform**

Databricks · Microsoft Fabric · Other analytical platforms

**Compute and query engines**

Apache Spark · Photon · Trino · Flink

**Transactional table formats**

Delta Lake · Apache Iceberg · Apache Hudi

**Physical file formats**

Parquet · ORC · Avro · CSV · JSON

**Physical storage**

Azure Data Lake Storage · Amazon S3 · Google Cloud Storage

For example, a Delta table may consist of:

- Parquet data files.
- Delta transaction log files.
- Metadata checkpoints.
- Optional auxiliary metadata or deletion-vector files.
- A catalog entry.
- Data stored in cloud object storage.
- Queries executed by Spark or another compatible engine.

Therefore:

> Apache Parquet is not a database, Delta Lake is not a query engine, and Apache Spark is not a permanent storage system.

Databricks integrates these components into a broader platform.

# **3. Problem statement — Why different storage architectures exist**

## **3.1 A traditional banking database**

Imagine a bank operating a SQL Server database with the following workloads.

| Workload                  | Requirement                                       |
| ------------------------- | ------------------------------------------------- |
| ATM withdrawals           | Millisecond-level transaction processing          |
| Fund transfers            | Atomic debit and credit operations                |
| Account inquiries         | Fast indexed lookups                              |
| Monthly financial reports | Aggregating millions of transactions              |
| Fraud detection           | Processing transaction events continuously        |
| Customer analytics        | Joining years of historical data                  |
| Risk modeling             | Large-scale data science workloads                |
| Audit investigation       | Retrieving historical records and source evidence |

Initially, all these workloads might access the same database.

### **What can go wrong?**

A large analytical query can cause:

1. High CPU utilization.
2. Buffer pool pressure.
3. Storage bandwidth saturation.
4. Memory grant contention.
5. Sort and hash spills.
6. Increased transaction latency.
7. Blocking under certain isolation configurations.
8. Increased temporary storage usage.
9. Cache pollution from large scans.

Read replicas, columnstore indexes and workload management can mitigate some of these problems. Nevertheless, large analytical workloads often justify separate infrastructure.

## **3.2 Evolution of analytical architecture**

1. **Operational databases**

   Applications need reliable transactions and efficient access to current records.
2. **Enterprise data warehouses**

   Organizations need integrated historical data without interfering with transactional systems.
3. **Data lakes**

   Organizations need economical storage for massive volumes of structured, semi-structured and unstructured data.
4. **Lake + warehouse architectures**

   Raw and data science workloads use the lake; curated BI workloads use the warehouse.
5. **Lakehouses**

   Reliable table metadata and transactional semantics are introduced over lake storage, enabling multiple analytical workloads to operate on shared datasets.

This is an evolution of architectural patterns, not a rule that newer technologies always replace older ones.

For example, adopting Databricks does not eliminate the need for a transactional banking database.

## **3.3 The duplicated-data problem**

A conventional lake-and-warehouse design may look like this:

\#chatgpt-mermaid-\_r_51s\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_51s\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_51s\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_51s\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_51s\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_51s\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_51s\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_51s\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_51s\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_51s\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_51s\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_51s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_51s\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_51s\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_51s\_ p{margin:0;}#chatgpt-mermaid-\_r_51s\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_51s\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_51s\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_51s\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_51s\_ .label text,#chatgpt-mermaid-\_r_51s\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_51s\_ .node rect,#chatgpt-mermaid-\_r_51s\_ .node circle,#chatgpt-mermaid-\_r_51s\_ .node ellipse,#chatgpt-mermaid-\_r_51s\_ .node polygon,#chatgpt-mermaid-\_r_51s\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_51s\_ .rough-node .label text,#chatgpt-mermaid-\_r_51s\_ .node .label text,#chatgpt-mermaid-\_r_51s\_ .image-shape .label,#chatgpt-mermaid-\_r_51s\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_51s\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_51s\_ .rough-node .label,#chatgpt-mermaid-\_r_51s\_ .node .label,#chatgpt-mermaid-\_r_51s\_ .image-shape .label,#chatgpt-mermaid-\_r_51s\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_51s\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_51s\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_51s\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_51s\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_51s\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_51s\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_51s\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_51s\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_51s\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_51s\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_51s\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_51s\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_51s\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_51s\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_51s\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_51s\_ .icon-shape,#chatgpt-mermaid-\_r_51s\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_51s\_ .icon-shape p,#chatgpt-mermaid-\_r_51s\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_51s\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_51s\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_51s\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_51s\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_51s\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_51s\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_51s\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_51s\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_51s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_51s\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_51s\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_51s\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_51s\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_51s\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_51s\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_51s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_51s\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_51s\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_51s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_51s\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_51s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_51s\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_51s\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_51s\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_51s\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_51s\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_51s\_ .node rect,#chatgpt-mermaid-\_r_51s\_ .node circle,#chatgpt-mermaid-\_r_51s\_ .node ellipse,#chatgpt-mermaid-\_r_51s\_ .node polygon,#chatgpt-mermaid-\_r_51s\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_51s\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_51s\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_51s\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_51s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_51s\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL Server core bankingIngestionRaw data lakeTransformationCurated lake filesWarehouse loadingEnterprise data warehouseBI dashboardsData science

Possible problems:

- Multiple copies of the same data.
- Multiple ingestion and transformation systems.
- Inconsistent schemas.
- Different refresh times between the lake and warehouse.
- Duplicate access-control policies.
- Difficult lineage tracking.
- Reconciliation overhead.
- Additional storage and compute costs.

A lakehouse attempts to reduce unnecessary copies and disconnected processing systems.

It does not eliminate legitimate copies required for disaster recovery, data retention, isolation, performance, historical versions or downstream serving.

# **4. Architecture and internal mechanisms**

# **4.1 Traditional relational database internals**

Let us begin with SQL Server.

\#chatgpt-mermaid-\_r_51t\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_51t\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_51t\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_51t\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_51t\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_51t\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_51t\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_51t\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_51t\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_51t\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_51t\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_51t\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_51t\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_51t\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_51t\_ p{margin:0;}#chatgpt-mermaid-\_r_51t\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_51t\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_51t\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_51t\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_51t\_ .label text,#chatgpt-mermaid-\_r_51t\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_51t\_ .node rect,#chatgpt-mermaid-\_r_51t\_ .node circle,#chatgpt-mermaid-\_r_51t\_ .node ellipse,#chatgpt-mermaid-\_r_51t\_ .node polygon,#chatgpt-mermaid-\_r_51t\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_51t\_ .rough-node .label text,#chatgpt-mermaid-\_r_51t\_ .node .label text,#chatgpt-mermaid-\_r_51t\_ .image-shape .label,#chatgpt-mermaid-\_r_51t\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_51t\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_51t\_ .rough-node .label,#chatgpt-mermaid-\_r_51t\_ .node .label,#chatgpt-mermaid-\_r_51t\_ .image-shape .label,#chatgpt-mermaid-\_r_51t\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_51t\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_51t\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_51t\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_51t\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_51t\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_51t\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_51t\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_51t\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_51t\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_51t\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_51t\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_51t\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_51t\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_51t\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_51t\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_51t\_ .icon-shape,#chatgpt-mermaid-\_r_51t\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_51t\_ .icon-shape p,#chatgpt-mermaid-\_r_51t\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_51t\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_51t\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_51t\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_51t\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_51t\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_51t\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_51t\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_51t\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_51t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_51t\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_51t\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_51t\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_51t\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_51t\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_51t\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_51t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_51t\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_51t\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_51t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_51t\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_51t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_51t\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_51t\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_51t\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_51t\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_51t\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_51t\_ .node rect,#chatgpt-mermaid-\_r_51t\_ .node circle,#chatgpt-mermaid-\_r_51t\_ .node ellipse,#chatgpt-mermaid-\_r_51t\_ .node polygon,#chatgpt-mermaid-\_r_51t\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_51t\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_51t\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_51t\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_51t\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_51t\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application / SQL clientSQL parser and binderQuery optimizerExecution engineAccess methodsBuffer poolData files MDF / NDFTransaction managerLog managerTransaction log LDF

## **4.1.1 Logical and physical organization**

A relational table is logically represented as rows and columns.

```sql
CREATE TABLE dbo.Transactions
(
    transaction_id BIGINT PRIMARY KEY,
    account_id     BIGINT NOT NULL,
    amount         DECIMAL(20,4) NOT NULL,
    currency       CHAR(3) NOT NULL,
    direction      VARCHAR(6) NOT NULL,
    posted_at      DATETIME2 NOT NULL
);
```

Physically, a traditional SQL Server rowstore organizes records into pages.

```plaintext
Database
 ├── Data file
 │    ├── Extent
 │    │    ├── Page
 │    │    ├── Page
 │    │    └── ...
 │    └── Extent
 └── Transaction log file
```

SQL Server data pages are 8 KiB, and an extent comprises eight pages.

A simplified data page contains:

- Page header.
- Record storage area.
- Free space.
- Slot array identifying record offsets.

## **4.1.2 B+ tree indexes**

An operational database is optimized to retrieve a small number of records efficiently.

```sql
SELECT *
FROM dbo.Transactions
WHERE transaction_id = 100001;
```

A B+ tree index may allow the database to navigate directly to the relevant record.

The key benefit is avoiding a complete table scan.

Depending on its structure and cache state, an indexed lookup may require only a few page accesses.

## **4.1.3 Buffer pool**

Disk and persistent storage are considerably slower than CPU cache and main memory.

A database caches pages in its buffer pool.

```plaintext
Query requests page
        │
        ▼
Is page in buffer pool?
   ├── Yes → Read cached page
   └── No  → Read storage → Cache page
```

The buffer manager controls:

- Page residency.
- Dirty pages.
- Eviction.
- Pinning and synchronization.
- Read-ahead.
- Background writing.

Spark and Databricks also use caching, but their execution memory and file caching should not be confused with the SQL Server buffer pool's management of transactional database pages.

## **4.1.4 Write-ahead logging**

Consider transferring SGD 500 from account A to account B.

```sql
BEGIN TRANSACTION;

UPDATE dbo.Accounts
SET balance = balance - 500
WHERE account_id = 1;

UPDATE dbo.Accounts
SET balance = balance + 500
WHERE account_id = 2;

COMMIT TRANSACTION;
```

This example illustrates atomicity only. A real transfer implementation must additionally handle available funds, concurrency, business validation, authorization, idempotency, balanced ledger entries and error handling.

Under ordinary fully durable SQL Server transaction settings, the relevant log records are hardened before a successful commit is acknowledged, even though modified data pages may reach the data files later.

This enables database recovery after a crash.

```plaintext
Modify account A
Modify account B
        │
        ▼
Generate log records
        │
        ▼
Harden transaction log
        │
        ▼
Acknowledge commit
        │
        ▼
Flush modified data pages later
```

You will see an important architectural difference when we examine Delta Lake.

- SQL Server uses its transaction log in conjunction with database page changes and recovery.
- Delta Lake records table changes primarily through file-level metadata actions and committed table versions.

The names are similar, but the mechanisms are different.

# **4.2 Data warehouse internals**

A warehouse is optimized primarily for reading, joining and aggregating large datasets.

Suppose a bank stores five years of transactions and executes:

```sql
SELECT
    currency,
    COUNT(*) AS transaction_count,
    SUM(amount) AS total_amount
FROM transactions
WHERE posted_date >= '2026-01-01'
GROUP BY currency;
```

The query primarily requires three columns:

- `currency`
- `amount`
- `posted_date`

It does not need every customer attribute, account attribute or application metadata field.

This makes column-oriented storage particularly useful.

## **4.2.1 Row-oriented vs column-oriented storage**

Consider five transactions.

### **Row-oriented layout**

Each record's values are physically grouped together.

T001

SGD

100.00

POSTED

T002

SGD

200.00

POSTED

T003

SGD

300.00

POSTED

T004

SGD

400.00

POSTED

### **Column-oriented layout**

Values from the same column are stored together within a storage unit.

ID

T001

T002

T003

T004

Currency

SGD

SGD

SGD

SGD

Amount

100.00

200.00

300.00

400.00

Status

POSTED

POSTED

POSTED

POSTED

For an aggregation over `amount`, the column-oriented engine can read the relevant column without reading all the other fields.

Modern columnstores normally divide data into row groups or equivalent storage units rather than maintaining one giant file per column.

## **4.2.2 Why column storage compresses well**

Consider this currency column:

```plaintext
SGD, SGD, SGD, SGD, USD, USD, SGD, EUR
```

Dictionary encoding can logically represent it as:

```plaintext
Dictionary:
    0 → SGD
    1 → USD
    2 → EUR

Encoded values:
    0, 0, 0, 0, 1, 1, 0, 2
```

Further compression may use:

- Run-length encoding.
- Bit packing.
- Delta encoding.
- Dictionary encoding.
- General-purpose compression codecs.

The exact encoding selected depends on the engine, file format, data type and value distribution.

Benefits include reduced I/O, efficient memory utilization and better CPU cache locality.

There is a trade-off: compressed columnar structures often require more work for frequent updates to individual records.

## **4.2.3 SQL Server columnstore architecture**

SQL Server itself supports column-oriented analytics through clustered and nonclustered columnstore indexes.

\#chatgpt-mermaid-\_r_54v\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_54v\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_54v\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_54v\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_54v\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_54v\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_54v\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_54v\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_54v\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_54v\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_54v\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_54v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_54v\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_54v\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_54v\_ p{margin:0;}#chatgpt-mermaid-\_r_54v\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_54v\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_54v\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_54v\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_54v\_ .label text,#chatgpt-mermaid-\_r_54v\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_54v\_ .node rect,#chatgpt-mermaid-\_r_54v\_ .node circle,#chatgpt-mermaid-\_r_54v\_ .node ellipse,#chatgpt-mermaid-\_r_54v\_ .node polygon,#chatgpt-mermaid-\_r_54v\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_54v\_ .rough-node .label text,#chatgpt-mermaid-\_r_54v\_ .node .label text,#chatgpt-mermaid-\_r_54v\_ .image-shape .label,#chatgpt-mermaid-\_r_54v\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_54v\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_54v\_ .rough-node .label,#chatgpt-mermaid-\_r_54v\_ .node .label,#chatgpt-mermaid-\_r_54v\_ .image-shape .label,#chatgpt-mermaid-\_r_54v\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_54v\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_54v\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_54v\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_54v\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_54v\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_54v\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_54v\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_54v\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_54v\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_54v\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_54v\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_54v\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_54v\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_54v\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_54v\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_54v\_ .icon-shape,#chatgpt-mermaid-\_r_54v\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_54v\_ .icon-shape p,#chatgpt-mermaid-\_r_54v\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_54v\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_54v\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_54v\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_54v\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_54v\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_54v\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_54v\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_54v\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_54v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_54v\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_54v\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_54v\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_54v\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_54v\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_54v\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_54v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_54v\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_54v\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_54v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_54v\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_54v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_54v\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_54v\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_54v\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_54v\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_54v\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_54v\_ .node rect,#chatgpt-mermaid-\_r_54v\_ .node circle,#chatgpt-mermaid-\_r_54v\_ .node ellipse,#chatgpt-mermaid-\_r_54v\_ .node polygon,#chatgpt-mermaid-\_r_54v\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_54v\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_54v\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_54v\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_54v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_54v\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incoming rowsDirect compressed loadingwhen eligibleDeltastore rowgroupsTuple mover / compressionCompressed rowgroupsColumn segmentsMetadata and deletiontrackingBatch-mode analyticalexecution

Compressed rowgroups normally contain up to 1,048,576 rows. Smaller groups can result from loading patterns, memory pressure or other implementation conditions.

SQL Server combines compressed column segments with row-oriented staging structures to balance ingestion and analytical access.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Example:

```sql
CREATE CLUSTERED COLUMNSTORE INDEX
    CCI_FactTransaction
ON dbo.FactTransaction;
```

Creating a columnstore index does not, by itself, turn SQL Server into a distributed lakehouse.

## **4.2.4 Massively parallel processing**

Large data warehouses frequently employ MPP architectures.

MPP distributes work across multiple compute nodes that cooperate on a query.

A typical distributed aggregation proceeds as follows:

1. The coordinator builds a distributed execution plan.
2. Workers scan their assigned data.
3. Workers filter and process records.
4. Each worker performs local aggregation.
5. Intermediate results are exchanged when needed.
6. Final results are combined and returned.

For example:

| Worker    | Transaction count | Signed amount, SGD |
| --------- | ----------------- | ------------------ |
| Worker 1  | 250,000           | 1,200,000          |
| Worker 2  | 250,000           | 1,100,000          |
| Worker 3  | 250,000           | 1,300,000          |
| Worker 4  | 250,000           | 1,400,000          |
| **Total** | **1,000,000**     | **5,000,000**      |

This is analogous to partial and final aggregate operators in Apache Spark.

## **4.2.5 Distribution strategies**

Azure Synapse dedicated SQL pools provide a useful real-world example of distributed warehouse design.

| Strategy          | Internal behavior                                       | Suitable use                    |
| ----------------- | ------------------------------------------------------- | ------------------------------- |
| Hash distribution | Hash a chosen column to assign rows                     | Large facts and colocated joins |
| Round robin       | Spread rows across distributions without a business key | Staging and ingestion           |
| Replication       | Maintain a copy of a small table at compute nodes       | Small shared dimensions         |

A dedicated SQL pool divides distributed tables across 60 logical distributions, with their compute placement varying by provisioned capacity.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Conceptually, hash distribution can be represented as:

\\[ d(k)=h(k)\bmod N \\]

Where:

- \\(k\\) is the distribution key.
- \\(h(k)\\) is a hash function.
- \\(N\\) is the number of distributions.

Choosing a poor key can cause skew. For example, distributing transactions by currency may place a disproportionate volume of SGD transactions into a small number of distributions.

## **4.2.6 Worked calculation — storage projection and pruning**

Assume the following simplified analytical dataset:

- 1 billion records.
- 40 columns.
- Average logical width: 8 bytes per column.
- Query requires 5 columns.
- Illustrative columnar compression ratio: 4:1.
- Effective pruning excludes 75% of the data.

Uncompressed logical table size:

\\[ 10^9\times40\times8=320\text{ GB} \\]

Projected columns:

\\[ 10^9\times5\times8=40\text{ GB} \\]

After illustrative compression:

\\[ 40/4=10\text{ GB} \\]

After pruning:

\\[ 10\times0.25=2.5\text{ GB} \\]

### **Estimated data read at each optimization stage**

Illustrative calculation — not a measured benchmark.

Full logical row data

320 GB

Column projection

40 GB

Compression

10 GB

Pruning

2.5 GB

# **128×**

Less data than the assumed full, uncompressed scan.

Real-world performance depends on the distribution of data, codecs, physical layout, metadata availability, query predicates, cache effects and network overhead.

A rowstore index might also avoid reading much of the original table.

The calculation illustrates why columnar data, projection and pruning are important to modern analytics.

# **4.3 Data lake internals**

Unlike traditional database storage, a data lake usually relies on distributed file storage or cloud object storage.

For our Azure banking architecture, the storage layer will be Azure Data Lake Storage Gen2 (ADLS).

Other common services include Amazon S3 and Google Cloud Storage.

## **4.3.1 Logical directory organization**

```plaintext
banking-data-lake/
│
├── raw/
│   ├── customers/
│   ├── accounts/
│   ├── transactions/
│   │   ├── year=2026/
│   │   │   └── month=12/
│   │   │       ├── day=25/
│   │   │       │   └── transactions-001.json
│   │   │       └── day=26/
│   │   │           └── transactions-002.json
│   ├── branches/
│   ├── products/
│   └── exchange_rates/
│
├── validated/
├── curated/
├── archive/
└── quarantine/
```

A data lake can store:

- Relational extracts.
- JSON messages.
- Parquet files.
- Application logs.
- Payment events.
- Documents.
- Images.
- Model input data.
- Historical snapshots.

Object storage does not operate like a traditional SQL Server database file.

Operations typically involve creating, reading, listing and deleting objects, with storage-specific support for namespaces, conditional writes and other capabilities.

## **4.3.2 File formats**

| Format  | Physical orientation     | Schema                        | Typical application      |
| ------- | ------------------------ | ----------------------------- | ------------------------ |
| CSV     | Row-like text            | Usually external or implicit  | Simple data exchange     |
| JSON    | Record/document oriented | Flexible                      | APIs and event ingestion |
| Avro    | Row-oriented binary      | Embedded or associated schema | Event serialization      |
| Parquet | Column-oriented          | Embedded schema               | Large-scale analytics    |
| ORC     | Column-oriented          | Embedded schema               | Analytical processing    |

For Databricks analytical storage, Parquet is especially important because Delta Lake uses it for its main data files.

## **4.3.3 Apache Parquet internals**

### **Example: transactions.parquet**

File magic bytes — PAR1

**Row group 1**

Account ID

Page 1

Page 2

Page 3

Currency

Page 1

Page 2

Page 3

Amount

Page 1

Page 2

Page 3

Posted time

Page 1

Page 2

Page 3

**Row group 2**

Account ID

Page 1

Page 2

Page 3

Currency

Page 1

Page 2

Page 3

Amount

Page 1

Page 2

Page 3

Posted time

Page 1

Page 2

Page 3

**File footer and metadata**

Schema · row groups · column locations · encoding · statistics

Footer length and PAR1

The hierarchy is:

```plaintext
Parquet file
    └── Row group
          └── Column chunk
                └── Page
```

A row group contains a horizontal subset of the table's records. Within that group, each column has its own column chunk. These chunks contain encoded and potentially compressed pages.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://parquet.apache.org\&sz=32)

Parquet



When Spark reads Parquet, it can exploit:

- Column projection.
- Predicate pushdown.
- Row-group statistics.
- Optional page indexes.
- Vectorized decoding.
- Parallel file reads.

However, Parquet alone does not provide an authoritative transaction history for a collection of files.

## **4.3.4 Schema-on-read and schema-on-write**

### **Schema-on-write**

Data is required to conform to a defined schema during writes.

```sql
CREATE TABLE transactions
(
    transaction_id BIGINT NOT NULL,
    amount DECIMAL(20,4) NOT NULL,
    currency CHAR(3) NOT NULL
);
```

Invalid records may be rejected or transformed before insertion.

### **Schema-on-read**

Data is retained in a relatively flexible representation and interpreted when consumed.

```python
df = spark.read.json("/raw/transactions/")
```

Spark might infer a schema or use an explicitly supplied one.

| Property                 | Schema-on-write          | Schema-on-read                                    |
| ------------------------ | ------------------------ | ------------------------------------------------- |
| Primary validation point | Write time               | Read or processing time                           |
| Ingestion flexibility    | More controlled          | Often greater                                     |
| Consumer consistency     | Easier to standardize    | Requires explicit contracts                       |
| Common use               | Curated tables           | Landing and exploration                           |
| Typical risk             | Rejected or delayed data | Unexpected types and inconsistent interpretations |

The distinction is not absolute.

Parquet files contain schemas. Data lakes can enforce ingestion contracts. Lakehouse tables can use schema validation while also retaining flexible raw data.

For banking, our design will use:

- Flexible but traceable Bronze ingestion.
- Strict validation and conformance in Silver.
- Explicit analytical schemas in Gold.

## **4.3.5 The atomic update problem**

Suppose an ordinary Parquet dataset has three files.

```plaintext
transactions/
    file-a.parquet
    file-b.parquet
    file-c.parquet
```

A job updates existing records by replacing `file-b.parquet`.

```plaintext
Step 1: Read file-b
Step 2: Write file-d containing updated values
Step 3: Delete file-b
```

What happens if the job crashes between steps 2 and 3?

The directory may contain both the old and replacement records.

Another query might observe duplicate transactions.

Alternatively, deleting the original file first could expose temporary missing data.

Even when individual object operations are strongly consistent, that does not automatically provide an atomic transaction covering multiple objects.

We therefore need metadata that defines which files belong to the committed table.

# **4.4 Lakehouse architecture**

A lakehouse introduces reliable table management over scalable storage while enabling analytical processing, engineering and machine learning.

The diagram represents conceptual responsibilities. Not every engine communicates with storage through exactly the same path.

In Databricks, the major architectural components include Spark compute, Delta tables and centralized data governance through Unity Catalog.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **4.4.1 What a transactional table layer provides**

A table format makes a collection of files behave as a logical table.

Depending on the format, specification version and engine implementation, it may provide:

- Atomic commits.
- Consistent snapshots.
- Concurrent writer coordination.
- Schema management.
- Schema evolution.
- Historical versions.
- File-level statistics.
- Update and delete semantics.
- Incremental processing.
- File compaction.
- Metadata-based query planning.

A lakehouse is more than installing a table-format library. A production architecture must also provide compute, governance, ingestion, monitoring, lifecycle management and business data models.

# **5. Detailed technical explanation**

# **5.1 Data warehousing architecture — Inmon vs Kimball**

Two influential approaches to enterprise analytical data modeling are associated with Bill Inmon and Ralph Kimball.

Their differences are primarily about how analytical data is integrated, organized and delivered to consumers.

## **5.1.1 Inmon architecture — top-down**

The traditional Inmon approach builds an integrated enterprise data warehouse first.

Data marts are subsequently created from the integrated warehouse.

\#chatgpt-mermaid-\_r_5a0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5a0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5a0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5a0\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5a0\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5a0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5a0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5a0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5a0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5a0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5a0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5a0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5a0\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5a0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5a0\_ p{margin:0;}#chatgpt-mermaid-\_r_5a0\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5a0\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5a0\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5a0\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5a0\_ .label text,#chatgpt-mermaid-\_r_5a0\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5a0\_ .node rect,#chatgpt-mermaid-\_r_5a0\_ .node circle,#chatgpt-mermaid-\_r_5a0\_ .node ellipse,#chatgpt-mermaid-\_r_5a0\_ .node polygon,#chatgpt-mermaid-\_r_5a0\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5a0\_ .rough-node .label text,#chatgpt-mermaid-\_r_5a0\_ .node .label text,#chatgpt-mermaid-\_r_5a0\_ .image-shape .label,#chatgpt-mermaid-\_r_5a0\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5a0\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5a0\_ .rough-node .label,#chatgpt-mermaid-\_r_5a0\_ .node .label,#chatgpt-mermaid-\_r_5a0\_ .image-shape .label,#chatgpt-mermaid-\_r_5a0\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5a0\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5a0\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5a0\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5a0\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5a0\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5a0\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5a0\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5a0\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5a0\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5a0\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5a0\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5a0\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5a0\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5a0\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5a0\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5a0\_ .icon-shape,#chatgpt-mermaid-\_r_5a0\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5a0\_ .icon-shape p,#chatgpt-mermaid-\_r_5a0\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5a0\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5a0\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5a0\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5a0\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5a0\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5a0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5a0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5a0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5a0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5a0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5a0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5a0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5a0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5a0\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5a0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5a0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5a0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5a0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5a0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5a0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5a0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5a0\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5a0\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5a0\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5a0\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5a0\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5a0\_ .node rect,#chatgpt-mermaid-\_r_5a0\_ .node circle,#chatgpt-mermaid-\_r_5a0\_ .node ellipse,#chatgpt-mermaid-\_r_5a0\_ .node polygon,#chatgpt-mermaid-\_r_5a0\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5a0\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5a0\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5a0\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5a0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5a0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Core bankingIntegration and ETLCredit cardsMortgage systemsCustomer systemsIntegrated enterprise datawarehouseFinance data martRisk data martCustomer data martCompliance data martBI and reporting

The enterprise integration layer is commonly modeled using normalized relational structures, often third normal form.

Example:

```plaintext
CUSTOMER
    customer_id
    name
    customer_type

ACCOUNT
    account_id
    customer_id
    product_id
    branch_id

TRANSACTION
    transaction_id
    account_id
    amount
    currency
    posted_at

PRODUCT
    product_id
    product_category

BRANCH
    branch_id
    branch_name
    region_id

REGION
    region_id
    region_name
```

### **Advantages**

- Strong enterprise-level integration.
- Consistent business entity definitions.
- Reduction of redundant descriptive attributes.
- Integration rules can be centralized.
- Suitable for complex relationships across business systems.

### **Disadvantages**

- Long initial delivery time if implemented as one large project.
- Greater integration complexity.
- Potentially many joins for reporting.
- Additional dimensional marts may be necessary.
- Enterprise-wide changes can be difficult to coordinate.

A good Inmon-inspired implementation does not need to deliver the entire bank's data warehouse in one release.

## **5.1.2 Kimball architecture — dimensional bus**

The Kimball approach organizes analytical data around business processes and shared, conformed dimensions.

\#chatgpt-mermaid-\_r_5a5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5a5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5a5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5a5\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5a5\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5a5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5a5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5a5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5a5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5a5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5a5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5a5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5a5\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5a5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5a5\_ p{margin:0;}#chatgpt-mermaid-\_r_5a5\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5a5\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5a5\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5a5\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5a5\_ .label text,#chatgpt-mermaid-\_r_5a5\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5a5\_ .node rect,#chatgpt-mermaid-\_r_5a5\_ .node circle,#chatgpt-mermaid-\_r_5a5\_ .node ellipse,#chatgpt-mermaid-\_r_5a5\_ .node polygon,#chatgpt-mermaid-\_r_5a5\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5a5\_ .rough-node .label text,#chatgpt-mermaid-\_r_5a5\_ .node .label text,#chatgpt-mermaid-\_r_5a5\_ .image-shape .label,#chatgpt-mermaid-\_r_5a5\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5a5\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5a5\_ .rough-node .label,#chatgpt-mermaid-\_r_5a5\_ .node .label,#chatgpt-mermaid-\_r_5a5\_ .image-shape .label,#chatgpt-mermaid-\_r_5a5\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5a5\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5a5\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5a5\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5a5\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5a5\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5a5\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5a5\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5a5\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5a5\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5a5\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5a5\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5a5\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5a5\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5a5\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5a5\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5a5\_ .icon-shape,#chatgpt-mermaid-\_r_5a5\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5a5\_ .icon-shape p,#chatgpt-mermaid-\_r_5a5\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5a5\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5a5\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5a5\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5a5\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5a5\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5a5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5a5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5a5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5a5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5a5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5a5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5a5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5a5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5a5\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5a5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5a5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5a5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5a5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5a5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5a5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5a5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5a5\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5a5\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5a5\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5a5\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5a5\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5a5\_ .node rect,#chatgpt-mermaid-\_r_5a5\_ .node circle,#chatgpt-mermaid-\_r_5a5\_ .node ellipse,#chatgpt-mermaid-\_r_5a5\_ .node polygon,#chatgpt-mermaid-\_r_5a5\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5a5\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5a5\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5a5\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5a5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5a5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Operational systemsStaging and conformanceTransactions fact modelAccount balance fact modelLoan repayment fact modelConformed customerdimensionConformed date dimensionConformed productdimensionEnterprise analytics

Rather than independently building incompatible departmental marts, Kimball uses common dimension definitions across business processes.

A customer dimension should have compatible keys, definitions and descriptive attributes wherever it is reused.

This supports integrated analytics while allowing teams to deliver individual business processes incrementally.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.kimballgroup.com\&sz=32)

Kimball Group



### **Advantages**

- Relatively intuitive analytical models.
- Efficient reporting.
- Incremental development.
- Clear fact grain.
- Reusable dimensions.
- Direct alignment with business metrics.

### **Disadvantages**

- Redundant attributes in denormalized dimensions.
- Requires disciplined conformance.
- Complex historical dimension management.
- Poorly coordinated teams may create incompatible facts.
- Dimensional models can be awkward for some operational relationships.

## **5.1.3 Kimball bus matrix for our banking capstone**

A bus matrix records which business processes share dimensions.

| Business process       | Date | Customer | Account | Branch | Product | Currency |
| ---------------------- | ---- | -------- | ------- | ------ | ------- | -------- |
| Posted transactions    | ✓    | ✓        | ✓       | ✓      | ✓       | ✓        |
| Daily account balances | ✓    | ✓        | ✓       | ✓      | ✓       | ✓        |
| Account openings       | ✓    | ✓        | ✓       | ✓      | ✓       | —        |
| Loan repayments        | ✓    | ✓        | ✓       | ✓      | ✓       | ✓        |
| Branch performance     | ✓    | —        | —       | ✓      | ✓       | ✓        |

The actual model must distinguish roles. For instance, the branch that opened an account may differ from the branch that processed a transaction.

The bus matrix helps establish shared dimensions and incremental delivery priorities.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.kimballgroup.com\&sz=32)

Kimball Dimensional Modeling Techniques



## **5.1.4 Inmon vs Kimball comparison**

| Design consideration   | Inmon                        | Kimball                               |
| ---------------------- | ---------------------------- | ------------------------------------- |
| Architectural emphasis | Integrated enterprise model  | Business process dimensional models   |
| Typical core model     | Normalized                   | Dimensional                           |
| Integration mechanism  | Enterprise data warehouse    | Conformed dimensions                  |
| Reporting interface    | Often derived marts          | Facts and dimensions                  |
| Delivery pattern       | Enterprise integration first | Incremental business-process delivery |
| Query simplicity       | May involve complex joins    | Generally more BI-friendly            |
| Data duplication       | Lower in normalized layer    | Higher in dimensions                  |
| Historical tracking    | Entity-oriented integration  | SCD and fact history patterns         |

Neither approach determines whether the physical storage is Delta Lake, SQL Server, Snowflake or another technology.

## **5.1.5 Recommended hybrid approach on Databricks**

For our enterprise banking capstone, we will use a hybrid approach.

### **Bronze — Source-oriented**

Raw SQL Server extracts, CDC deliveries, event payloads and ingestion metadata.

### **Silver — Integrated enterprise entities**

Validated customers, accounts, transactions, branches, products and exchange rates.

### **Gold — Dimensional analytics**

Transaction facts, account balance facts, conformed dimensions and analytical aggregates.

Silver adopts enterprise integration principles associated with Inmon, while Gold applies Kimball dimensional modeling.

This is our design decision, not a requirement imposed by Databricks or the medallion pattern.

# **5.2 Dimensional modeling fundamentals**

## **5.2.1 Fact tables**

A fact table records measurable business processes.

Example:

```plaintext
fact_transaction

transaction_id
date_key
customer_key
account_key
branch_key
product_key
currency
amount
signed_amount
transaction_count
```

Typical facts:

- Transaction amount.
- Credit amount.
- Debit amount.
- Processing duration.
- Fee amount.
- Transaction count.

A fact does not necessarily need a numerical measure. Factless fact tables can represent business events or coverage relationships.

## **5.2.2 Dimension tables**

Dimensions provide descriptive business context.

```plaintext
dim_customer
--------------
customer_key
customer_id
customer_segment
country
risk_category
valid_from
valid_to
is_current
```

Other dimensions:

- Date.
- Account.
- Branch.
- Product.
- Currency.
- Payment channel.
- Transaction type.

Dimensions are generally smaller than the largest event fact tables, although some customer or device dimensions can themselves be enormous.

## **5.2.3 Grain — the most important modeling decision**

The grain defines exactly what one fact row represents.

Our capstone transaction fact grain is:

> One current, accepted, posted transaction identified by its business transaction ID.

The underlying Silver historical event grain is different:

> One accepted transaction record version identified by transaction ID and source version.

Example:

| transaction_id | source_version | status  | amount |
| -------------- | -------------- | ------- | ------ |
| T001           | 1              | PENDING | 500    |
| T001           | 2              | POSTED  | 500    |
| T002           | 1              | POSTED  | 300    |

If all versions are aggregated:

\\[ 500+500+300=1,300 \\]

But current posted transactions total:

\\[ 500+300=800 \\]

The overstatement is 500.

This is not a Spark optimization problem. It is a grain and business-semantics problem.

The most powerful warehouse cannot correct incorrect metric definitions automatically.

## **5.2.4 Three common fact table types**

| Fact table type            | Banking example            | Grain                                |
| -------------------------- | -------------------------- | ------------------------------------ |
| Transaction fact           | Posted account transaction | One transaction                      |
| Periodic snapshot fact     | End-of-day balance         | One account per reporting date       |
| Accumulating snapshot fact | Loan application lifecycle | One application with milestone dates |

For an accumulating snapshot:

```plaintext
loan_application_id
submitted_date
review_started_date
approved_date
funded_date
days_to_approval
days_to_funding
```

The same logical row changes as the business process reaches milestones.

## **5.2.5 Additive, semi-additive and non-additive measures**

| Measure type  | Example                               | Aggregation rule                                      |
| ------------- | ------------------------------------- | ----------------------------------------------------- |
| Additive      | Transaction fees in the same currency | Can generally be summed across applicable dimensions  |
| Semi-additive | Account balances                      | Can be summed across accounts, but not ordinary dates |
| Non-additive  | Interest rate, fraud percentage       | Requires a defined calculation, not direct summation  |

For example, an account has these balances:

| Reporting date | Closing balance |
| -------------- | --------------- |
| December 25    | SGD 1,000       |
| December 26    | SGD 1,200       |
| December 27    | SGD 1,500       |

Summing these gives SGD 3,700, which is not the current account balance.

Correct interpretations could be:

- Closing balance on December 27: SGD 1,500.
- Average closing balance: SGD 1,233.33.
- Change between December 25 and 27: SGD 500.

Currency is another important restriction. SGD amounts and USD amounts must not be treated as directly additive.

# **5.3 Star schema**

A star schema places a fact table at the center, surrounded by its dimensions.

An account dimension can also participate in our full production model; it is omitted from this compact diagram.

### **Typical analytical query**

```sql
SELECT
    d.year,
    d.month,
    b.region_name,
    p.product_category,
    f.currency,
    SUM(f.signed_amount) AS net_flow
FROM fact_transaction AS f
JOIN dim_date AS d
    ON f.date_key = d.date_key
JOIN dim_branch AS b
    ON f.branch_key = b.branch_key
JOIN dim_product AS p
    ON f.product_key = p.product_key
GROUP BY
    d.year,
    d.month,
    b.region_name,
    p.product_category,
    f.currency;
```

### **Benefits**

- Clear relationship between business facts and descriptive dimensions.
- Relatively simple SQL.
- Compatibility with BI tools.
- Opportunities for efficient star joins.
- Suitable for distributed broadcast joins when dimensions are small.

# **5.4 Snowflake schema**

A snowflake schema normalizes one or more dimensions into related tables.

\#chatgpt-mermaid-\_r_5bh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5bh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5bh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5bh\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5bh\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5bh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5bh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5bh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5bh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5bh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5bh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5bh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5bh\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5bh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5bh\_ p{margin:0;}#chatgpt-mermaid-\_r_5bh\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5bh\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5bh\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5bh\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5bh\_ .label text,#chatgpt-mermaid-\_r_5bh\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5bh\_ .node rect,#chatgpt-mermaid-\_r_5bh\_ .node circle,#chatgpt-mermaid-\_r_5bh\_ .node ellipse,#chatgpt-mermaid-\_r_5bh\_ .node polygon,#chatgpt-mermaid-\_r_5bh\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5bh\_ .rough-node .label text,#chatgpt-mermaid-\_r_5bh\_ .node .label text,#chatgpt-mermaid-\_r_5bh\_ .image-shape .label,#chatgpt-mermaid-\_r_5bh\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5bh\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5bh\_ .rough-node .label,#chatgpt-mermaid-\_r_5bh\_ .node .label,#chatgpt-mermaid-\_r_5bh\_ .image-shape .label,#chatgpt-mermaid-\_r_5bh\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5bh\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5bh\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5bh\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5bh\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5bh\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5bh\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5bh\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5bh\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5bh\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5bh\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5bh\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5bh\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5bh\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5bh\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5bh\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5bh\_ .icon-shape,#chatgpt-mermaid-\_r_5bh\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5bh\_ .icon-shape p,#chatgpt-mermaid-\_r_5bh\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5bh\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5bh\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5bh\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5bh\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5bh\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5bh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5bh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5bh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5bh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5bh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5bh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5bh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5bh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5bh\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5bh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5bh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5bh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5bh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5bh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5bh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5bh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5bh\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5bh\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5bh\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5bh\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5bh\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5bh\_ .node rect,#chatgpt-mermaid-\_r_5bh\_ .node circle,#chatgpt-mermaid-\_r_5bh\_ .node ellipse,#chatgpt-mermaid-\_r_5bh\_ .node polygon,#chatgpt-mermaid-\_r_5bh\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5bh\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5bh\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5bh\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5bh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5bh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}fact_transactiondim_branchdim_productdim_customerdim_datedim_regiondim_countrydim_product_categorydim_product_group

For example, instead of storing these attributes in every branch dimension row:

```plaintext
branch_name
region_name
country_name
```

The model separates them:

```plaintext
dim_branch → dim_region → dim_country
```

## **5.4.1 Star vs snowflake**

| Property                    | Star schema                 | Snowflake schema                  |
| --------------------------- | --------------------------- | --------------------------------- |
| Dimension normalization     | Lower                       | Higher                            |
| Descriptive data redundancy | Higher                      | Lower                             |
| Query join count            | Usually lower               | Usually higher                    |
| BI modeling                 | Generally simpler           | More complex                      |
| Hierarchy maintenance       | Repeated attributes         | Shared normalized tables          |
| Distributed execution       | Often fewer exchanges       | Potentially more exchanges        |
| Recommended capstone use    | Default Gold representation | Select complex shared hierarchies |

The schema name has no necessary relationship to the Snowflake cloud data platform.

The Snowflake platform can store star schemas, snowflake schemas and many other logical models.

## **5.4.2 Worked calculation — denormalization storage trade-off**

Assume:

- One million branch-related dimension records in a hypothetical hierarchy.
- A repeated region description requires 50 bytes.
- There are 100 unique regions.
- A normalized foreign key requires 4 bytes.

Denormalized logical storage:

\\[ 1,000,000\times50=50\text{ MB} \\]

Normalized logical storage:

\\[ 1,000,000\times4+100\times50 \\]

\\[ =4.005\text{ MB} \\]

However, this does not establish that the normalized design is physically 12.5 times smaller in a columnar warehouse.

Repeated region descriptions may compress very efficiently.

The appropriate decision should consider:

- Compressed physical size.
- Join frequency.
- Maintenance overhead.
- Query complexity.
- Dimension cardinality.
- Historical tracking requirements.

# **5.5 Slowly changing dimensions (SCD)**

Customer attributes change over time.

A customer might move from the Retail segment to the Premier segment.

If we overwrite the segment, how should existing historical transactions be reported?

## **5.5.1 SCD Type 1 — overwrite**

| customer_id | segment |
| ----------- | ------- |
| C001        | Retail  |

After an update:

| customer_id | segment |
| ----------- | ------- |
| C001        | Premier |

Historical facts joined to this dimension will now see Premier.

Suitable for attributes where preserving old values is not required, such as certain spelling corrections.

## **5.5.2 SCD Type 2 — preserve history**

| customer_key | customer_id | segment | Valid from | Valid to   |
| ------------ | ----------- | ------- | ---------- | ---------- |
| 1            | C001        | Retail  | 2026-01-01 | 2026-12-26 |
| 11           | C001        | Premier | 2026-12-26 | Open-ended |

Use half-open validity intervals:

\\[ valid\\\_from \le t < valid\\\_to \\]

Historical transactions maintain the correct customer version using a surrogate dimension key.

### **As-of lookup**

```sql
SELECT
    t.transaction_id,
    d.customer_key,
    d.customer_segment
FROM transactions AS t
JOIN dim_customer AS d
    ON t.customer_id = d.customer_id
   AND t.posted_at >= d.valid_from
   AND t.posted_at < d.valid_to;
```

The temporal intervals must not overlap for the same business key, otherwise a single fact may join to multiple customer versions.

SCD Type 2 is different from Delta Lake time travel.

- SCD describes when a business attribute was valid.
- Time travel describes what an analytical table contained at a committed storage version.

A customer change might become effective on December 26 but only arrive at the data platform on December 28. These are different timestamps with different meanings.

This distinction is central to correctly reproducing historical banking reports.

# **5.6 Separation of storage and compute**

## **5.6.1 Traditional coupled deployment**

A conventional on-premises database often combines:

```plaintext
Server
 ├── CPU
 ├── Main memory
 ├── Database engine
 └── Attached or networked database storage
```

Database storage can be external, and modern RDBMS services may already separate these concerns. However, a traditional deployment often scales the database system as an integrated unit.

## **5.6.2 Disaggregated analytics**

In a lakehouse, persistent storage can remain available independently of the compute resources that process it.

ETL jobs can scale up overnight, while SQL warehouses independently handle interactive daytime queries.

When compute stops, persistent tables remain in storage.

### **Benefits**

- Independent compute scaling.
- Compute lifecycle flexibility.
- Workload isolation.
- Shared analytical datasets.
- Potential reduction in idle compute costs.

### **Trade-offs**

- Network-dependent reads.
- Object request latency.
- Remote storage bandwidth limits.
- Metadata overhead.
- Cold-cache performance.
- Potential file layout inefficiency.
- Shared storage contention.

Compute separation is not unique to Databricks. Cloud warehouses such as Snowflake also provide independent analytical compute resources over persistent storage.

## **5.6.3 Worked calculation — elastic compute cost**

The following calculator is a simplified hypothetical model, not Databricks pricing.

### **Elastic compute cost calculator**

Workers

## **8**

Active hours per day

## **4**

Assumed cost per worker-hour ($)

Always-on compute / month

# **$6,912**

Scheduled compute / month

# **$1,152**

Illustrative reduction in worker-hour cost

# **83.3%**

Assumes a 30-day month and constant worker count. Excludes drivers, DBUs, storage, services, startup overhead and data transfer.

Elastic compute creates opportunities for cost optimization, but does not guarantee lower total cost. Increased cluster startup, data scans, concurrency, spills or storage traffic can change the economics.

# **5.7 Delta Lake internal architecture**

Delta Lake is fundamental to our Databricks roadmap.

It is an open-source transactional storage layer built around a versioned transaction protocol and Parquet data files. Databricks uses Delta as its default table format.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **5.7.1 Physical layout**

A simplified Delta table directory:

```plaintext
transactions/
│
├── part-00001-a.parquet
├── part-00002-b.parquet
├── part-00003-c.parquet
│
└── _delta_log/
    ├── 00000000000000000000.json
    ├── 00000000000000000001.json
    ├── 00000000000000000002.json
    ├── ...
    ├── 00000000000000000010.checkpoint.parquet
    └── _last_checkpoint
```

Actual layouts vary with protocol features and checkpoint formats.

The fundamental principle is that the transaction metadata determines the committed contents of the table.

## **5.7.2 Transaction log actions**

A simplified commit might contain actions resembling:

```json
{"add":{"path":"file-a.parquet"}}
{"add":{"path":"file-b.parquet"}}
```

A subsequent update might publish:

```json
{"remove":{"path":"file-b.parquet"}}
{"add":{"path":"file-c.parquet"}}
```

These are explanatory fragments, not complete valid Delta protocol commit files.

Common actions include:

| Action       | Purpose                                         |
| ------------ | ----------------------------------------------- |
| `add`        | Add a file to the logical table snapshot        |
| `remove`     | Remove a file from the current logical snapshot |
| `metaData`   | Record table metadata and schema                |
| `protocol`   | Define reader/writer compatibility requirements |
| `txn`        | Track application-specific transaction versions |
| `commitInfo` | Record commit-related operational information   |

The official protocol specifies the format and interpretation of the metadata actions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://github.com\&sz=32)

GitHub



## **5.7.3 Snapshot reconstruction**

Suppose a Delta table has three versions.

### **Version 0**

Initial load

A

B

### **Version 1**

Append file C

A

B

C

### **Version 2**

Replace B with D

A

C

D

~~B~~

Green files belong to the selected committed snapshot. File B may still physically exist until eligible cleanup.

Formally, in a simplified model:

\\[ S_v=(S\_{v-1}\setminus R_v)\cup A_v \\]

Where:

- \\(S_v\\) is the active file set at version \\(v\\).
- \\(R_v\\) is the set of removed files.
- \\(A_v\\) is the set of added files.

For version 2:

\\[ S_2=(\\{A,B,C\\}\setminus\\{B\\})\cup\\{D\\} \\]

\\[ S_2=\\{A,C,D\\} \\]

The full protocol also accounts for additional state and features.

## **5.7.4 How a Delta read works**

```plaintext
SELECT ... FROM transactions
            │
            ▼
Resolve table location and metadata
            │
            ▼
Determine committed snapshot
            │
            ▼
Read checkpoint and later transaction metadata
            │
            ▼
Construct active data-file set
            │
            ▼
Prune unnecessary files
            │
            ▼
Read required Parquet columns and row groups
            │
            ▼
Execute joins, filters and aggregations
```

Delta metadata allows a reader to select a consistent table version rather than indiscriminately reading all files in the directory.

## **5.7.5 Optimistic concurrency control**

Classic Delta writing follows an optimistic concurrency approach.

Invalid or unsupported diagram

```
sequenceDiagram
 participant A as Writer A
 participant B as Writer B
 participant L as Table commit mechanism
 A->>L: Read snapshot v10
 B->>L: Read snapshot v10
 A->>A: Prepare new data files
 B->>B: Prepare new data files
 A->>L: Validate and publish commit v11
 L-->>A: Success
 B->>L: Check concurrent changes
 alt Compatible changes
 L-->>B: Commit can proceed
 else Conflicting changes
 L-->>B: Conflict; retry or fail
 end

```

The ability to commit depends on the operation, isolation configuration, table features and conflict-detection mechanisms.

Two independent append operations may be compatible. Two operations modifying the same logical data may conflict.

The operation is not necessarily implemented using a database-style row lock.

Newer Databricks features can reduce the scope of conflicts for supported workloads, including through row-level concurrency in eligible configurations.

## **5.7.6 ACID in Delta Lake**

| ACID property | Lakehouse interpretation                                                    |
| ------------- | --------------------------------------------------------------------------- |
| Atomicity     | A committed table change becomes visible as a unit                          |
| Consistency   | Table state remains valid according to protocol and supported constraints   |
| Isolation     | Concurrent operations obey supported visibility and conflict semantics      |
| Durability    | Committed data and metadata remain persistent, subject to system guarantees |

A crucial banking distinction:

> An ACID transaction on an analytical table does not automatically provide the same business transaction guarantees as a core banking ledger updating multiple operational tables.

For our architecture, we do not assume cross-table transactional atomicity merely because individual tables use Delta.

Any required multi-table capability must be verified for the specific engine, runtime, table type and execution context.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **5.7.7 Delta checkpoints**

Replaying every transaction log entry from version 0 would become expensive as the table grows.

Checkpoints consolidate recoverable table state.

Suppose:

```plaintext
Current table version: 10,005
Latest checkpoint:     10,000
```

A compatible reader could load the checkpoint and replay later commits rather than process the complete history from the beginning.

This is a metadata optimization. A Delta transaction log checkpoint should not be confused with a Spark Structured Streaming checkpoint, which tracks streaming query progress and potentially state.

## **5.7.8 Time travel**

```sql
SELECT *
FROM banking_lab.silver.transactions
VERSION AS OF 5;
```

Or:

```sql
SELECT *
FROM banking_lab.silver.transactions
TIMESTAMP AS OF '2026-12-25 12:00:00';
```

These statements conceptually query historical table states, provided the requested versions and files are still available.

Timestamp interpretation depends on the execution environment. Set or explicitly account for the session time zone when reproducibility matters.

Use cases include:

- Analytical debugging.
- Reproducing reports.
- Comparing transformations.
- Investigating erroneous writes.
- Recovering eligible historical table states.

Time travel is not an independent backup system or a substitute for a formal retention policy.

Physical cleanup, including `VACUUM`, can make historical versions unavailable.

## **5.7.9 SQL Server WAL vs Delta transaction metadata**

| Aspect               | SQL Server transaction log                            | Delta transaction log                                   |
| -------------------- | ----------------------------------------------------- | ------------------------------------------------------- |
| Core storage unit    | Database pages and records                            | Data files and table metadata                           |
| Main purpose         | Transaction durability, recovery and related services | Committed table state and version history               |
| Typical updates      | Modify database records/pages                         | Add/remove files or use supported row-change mechanisms |
| Historical reading   | Database-specific features                            | Snapshot-based time travel                              |
| Recovery model       | Log- and page-based database recovery                 | Resolve committed metadata and associated files         |
| Workload orientation | Operational and mixed database workloads              | Large-scale analytical table processing                 |

Understanding this difference is more valuable than simply memorizing the phrase “Delta Lake supports ACID.”

# **5.8 Apache Iceberg internal architecture**

Apache Iceberg is another open table format designed for reliable analytical tables and multi-engine access.

Its common snapshot structure is different from Delta Lake's ordered transaction metadata.

## **5.8.1 Iceberg metadata hierarchy**

This diagram represents the widely used manifest-list-based Iceberg metadata architecture. Newer specification versions may provide alternative root structures.

Key concepts:

- Catalog pointer to current table metadata.
- Table schema and stable field identifiers.
- Partition specifications.
- Snapshots.
- Manifest lists.
- Manifest files.
- Data files and applicable delete metadata.

## **5.8.2 Atomic metadata commit**

A simplified Iceberg write process:

```plaintext
Current metadata pointer → M10

Writer creates:
    New data files
    New manifests
    New snapshot metadata
    New table metadata M11

Commit:
    Atomically change pointer M10 → M11
```

A reader sees the original committed state or the new committed state, rather than an arbitrary mixture of files.

Iceberg uses atomic publication of table metadata, with concurrency handled through its commit and conflict-validation mechanisms.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://iceberg.apache.org\&sz=32)

Apache Iceberg™



## **5.8.3 Hidden partitioning**

Traditional partitioned data lakes frequently require consumers to understand directory partition columns.

```sql
WHERE year = 2026
  AND month = 12
  AND day = 25
```

Iceberg supports partition transforms and metadata that let engines reason about partition pruning based on logical predicates.

```sql
WHERE posted_at >= TIMESTAMP '2026-12-25 00:00:00'
  AND posted_at <  TIMESTAMP '2026-12-26 00:00:00'
```

A compatible engine can use the applicable partition specification to reduce the scan.

Iceberg also supports evolving partition specifications while interpreting older data according to the specification that created it.

For an enterprise with several independent query engines, these features may be especially valuable.

# **5.9 Apache Hudi internal architecture**

Apache Hudi emphasizes incremental data processing, record-level changes, indexing and transactional data lake management.

## **5.9.1 Timeline and file groups**

A Hudi table tracks operations through metadata representing a timeline of actions.

Operations may include writes, compaction, clustering, rollback and cleaning.

Its data organization includes file groups and file slices.

```plaintext
Hudi table
│
├── .hoodie/
│   └── Timeline and table metadata
│
└── partition/
    │
    ├── File group A
    │   ├── Base file
    │   └── Associated log files
    │
    └── File group B
        ├── Base file
        └── Associated log files
```

Hudi can associate record keys with file groups through indexing mechanisms, helping locate records for update processing.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://hudi.apache.org\&sz=32)

Apache Hudi



## **5.9.2 Copy-on-write (COW)**

When records in a base file are modified, the affected file is rewritten into a new version.

### **Copy-on-write**

Base file v1

1 million records

Base file v2

Updated records

Write cost is concentrated during updates. Readers can use the new committed base file directly.

Advantages:

- Simpler analytical reads.
- Predictable scan behavior.
- Less need to merge record changes during reads.

Disadvantages:

- Rewriting files can be expensive.
- Small changes may lead to significant write amplification.

## **5.9.3 Merge-on-read (MOR)**

Updates can be written into associated change log files and later compacted into new base files.

### **Merge-on-read**

Base file

Change logs

Merge during snapshot reads

Periodically compact into a new base file

Advantages:

- Lower immediate write amplification for applicable updates.
- Efficient incremental ingestion patterns.
- Frequent changes can become available without rewriting all affected base files immediately.

Disadvantages:

- Snapshot reads may incur merge overhead.
- Compaction must be managed.
- Read-optimized views may not contain the latest uncompacted changes.

Hudi explicitly exposes COW and MOR table types with different read/write trade-offs.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://hudi.apache.org\&sz=32)

Apache Hudi



## **5.9.4 Worked calculation — write amplification**

Suppose an affected base file is 256 MB.

A batch modifies records occupying approximately 1 MB.

Copy-on-write could require rewriting approximately 256 MB:

\\[ WA=\frac{256}{1}=256 \\]

A hypothetical merge-on-read implementation could initially write approximately 1 MB of changes, plus metadata and other overhead.

This reduces immediate write amplification, but compaction eventually consumes additional compute and I/O.

The calculation excludes compression differences, indexes, logging overhead, deletes and actual file selection behavior.

Neither pattern is universally superior.

# **5.10 Delta Lake vs Iceberg vs Hudi**

| Characteristic               | Delta Lake                                    | Iceberg                                                    | Hudi                                                   |
| ---------------------------- | --------------------------------------------- | ---------------------------------------------------------- | ------------------------------------------------------ |
| Main metadata design         | Versioned transaction actions and checkpoints | Snapshot metadata and manifests                            | Action timeline, file groups and slices                |
| Commit concept               | Publish transactional table state             | Atomically update metadata reference                       | Complete coordinated timeline action                   |
| Data files                   | Primarily Parquet                             | Parquet, ORC or Avro, subject to support                   | Base and change log files                              |
| Snapshot support             | Yes                                           | Yes                                                        | Yes                                                    |
| Schema evolution             | Yes                                           | Yes                                                        | Yes                                                    |
| Record changes               | Engine and feature dependent                  | Engine, format version and delete implementation dependent | Key-based changes and indexing                         |
| Incremental processing       | Streaming integration and change features     | Snapshot and incremental features                          | Strong focus on incremental processing                 |
| Partition evolution          | Depends on features and layout strategy       | Explicit partition specification evolution                 | Depends on implementation and table design             |
| Main architectural strengths | Close Databricks integration                  | Multi-engine analytical interoperability                   | Frequent incremental writes and CDC-oriented workloads |

The table formats share many capabilities. They differ in how they implement them and how mature the integrations are for a specific engine.

The important production considerations are:

- Who can read the table?
- Who can write the table?
- Which protocol features are supported?
- Are deletes interpreted correctly?
- Can schemas evolve safely?
- Who owns the catalog?
- Are all participating engines permitted to access the same data?
- Will housekeeping remove files still needed by another reader?

Open formats improve interoperability, but they do not guarantee complete compatibility across all engines and versions.

For our Databricks banking capstone, **Delta Lake will be the primary table format** because it integrates directly with the rest of our learning roadmap.

# **6. Implementation — SQL, Spark and Databricks**

We will now implement the architectural concepts using the same Unified Banking Lakehouse project introduced in previous lessons.

## **6.1 Dataset contracts**

Our capstone retains the six canonical source datasets.

| Dataset          | Business key                     | Purpose                          |
| ---------------- | -------------------------------- | -------------------------------- |
| `customers`      | customer_id                      | Customer identity and attributes |
| `accounts`       | account_id                       | Account ownership and currency   |
| `transactions`   | transaction_id                   | Financial transaction records    |
| `branches`       | branch_id                        | Branch information               |
| `products`       | product_id                       | Banking product definitions      |
| `exchange_rates` | Currency pair and effective time | Currency conversion              |

Our current-version Silver transaction table contains one current record per transaction ID. Historical transaction versions remain available in a separate historical dataset.

## **6.2 SQL Server — operational source table**

The following is an instructional source-table design.

```sql
CREATE TABLE dbo.Transactions
(
    transaction_id VARCHAR(40) NOT NULL,
    account_id VARCHAR(40) NOT NULL,

    source_version BIGINT NOT NULL,

    amount DECIMAL(20,4) NOT NULL,
    currency CHAR(3) NOT NULL,

    direction VARCHAR(6) NOT NULL,
    status VARCHAR(12) NOT NULL,

    event_at_utc DATETIME2(6) NOT NULL,
    posted_at_utc DATETIME2(6) NULL,

    CONSTRAINT PK_Transactions
        PRIMARY KEY (transaction_id),

    CONSTRAINT CK_Transactions_Amount
        CHECK (amount > 0),

    CONSTRAINT CK_Transactions_Direction
        CHECK (direction IN ('CREDIT', 'DEBIT')),

    CONSTRAINT CK_Transactions_PostedTime
        CHECK (
            status <> 'POSTED'
            OR posted_at_utc IS NOT NULL
        )
);
```

Possible access index:

```sql
CREATE INDEX IX_Transactions_Account_Time
ON dbo.Transactions
(
    account_id,
    posted_at_utc
)
INCLUDE
(
    amount,
    currency,
    direction,
    status
);
```

Operational query:

```sql
SELECT
    transaction_id,
    amount,
    currency,
    direction
FROM dbo.Transactions
WHERE account_id = 'A001'
  AND posted_at_utc >= '2026-12-25'
  AND posted_at_utc < '2026-12-27';
```

The optimizer may choose an index seek with an appropriate range scan.

A lakehouse engine would generally use file metadata, partition or clustering information, and columnar scanning mechanisms rather than the same B+ tree access path.

## **6.3 Databricks — create the logical lakehouse**

Run this in a development workspace with appropriate Unity Catalog permissions.

```sql
CREATE CATALOG IF NOT EXISTS banking_lab;

CREATE SCHEMA IF NOT EXISTS banking_lab.bronze;
CREATE SCHEMA IF NOT EXISTS banking_lab.silver;
CREATE SCHEMA IF NOT EXISTS banking_lab.gold;

SET TIME ZONE 'UTC';
```

The three-level namespace is:

```plaintext
catalog.schema.table
```

For example:

```plaintext
banking_lab.silver.transactions
```

A catalog is an organizational and governance namespace; it is not itself equivalent to a storage account or a compute cluster.

## **6.4 Create a Delta source-event table**

```sql
CREATE TABLE IF NOT EXISTS
    banking_lab.bronze.transaction_events
(
    transaction_id STRING,
    source_version BIGINT,

    account_id STRING,
    amount DECIMAL(20,4),
    currency STRING,
    direction STRING,
    status STRING,

    event_at_utc TIMESTAMP,
    posted_at_utc TIMESTAMP,

    ingested_at_utc TIMESTAMP,
    source_system STRING
)
USING DELTA;
```

Bronze retains incoming event deliveries and ingestion context.

We may intentionally preserve duplicate deliveries for auditing, but duplicates must not propagate into current-state analytical facts.

## **6.5 Create a validated Silver table**

```sql
CREATE TABLE IF NOT EXISTS
    banking_lab.silver.transactions
(
    transaction_id STRING NOT NULL,
    source_version BIGINT NOT NULL,

    account_id STRING NOT NULL,
    amount DECIMAL(20,4) NOT NULL,
    currency STRING NOT NULL,
    direction STRING NOT NULL,
    status STRING NOT NULL,

    event_at_utc TIMESTAMP NOT NULL,
    posted_at_utc TIMESTAMP
)
USING DELTA;
```

Example supported check constraint:

```sql
ALTER TABLE banking_lab.silver.transactions
ADD CONSTRAINT valid_transaction_amount
CHECK (amount > 0);
```

A production pipeline must also validate:

- Transaction ID uniqueness in current state.
- Source version ordering.
- Known currency.
- Valid direction and status.
- Account relationships.
- Consistent posting time.
- Conflicting duplicate versions.

Do not assume declaring a primary or foreign key on a Databricks analytical table enforces the same integrity guarantees as SQL Server. Enforcement differs by constraint type and platform capability.

## **6.6 Deduplicate and merge incoming records**

Assume `validated_transaction_events` is a previously validated staging view containing no conflicting records for the same transaction ID and source version.

```sql
MERGE INTO banking_lab.silver.transactions AS target
USING
(
    SELECT
        transaction_id,
        source_version,
        account_id,
        amount,
        currency,
        direction,
        status,
        event_at_utc,
        posted_at_utc
    FROM validated_transaction_events
    QUALIFY ROW_NUMBER() OVER
    (
        PARTITION BY transaction_id
        ORDER BY source_version DESC
    ) = 1
) AS source

ON target.transaction_id = source.transaction_id

WHEN MATCHED
    AND source.source_version > target.source_version
THEN UPDATE SET *

WHEN NOT MATCHED
THEN INSERT *;
```

The version predicate prevents an older event from overwriting a newer accepted record.

This example does not implement source deletions, conflicting payload resolution or historical SCD processing. Those require explicit rules and will be covered in later ingestion and Delta lessons.

## **6.7 Create a customer dimension**

```sql
CREATE TABLE IF NOT EXISTS
    banking_lab.gold.dim_customer
(
    customer_key BIGINT NOT NULL,
    customer_id STRING NOT NULL,
    customer_segment STRING NOT NULL,
    country_code STRING,

    valid_from TIMESTAMP NOT NULL,
    valid_to TIMESTAMP NOT NULL,
    is_current BOOLEAN NOT NULL
)
USING DELTA;
```

Every historical customer version receives a stable surrogate key.

A production surrogate-key generation strategy must remain consistent during retries, concurrent processing and backfills.

## **6.8 Create a transaction fact**

```sql
CREATE TABLE IF NOT EXISTS
    banking_lab.gold.fact_transaction
(
    transaction_id STRING NOT NULL,
    source_version BIGINT NOT NULL,

    customer_key BIGINT NOT NULL,
    account_id STRING NOT NULL,

    reporting_date DATE NOT NULL,
    currency STRING NOT NULL,

    amount DECIMAL(20,4) NOT NULL,
    signed_amount DECIMAL(20,4) NOT NULL,

    posted_at_utc TIMESTAMP NOT NULL
)
USING DELTA;
```

This is a simplified teaching fact. The completed Gold model will also contain dedicated date, account, branch and product dimension keys.

### **Derive signed financial measures**

```sql
SELECT
    transaction_id,
    currency,
    amount,
    CASE
        WHEN direction = 'CREDIT' THEN amount
        WHEN direction = 'DEBIT' THEN -amount
    END AS signed_amount
FROM banking_lab.silver.transactions
WHERE status = 'POSTED';
```

We use the account-holder cash-flow interpretation of credit and debit throughout this example. The general ledger interpretation depends on account classification and ledger rules.

## **6.9 Load a simplified historical fact candidate**

```sql
CREATE OR REPLACE TEMP VIEW transaction_fact_candidate AS

SELECT
    t.transaction_id,
    t.source_version,
    c.customer_key,
    t.account_id,

    TO_DATE(
        FROM_UTC_TIMESTAMP(
            t.posted_at_utc,
            'Asia/Singapore'
        )
    ) AS reporting_date,

    t.currency,
    t.amount,

    CASE
        WHEN t.direction = 'CREDIT' THEN t.amount
        WHEN t.direction = 'DEBIT' THEN -t.amount
    END AS signed_amount,

    t.posted_at_utc

FROM banking_lab.silver.transactions AS t

JOIN banking_lab.silver.accounts AS a
    ON t.account_id = a.account_id

JOIN banking_lab.gold.dim_customer AS c
    ON a.customer_id = c.customer_id
   AND t.posted_at_utc >= c.valid_from
   AND t.posted_at_utc < c.valid_to

WHERE t.status = 'POSTED';
```

This requires the accompanying accounts dataset and customer dimension to be populated first.

The example assumes stable account ownership. Changing ownership requires its own historical relationship model.

Before publishing the fact:

```sql
SELECT
    transaction_id,
    COUNT(*) AS matching_rows
FROM transaction_fact_candidate
GROUP BY transaction_id
HAVING COUNT(*) <> 1;
```

Also compare the candidate transaction keys with the expected posted Silver transaction keys. An inner join can silently drop records with missing dimension matches, which cannot be detected by the duplicate query alone.

For a small, complete laboratory snapshot:

```sql
INSERT OVERWRITE
    banking_lab.gold.fact_transaction
SELECT
    transaction_id,
    source_version,
    customer_key,
    account_id,
    reporting_date,
    currency,
    amount,
    signed_amount,
    posted_at_utc
FROM transaction_fact_candidate;
```

This complete-refresh approach is intentionally simple. Production incremental models need additional logic for corrections, reversals, changing dimensions, deletions, publication and reconciliation.

## **6.10 PySpark equivalent analytical aggregation**

```python
from pyspark.sql import functions as F

transactions = spark.table(
    "banking_lab.gold.fact_transaction"
)

daily_flow = (
    transactions
    .groupBy(
        "reporting_date",
        "currency"
    )
    .agg(
        F.count("*").alias("transaction_count"),
        F.sum("signed_amount").alias("net_flow"),
        F.sum("amount").alias("gross_amount")
    )
)

daily_flow.show()
```

Inspect execution:

```python
daily_flow.explain("formatted")
```

The exact physical plan depends on the chosen engine, adaptive execution, runtime version and table layout.

A possible Spark plan is conceptually:

```plaintext
HashAggregate: final aggregation
    Exchange: redistribute grouping keys
        HashAggregate: partial aggregation
            Project: required columns
                Scan: Delta / Parquet files
```

Notice the similarity to the MPP processing architecture discussed earlier.

## **6.11 Inspect Delta table metadata**

```sql
DESCRIBE DETAIL
    banking_lab.silver.transactions;
```

```sql
DESCRIBE HISTORY
    banking_lab.silver.transactions;
```

Potential information includes:

- Table format.
- Physical location.
- Current file count and data size.
- Partition information.
- Historical operations.
- Commit versions.
- Operation metrics, when available.
- Table features.

The recorded fields differ according to the operation and platform version.

# **7. Diagrams and query execution flows**

## **7.1 SQL Server indexed access vs Databricks analytical access**

## **SQL Server rowstore**

SQL statement

Optimizer

B+ tree seek

Buffer pool lookup

Database page

Matching record

Optimized for selective access to operational records.

## **Databricks lakehouse**

SQL / DataFrame

Query optimizer

Delta snapshot

File and column pruning

Parallel execution

Aggregated results

Optimized for analytical processing over distributed datasets.

These are representative execution paths, not limits: SQL Server can perform analytical scans, and Delta engines can speed up selective predicates.

## **7.2 Distributed star-schema join**

Suppose we need transaction totals by customer segment.

```sql
SELECT
    c.customer_segment,
    f.currency,
    SUM(f.signed_amount) AS net_flow
FROM banking_lab.gold.fact_transaction AS f
JOIN banking_lab.gold.dim_customer AS c
    ON f.customer_key = c.customer_key
GROUP BY
    c.customer_segment,
    f.currency;
```

If the customer dimension is sufficiently small, Spark may select a broadcast hash join.

\#chatgpt-mermaid-\_r_5kk\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5kk\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5kk\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5kk\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5kk\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5kk\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5kk\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5kk\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5kk\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5kk\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5kk\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5kk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5kk\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5kk\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5kk\_ p{margin:0;}#chatgpt-mermaid-\_r_5kk\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5kk\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5kk\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5kk\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5kk\_ .label text,#chatgpt-mermaid-\_r_5kk\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5kk\_ .node rect,#chatgpt-mermaid-\_r_5kk\_ .node circle,#chatgpt-mermaid-\_r_5kk\_ .node ellipse,#chatgpt-mermaid-\_r_5kk\_ .node polygon,#chatgpt-mermaid-\_r_5kk\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5kk\_ .rough-node .label text,#chatgpt-mermaid-\_r_5kk\_ .node .label text,#chatgpt-mermaid-\_r_5kk\_ .image-shape .label,#chatgpt-mermaid-\_r_5kk\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5kk\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5kk\_ .rough-node .label,#chatgpt-mermaid-\_r_5kk\_ .node .label,#chatgpt-mermaid-\_r_5kk\_ .image-shape .label,#chatgpt-mermaid-\_r_5kk\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5kk\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5kk\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5kk\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5kk\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5kk\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5kk\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5kk\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5kk\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5kk\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5kk\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5kk\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5kk\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5kk\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5kk\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5kk\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5kk\_ .icon-shape,#chatgpt-mermaid-\_r_5kk\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5kk\_ .icon-shape p,#chatgpt-mermaid-\_r_5kk\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5kk\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5kk\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5kk\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5kk\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5kk\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5kk\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5kk\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5kk\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5kk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5kk\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5kk\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5kk\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5kk\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5kk\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5kk\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5kk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5kk\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5kk\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5kk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5kk\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5kk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5kk\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5kk\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5kk\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5kk\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5kk\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5kk\_ .node rect,#chatgpt-mermaid-\_r_5kk\_ .node circle,#chatgpt-mermaid-\_r_5kk\_ .node ellipse,#chatgpt-mermaid-\_r_5kk\_ .node polygon,#chatgpt-mermaid-\_r_5kk\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5kk\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5kk\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5kk\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5kk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5kk\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Customer dimensionBroadcast small relationTransaction fact filesWorker 1Worker 2Worker 3Local join and partialaggregateLocal join and partialaggregateLocal join and partialaggregateExchange group keysFinal aggregation

Broadcasting avoids shuffling the large fact relation for that join when the applicable conditions are met.

If the dimension is too large, the optimizer may select a shuffle-based join such as sort-merge join.

This is why dimensional model design matters in distributed systems.

## **7.3 How file pruning changes scan cost**

### **File-pruning simulator**

16 files, each containing an assumed 256 MiB of relevant physical data.

File 1

Read

File 2

Read

File 3

Read

File 4

Read

File 5

Skip

File 6

Skip

File 7

Skip

File 8

Skip

File 9

Skip

File 10

Skip

File 11

Skip

File 12

Skip

File 13

Skip

File 14

Skip

File 15

Skip

File 16

Skip

Desired pruning percentage

## **75%**

Files read

# **4/16**

Data read

# **1.00 GiB**

Data skipped

# **3.00 GiB**

Rounded to whole files. Real engines can also perform row-group and column pruning within selected files.

Good table layout helps the engine avoid opening files that cannot satisfy a query's predicates.

Date clustering or partitioning can support date-range banking queries. High-cardinality IDs should not be turned into directory partitions indiscriminately.

# **8. Technology comparisons and architectural decisions**

## **8.1 Database vs warehouse vs lake vs lakehouse**

| Property                | OLTP database            | Data warehouse              | Data lake                    | Lakehouse                            |
| ----------------------- | ------------------------ | --------------------------- | ---------------------------- | ------------------------------------ |
| Primary purpose         | Operational transactions | Analytical reporting        | Flexible data storage        | Unified analytics and engineering    |
| Typical access          | Few records              | Many records                | File reads and writes        | Distributed analytical processing    |
| Physical format         | Often rowstore           | Often columnstore           | Multiple file formats        | Mostly columnar analytical tables    |
| Historical data         | Application-dependent    | Common                      | Flexible                     | Common                               |
| Transaction guarantees  | Strong DBMS semantics    | Engine-dependent            | Not inherent across files    | Provided by table layer and engine   |
| Schema enforcement      | Usually strong           | Usually strong              | Implementation-dependent     | Supported on governed tables         |
| BI suitability          | Limited at massive scale | Excellent                   | Requires serving/query layer | Excellent with suitable compute      |
| Data science            | Possible                 | Supported by many platforms | Common                       | Common                               |
| Persistent storage cost | Deployment-dependent     | Service-dependent           | Often economical             | Often economical for large datasets  |
| Point updates           | Common and efficient     | Supported with trade-offs   | Difficult across plain files | Supported with analytical trade-offs |

The categories increasingly overlap. Modern cloud warehouses can expose open table formats, and modern lakehouses can provide sophisticated SQL capabilities.

## **8.2 SQL Server, Synapse, Snowflake, Fabric and Databricks**

| Platform                         | Architectural orientation                                    | Typical strengths                                            |
| -------------------------------- | ------------------------------------------------------------ | ------------------------------------------------------------ |
| SQL Server                       | Relational database engine with rowstore and columnstore     | Operational applications, transactions, relational analytics |
| Azure Synapse dedicated SQL pool | Distributed analytical SQL warehouse                         | MPP T-SQL analytics and distributed warehouse models         |
| Snowflake                        | Cloud analytics platform with independent compute warehouses | Managed analytical workloads, SQL and workload isolation     |
| Microsoft Fabric                 | Unified analytics platform on OneLake                        | Integration with Microsoft analytics and BI ecosystem        |
| Databricks                       | Lakehouse-oriented data and AI platform                      | Data engineering, Spark, governed analytics and ML           |

### **SQL Server**

- Database pages and indexes.
- Powerful transaction processing.
- Relational constraints.
- Mature operational database capabilities.
- Columnstore for analytical workloads.

### **Azure Synapse dedicated SQL pool**

- Control and compute architecture.
- Distributed analytical tables.
- Hash, round-robin and replication strategies.
- Columnstore-oriented warehouse processing.

These capabilities describe the dedicated SQL pool, not every Synapse service.

### **Snowflake**

Snowflake separates cloud services, persistent storage and compute warehouses. Independent virtual warehouses allow analytical workloads to be assigned separate compute resources.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.snowflake.com\&sz=32)

Snowflake Documentation



### **Microsoft Fabric**

Fabric Data Warehouse combines a relational warehouse experience with Delta-based lake storage in OneLake. Its architecture demonstrates how the boundary between modern warehouses and lakehouses has become less rigid.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **Databricks**

Databricks combines:

- Spark and optimized analytical execution engines.
- Delta Lake and additional supported table integrations.
- Unity Catalog.
- Databricks SQL.
- Managed data ingestion and pipeline services.
- Workload orchestration.
- Machine learning and AI capabilities.

For our course, Databricks will be the primary analytical platform, and SQL Server will remain the reference operational database.

## **8.3 Weighted decision matrix**

Suppose our bank must choose a primary analytical platform for a new transaction processing and reporting pipeline.

The following scores are hypothetical architectural judgments, not measured benchmarks or vendor rankings.

Scale: 1 = weak fit, 5 = strong fit.

| Criterion                       | Weight   | OLTP DB  | Warehouse | Plain lake | Lakehouse |
| ------------------------------- | -------- | -------- | --------- | ---------- | --------- |
| Large analytical scans          | 25%      | 2        | 5         | 3          | 5         |
| Diverse data ingestion          | 20%      | 2        | 3         | 5          | 5         |
| Transactional analytical tables | 20%      | 5        | 5         | 1          | 5         |
| BI and SQL convenience          | 15%      | 3        | 5         | 2          | 5         |
| Multi-engine data access        | 10%      | 2        | 3         | 5          | 4         |
| Independent compute scaling     | 10%      | 2        | 5         | 4          | 5         |
| **Weighted total**              | **100%** | **2.75** | **4.40**  | **3.15**   | **4.90**  |

Formula:

\\[ Score=\sum\_{i=1}^{n}w_i s_i \\]

01.252.53.755OLTP DBWarehousePlain lakeLakehouse

The lakehouse scores highest because we intentionally chose analytical and data engineering criteria.

If we evaluated customer-facing payment authorization using transaction latency, multi-record atomicity and operational concurrency, the weighting and result would be very different.

## **8.4 Architecture selection guide**

| Requirement                     | Recommended starting point   | Reason                                   |
| ------------------------------- | ---------------------------- | ---------------------------------------- |
| Account balance update          | OLTP database                | Low-latency transactional correctness    |
| ATM withdrawal                  | OLTP database                | Operational availability and concurrency |
| Monthly business reporting      | Warehouse or lakehouse       | Large-scale aggregation                  |
| Raw payment event retention     | Data lake                    | Flexible storage and replay              |
| Integrated historical reporting | Lakehouse or warehouse       | Governed historical analytical tables    |
| Fraud model training            | Lakehouse                    | Large-scale engineering and ML           |
| Online fraud decision lookup    | Operational serving system   | Predictable low-latency access           |
| Customer segmentation research  | Lakehouse                    | Large-scale transformations              |
| Archived documents              | Governed object storage      | Object lifecycle and retention           |
| Cross-engine analytical access  | Compatible open table format | Interoperability                         |

# **9. Enterprise banking scenarios**

# **9.1 Unified Banking Lakehouse — target architecture**

The operational source remains authoritative for posted banking transactions.

The analytical platform provides governed copies and derived datasets. It must not silently invent or alter accounting events.

## **9.2 Scenario A — End-of-day reconciliation**

At daily close:

1. Establish a consistent operational extraction boundary.
2. Obtain source counts and monetary control totals.
3. Ingest corresponding data into Bronze.
4. Resolve accepted transaction versions in Silver.
5. Publish eligible posted transactions to Gold.
6. Reconcile counts and amounts by reporting date and currency.
7. Record the source boundary and Gold table versions.
8. Release the report only after validation succeeds.

The comparison must use equivalent scopes and definitions.

Comparing a source snapshot from 23:59 with an analytical dataset containing later changes may produce incorrect reconciliation alerts.

## **9.3 Scenario B — Customer segment history**

Customer C001 becomes Premier on December 26.

Two legitimate queries are possible.

### **Historical reporting**

> How much did customers in the Retail segment transact when they were classified as Retail?

Use the historically effective customer dimension key.

### **Current-segment reporting**

> How much historical activity belongs to customers who are classified as Premier today?

Use the customer's current classification intentionally.

Both queries can be correct. They answer different business questions.

## **9.4 Scenario C — Fraud analytics**

A lakehouse can support:

- Historical transaction enrichment.
- Fraud feature engineering.
- Streaming aggregation.
- Device or account behavioral analysis.
- Model training and backtesting.
- Investigation datasets.

However, a customer-facing authorization system with a strict latency target may need a dedicated online serving architecture.

The analytical table need not be queried synchronously for every card payment.

## **9.5 Scenario D — Multi-currency reporting**

From Lesson 02, our synthetic data contains:

| Currency | Net flow  |
| -------- | --------- |
| SGD      | 480.0000  |
| USD      | −530.0000 |

Adding them directly gives −50 numerically, but the result has no valid currency interpretation.

Assume for illustration that USD 1 equals SGD 1.35 for the applicable transactions.

\\[ -530\times1.35=-715.50\text{ SGD} \\]

\\[ 480-715.50=-235.50\text{ SGD} \\]

Real conversion requires an approved FX convention, effective timestamp, rate type, accounting currency, appropriate rounding and the correct conversion date. A synthetic rate is not an actual exchange rate.

## **9.6 Scenario E — Reproducible published reports**

For a published December report, retain an analytical publication manifest such as:

```json
{
  "report_id": "BANKING-2026-12-26",
  "reporting_timezone": "Asia/Singapore",
  "source_boundary": "example-source-watermark",
  "table_versions": {
    "fact_transaction": 42,
    "dim_customer": 15,
    "exchange_rates": 7
  },
  "transformation_version": "example-git-commit",
  "reconciliation_status": "PASSED"
}
```

The numbers are illustrative, not versions from an actual Databricks workspace.

A report manifest helps establish which table snapshots, data boundaries and transformation logic contributed to a report.

Reproducibility still depends on retaining the required versions and files, or preserving approved archival snapshots independently.

# **10. Hands-on practical laboratories**

These laboratories reinforce the architecture and dimensional modeling concepts without requiring a knowledge assessment.

| Lab    | Objective                                       | Environment                  |
| ------ | ----------------------------------------------- | ---------------------------- |
| Lab 01 | Compare rowstore and columnstore                | SQL Server                   |
| Lab 02 | Build a miniature banking dimensional warehouse | Local Python and SQLite      |
| Lab 03 | Investigate Parquet and Delta storage           | Databricks                   |
| Lab 04 | Compare Delta snapshots                         | Databricks                   |
| Lab 05 | Make architectural decisions                    | Architecture decision record |

The local dimensional-modeling logic has been executed and validated. The SQL Server and Databricks examples are instructional laboratories to run in your own development environment; I have not executed them against a live SQL Server or Databricks workspace.

# **Lab 01 — Compare rowstore and columnstore access**

## **Objective**

Observe how physical storage changes query execution.

### **Step 1 — Create a rowstore table**

Run in a scratch SQL Server database.

```sql
CREATE TABLE dbo.L03_FactRowstore
(
    transaction_id BIGINT NOT NULL PRIMARY KEY,
    account_id INT NOT NULL,
    posted_date DATE NOT NULL,
    currency CHAR(3) NOT NULL,
    amount DECIMAL(20,4) NOT NULL
);
```

### **Step 2 — Generate synthetic transactions**

```sql
WITH Numbers AS
(
    SELECT TOP (1000000)
        ROW_NUMBER() OVER
        (
            ORDER BY (SELECT NULL)
        ) AS n
    FROM sys.all_objects AS a
    CROSS JOIN sys.all_objects AS b
)
INSERT INTO dbo.L03_FactRowstore
SELECT
    n,
    (n % 10000) + 1,
    DATEADD(
        DAY,
        n % 365,
        CONVERT(DATE, '2026-01-01')
    ),
    CASE
        WHEN n % 2 = 0 THEN 'SGD'
        ELSE 'USD'
    END,
    CAST((n % 10000) + 1 AS DECIMAL(20,4))
FROM Numbers;
```

The number of generated records depends on the number of rows exposed by the system catalog. Confirm the actual count.

### **Step 3 — Create an equivalent columnstore table**

```sql
SELECT *
INTO dbo.L03_FactColumnstore
FROM dbo.L03_FactRowstore;
```

```sql
CREATE CLUSTERED COLUMNSTORE INDEX
    CCI_L03_FactColumnstore
ON dbo.L03_FactColumnstore;
```

### **Step 4 — Enable diagnostics**

```sql
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
```

Enable the actual execution plan in SQL Server Management Studio.

### **Step 5 — Compare analytical queries**

```sql
SELECT
    currency,
    COUNT_BIG(*) AS transaction_count,
    SUM(amount) AS total_amount
FROM dbo.L03_FactRowstore
WHERE posted_date >= '2026-07-01'
GROUP BY currency;
```

```sql
SELECT
    currency,
    COUNT_BIG(*) AS transaction_count,
    SUM(amount) AS total_amount
FROM dbo.L03_FactColumnstore
WHERE posted_date >= '2026-07-01'
GROUP BY currency;
```

Compare:

| Metric                | Rowstore      | Columnstore   |
| --------------------- | ------------- | ------------- |
| Actual execution time | Record result | Record result |
| CPU time              | Record result | Record result |
| Logical reads         | Record result | Record result |
| Storage footprint     | Record result | Record result |
| Execution mode        | Record result | Record result |
| Aggregate operator    | Record result | Record result |

Do not clear a shared database server's buffer cache merely to run this comparison.

Repeat tests under comparable conditions, and confirm both queries return identical business totals.

# **Lab 02 — Build a miniature dimensional warehouse**

## **Objective**

Extend the Lesson 02 synthetic banking dataset into a historical analytical fact model.

We will use:

- Python.
- SQLite.
- 100 synthetic transactions.
- 10 accounts.
- 11 customer dimension versions.
- SGD and USD currencies.
- One SCD Type 2 customer change.
- Exact integer monetary arithmetic.

SQLite does not have the same fixed-point decimal implementation as SQL Server or Spark, so the laboratory represents money as integer units of 0.0001.

In the Databricks production model, we use appropriate fixed-point decimal types.

## **Step 1 — Create the analytical tables**

```python
import sqlite3

db = sqlite3.connect(":memory:")
db.execute("PRAGMA foreign_keys = ON")

db.executescript("""
CREATE TABLE dim_customer
(
    customer_key INTEGER PRIMARY KEY,
    customer_id TEXT NOT NULL,
    segment TEXT NOT NULL,
    valid_from TEXT NOT NULL,
    valid_to TEXT NOT NULL,
    UNIQUE(customer_id, valid_from)
);

CREATE TABLE dim_account
(
    account_id TEXT PRIMARY KEY,
    customer_id TEXT NOT NULL,
    currency TEXT NOT NULL
);

CREATE TABLE fact_transaction
(
    transaction_id TEXT PRIMARY KEY,

    account_id TEXT NOT NULL
        REFERENCES dim_account(account_id),

    customer_key INTEGER NOT NULL
        REFERENCES dim_customer(customer_key),

    report_date TEXT NOT NULL,
    currency TEXT NOT NULL,

    amount_units INTEGER NOT NULL,

    direction TEXT NOT NULL
        CHECK(direction IN ('CREDIT', 'DEBIT'))
);
""")
```

## **Step 2 — Populate accounts and customer history**

```python
for n in range(1, 11):
    customer_id = f"C{n:03}"
    account_id = f"A{n:03}"

    currency = "SGD" if n <= 5 else "USD"

    db.execute(
        "INSERT INTO dim_account VALUES (?, ?, ?)",
        (account_id, customer_id, currency)
    )

    valid_to = (
        "2026-12-26T00:00:00+00:00"
        if n == 1
        else "9999-12-31T00:00:00+00:00"
    )

    db.execute(
        "INSERT INTO dim_customer VALUES (?, ?, ?, ?, ?)",
        (
            n,
            customer_id,
            "RETAIL",
            "2026-01-01T00:00:00+00:00",
            valid_to
        )
    )

db.execute(
    "INSERT INTO dim_customer VALUES (?, ?, ?, ?, ?)",
    (
        11,
        "C001",
        "PREMIER",
        "2026-12-26T00:00:00+00:00",
        "9999-12-31T00:00:00+00:00"
    )
)
```

Customer C001 now has two historical dimension records.

## **Step 3 — Generate and resolve the transaction facts**

```python
from datetime import datetime, timedelta, timezone
from zoneinfo import ZoneInfo

for i in range(1, 101):
    account_number = (i - 1) % 10 + 1
    account_id = f"A{account_number:03}"

    posted_at = (
        datetime(
            2026,
            12,
            25 if i <= 50 else 26,
            1,
            tzinfo=timezone.utc
        )
        + timedelta(minutes=(i - 1) % 50)
    )

    posted_at_text = posted_at.isoformat()

    reporting_date = (
        posted_at
        .astimezone(ZoneInfo("Asia/Singapore"))
        .date()
        .isoformat()
    )

    customer_key, = db.execute("""
        SELECT c.customer_key
        FROM dim_customer AS c
        JOIN dim_account AS a
            ON a.customer_id = c.customer_id
        WHERE a.account_id = ?
          AND c.valid_from <= ?
          AND ? < c.valid_to
    """, (
        account_id,
        posted_at_text,
        posted_at_text
    )).fetchone()

    currency = (
        "SGD" if account_number <= 5 else "USD"
    )

    db.execute("""
        INSERT INTO fact_transaction
        VALUES (?, ?, ?, ?, ?, ?, ?)
    """, (
        f"L02-T{i:03}",
        account_id,
        customer_key,
        reporting_date,
        currency,
        i * 10000,
        "CREDIT" if i % 2 else "DEBIT"
    ))

db.commit()
```

The fixture follows the deterministic transaction pattern used in Lesson 02. It reconstructs the synthetic records rather than depending on the previous lesson's workspace files.

For production code, explicitly verify that a historical dimension lookup resolves exactly one matching record; `fetchone()` alone does not detect overlapping dimension versions.

## **Step 4 — Generate daily currency totals**

```python
rows = db.execute("""
    SELECT
        report_date,
        currency,
        COUNT(*) AS transaction_count,

        SUM(
            CASE
                WHEN direction = 'CREDIT'
                    THEN amount_units
                ELSE -amount_units
            END
        ) AS net_units

    FROM fact_transaction
    GROUP BY report_date, currency
    ORDER BY report_date, currency
""").fetchall()

for row in rows:
    print(row)
```

## **Actual validated laboratory results**

Fact records

# **100**

Accounts

# **10**

Customer versions

# **11**

### **Daily net transaction flow**

Native currency amounts, displayed separately.

SGD

USD

-400-200020040025 Dec26 Dec

| Reporting date    | Currency | Count   | Net flow  |
| ----------------- | -------- | ------- | --------- |
| 2026-12-25        | SGD      | 25      | 115.0000  |
| 2026-12-25        | USD      | 25      | −140.0000 |
| 2026-12-26        | SGD      | 25      | 365.0000  |
| 2026-12-26        | USD      | 25      | −390.0000 |
| **Total records** |          | **100** |           |

The results match the corresponding Lesson 02 reconciliation totals.

## **Step 5 — Investigate historical customer segmentation**

```python
result = db.execute("""
    SELECT
        c.segment,
        COUNT(*) AS transaction_count

    FROM fact_transaction AS f

    JOIN dim_customer AS c
        ON c.customer_key = f.customer_key

    WHERE f.account_id = 'A001'

    GROUP BY c.segment
    ORDER BY c.segment
""").fetchall()

print(result)
```

Actual results:

### **Account A001 — historical classification**

Retail

5 transactions

Premier

5 transactions

Each transaction resolves to the customer version effective at posting time.

Expected and actual validation:

```plaintext
PASS — 100 transaction fact records
PASS — Daily currency amount reconciliation
PASS — Foreign key integrity

Historical customer classification:
    PREMIER: 5
    RETAIL:  5
```

The local laboratory verifies the reduced dimensional model, not the complete production capstone.

## **Step 6 — Validate grain and temporal intervals**

Example data-quality checks:

```sql
SELECT transaction_id, COUNT(*)
FROM fact_transaction
GROUP BY transaction_id
HAVING COUNT(*) > 1;
```

Check overlapping customer validity intervals:

```sql
SELECT
    a.customer_id,
    a.customer_key,
    b.customer_key
FROM dim_customer AS a
JOIN dim_customer AS b
    ON a.customer_id = b.customer_id
   AND a.customer_key < b.customer_key
   AND a.valid_from < b.valid_to
   AND b.valid_from < a.valid_to;
```

Both checks should return zero rows for valid data.

These are pipeline integrity checks, not knowledge assessment questions.

# **Lab 03 — Investigate Parquet and Delta storage**

## **Objective**

Observe the difference between ordinary Parquet storage and a transactional Delta table.

Run in an authorized Databricks development environment.

```python
from pyspark.sql import functions as F

df = (
    spark.range(1, 101)
    .withColumn(
        "transaction_id",
        F.concat(
            F.lit("L03-T"),
            F.col("id").cast("string")
        )
    )
    .withColumn(
        "amount",
        F.col("id").cast("decimal(20,4)")
    )
    .withColumn(
        "currency",
        F.when(
            F.col("id") % 2 == 0,
            F.lit("SGD")
        ).otherwise(F.lit("USD"))
    )
    .select(
        "transaction_id",
        "amount",
        "currency"
    )
)
```

This produces a separate synthetic dataset specifically for the storage demonstration.

### **Write to Parquet**

Set `lab_root` to an authorized scratch volume or supported development storage location.

```python
parquet_path = f"{lab_root}/lesson03/plain_parquet"

(
    df.write
    .format("parquet")
    .mode("errorifexists")
    .save(parquet_path)
)
```

### **Write to Delta**

```python
(
    df.write
    .format("delta")
    .mode("errorifexists")
    .saveAsTable(
        "banking_lab.gold.l03_delta_demo"
    )
)
```

The ordinary Parquet dataset contains data files and may contain output marker files.

The Delta dataset has data files plus Delta table transaction metadata.

Inspect the Delta table:

```sql
DESCRIBE DETAIL
    banking_lab.gold.l03_delta_demo;
```

```sql
DESCRIBE HISTORY
    banking_lab.gold.l03_delta_demo;
```

The goal is to observe the difference between physical file encoding and logical transaction-aware table management.

# **Lab 04 — Delta versions and time travel**

Starting with the Delta demonstration table, confirm its initial version through `DESCRIBE HISTORY`.

```sql
SELECT COUNT(*)
FROM banking_lab.gold.l03_delta_demo;
```

Expected initial count:

```plaintext
100
```

Add one record:

```sql
INSERT INTO banking_lab.gold.l03_delta_demo
VALUES ('L03-T101', 101.0000, 'SGD');
```

Inspect the current count:

```sql
SELECT COUNT(*)
FROM banking_lab.gold.l03_delta_demo;
```

Expected:

```plaintext
101
```

Update the first transaction:

```sql
UPDATE banking_lab.gold.l03_delta_demo
SET amount = 999.0000
WHERE transaction_id = 'L03-T1';
```

Inspect history:

```sql
DESCRIBE HISTORY
    banking_lab.gold.l03_delta_demo;
```

For a newly created demonstration table with no additional commits, the history might correspond to:

| Version | Operation     | Row count | L03-T1 amount |
| ------- | ------------- | --------- | ------------- |
| 0       | Initial write | 100       | 1.0000        |
| 1       | Insert        | 101       | 1.0000        |
| 2       | Update        | 101       | 999.0000      |

Use the version numbers actually returned by your workspace.

```sql
SELECT *
FROM banking_lab.gold.l03_delta_demo
VERSION AS OF 0
WHERE transaction_id = 'L03-T1';
```

The historical result demonstrates that committed table state can differ from current table state.

Do not manually modify or delete transaction metadata files.

# **Lab 05 — Architecture decision record**

An engineering team should document why it selects an architecture, not just which product it selected.

### **ADR-003 — Banking analytical storage architecture**

| Field                           | Decision                                              |
| ------------------------------- | ----------------------------------------------------- |
| Status                          | Proposed for capstone                                 |
| Operational source of truth     | SQL Server                                            |
| Raw storage                     | Governed cloud object storage                         |
| Primary analytical table format | Delta Lake                                            |
| Compute platform                | Databricks                                            |
| Governance                      | Unity Catalog                                         |
| Silver modeling                 | Integrated business entities and transaction versions |
| Gold modeling                   | Kimball dimensional models                            |
| Gold default schema             | Star schema                                           |
| Historical attributes           | SCD Type 2 where required                             |
| Monetary representation         | Fixed-point decimal; preserve native currency         |
| Reporting time zone             | Asia/Singapore                                        |
| Historical reproducibility      | Publication manifests and approved retention          |
| Alternative table formats       | Evaluate Iceberg and Hudi for specific requirements   |

### **Rationale**

- Avoid exposing the operational ledger to large analytical workloads.
- Preserve raw historical transactions and ingestion evidence.
- Support incremental engineering and analytical processing.
- Provide shared, governed customer and account definitions.
- Deliver predictable reporting through dimensional models.
- Enable scalable fraud and risk analytics.

### **Accepted trade-offs**

- Additional ingestion and reconciliation complexity.
- Independent storage and compute create remote I/O considerations.
- Transactional table metadata requires maintenance.
- Historical dimensions require careful temporal logic.
- Analytical copies can become stale relative to the operational database.

This record becomes part of our continuing banking capstone architecture.

# **11. Troubleshooting, anti-patterns and production best practices**

## **11.1 Common architecture problems**

| Symptom                           | Likely architectural cause                             | Engineering response                                  |
| --------------------------------- | ------------------------------------------------------ | ----------------------------------------------------- |
| Slow ATM transactions             | Analytical scans competing with OLTP                   | Isolate analytical workloads                          |
| Duplicate monetary totals         | Incorrect fact grain or duplicate source versions      | Enforce grain and reconcile source versions           |
| Missing transactions in Gold      | Inner join dropped unmatched dimensions                | Validate coverage and quarantine unresolved records   |
| Report changes unexpectedly       | Current dimension used instead of historical dimension | Correct temporal join semantics                       |
| Slow Spark queries                | Excessive small files or poor pruning                  | Inspect file layout and scan statistics               |
| High shuffle cost                 | Large distributed join or poor key distribution        | Examine plans, skew and join strategies               |
| Failed concurrent writes          | Incompatible table operations                          | Inspect conflicts and retry safely                    |
| Different totals across platforms | Different cutoffs, currency rules or transformations   | Align business definitions and publication boundaries |
| Historical snapshots unavailable  | Required files removed by retention operations         | Review retention and archival architecture            |
| Sensitive data exposed            | Direct unmanaged access bypassing governance           | Control storage and catalog permissions               |

## **11.2 The small-file problem**

Suppose a pipeline processes 1 TiB of records.

### **Poor physical layout**

Average file size: 1 MiB.

\\[ N=\frac{1,048,576\text{ MiB}}{1\text{ MiB}} \\]

\\[ N=1,048,576\text{ files} \\]

### **Alternative layout**

Average file size: 256 MiB.

\\[ N=\frac{1,048,576}{256}=4,096\text{ files} \\]

### **Impact of average file size**

1 MiB average

# **1,048,576**

files

256 MiB average

# **4,096**

files

# **256× fewer files**

Assuming the same total physical data size.

Large numbers of files may increase:

- Metadata processing.
- File-opening overhead.
- Object storage requests.
- Task scheduling overhead.
- Query planning time.
- Maintenance complexity.

An appropriate file size is workload-dependent. The illustrated 256 MiB is not a universal Databricks recommendation.

There is also a cost to overly large files, particularly if they reduce useful parallelism or increase update amplification.

## **11.3 Dangerous anti-pattern — one folder per transaction**

```plaintext
transactions/
    transaction_id=T001/
    transaction_id=T002/
    transaction_id=T003/
    ...
```

For a billion transactions, this design could lead to an extremely large number of storage partitions and tiny files.

Prefer table layouts aligned with actual query patterns, data volumes and supported clustering mechanisms.

## **11.4 Dangerous anti-pattern — treating Parquet as a transactional table**

```python
spark.read.parquet(
    "/path/to/delta/table"
)
```

Reading the underlying Delta Parquet files directly can bypass the transaction metadata.

The result may include inactive files, duplicate records or logically deleted records.

Use the appropriate table-aware access method.

```python
spark.read.format("delta").load(
    "/authorized/path/to/delta/table"
)
```

Or preferably, for governed registered tables:

```python
spark.table(
    "banking_lab.silver.transactions"
)
```

## **11.5 Dangerous anti-pattern — using raw floats for money**

Avoid:

```python
amount = 0.1 + 0.2
```

Binary floating-point representation can introduce rounding behavior unsuitable for financial accounting.

Use appropriate fixed-point decimal types, explicit precision and scale, and established rounding rules.

Also verify how aggregation expands decimal precision and what happens on overflow.

## **11.6 Dangerous anti-pattern — mixing grains**

Incorrect:

```plaintext
fact_transaction

Individual account transactions
Daily account balances
Monthly customer totals
```

Combining different grains into one fact without a properly designed model makes aggregation ambiguous.

Prefer separate facts:

```plaintext
fact_transaction
fact_daily_account_balance
fact_monthly_customer_activity
```

Connect them through conformed dimensions and compatible aggregation logic.

## **11.7 Dangerous anti-pattern — joining fact tables directly**

Suppose an account has:

- 100 transaction rows.
- 30 daily balance rows.

Joining only by account ID can produce:

\\[ 100\times30=3,000\text{ rows} \\]

This join fan-out can dramatically overstate financial totals.

Aggregate each fact separately to a compatible common grain before combining metrics, where appropriate.

```plaintext
Transactions → aggregate account/date
Balances     → select account/date snapshot

Combine using compatible account/date keys
```

## **11.8 Production readiness checklist**

### **Banking architecture checklist**

0/16

**Data modeling**

Fact grain explicitly documented

Business and surrogate keys defined

Conformed dimensions established

Historical validity intervals checked

**Financial correctness**

Fixed-point monetary types used

Native currency preserved

Source versions correctly resolved

Source-to-Gold totals reconciled

**Storage and operations**

Transactional table format selected

File layout monitored

Retention and recovery requirements documented

Compute isolated from operational systems

**Governance and publication**

Sensitive data access controlled

Lineage and source boundaries recorded

Report publication versions captured

Failure and replay procedures documented

# **12. Key takeaways, official references and next lesson**

## **12.1 Lesson summary**

The most important architectural distinctions are:

| Concept                    | Remember                                                                       |
| -------------------------- | ------------------------------------------------------------------------------ |
| OLTP database              | Optimized for reliable operational transactions and selective access           |
| Data warehouse             | Optimized for integrated analytical workloads                                  |
| Data lake                  | Flexible storage for diverse datasets                                          |
| Lakehouse                  | Reliable analytical tables combined with scalable lake storage and compute     |
| Inmon                      | Enterprise integration and normalized analytical models                        |
| Kimball                    | Business-process facts and conformed dimensions                                |
| Star schema                | Central fact with descriptive dimensions                                       |
| Snowflake schema           | More normalized dimension hierarchies                                          |
| Grain                      | Exact business meaning of one fact row                                         |
| SCD Type 2                 | Historically effective descriptive attributes                                  |
| Parquet                    | Physical analytical file format                                                |
| Delta Lake                 | Transactional table format using Parquet and versioned metadata                |
| Iceberg                    | Snapshot and manifest-based open table format                                  |
| Hudi                       | Timeline and file-group-based table format, emphasizing incremental processing |
| Storage-compute separation | Allows persistent data and processing resources to scale independently         |
| Unity Catalog              | Central governance and metadata capabilities in Databricks                     |

## **12.2 Essential engineering mental model**

What is the operational truth?

SQL Server

Where does persistent analytical data live?

Cloud object storage

How are analytical values physically encoded?

Apache Parquet

Which data files belong to the committed table?

Delta Lake transaction metadata

What executes the analytical operations?

Spark, Photon and analytical compute

Who can access the datasets?

Unity Catalog and supporting security controls

How should analytical data represent the business?

Facts, dimensions, grain and historical modeling

Databricks is the platform that brings many of these responsibilities together.

It does not remove the need to understand them individually.

## **12.3 Official references**

The following documentation and specifications support the technical concepts in this lesson.

### **Databricks documentation**

1. [What is a data lakehouse?](https://docs.databricks.com/aws/en/lakehouse?utm_source=chatgpt.com)
2. [What is Delta Lake in Databricks?](https://docs.databricks.com/aws/en/delta?utm_source=chatgpt.com)
3. [ACID guarantees on Databricks](https://docs.databricks.com/aws/en/lakehouse/acid?utm_source=chatgpt.com)
4. [Databricks Certified Data Engineer Associate](https://www.databricks.com/learn/certification/data-engineer-associate?utm_source=chatgpt.com)
5. [Official Data Engineer Associate exam guide](https://www.databricks.com/sites/default/files/2025-08/databricks-certified-data-engineer-associate-exam-guide-25-3.pdf?utm_source=chatgpt.com)

The certification landing page is the preferred starting point for the applicable exam guide, as objectives and exam versions can change.

### **Open-source specifications**

6. [Delta Lake transaction log protocol](https://github.com/delta-io/delta/blob/master/PROTOCOL.md?utm_source=chatgpt.com)
7. [Apache Parquet concepts](https://parquet.apache.org/docs/concepts/?utm_source=chatgpt.com)
8. [Apache Parquet column chunks](https://parquet.apache.org/docs/file-format/data-pages/columnchunks/?utm_source=chatgpt.com)
9. [Apache Iceberg table specification](https://iceberg.apache.org/spec/?utm_source=chatgpt.com)
10. [Apache Iceberg reliability](https://iceberg.apache.org/docs/latest/reliability/?utm_source=chatgpt.com)
11. [Apache Hudi concepts](https://hudi.apache.org/docs/concepts/?utm_source=chatgpt.com)
12. [Apache Hudi table and query types](https://hudi.apache.org/docs/table_types/?utm_source=chatgpt.com)
13. [Apache Hudi timeline](https://hudi.apache.org/docs/timeline/?utm_source=chatgpt.com)

### **Microsoft and other platform documentation**

14. [SQL Server pages and extents architecture](https://learn.microsoft.com/en-us/sql/relational-databases/pages-and-extents-architecture-guide?utm_source=chatgpt.com)
15. [SQL Server index architecture and design guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-index-design-guide?utm_source=chatgpt.com)
16. [Azure Synapse dedicated SQL pool MPP architecture](https://learn.microsoft.com/en-us/azure/synapse-analytics/sql-data-warehouse/massively-parallel-processing-mpp-architecture?utm_source=chatgpt.com)
17. [Microsoft Fabric Data Warehouse](https://learn.microsoft.com/en-us/fabric/data-warehouse/data-warehousing?utm_source=chatgpt.com)
18. [Snowflake architecture and key concepts](https://docs.snowflake.com/en/user-guide/intro-key-concepts?utm_source=chatgpt.com)

### **Data warehouse engineering books**

| Book                                       | Authors                      | Recommended focus                               |
| ------------------------------------------ | ---------------------------- | ----------------------------------------------- |
| *Building the Data Warehouse*, 4th edition | W. H. Inmon                  | Enterprise data warehouse architecture          |
| *The Data Warehouse Toolkit*, 3rd edition  | Ralph Kimball and Margy Ross | Dimensional modeling                            |
| *Designing Data-Intensive Applications*    | Martin Kleppmann             | Storage, distributed processing and consistency |
| *Fundamentals of Data Engineering*         | Joe Reis and Matt Housley    | Data architecture and engineering lifecycle     |

Additional author-maintained resources:

- [Kimball Enterprise Data Warehouse Bus Architecture](https://www.kimballgroup.com/data-warehouse-business-intelligence-resources/kimball-techniques/kimball-data-warehouse-bus-architecture/?utm_source=chatgpt.com)
- [Kimball Enterprise Data Warehouse Bus Matrix](https://www.kimballgroup.com/data-warehouse-business-intelligence-resources/kimball-techniques/dimensional-modeling-techniques/enterprise-data-warehouse-bus-matrix/?utm_source=chatgpt.com)

## **12.4 Roadmap progress**

## **Databricks Data Engineering Master Roadmap v2.0**

Phase 01

# **3 / 80**

Lessons delivered

3.75% of the complete master roadmap

**Lesson 01 — Introduction to Data Engineering & the Modern Data Ecosystem**

Delivered

**Lesson 02 — OLTP, OLAP, Batch & Streaming Processing**

Delivered

**Lesson 03 — Databases, Data Warehouses, Data Lakes & Lakehouses**

Delivered — local dimensional-modeling results validated

**Lesson 04 — Cloud Object Storage Architecture: ADLS, S3 & GCS**

Next lesson

# **Next lesson — Lesson 04**

## **Cloud Object Storage Architecture: ADLS, S3 & GCS**

Now that we understand why lakehouses separate storage and compute, we need to investigate the storage infrastructure itself.

Lesson 04 will cover:

- Block storage vs file storage vs object storage.
- Distributed object storage internals.
- Azure Data Lake Storage Gen2.
- Azure Blob Storage.
- Hierarchical namespaces.
- Amazon S3 architecture.
- Google Cloud Storage.
- Object keys and metadata.
- Storage consistency guarantees.
- Atomic object operations.
- Durability vs availability.
- Replication and redundancy.
- Object storage request latency.
- Throughput, bandwidth and parallelism calculations.
- Storage partitioning and file organization.
- Small-file problems.
- Range requests and multipart uploads.
- Storage tiers and lifecycle management.
- Identity, credentials and managed access.
- Databricks storage credentials and external locations.
- Banking data retention and recovery architecture.
- Practical storage laboratories.

### **Reusable prompt for Lesson 04**

Start Lesson 04 — Cloud Object Storage Architecture: ADLS, S3 & GCS. Follow our Databricks Data Engineering Master Roadmap v2.0 and established 12-section learning standard. Teach me in full technical detail, including block, file and object storage internals, ADLS Gen2, hierarchical namespaces, S3, GCS, consistency models, durability, availability, replication, object metadata, request latency, throughput calculations, storage layout, small files, lifecycle management, security, Databricks integration, diagrams, SQL Server comparisons, enterprise banking scenarios, practical laboratories and official references. No knowledge assessment.

&#x20;Copy promptStart Lesson 04&#x20;

**Lesson 03 complete.**

The central engineering principle from this lesson is that choosing a storage platform requires understanding business grain, access patterns, physical storage, transactional guarantees, workload isolation and governance—not merely selecting the newest technology.
