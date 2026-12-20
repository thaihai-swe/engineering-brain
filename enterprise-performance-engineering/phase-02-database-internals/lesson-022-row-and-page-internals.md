---
status: learning
tags: [databases, database-internals, storage-engine]
updated: 2026-12
---
# **Lesson 22 — Physical Row & Page Internals**

**Phase 02 — Advanced Database Internals Engineering**

Enterprise Performance Engineering Master Course

| Attribute               | Scope                                                                                       |
| ----------------------- | ------------------------------------------------------------------------------------------- |
| Previous lesson         | 21 — Database Engine Source Code & Architecture                                             |
| Current lesson          | 22 — Physical Row & Page Internals                                                          |
| Next lesson             | 23 — Advanced B-Tree Implementation                                                         |
| Database engines        | SQL Server 2022/2025, PostgreSQL 18, MySQL 8.4 LTS                                          |
| Engineering level       | Advanced / Database Engine Internals                                                        |
| Implementation project  | MiniDB v0.2 — Persistent Page Storage                                                       |
| Implementation language | Python                                                                                      |
| Learning approach       | Internal architecture, binary structures, calculations, diagnostics, practical laboratories |

In Lesson 21, we studied the architecture of a database engine, from SQL parsing through query execution and storage. In this lesson, we move below the execution engine into the physical storage layer.

Our objective is to understand exactly how a relational database transforms a logical row into binary data, organizes that data into pages, locates records, handles updates, manages fragmentation, and retrieves data from persistent storage.

This knowledge is fundamental to understanding why an execution plan behaves the way it does at the storage-engine level.

## **Lesson contents**

| Section | Topic                                       |
| ------- | ------------------------------------------- |
| 1       | Physical storage architecture               |
| 2       | Binary data representation                  |
| 3       | Physical row architecture                   |
| 4       | Fixed-length and variable-length storage    |
| 5       | Database page architecture                  |
| 6       | Slotted-page implementation                 |
| 7       | SQL Server row and page internals           |
| 8       | PostgreSQL heap and tuple internals         |
| 9       | MySQL InnoDB record and page internals      |
| 10      | Physical row identifiers                    |
| 11      | Row insertion, deletion and update          |
| 12      | Row versions and MVCC storage               |
| 13      | Overflow and large-object storage           |
| 14      | Fragmentation and page splits               |
| 15      | Page density and performance mathematics    |
| 16      | Page integrity and checksums                |
| 17      | Execution plan and physical I/O correlation |
| 18      | Enterprise banking performance case study   |
| 19      | MiniDB v0.2 implementation                  |
| 20      | Practical laboratories                      |
| 21      | Production engineering guidelines           |
| 22      | Cross-engine comparison and next lesson     |

# **1. Physical storage architecture**

## **1.1 Logical storage versus physical storage**

Consider the following SQL statement:

```
SELECT AccountId, Balance
FROM Accounts
WHERE AccountId = 1001;
```

At the SQL language level, we think in terms of tables, rows and columns.

However, a storage engine operates on bytes, memory addresses, pages, record offsets and storage files.

From a logical SQL statement to physical database storage.

The database engine does not normally issue an operating-system read for every individual row. It manages storage primarily in units called **pages**.

## **1.2 Storage hierarchy**

| Storage unit            | Responsibility                                  |
| ----------------------- | ----------------------------------------------- |
| Database                | Logical collection of database objects          |
| Tablespace / filegroup  | Storage organization                            |
| Data file               | Persistent byte-addressable file                |
| Extent                  | Group of allocated pages, where applicable      |
| Page                    | Fundamental database storage unit               |
| Slot / record directory | Record location metadata                        |
| Record                  | Physical representation of a row or index entry |
| Field                   | Encoded column value                            |
| Byte                    | Binary storage unit                             |

## **1.3 Default database page sizes**

SQL Server

8 KiB

PostgreSQL

8 KiB

MySQL InnoDB

16 KiB

Default uncompressed database page sizes.

| Engine     | Default page size | Configurability                       |
| ---------- | ----------------- | ------------------------------------- |
| SQL Server | 8,192 bytes       | Fixed                                 |
| PostgreSQL | 8,192 bytes       | Build-time configuration              |
| InnoDB     | 16,384 bytes      | Instance initialization configuration |

InnoDB supports other page sizes, including 4, 8, 32 and 64 KiB, subject to feature restrictions.

A database page is not necessarily equivalent to an operating-system memory page, a filesystem block or an SSD physical sector.

These are separate abstraction layers.

# **2. Binary data representation**

## **2.1 A row is not stored as SQL text**

Consider an account record:

```
CREATE TABLE Accounts
(
    AccountId BIGINT NOT NULL,
    CustomerId INT NOT NULL,
    Balance DECIMAL(19, 4) NOT NULL,
    Status CHAR(1) NOT NULL,
    AccountName VARCHAR(100) NULL
);
```

Logical representation:

| Column      | Value      |
| ----------- | ---------- |
| AccountId   | 1001       |
| CustomerId  | 500        |
| Balance     | 12500.7500 |
| Status      | A          |
| AccountName | Savings    |

The engine does not generally store this as:

```
1001,500,12500.7500,A,Savings
```

Instead, each value is encoded according to its data type and the engine's physical record format.

## **2.2 Integer encoding**

The integer `1001` in hexadecimal is:

\\[ 1001\_{10}=03E9\_{16} \\]

An eight-byte little-endian representation is:

BIGINT — 1001 — little-endian representation

E9

0

03

1

00

2

00

3

00

4

00

5

00

6

00

7

Byte offsets 0–7

Python demonstration:

```
import structvalue = 1001encoded = struct.pack("<q", value)print(encoded.hex(" "))decoded = struct.unpack("<q", encoded)[0]print(decoded)
```

Output:

```
e9 03 00 00 00 00 00 00
1001
```

The exact on-disk byte order is engine- and field-specific. InnoDB, for example, uses different encodings for certain indexed numeric fields to support ordering.

## **2.3 Common fixed-width data types**

| Data type                   | SQL Server | PostgreSQL | MySQL                     |
| --------------------------- | ---------- | ---------- | ------------------------- |
| SMALLINT                    | 2 bytes    | 2 bytes    | 2 bytes                   |
| INT / INTEGER               | 4 bytes    | 4 bytes    | 4 bytes                   |
| BIGINT                      | 8 bytes    | 8 bytes    | 8 bytes                   |
| REAL / FLOAT4               | 4 bytes    | 4 bytes    | 4 bytes for FLOAT         |
| DOUBLE precision equivalent | 8 bytes    | 8 bytes    | 8 bytes                   |
| UUID / UNIQUEIDENTIFIER     | 16 bytes   | 16 bytes   | 16 bytes using BINARY(16) |
| DATE                        | 3 bytes    | 4 bytes    | 3 bytes                   |

These sizes exclude row headers, alignment, null metadata, index overhead and compression.

## **2.4 Decimal storage**

Financial systems frequently use exact decimal types rather than floating-point values.

SQL Server uses the following storage sizes for `DECIMAL` and `NUMERIC`:

| Precision | Storage  |
| --------- | -------- |
| 1–9       | 5 bytes  |
| 10–19     | 9 bytes  |
| 20–28     | 13 bytes |
| 29–38     | 17 bytes |

For example:

```
Balance DECIMAL(19, 4)
```

The value occupies nine bytes in the ordinary uncompressed SQL Server representation.

PostgreSQL `NUMERIC` uses a variable-length representation. MySQL `DECIMAL` uses packed decimal groups.

Consequently, identical logical schemas do not necessarily produce identical physical row sizes across engines.

## **2.5 Character encoding**

The number of characters is not always the number of bytes.

| Character | UTF-8 bytes | UTF-16 bytes |
| --------- | ----------- | ------------ |
| A         | 1           | 2            |
| é         | 2           | 2            |
| 中         | 3           | 2            |
| 😀        | 4           | 4            |

This affects row size, index key width, memory grants, network traffic and page density.

# **3. Physical row architecture**

## **3.1 General record structure**

A typical relational record contains more than user-defined column values.

### **Conceptual physical row**

Illustrative layout. Actual ordering and metadata differ between database engines.

The record header may contain information about record type, row visibility, deleted status, transaction metadata, column counts and physical layout.

## **3.2 Why row headers matter**

Assume a table contains only one eight-byte integer.

It is tempting to calculate:

\\[ 1,000,000\times8=8,000,000\text{ bytes} \\]

But actual storage also includes:

- Record headers.
- Page headers.
- Slot entries.
- Alignment and padding.
- Transaction or visibility metadata.
- Unused page space.
- Allocation metadata.
- Index structures.

For narrow tables, metadata can represent a substantial percentage of total storage.

## **3.3 NULL bitmap**

A NULL bitmap represents column nullability using individual bits.

Consider eight columns:

| Column | C1 | C2   | C3 | C4   | C5 | C6 | C7   | C8 |
| ------ | -- | ---- | -- | ---- | -- | -- | ---- | -- |
| Value  | 10 | NULL | 20 | NULL | 30 | 40 | NULL | 50 |

### **Interactive NULL bitmap**

Click any column to toggle its NULL state. This example uses 1 to represent NULL.

C10Value

C21NULL

C30Value

C41NULL

C50Value

C60Value

C71NULL

C80Value

Bitmap, bit 7 to bit 0

**01001010**

Hexadecimal

**0x4A**

Bitmap storage

**1 byte**

The general bitmap storage formula is:

\\[ B=\left\lceil\frac{N}{8}\right\rceil \\]

Where \\(N\\) is the number of represented columns.

| Columns | Bitmap bytes |
| ------- | ------------ |
| 8       | 1            |
| 9       | 2            |
| 16      | 2            |
| 32      | 4            |
| 100     | 13           |
| 1,024   | 128          |

Actual NULL bitmap semantics vary. PostgreSQL, for example, uses set bits to indicate non-NULL attributes in its heap tuple bitmap.

# **4. Fixed-length and variable-length storage**

## **4.1 Fixed-length records**

Consider:

```
CREATE TABLE FixedRecords
(
    Id BIGINT NOT NULL,
    CustomerId INT NOT NULL,
    Status CHAR(1) NOT NULL
);
```

A simplified uncompressed field layout is:

13 bytes of column data, excluding headers and alignment.

The advantage of fixed-width fields is predictable positioning.

An engine can often locate a fixed-width column using a known offset, although nullable attributes, compression and alignment can complicate this.

## **4.2 Variable-length records**

```
CREATE TABLE VariableRecords
(
    Id BIGINT NOT NULL,
    Name VARCHAR(100),
    Email VARCHAR(200),
    Address VARCHAR(500)
);
```

Suppose the values are:

| Column  | Value          | UTF-8 bytes |
| ------- | -------------- | ----------- |
| Name    | Alice          | 5           |
| Email   | a\@example.com | 13          |
| Address | Singapore      | 9           |

Total variable-length payload:

\\[ 5+13+9=27\text{ bytes} \\]

A possible encoding uses an array of cumulative end offsets:

```
Variable column count: 3

End offsets:
5, 18, 27

Payload:
Alicea@example.comSingapore
```

The second value begins at offset 5 and ends at offset 18.

SQL Server uses a related end-offset mechanism in ordinary variable-length records. PostgreSQL and InnoDB use different physical representations.

## **4.3 CHAR versus VARCHAR**

| Property          | CHAR                    | VARCHAR                            |
| ----------------- | ----------------------- | ---------------------------------- |
| Logical length    | Fixed                   | Variable                           |
| Padding semantics | Engine-dependent        | Generally no fixed padding         |
| Short values      | Can waste space         | Usually more compact               |
| Physical access   | Potentially simpler     | Requires length or offset metadata |
| Update growth     | Often predictable       | Can cause record relocation        |
| Compression       | May reduce padding cost | Can also benefit                   |

A common design mistake is using large fixed-width fields for values whose actual lengths vary substantially.

For example, an uncompressed SQL Server `CHAR(200)` containing 20 single-byte characters can consume approximately 180 more payload bytes than the corresponding `VARCHAR(200)`, before metadata differences.

Across 100 million rows, that represents approximately 18 GB of additional raw payload.

# **5. Database page architecture**

## **5.1 What is a page?**

A page is a fixed-size logical storage block managed by the database engine.

A page may contain table rows, index entries, allocation metadata, transaction-related information or large-object data.

A page is usually the unit that the buffer manager caches and the storage engine reads or writes, although physical I/O requests may combine multiple pages.

## **5.2 Generic slotted page**

A conceptual slotted page with records growing from one end and a slot directory growing from the other.

## **5.3 Page header**

A page header can contain:

| Field                 | Purpose                                     |
| --------------------- | ------------------------------------------- |
| Page identifier       | Identifies the page                         |
| Page type             | Data, index, allocation or other            |
| Free-space boundaries | Tracks available storage                    |
| Record or slot count  | Tracks page entries                         |
| Previous/next page    | Supports linked structures where applicable |
| Page LSN              | Relates the page to recovery log state      |
| Checksum              | Detects corruption                          |
| Flags                 | Engine-specific page state                  |

Not every database uses every field.

## **5.4 Why not store rows directly in files?**

Imagine a file containing variable-length rows without page boundaries or a directory.

Updating one row from 100 bytes to 500 bytes could require shifting a large portion of the file.

A page-based architecture limits many such changes to individual pages and provides predictable addressing, caching, recovery and allocation.

For a simplified file containing contiguous 8 KiB pages:

\\[ \text{FileOffset}=\text{PageId}\times8192 \\]

