# **Lesson 04 — Cloud Object Storage Architecture: ADLS, S3 & GCS**

Phase 01 — Data Engineering Fundamentals

Lesson 04 / 80

Master Roadmap v2.0

| Learning information    | Details                                                        |
| ----------------------- | -------------------------------------------------------------- |
| Difficulty              | Foundational to advanced engineering                           |
| Prerequisites           | Lessons 01–03                                                  |
| Estimated study time    | 7–10 hours, including laboratories                             |
| Primary technologies    | ADLS Gen2, Azure Blob Storage, Amazon S3, Google Cloud Storage |
| Databricks technologies | Delta Lake, Unity Catalog, Apache Spark                        |
| Database reference      | SQL Server                                                     |
| Capstone                | Unified Banking Lakehouse                                      |
| Certification relevance | Databricks architecture, ingestion and governance              |
| Knowledge assessment    | None                                                           |

In Lesson 03, we learned that a modern lakehouse separates persistent storage from analytical compute.

Today, we will investigate the infrastructure that makes this possible.

Our central question is:

> How can thousands of distributed compute tasks reliably and efficiently process petabytes of data without relying on a traditional database storage engine or locally attached disks?

The answer involves **distributed object storage, scalable metadata management, network-based data access, storage redundancy and transactional table protocols.**

Understanding these mechanisms is essential for diagnosing Databricks performance problems, designing reliable ingestion pipelines and managing production data platforms.

# **1. Learning objectives, prerequisites and certification relevance**

## **1.1 Learning objectives**

By the end of this lesson, you should understand the following engineering concepts.

| Knowledge area          | Detailed learning objectives                                                           |
| ----------------------- | -------------------------------------------------------------------------------------- |
| Storage fundamentals    | Block storage, file storage, object storage, storage access protocols                  |
| Storage internals       | API gateways, metadata indexes, object placement, distributed storage nodes            |
| Distributed consistency | Strong consistency, eventual consistency, atomic object operations, conditional writes |
| Storage reliability     | Replication, erasure coding, checksums, durability, availability                       |
| Disaster recovery       | Failure domains, regional redundancy, replication lag, RPO and RTO                     |
| Cloud infrastructure    | ADLS Gen2, Azure Blob Storage, S3, GCS                                                 |
| Storage performance     | Request latency, throughput, IOPS, concurrency, range reads                            |
| Data layout             | Partitioning, file sizes, pruning, compaction, metadata overhead                       |
| Databricks integration  | ABFS, Unity Catalog, storage credentials, external locations, volumes                  |
| Enterprise engineering  | Data residency, lifecycle policies, sensitive data protection, auditability            |

## **1.2 Prerequisites**

| Previous lesson                                       | Knowledge applied today                                          |
| ----------------------------------------------------- | ---------------------------------------------------------------- |
| Lesson 01 — Modern Data Ecosystem                     | Understanding storage within enterprise data architectures       |
| Lesson 02 — OLTP, OLAP, Batch & Streaming             | Understanding different data access patterns                     |
| Lesson 03 — Databases, Warehouses, Lakes & Lakehouses | Understanding Parquet, Delta Lake and storage-compute separation |

Your previous SQL Server internals, database reliability engineering and distributed systems studies will also be useful.

In particular, we will distinguish familiar database concepts such as page I/O, write-ahead logging, replication and recovery from their object storage equivalents.

## **1.3 Certification relevance**

This lesson supports the Databricks Associate certification topics related to:

- Platform architecture.
- Data ingestion.
- External data access.
- Compute and storage separation.
- Unity Catalog.
- Governance and security.
- Performance optimization.

Detailed storage calculations, erasure coding and failure-domain analysis extend beyond basic certification preparation. They are included because our roadmap prioritizes engineering fundamentals.

# **2. Fundamental concepts and terminology**

## **2.1 Three fundamental storage architectures**

## **Block storage**

B0

B1

B2

B3

B4

B5

Data is accessed through addressable blocks on a storage device.

Examples: Azure Managed Disks, Amazon EBS, Google Persistent Disk.

## **File storage**

&#x20;finance/

&#x20;2026/

&#x20;report.csv

Data is accessed through files, directories and filesystem operations.

Examples: Azure Files, Amazon EFS, Google Filestore.

## **Object storage**

Object A

Key + data

Object B

Key + data

Object C

Key + data

Data is accessed by object identifier through a storage service API.

Examples: ADLS Gen2, Amazon S3, Google Cloud Storage.

## **2.2 Block storage**

Block storage presents a logical device to an operating system.

The storage device exposes logical block addresses:

```plaintext
Logical device
    Block 0
    Block 1
    Block 2
    Block 3
    ...
```

The operating system, filesystem or database engine determines how records are organized within those blocks.

Block storage is suitable for:

- Database data files.
- Transaction log files.
- Virtual machine operating systems.
- Workloads requiring frequent random reads and writes.
- Low-latency persistent storage.

SQL Server, for example, manages its own 8 KiB database pages within database files that ultimately reside on underlying storage.

## **2.3 File storage**

File storage provides a filesystem-oriented interface.

Applications operate on:

- Directory names.
- File names.
- File descriptors.
- Permissions.
- File offsets.
- File locks.
- Rename operations.

Common access protocols include SMB and NFS.

```plaintext
/finance/transactions/2026/december.csv
```

A database engine may access file storage if the deployment and protocol support its required I/O and durability semantics.

## **2.4 Object storage**

Object storage exposes a different abstraction.

Each stored object has:

1. An object key or identifier.
2. A data payload.
3. System metadata.
4. Optional custom metadata.
5. A version or generation identifier when supported.

For example:

```plaintext
Bucket: banking-raw
Key: transactions/2026/12/26/batch-001.parquet

Payload:
    Binary Parquet file

Metadata:
    Content type
    Object size
    Last modified time
    ETag
    Checksums
    Storage class
```

Rather than issuing a physical disk write, an application sends a request to the storage service.

```plaintext
PUT object
GET object
HEAD object
DELETE object
LIST objects
```

Object storage implementations may support additional operations, but the general object-storage model should not be treated as a conventional block device.

## **2.5 Storage architecture comparison**

| Property              | Block                        | File                      | Object                                                            |
| --------------------- | ---------------------------- | ------------------------- | ----------------------------------------------------------------- |
| Access unit           | Block                        | File                      | Object                                                            |
| Primary addressing    | Logical block address        | Filesystem path           | Bucket/container and key                                          |
| In-place updates      | Natural                      | Common                    | Generally whole-object replacement or service-specific operations |
| Network protocols     | Block-oriented protocols     | SMB, NFS                  | HTTPS and storage APIs                                            |
| Database suitability  | Excellent for database files | Depends on implementation | Generally unsuitable for conventional page-based database files   |
| Typical scaling model | Provisioned device capacity  | Distributed filesystem    | Large distributed object service                                  |
| Analytical data lakes | Less common                  | Possible                  | Primary modern approach                                           |
| Metadata ownership    | Filesystem/database          | Filesystem service        | Object storage service                                            |

## **2.6 Important storage terminology**

| Term           | Definition                                                             |
| -------------- | ---------------------------------------------------------------------- |
| Bucket         | Top-level object container in S3 and GCS                               |
| Container      | Azure Blob Storage grouping of objects                                 |
| Object key     | Identifier used to locate an object                                    |
| Prefix         | Leading characters shared by object keys                               |
| Namespace      | Logical organization of storage identifiers                            |
| Metadata       | Attributes describing an object                                        |
| ETag           | Service-provided identifier usable in supported conditional operations |
| Generation     | GCS identifier representing an object data version                     |
| IOPS           | Input/output operations per second                                     |
| Throughput     | Amount of data transferred per unit of time                            |
| Latency        | Elapsed time required to complete an operation                         |
| Durability     | Protection against permanent data loss or corruption                   |
| Availability   | Ability to access the storage service or data                          |
| Replication    | Maintaining redundant representations or copies                        |
| Failure domain | Infrastructure sharing a potential failure boundary                    |
| Erasure coding | Encoding data into recoverable data and parity fragments               |
| Data residency | Geographic location of stored data                                     |
| RPO            | Maximum tolerable data loss measured in time                           |
| RTO            | Target time to restore service                                         |

# **3. Problem statement — Why cloud object storage exists**

## **3.1 The limits of traditional storage at analytical scale**

Suppose our bank begins with a SQL Server transactional database containing 20 TB of data.

Over several years, the analytical platform must additionally store:

- Customer activity.
- Transaction event history.
- Payment messages.
- Application telemetry.
- Historical snapshots.
- Fraud training datasets.
- Document metadata.
- Regulatory reporting datasets.
- Reprocessed analytical tables.

The analytical storage requirement could grow much faster than the operational database.

If the analytical system were tied to a single server or storage device, expansion would require increasingly difficult capacity planning and infrastructure upgrades.

## **3.2 Traditional versus disaggregated architecture**

## **Traditional database deployment**

Database engine

CPU and memory

Database files and disks

Database compute and storage are managed as part of a particular deployment.

## **Lakehouse deployment**

ETL

BI

ML

Network + storage API

Shared object storage

Persistent data and analytical compute can scale independently.

SQL Server can also run on networked or disaggregated storage in supported configurations. The distinction here is between database page-oriented access and distributed analytical object access, not simply where the disks are physically located.

## **3.3 Worked calculation — banking data growth**

Assume our bank generates:

- 50 million transaction records per day.
- 500 bytes per source record.
- 365 days of retention per year.

Daily logical volume:

\\[ 50,000,000\times500=25,000,000,000\text{ bytes} \\]

That is **25 GB per day** using decimal units.

Annual logical volume:

\\[ 25\times365=9,125\text{ GB} \\]

Approximately 9.125 TB per year.

Now assume the complete banking platform includes payment events, telemetry, historical versions and transformations, resulting in an illustrative analytical data multiplier of 6.

\\[ 9.125\times6=54.75\text{ TB per year} \\]

With five years of retained data:

\\[ 54.75\times5=273.75\text{ TB} \\]

This excludes compression, physical storage redundancy, independent backups and future growth.

### **Banking storage capacity calculator**

Daily events (millions)

50M

Average event size

500 bytes

Analytical data multiplier

6×

Retention period

5 years

Raw daily ingestion

# **25 GB**

Annual analytical growth

# **54.75 TB**

Estimated retained logical data

# **273.75 TB**

Illustrative decimal units, constant ingestion, no compression or deletion before the specified retention period.

Object storage makes it possible to scale this persistent capacity without provisioning equivalent database compute continuously.

# **4. Architecture and internal mechanisms**

# **4.1 Traditional database storage internals**

To understand cloud object storage, begin with a familiar SQL Server read operation.

```sql
SELECT balance
FROM dbo.Accounts
WHERE account_id = 10001;
```

An illustrative execution path is:

\#chatgpt-mermaid-\_r_6b3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6b3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6b3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6b3\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6b3\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6b3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6b3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6b3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6b3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6b3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6b3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6b3\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6b3\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6b3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6b3\_ p{margin:0;}#chatgpt-mermaid-\_r_6b3\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6b3\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6b3\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6b3\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6b3\_ .label text,#chatgpt-mermaid-\_r_6b3\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6b3\_ .node rect,#chatgpt-mermaid-\_r_6b3\_ .node circle,#chatgpt-mermaid-\_r_6b3\_ .node ellipse,#chatgpt-mermaid-\_r_6b3\_ .node polygon,#chatgpt-mermaid-\_r_6b3\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6b3\_ .rough-node .label text,#chatgpt-mermaid-\_r_6b3\_ .node .label text,#chatgpt-mermaid-\_r_6b3\_ .image-shape .label,#chatgpt-mermaid-\_r_6b3\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6b3\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6b3\_ .rough-node .label,#chatgpt-mermaid-\_r_6b3\_ .node .label,#chatgpt-mermaid-\_r_6b3\_ .image-shape .label,#chatgpt-mermaid-\_r_6b3\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6b3\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6b3\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6b3\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6b3\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6b3\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6b3\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6b3\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6b3\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6b3\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6b3\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6b3\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6b3\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6b3\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6b3\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6b3\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6b3\_ .icon-shape,#chatgpt-mermaid-\_r_6b3\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6b3\_ .icon-shape p,#chatgpt-mermaid-\_r_6b3\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6b3\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6b3\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6b3\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6b3\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6b3\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6b3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6b3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6b3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6b3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6b3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6b3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6b3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6b3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6b3\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6b3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6b3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6b3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6b3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6b3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6b3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6b3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6b3\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6b3\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6b3\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6b3\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6b3\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6b3\_ .node rect,#chatgpt-mermaid-\_r_6b3\_ .node circle,#chatgpt-mermaid-\_r_6b3\_ .node ellipse,#chatgpt-mermaid-\_r_6b3\_ .node polygon,#chatgpt-mermaid-\_r_6b3\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6b3\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6b3\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6b3\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6b3\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6b3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL statementQuery processorB+ tree index seekBuffer poolPage cached?Read memory pageFilesystem and storage I/OBlock storage deviceReturn resultYesNo

SQL Server controls how logical tables correspond to physical database pages.

When updating an existing record, the storage engine may modify a page already present in its buffer pool. Transaction logging establishes the necessary recovery guarantees before the dirty page is later written to persistent storage.

This architecture depends on its supported storage interface providing appropriate.

- Random I/O.
- Write ordering and durability guarantees.
- Read/write semantics.
- Error reporting.
- Filesystem behavior.