Page 100 begins at byte offset 819,200.

Real database file formats can contain additional addressing rules and metadata.

# **6. Slotted-page implementation**

## **6.1 The physical addressing problem**

Suppose record B starts at byte offset 300.

If the database compacts the page and moves B to offset 180, references to byte offset 300 would become invalid.

The solution is a level of indirection.

```
Logical record reference
        |
        v
(Page ID, Slot ID)
        |
        v
Slot directory entry
        |
        v
Current byte offset
        |
        v
Record bytes
```

A record can move within the page while its slot identifier remains unchanged, provided the engine preserves that slot.

## **6.2 Interactive page simulation**

## **Slotted-page simulator**

Teaching model: 1,024-byte page, 32-byte header and 4-byte slot entries.

Record bytes

# **430**

Free bytes

# **550**

Slots

# **3**

New record size

100 bytes

Insert recordCompact pageReset

Slot 0

140 B&#x20;

Slot 1

180 B&#x20;

Slot 2

110 B&#x20;

Delete a record, then compact the page to reclaim its payload space. Slot identifiers remain allocated in this simplified model.

## **6.3 Free-space calculation**

For a simplified page:

\\[ F=P-H-\sum\_{i=1}^{n}R_i-nS \\]

Where:

| Symbol    | Meaning           |
| --------- | ----------------- |
| \\(F\\)   | Free space        |
| \\(P\\)   | Page size         |
| \\(H\\)   | Header size       |
| \\(R_i\\) | Size of record i  |
| \\(n\\)   | Number of records |
| \\(S\\)   | Slot entry size   |

For an 8,192-byte page, 96-byte header, 40 records of 180 bytes each and two-byte slots:

\\[ F=8192-96-(40\times180)-(40\times2) \\]

\\[ F=816\text{ bytes} \\]

This calculation is foundational for understanding page density and storage amplification.

# **7. SQL Server row and page internals**

## **7.1 SQL Server page structure**

SQL Server uses fixed 8 KiB pages.

An ordinary data page contains a 96-byte page header, record storage, free space and a slot array.

### **SQL Server data page — 8,192 bytes**

Schematic layout, not drawn to byte scale.

## **7.2 SQL Server page types**

| Page type         | Responsibility                       |
| ----------------- | ------------------------------------ |
| Data              | Heap or clustered index leaf records |
| Index             | B-tree index entries                 |
| PFS               | Page Free Space information          |
| GAM               | Global Allocation Map                |
| SGAM              | Shared Global Allocation Map         |
| IAM               | Index Allocation Map                 |
| DCM               | Differential Changed Map             |
| BCM               | Bulk Changed Map                     |
| LOB-related pages | Large-object storage                 |

These page types collectively support record access, allocation management, backup operations and storage organization.

## **7.3 Extents**

An extent consists of eight contiguous SQL Server pages.

\\[ 8\times8192=65,536\text{ bytes} \\]

**P0**

8 KiB

**P1**

8 KiB

**P2**

8 KiB

**P3**

8 KiB

**P4**

8 KiB

**P5**

8 KiB

**P6**

8 KiB

**P7**

8 KiB

One extent = 64 KiB

SQL Server distinguishes uniform extents and mixed extents. Modern SQL Server versions generally favor uniform extent allocation for user objects under default settings.

## **7.4 Important page header fields**

When inspecting a page using SQL Server diagnostic commands, you may encounter:

| Field           | Meaning                  |
| --------------- | ------------------------ |
| `m_pageId`      | File and page identifier |
| `m_type`        | Page type                |
| `m_level`       | Index tree level         |
| `m_slotCnt`     | Slot count               |
| `m_freeCnt`     | Free bytes               |
| `m_freeData`    | Free-data boundary       |
| `m_prevPage`    | Previous page reference  |
| `m_nextPage`    | Next page reference      |
| `m_lsn`         | Page log sequence number |
| `m_ghostRecCnt` | Ghost record count       |

These are implementation details rather than a stable application programming contract.

## **7.5 Ordinary SQL Server data record format**

Representative uncompressed SQL Server data record. Compression, sparse columns and other record types introduce different layouts.

### **Example row-size calculation**

```
CREATE TABLE dbo.Accounts
(
    AccountId BIGINT NOT NULL,
    CustomerId INT NOT NULL,
    Balance DECIMAL(19,4) NOT NULL,
    Status CHAR(1) NOT NULL,
    AccountName VARCHAR(100) NULL
);
```

Assume `AccountName` contains 20 single-byte characters.

| Component              | Bytes  |
| ---------------------- | ------ |
| Record header          | 4      |
| AccountId              | 8      |
| CustomerId             | 4      |
| Balance                | 9      |
| Status                 | 1      |
| Column count           | 2      |
| NULL bitmap            | 1      |
| Variable column count  | 2      |
| Variable column offset | 2      |
| AccountName            | 20     |
| **Record size**        | **53** |
| Slot entry             | 2      |
| **Total per record**   | **55** |

This estimate assumes an ordinary uncompressed row without additional versioning metadata.

Maximum theoretical rows per page:

\\[ \left\lfloor\frac{8192-96}{55}\right\rfloor=147 \\]

For 10 million rows:

\\[ \left\lceil\frac{10,000,000}{147}\right\rceil=68,028 \\]

Approximate leaf data size:

\\[ 68,028\times8192\approx531.47\text{ MiB} \\]

Actual storage can be larger due to page density, index structure, allocation and workload behavior.

## **7.6 Heap versus clustered index**

**Heap**

Data pages without clustered-key ordering.

**Clustered index**

Data records stored at B-tree leaf level.

| Characteristic      | Heap                        | Clustered index                            |
| ------------------- | --------------------------- | ------------------------------------------ |
| Row locator         | RID                         | Clustered key, with uniquifier when needed |
| Key ordering        | None                        | Logical clustered-key order                |
| Nonclustered lookup | RID Lookup                  | Key Lookup                                 |
| Growing record      | May create forwarded record | May require page reorganization or split   |
| Range access        | No inherent key order       | Efficient with suitable key                |
| Leaf structure      | Data pages                  | Data pages                                 |

Logical key ordering does not imply that all pages are physically contiguous on disk.

## **7.7 Inspecting SQL Server pages**

For production diagnostics, begin with documented interfaces.

```
SELECT
    page_count,
    record_count,
    avg_record_size_in_bytes,
    avg_page_space_used_in_percent,
    avg_fragmentation_in_percent,
    forwarded_record_count,
    ghost_record_count
FROM sys.dm_db_index_physical_stats
(
    DB_ID(),
    OBJECT_ID('dbo.Accounts'),
    NULL,
    NULL,
    'DETAILED'
);
```

`DETAILED` mode can be expensive on large objects. Use it selectively.

To inspect an identified page:

```
SELECT *
FROM sys.dm_db_page_info
(
    DB_ID(),
    1,       -- Example file ID
    100,     -- Example page ID
    'DETAILED'
);
```

Replace the example identifiers with pages belonging to the target database object.

For advanced laboratory exploration:

```
DBCC TRACEON(3604);

DBCC PAGE
(
    'StorageLab',
    1,
    100,
    3
);

DBCC TRACEOFF(3604);
```

`DBCC PAGE` is an undocumented diagnostic interface. Its output and behavior should not be treated as a stable production dependency.

# **8. PostgreSQL heap and tuple internals**

## **8.1 PostgreSQL storage architecture**

PostgreSQL ordinarily stores table data in heap relations, with separate index relations.

Unlike a SQL Server clustered index or an InnoDB clustered index, PostgreSQL's ordinary B-tree index does not contain the complete table row as its leaf record.

\#chatgpt-mermaid-\_r_2j2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2j2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2j2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2j2\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2j2\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2j2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2j2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2j2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2j2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2j2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2j2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2j2\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2j2\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2j2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2j2\_ p{margin:0;}#chatgpt-mermaid-\_r_2j2\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2j2\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2j2\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2j2\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2j2\_ .label text,#chatgpt-mermaid-\_r_2j2\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2j2\_ .node rect,#chatgpt-mermaid-\_r_2j2\_ .node circle,#chatgpt-mermaid-\_r_2j2\_ .node ellipse,#chatgpt-mermaid-\_r_2j2\_ .node polygon,#chatgpt-mermaid-\_r_2j2\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2j2\_ .rough-node .label text,#chatgpt-mermaid-\_r_2j2\_ .node .label text,#chatgpt-mermaid-\_r_2j2\_ .image-shape .label,#chatgpt-mermaid-\_r_2j2\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2j2\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2j2\_ .rough-node .label,#chatgpt-mermaid-\_r_2j2\_ .node .label,#chatgpt-mermaid-\_r_2j2\_ .image-shape .label,#chatgpt-mermaid-\_r_2j2\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2j2\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2j2\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2j2\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2j2\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2j2\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2j2\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2j2\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2j2\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2j2\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2j2\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2j2\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2j2\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2j2\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2j2\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2j2\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2j2\_ .icon-shape,#chatgpt-mermaid-\_r_2j2\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2j2\_ .icon-shape p,#chatgpt-mermaid-\_r_2j2\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2j2\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2j2\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2j2\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2j2\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2j2\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2j2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2j2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2j2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2j2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2j2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2j2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2j2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2j2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2j2\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2j2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2j2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2j2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2j2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2j2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2j2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2j2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2j2\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2j2\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2j2\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2j2\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2j2\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2j2\_ .node rect,#chatgpt-mermaid-\_r_2j2\_ .node circle,#chatgpt-mermaid-\_r_2j2\_ .node ellipse,#chatgpt-mermaid-\_r_2j2\_ .node polygon,#chatgpt-mermaid-\_r_2j2\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2j2\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2j2\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2j2\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2j2\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2j2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}PostgreSQL TableMain Relation ForkFree Space MapVisibility MapTOAST Relation if requiredHeap Page 0Heap Page 1Heap Page NB-tree IndexIndex Entry with Heap TID

| Relation fork | Purpose                                    |
| ------------- | ------------------------------------------ |
| Main          | Table or index data                        |
| FSM           | Free Space Map                             |
| VM            | Visibility Map                             |
| Init          | Initialization fork for unlogged relations |

## **8.2 PostgreSQL page structure**

### **PostgreSQL heap page**

Item identifiers grow from the beginning of the page, while tuples grow from the end. Ordinary heap pages have no index-specific special-space payload.

The page header includes:

| Field                 | Purpose                           |
| --------------------- | --------------------------------- |
| `pd_lsn`              | Page log sequence number          |
| `pd_checksum`         | Page checksum                     |
| `pd_flags`            | Page flags                        |
| `pd_lower`            | Start of contiguous free space    |
| `pd_upper`            | End of contiguous free space      |
| `pd_special`          | Start of special space            |
| `pd_pagesize_version` | Page size and layout version      |
| `pd_prune_xid`        | Transaction hint used for pruning |

Contiguous free space is approximately:

\\[ pd\\\_upper-pd\\\_lower \\]

## **8.3 PostgreSQL tuple header**

An ordinary heap tuple has a fixed header of 23 bytes before alignment and optional metadata.

t_xmin

4 bytes — inserting transaction

t_xmax

4 bytes — deleting/updating or locking transaction information

t_field3

4 bytes — command or related metadata

t_ctid

6 bytes — tuple reference

t_infomask2

2 bytes — attribute count and flags

t_infomask

2 bytes — tuple state flags

t_hoff

1 byte — user-data offset

Optional bitmap and padding

Variable size

User attribute data

Fixed and variable-length values

On common 64-bit builds, the header without a NULL bitmap is aligned to 24 bytes.

PostgreSQL's transaction metadata is an important reason why a narrow PostgreSQL heap tuple may require more overhead than an equivalent ordinary SQL Server record.

## **8.4 PostgreSQL alignment**

Consider two schemas:

```
CREATE TABLE alignment_a
(
    flag BOOLEAN,
    id BIGINT,
    code SMALLINT
);

CREATE TABLE alignment_b
(
    id BIGINT,
    code SMALLINT,
    flag BOOLEAN
);
```

The logical payload is identical:

\\[ 1+8+2=11\text{ bytes} \\]

But alignment can produce different physical sizes.

**Layout A — illustrative alignment**

**Layout B — illustrative alignment**

B = BOOLEAN, S = SMALLINT. Actual alignment depends on type, platform and tuple representation.

For high-volume tables, column ordering can sometimes improve storage density.

Measure before undertaking schema migrations solely for alignment savings.

## **8.5 PostgreSQL CTID**

Every physical heap tuple can be identified using its `ctid`.

```
SELECT
    ctid,
    xmin,
    xmax,
    account_id,
    balance
FROM accounts;
```

Example output:

| ctid  | xmin | xmax | account_id | balance    |
| ----- | ---- | ---- | ---------- | ---------- |
| (0,1) | 750  | 0    | 1001       | 12500.7500 |
| (0,2) | 750  | 0    | 1002       | 3000.0000  |
| (0,3) | 751  | 0    | 1003       | 8500.0000  |

`(0,2)` identifies block 0, item identifier 2.

A CTID is a physical tuple-version identifier, not a permanent business identifier.

It may change after updates or table rewrites.

## **8.6 Inspecting PostgreSQL pages**

PostgreSQL provides the `pageinspect` extension.

```
CREATE EXTENSION IF NOT EXISTS pageinspect;
```

Inspect the page header:

```
SELECT *
FROM page_header(
    get_raw_page('accounts', 0)
);
```

Inspect heap tuples:

```
SELECT
    lp,
    lp_off,
    lp_flags,
    lp_len,
    t_xmin,
    t_xmax,
    t_ctid,
    t_infomask,
    t_infomask2,
    t_hoff
FROM heap_page_items(
    get_raw_page('accounts', 0)
);
```

| Field      | Meaning                         |
| ---------- | ------------------------------- |
| `lp`       | Item identifier                 |
| `lp_off`   | Tuple byte offset               |
| `lp_flags` | Item state                      |
| `lp_len`   | Tuple length                    |
| `t_xmin`   | Inserting transaction           |
| `t_xmax`   | Transaction or locking metadata |
| `t_ctid`   | Tuple reference                 |
| `t_hoff`   | Start of user data              |

These functions generally require elevated privileges.

## **8.7 PostgreSQL page visibility**

The visibility map tracks pages whose tuples are all-visible or all-frozen.

This directly affects index-only scans.

\#chatgpt-mermaid-\_r_2js\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2js\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2js\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2js\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2js\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2js\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2js\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2js\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2js\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2js\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2js\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2js\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2js\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2js\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2js\_ p{margin:0;}#chatgpt-mermaid-\_r_2js\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2js\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2js\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2js\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2js\_ .label text,#chatgpt-mermaid-\_r_2js\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2js\_ .node rect,#chatgpt-mermaid-\_r_2js\_ .node circle,#chatgpt-mermaid-\_r_2js\_ .node ellipse,#chatgpt-mermaid-\_r_2js\_ .node polygon,#chatgpt-mermaid-\_r_2js\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2js\_ .rough-node .label text,#chatgpt-mermaid-\_r_2js\_ .node .label text,#chatgpt-mermaid-\_r_2js\_ .image-shape .label,#chatgpt-mermaid-\_r_2js\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2js\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2js\_ .rough-node .label,#chatgpt-mermaid-\_r_2js\_ .node .label,#chatgpt-mermaid-\_r_2js\_ .image-shape .label,#chatgpt-mermaid-\_r_2js\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2js\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2js\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2js\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2js\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2js\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2js\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2js\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2js\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2js\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2js\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2js\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2js\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2js\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2js\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2js\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2js\_ .icon-shape,#chatgpt-mermaid-\_r_2js\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2js\_ .icon-shape p,#chatgpt-mermaid-\_r_2js\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2js\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2js\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2js\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2js\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2js\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2js\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2js\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2js\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2js\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2js\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2js\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2js\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2js\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2js\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2js\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2js\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2js\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2js\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2js\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2js\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2js\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2js\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2js\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2js\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2js\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2js\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2js\_ .node rect,#chatgpt-mermaid-\_r_2js\_ .node circle,#chatgpt-mermaid-\_r_2js\_ .node ellipse,#chatgpt-mermaid-\_r_2js\_ .node polygon,#chatgpt-mermaid-\_r_2js\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2js\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2js\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2js\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2js\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2js\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Index Only ScanRead Index EntryHeap page all-visible?Return index valuesFetch heap tupleCheck MVCC visibilityYesNo

An index-only scan can therefore still perform heap fetches.

Example:

```
Index Only Scan using ix_accounts_customer
    Heap Fetches: 45000
```

A covering index is necessary for many index-only scans, but it does not guarantee zero heap accesses.

# **9. MySQL InnoDB record and page internals**

## **9.1 InnoDB clustered storage**

InnoDB organizes ordinary table records using a clustered B-tree.

The clustered index is selected using the primary key, an eligible unique non-null index, or an internally generated row identifier when necessary.

\#chatgpt-mermaid-\_r_2k1\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2k1\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2k1\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2k1\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2k1\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2k1\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2k1\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2k1\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2k1\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2k1\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2k1\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2k1\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2k1\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2k1\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2k1\_ p{margin:0;}#chatgpt-mermaid-\_r_2k1\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2k1\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2k1\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2k1\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2k1\_ .label text,#chatgpt-mermaid-\_r_2k1\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2k1\_ .node rect,#chatgpt-mermaid-\_r_2k1\_ .node circle,#chatgpt-mermaid-\_r_2k1\_ .node ellipse,#chatgpt-mermaid-\_r_2k1\_ .node polygon,#chatgpt-mermaid-\_r_2k1\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2k1\_ .rough-node .label text,#chatgpt-mermaid-\_r_2k1\_ .node .label text,#chatgpt-mermaid-\_r_2k1\_ .image-shape .label,#chatgpt-mermaid-\_r_2k1\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2k1\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2k1\_ .rough-node .label,#chatgpt-mermaid-\_r_2k1\_ .node .label,#chatgpt-mermaid-\_r_2k1\_ .image-shape .label,#chatgpt-mermaid-\_r_2k1\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2k1\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2k1\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2k1\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2k1\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2k1\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2k1\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2k1\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2k1\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2k1\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2k1\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2k1\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2k1\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2k1\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2k1\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2k1\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2k1\_ .icon-shape,#chatgpt-mermaid-\_r_2k1\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2k1\_ .icon-shape p,#chatgpt-mermaid-\_r_2k1\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2k1\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2k1\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2k1\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2k1\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2k1\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2k1\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2k1\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2k1\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2k1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2k1\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2k1\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2k1\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2k1\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2k1\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2k1\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2k1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2k1\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2k1\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2k1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2k1\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2k1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2k1\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2k1\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2k1\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2k1\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2k1\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2k1\_ .node rect,#chatgpt-mermaid-\_r_2k1\_ .node circle,#chatgpt-mermaid-\_r_2k1\_ .node ellipse,#chatgpt-mermaid-\_r_2k1\_ .node polygon,#chatgpt-mermaid-\_r_2k1\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2k1\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2k1\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2k1\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2k1\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2k1\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}InnoDB TableClustered IndexSecondary IndexRoot PageInternal PageLeaf PageComplete RowSecondary Key and PrimaryKey

Unlike PostgreSQL, InnoDB secondary index records generally use the clustered key to locate the full row.

## **9.2 InnoDB index page layout**

### **InnoDB index page — default 16 KiB**

Representative ordinary uncompressed InnoDB index page.

## **9.3 Infimum and Supremum records**

InnoDB index pages contain special sentinel records.

```
Infimum
   |
   v
Key 1001
   |
   v
Key 1002
   |
   v
Key 1003
   |
   v
Supremum
```

Infimum represents a boundary below user records on the page. Supremum represents the upper boundary.

User records are logically linked in key order, even when their physical byte positions are not ordered.

## **9.4 InnoDB page directory**

Unlike a conventional one-slot-per-record directory, InnoDB page directory entries represent groups of records.

A directory slot typically owns a small group of records, commonly four to eight for ordinary groups, with exceptions for boundary groups.

The search process is approximately:

\#chatgpt-mermaid-\_r_2k6\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2k6\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2k6\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2k6\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2k6\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2k6\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2k6\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2k6\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2k6\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2k6\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2k6\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2k6\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2k6\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2k6\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2k6\_ p{margin:0;}#chatgpt-mermaid-\_r_2k6\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2k6\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2k6\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2k6\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2k6\_ .label text,#chatgpt-mermaid-\_r_2k6\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2k6\_ .node rect,#chatgpt-mermaid-\_r_2k6\_ .node circle,#chatgpt-mermaid-\_r_2k6\_ .node ellipse,#chatgpt-mermaid-\_r_2k6\_ .node polygon,#chatgpt-mermaid-\_r_2k6\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2k6\_ .rough-node .label text,#chatgpt-mermaid-\_r_2k6\_ .node .label text,#chatgpt-mermaid-\_r_2k6\_ .image-shape .label,#chatgpt-mermaid-\_r_2k6\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2k6\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2k6\_ .rough-node .label,#chatgpt-mermaid-\_r_2k6\_ .node .label,#chatgpt-mermaid-\_r_2k6\_ .image-shape .label,#chatgpt-mermaid-\_r_2k6\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2k6\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2k6\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2k6\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2k6\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2k6\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2k6\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2k6\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2k6\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2k6\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2k6\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2k6\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2k6\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2k6\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2k6\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2k6\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2k6\_ .icon-shape,#chatgpt-mermaid-\_r_2k6\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2k6\_ .icon-shape p,#chatgpt-mermaid-\_r_2k6\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2k6\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2k6\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2k6\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2k6\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2k6\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2k6\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2k6\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2k6\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2k6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2k6\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2k6\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2k6\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2k6\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2k6\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2k6\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2k6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2k6\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2k6\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2k6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2k6\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2k6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2k6\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2k6\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2k6\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2k6\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2k6\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2k6\_ .node rect,#chatgpt-mermaid-\_r_2k6\_ .node circle,#chatgpt-mermaid-\_r_2k6\_ .node ellipse,#chatgpt-mermaid-\_r_2k6\_ .node polygon,#chatgpt-mermaid-\_r_2k6\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2k6\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2k6\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2k6\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2k6\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2k6\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Search for keyBinary search page directoryLocate candidate recordgroupFollow record linksCompare keyMatching record or insertionposition

This reduces directory overhead while supporting efficient within-page searching.

## **9.5 InnoDB COMPACT record format**

A representative clustered leaf record includes:

Variable-length field lengths

NULL bitmap

Record header — 5 bytes

Clustered key fields

DB_TRX_ID — 6 bytes

DB_ROLL_PTR — 7 bytes

Remaining user column data

Conceptual clustered leaf record. A hidden six-byte row ID is also used when InnoDB generates the clustered key.

| System field  | Size    | Purpose                                            |
| ------------- | ------- | -------------------------------------------------- |
| `DB_TRX_ID`   | 6 bytes | Transaction that last inserted or modified the row |
| `DB_ROLL_PTR` | 7 bytes | Reference to undo information                      |
| `DB_ROW_ID`   | 6 bytes | Hidden row ID when required                        |

Secondary index records do not generally contain the same complete MVCC system-field layout as clustered records.

## **9.6 InnoDB row formats**

| Format     | Characteristics                                            |
| ---------- | ---------------------------------------------------------- |
| REDUNDANT  | Older record representation                                |
| COMPACT    | More compact record metadata                               |
| DYNAMIC    | Improved external storage of long variable-length values   |
| COMPRESSED | Compressed page representation with additional constraints |

For modern InnoDB deployments, `DYNAMIC` is the usual default row format.

## **9.7 Inspecting InnoDB metadata**

```
SELECT
    NAME,
    ROW_FORMAT,
    SPACE_TYPE
FROM INFORMATION_SCHEMA.INNODB_TABLES
WHERE NAME = 'storage_lab/accounts';
```

Inspect tablespace information:

```
SELECT
    SPACE,
    NAME,
    PAGE_SIZE,
    ROW_FORMAT,
    FILE_SIZE,
    ALLOCATED_SIZE
FROM INFORMATION_SCHEMA.INNODB_TABLESPACES
WHERE NAME = 'storage_lab/accounts';
```

Inspect index metadata:

```
SELECT
    i.NAME,
    i.INDEX_ID,
    i.SPACE,
    i.PAGE_NO,
    i.N_FIELDS
FROM INFORMATION_SCHEMA.INNODB_INDEXES AS i
JOIN INFORMATION_SCHEMA.INNODB_TABLES AS t
    ON i.TABLE_ID = t.TABLE_ID
WHERE t.NAME = 'storage_lab/accounts';
```

Inspect cached page types:

```
SELECT
    PAGE_TYPE,
    COUNT(*) AS cached_pages
FROM INFORMATION_SCHEMA.INNODB_BUFFER_PAGE
GROUP BY PAGE_TYPE;
```

Querying buffer-page metadata can be expensive on large production instances.

# **10. Physical row identifiers**

## **10.1 Cross-engine addressing**

| Engine                     | Row reference                | Example          |
| -------------------------- | ---------------------------- | ---------------- |
| SQL Server heap            | File ID, Page ID, Slot ID    | 1:100:5          |
| SQL Server clustered table | Clustered key                | AccountId = 1001 |
| PostgreSQL                 | Block number and item offset | (100,5)          |
| InnoDB                     | Clustered key                | AccountId = 1001 |

## **10.2 Why physical identifiers are not business identifiers**

Never design a banking transaction reference around:

- PostgreSQL CTID.
- SQL Server RID.
- Database page numbers.
- Record byte offsets.
- Internal InnoDB hidden row IDs.

These identifiers can change or be reused due to storage maintenance, updates, deletion, page movement or table reconstruction.

Use stable logical identifiers such as account IDs, payment IDs and ledger entry IDs.

# **11. Row insertion, deletion and update**

## **11.1 Insertion lifecycle**

A simplified storage-engine insertion follows this process:

\#chatgpt-mermaid-\_r_2kr\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2kr\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2kr\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2kr\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2kr\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kr\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2kr\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2kr\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2kr\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2kr\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2kr\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2kr\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2kr\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2kr\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2kr\_ p{margin:0;}#chatgpt-mermaid-\_r_2kr\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kr\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kr\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kr\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2kr\_ .label text,#chatgpt-mermaid-\_r_2kr\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kr\_ .node rect,#chatgpt-mermaid-\_r_2kr\_ .node circle,#chatgpt-mermaid-\_r_2kr\_ .node ellipse,#chatgpt-mermaid-\_r_2kr\_ .node polygon,#chatgpt-mermaid-\_r_2kr\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2kr\_ .rough-node .label text,#chatgpt-mermaid-\_r_2kr\_ .node .label text,#chatgpt-mermaid-\_r_2kr\_ .image-shape .label,#chatgpt-mermaid-\_r_2kr\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2kr\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2kr\_ .rough-node .label,#chatgpt-mermaid-\_r_2kr\_ .node .label,#chatgpt-mermaid-\_r_2kr\_ .image-shape .label,#chatgpt-mermaid-\_r_2kr\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2kr\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2kr\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2kr\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2kr\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2kr\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2kr\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2kr\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2kr\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2kr\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2kr\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2kr\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kr\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kr\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2kr\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kr\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2kr\_ .icon-shape,#chatgpt-mermaid-\_r_2kr\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2kr\_ .icon-shape p,#chatgpt-mermaid-\_r_2kr\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2kr\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2kr\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2kr\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2kr\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2kr\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2kr\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2kr\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2kr\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2kr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2kr\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2kr\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2kr\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2kr\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2kr\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2kr\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2kr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2kr\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2kr\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2kr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2kr\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2kr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2kr\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2kr\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2kr\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2kr\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2kr\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2kr\_ .node rect,#chatgpt-mermaid-\_r_2kr\_ .node circle,#chatgpt-mermaid-\_r_2kr\_ .node ellipse,#chatgpt-mermaid-\_r_2kr\_ .node polygon,#chatgpt-mermaid-\_r_2kr\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2kr\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2kr\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2kr\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2kr\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2kr\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Insert logical rowSerialize recordLocate target pageEnough contiguous space?Insert recordReclaimable space?Compact or prune pageAllocate page or splitUpdate page metadataCoordinate logging and dirtypage stateYesNoYesNo

This is a conceptual flow, not the exact internal logging order of every database engine.

## **11.2 Deletion does not always immediately remove bytes**

A logical SQL deletion may leave the physical record in place.

| Engine     | Typical behavior                       |
| ---------- | -------------------------------------- |
| SQL Server | Ghost records in applicable structures |
| PostgreSQL | Dead tuple versions                    |
| InnoDB     | Delete-marked records and undo history |

The engine must consider active transactions, rollback, recovery and concurrent readers before reclaiming space.

## **11.3 Update without record growth**

Suppose:

```
UPDATE Accounts
SET Balance = 15000.0000
WHERE AccountId = 1001;
```

The logical data type remains the same width.

However, fixed-width storage does not guarantee identical update behavior across engines.

SQL Server may modify the existing record while preserving necessary version information. PostgreSQL generally creates a new heap tuple version. InnoDB generally modifies the clustered record and maintains undo information.

## **11.4 Update with record growth**

```
UPDATE Accounts
SET AccountName = 'International Corporate Settlement Account'
WHERE AccountId = 1001;
```

The record may require additional bytes.

Possible outcomes include in-page compaction, record relocation, forwarded records, new tuple versions or B-tree page splits.

## **11.5 SQL Server forwarded records**

In a heap, a growing record may move to another page.

The original location can contain a forwarding stub.

\#chatgpt-mermaid-\_r_2l6\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2l6\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2l6\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2l6\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2l6\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2l6\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2l6\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2l6\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2l6\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2l6\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2l6\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2l6\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2l6\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2l6\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2l6\_ p{margin:0;}#chatgpt-mermaid-\_r_2l6\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2l6\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2l6\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2l6\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2l6\_ .label text,#chatgpt-mermaid-\_r_2l6\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2l6\_ .node rect,#chatgpt-mermaid-\_r_2l6\_ .node circle,#chatgpt-mermaid-\_r_2l6\_ .node ellipse,#chatgpt-mermaid-\_r_2l6\_ .node polygon,#chatgpt-mermaid-\_r_2l6\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2l6\_ .rough-node .label text,#chatgpt-mermaid-\_r_2l6\_ .node .label text,#chatgpt-mermaid-\_r_2l6\_ .image-shape .label,#chatgpt-mermaid-\_r_2l6\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2l6\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2l6\_ .rough-node .label,#chatgpt-mermaid-\_r_2l6\_ .node .label,#chatgpt-mermaid-\_r_2l6\_ .image-shape .label,#chatgpt-mermaid-\_r_2l6\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2l6\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2l6\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2l6\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2l6\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2l6\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2l6\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2l6\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2l6\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2l6\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2l6\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2l6\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2l6\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2l6\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2l6\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2l6\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2l6\_ .icon-shape,#chatgpt-mermaid-\_r_2l6\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2l6\_ .icon-shape p,#chatgpt-mermaid-\_r_2l6\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2l6\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2l6\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2l6\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2l6\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2l6\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2l6\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2l6\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2l6\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2l6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2l6\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2l6\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2l6\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2l6\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2l6\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2l6\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2l6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2l6\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2l6\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2l6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2l6\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2l6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2l6\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2l6\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2l6\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2l6\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2l6\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2l6\_ .node rect,#chatgpt-mermaid-\_r_2l6\_ .node circle,#chatgpt-mermaid-\_r_2l6\_ .node ellipse,#chatgpt-mermaid-\_r_2l6\_ .node polygon,#chatgpt-mermaid-\_r_2l6\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2l6\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2l6\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2l6\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2l6\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2l6\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Nonclustered IndexOriginal RIDForwarding StubDifferent Data PageForwarded Record

This can introduce additional page accesses.

Diagnostic query:

```
SELECT
    OBJECT_NAME(object_id) AS table_name,
    page_count,
    forwarded_record_count
FROM sys.dm_db_index_physical_stats
(
    DB_ID(),
    NULL,
    0,
    NULL,
    'DETAILED'
)
WHERE forwarded_record_count > 0;
```

Forwarded records are particularly relevant to frequently updated heaps containing variable-length columns.

# **12. Row versions and MVCC storage**

## **12.1 Why row versions exist**

Consider two transactions.

Transaction A reads an account balance. Transaction B updates that account and commits while A is still running.

Depending on the isolation level, transaction A may need to continue seeing an earlier committed version.

The database engine must maintain the information necessary to reconstruct or access that version.

## **12.2 Cross-engine versioning architecture**

**SQL Server — row version store**

Version storage may use tempdb or a persistent version store when applicable, including ADR-enabled databases.

**PostgreSQL — heap tuple versions**

Multiple tuple versions reside in heap storage, potentially across different pages.

**InnoDB — undo version reconstruction**

Older visible row states can be reconstructed using undo information.

## **12.3 PostgreSQL HOT updates**

HOT means Heap-Only Tuple update.

A HOT update can avoid creating new entries in ordinary indexes when relevant indexed columns are unchanged and the new tuple can be stored on the same heap page. Summarizing indexes have additional considerations.

\#chatgpt-mermaid-\_r_2lc\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2lc\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2lc\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2lc\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2lc\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2lc\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2lc\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2lc\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2lc\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2lc\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2lc\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2lc\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2lc\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2lc\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2lc\_ p{margin:0;}#chatgpt-mermaid-\_r_2lc\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2lc\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2lc\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2lc\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2lc\_ .label text,#chatgpt-mermaid-\_r_2lc\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2lc\_ .node rect,#chatgpt-mermaid-\_r_2lc\_ .node circle,#chatgpt-mermaid-\_r_2lc\_ .node ellipse,#chatgpt-mermaid-\_r_2lc\_ .node polygon,#chatgpt-mermaid-\_r_2lc\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2lc\_ .rough-node .label text,#chatgpt-mermaid-\_r_2lc\_ .node .label text,#chatgpt-mermaid-\_r_2lc\_ .image-shape .label,#chatgpt-mermaid-\_r_2lc\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2lc\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2lc\_ .rough-node .label,#chatgpt-mermaid-\_r_2lc\_ .node .label,#chatgpt-mermaid-\_r_2lc\_ .image-shape .label,#chatgpt-mermaid-\_r_2lc\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2lc\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2lc\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2lc\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2lc\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2lc\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2lc\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2lc\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2lc\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2lc\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2lc\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2lc\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2lc\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2lc\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2lc\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2lc\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2lc\_ .icon-shape,#chatgpt-mermaid-\_r_2lc\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2lc\_ .icon-shape p,#chatgpt-mermaid-\_r_2lc\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2lc\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2lc\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2lc\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2lc\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2lc\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2lc\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2lc\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2lc\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2lc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2lc\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2lc\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2lc\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2lc\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2lc\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2lc\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2lc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2lc\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2lc\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2lc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2lc\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2lc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2lc\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2lc\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2lc\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2lc\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2lc\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2lc\_ .node rect,#chatgpt-mermaid-\_r_2lc\_ .node circle,#chatgpt-mermaid-\_r_2lc\_ .node ellipse,#chatgpt-mermaid-\_r_2lc\_ .node polygon,#chatgpt-mermaid-\_r_2lc\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2lc\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2lc\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2lc\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2lc\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2lc\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Update PostgreSQL rowRelevant indexed valueschanged?Ordinary updateSame page has space?HOT updateNew heap tuple versionPreserve index access pathYesNoNoYes

Monitor HOT behavior:

```
SELECT
    relname,
    n_tup_upd,
    n_tup_hot_upd,
    ROUND(
        100.0 * n_tup_hot_upd
        / NULLIF(n_tup_upd, 0),
        2
    ) AS hot_update_pct,
    n_dead_tup
FROM pg_stat_user_tables;
```

A high HOT update ratio can reduce index maintenance overhead for update-heavy workloads.

## **12.4 Long-running transactions**

Long-running transactions can delay version cleanup.

| Engine     | Potential consequence                          |
| ---------- | ---------------------------------------------- |
| SQL Server | Version store growth                           |
| PostgreSQL | Dead tuple accumulation and vacuum limitations |
| InnoDB     | Undo history growth and purge lag              |

The operational impact can include larger working sets, reduced page density, increased I/O, longer recovery-related work and degraded query performance.

# **13. Overflow and large-object storage**

## **13.1 The row-size problem**

A table can logically contain more data than fits within one ordinary database page.

```
CREATE TABLE Documents
(
    DocumentId BIGINT PRIMARY KEY,
    Title VARCHAR(500),
    DocumentContent TEXT
);
```

If a document contains 1 MB of text, the entire value cannot be stored inside an ordinary 8 KiB page.

The engine must use some form of external or overflow storage.

## **13.2 General overflow architecture**

Conceptual external-value storage. The actual structures may be trees, separate relations or overflow page chains.

## **13.3 SQL Server row overflow and LOB storage**

SQL Server distinguishes allocation units such as:

| Allocation unit     | Purpose                                        |
| ------------------- | ---------------------------------------------- |
| `IN_ROW_DATA`       | Ordinary in-row records                        |
| `ROW_OVERFLOW_DATA` | Eligible variable-length columns moved off-row |
| `LOB_DATA`          | Large-object values                            |

The ordinary in-row record size limit is approximately 8,060 bytes, subject to record-format rules and special features.

SQL Server may move eligible variable-length data to row-overflow storage and leave a 24-byte reference in the main record.

Inspect allocation:

```
SELECT
    i.name AS index_name,
    au.type_desc,
    SUM(au.total_pages) AS total_pages,
    SUM(au.used_pages) AS used_pages,
    SUM(au.used_pages) * 8.0 / 1024 AS used_mb
FROM sys.indexes AS i
JOIN sys.partitions AS p
    ON i.object_id = p.object_id
    AND i.index_id = p.index_id
JOIN sys.allocation_units AS au
    ON (
        au.type IN (1, 3)
        AND au.container_id = p.hobt_id
    )
    OR (
        au.type = 2
        AND au.container_id = p.partition_id
    )
WHERE i.object_id = OBJECT_ID('dbo.Accounts')
GROUP BY i.name, au.type_desc;
```

## **13.4 PostgreSQL TOAST**

TOAST stands for The Oversized-Attribute Storage Technique.

PostgreSQL can compress and externally store eligible variable-length attributes.

\#chatgpt-mermaid-\_r_2ls\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2ls\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ls\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ls\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2ls\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ls\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2ls\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2ls\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2ls\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2ls\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2ls\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2ls\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ls\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ls\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2ls\_ p{margin:0;}#chatgpt-mermaid-\_r_2ls\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ls\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ls\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ls\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2ls\_ .label text,#chatgpt-mermaid-\_r_2ls\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ls\_ .node rect,#chatgpt-mermaid-\_r_2ls\_ .node circle,#chatgpt-mermaid-\_r_2ls\_ .node ellipse,#chatgpt-mermaid-\_r_2ls\_ .node polygon,#chatgpt-mermaid-\_r_2ls\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2ls\_ .rough-node .label text,#chatgpt-mermaid-\_r_2ls\_ .node .label text,#chatgpt-mermaid-\_r_2ls\_ .image-shape .label,#chatgpt-mermaid-\_r_2ls\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2ls\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2ls\_ .rough-node .label,#chatgpt-mermaid-\_r_2ls\_ .node .label,#chatgpt-mermaid-\_r_2ls\_ .image-shape .label,#chatgpt-mermaid-\_r_2ls\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2ls\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2ls\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ls\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ls\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2ls\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2ls\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2ls\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ls\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ls\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2ls\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2ls\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ls\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ls\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2ls\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ls\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2ls\_ .icon-shape,#chatgpt-mermaid-\_r_2ls\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2ls\_ .icon-shape p,#chatgpt-mermaid-\_r_2ls\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2ls\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2ls\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ls\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2ls\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2ls\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2ls\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2ls\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2ls\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2ls\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ls\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2ls\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2ls\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2ls\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ls\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2ls\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2ls\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ls\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2ls\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2ls\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ls\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2ls\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ls\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2ls\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2ls\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2ls\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2ls\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2ls\_ .node rect,#chatgpt-mermaid-\_r_2ls\_ .node circle,#chatgpt-mermaid-\_r_2ls\_ .node ellipse,#chatgpt-mermaid-\_r_2ls\_ .node polygon,#chatgpt-mermaid-\_r_2ls\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2ls\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2ls\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2ls\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2ls\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ls\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Large tupleEvaluate TOAST strategyCompress eligible attributesTuple sufficiently small?Store inlineMove eligible valuesexternallyTOAST relation chunksExternal pointer in heap tupleYesNo