An ordinary cloud object storage API does not directly provide all the characteristics required by this database storage model.

## **4.1.1 Database pages vs analytical objects**

| Property                       | SQL Server                               | Cloud object storage                                       |
| ------------------------------ | ---------------------------------------- | ---------------------------------------------------------- |
| Application-level storage unit | Database page                            | Object                                                     |
| Typical unit size              | 8 KiB page                               | Bytes to very large objects                                |
| Addressing                     | File ID and page ID                      | Object key                                                 |
| Modification                   | In-place page updates are possible       | Whole object replacement is common                         |
| Recovery                       | WAL, checkpoints and recovery algorithms | Redundant storage and object publication semantics         |
| Cache                          | Database buffer pool                     | Client caches, service caches, OS and compute-local caches |
| Typical operation              | Read or modify records                   | Read, write or retrieve objects                            |

As an analytical example, a transaction table might be stored as 100 immutable Parquet objects instead of as a single database file containing billions of mutable pages.

This is an important architectural foundation of Delta Lake.

# **4.2 Distributed object storage architecture**

Cloud providers do not disclose every detail of their internal implementations.

The following diagram represents a **generalized distributed object-store architecture**, not a claim that ADLS, S3 and GCS implement identical internal components.

The architecture typically needs to solve several separate problems.

## **4.2.1 Front-end request processing**

The front end receives client requests such as:

```http
GET /transactions/2026/12/26/batch-001.parquet
```

Potential processing stages:

1. Establish a secure network connection.
2. Authenticate the caller.
3. Authorize the requested operation.
4. Resolve the bucket or container.
5. Identify the relevant object metadata.
6. Locate and retrieve the data.
7. Return the response.

Connections may be reused to avoid performing connection establishment independently for every request.

## **4.2.2 Metadata management**

An internally scalable object service needs to resolve potentially billions of object keys.

Conceptually, its metadata index may maintain mappings such as:

```plaintext
(container, object_key)
    → object version
    → object length
    → object metadata
    → data identifiers or placement references
```

The index itself must be scalable and reliable.

A distributed metadata service might partition work by:

- Ranges of object keys.
- Hashes of object identifiers.
- Bucket or account boundaries.
- Dynamically assigned partitions.

The exact algorithms vary by provider.

There is no requirement that all object names be stored in one gigantic central index.

## **4.2.3 Data placement**

A logical object can be represented internally by:

- Copies across multiple storage devices.
- Chunks distributed between storage nodes.
- Erasure-coded fragments.
- Other redundant storage representations.

From the client's perspective, the object remains a single logical entity.

```plaintext
Logical object: transactions.parquet
                       │
             Object storage service
                       │
        ┌──────────────┼──────────────┐
        ▼              ▼              ▼
     Fragment A     Fragment B     Fragment C
```

Managing device failures, replacing failed nodes and relocating data is generally the responsibility of the managed service.

The data engineer still needs to select appropriate regional, redundancy, security and recovery configurations.

## **4.2.4 Metadata path versus data path**

An analytical query may perform many metadata operations before reading actual business data.

For example:

```plaintext
List objects
    ↓
Inspect file metadata
    ↓
Read table metadata
    ↓
Select relevant objects
    ↓
Read data ranges
```

A workload can therefore become metadata-bound even if it processes relatively little data.

This explains why a dataset containing millions of tiny files can be slower than a dataset of the same total size organized into fewer, appropriately sized files.

# **4.3 Object write and read mechanisms**

## **4.3.1 Conceptual PUT operation**

Distributed data storageMetadata serviceStorage front endClientDistributed data storageMetadata serviceStorage front endClient#chatgpt-mermaid-\_r_6bq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6bq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6bq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6bq\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6bq\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6bq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6bq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6bq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6bq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6bq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6bq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6bq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6bq\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6bq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6bq\_ p{margin:0;}#chatgpt-mermaid-\_r_6bq\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_6bq\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6bq\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6bq\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6bq\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6bq\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_6bq\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6bq\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6bq\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6bq\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6bq\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6bq\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6bq\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6bq\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_6bq\_ .labelText,#chatgpt-mermaid-\_r_6bq\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6bq\_ .loopText,#chatgpt-mermaid-\_r_6bq\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6bq\_ .sectionTitle,#chatgpt-mermaid-\_r_6bq\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6bq\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_6bq\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6bq\_ .noteText,#chatgpt-mermaid-\_r_6bq\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_6bq\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6bq\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6bq\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6bq\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_6bq\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_6bq\_ .actor-man circle,#chatgpt-mermaid-\_r_6bq\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_6bq\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6bq\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6bq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6bq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6bq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6bq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6bq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6bq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6bq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6bq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6bq\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6bq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6bq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6bq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6bq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6bq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6bq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6bq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6bq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}PUT key + dataAuthenticate and authorizeStore data and required redundancyRequired durability condition satisfiedPublish committed object metadataObject publication confirmedSuccess

This is a conceptual sequence. Real providers may pipeline operations, coordinate metadata and data differently, or use different commit protocols.

A successful write means the service has met its documented write guarantees. It does not necessarily mean all optional asynchronous cross-region copies have finished.

## **4.3.2 Conceptual GET operation**

```plaintext
GET bucket/key
       │
       ▼
Resolve object metadata
       │
       ▼
Locate committed data
       │
       ▼
Retrieve required bytes
       │
       ▼
Verify integrity as applicable
       │
       ▼
Return response
```

Object services generally support retrieving an entire object or a selected byte range.

Range reads are especially important for Apache Parquet.

## **4.3.3 Object overwrite**

Suppose:

```plaintext
transactions/batch-001.json
```

contains 10,000 records.

A conventional object overwrite might create a new complete representation for that key.

The application should not assume it can modify an arbitrary eight-byte field in the middle of a Parquet object using database-style page updates.

Some services and bucket types expose append, offset-write, block staging or additional filesystem operations. These are service-specific and must not be assumed portable.

# **4.4 Replication internals**

Replication maintains multiple redundant copies or representations so that a device failure does not necessarily result in data loss.

## **4.4.1 Three-copy replication**

For replication factor \\(r\\), logical data size \\(D\\):

\\[ S\_{\text{physical}}=rD \\]

If \\(r=3\\), a logical dataset of 20 TB requires approximately 60 TB of underlying replicated data, ignoring additional overhead.

This is an internal capacity illustration. Customers of managed object storage are generally billed according to the service's product and pricing model, not by independently multiplying their logical stored bytes by the hidden replication factor.

## **4.4.2 Synchronous replication**

The service waits until its required synchronous redundancy condition is met before acknowledging a write.

Advantages:

- Reduced exposure to certain immediate failure scenarios.
- Multiple redundant representations available before acknowledgment.

Trade-offs:

- Potential additional write latency.
- Coordination between failure domains.
- Dependence on the availability of the required participants.

## **4.4.3 Asynchronous replication**

The primary service acknowledges a write before optional secondary replication finishes.

```plaintext
Primary write acknowledged
          │
          ▼
Asynchronous replication queue
          │
          ▼
Secondary region
```

Advantages:

- Avoids including all cross-region network delay in each source write.
- Enables geographic redundancy.

Trade-offs:

- Replication lag.
- Potential loss of recent unreplicated changes during catastrophic failure.
- Secondary storage may not yet contain a complete analytical dataset.

This distinction will be critical when we discuss disaster recovery for Delta tables.

# **4.5 Erasure coding**

Replicating every object three times consumes significant physical capacity.

Erasure coding provides another approach.

A conceptual \\(k+m\\) erasure-coded object is divided into:

- \\(k\\) data fragments.
- \\(m\\) parity fragments.

In a suitable maximum-distance-separable code, any \\(k\\) surviving fragments can reconstruct the original data.

## **4.5.1 Example: 6+3 encoding**

### **Erasure coding — 6 data + 3 parity fragments**

Educational failure simulator; each selected loss removes one fragment.

Data 1

Lost

Data 2

Lost

Data 3

Available

Data 4

Available

Data 5

Available

Data 6

Available

Parity 1

Available

Parity 2

Available

Parity 3

Available

Lost fragments

## **2**

Recoverable

7 surviving fragments; 6 required.

For 6+3 encoding:

\\[ \text{Storage overhead factor}=\frac{k+m}{k} \\]

\\[ =\frac{6+3}{6}=1.5 \\]

A logical 100 TB dataset requires approximately:

\\[ 100\times1.5=150\text{ TB} \\]

Compare with three-copy replication:

| Method                 | Logical data | Illustrative physical data |
| ---------------------- | ------------ | -------------------------- |
| Three-copy replication | 100 TB       | 300 TB                     |
| 6+3 erasure coding     | 100 TB       | 150 TB                     |

Erasure coding may introduce additional encoding, decoding and repair costs. Surviving a certain number of missing fragments does not automatically translate to surviving a specific number of whole regions.

Placement matters.

Google Cloud publicly documents its use of erasure coding, redundant storage and integrity verification. Exact parameter selection should not be inferred from the educational 6+3 example.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.cloud.google.com\&sz=32)

docs.cloud.google.com



## **4.5.2 Checksums and integrity verification**

Redundancy is not enough if corruption goes undetected.

A checksum can help detect corruption during transmission or storage.

```plaintext
Original bytes
      │
      ▼
Calculate checksum
      │
      ▼
Store object + checksum
      │
      ▼
Retrieve object later
      │
      ▼
Recalculate and compare
```

A storage service may periodically validate stored data and repair damaged representations using redundant fragments or copies.

A data engineer should distinguish:

- Accidental corruption detection.
- Cryptographic content verification.
- Authentication and authorization.
- Tamper-evident audit trail.
- Independent backups.

These are related but not interchangeable protections.

Never assume an ETag is necessarily an MD5 checksum of the entire object. Multipart uploads, encryption and provider-specific implementations can affect its meaning.

# **5. Detailed technical explanation**

# **5.1 Consistency models**

Consistency determines which values a client may observe after changes to stored data.

## **5.1.1 Strong read-after-write consistency**

Consider:

```plaintext
Client A writes object X = 100
Client A receives success
Client B subsequently reads X
```

Under documented strong read-after-write semantics, the subsequent read should see the successful committed update, unless another relevant write has intervened.

## **5.1.2 Eventual consistency**

Under eventual consistency, a subsequent read might temporarily return older data.

```plaintext
Write new version
       ↓
Primary representation updated
       ↓
Secondary representation still older
       ↓
Replication converges
```

An eventually consistent system requires careful handling of stale reads and delayed visibility.

An important correction to older data engineering learning materials:

**Modern general-purpose Amazon S3, Azure Blob Storage at its primary endpoint, and GCS provide strong consistency for their documented core object operations.**

It is incorrect to broadly claim that all cloud object storage is eventually consistent.

However, asynchronous replicas, configuration changes, caches and some authorization changes may have different guarantees.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.aws.amazon.com\&sz=32)

Amazon Simple Storage Service+2



## **5.1.3 Consistency comparison**

| Operation                            | Azure Blob / ADLS primary | Amazon S3                | Google Cloud Storage     |
| ------------------------------------ | ------------------------- | ------------------------ | ------------------------ |
| Read after successful object create  | Strong                    | Strong                   | Strong                   |
| Read after successful overwrite      | Strong                    | Strong                   | Strong                   |
| Core object listing                  | Strong                    | Strong                   | Strong                   |
| Object deletion visibility           | Strong at primary         | Strong                   | Strong                   |
| Independent asynchronous replica     | Replication lag possible  | Replication lag possible | Replication lag possible |
| General multi-object transaction     | Not inherent              | Not inherent             | Not inherent             |
| Permission/configuration propagation | Service-specific          | Service-specific         | Service-specific         |

These statements describe core storage behavior. A client-side cache, application-level replica or separate catalog may introduce additional visibility delays.

## **5.1.4 Linearizability versus database serializability**

From your distributed systems studies, recall that these concepts are different.

| Property           | Meaning                                                                          |
| ------------------ | -------------------------------------------------------------------------------- |
| Linearizability    | Individual operations appear to occur atomically in a real-time-compatible order |
| Serializability    | Concurrent transactions produce an outcome equivalent to some serial execution   |
| Snapshot isolation | Reads observe a consistent snapshot, with defined write-conflict rules           |
| Read-after-write   | A read following a successful write observes the appropriate updated state       |

A provider documenting strong object consistency does not automatically guarantee serializable transactions spanning arbitrary objects.

That is exactly why a lakehouse still needs transactional table metadata.

# **5.2 Atomic object operations versus atomic table operations**

Suppose a bank stores a logical transaction dataset in two objects:

```plaintext
transactions/
    part-a.parquet
    part-b.parquet
```

A pipeline rewrites both objects.

```plaintext
Old table:
    A1 + B1

New table:
    A2 + B2
```

Even if each object overwrite is atomic, an independent reader can potentially observe:

```plaintext
A2 + B1
```

The reader sees a mixture of old and new logical table states.

### **Multi-object atomicity problem**

Before update

Complete state

A1

B1

Between object writes

Mixed state

A2

B1

After both writes

Complete state

A2

B2

The solution is a table-aware commit protocol.

## **5.2.1 Immutable files and metadata publication**

A simplified Delta-style design:

```plaintext
Step 1: Existing snapshot references A1 and B1

Step 2: Writer creates new objects A2 and B2

Step 3: Writer validates transaction

Step 4: Commit metadata publishes A2 and B2

Step 5: New table snapshot becomes visible
```