TOAST storage strategies include:

| Strategy | Compression | External storage |
| -------- | ----------- | ---------------- |
| PLAIN    | No          | No               |
| EXTENDED | Yes         | Yes              |
| EXTERNAL | No          | Yes              |
| MAIN     | Yes         | Last resort      |

Inspect the TOAST relation:

```
SELECT
    c.relname,
    c.reltoastrelid::regclass AS toast_relation,
    pg_size_pretty(
        pg_relation_size(c.oid)
    ) AS heap_size,
    pg_size_pretty(
        pg_total_relation_size(c.oid)
    ) AS total_size
FROM pg_class AS c
WHERE c.oid = 'documents'::regclass;
```

## **13.5 InnoDB overflow storage**

InnoDB `DYNAMIC` row format can store long variable-length values fully off-page, leaving a 20-byte external reference in the clustered record when external storage is selected.

The decision depends on record size, page size, column characteristics and row format.

`COMPACT` and `REDUNDANT` can retain a prefix of externally stored long values in the record.

## **13.6 Why SELECT \* can be expensive**

```
SELECT *
FROM Documents
WHERE DocumentId = 1001;
```

Compared with:

```
SELECT DocumentId, Title
FROM Documents
WHERE DocumentId = 1001;
```

The first query may require retrieving external document content.

The second query may avoid those external-value accesses.

This is not simply a network optimization. Projection can influence:

| Resource           | Potential improvement           |
| ------------------ | ------------------------------- |
| Storage I/O        | Fewer overflow page accesses    |
| Buffer pool        | Smaller working set             |
| CPU                | Less decompression and decoding |
| Memory grants      | Narrower intermediate rows      |
| Network            | Smaller result payload          |
| Application memory | Fewer allocations               |

# **14. Fragmentation and page splits**

## **14.1 Internal versus external fragmentation**

Internal fragmentation refers to unused or poorly utilized space inside allocated pages.

External or logical fragmentation concerns the relationship between logical page ordering and physical storage ordering.

The two are related but distinct.

**High page density**

**Low page density**

Low page density increases the number of pages required to store the same logical data.

## **14.2 B-tree page split**

When a B-tree leaf page cannot accommodate a new entry, a page split may be required.

### **Interactive B-tree leaf split**

BeforeInsert 35After split

The existing leaf page is full.Actual split policies and separator-key representations vary by engine and insertion pattern.

Page splits may introduce extra page allocations, logging, latch contention, parent index updates and lower average page density.

## **14.3 Sequential versus random insertion**

| Key strategy              | Typical physical effect              |
| ------------------------- | ------------------------------------ |
| Increasing integer        | Inserts concentrated near right edge |
| Random UUID               | Inserts distributed across the tree  |
| Time-ordered UUID         | More localized insertion pattern     |
| Composite tenant/time key | Locality within key prefixes         |

Random insertion can increase working-set size and page splitting. Sequential insertion can concentrate contention on the last page.

Neither is universally superior.

SQL Server provides `OPTIMIZE_FOR_SEQUENTIAL_KEY` for certain high-concurrency sequential-key insertion workloads.

## **14.4 Fill factor**

Fill factor controls how much space is initially left available during applicable index or table maintenance operations.

| Engine     | Mechanism                                                          |
| ---------- | ------------------------------------------------------------------ |
| SQL Server | Index `FILLFACTOR`                                                 |
| PostgreSQL | Table and index `fillfactor` storage parameters                    |
| InnoDB     | Sorted index build fill-factor behavior and internal page policies |

SQL Server example:

```
ALTER INDEX PK_Accounts
ON dbo.Accounts
REBUILD WITH
(
    FILLFACTOR = 90
);
```

PostgreSQL example:

```
ALTER TABLE accounts
SET (fillfactor = 80);
```

Changing the PostgreSQL setting does not immediately repack all existing pages.

A lower fill factor can reserve space for future updates but increases initial storage and scan costs.

# **15. Page density and performance mathematics**

## **15.1 Rows per page**

For a simplified fixed-size record model:

\\[ RPP= \left\lfloor \frac{(P-H)\times D}{R+S} \right\rfloor \\]

Where \\(D\\) is the target usable-space density expressed as a fraction.

Estimated page count:

\\[ Pages=\left\lceil\frac{Rows}{RPP}\right\rceil \\]

## **15.2 Interactive database storage calculator**

## **Physical storage estimator**

SQL ServerPostgreSQLInnoDB

Total records

Physical record size

200 bytes

Target page density

90%

Estimated data size

# **21.19 GiB**

Data pages

# **2,777,778**

Records per page

# **36**

Page size

# **8 KiB**

Estimated storage at different page densities

50%

38.15 GiB

60%

31.79 GiB

70%

27.25 GiB

80%

23.84 GiB

90%

21.19 GiB

100%

19.07 GiB

Teaching estimate only. Enter a physical record size including its header. PostgreSQL alignment is approximated to eight bytes. InnoDB uses an approximate fixed overhead and grouped directory cost. Index non-leaf pages, overflow storage, compression and allocation overhead are excluded.

## **15.3 Impact of row width**

Assume 100 million SQL Server records, 90% target page density and ordinary two-byte slot entries.

0 GiB55 GiB110 GiB165 GiB220 GiB100 B200 B400 B800 B1600 B

A wider record does not merely increase disk consumption.

It also reduces the number of useful records that can be held in the buffer pool.

## **15.4 Buffer pool amplification**

Suppose a workload has 10 GiB of effective buffer capacity available for a particular table.

| Average physical row width | Approximate payload capacity before page overhead |
| -------------------------- | ------------------------------------------------- |
| 100 bytes                  | 107.4 million rows                                |
| 200 bytes                  | 53.7 million rows                                 |
| 400 bytes                  | 26.8 million rows                                 |
| 800 bytes                  | 13.4 million rows                                 |
| 1,600 bytes                | 6.7 million rows                                  |

The actual capacity will be lower.

This explains why narrow schemas and narrow indexes can improve cache residency even when the storage subsystem is fast.

## **15.5 Scan I/O amplification**

Assume a SQL Server scan accesses 2 million pages.

\\[ 2,000,000\times8192 =16,384,000,000\text{ bytes} \\]

Approximately 15.26 GiB of logical page volume.

At a hypothetical sustained physical throughput of 1 GiB/s, reading that volume from storage alone would take approximately 15.26 seconds.

Actual query duration depends on caching, read-ahead, CPU, concurrency, parallelism, storage latency and other operations.

Logical reads are not necessarily physical storage reads.

# **16. Page integrity and checksums**

## **16.1 Why corruption detection matters**

Database pages can be damaged by hardware failures, faulty storage, software defects, incomplete writes or accidental modification.

A page checksum helps detect unexpected changes.

## **16.2 Cross-engine integrity mechanisms**

| Engine     | Relevant mechanisms                                  |
| ---------- | ---------------------------------------------------- |
| SQL Server | Page checksums, DBCC CHECKDB                         |
| PostgreSQL | Data checksums, `pg_checksums`, `amcheck`            |
| InnoDB     | Page checksums, redo recovery, doublewrite mechanism |

Checksums detect corruption. They do not automatically provide a correct replacement copy.

Backups, replicas and tested recovery procedures remain essential.

## **16.3 SQL Server integrity diagnostics**

```
SELECT
    name,
    page_verify_option_desc
FROM sys.databases;
```

Integrity check:

```
DBCC CHECKDB ('StorageLab')
WITH NO_INFOMSGS, ALL_ERRORMSGS;
```

Do not automatically use repair options that permit data loss. Restore and recovery alternatives must be evaluated first.

## **16.4 PostgreSQL integrity diagnostics**

```
SHOW data_checksums;
```

B-tree structural verification:

```
CREATE EXTENSION IF NOT EXISTS amcheck;

SELECT bt_index_check(
    'accounts_pkey'::regclass
);
```

`pg_checksums` supports offline checksum-related operations subject to its version-specific requirements.

## **16.5 Checksum versus WAL**

| Mechanism             | Responsibility                              |
| --------------------- | ------------------------------------------- |
| Checksum              | Detect unexpected page changes              |
| WAL / transaction log | Recover database changes                    |
| Doublewrite           | Protect against certain partial-page writes |
| Backup                | Recover historical database state           |
| Replication           | Maintain additional copies                  |
| Integrity checker     | Validate physical or logical structure      |

A checksum is not a substitute for write-ahead logging.

We will implement a more complete WAL and recovery subsystem in Lesson 30.

# **17. Execution plan and physical I/O correlation**

This section connects today's storage internals to the execution-plan engineering studied throughout Phase 01.

## **17.1 Access amplification**

Access amplification occurs when the engine must access substantially more storage than the logical result size suggests.

Consider a query returning 1,000 records.

| Access strategy                          | Illustrative page accesses |
| ---------------------------------------- | -------------------------- |
| Dense covering index scan                | 20                         |
| Clustered range seek                     | 30                         |
| Nonclustered seek plus scattered lookups | 1,020                      |
| Full table scan                          | 100,000                    |

030,00060,00090,000120,000CoveringRange seekLookupsFull scan

These are hypothetical values, not measured benchmark results.

## **17.2 SQL Server logical reads**

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT
    AccountId,
    Balance
FROM dbo.Accounts
WHERE CustomerId = 500;

SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

Illustrative output:

```
Table 'Accounts'.
Scan count 1,
logical reads 12540,
physical reads 20,
read-ahead reads 1024.
```

Interpretation:

| Metric           | Meaning                                     |
| ---------------- | ------------------------------------------- |
| Logical reads    | Page accesses through the buffer manager    |
| Physical reads   | Pages read from storage as physical reads   |
| Read-ahead reads | Pages brought in through read-ahead         |
| Scan count       | Engine-specific count of scan/seek activity |

Logical page-access volume:

\\[ 12,540\times8192\approx97.97\text{ MiB} \\]

This does not mean 97.97 MiB of distinct pages or disk traffic.

Repeated accesses to the same page may be counted multiple times.

## **17.3 PostgreSQL buffer diagnostics**

```
EXPLAIN
(
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS
)
SELECT
    account_id,
    balance
FROM accounts
WHERE customer_id = 500;
```

Illustrative plan:

```
Index Scan using ix_accounts_customer on accounts
  (actual time=0.050..12.800 rows=1000 loops=1)

  Index Cond: (customer_id = 500)

  Buffers: shared hit=820 read=210
```

Shared buffer accesses:

\\[ 820+210=1030 \\]

Approximate block-access volume:

\\[ 1030\times8192\approx8.05\text{ MiB} \\]

A PostgreSQL shared-buffer read does not necessarily imply a physical device read because the operating-system cache may satisfy it.

Also remember that parent plan-node buffer statistics can include child activity. Do not blindly sum all plan-node buffer counts.

## **17.4 MySQL InnoDB diagnostics**

```
EXPLAIN ANALYZE
SELECT
    account_id,
    balance
FROM accounts
WHERE customer_id = 500;
```

Inspect InnoDB buffer statistics:

```
SHOW GLOBAL STATUS LIKE
    'Innodb_buffer_pool_read_requests';

SHOW GLOBAL STATUS LIKE
    'Innodb_buffer_pool_reads';
```

Approximate interval cache-hit ratio:

\\[ 1- \frac{\Delta PhysicalReads} {\Delta LogicalReadRequests} \\]

Use interval deltas rather than lifetime totals when investigating a specific workload.

These global counters can include unrelated concurrent queries.

MySQL's `EXPLAIN ANALYZE` does not provide the same per-node buffer statistics as PostgreSQL's `EXPLAIN (ANALYZE, BUFFERS)`.

## **17.5 Why a seek can be slower than a scan**

A seek is not automatically cheap.

Consider 100,000 scattered row lookups.

If each lookup causes an additional data-page access:

\\[ 100,000\times8192 =819,200,000\text{ bytes} \\]

Approximately 781.25 MiB of logical page-access volume.

A sequential scan of a compact covering index might access fewer pages and exhibit better locality.

\#chatgpt-mermaid-\_r_2og\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2og\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2og\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2og\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2og\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2og\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2og\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2og\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2og\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2og\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2og\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2og\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2og\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2og\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2og\_ p{margin:0;}#chatgpt-mermaid-\_r_2og\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2og\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2og\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2og\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2og\_ .label text,#chatgpt-mermaid-\_r_2og\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2og\_ .node rect,#chatgpt-mermaid-\_r_2og\_ .node circle,#chatgpt-mermaid-\_r_2og\_ .node ellipse,#chatgpt-mermaid-\_r_2og\_ .node polygon,#chatgpt-mermaid-\_r_2og\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2og\_ .rough-node .label text,#chatgpt-mermaid-\_r_2og\_ .node .label text,#chatgpt-mermaid-\_r_2og\_ .image-shape .label,#chatgpt-mermaid-\_r_2og\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2og\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2og\_ .rough-node .label,#chatgpt-mermaid-\_r_2og\_ .node .label,#chatgpt-mermaid-\_r_2og\_ .image-shape .label,#chatgpt-mermaid-\_r_2og\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2og\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2og\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2og\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2og\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2og\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2og\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2og\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2og\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2og\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2og\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2og\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2og\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2og\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2og\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2og\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2og\_ .icon-shape,#chatgpt-mermaid-\_r_2og\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2og\_ .icon-shape p,#chatgpt-mermaid-\_r_2og\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2og\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2og\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2og\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2og\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2og\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2og\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2og\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2og\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2og\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2og\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2og\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2og\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2og\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2og\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2og\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2og\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2og\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2og\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2og\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2og\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2og\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2og\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2og\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2og\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2og\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2og\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2og\_ .node rect,#chatgpt-mermaid-\_r_2og\_ .node circle,#chatgpt-mermaid-\_r_2og\_ .node ellipse,#chatgpt-mermaid-\_r_2og\_ .node polygon,#chatgpt-mermaid-\_r_2og\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2og\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2og\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2og\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2og\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2og\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Slow Index SeekMany returned rows?Inspect lookup countInspect page accessesEvaluate covering indexEvaluate scan alternativeInspect waits and cachemissesInspect blocking and storagelatencyYesNo

## **17.6 Physical storage symptoms in execution plans**

| Symptom                       | Possible storage-level explanation         |
| ----------------------------- | ------------------------------------------ |
| High logical reads            | Low density, repeated lookups, broad scans |
| High physical reads           | Cache misses or oversized working set      |
| High LOB reads                | External-value retrieval                   |
| Excessive heap fetches        | Visibility map state                       |
| Slow heap lookup              | Forwarded records                          |
| High update cost              | Row growth, splits, versioning             |
| Large scan after many deletes | Dead records or retained allocated pages   |
| Slow random access            | Poor locality or storage latency           |
| High CPU per row              | Decoding, decompression, visibility checks |

The execution plan describes the selected operations. Page-level diagnostics help explain the physical cost of those operations.

# **18. Enterprise banking performance case study**

## **18.1 Scenario**

A bank maintains a ledger containing 500 million records.

```
CREATE TABLE LedgerEntries
(
    EntryId BIGINT NOT NULL,
    AccountId BIGINT NOT NULL,
    TransactionId BIGINT NOT NULL,
    Amount DECIMAL(19,4) NOT NULL,
    CurrencyCode CHAR(3) NOT NULL,
    PostingTime DATETIME2(7) NOT NULL,
    EntryType SMALLINT NOT NULL,
    Description VARCHAR(500) NULL,
    ExternalReference VARCHAR(200) NULL,
    Metadata VARCHAR(MAX) NULL,

    CONSTRAINT PK_LedgerEntries
        PRIMARY KEY CLUSTERED (EntryId)
);
```

The dominant query retrieves account statements:

```
SELECT
    EntryId,
    PostingTime,
    Amount,
    CurrencyCode,
    EntryType
FROM dbo.LedgerEntries
WHERE AccountId = @AccountId
  AND PostingTime >= @StartTime
  AND PostingTime < @EndTime
ORDER BY PostingTime, EntryId;
```

The existing nonclustered index contains only `AccountId` and `PostingTime`.

## **18.2 Physical storage problem**

Assume:

| Metric                       | Value       |
| ---------------------------- | ----------- |
| Records                      | 500 million |
| Average physical record size | 400 bytes   |
| Page density                 | 70%         |
| SQL Server page size         | 8 KiB       |
| Slot overhead                | 2 bytes     |

Estimated records per page:

\\[ \left\lfloor \frac{8096\times0.70}{402} \right\rfloor=14 \\]

Estimated data pages:

\\[ \left\lceil\frac{500,000,000}{14}\right\rceil =35,714,286 \\]

Estimated leaf data size: approximately 272.48 GiB.

The application frequently accesses only a small subset of columns.

## **18.3 Option A — covering index**

```
CREATE INDEX IX_LedgerEntries_Statement
ON dbo.LedgerEntries
(
    AccountId,
    PostingTime,
    EntryId
)
INCLUDE
(
    Amount,
    CurrencyCode,
    EntryType
);
```

This can provide a narrower physical access path for statement queries.

However, the index introduces additional storage, write maintenance and logging.

## **18.4 Option B — vertical partitioning**

Separate frequently accessed ledger attributes from optional descriptive payloads.

\#chatgpt-mermaid-\_r_2p0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2p0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2p0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2p0\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2p0\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2p0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2p0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2p0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2p0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2p0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2p0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2p0\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2p0\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2p0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2p0\_ p{margin:0;}#chatgpt-mermaid-\_r_2p0\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2p0\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2p0\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2p0\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2p0\_ .label text,#chatgpt-mermaid-\_r_2p0\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2p0\_ .node rect,#chatgpt-mermaid-\_r_2p0\_ .node circle,#chatgpt-mermaid-\_r_2p0\_ .node ellipse,#chatgpt-mermaid-\_r_2p0\_ .node polygon,#chatgpt-mermaid-\_r_2p0\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2p0\_ .rough-node .label text,#chatgpt-mermaid-\_r_2p0\_ .node .label text,#chatgpt-mermaid-\_r_2p0\_ .image-shape .label,#chatgpt-mermaid-\_r_2p0\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2p0\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2p0\_ .rough-node .label,#chatgpt-mermaid-\_r_2p0\_ .node .label,#chatgpt-mermaid-\_r_2p0\_ .image-shape .label,#chatgpt-mermaid-\_r_2p0\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2p0\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2p0\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2p0\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2p0\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2p0\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2p0\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2p0\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2p0\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2p0\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2p0\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2p0\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2p0\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2p0\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2p0\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2p0\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2p0\_ .icon-shape,#chatgpt-mermaid-\_r_2p0\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2p0\_ .icon-shape p,#chatgpt-mermaid-\_r_2p0\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2p0\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2p0\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2p0\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2p0\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2p0\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2p0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2p0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2p0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2p0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2p0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2p0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2p0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2p0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2p0\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2p0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2p0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2p0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2p0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2p0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2p0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2p0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2p0\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2p0\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2p0\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2p0\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2p0\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2p0\_ .node rect,#chatgpt-mermaid-\_r_2p0\_ .node circle,#chatgpt-mermaid-\_r_2p0\_ .node ellipse,#chatgpt-mermaid-\_r_2p0\_ .node polygon,#chatgpt-mermaid-\_r_2p0\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2p0\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2p0\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2p0\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2p0\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2p0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}LedgerEntriesLedger coreLedger detailsEntryIdAccountIdAmount and currencyPosting time and typeEntryId foreign keyDescriptionExternal referenceMetadata

Core table:

```
CREATE TABLE dbo.LedgerCore
(
    EntryId BIGINT NOT NULL PRIMARY KEY,
    AccountId BIGINT NOT NULL,
    TransactionId BIGINT NOT NULL,
    Amount DECIMAL(19,4) NOT NULL,
    CurrencyCode CHAR(3) NOT NULL,
    PostingTime DATETIME2(7) NOT NULL,
    EntryType SMALLINT NOT NULL
);
```

Details table:

```
CREATE TABLE dbo.LedgerDetails
(
    EntryId BIGINT NOT NULL PRIMARY KEY,
    Description VARCHAR(500) NULL,
    ExternalReference VARCHAR(200) NULL,
    Metadata VARCHAR(MAX) NULL,

    CONSTRAINT FK_LedgerDetails_Core
        FOREIGN KEY (EntryId)
        REFERENCES dbo.LedgerCore(EntryId)
);
```

If the core record averages 65 bytes and maintains 90% page density:

\\[ \left\lfloor \frac{8096\times0.90}{67} \right\rfloor=108 \\]

Estimated core table size: approximately 35.32 GiB.

### **Illustrative hot-data working set**

Original wide table

**272.48 GiB**

Narrow ledger core

**35.32 GiB**

Core working-set reduction

# **87.0%**

Rows per page

# **14 → 108**

Hypothetical estimates. The details table still consumes storage, and the comparison includes different page-density assumptions. This is not an 87% reduction in total database size.

## **18.5 Engineering decision matrix**

| Criterion                   | Covering index          | Vertical partitioning   |
| --------------------------- | ----------------------- | ----------------------- |
| Application changes         | Usually limited         | Potentially significant |
| Statement query performance | High potential          | High potential          |
| Additional storage          | Yes                     | Depends on design       |
| Write amplification         | Index maintenance       | Multiple table writes   |
| Migration complexity        | Moderate                | Higher                  |
| Transaction correctness     | Existing model retained | Must preserve atomicity |
| Hot working-set reduction   | Query-specific          | Structural              |
| Rollback complexity         | Lower                   | Higher                  |

For an existing banking system, evaluate the covering index first when it can meet the performance objective without introducing excessive write amplification.

Vertical partitioning is more appropriate when wide optional payloads consistently harm multiple important workloads.

Both designs must preserve financial correctness, transactional atomicity, auditability and reconciliation.

# **19. MiniDB v0.2 — Persistent Page Storage**

We now implement the storage-engine concepts from this lesson.

The objective is to replace the earlier conceptual in-memory storage layer with persistent binary pages.

## **19.1 Implementation roadmap**

v0.1 — SQL processing and engine architecture

**v0.2 — Binary rows and persistent slotted pages**

Current

v0.3 — B-tree indexing

v0.4 — Buffer pool and page replacement

v0.5 — Query execution operators

Later — Transactions, MVCC, WAL and recovery

## **19.2 MiniDB architecture**

\#chatgpt-mermaid-\_r_2pb\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2pb\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2pb\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2pb\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2pb\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pb\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2pb\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2pb\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2pb\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2pb\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2pb\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2pb\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pb\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pb\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2pb\_ p{margin:0;}#chatgpt-mermaid-\_r_2pb\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pb\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pb\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pb\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2pb\_ .label text,#chatgpt-mermaid-\_r_2pb\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pb\_ .node rect,#chatgpt-mermaid-\_r_2pb\_ .node circle,#chatgpt-mermaid-\_r_2pb\_ .node ellipse,#chatgpt-mermaid-\_r_2pb\_ .node polygon,#chatgpt-mermaid-\_r_2pb\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2pb\_ .rough-node .label text,#chatgpt-mermaid-\_r_2pb\_ .node .label text,#chatgpt-mermaid-\_r_2pb\_ .image-shape .label,#chatgpt-mermaid-\_r_2pb\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2pb\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2pb\_ .rough-node .label,#chatgpt-mermaid-\_r_2pb\_ .node .label,#chatgpt-mermaid-\_r_2pb\_ .image-shape .label,#chatgpt-mermaid-\_r_2pb\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2pb\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2pb\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pb\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pb\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2pb\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2pb\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2pb\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2pb\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2pb\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2pb\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2pb\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pb\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pb\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2pb\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pb\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2pb\_ .icon-shape,#chatgpt-mermaid-\_r_2pb\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2pb\_ .icon-shape p,#chatgpt-mermaid-\_r_2pb\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2pb\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2pb\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2pb\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2pb\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2pb\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2pb\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2pb\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2pb\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2pb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pb\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2pb\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2pb\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2pb\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pb\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2pb\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2pb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pb\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2pb\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2pb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pb\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2pb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pb\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2pb\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2pb\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2pb\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2pb\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2pb\_ .node rect,#chatgpt-mermaid-\_r_2pb\_ .node circle,#chatgpt-mermaid-\_r_2pb\_ .node ellipse,#chatgpt-mermaid-\_r_2pb\_ .node polygon,#chatgpt-mermaid-\_r_2pb\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2pb\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2pb\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2pb\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2pb\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pb\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Logical Account RecordRow CodecBinary RecordSlotted PagePage ManagerDisk Managerdatabase.dbChecksum Validation

We will implement:

| Component       | Responsibility                            |
| --------------- | ----------------------------------------- |
| RowCodec        | Serialize and deserialize logical records |
| SlottedPage     | Manage record insertion and retrieval     |
| Slot directory  | Maintain stable record positions          |
| Page compaction | Reclaim deleted record space              |
| DiskManager     | Read and write persistent pages           |
| CRC32 checksum  | Detect page corruption                    |
| HeapTable       | Manage records across multiple pages      |

## **19.3 MiniDB page format**

Our educational engine uses 4,096-byte pages.

This is a deliberate implementation choice, not an attempt to duplicate the exact SQL Server, PostgreSQL or InnoDB file format.

| Field            | Type          | Bytes  |
| ---------------- | ------------- | ------ |
| Magic            | 4-byte string | 4      |
| Page ID          | uint32        | 4      |
| Slot count       | uint16        | 2      |
| Free start       | uint16        | 2      |
| Free end         | uint16        | 2      |
| Checksum         | uint32        | 4      |
| **Total header** |               | **18** |

Each slot entry contains:

| Field         | Type   | Bytes |
| ------------- | ------ | ----- |
| Record offset | uint16 | 2     |
| Record length | uint16 | 2     |

A zero record length represents a deleted slot.

## **19.4 Row serialization**

Create `row_codec.py`.

```
import structfrom dataclasses import dataclass@dataclass(frozen=True)class Account:    account_id: int    customer_id: int    balance_units: int    name: str | Noneclass RowCodec:    HEADER = struct.Struct("<BqiqH")    @classmethod    def encode(cls, account: Account) -> bytes:        null_bitmap = 1 if account.name is None else 0        name_bytes = (            b""            if account.name is None            else account.name.encode("utf-8")        )        if len(name_bytes) > 65535:            raise ValueError("Name exceeds codec limit")        header = cls.HEADER.pack(            null_bitmap,            account.account_id,            account.customer_id,            account.balance_units,            len(name_bytes)
```

We store monetary values as signed integers using a scale of four decimal places.