Until the commit is successfully published, table-aware readers continue using the previously committed snapshot.

The presence of A2 and B2 in storage does not itself make them part of the table.

This is one of the most important concepts in modern lakehouse engineering.

# **5.3 Conditional writes and optimistic concurrency**

Consider two workers independently updating an object representing publication metadata.

```plaintext
Current object version: 17

Worker A reads version 17.
Worker B reads version 17.

Worker A publishes version 18.
Worker B attempts to publish its own update.
```

Without concurrency control, Worker B could overwrite Worker A's result.

## **5.3.1 Compare-and-swap concept**

A conditional update means:

> Replace this object only if its current identity still matches the identity I originally read.

Conceptually:

\\[ CAS(key,expected,new) \\]

Succeeds only when the current object version matches `expected`.

Object serviceWriter BWriter AObject serviceWriter BWriter A#chatgpt-mermaid-\_r_6f4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6f4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6f4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6f4\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6f4\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6f4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6f4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6f4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6f4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6f4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6f4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6f4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6f4\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6f4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6f4\_ p{margin:0;}#chatgpt-mermaid-\_r_6f4\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_6f4\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6f4\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6f4\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6f4\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6f4\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_6f4\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6f4\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6f4\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6f4\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6f4\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6f4\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6f4\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6f4\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_6f4\_ .labelText,#chatgpt-mermaid-\_r_6f4\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6f4\_ .loopText,#chatgpt-mermaid-\_r_6f4\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6f4\_ .sectionTitle,#chatgpt-mermaid-\_r_6f4\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6f4\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_6f4\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6f4\_ .noteText,#chatgpt-mermaid-\_r_6f4\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_6f4\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6f4\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6f4\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6f4\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_6f4\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_6f4\_ .actor-man circle,#chatgpt-mermaid-\_r_6f4\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_6f4\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6f4\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6f4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6f4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6f4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6f4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6f4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6f4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6f4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6f4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6f4\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6f4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6f4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6f4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6f4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6f4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6f4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6f4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6f4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Read metadata and token E17Read metadata and token E17Conditional update using E17Success, new token E18Conditional update using E17Precondition failedRead latest state

## **5.3.2 Provider-specific mechanisms**

| Provider             | Conditional update mechanism                                       |
| -------------------- | ------------------------------------------------------------------ |
| Azure Blob Storage   | ETag and `If-Match`                                                |
| Amazon S3            | Supported conditional requests using `If-Match` or `If-None-Match` |
| Google Cloud Storage | Generation and metageneration preconditions                        |

For example, GCS can use a generation-match value of zero to require that no live object exists at the destination before the upload proceeds.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.cloud.google.com\&sz=32)

docs.cloud.google.com



Azure also provides leases for supported pessimistic concurrency scenarios.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



These mechanisms are building blocks for reliable distributed applications.

They are not a replacement for the Delta Lake or Iceberg transaction protocol.

## **5.3.3 Unknown write outcomes**

Consider:

```plaintext
Client sends PUT.
Storage successfully commits object.
Network connection fails before response arrives.
Client receives timeout.
```

Did the write succeed?

The client cannot infer the result from the timeout alone.

A safe retry strategy may require:

- Stable operation identifiers.
- Conditional writes.
- Reading the current version.
- Content verification.
- Idempotent operation design.
- Reconciliation of ambiguous outcomes.

This is similar to an unknown commit outcome in a transactional database.

Blindly retrying an append-style business operation can duplicate data.

# **5.4 Durability and availability**

These are frequently confused.

## **Durability**

Will the stored data remain intact over time?

Protection against permanent loss or corruption.

## **Availability**

Can I access the stored data right now?

Successful access when an application needs it.

A storage system can be temporarily unavailable while the underlying data remains safely preserved.

Conversely, an available application might be serving data that has already suffered unrecoverable loss elsewhere.

## **5.4.1 Availability mathematics**

For a time-based availability measure:

\\[ A=\frac{\text{Available time}}{\text{Total time}} \\]

For an assumed 365-day year:

\\[ T=365\times24\times60=525,600\text{ minutes} \\]

Illustrative allowable downtime:

\\[ D=T(1-A) \\]

| Availability | Annual equivalent downtime      |
| ------------ | ------------------------------- |
| 99%          | 3 days, 15 hours, 36 minutes    |
| 99.9%        | 8 hours, 45 minutes, 36 seconds |
| 99.95%       | 4 hours, 22 minutes, 48 seconds |
| 99.99%       | 52 minutes, 33.6 seconds        |
| 99.999%      | 5 minutes, 15.36 seconds        |

### **Availability and downtime calculator**

99%

99.9%

99.95%

99.99%

99.999%

30-day month

# **4.32 min**

365-day year

# **52.56 min**

Time-based mathematical illustration. Actual cloud storage SLA calculations may use successful requests, monthly measurement periods and defined exclusions.

## **5.4.2 Durability mathematics**

Consider advertised annual object durability of:

\\[ D=99.999999999\\%=1-10^{-11} \\]

This is commonly called eleven nines of durability.

Under a simplified homogeneous per-object loss-probability model:

\\[ P(\text{loss})=10^{-11} \\]

For one billion stored objects:

\\[ E(\text{lost objects})=10^9\times10^{-11}=0.01 \\]

This is a statistical expectation, not a prediction that one object will disappear exactly every 100 years.

Real loss events may be correlated. Provider durability figures also depend on their documented service assumptions.

Durability does not guarantee protection against authorized accidental deletion, malicious credentials, incorrect lifecycle configuration or application corruption.

## **5.4.3 End-to-end availability**

Our analytical pipeline depends on several services.

Suppose, illustratively:

- Databricks compute availability: 99.95%.
- Storage availability: 99.99%.
- Required identity-service availability: 99.99%.

If these dependencies were independent and all three were required simultaneously:

\\[ A\_{\text{pipeline}}=0.9995\times0.9999\times0.9999 \\]

\\[ A\_{\text{pipeline}}\approx99.930011\\% \\]

The end-to-end availability is lower than that of the individual dependencies.

The independence assumption may be unrealistic because cloud services can share regional failure domains.

Production service objectives must account for correlated failures, retries, cached credentials, alternative paths and actual observed service behavior.

# **5.5 Azure Data Lake Storage Gen2**

ADLS Gen2 is particularly important because our capstone uses Azure Databricks.

ADLS Gen2 supports cloud-scale analytics through Azure Blob Storage capabilities combined with a hierarchical namespace.

## **5.5.1 Azure storage hierarchy**

\#chatgpt-mermaid-\_r_6g8\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6g8\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6g8\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6g8\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6g8\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6g8\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6g8\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6g8\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6g8\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6g8\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6g8\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6g8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6g8\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6g8\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6g8\_ p{margin:0;}#chatgpt-mermaid-\_r_6g8\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6g8\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6g8\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6g8\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6g8\_ .label text,#chatgpt-mermaid-\_r_6g8\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6g8\_ .node rect,#chatgpt-mermaid-\_r_6g8\_ .node circle,#chatgpt-mermaid-\_r_6g8\_ .node ellipse,#chatgpt-mermaid-\_r_6g8\_ .node polygon,#chatgpt-mermaid-\_r_6g8\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6g8\_ .rough-node .label text,#chatgpt-mermaid-\_r_6g8\_ .node .label text,#chatgpt-mermaid-\_r_6g8\_ .image-shape .label,#chatgpt-mermaid-\_r_6g8\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6g8\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6g8\_ .rough-node .label,#chatgpt-mermaid-\_r_6g8\_ .node .label,#chatgpt-mermaid-\_r_6g8\_ .image-shape .label,#chatgpt-mermaid-\_r_6g8\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6g8\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6g8\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6g8\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6g8\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6g8\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6g8\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6g8\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6g8\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6g8\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6g8\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6g8\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6g8\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6g8\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6g8\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6g8\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6g8\_ .icon-shape,#chatgpt-mermaid-\_r_6g8\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6g8\_ .icon-shape p,#chatgpt-mermaid-\_r_6g8\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6g8\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6g8\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6g8\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6g8\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6g8\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6g8\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6g8\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6g8\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6g8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6g8\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6g8\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6g8\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6g8\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6g8\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6g8\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6g8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6g8\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6g8\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6g8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6g8\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6g8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6g8\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6g8\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6g8\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6g8\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6g8\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6g8\_ .node rect,#chatgpt-mermaid-\_r_6g8\_ .node circle,#chatgpt-mermaid-\_r_6g8\_ .node ellipse,#chatgpt-mermaid-\_r_6g8\_ .node polygon,#chatgpt-mermaid-\_r_6g8\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6g8\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6g8\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6g8\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6g8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6g8\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Azure tenantSubscriptionResource groupStorage accountContainer: banking-rawContainer: banking-curatedContainer: banking-audittransactions directory2026/12/26batch-001.jsonDelta table data andmetadata

An example ADLS path is:

```plaintext
abfss://banking-raw@bankingstorage.dfs.core.windows.net/transactions/2026/12/26/batch-001.json
```

Components:

| URI component          | Meaning                             |
| ---------------------- | ----------------------------------- |
| `abfss://`             | Secure Azure Blob Filesystem scheme |
| `banking-raw`          | Container/filesystem name           |
| `bankingstorage`       | Storage account                     |
| `dfs.core.windows.net` | ADLS endpoint in Azure public cloud |
| Remaining path         | Directory and file path             |

## **5.5.2 Flat versus hierarchical namespace**

A traditional flat namespace represents apparent directories using characters inside object keys.

```plaintext
Key 1: banking/transactions/2026/file1.parquet
Key 2: banking/transactions/2026/file2.parquet
Key 3: banking/transactions/2026/file3.parquet
```

The slash-separated paths do not necessarily correspond to independently managed directory objects.

A hierarchical namespace maintains directory relationships and enables filesystem-like operations.

### **Flat namespace**

banking/2026/a.parquet

banking/2026/b.parquet

banking/2026/c.parquet

Objects have full names. Directory paths can be inferred from prefixes.

### **Hierarchical namespace**

banking

2026

a.parquet

b.parquet

c.parquet

Directory relationships are first-class namespace concepts.

ADLS hierarchical namespace supports efficient directory operations, including atomic directory manipulation within its supported scope.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **5.5.3 Why rename semantics matter**

Suppose a Spark job creates:

```plaintext
/staging/run-123/
    part-00000.parquet
    part-00001.parquet
    ...
    part-99999.parquet
```

A traditional flat object namespace may require a rename-like operation to be implemented by copying objects to new keys and deleting old keys.

For 100,000 objects, a simplified implementation might perform:

\\[ 100,000\text{ copies}+100,000\text{ deletes} \\]

\\[ =200,000\text{ operations} \\]

Actual request counts depend on object sizes, API limits and implementation.

A supported hierarchical directory rename can avoid copying and deleting every descendant object.

This improves certain filesystem-style analytical processing workloads.

However, atomic directory rename does not turn every operation across arbitrary directories and objects into one transaction.

## **5.5.4 ABFS driver**

ABFS is the Hadoop-compatible Azure Blob Filesystem driver.

A Spark application can use paths resembling filesystem paths while communicating with Azure storage APIs.

```python
df = spark.read.parquet(
    "abfss://banking-raw@bankingstorage.dfs.core.windows.net/transactions/"
)
```

Conceptual layering:

```plaintext
Spark DataFrame
      ↓
Hadoop filesystem abstraction
      ↓
ABFS implementation
      ↓
HTTPS storage requests
      ↓
Azure storage service
```

The driver provides the interface translation. It does not make cloud network I/O equivalent to local disk I/O.

In a governed Databricks workspace, prefer registered tables and Unity Catalog volumes for ordinary data access.

## **5.5.5 Azure redundancy options**

### **Azure Storage redundancy topology**

LRS

Local redundancy

Primary region

Local site

● ● ●

ZRS

Zone redundancy

Primary region

Zone 1

●

Zone 2

●

Zone 3

●

GRS / RA-GRS

Local redundancy plus remote region

Primary region

Local site

● ● ●

Async

Secondary region

● ● ●

GZRS / RA-GZRS

Zone redundancy plus remote region

Primary region

Zone 1

●

Zone 2

●

Zone 3

●

Async

Secondary region

● ● ●

Conceptual failure-domain representation, not an exact device-placement map. RA options permit supported secondary-region read access.

| Option  | Primary protection          | Secondary region  | Secondary read access     |
| ------- | --------------------------- | ----------------- | ------------------------- |
| LRS     | Local redundancy            | No                | No                        |
| ZRS     | Multiple availability zones | No                | No                        |
| GRS     | Local redundancy            | Yes, asynchronous | No direct secondary reads |
| RA-GRS  | Local redundancy            | Yes, asynchronous | Yes                       |
| GZRS    | Zone redundancy             | Yes, asynchronous | No direct secondary reads |
| RA-GZRS | Zone redundancy             | Yes, asynchronous | Yes                       |

Microsoft documents annual object durability design figures of at least eleven nines for LRS, twelve nines for ZRS, and sixteen nines for the geo-redundant options. These are storage design figures, not guarantees of zero application-level data loss under every circumstance. Supported options depend on account type, region and storage features.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



For our banking capstone, evaluate ZRS or a permitted geo-redundant option according to the dataset's recovery objectives and data residency requirements.