```
from decimal import Decimalbalance = Decimal("12500.7500")balance_units = int(    balance * Decimal("10000"))print(balance_units)
```

Output:

```
125007500
```

This avoids binary floating-point rounding for the supported range. A signed 64-bit scaled integer does not cover the entire SQL `DECIMAL(19,4)` domain.

Production financial code must validate range, currency, scale and rounding rules.

## **19.5 Slotted page implementation**

Create `slotted_page.py`.

```
import structimport zlibPAGE_SIZE = 4096MAGIC = b"MDB2"HEADER = struct.Struct("<4sIHHHI")SLOT = struct.Struct("<HH")HEADER_SIZE = HEADER.sizeCHECKSUM_OFFSET = 14class PageFullError(Exception):    passclass CorruptPageError(Exception):    passclass SlottedPage:    def __init__(self, page_id: int):        self.page_id = page_id        self.data = bytearray(PAGE_SIZE)        self.slot_count = 0        self.free_start = HEADER_SIZE
```

### **Key engineering decisions**

The page uses stable slot identifiers. Compaction moves record bytes but preserves live slot IDs.

Deleted slots are not reused in this version, preventing accidental immediate reuse of an old record identifier. The trade-off is that the slot directory can continue growing even when records are deleted.

The checksum covers the complete page with the checksum field temporarily zeroed.

## **19.6 Disk manager**

Create `disk_manager.py`.

```
import osfrom pathlib import Pathfrom slotted_page import (    PAGE_SIZE,    SlottedPage,    CorruptPageError)class DiskManager:    def __init__(self, filename: str):        self.path = Path(filename)        self.path.touch(exist_ok=True)        self.file = open(            self.path,            "r+b"        )        self.file.seek(0, os.SEEK_END)        if self.file.tell() % PAGE_SIZE != 0:            self.file.close()            raise CorruptPageError(                "Database file has incomplete page"            )    @property    def page_count(self) -> int:
```

The addressing formula is:

```
file_offset = page_id * PAGE_SIZE
```

For page 7:

\\[ 7\times4096=28,672 \\]

## **19.7 Heap table implementation**

Create `heap_table.py`.

```
from dataclasses import dataclassfrom disk_manager import DiskManagerfrom row_codec import Account, RowCodecfrom slotted_page import (    PAGE_SIZE,    HEADER_SIZE,    SLOT,    PageFullError)@dataclass(frozen=True)class RecordId:    page_id: int    slot_id: intclass HeapTable:    def __init__(self, disk: DiskManager):        self.disk = disk    def insert(self, account: Account) -> RecordId:        record = RowCodec.encode(account)        if (            len(record) + SLOT.size            > PAGE_SIZE - HEADER_SIZE        ):
```

This heap table scans existing pages to locate free space. That is intentionally simple but inefficient at scale.

A production storage engine would maintain free-space metadata, allocation structures and cached pages.

## **19.8 Running the database**

Create `main.py`.

```
from disk_manager import DiskManagerfrom heap_table import HeapTablefrom row_codec import Accountwith DiskManager("accounts.db") as disk:    table = HeapTable(disk)    rid1 = table.insert(        Account(            account_id=1001,            customer_id=500,            balance_units=125007500,            name="Savings"        )    )    rid2 = table.insert(        Account(            account_id=1002,            customer_id=500,            balance_units=30000000,            name="Current"        )    )    print("Record IDs:")    print(rid1)    print(rid2)    print("Read account:")
```

Expected behavior on a fresh database file:

```
Record IDs:
RecordId(page_id=0, slot_id=0)
RecordId(page_id=0, slot_id=1)

Read account:
Account(account_id=1001, ...)

All accounts:
RecordId(page_id=0, slot_id=0) Account(...)
RecordId(page_id=0, slot_id=1) Account(...)

After reopening:
RecordId(page_id=0, slot_id=0) Account(...)
```

The database survives process termination and reopening after successful writes.

That does not yet guarantee transactional crash recovery.

## **19.9 Binary page inspection**

```
from disk_manager import DiskManagerwith DiskManager("accounts.db") as disk:    page = disk.read_page(0)    print("Page ID:", page.page_id)    print("Slots:", page.slot_count)    print("Free start:", page.free_start)    print("Free end:", page.free_end)    print("Free space:", page.free_space)    raw = page.to_bytes()    for offset in range(0, 128, 16):        chunk = raw[offset:offset + 16]        print(            f"{offset:04x}:",            chunk.hex(" ")        )
```

This is our simplified equivalent of inspecting a physical database page.

## **19.10 Storage-engine tests**

Create `test_storage.py`.

```
import pytestfrom row_codec import Account, RowCodecfrom slotted_page import (    SlottedPage,    CorruptPageError,    PageFullError)from disk_manager import DiskManagerfrom heap_table import HeapTabledef test_row_codec():    account = Account(        1001,        500,        125007500,        "Savings"    )    assert RowCodec.decode(        RowCodec.encode(account)    ) == accountdef test_null_and_empty_string():    null_account = Account(1, 1, 0, None)    empty_account = Account(1, 1, 0, "")    assert RowCodec.decode(
```

Run:

```
python -m pip install pytest

python -m pytest -v
```

These are implementation examples and expected test behaviors; the code has not been executed in this response.

## **19.11 Current limitations**

| Missing capability  | Consequence                        | Planned direction            |
| ------------------- | ---------------------------------- | ---------------------------- |
| B-tree              | Linear record searches             | Lesson 23                    |
| Free-space map      | Linear page allocation search      | Storage metadata enhancement |
| Buffer pool         | Repeated file access               | Lesson 24                    |
| Query operators     | No integrated relational execution | Lesson 25                    |
| Concurrency control | Unsafe concurrent access           | Lessons 28–29                |
| MVCC                | No snapshot visibility             | Lesson 28                    |
| WAL                 | No transactional crash recovery    | Lesson 30                    |
| Overflow storage    | Oversized records rejected         | Future storage enhancement   |
| Slot reuse          | Directory growth                   | Future storage enhancement   |
| Schema catalog      | Hardcoded account codec            | Later integration            |

MiniDB v0.2 is a single-process educational storage component, not a production database. It does not yet integrate the full SQL-processing layer or provide atomic transactions, uniqueness enforcement or crash-safe page updates.

# **20. Practical laboratories**

## **Lab 01 — SQL Server physical row width**

Create narrow and wide tables.

```
CREATE TABLE dbo.NarrowRows
(
    Id BIGINT NOT NULL PRIMARY KEY,
    Payload VARCHAR(100) NOT NULL
);

CREATE TABLE dbo.WideRows
(
    Id BIGINT NOT NULL PRIMARY KEY,
    Payload CHAR(1000) NOT NULL
);
```

Populate both:

```
WITH Numbers AS
(
    SELECT TOP (100000)
        ROW_NUMBER() OVER
        (
            ORDER BY (SELECT NULL)
        ) AS Id
    FROM sys.all_objects AS a
    CROSS JOIN sys.all_objects AS b
)
INSERT INTO dbo.NarrowRows
SELECT Id, REPLICATE('A', 50)
FROM Numbers;
```

```
INSERT INTO dbo.WideRows
SELECT Id, REPLICATE('A', 50)
FROM dbo.NarrowRows;
```

Compare physical statistics:

```
SELECT
    OBJECT_NAME(object_id) AS table_name,
    page_count,
    record_count,
    avg_record_size_in_bytes,
    avg_page_space_used_in_percent
FROM sys.dm_db_index_physical_stats
(
    DB_ID(),
    NULL,
    NULL,
    NULL,
    'DETAILED'
)
WHERE object_id IN
(
    OBJECT_ID('dbo.NarrowRows'),
    OBJECT_ID('dbo.WideRows')
)
AND index_level = 0;
```

Compare logical reads:

```
SET STATISTICS IO ON;

SELECT SUM(Id)
FROM dbo.NarrowRows;

SELECT SUM(Id)
FROM dbo.WideRows;

SET STATISTICS IO OFF;
```

Expected observation: the wider uncompressed table should generally require more leaf pages and logical reads.

## **Lab 02 — SQL Server forwarded records**

```
CREATE TABLE dbo.HeapForwardingLab
(
    Id INT NOT NULL,
    Payload VARCHAR(2000) NOT NULL
);

CREATE NONCLUSTERED INDEX IX_HeapForwardingLab_Id
ON dbo.HeapForwardingLab(Id);
```

Insert short rows:

```
INSERT INTO dbo.HeapForwardingLab
SELECT
    CAST(Id AS INT),
    REPLICATE('A', 20)
FROM dbo.NarrowRows;
```

Grow selected records:

```
UPDATE dbo.HeapForwardingLab
SET Payload = REPLICATE('B', 1500)
WHERE Id % 10 = 0;
```

Inspect:

```
SELECT
    page_count,
    forwarded_record_count,
    avg_record_size_in_bytes
FROM sys.dm_db_index_physical_stats
(
    DB_ID(),
    OBJECT_ID('dbo.HeapForwardingLab'),
    0,
    NULL,
    'DETAILED'
);
```

Expected observation: some growing records may be relocated and represented through forwarding stubs.

## **Lab 03 — PostgreSQL tuple alignment**

```
CREATE TABLE alignment_a
(
    flag BOOLEAN,
    id BIGINT,
    code SMALLINT
);

CREATE TABLE alignment_b
(
    id BIGINT,
    code SMALLINT,
    flag BOOLEAN
);
```

Populate:

```
INSERT INTO alignment_a
SELECT TRUE, i, 10
FROM generate_series(1, 1000000) AS i;

INSERT INTO alignment_b
SELECT i, 10, TRUE
FROM generate_series(1, 1000000) AS i;
```

Compare:

```
SELECT
    pg_size_pretty(
        pg_relation_size('alignment_a')
    ) AS size_a,
    pg_size_pretty(
        pg_relation_size('alignment_b')
    ) AS size_b;
```

```
SELECT
    pg_column_size(a) AS row_size
FROM alignment_a AS a
LIMIT 1;

SELECT
    pg_column_size(b) AS row_size
FROM alignment_b AS b
LIMIT 1;
```

Use `pageinspect` to inspect the actual tuple lengths and offsets.

## **Lab 04 — PostgreSQL HOT updates**

```
CREATE TABLE hot_lab
(
    id BIGINT PRIMARY KEY,
    balance NUMERIC(19,4),
    description VARCHAR(200)
)
WITH (fillfactor = 75);
```

Populate:

```
INSERT INTO hot_lab
SELECT
    i,
    1000.0000,
    repeat('A', 50)
FROM generate_series(1, 100000) AS i;
```

Update a non-indexed column:

```
UPDATE hot_lab
SET balance = balance + 10;
```

Inspect:

```
SELECT
    relname,
    n_tup_upd,
    n_tup_hot_upd,
    n_dead_tup
FROM pg_stat_user_tables
WHERE relname = 'hot_lab';
```

Create an index on the updated column and repeat:

```
CREATE INDEX ix_hot_lab_balance
ON hot_lab(balance);

UPDATE hot_lab
SET balance = balance + 10;
```

Compare interval changes in the counters after statistics have been refreshed.

The second update generally cannot use HOT for the changed indexed value.

## **Lab 05 — PostgreSQL index-only scan visibility**

```
CREATE INDEX ix_hot_lab_covering
ON hot_lab(id)
INCLUDE (balance);
```

Run:

```
VACUUM (ANALYZE) hot_lab;
```

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT id, balance
FROM hot_lab
WHERE id BETWEEN 1000 AND 2000;
```

Update a subset of rows and repeat the plan.

Observe the selected access path and `Heap Fetches` if an index-only scan is chosen.

The optimizer may select another plan depending on statistics and cost settings.

## **Lab 06 — InnoDB clustered-key width**

Create two tables:

```
CREATE TABLE narrow_pk
(
    id BIGINT PRIMARY KEY,
    customer_id BIGINT NOT NULL,
    payload VARCHAR(100),

    INDEX ix_customer(customer_id)
) ENGINE = InnoDB;
```

```
CREATE TABLE wide_pk
(
    id BINARY(16) PRIMARY KEY,
    customer_id BIGINT NOT NULL,
    payload VARCHAR(100),

    INDEX ix_customer(customer_id)
) ENGINE = InnoDB;
```

Populate both with the same number of comparable rows.

Refresh statistics:

```
ANALYZE TABLE narrow_pk, wide_pk;
```

Inspect persistent index statistics where accessible:

```
SELECT
    table_name,
    index_name,
    stat_name,
    stat_value
FROM mysql.innodb_index_stats
WHERE database_name = DATABASE()
  AND table_name IN
      ('narrow_pk', 'wide_pk')
  AND stat_name IN
      ('size', 'n_leaf_pages');