# **5.6 Amazon S3 architecture**

Amazon Simple Storage Service organizes objects into buckets.

A conventional object URI:

```plaintext
s3://banking-raw/transactions/2026/12/26/file.parquet
```

For Hadoop-compatible Spark environments, an S3A connector may use:

```plaintext
s3a://banking-raw/transactions/2026/12/26/file.parquet
```

The connector and URI scheme depend on the environment.

## **5.6.1 Main S3 concepts**

| Concept          | Purpose                                               |
| ---------------- | ----------------------------------------------------- |
| Bucket           | Grouping and administrative boundary for objects      |
| Object key       | Identifies an object within a bucket                  |
| Prefix           | Logical grouping of related object names              |
| IAM policy       | Authorization mechanism                               |
| Bucket policy    | Resource-based access policy                          |
| Versioning       | Retain multiple object versions when enabled          |
| Object Lock      | Supported retention and legal-hold capabilities       |
| Lifecycle rules  | Transition or expire eligible objects                 |
| Replication      | Replicate eligible objects to configured destinations |
| Multipart upload | Transfer a large object in multiple parts             |

## **5.6.2 Multipart upload**

Large objects can be uploaded in separate parts.

Conceptual workflow:

```plaintext
Initiate multipart upload
Upload part 1
Upload part 2
Upload part 3
...
Complete multipart upload
```

Benefits:

- Parallel data transfer.
- Retry an individual failed part.
- Avoid retransmitting the entire object after some failures.
- Improved utilization of available network bandwidth.

Incomplete multipart uploads should be monitored and cleaned up according to an approved lifecycle policy.

The exact part-size and part-count limits must be taken from the applicable provider API documentation.

## **5.6.3 Prefixes and performance**

A prefix is not necessarily a fixed physical storage partition.

For example:

```plaintext
transactions/date=2026-12-26/hour=01/
transactions/date=2026-12-26/hour=02/
```

Cloud services can dynamically distribute and scale request processing.

AWS recommends horizontal scaling of connections, appropriate parallel requests, monitoring throttling and using byte-range reads where beneficial.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.aws.amazon.com\&sz=32)

Amazon Simple Storage Service



Do not indiscriminately add random characters to every object key based on outdated S3 best practices. Key layout should also facilitate data discovery, governance and analytical pruning.

## **5.6.4 S3 storage classes**

| Class family        | Typical use                                                       |
| ------------------- | ----------------------------------------------------------------- |
| Standard            | Frequently accessed analytical data                               |
| Intelligent-Tiering | Datasets with changing access patterns                            |
| Infrequent Access   | Less frequently accessed data                                     |
| Glacier classes     | Archive-oriented workloads with varying retrieval characteristics |
| Express One Zone    | Specialized high-performance single-zone workloads                |

Availability, redundancy, retrieval behavior and minimum storage duration vary by class.

The properties of S3 Standard should not be generalized to every S3 storage class or bucket type.

# **5.7 Google Cloud Storage architecture**

GCS provides object storage through buckets and object identifiers.

```plaintext
gs://banking-raw/transactions/2026/12/26/file.parquet
```

Its location, redundancy and versioning controls are particularly relevant in multi-cloud platforms.

## **5.7.1 Object generation and metageneration**

GCS distinguishes:

- **Generation:** the identity of a particular object data version.
- **Metageneration:** the version of associated metadata.

These identifiers can be used to prevent conflicting updates.

Suppose:

```plaintext
Object: report.json
Generation: 7001
Metageneration: 1
```

An object data replacement creates a new generation.

A metadata-only change can increment the metageneration without replacing the data generation.

This distinction helps applications implement conditional updates safely.

## **5.7.2 Regional and multi-region architecture**

| Location type | General design                                           |
| ------------- | -------------------------------------------------------- |
| Regional      | Redundant storage within one geographic region           |
| Dual-region   | Configured geographic redundancy across two regions      |
| Multi-region  | Geographic redundancy within a broader selected location |

GCS documents redundant storage across availability zones for regional buckets and asynchronous geographic replication for dual-region and multi-region locations. Its strong consistency model does not require serving an older object version when the latest unreplicated version is temporarily unavailable.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.cloud.google.com\&sz=32)

docs.cloud.google.com



GCS also supports hierarchical namespace capabilities for eligible buckets, so it is no longer accurate to classify every GCS deployment as exclusively flat.

## **5.7.3 Storage classes**

| Class    | Typical access pattern          |
| -------- | ------------------------------- |
| Standard | Frequent access                 |
| Nearline | Infrequent access               |
| Coldline | Less frequent access            |
| Archive  | Long-term, rarely accessed data |

GCS storage classes should be evaluated using their specific availability, retrieval and minimum-duration characteristics. Archive terminology does not imply identical restoration behavior across cloud providers.

# **5.8 Worked calculations — object storage performance**

## **5.8.1 Request latency model**

A simplified storage request has two major components:

\\[ T\_{\text{request}}\approx L+\frac{S}{B} \\]

Where:

- \\(L\\) is fixed request overhead.
- \\(S\\) is the transferred data size.
- \\(B\\) is effective throughput.
- \\(T\\) is total request time.

Assume:

- Request overhead: 20 milliseconds.
- Effective transfer rate: 100 MiB/s.
- Object size: 1 MiB.

Transfer time:

\\[ 1/100=0.01\text{ s} \\]

Total:

\\[ T=0.02+0.01=0.03\text{ s} \\]

The effective throughput of a single sequential request stream is:

\\[ 1/0.03=33.33\text{ MiB/s} \\]

Now use a 100 MiB object.

\\[ T=0.02+100/100=1.02\text{ s} \\]

Effective throughput:

\\[ 100/1.02=98.04\text{ MiB/s} \\]

The larger transfer amortizes the fixed request overhead.

### **Object size and throughput simulator**

Object size (MiB)

8 MiB

Fixed request overhead

20 ms

Transfer bandwidth

100 MiB/s

Request overhead

Data transfer

Request completion

# **100.0 ms**

Effective throughput

# **80.0 MiB/s**

Sequential single-request model; excludes parallelism, congestion, cache effects, retries and additional processing.

## **5.8.2 Parallel requests and achievable throughput**

Suppose one client can complete an average of 50 requests per second.

For an average requested range of 4 MiB:

\\[ B\approx50\times4=200\text{ MiB/s} \\]

With four comparable independent request streams:

\\[ B\_{\text{aggregate}}\approx4\times200=800\text{ MiB/s} \\]

But actual throughput is bounded by several components:

\\[ B\_{\text{effective}}\leq \min(B\_{\text{storage}}, B\_{\text{network}}, B\_{\text{compute}}, B\_{\text{client}}) \\]

Adding additional Spark tasks does not overcome a saturated network, throttled storage service or CPU-bound Parquet decoder.

## **5.8.3 Minimum scan-time calculation**

Assume:

- Dataset: 2 TiB.
- Available aggregate throughput: 1 GiB/s.

\\[ 2\text{ TiB}=2048\text{ GiB} \\]

\\[ T\_{\text{scan}}=\frac{2048}{1}=2048\text{ seconds} \\]

Approximately **34 minutes and 8 seconds**.

Now assume file and column pruning reduce the required physical read volume by 90%.

\\[ 2048\times0.1=204.8\text{ GiB} \\]

\\[ T\_{\text{scan}}=204.8\text{ seconds} \\]

Approximately **3 minutes and 25 seconds**.

0 s550 s1.1K s1.6K s2.2K sFull 2 TiB scan90% eliminated

Reducing unnecessary I/O can be more effective than scaling compute.

This idealized calculation assumes sustained throughput and no additional execution overhead.

## **5.8.4 Bandwidth-delay product**

To utilize a high-bandwidth network, applications often need sufficient data in flight.

\\[ BDP=B\times RTT \\]

Assume:

- Network bandwidth: 10 Gbit/s.
- Round-trip time: 40 ms.

\\[ BDP=10\times10^9\times0.04 \\]

\\[ =400,000,000\text{ bits}=50\text{ MB} \\]

Approximately 50 MB must be in flight to fully utilize the hypothetical link under the simplified model.

This explains why network distance, concurrency, connection management and buffer sizing can influence analytical scan throughput.

# **5.9 Object listing, pagination and partitioning**

## **5.9.1 Object listing**

Data engineers often need to discover newly arrived files.

Conceptually:

```plaintext
LIST
    bucket = banking-raw
    prefix = transactions/2026/12/26/
```

Possible results:

```plaintext
transactions/2026/12/26/batch-001.json
transactions/2026/12/26/batch-002.json
transactions/2026/12/26/batch-003.json
```

Large listing operations are commonly paginated.

The storage service returns:

- A page of object records.
- A continuation token or equivalent cursor.
- An indication of whether more results exist.

A reliable client must iterate through the listing pages.

## **5.9.2 Worked calculation — file discovery overhead**

Suppose a dataset contains one million objects, and an illustrative listing API returns at most 1,000 object records per response.

\\[ N\_{\text{requests}}= \left\lceil\frac{1,000,000}{1,000}\right\rceil =1,000 \\]

With a hypothetical sequential request latency of 20 ms:

\\[ 1,000\times0.02=20\text{ seconds} \\]

This excludes metadata parsing, response transfers, additional object requests, throttling and retries.

If the pipeline only needs today's 10,000 objects:

\\[ \left\lceil\frac{10,000}{1,000}\right\rceil=10 \\]

\\[ 10\times0.02=0.2\text{ seconds} \\]

Restricting discovery to the relevant prefix can significantly reduce unnecessary listing work.

For ongoing ingestion, Databricks Auto Loader offers dedicated discovery mechanisms. We will study its directory-listing and file-event approaches in Phase 08.

## **5.9.3 Partition design**

A typical date-partitioned raw layout:

```plaintext
transactions/
    date=2026-12-25/
        batch-000.json
        batch-001.json
    date=2026-12-26/
        batch-000.json
        batch-001.json
```

A query processing only December 26 should avoid reading December 25 when the engine can recognize and prune the relevant paths.

However, a raw directory hierarchy is not equivalent to a Delta table partitioning specification.

Delta's catalog and transaction metadata contribute to determining which data files are actually part of the table.

## **5.9.4 The high-cardinality partition problem**

Suppose:

- 10 million customers.
- 365 daily partitions.
- One possible directory per customer per day.

The maximum possible partition combinations are:

\\[ 10,000,000\times365=3.65\text{ billion} \\]

Most combinations may be empty, but even the populated subset could create severe metadata and small-file overhead.

For our banking data:

- Raw ingestion paths can be organized by source and ingestion date.
- Analytical tables should use layout strategies appropriate to actual volume and query patterns.
- Customer ID and transaction ID should not automatically become physical directory partitions.

Partitioning, clustering and hashing are distinct mechanisms.

# **5.10 Range reads and Parquet scan efficiency**

Object storage supports reading selected byte ranges through appropriate APIs.

Example:

```http
GET /transactions.parquet
Range: bytes=1048576-2097151
```

This requests an inclusive range of 1 MiB rather than the complete object.

## **5.10.1 Parquet over object storage**

A compatible reader can:

1. Inspect file metadata.
2. Determine which row groups might satisfy the filter.
3. Determine the required columns.
4. Issue reads for relevant file ranges.
5. Decode the required data.

The actual engine may coalesce nearby ranges, prefetch data or read larger blocks for efficiency.

This capability is a major reason object storage works well for columnar analytical formats.

In Lesson 05, we will examine Parquet's physical representation, encoding and compression in detail.

# **5.11 Storage lifecycle, retention and cost engineering**

## **5.11.1 Common storage lifecycle**

1. Active

   Frequently accessed

   Hot ingestion files and active Silver/Gold tables.
2. Warm

   Occasionally accessed

   Historical datasets needed for periodic reporting.
3. Cold

   Rarely accessed

   Infrequently retrieved historical records.
4. Archive

   Long-term preservation

   Approved independent archives subject to retrieval and retention requirements.

The main cost components include:

\\[ C\_{\text{total}}= C\_{\text{capacity}}+ C\_{\text{requests}}+ C\_{\text{retrieval}}+ C\_{\text{transfer}}+ C\_{\text{replication}}+ C\_{\text{compute}} \\]

Other service-specific charges may apply.

## **5.11.2 Worked cost comparison**

Suppose our analytical pipeline performs 2 million read requests per day.

Monthly requests:

\\[ 2,000,000\times30=60,000,000 \\]

Assume a hypothetical price of $0.0004 per 1,000 requests:

\\[ C=\frac{60,000,000}{1,000}\times0.0004 \\]

\\[ C=\\$24 \\]

If architecture changes increase this to 600 million requests per month:

\\[ C=\\$240 \\]

This is an illustrative request-cost calculation, not a current cloud-provider quote.

Network transfer, retrieval penalties and analytical compute may cost considerably more than the request charges themselves.

## **5.11.3 Storage lifecycle and Delta Lake**

A critical production anti-pattern is blindly applying object expiration to files underneath an active transactional table.

Suppose an age-based lifecycle rule deletes:

```plaintext
part-00001.parquet
```

because it is 180 days old.

The current Delta snapshot might still reference that file.

The lifecycle system does not necessarily understand that the object remains part of a live table.

The consequences can include:

- Broken current table reads.
- Missing historical versions.
- Failed streaming recovery.
- Irrecoverable analytical errors.

Treat active Delta table locations and independent archive locations differently. Use supported table-aware maintenance, approved retention settings and coordinated lifecycle policies.