```

The wider clustered key can increase the storage required by secondary indexes.

Insertion ordering, density and data distribution must be controlled to isolate key-width effects.

## **Lab 07 — MiniDB page density**

```
from slotted_page import SlottedPage, PageFullErrorfor record_size in [40, 100, 200, 400, 800]:    page = SlottedPage(0)    count = 0    while True:        try:            page.insert(b"A" * record_size)            count += 1        except PageFullError:            break    print(        record_size,        count,        page.free_space    )
```

Theoretical results for our 18-byte page header and four-byte slot entries:

| Record bytes | Records per page | Remaining bytes |
| ------------ | ---------------- | --------------- |
| 40           | 92               | 30              |
| 100          | 39               | 22              |
| 200          | 19               | 202             |
| 400          | 10               | 38              |
| 800          | 5                | 58              |

The last partially available region is unusable for another record of the same size.

This is a simple example of space lost to record packing.

# **21. Production engineering guidelines**

## **21.1 Storage design anti-patterns**

| Anti-pattern                            | Consequence                  | Preferred approach                         |
| --------------------------------------- | ---------------------------- | ------------------------------------------ |
| Oversized fixed-width columns           | Low page density             | Choose appropriate data types              |
| Unnecessarily wide clustered keys       | Index amplification          | Evaluate narrow stable keys                |
| Universal `SELECT *`                    | Excessive data access        | Explicit projection                        |
| Large optional payloads in hot tables   | Larger working set           | Evaluate overflow or vertical partitioning |
| Ignoring long transactions              | Version accumulation         | Monitor transaction age                    |
| Rebuilding every fragmented index       | Excessive maintenance cost   | Workload-based maintenance                 |
| Treating CTID or RID as business keys   | Invalid references           | Stable logical identifiers                 |
| Ignoring page checksums                 | Reduced corruption detection | Integrity controls                         |
| Assuming logical reads equal disk reads | Incorrect diagnosis          | Correlate buffer and storage metrics       |
| Blindly lowering fill factor            | Larger scans and storage     | Measure update behavior                    |
| Assuming all seeks are efficient        | Lookup amplification         | Inspect actual row and page counts         |

## **21.2 Storage-level troubleshooting decision tree**

\#chatgpt-mermaid-\_r_2v8\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2v8\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2v8\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2v8\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2v8\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2v8\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2v8\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2v8\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2v8\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2v8\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2v8\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2v8\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2v8\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2v8\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2v8\_ p{margin:0;}#chatgpt-mermaid-\_r_2v8\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2v8\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2v8\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2v8\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2v8\_ .label text,#chatgpt-mermaid-\_r_2v8\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2v8\_ .node rect,#chatgpt-mermaid-\_r_2v8\_ .node circle,#chatgpt-mermaid-\_r_2v8\_ .node ellipse,#chatgpt-mermaid-\_r_2v8\_ .node polygon,#chatgpt-mermaid-\_r_2v8\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2v8\_ .rough-node .label text,#chatgpt-mermaid-\_r_2v8\_ .node .label text,#chatgpt-mermaid-\_r_2v8\_ .image-shape .label,#chatgpt-mermaid-\_r_2v8\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2v8\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2v8\_ .rough-node .label,#chatgpt-mermaid-\_r_2v8\_ .node .label,#chatgpt-mermaid-\_r_2v8\_ .image-shape .label,#chatgpt-mermaid-\_r_2v8\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2v8\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2v8\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2v8\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2v8\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2v8\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2v8\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2v8\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2v8\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2v8\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2v8\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2v8\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2v8\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2v8\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2v8\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2v8\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2v8\_ .icon-shape,#chatgpt-mermaid-\_r_2v8\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2v8\_ .icon-shape p,#chatgpt-mermaid-\_r_2v8\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2v8\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2v8\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2v8\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2v8\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2v8\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2v8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2v8\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2v8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2v8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2v8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2v8\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2v8\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2v8\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2v8\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2v8\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2v8\_ .node rect,#chatgpt-mermaid-\_r_2v8\_ .node circle,#chatgpt-mermaid-\_r_2v8\_ .node ellipse,#chatgpt-mermaid-\_r_2v8\_ .node polygon,#chatgpt-mermaid-\_r_2v8\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2v8\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2v8\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2v8\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2v8\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2v8\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database query is slowHigh logical reads?Many repeated lookups?Evaluate covering indexLow page density or widerows?Investigate physical designInvestigate access path andpredicatesHigh physical reads or I/Owaits?Investigate cache residencyand storageVersioning or updatepressure?Investigate cleanup andtransactionsInvestigate CPU blocking andother waitsYesYesNoYesNoNoYesNoYesNo

## **21.3 Production monitoring matrix**

| Metric            | SQL Server                   | PostgreSQL                    | InnoDB                          |
| ----------------- | ---------------------------- | ----------------------------- | ------------------------------- |
| Page density      | `dm_db_index_physical_stats` | `pgstattuple` / `pageinspect` | Index and tablespace statistics |
| Row size          | Physical stats               | `pg_column_size`              | Schema and page analysis        |
| Dead records      | Ghost record count           | `n_dead_tup`                  | Purge and history metrics       |
| Forwarding        | Forwarded record count       | Not equivalent                | Not equivalent                  |
| Cache activity    | STATISTICS IO, DMVs          | EXPLAIN BUFFERS, `pg_stat_io` | Buffer pool counters            |
| External storage  | Allocation units             | TOAST relations               | Tablespace/page analysis        |
| Update efficiency | Operational stats            | HOT update counters           | InnoDB metrics                  |
| Integrity         | DBCC CHECKDB                 | Checksums, amcheck            | Checksums, engine diagnostics   |

## **21.4 Production readiness checklist**

### **Storage engineering readiness**

0/12

Measure actual row sizes and page density

Validate key widths and secondary index amplification

Identify unnecessary large-column projections

Measure logical reads separately from physical I/O

Monitor dead records and version retention

Review long-running transactions

Validate fill-factor settings against workload behavior

Measure index maintenance and page-split costs

Enable and verify appropriate integrity mechanisms

Test backup restoration and recovery

Validate financial correctness after physical redesign

Benchmark changes with representative production workloads

&#x20;Copy checklist

# **22. Cross-engine comparison and lesson conclusion**

## **22.1 Physical storage master comparison**

| Feature                 | SQL Server                    | PostgreSQL                | MySQL InnoDB                             |
| ----------------------- | ----------------------------- | ------------------------- | ---------------------------------------- |
| Default page size       | 8 KiB                         | 8 KiB                     | 16 KiB                                   |
| Ordinary page header    | 96 bytes                      | 24 bytes                  | FIL and index-page headers               |
| Record directory        | 2-byte slots                  | 4-byte item identifiers   | Grouped 2-byte directory entries         |
| Main table organization | Heap or clustered index       | Heap                      | Clustered index                          |
| Record header           | Format-dependent              | 23-byte fixed heap header | 5-byte COMPACT-style header              |
| Row locator             | RID or clustered key          | TID                       | Clustered key                            |
| MVCC architecture       | Row version storage           | Heap tuple versions       | Undo-based reconstruction                |
| Large-value storage     | Row overflow and LOB          | TOAST                     | External pages                           |
| Space reclamation       | Ghost cleanup and maintenance | Pruning and vacuum        | Purge and page management                |
| Update optimization     | In-place where possible       | HOT where eligible        | Clustered update and undo                |
| Free-space management   | PFS and allocation metadata   | FSM                       | Tablespace and page structures           |
| Index-only behavior     | Covering index access         | Visibility map dependent  | Covering access with MVCC considerations |
| Integrity verification  | CHECKDB                       | amcheck and checksums     | Engine checksums and diagnostics         |

## **22.2 Essential mental model**

The most important conclusion of this lesson is that **physical schema design directly influences execution-plan cost**.

The optimizer selects an access path, but the underlying row representation, page density, versioning model and storage organization determine how much work that access path actually performs.

## **23. Official references and database source code**

### **SQL Server**

| Reference                      | Resource                                                                                                                                                                                        |
| ------------------------------ | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Pages and extents architecture | [Microsoft Learn](https://learn.microsoft.com/en-us/sql/relational-databases/pages-and-extents-architecture-guide?utm_source=chatgpt.com)                                                       |
| Index architecture             | [Microsoft Learn](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-index-design-guide?utm_source=chatgpt.com)                                                              |
| Physical index statistics      | [sys.dm_db_index_physical_stats](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-db-index-physical-stats-transact-sql?utm_source=chatgpt.com) |
| Page diagnostics               | [sys.dm_db_page_info](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-db-page-info-transact-sql?utm_source=chatgpt.com)                       |
| Logical and physical I/O       | [SET STATISTICS IO](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-statistics-io-transact-sql?utm_source=chatgpt.com)                                                               |
| Integrity checking             | [DBCC CHECKDB](https://learn.microsoft.com/en-us/sql/t-sql/database-console-commands/dbcc-checkdb-transact-sql?utm_source=chatgpt.com)                                                          |

### **PostgreSQL 18**

| Reference               | Resource                                                                                                   |
| ----------------------- | ---------------------------------------------------------------------------------------------------------- |
| Physical storage        | [Database Physical Storage](https://www.postgresql.org/docs/18/storage.html?utm_source=chatgpt.com)        |
| Page layout             | [Database Page Layout](https://www.postgresql.org/docs/18/storage-page-layout.html?utm_source=chatgpt.com) |
| Large attributes        | [TOAST](https://www.postgresql.org/docs/18/storage-toast.html?utm_source=chatgpt.com)                      |
| HOT updates             | [Heap-Only Tuples](https://www.postgresql.org/docs/18/storage-hot.html?utm_source=chatgpt.com)             |
| Page inspection         | [pageinspect](https://www.postgresql.org/docs/18/pageinspect.html?utm_source=chatgpt.com)                  |
| Structural verification | [amcheck](https://www.postgresql.org/docs/18/amcheck.html?utm_source=chatgpt.com)                          |

Recommended PostgreSQL source-code reading:

```
src/include/storage/bufpage.h
src/include/storage/itemid.h
src/include/access/htup_details.h
src/backend/storage/page/bufpage.c
src/backend/access/common/heaptuple.c
src/backend/access/heap/heapam.c
src/backend/access/heap/heaptoast.c
src/backend/access/heap/pruneheap.c
```

Repository: [PostgreSQL source code](https://github.com/postgres/postgres?utm_source=chatgpt.com)

### **MySQL 8.4 LTS**

| Reference                | Resource                                                                                                                               |
| ------------------------ | -------------------------------------------------------------------------------------------------------------------------------------- |
| Row formats              | [InnoDB Row Formats](https://dev.mysql.com/doc/refman/8.4/en/innodb-row-format.html?utm_source=chatgpt.com)                            |
| Index organization       | [Clustered and Secondary Indexes](https://dev.mysql.com/doc/refman/8.4/en/innodb-index-types.html?utm_source=chatgpt.com)              |
| Physical index structure | [Physical Structure of an InnoDB Index](https://dev.mysql.com/doc/refman/8.4/en/innodb-physical-structure.html?utm_source=chatgpt.com) |
| Versioning               | [InnoDB Multi-Versioning](https://dev.mysql.com/doc/refman/8.4/en/innodb-multi-versioning.html?utm_source=chatgpt.com)                 |
| Page write protection    | [Doublewrite Buffer](https://dev.mysql.com/doc/refman/8.4/en/innodb-doublewrite-buffer.html?utm_source=chatgpt.com)                    |

Recommended InnoDB source-code reading:

```
storage/innobase/include/page0page.h
storage/innobase/include/rem0rec.h
storage/innobase/include/fil0fil.h
storage/innobase/page/page0page.cc
storage/innobase/btr/btr0btr.cc
storage/innobase/row/row0upd.cc
storage/innobase/row/row0vers.cc
storage/innobase/trx/trx0undo.cc
```

Repository: [MySQL Server source code](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)

The references are provided for further study; their current contents and source-file locations have not been independently revalidated in this response.

# **24. Master roadmap progress**

## **Phase 02 — Advanced Database Internals Engineering**

Phase 02 lesson position

**2 / 12**

Lesson 21 — Database Engine Source Code & Architecture

Lesson 22 — Physical Row & Page Internals

Current

Lesson 23 — Advanced B-Tree Implementation

Next

Lesson 24 — Buffer Pool Implementation

Lesson 25 — Query Execution Engine Implementation

Lesson 26 — Query Optimizer Implementation

Lesson 27 — Cardinality Estimation Implementation

Lesson 28 — Transaction Management & MVCC Implementation

Lesson 29 — Locks, Latches & Concurrency Internals

Lesson 30 — WAL, Checkpoints & Recovery Implementation

Lesson 31 — CPU & Hardware-Aware Database Engineering

Lesson 32 — Complete Mini Relational Database Engine

# **Next lesson**

## **Lesson 23 — Advanced B-Tree Implementation**

**MiniDB v0.3 — Persistent B-Tree Index Engine**

In the next lesson, we will build directly on the persistent slotted-page architecture developed here.

| Module                  | Planned coverage                                         |
| ----------------------- | -------------------------------------------------------- |
| B-tree mathematics      | Fan-out, height, occupancy and search complexity         |
| B-tree versus B+ tree   | Internal nodes, leaf nodes and separator keys            |
| Physical index pages    | Binary key and child-pointer representation              |
| Search algorithms       | Point searches, binary search and range scans            |
| Insertion               | Leaf insertion and parent propagation                    |
| Page splitting          | Leaf, internal and root splits                           |
| Deletion                | Redistribution, merging and root contraction             |
| Composite keys          | Lexicographical ordering and key encoding                |
| SQL Server internals    | Clustered and nonclustered B-tree structures             |
| PostgreSQL internals    | High keys, sibling links, deduplication and index tuples |
| InnoDB internals        | Clustered indexes, page directories and secondary keys   |
| Concurrency foundations | Latch coupling and B-link tree concepts                  |
| Performance engineering | Tree depth, key width and access amplification           |
| MiniDB implementation   | Persistent B+ tree using binary pages                    |
| Practical laboratories  | Index page inspection and range-access benchmarking      |

We will transform MiniDB from a persistent heap storage engine requiring linear searches into an indexed storage engine capable of efficient point lookups and range scans.

Start Lesson 23 — Advanced B-Tree Implementation&#x20;