# **6. Implementation — Databricks and cloud storage integration**

# **6.1 The Databricks storage architecture**

\#chatgpt-mermaid-\_r_6mt\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6mt\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6mt\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6mt\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6mt\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6mt\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6mt\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6mt\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6mt\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6mt\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6mt\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6mt\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6mt\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6mt\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6mt\_ p{margin:0;}#chatgpt-mermaid-\_r_6mt\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6mt\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6mt\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6mt\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6mt\_ .label text,#chatgpt-mermaid-\_r_6mt\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6mt\_ .node rect,#chatgpt-mermaid-\_r_6mt\_ .node circle,#chatgpt-mermaid-\_r_6mt\_ .node ellipse,#chatgpt-mermaid-\_r_6mt\_ .node polygon,#chatgpt-mermaid-\_r_6mt\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6mt\_ .rough-node .label text,#chatgpt-mermaid-\_r_6mt\_ .node .label text,#chatgpt-mermaid-\_r_6mt\_ .image-shape .label,#chatgpt-mermaid-\_r_6mt\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6mt\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6mt\_ .rough-node .label,#chatgpt-mermaid-\_r_6mt\_ .node .label,#chatgpt-mermaid-\_r_6mt\_ .image-shape .label,#chatgpt-mermaid-\_r_6mt\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6mt\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6mt\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6mt\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6mt\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6mt\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6mt\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6mt\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6mt\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6mt\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6mt\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6mt\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6mt\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6mt\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6mt\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6mt\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6mt\_ .icon-shape,#chatgpt-mermaid-\_r_6mt\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6mt\_ .icon-shape p,#chatgpt-mermaid-\_r_6mt\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6mt\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6mt\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6mt\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6mt\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6mt\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6mt\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6mt\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6mt\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6mt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mt\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6mt\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6mt\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6mt\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mt\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6mt\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6mt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mt\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6mt\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6mt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mt\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6mt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mt\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6mt\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6mt\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6mt\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6mt\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6mt\_ .node rect,#chatgpt-mermaid-\_r_6mt\_ .node circle,#chatgpt-mermaid-\_r_6mt\_ .node ellipse,#chatgpt-mermaid-\_r_6mt\_ .node polygon,#chatgpt-mermaid-\_r_6mt\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6mt\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6mt\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6mt\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6mt\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6mt\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Engineer or applicationprincipalDatabricks workspaceCompute or SQL warehouseUnity CatalogStorage credentialExternal locationCloud identityCloud IAM / storagepermissionsCloud object storagedefines pathauthorizes storage access

This is the logical architecture of governed access.

Compute normally transfers the data using permitted storage access; Unity Catalog is not a service through which every Parquet byte necessarily passes.

## **6.2 Unity Catalog concepts**

| Component          | Responsibility                                            |
| ------------------ | --------------------------------------------------------- |
| Metastore          | Administrative and metadata boundary                      |
| Catalog            | Top-level data organization                               |
| Schema             | Logical grouping of tables, views and volumes             |
| Table              | Governed structured data object                           |
| Volume             | Governed access to non-tabular files                      |
| Storage credential | Represents a cloud storage authentication mechanism       |
| External location  | Associates a cloud storage path with a storage credential |

The relationship is:

```plaintext
Storage credential
       │
       ▼
External location
       │
       ├── External volume
       ├── External table
       └── Eligible managed storage location
```

Storage credentials define the authentication mechanism, while external locations associate that mechanism with particular storage paths.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **6.3 Azure access connector and managed identity**

For an Azure Databricks enterprise workspace, our preferred architecture is based on an appropriately scoped managed identity.

Administrative workflow:

1. Create or select an approved Azure storage account.
2. Enable the required storage capabilities, including hierarchical namespace for ADLS.
3. Create the intended containers.
4. Create an Azure Databricks access connector with a managed identity.
5. Grant the identity narrowly scoped Azure storage data permissions.
6. Register the identity as a Unity Catalog storage credential.
7. Create external locations for approved paths.
8. Grant users and service principals only the necessary Unity Catalog privileges.
9. Validate the network path and storage access.

Microsoft documents this access-connector, managed-identity and external-location configuration explicitly.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Administrative setup may require an enterprise sandbox and is not assumed available in Databricks Free Edition.

## **6.4 Cross-cloud credential comparison**

| Cloud        | Typical Databricks storage identity                    | Storage authorization                                 |
| ------------ | ------------------------------------------------------ | ----------------------------------------------------- |
| Azure        | Managed identity through Azure Access Connector        | Azure RBAC, applicable ACLs and storage configuration |
| AWS          | IAM role with the required trust configuration         | IAM role and bucket/resource policies                 |
| Google Cloud | Service account associated with the storage credential | Google Cloud IAM                                      |

The shared principle is to authorize Databricks compute without distributing long-lived cloud credentials to individual notebook developers.

## **6.5 Create an external location**

Assume an administrator has already created a valid storage credential named `banking_adls_credential`.

Use a synthetic, authorized storage path.

```sql
CREATE EXTERNAL LOCATION IF NOT EXISTS
    banking_raw_location

URL 'abfss://banking-raw@bankingstorage.dfs.core.windows.net/'

WITH (STORAGE CREDENTIAL banking_adls_credential);
```

Inspect the result:

```sql
DESCRIBE EXTERNAL LOCATION
    banking_raw_location;
```

The example storage account name is a placeholder.

Creating an external location does not provision the referenced cloud storage account or grant the underlying managed identity cloud permissions.

## **6.6 Create a governed external volume**

```sql
CREATE SCHEMA IF NOT EXISTS
    banking_lab.bronze;
```

```sql
CREATE EXTERNAL VOLUME IF NOT EXISTS
    banking_lab.bronze.raw_transactions

LOCATION
    'abfss://banking-raw@bankingstorage.dfs.core.windows.net/transactions/';
```

The logical path is now:

```plaintext
/Volumes/banking_lab/bronze/raw_transactions/
```

Read files with Spark:

```python
from pyspark.sql import functions as F

raw = (
    spark.read
    .json(
        "/Volumes/banking_lab/bronze/"
        "raw_transactions/"
    )
)

raw.show()
```

Unity Catalog volumes make file-oriented datasets accessible through a governed namespace. Databricks recommends using supported volume and table access rather than distributing broad direct-storage access.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **6.7 Grant limited access**

For an existing approved group:

```sql
GRANT USE CATALOG
ON CATALOG banking_lab
TO `banking_data_engineers`;
```

```sql
GRANT USE SCHEMA
ON SCHEMA banking_lab.bronze
TO `banking_data_engineers`;
```

```sql
GRANT READ VOLUME
ON VOLUME banking_lab.bronze.raw_transactions
TO `banking_data_engineers`;
```

Grant write permissions only when the business role requires them.

An analyst reading a Gold transaction fact usually needs `SELECT` on the table and applicable namespace privileges, not unrestricted access to the underlying storage location.

## **6.8 Managed volumes and external volumes**

| Aspect                         | Managed volume                    | External volume                                     |
| ------------------------------ | --------------------------------- | --------------------------------------------------- |
| Physical placement             | Managed storage location          | Specified external storage path                     |
| Lifecycle responsibility       | Managed by Databricks             | Underlying storage lifecycle managed externally     |
| Storage path selection         | Platform-managed                  | User or administrator selected                      |
| Typical use                    | Scratch or governed working files | Existing files in customer-managed storage          |
| Free Edition learning approach | Prefer if permitted               | May require unavailable administration capabilities |

A managed volume for learning:

```sql
CREATE VOLUME IF NOT EXISTS
    banking_lab.bronze.lesson04_scratch;
```

Do not create an external volume over an existing Delta table directory or another volume's location.

## **6.9 Network security architecture**

Enterprise storage access requires both network reachability and authorization.

```plaintext
Databricks compute
      │
      ├── Network configuration permits access?
      │
      ├── DNS correctly resolves endpoint?
      │
      ├── Identity successfully authenticates?
      │
      ├── Cloud storage policy permits operation?
      │
      └── Unity Catalog authorization permits access?
```

Relevant controls include:

- Private endpoints or other supported private connectivity.
- Storage firewalls and network restrictions.
- Managed identities.
- Cloud IAM and applicable ACLs.
- Unity Catalog grants.
- Audit logs.
- Key management and encryption.

Private connectivity does not replace identity-based authorization.

Likewise, an IAM grant does not establish network connectivity.

# **7. Diagrams and execution flows**

## **7.1 How a Databricks query reads cloud object storage**

Consider:

```sql
SELECT
    currency,
    SUM(signed_amount) AS net_flow
FROM banking_lab.gold.fact_transaction
WHERE reporting_date = DATE '2026-12-26'
GROUP BY currency;
```

\#chatgpt-mermaid-\_r_6pf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6pf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6pf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6pf\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6pf\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6pf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6pf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6pf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6pf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6pf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6pf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6pf\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6pf\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6pf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6pf\_ p{margin:0;}#chatgpt-mermaid-\_r_6pf\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6pf\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6pf\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6pf\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6pf\_ .label text,#chatgpt-mermaid-\_r_6pf\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6pf\_ .node rect,#chatgpt-mermaid-\_r_6pf\_ .node circle,#chatgpt-mermaid-\_r_6pf\_ .node ellipse,#chatgpt-mermaid-\_r_6pf\_ .node polygon,#chatgpt-mermaid-\_r_6pf\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6pf\_ .rough-node .label text,#chatgpt-mermaid-\_r_6pf\_ .node .label text,#chatgpt-mermaid-\_r_6pf\_ .image-shape .label,#chatgpt-mermaid-\_r_6pf\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6pf\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6pf\_ .rough-node .label,#chatgpt-mermaid-\_r_6pf\_ .node .label,#chatgpt-mermaid-\_r_6pf\_ .image-shape .label,#chatgpt-mermaid-\_r_6pf\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6pf\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6pf\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6pf\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6pf\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6pf\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6pf\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6pf\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6pf\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6pf\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6pf\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6pf\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6pf\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6pf\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6pf\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6pf\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6pf\_ .icon-shape,#chatgpt-mermaid-\_r_6pf\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6pf\_ .icon-shape p,#chatgpt-mermaid-\_r_6pf\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6pf\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6pf\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6pf\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6pf\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6pf\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6pf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6pf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6pf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6pf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6pf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6pf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6pf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6pf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6pf\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6pf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6pf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6pf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6pf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6pf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6pf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6pf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6pf\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6pf\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6pf\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6pf\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6pf\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6pf\_ .node rect,#chatgpt-mermaid-\_r_6pf\_ .node circle,#chatgpt-mermaid-\_r_6pf\_ .node ellipse,#chatgpt-mermaid-\_r_6pf\_ .node polygon,#chatgpt-mermaid-\_r_6pf\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6pf\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6pf\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6pf\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6pf\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6pf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL statementParse and analyzeResolve governed table andauthorizationResolve Delta snapshotUse table and file statisticsSelect candidate data filesWorker 1Worker 2Worker 3Cloud object storage rangereadsPartial aggregationExchange and finalaggregationReturn currency totals

The main phases are:

1. Resolve the logical table.
2. Establish the appropriate permissions.
3. Identify a committed table snapshot.
4. Perform query optimization.
5. Identify candidate files.
6. Assign scan tasks.
7. Retrieve required file ranges.
8. Decode and process columnar data.
9. Exchange intermediate data if necessary.
10. Return the result.

## **7.2 Storage cache versus database buffer pool**

| Concept                     | SQL Server                     | Spark/Databricks                                                        |
| --------------------------- | ------------------------------ | ----------------------------------------------------------------------- |
| Primary cached unit         | Database page                  | Depends on cache layer: file data, decoded data or DataFrame partitions |
| Mutable transactional pages | Common                         | Not the standard Delta data-file model                                  |
| Dirty-page tracking         | Central storage-engine concern | Different write and cache model                                         |
| Cache lifetime              | Database instance dependent    | Compute lifecycle and cache mechanism dependent                         |
| Permanent source            | Database data files and log    | Persistent object files and table metadata                              |

When a Databricks compute resource is terminated, compute-local caches may disappear.

The committed data remains in persistent storage.

## **7.3 Distributed scan and the small-file problem**

Suppose a dataset contains 100 GiB of physical data.

Compare two file layouts:

| Average file size | Approximate object count |
| ----------------- | ------------------------ |
| 1 MiB             | 102,400                  |
| 16 MiB            | 6,400                    |
| 128 MiB           | 800                      |
| 256 MiB           | 400                      |
| 512 MiB           | 200                      |

Smaller files can increase the number of open requests and scheduling units.

Very large files may be problematic for some update workloads or limit usable parallelism, depending on splittability and row-group organization.

### **Small-file overhead calculator**

Dataset size

100 GiB

Average file size

Illustrative file-open overhead

15 ms

Estimated file count

# **400**

Sequential open overhead

# **6 s**

This estimates cumulative sequential overhead, not actual Spark wall-clock query time. File opens can run concurrently, and an engine may combine files into scan tasks.

The calculation is useful for explaining why physical table layout and compaction matter.

Promoting appropriate layouts is usually preferable to simply increasing the worker count.

# **8. Comparisons and architectural decisions**

## **8.1 ADLS Gen2 vs S3 vs GCS**

| Feature                 | ADLS Gen2                                              | Amazon S3                                                                 | Google Cloud Storage                            |
| ----------------------- | ------------------------------------------------------ | ------------------------------------------------------------------------- | ----------------------------------------------- |
| Cloud provider          | Microsoft Azure                                        | AWS                                                                       | Google Cloud                                    |
| Storage grouping        | Account and container                                  | Bucket                                                                    | Bucket                                          |
| Common URI              | `abfss://`                                             | `s3://` or connector-specific scheme                                      | `gs://`                                         |
| Core object consistency | Strong at primary                                      | Strong                                                                    | Strong                                          |
| Hierarchical namespace  | Supported                                              | Specialized bucket/filesystem capabilities differ from general-purpose S3 | Supported in eligible buckets                   |
| Conditional operations  | ETags and leases                                       | Supported conditional request headers                                     | Generations and metagenerations                 |
| Large uploads           | Block staging and applicable append workflows          | Multipart upload                                                          | Resumable and applicable multipart operations   |
| Access controls         | RBAC and applicable ACLs                               | IAM and bucket policies                                                   | IAM and applicable access-control options       |
| Geographic replication  | Redundancy settings and supported replication services | Configurable replication                                                  | Location selection and configurable replication |
| Lifecycle               | Supported                                              | Supported                                                                 | Supported                                       |
| Databricks integration  | Excellent within Azure                                 | Excellent within AWS                                                      | Excellent within Google Cloud                   |

The best starting point is usually the provider where the surrounding enterprise platform, compute, identities and security infrastructure already operate.

## **8.2 Storage decision matrix**

For our hypothetical Azure banking environment, consider these requirements.

| Criterion                               | Weight   | ADLS     | S3       | GCS      |
| --------------------------------------- | -------- | -------- | -------- | -------- |
| Existing Azure ecosystem integration    | 30%      | 5        | 2        | 2        |
| Databricks analytical integration       | 25%      | 5        | 5        | 5        |
| Existing enterprise identity model      | 20%      | 5        | 3        | 3        |
| Required object storage capabilities    | 15%      | 5        | 5        | 5        |
| Operational familiarity of current team | 10%      | 5        | 3        | 3        |
| **Weighted suitability**                | **100%** | **5.00** | **3.50** | **3.50** |

01.252.53.755ADLSS3GCS

These are scenario-specific design judgments, not independent performance measurements or universal provider rankings.

If our enterprise operated primarily in AWS or Google Cloud, the result could change.

## **8.3 Selecting a storage architecture by workload**

| Banking workload            | Storage starting point                                | Reason                                         |
| --------------------------- | ----------------------------------------------------- | ---------------------------------------------- |
| SQL Server transaction log  | Supported block/database storage                      | Durable low-latency logging                    |
| SQL Server data files       | Supported database storage                            | Random page access and recovery semantics      |
| Raw transaction events      | Object storage                                        | Scalable immutable event retention             |
| Analytical facts            | Delta tables over object storage                      | Transactional snapshots and parallel analytics |
| Customer documents          | Governed object storage                               | Object retention and lifecycle controls        |
| Active fraud model features | Analytical lakehouse plus online serving where needed | Historical scale and runtime latency           |
| Disaster recovery copies    | Approved independent storage/replication architecture | Recoverability                                 |
| Temporary Spark shuffle     | Compute-associated temporary storage                  | Intermediate execution performance             |

A single storage service does not optimize every workload.

# **9. Enterprise banking scenarios**

# **9.1 Unified Banking Lakehouse — storage design**

Extend our six canonical banking datasets from Lessons 01–03.

\#chatgpt-mermaid-\_r_6q8\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6q8\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6q8\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6q8\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6q8\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6q8\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6q8\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6q8\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6q8\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6q8\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6q8\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6q8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6q8\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6q8\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6q8\_ p{margin:0;}#chatgpt-mermaid-\_r_6q8\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6q8\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6q8\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6q8\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6q8\_ .label text,#chatgpt-mermaid-\_r_6q8\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6q8\_ .node rect,#chatgpt-mermaid-\_r_6q8\_ .node circle,#chatgpt-mermaid-\_r_6q8\_ .node ellipse,#chatgpt-mermaid-\_r_6q8\_ .node polygon,#chatgpt-mermaid-\_r_6q8\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6q8\_ .rough-node .label text,#chatgpt-mermaid-\_r_6q8\_ .node .label text,#chatgpt-mermaid-\_r_6q8\_ .image-shape .label,#chatgpt-mermaid-\_r_6q8\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6q8\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6q8\_ .rough-node .label,#chatgpt-mermaid-\_r_6q8\_ .node .label,#chatgpt-mermaid-\_r_6q8\_ .image-shape .label,#chatgpt-mermaid-\_r_6q8\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6q8\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6q8\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6q8\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6q8\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6q8\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6q8\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6q8\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6q8\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6q8\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6q8\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6q8\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6q8\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6q8\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6q8\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6q8\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6q8\_ .icon-shape,#chatgpt-mermaid-\_r_6q8\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6q8\_ .icon-shape p,#chatgpt-mermaid-\_r_6q8\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6q8\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6q8\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6q8\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6q8\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6q8\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6q8\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6q8\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6q8\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6q8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6q8\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6q8\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6q8\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6q8\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6q8\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6q8\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6q8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6q8\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6q8\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6q8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6q8\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6q8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6q8\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6q8\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6q8\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6q8\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6q8\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6q8\_ .node rect,#chatgpt-mermaid-\_r_6q8\_ .node circle,#chatgpt-mermaid-\_r_6q8\_ .node ellipse,#chatgpt-mermaid-\_r_6q8\_ .node polygon,#chatgpt-mermaid-\_r_6q8\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6q8\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6q8\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6q8\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6q8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6q8\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL Server core bankingBatch and CDC ingestionPayment and transactioneventsRaw ADLS containersBronze Delta tablesSilver Delta tablesGold facts and dimensionsFinancial reportingFraud and risk analyticsApproved archive processRecovery and retainedpublication snapshotsUnity Catalog policiesgoverngoverngovern

A proposed storage organization:

```plaintext
banking-raw/
    customers/
    accounts/
    transactions/
    branches/
    products/
    exchange_rates/

banking-managed/
    Unity Catalog managed storage

banking-quarantine/
    invalid source records
    rejected schema changes
    conflict evidence

banking-archive/
    independently retained source extracts
    approved publication snapshots

banking-audit/
    reconciliation evidence
    ingestion manifests
    operational audit records
```

The platform-managed location should be administered according to Unity Catalog's storage requirements rather than manually assembling its internal managed directories.

## **9.2 Source-derived raw object names**

A useful ingestion design records:

```plaintext
dataset=transactions/
source=core_banking/
ingestion_date=2026-12-26/
batch_id=run-001/
part-00000.json
```

Separate:

- Business event date.
- Posting date.
- Ingestion date.
- Processing date.
- Source change sequence.

These values need not be identical.

A transaction posted on December 25 may only arrive in Bronze on December 26.

A pipeline that uses ingestion date as the financial reporting date can silently produce incorrect results.

## **9.3 Regional failure and replication-lag calculation**

Assume:

- Source ingestion rate: 12,000 events per second.
- An asynchronous replication delay of seven minutes.
- Average raw event size: 500 bytes.
- A hypothetical complete loss of the primary region before pending replication finishes.

Potential unreplicated events:

\\[ N=12,000\times7\times60 \\]

\\[ =5,040,000 \\]

Logical unreplicated volume:

\\[ 5,040,000\times500=2.52\text{ GB} \\]

These are potential exposure figures under the assumed conditions, not guaranteed actual data loss.

The original events might remain recoverable from the operational ledger, durable event platform or independent archive.

This is why retaining a source replay boundary is important.

## **9.4 Delta Lake disaster recovery complication**

Imagine a replication destination contains:

```plaintext
_delta_log/
    version-00042.json

data/
    A.parquet
    B.parquet
```

But version 42 references another file:

```plaintext
C.parquet
```

which has not yet replicated.

A destination listing contains the new commit metadata but does not contain a complete readable snapshot.

A robust recovery process must verify:

- Required transaction metadata is available.
- Referenced data files are present.
- Relevant checksums and integrity requirements are met.
- Catalog metadata is usable.
- Identity and permissions are valid.
- Pipeline checkpoints are compatible.
- Source progress is consistent with analytical publication.

Do not assume that independent object replication automatically produces a consistent multi-object Delta table recovery point.

## **9.5 Enterprise storage objectives**

Illustrative capstone objectives:

| Dataset            | Proposed recovery strategy                                                |
| ------------------ | ------------------------------------------------------------------------- |
| Operational ledger | SQL Server HA/DR and verified backups                                     |
| Raw payment events | Durable source retention plus approved object copies                      |
| Bronze data        | Replayable ingestion and verified snapshot recovery                       |
| Silver data        | Rebuild from Bronze and recover committed datasets                        |
| Gold reports       | Reproduce from retained sources, versioned logic and publication evidence |
| Audit records      | Protected independent retention with integrity controls                   |

Production RPO, RTO, retention periods and geographic placement must be decided through the enterprise's approved risk, business, security and recovery requirements.

## **9.6 Encryption and access governance**

Our proposed storage-access architecture includes:

- TLS-protected storage requests.
- Provider-supported encryption at rest.
- Managed identities rather than embedded access keys.
- Narrowly scoped cloud data permissions.
- Unity Catalog authorization.
- Controlled storage network access.
- Auditable administrative changes.
- Restricted access to raw PII.

For banking, protect both the data payload and the metadata that may reveal customer identifiers.

Avoid putting names, national identification numbers, account numbers or other sensitive information directly into broadly visible object keys.

# **10. Hands-on practical laboratories**

These practical laboratories follow our roadmap's local-first and enterprise-sandbox approach.

| Lab    | Objective                                       | Environment            |
| ------ | ----------------------------------------------- | ---------------------- |
| Lab 01 | Simulate object prefixes and date-based storage | Local Python           |
| Lab 02 | Simulate transactional object publication       | Local Python           |
| Lab 03 | Inspect governed storage with Unity Catalog     | Databricks             |
| Lab 04 | Investigate conditional cloud object writes     | Approved cloud sandbox |
| Lab 05 | Design banking storage and recovery controls    | Architecture exercise  |

**Execution status:** I executed the local object-inventory and snapshot-publication laboratory logic and validated their results. I have not provisioned resources or run operations in a live Azure, AWS, GCS or Databricks account. The cloud laboratories are guided exercises for your authorized sandbox.

# **Lab 01 — Simulate a date-partitioned object store**

## **Objective**

Understand object keys, prefixes, file counts, storage volumes and selective data discovery using the same 100-record synthetic transaction pattern developed in Lesson 02.

This laboratory uses local files to simulate an object namespace. It does not reproduce cloud storage networking, consistency, billing or redundancy.

## **Step 1 — Create the synthetic object namespace**

```python
from pathlib import Path
from tempfile import TemporaryDirectory
from decimal import Decimal
import json

workspace = TemporaryDirectory()
root = Path(workspace.name)

for day, items in [
    (25, range(1, 51)),
    (26, range(51, 101))
]:
    folder = (
        root
        / "transactions"
        / f"date=2026-12-{day}"
    )

    folder.mkdir(parents=True)

    records = list(items)

    for batch in range(5):

        rows = []

        for i in records[batch * 10:(batch + 1) * 10]:

            account_number = (i - 1) % 10 + 1

            rows.append({
                "transaction_id": f"L02-T{i:03}",
                "account_id": f"A{account_number:03}",

                "currency": (
                    "SGD"
                    if account_number <= 5
                    else "USD"
                ),

                "direction": (
                    "CREDIT"
                    if i % 2
                    else "DEBIT"
                ),

                "amount": str(
                    Decimal(i).quantize(
                        Decimal("0.0001")
                    )
                )
            })

        output = folder / f"batch-{batch:03}.jsonl"

        output.write_text(
            "".join(
                json.dumps(
                    record,
                    separators=(",", ":")
                ) + "\n"
                for record in rows
            ),
            encoding="utf-8"
        )
```

The logical storage layout:

```plaintext
transactions/
│
├── date=2026-12-25/
│   ├── batch-000.jsonl
│   ├── batch-001.jsonl
│   ├── batch-002.jsonl
│   ├── batch-003.jsonl
│   └── batch-004.jsonl
│
└── date=2026-12-26/
    ├── batch-000.jsonl
    ├── batch-001.jsonl
    ├── batch-002.jsonl
    ├── batch-003.jsonl
    └── batch-004.jsonl
```

## **Step 2 — Generate an object inventory**

```python
files = sorted(root.rglob("*.jsonl"))

for file in files:
    print(
        file.relative_to(root),
        file.stat().st_size
    )

total_bytes = sum(
    file.stat().st_size
    for file in files
)

print("Object count:", len(files))
print("Stored bytes:", total_bytes)
```

## **Step 3 — Select objects by prefix**

```python
selected_prefix = (
    root
    / "transactions"
    / "date=2026-12-26"
)

selected_files = list(
    selected_prefix.glob("*.jsonl")
)

selected_bytes = sum(
    file.stat().st_size
    for file in selected_files
)

print("Selected objects:", len(selected_files))
print("Selected bytes:", selected_bytes)
```

## **Actual laboratory results**

Transactions

# **100**

Objects

# **10**

Stored bytes

# **10,642**

### **Storage namespace inventory**

2026-12-25

Skipped

B0

B1

B2

B3

B4

50 records · 5 objects · 5,316 bytes

2026-12-26

Selected

B0

B1

B2

B3

B4

50 records · 5 objects · 5,326 bytes

Objects selected

# **5 / 10**

Physical bytes selected

# **5,326**

The date-prefix selection avoids opening half the generated objects.

These are measured local file sizes, not cloud object sizes or cloud request benchmarks.

## **Step 4 — Validate financial completeness**

```python
from collections import defaultdict

totals = defaultdict(Decimal)
transaction_ids = set()
record_count = 0

for file in selected_files:

    for line in file.read_text().splitlines():

        record = json.loads(line)

        transaction_id = record["transaction_id"]

        assert transaction_id not in transaction_ids

        transaction_ids.add(transaction_id)
        record_count += 1

        amount = Decimal(record["amount"])

        if record["direction"] == "DEBIT":
            amount = -amount

        totals[record["currency"]] += amount

print("Record count:", record_count)

for currency, amount in sorted(totals.items()):
    print(currency, amount)
```

Actual reconciliation from both partitions:

| Date        | Records | SGD net flow | USD net flow  |
| ----------- | ------- | ------------ | ------------- |
| December 25 | 50      | 115.0000     | −140.0000     |
| December 26 | 50      | 365.0000     | −390.0000     |
| **Total**   | **100** | **480.0000** | **−530.0000** |

These totals match Lessons 02 and 03.

When finished inspecting the temporary files:

```python
workspace.cleanup()
```

### **Engineering conclusion**

The logical namespace helps identify the relevant source data.

Financial correctness still requires record-level validation, consistent currency handling and reconciliation. Storage organization alone does not establish correctness.

# **Lab 02 — Simulate transactional object publication**

## **Objective**

Understand why writing an object and committing a table are separate operations.

This miniature implementation is a teaching simulation of snapshot visibility.

It is not a real Delta Lake implementation, a cloud object store, or a crash-safe concurrent commit engine.

## **Step 1 — Write data objects with checksums**

```python
from pathlib import Path
from tempfile import TemporaryDirectory
import json
import hashlib

workspace = TemporaryDirectory()
root = Path(workspace.name)

(root / "data").mkdir()
(root / "commits").mkdir()


def write_object(name, records):

    payload = json.dumps(
        records,
        sort_keys=True
    ).encode("utf-8")

    path = root / "data" / name

    path.write_bytes(payload)

    return {
        "path": name,
        "sha256": hashlib.sha256(
            payload
        ).hexdigest()
    }
```

## **Step 2 — Define snapshot publication**

```python
def commit(version, files):

    commit_path = (
        root
        / "commits"
        / f"{version:020}.json"
    )

    with commit_path.open("x") as output:
        json.dump(files, output)
```

The exclusive creation mode prevents overwriting an existing local commit filename.

It does **not** establish real crash-safe atomic publication for concurrent readers. A process failure during serialization could leave an incomplete metadata file.

Production table protocols use stronger, explicitly supported publication mechanisms.

## **Step 3 — Implement snapshot reads**

```python
def read_snapshot(version):

    commit_path = (
        root
        / "commits"
        / f"{version:020}.json"
    )

    manifest = json.loads(
        commit_path.read_text()
    )

    rows = []

    for file in manifest:

        payload = (
            root
            / "data"
            / file["path"]
        ).read_bytes()

        actual_checksum = hashlib.sha256(
            payload
        ).hexdigest()

        assert actual_checksum == file["sha256"]

        rows.extend(
            json.loads(payload)
        )

    return rows
```

## **Step 4 — Publish the first committed snapshot**

```python
a = write_object(
    "a.json",
    [
        {
            "id": "T001",
            "amount_units": 10000
        }
    ]
)

b = write_object(
    "b.json",
    [
        {
            "id": "T002",
            "amount_units": 20000
        }
    ]
)

commit(0, [a, b])

assert len(read_snapshot(0)) == 2
```

Snapshot version 0:

```plaintext
Transaction T001: 1.0000
Transaction T002: 2.0000

Total: 3.0000
```

## **Step 5 — Simulate an interrupted writer**

```python
orphan = write_object(
    "orphan.json",
    [
        {
            "id": "T003",
            "amount_units": 30000
        }
    ]
)
```

No commit references `orphan.json`.

The physical directory contains it, but the committed snapshot does not.

```python
assert len(read_snapshot(0)) == 2
```

## **Step 6 — Reject duplicate commit numbers**

```python
try:

    commit(0, [orphan])

    raise AssertionError(
        "Duplicate commit should have failed"
    )

except FileExistsError:

    print(
        "PASS: duplicate commit number rejected"
    )
```

## **Step 7 — Publish an updated snapshot**

```python
c = write_object(
    "c.json",
    [
        {
            "id": "T002",
            "amount_units": 25000
        }
    ]
)

commit(1, [a, c])
```

Read both versions:

```python
v0 = read_snapshot(0)
v1 = read_snapshot(1)

assert sum(
    row["amount_units"] for row in v0
) == 30000

assert sum(
    row["amount_units"] for row in v1
) == 35000
```

## **Actual executed and validated results**

### **Snapshot visibility simulator**

Object storage directory

4 physical objects

a.json

b.json

c.json

orphan

Committed snapshot v0

# **3.0000**

References a.json and b.json

Committed snapshot v1

# **3.5000**

References a.json and c.json

Duplicate commit filename rejected

Uncommitted object excluded from snapshot

Historical snapshot retained

Referenced payload checksums verified

Complete the local demonstration with:

```python
workspace.cleanup()
```

### **Critical lesson**

If an analytical reader directly scans all four physical objects, it would incorrectly obtain:

\\[ 1+2+3+2.5=8.5 \\]

The logical current snapshot, however, contains:

\\[ 1+2.5=3.5 \\]

**The table metadata, not the directory listing, determines the committed analytical state.**

This is why reading raw Parquet files underneath a Delta table is unsafe unless an appropriate table-aware protocol determines which files and row changes are visible.

# **Lab 03 — Inspect governed object storage in Databricks**

## **Objective**

Understand how Databricks exposes persistent files through a Unity Catalog volume.

### **Step 1 — Use a writable catalog**

If creating catalogs is unavailable in your Free Edition environment, use a workspace-provided catalog consistently.

```sql
CREATE SCHEMA IF NOT EXISTS
    banking_lab.bronze;
```

```sql
CREATE VOLUME IF NOT EXISTS
    banking_lab.bronze.lesson04_scratch;
```

### **Step 2 — Create a DataFrame**

```python
from pyspark.sql import functions as F

transactions = (
    spark.range(1, 101)
    .withColumn(
        "transaction_id",
        F.concat(
            F.lit("L04-T"),
            F.col("id")
        )
    )
    .withColumn(
        "reporting_date",
        F.when(
            F.col("id") <= 50,
            F.lit("2026-12-25")
        ).otherwise(
            F.lit("2026-12-26")
        )
    )
    .select(
        "transaction_id",
        "reporting_date"
    )
)
```

### **Step 3 — Write date-partitioned files**

```python
run_path = (
    "/Volumes/banking_lab/bronze/"
    "lesson04_scratch/run_001"
)

(
    transactions.write
    .mode("errorifexists")
    .partitionBy("reporting_date")
    .json(run_path)
)
```

The separate run directory avoids accidentally replacing existing laboratory data.

### **Step 4 — List the generated files**

```python
for entry in dbutils.fs.ls(run_path):
    print(
        entry.path,
        entry.size
    )
```

Inspect a specific partition:

```python
partition_path = (
    run_path
    + "/reporting_date=2026-12-26/"
)

for entry in dbutils.fs.ls(partition_path):
    print(
        entry.path,
        entry.size
    )
```

The precise number of data files may differ according to compute parallelism, writer behavior and runtime configuration.

### **Step 5 — Read the selected data**

```python
selected = spark.read.json(
    partition_path
)

selected.show()

assert selected.count() == 50
```

Expected result: 50 synthetic records.

This is an expected result for the live Databricks exercise, not an observed remote execution result.

# **Lab 04 — Conditional cloud writes**

## **Objective**

Investigate supported create-if-absent and conditional update operations in an approved scratch location.

Use an authenticated environment with least-privilege access.

## **Azure Blob Storage example**

Using the Azure Python SDK:

```python
from azure.identity import DefaultAzureCredential
from azure.storage.blob import BlobClient

credential = DefaultAzureCredential()

blob = BlobClient(
    account_url=(
        "https://YOUR_STORAGE_ACCOUNT.blob.core.windows.net"
    ),
    container_name="YOUR_SCRATCH_CONTAINER",
    blob_name="lesson04/run001/demo.json",
    credential=credential
)

blob.upload_blob(
    b'{"version":1}',
    overwrite=False
)
```

For an existing destination, the non-overwriting creation operation should be rejected under the applicable SDK and blob semantics.

## **Amazon S3 example**

```python
import boto3

s3 = boto3.client("s3")

s3.put_object(
    Bucket="YOUR_SCRATCH_BUCKET",
    Key="lesson04/run001/demo.json",
    Body=b'{"version":1}',
    IfNoneMatch="*"
)
```

The conditional header requires the applicable absence condition to be satisfied. AWS documents conditional create and update operations for supported S3 APIs.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.aws.amazon.com\&sz=32)

Amazon Simple Storage Service



## **Google Cloud Storage example**

```python
from google.cloud import storage

client = storage.Client()

bucket = client.bucket(
    "YOUR_SCRATCH_BUCKET"
)

blob = bucket.blob(
    "lesson04/run001/demo.json"
)

blob.upload_from_string(
    '{"version":1}',
    if_generation_match=0
)
```

Each cloud example uses a different concurrency mechanism while implementing a similar create-if-absent intent.

The exercise requires the corresponding SDK, supported version, authentication and an authorized development destination.

Do not include actual account keys and secrets in the code.

# **Lab 05 — Banking storage architecture decision record**

## **ADR-004 — Persistent analytical storage**

| Field                     | Proposed capstone decision                                                                                     |
| ------------------------- | -------------------------------------------------------------------------------------------------------------- |
| Primary analytical cloud  | Microsoft Azure                                                                                                |
| Object storage            | ADLS Gen2                                                                                                      |
| Namespace                 | Hierarchical namespace                                                                                         |
| Operational source        | SQL Server                                                                                                     |
| Analytical table format   | Delta Lake                                                                                                     |
| Raw source storage        | Date-organized, replayable object datasets                                                                     |
| Standard compute access   | Unity Catalog tables and volumes                                                                               |
| Storage authentication    | Appropriately scoped managed identity                                                                          |
| Redundancy                | ZRS as a candidate for primary analytical storage; geographic redundancy according to approved DR requirements |
| Archive                   | Independently governed archive locations                                                                       |
| Managed table maintenance | Table-aware compaction and retention                                                                           |
| Data classification       | Separate raw sensitive data, curated data and audit evidence                                                   |
| Disaster recovery         | Recover complete committed snapshots and validate source boundaries                                            |

### **Rationale**

- Supports the existing Azure and SQL Server ecosystem.
- Allows independent storage and compute scaling.
- Provides governed access to the lakehouse.
- Supports reliable analytical processing over object data.
- Avoids relying on uncontrolled file-directory state.
- Enables replay, recovery and financial reconciliation.

### **Accepted trade-offs**

- Network I/O becomes part of the query path.
- File layout and metadata management require active engineering.
- Asynchronous geographic copies can lag.
- Backup and retention require independent design.
- Access requires both cloud authorization and platform governance.

This is a proposed architecture for our educational capstone, not a production deployment that has already been approved or provisioned.

# **11. Troubleshooting, anti-patterns and production best practices**

## **11.1 Object storage troubleshooting matrix**

| Symptom              | Possible cause                                                               | Investigation                                          |
| -------------------- | ---------------------------------------------------------------------------- | ------------------------------------------------------ |
| HTTP 403             | Missing authorization, policy restriction or network access rule             | Check principal, IAM, Unity Catalog and storage policy |
| HTTP 404             | Wrong key, deleted object or incorrect snapshot/file location                | Verify exact path and table metadata                   |
| HTTP 409 or 412      | Conflict or failed conditional operation                                     | Re-read current metadata before retrying               |
| HTTP 429             | Throttling or rate limit                                                     | Inspect request patterns and concurrency               |
| HTTP 503             | Temporary unavailability or service throttling                               | Back off, inspect service metrics                      |
| High GET latency     | Network distance, small reads or connection behavior                         | Inspect region topology and request timing             |
| Slow listings        | Too many objects or overly broad prefixes                                    | Restrict scope and use incremental discovery           |
| Low scan throughput  | Network, storage, CPU or insufficient parallelism                            | Correlate storage and Spark execution metrics          |
| Missing Delta file   | Manual deletion, broken replication or lifecycle rule                        | Identify affected snapshot and approved recovery path  |
| Failed volume access | Namespace privileges, incorrect credential or external-location restrictions | Inspect Unity Catalog and cloud access                 |
| High storage costs   | Retained versions, redundant data, retrieval charges or requests             | Analyze usage by storage class and operation           |

Status-code meanings vary by provider and operation. Inspect the complete response and documented error code, not just its HTTP number.

## **11.2 Throttling and exponential backoff**

Suppose a transient storage request fails.

Immediately issuing thousands of retries can aggravate overload.

An illustrative exponential backoff algorithm:

\\[ delay_n=\min(cap,base\times2^n) \\]

With base delay 100 ms and cap 2 seconds:

| Retry attempt | Backoff  |
| ------------- | -------- |
| 0             | 100 ms   |
| 1             | 200 ms   |
| 2             | 400 ms   |
| 3             | 800 ms   |
| 4             | 1,600 ms |
| 5             | 2,000 ms |

Adding randomized jitter can reduce synchronized retry behavior among distributed workers.

Production retry logic should:

- Respect provider retry guidance.
- Distinguish transient from permanent failures.
- Bound retry counts and total elapsed time.
- Honor server retry instructions where applicable.
- Avoid retrying non-idempotent operations incorrectly.
- Capture diagnostic context.

## **11.3 Important production anti-patterns**

| Anti-pattern                                                | Consequence                                          | Preferred approach                               |
| ----------------------------------------------------------- | ---------------------------------------------------- | ------------------------------------------------ |
| Using object storage as a conventional SQL Server disk      | Incorrect semantics and poor operational performance | Use supported database storage                   |
| Storing one object per financial transaction                | Excessive namespace overhead                         | Batch into suitable files                        |
| Partitioning by every customer ID                           | High-cardinality partition explosion                 | Select layout from actual analytics requirements |
| Listing the complete historical lake on every run           | Increasing planning and discovery delays             | Incremental discovery and restricted prefixes    |
| Sharing a storage account key among developers              | Excessive privileges and difficult revocation        | Managed identities and governed credentials      |
| Reading raw files beneath Delta tables                      | Invalid table state                                  | Use Delta-aware readers                          |
| Manually deleting files in managed tables                   | Broken snapshots                                     | Table-aware maintenance                          |
| Assuming replication is a backup                            | Deletion or corruption may also replicate            | Independent recoverability controls              |
| Assuming strong object consistency gives table transactions | Mixed logical states                                 | Transactional table protocol                     |
| Treating all cloud archive tiers identically                | Unexpected latency or charges                        | Evaluate provider-specific retrieval semantics   |
| Assuming cross-region replication is immediately complete   | Invalid disaster recovery snapshots                  | Validate complete recoverable commits            |

## **11.4 Storage observability**

A production data engineer should monitor several layers.

**Persistent storage**

- Stored bytes
- Object count
- Request rate
- Error rate
- Request latency
- Replication status

**Network**

- Transfer throughput
- Connection failures
- Endpoint reachability
- DNS behavior
- Regional traffic

**Databricks compute**

- Task duration
- Bytes scanned
- Files scanned
- CPU utilization
- Shuffle and spill
- Task retries

**Governance and correctness**

- Unauthorized attempts
- Ingestion freshness
- Reconciliation failures
- Missing files
- Retention violations
- Recovery validation

A slow Spark query should not automatically be classified as a Spark problem.

The bottleneck may lie in the storage layer, network, metadata planning or physical data layout.

## **11.5 Production storage readiness checklist**

### **Banking storage engineering checklist**

0/20

**Storage architecture**

Appropriate storage type selected

Raw and managed table paths separated

Failure domains documented

Storage location and residency approved

File layout aligned with access patterns

**Security and governance**

Managed identity or role configured

Cloud permissions scoped to required paths

Unity Catalog authorization configured

Sensitive information excluded from object names

Network access controls validated

**Reliability**

Recovery objectives defined

Independent recoverability verified

Replication lag monitored

Complete analytical snapshot recovery tested

Table-aware retention configured

**Operations and performance**

Object counts and sizes monitored

Listing and read performance baselined

Retry behavior is bounded and safe

Storage and compute metrics correlated

Source-to-target monetary totals reconciled

# **12. Key takeaways, official references and next lesson**

## **12.1 Lesson summary**

| Concept                 | Essential understanding                                               |
| ----------------------- | --------------------------------------------------------------------- |
| Block storage           | Addressable storage blocks suitable for database and filesystem use   |
| File storage            | Shared file and directory abstractions                                |
| Object storage          | Scalable key-addressed data accessed through storage APIs             |
| Object key              | Logical object identifier, not necessarily a physical directory entry |
| Hierarchical namespace  | First-class directory operations in supported cloud configurations    |
| Strong consistency      | Documented successful changes visible to subsequent operations        |
| Conditional write       | Protects against an unexpected current object state                   |
| Atomic object operation | Does not imply a multi-object table transaction                       |
| Replication             | Creates redundant data representations                                |
| Erasure coding          | Maintains recoverability using data and parity fragments              |
| Durability              | Protection against permanent data loss                                |
| Availability            | Ability to access data when required                                  |
| Multipart upload        | Divides a large upload into independently transferred parts           |
| Range read              | Retrieves selected bytes rather than an entire object                 |
| Small-file problem      | Excessive object and request overhead                                 |
| Storage credential      | Governed cloud-access mechanism                                       |
| External location       | Governed association between an identity mechanism and storage path   |
| Unity Catalog volume    | Governed access to files                                              |
| Lifecycle policy        | Controls transitions or expiration of eligible storage objects        |
| Delta metadata          | Defines the committed analytical table state                          |

## **12.2 The engineering mental model**

Who owns business transaction truth?

SQL Server operational ledger

Where are persistent analytical bytes stored?

ADLS / S3 / GCS

How are bytes logically addressed?

Object keys and namespaces

How is physical data protected?

Redundancy, integrity checks and repair

Which files belong to a committed table?

Transactional table metadata

Who can access structured data and files?

Unity Catalog and cloud authorization

How is data transferred?

Network storage APIs

How is the analysis executed?

Distributed Spark and analytical compute

This separation of responsibilities is fundamental to both the scalability and complexity of the Databricks platform.

## **12.3 Local implementation validation**

| Validation                                   | Result              |
| -------------------------------------------- | ------------------- |
| Synthetic source transactions                | 100 records         |
| Generated object namespace                   | 10 JSONL files      |
| Total local stored bytes                     | 10,642 bytes        |
| Selected date partition                      | 5 files, 50 records |
| Selected local stored bytes                  | 5,326 bytes         |
| Transaction IDs unique                       | Passed              |
| Currency reconciliation                      | Passed              |
| Duplicate snapshot commit filename rejected  | Passed              |
| Uncommitted object excluded from snapshot    | Passed              |
| Historical snapshot amounts preserved        | Passed              |
| Object payload checksum validation           | Passed              |
| Live cloud performance benchmark             | Not performed       |
| Live Databricks external-location deployment | Not performed       |

The two local implementations demonstrate the fundamental namespace and snapshot semantics. They do not establish production cloud performance, distributed concurrency guarantees or fault tolerance.

## **12.4 Official references**

### **Microsoft Azure**

1. [Azure Data Lake Storage hierarchical namespace](https://learn.microsoft.com/en-us/azure/storage/blobs/data-lake-storage-namespace?utm_source=chatgpt.com)
2. [Azure Storage redundancy](https://learn.microsoft.com/en-us/azure/storage/common/storage-redundancy?utm_source=chatgpt.com)
3. [Manage concurrency in Azure Blob Storage](https://learn.microsoft.com/en-us/azure/storage/blobs/concurrency-manage?utm_source=chatgpt.com)
4. [Azure Storage account overview](https://learn.microsoft.com/en-us/azure/storage/common/storage-account-overview?utm_source=chatgpt.com)
5. [Azure storage service architecture selection](https://learn.microsoft.com/en-us/azure/architecture/guide/technology-choices/storage-options?utm_source=chatgpt.com)

### **Amazon Web Services**

6. [Amazon S3 user guide and consistency model](https://docs.aws.amazon.com/AmazonS3/latest/userguide/Welcome.html?utm_source=chatgpt.com)
7. [Amazon S3 performance guidelines](https://docs.aws.amazon.com/AmazonS3/latest/userguide/optimizing-performance-guidelines.html?utm_source=chatgpt.com)
8. [Amazon S3 conditional writes](https://docs.aws.amazon.com/AmazonS3/latest/userguide/conditional-writes.html?utm_source=chatgpt.com)
9. [Amazon S3 API reference](https://docs.aws.amazon.com/AmazonS3/latest/API/Welcome.html?utm_source=chatgpt.com)

### **Google Cloud**

10. [Cloud Storage consistency](https://cloud.google.com/storage/docs/consistency?utm_source=chatgpt.com)
11. [Cloud Storage availability and durability](https://cloud.google.com/storage/docs/availability-durability?utm_source=chatgpt.com)
12. [Cloud Storage bucket locations](https://cloud.google.com/storage/docs/locations?utm_source=chatgpt.com)
13. [Cloud Storage request preconditions](https://cloud.google.com/storage/docs/request-preconditions?utm_source=chatgpt.com)

### **Databricks**

14. [Connect to ADLS Gen2 external locations](https://learn.microsoft.com/en-us/azure/databricks/connect/unity-catalog/cloud-storage/storage-credentials?utm_source=chatgpt.com)
15. [Connect to cloud object storage using Unity Catalog](https://learn.microsoft.com/en-us/azure/databricks/connect/unity-catalog/?utm_source=chatgpt.com)
16. [Govern access to cloud object storage](https://learn.microsoft.com/en-us/azure/databricks/getting-started/starter-journey/access-your-data/cloud-object-storage/?utm_source=chatgpt.com)
17. [Unity Catalog best practices](https://docs.databricks.com/aws/en/data-governance/unity-catalog/best-practices/?utm_source=chatgpt.com)
18. [CREATE VOLUME SQL reference](https://docs.databricks.com/aws/en/sql/language-manual/sql-ref-syntax-ddl-create-volume?utm_source=chatgpt.com)
19. [Delta Lake transaction log protocol](https://github.com/delta-io/delta/blob/master/PROTOCOL.md?utm_source=chatgpt.com)
20. [Databricks Data Engineer Associate certification](https://www.databricks.com/learn/certification/data-engineer-associate?utm_source=chatgpt.com)

### **Recommended engineering books**

| Book                                    | Focus                                                         |
| --------------------------------------- | ------------------------------------------------------------- |
| *Designing Data-Intensive Applications* | Distributed storage, replication, consistency and reliability |
| *Fundamentals of Data Engineering*      | Data storage lifecycle and architectural decisions            |
| *Database Internals* — Alex Petrov      | Storage structures and distributed system mechanisms          |
| *Learning Spark*, 2nd edition           | Distributed analytical processing and data sources            |

## **12.5 Roadmap progress**

## **Databricks Data Engineering Master Roadmap v2.0**

Phase 01

Complete roadmap

# **4 / 80**

Phase 01

# **4 / 6**

5% of all lessons delivered · 66.7% of Phase 01 delivered

**Lesson 01 — Introduction to Data Engineering & the Modern Data Ecosystem**

Delivered

**Lesson 02 — OLTP, OLAP, Batch & Streaming Processing**

Delivered

**Lesson 03 — Databases, Data Warehouses, Data Lakes & Lakehouses**

Delivered

**Lesson 04 — Cloud Object Storage Architecture: ADLS, S3 & GCS**

Delivered

**Lesson 05 — Data File Formats: CSV, JSON, Avro, Parquet & ORC Internals**

Next lesson

**Lesson 06 — ETL, ELT, CDC, Incremental Processing & Pipeline Fundamentals**

Upcoming

**Milestone M01 — Source Data Foundations**

Target completion: Lesson 06

# **Next lesson**

## **Lesson 05 — Data File Formats: CSV, JSON, Avro, Parquet & ORC Internals**

Now that we understand the distributed storage infrastructure, we need to learn how the actual data is physically encoded inside objects.

This will be one of the most important foundational lessons before starting Spark internals and Delta Lake.

### **Upcoming technical topics**

- Text versus binary serialization.
- Row-oriented versus column-oriented file formats.
- CSV parsing internals.
- JSON trees, nested structures and schema inference.
- Avro serialization and schema resolution.
- Parquet file layout.
- Parquet magic bytes, footer and metadata.
- Row groups, column chunks and pages.
- Dictionary encoding.
- Run-length encoding.
- Bit packing.
- Delta encoding.
- Definition and repetition levels.
- Snappy, Gzip, Zstandard and other compression codecs.
- ORC stripes and indexes.
- Column projection and predicate pushdown.
- File splitting and Spark scan parallelism.
- SQL Server columnstore comparisons.
- Schema evolution.
- Financial decimal and timestamp representations.
- PyArrow metadata inspection.
- Actual file-size comparisons and read benchmarks.
- Enterprise banking file-format decisions.

## **Reusable lesson prompt**

Start Lesson 05 — Data File Formats: CSV, JSON, Avro, Parquet & ORC Internals. Follow our Databricks Data Engineering Master Roadmap v2.0 and established 12-section learning standard. Teach me in full technical detail, including physical file structures, row and column storage, serialization, compression algorithms, encoding, Parquet row groups, column chunks, pages, statistics, definition and repetition levels, predicate pushdown, ORC stripes, Avro schema resolution, SQL Server columnstore comparisons, Spark execution, internal diagrams, worked calculations, PyArrow implementations, actual file-size and read-performance benchmarks, enterprise banking scenarios, practical laboratories and official references. No knowledge assessment.

&#x20;Copy promptStart Lesson 05&#x20;

**Lesson 04 complete.**

The most important engineering principle from this lesson is that **object storage provides scalable persistent data access, while the transactional table format establishes the logical meaning and consistency of the analytical dataset.** Understanding the distinction prepares us to study Parquet, Spark execution and Delta Lake internals in much greater depth.
