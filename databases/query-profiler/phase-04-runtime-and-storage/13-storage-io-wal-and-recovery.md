---
status: learning
tags: [databases, query-profiler, runtime-and-storage]
updated: 2026-12
---

# **Lesson 13 — Storage Engine Internals, Disk I/O, Transaction Logs, WAL, Checkpoints & Recovery**

Phase 4 — Database Runtime Internals & Resource Performance Engineering

In Lessons 01–10, we studied how database engines understand SQL, optimize queries and construct physical execution plans.

In Lesson 11, we investigated memory architecture, buffer pools, memory grants and disk spills.

In Lesson 12, we investigated CPU scheduling, workers, wait statistics, blocking, locking and concurrency control.

Now we will go deeper into the physical storage engine.

Consider a simple statement:

```
UPDATE accounts
SET balance = balance - 100
WHERE account_id = 1001;
```

Behind this single statement, the database may need to:

- Traverse a B-tree index and locate the record.
- Retrieve a physical page into memory.
- Acquire applicable transaction locks and internal synchronization.
- Generate recovery information and preserve earlier row versions.
- Modify the cached data page and maintain affected indexes.
- Flush the required transaction-log records.
- Acknowledge the commit.
- Eventually flush modified data pages.
- Recover the correct transactional state if the server crashes.

The application sees one SQL statement. The database engine performs an entire coordinated storage and recovery workflow.

**The central objective of Lesson 13 is to understand how databases make data persistent, performant, transactionally consistent and recoverable.**

## **Lesson roadmap**

| Section | Topic                                              |
| ------- | -------------------------------------------------- |
| 01      | Storage hierarchy and storage-engine architecture  |
| 02      | Physical database files and tablespaces            |
| 03      | Database page architecture                         |
| 04      | SQL Server physical row format                     |
| 05      | PostgreSQL heap tuple architecture                 |
| 06      | InnoDB record and clustered-index architecture     |
| 07      | Page allocation, extents and free-space management |
| 08      | B-tree insertion, deletion and page splits         |
| 09      | Fragmentation, page density and fill factor        |
| 10      | Random versus sequential I/O                       |
| 11      | Asynchronous I/O, read-ahead and prefetching       |
| 12      | IOPS, throughput, latency and queue depth          |
| 13      | Read amplification and write amplification         |
| 14      | Write-ahead logging fundamentals                   |
| 15      | SQL Server transaction-log architecture            |
| 16      | Log Sequence Numbers and Virtual Log Files         |
| 17      | SQL Server log truncation, growth and retention    |
| 18      | PostgreSQL WAL architecture                        |
| 19      | PostgreSQL full-page images and WAL retention      |
| 20      | InnoDB redo-log architecture                       |
| 21      | InnoDB undo logs, MVCC and purge                   |
| 22      | Group commit and durability                        |
| 23      | Checkpoint internals                               |
| 24      | STEAL, NO-STEAL, FORCE and NO-FORCE                |
| 25      | ARIES recovery architecture                        |
| 26      | SQL Server crash recovery and ADR                  |
| 27      | PostgreSQL crash recovery                          |
| 28      | InnoDB crash recovery and doublewrite buffer       |
| 29      | Storage-engine corruption and protection           |
| 30      | Cross-engine storage diagnostics                   |
| 31      | Before-and-after storage optimizations             |
| 32      | Complete six-table anchor-query investigation      |
| 33      | Practical laboratories                             |
| 34      | Production troubleshooting framework               |
| 35      | Reference cheat sheet                              |

Reference platforms:

| Database     | Reference version |
| ------------ | ----------------- |
| SQL Server   | 2022 and 2025     |
| PostgreSQL   | 18                |
| MySQL InnoDB | 8.4 LTS           |

We will continue using our established e-commerce database.

| Table       | Rows        |
| ----------- | ----------- |
| users       | 5 million   |
| products    | 500,000     |
| orders      | 50 million  |
| order_items | 150 million |
| reviews     | 20 million  |
| categories  | 5,000       |

Internal diagrams are simplified teaching representations. Numerical models, execution-plan excerpts and performance figures are illustrative unless explicitly identified as measured results.

# **1. Storage hierarchy and storage-engine architecture**

## **1.1 Storage is a hierarchy**

Database engines do not treat all memory and storage as equally fast.

Conceptual storage hierarchy. Actual latency depends on hardware, caching, queueing, access pattern and deployment.

| Storage layer     | Illustrative access latency      |
| ----------------- | -------------------------------- |
| L1 CPU cache      | Around 1 ns                      |
| L3 CPU cache      | Around 10–30 ns                  |
| Main memory       | Around 60–150 ns                 |
| Local NVMe SSD    | Tens to hundreds of microseconds |
| SATA SSD          | Hundreds of microseconds or more |
| HDD random access | Several milliseconds             |
| Remote storage    | Highly deployment-dependent      |

These are illustrative orders of magnitude, not guaranteed device specifications.

The important observation is the difference between nanoseconds, microseconds and milliseconds.

A memory access taking 100 ns versus a storage access taking 100 microseconds differs by a factor of 1,000.

This explains why database engines invest heavily in buffer management, caching, asynchronous I/O and access-path optimization.

## **1.2 Logical access versus physical access**

When SQL requests a particular order:

```
SELECT *
FROM orders
WHERE order_id = 1001;
```

The execution engine does not ordinarily communicate directly with an SSD to retrieve that logical record.

Instead, several layers cooperate.

If the required pages are already cached, the persistent-storage layer may not need to perform a read for that particular lookup.

## **1.3 The read path and write path**

**Read path**

Locate required page

Check buffer cache

Read missing page if necessary

Check visibility

Return qualifying record

**Write path**

Locate and protect record

Generate recovery information

Modify cached page and indexes

Establish required log durability

Flush data pages as needed

The write path is significantly more complex because it must account for transaction rollback, concurrent visibility, crash recovery and durability.

Generating recovery information and modifying pages are coordinated operations; the diagram is not an exact instruction-by-instruction sequence for every engine.

# **2. Physical database files and tablespaces**

A relational database is logically organized into schemas, tables, indexes and constraints.

Physically, those objects must be represented within persistent storage structures.

## **2.1 SQL Server database files**

SQL Server separates ordinary database storage from transaction-log storage.

| File type            | Conventional extension | Responsibility                       |
| -------------------- | ---------------------- | ------------------------------------ |
| Primary data file    | `.mdf`                 | Database data and essential metadata |
| Secondary data file  | `.ndf`                 | Additional database storage          |
| Transaction log file | `.ldf`                 | Recovery and transaction logging     |

Filegroups organize data files and provide administrative control over the placement of applicable tables, indexes and partitions.

Transaction-log files do not belong to data filegroups.

### **Inspect SQL Server files**

```
SELECT
    file_id,
    name AS logical_name,
    type_desc,
    physical_name,
    data_space_id,

    size * 8.0 / 1024
        AS size_mib,

    max_size,
    growth,
    is_percent_growth

FROM sys.database_files;
```

Inspect data-filegroup relationships:

```
SELECT
    fg.name AS filegroup_name,
    df.name AS logical_file_name,
    df.physical_name,
    df.size * 8.0 / 1024 AS size_mib

FROM sys.filegroups fg

JOIN sys.database_files df
    ON df.data_space_id = fg.data_space_id;
```

SQL Server allocates ordinary data-file space in 8 KiB pages. Its log files use a different structure containing variable-sized log records.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **2.2 PostgreSQL physical storage**

A PostgreSQL installation manages a database cluster containing one or more databases.

A simplified physical layout:

```
PGDATA/
│
├── base/
│   ├── database_oid_1/
│   │   ├── relation files
│   │   ├── relation free-space maps
│   │   └── relation visibility maps
│   └── database_oid_2/
│
├── global/
├── pg_wal/
├── pg_xact/
├── pg_multixact/
├── pg_tblspc/
└── pg_control-related storage
```

Important: `pg_control` itself is located under `global/`.

Tablespaces can place relation storage outside the main data-directory location.

### **Relation forks**

| Fork      | Responsibility                               |
| --------- | -------------------------------------------- |
| Main fork | Primary table or index data                  |
| FSM       | Free-space map                               |
| VM        | Visibility map for applicable heap relations |
| Init fork | Initialization image for unlogged relations  |

Large relation files are divided into segments, normally 1 GiB each in a standard build.

These segments are not SQL partitions.

A single logical table may have multiple physical relation-file segments.

### **Inspect PostgreSQL relation storage**

```
SELECT
    pg_relation_filepath('public.orders')
        AS relation_path,

    pg_size_pretty(
        pg_relation_size('public.orders')
    ) AS main_fork_size,

    pg_size_pretty(
        pg_table_size('public.orders')
    ) AS table_size,

    pg_size_pretty(
        pg_indexes_size('public.orders')
    ) AS index_size,

    pg_size_pretty(
        pg_total_relation_size('public.orders')
    ) AS total_relation_size;
```

Inspect tablespaces:

```
SELECT
    spcname,
    pg_tablespace_location(oid)
FROM pg_tablespace;
```

Do not manually edit relation files or remove files from `pg_wal`.

The engine maintains dependencies between its files, catalogs and recovery information.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **2.3 MySQL InnoDB tablespaces**

InnoDB supports several forms of tablespace storage.

```
MySQL server
│
├── InnoDB system tablespace
├── File-per-table tablespaces
│   ├── orders.ibd
│   ├── users.ibd
│   └── products.ibd
├── General tablespaces
├── Undo tablespaces
├── Temporary tablespaces
├── Redo log files
└── Doublewrite files
```

With file-per-table storage, an InnoDB table's clustered index and secondary indexes are ordinarily stored within its associated tablespace.

The `.ibd` file does not represent only the table's logical rows.

### **Inspect tablespaces**

```
SELECT
    SPACE,
    NAME,
    SPACE_TYPE,
    PAGE_SIZE,
    FILE_SIZE,
    ALLOCATED_SIZE

FROM information_schema.INNODB_TABLESPACES

ORDER BY FILE_SIZE DESC;
```

Inspect table and index sizes:

```
SELECT
    TABLE_SCHEMA,
    TABLE_NAME,
    ENGINE,
    TABLE_ROWS,

    DATA_LENGTH,
    INDEX_LENGTH,
    DATA_FREE

FROM information_schema.TABLES

WHERE TABLE_SCHEMA = DATABASE()

ORDER BY DATA_LENGTH + INDEX_LENGTH DESC;
```

For InnoDB, `TABLE_ROWS` is generally an estimate. The reported sizes are engine metadata, not exact measurements of logical user payload.

## **2.4 Cross-engine physical storage comparison**

| Concept                | SQL Server                       | PostgreSQL                | MySQL InnoDB                    |
| ---------------------- | -------------------------------- | ------------------------- | ------------------------------- |
| Logical placement      | Filegroup                        | Tablespace                | Tablespace                      |
| Ordinary table storage | Heap or clustered index          | Heap by default           | Clustered index                 |
| Index storage          | B-tree or other index structures | Separate index relations  | Index structures in tablespaces |
| Recovery log           | Transaction log                  | WAL                       | Redo log                        |
| Old record versions    | Applicable version stores        | Heap tuple versions       | Undo records                    |
| Temporary storage      | tempdb                           | Temporary relations/files | Temporary tablespaces/files     |

# **3. Database page architecture**

## **3.1 What is a database page?**

A page is a fundamental unit used by a database engine to organize records, index entries and related physical metadata.

| Engine              | Standard/default page size |
| ------------------- | -------------------------- |
| SQL Server rowstore | 8 KiB                      |
| PostgreSQL          | 8 KiB                      |
| MySQL InnoDB        | 16 KiB                     |

PostgreSQL's block size is a build-time setting. InnoDB supports other page sizes selected when initializing the instance.

Database pages must not be confused with operating system virtual-memory pages or storage-device sectors.

## **3.2 SQL Server page layout**

Schematic SQL Server rowstore data page. The displayed regions are not proportional to their byte sizes.

A SQL Server data page has:

- A 96-byte header containing page-level metadata.
- A region containing records.
- Available free space.
- A slot array containing two-byte record offsets.

The slot array allows records to be located without requiring their physical arrangement within the page to match logical key order.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **Page capacity calculation**

Assume an effective record size of 200 bytes and two additional bytes per slot.

\\[ \text{Records per page} = \left\lfloor \frac{8192-96}{200+2} \right\rfloor =40 \\]

For 50 million records:

\\[ 50,000,000/40=1,250,000 \\]

Estimated leaf data-page capacity:

\\[ 1,250,000\times8192 =10,240,000,000\text{ bytes} \\]

Approximately 9.54 GiB.

Actual storage additionally depends on page density, record overhead, off-row storage, compression, index levels and allocation structures.

## **3.3 PostgreSQL page layout**

PostgreSQL page structure. Ordinary heap pages do not require the index-specific special-space region illustrated at the bottom.

PostgreSQL stores item identifiers at one end of available free space and tuples at the other.

The page header contains free-space boundaries, the page LSN, flags and applicable checksum information.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



### **Page capacity example**

Suppose:

```
Aligned tuple size: 200 bytes
Item identifier:      4 bytes
Page header:         24 bytes
```

Then:

\\[ \left\lfloor \frac{8192-24}{204} \right\rfloor=40 \\]

This resembles the previous SQL Server result, but the engines have different record representations and allocation behavior.

## **3.4 InnoDB index page layout**

Conceptual InnoDB B-tree index page. The page directory indexes groups of records rather than necessarily containing one entry for every user record.

The default InnoDB page is 16 KiB.

InnoDB index pages contain applicable page metadata, user records, record-linking information, a page directory and free-space structures.

Larger pages can hold more records or index entries, but also change the minimum amount of page data involved in a cache miss or modification.

## **3.5 Interactive page-capacity calculator**

### **Physical page and table-size model**

Page size

8 KiB16 KiB32 KiB

Modeled fixed page overhead

**96 bytes**

Effective physical record width

**200 bytes**

Additional directory overhead per record

**2 bytes**

Effective page density

**90%**

Table records

**50,000,000**

Modeled records per page

# **36**

Modeled pages

# **1,388,889**

Estimated data-page volume

# **10.60 GiB**

Uniform fixed-width teaching model. Excludes upper index levels, overflow data, additional indexes, variable-length representation, allocation structures and engine-specific packing rules.

# **4. SQL Server physical row format**

To understand page density, index size, compression and I/O amplification, we need to understand what a logical SQL row becomes in physical storage.

## **4.1 Example logical row**

```
CREATE TABLE dbo.lab_row_format
(
    id BIGINT NOT NULL,
    status TINYINT NOT NULL,
    amount DECIMAL(12,2) NOT NULL,
    reference VARCHAR(100) NULL,
    note VARCHAR(200) NULL,

    CONSTRAINT PK_lab_row_format
        PRIMARY KEY CLUSTERED (id)
);
```

Insert:

```
INSERT INTO dbo.lab_row_format
VALUES
(
    1001,
    1,
    1250.50,
    'PAYMENT-1001',
    NULL
);
```

The logical record contains five columns.

Its physical representation requires additional metadata so that the storage engine can determine record boundaries, NULL values and variable-length column locations.

## **4.2 Ordinary uncompressed rowstore record**

Conceptual ordinary SQL Server uncompressed record. Exact metadata varies with record type, trailing NULLs, compression, versioning and storage configuration.

## **4.3 Fixed-length versus variable-length columns**

| Data type     | Ordinary SQL Server storage consideration       |
| ------------- | ----------------------------------------------- |
| BIGINT        | 8 bytes                                         |
| INT           | 4 bytes                                         |
| SMALLINT      | 2 bytes                                         |
| TINYINT       | 1 byte                                          |
| DECIMAL(12,2) | 9 bytes                                         |
| CHAR(100)     | Fixed-width character representation            |
| VARCHAR(100)  | Actual encoded payload plus applicable metadata |
| NVARCHAR(100) | Unicode representation with applicable metadata |

For our illustrative record:

```
BIGINT id:          8 bytes
TINYINT status:     1 byte
DECIMAL(12,2):      9 bytes
Reference payload:12 bytes
Note:               NULL
```

Modeled user-value payload:

\\[ 8+1+9+12=30\text{ bytes} \\]

The actual physical record is larger because it includes record headers, NULL metadata, variable-length offsets and other applicable overhead.

Do not estimate physical table size solely by summing the declared SQL column lengths.

## **4.4 SQL Server allocation-unit types**

| Allocation unit   | Responsibility                                                      |
| ----------------- | ------------------------------------------------------------------- |
| IN_ROW_DATA       | Ordinary in-row records                                             |
| ROW_OVERFLOW_DATA | Applicable variable-length values moved outside the ordinary record |
| LOB_DATA          | Applicable large-object storage                                     |

The ordinary in-row record limit is 8,060 bytes, subject to the engine's applicable row-storage rules.

When variable-length columns cause a record to exceed its in-row capacity, eligible data can be moved to row-overflow storage, leaving a reference within the ordinary record.

Large-object types such as `VARCHAR(MAX)`, `NVARCHAR(MAX)` and `VARBINARY(MAX)` have additional storage behavior.

### **Why off-row storage matters**

Consider:

```
SELECT order_id, status
FROM orders
WHERE order_id = 1001;
```

Compared with:

```
SELECT *
FROM orders
WHERE order_id = 1001;
```

If the second query also retrieves large off-row JSON, XML or document payloads, it can require additional page accesses.

Both statements may use the same primary index access path.

Their storage and network resource requirements can differ substantially.

## **4.5 Heap forwarded records**

SQL Server heaps do not have a clustered index determining their ordinary data-row organization.

If a variable-length heap record grows and no longer fits on its original page, SQL Server may move it and leave a forwarding record behind.

```
Nonclustered index
        |
        v
Original RID
        |
Forwarding record
        |
        v
Actual relocated record
```

This helps avoid immediately changing every applicable nonclustered index locator.

However, retrieving the row may require additional page access.

Inspect:

```
SELECT
    index_id,
    page_count,
    record_count,
    forwarded_record_count,
    avg_record_size_in_bytes,
    avg_page_space_used_in_percent

FROM sys.dm_db_index_physical_stats
(
    DB_ID(),
    OBJECT_ID('dbo.lab_row_format'),
    NULL,
    NULL,
    'DETAILED'
);
```

For a clustered table, heap forwarding is not the relevant mechanism. Test forwarding against a separate heap.

## **4.6 SQL Server record diagnostics**

For supported versions:

```
SELECT *
FROM sys.dm_db_page_info
(
    DB_ID(),
    1,        -- Replace with the real file ID
    1000,     -- Replace with the real page ID
    'DETAILED'
);
```

Useful supported interfaces include:

- `sys.dm_db_index_physical_stats`
- `sys.dm_db_index_operational_stats`
- `sys.dm_db_partition_stats`
- `sys.dm_db_page_info`

Low-level commands such as `DBCC PAGE` are commonly used in internals investigations, but their diagnostic output should not be treated as a stable application interface.

Use a disposable database when exploring raw page contents.

# **5. PostgreSQL heap tuple architecture**

PostgreSQL's ordinary table architecture differs from SQL Server's clustered-table model.

A PostgreSQL B-tree index ordinarily references tuples stored in a separate heap relation.

## **5.1 Heap tuple representation**

Logical field representation of a heap tuple header. PostgreSQL's ordinary fixed tuple header is 23 bytes before applicable alignment and optional metadata.

Unlike a simple in-place record representation, the tuple contains metadata used by PostgreSQL's concurrency-control and visibility mechanisms.

The `xmax` field must be interpreted with the tuple flags; a nonzero value does not necessarily mean the tuple is already deleted.

## **5.2 Inspect tuple system columns**

```
CREATE TABLE lab_pg_tuple
(
    id BIGINT PRIMARY KEY,
    amount NUMERIC(12,2),
    description TEXT
);

INSERT INTO lab_pg_tuple
VALUES (1, 100.00, 'Initial value');
```

Inspect:

```
SELECT
    ctid,
    xmin,
    xmax,
    id,
    amount,
    pg_column_size(t) AS row_value_bytes

FROM lab_pg_tuple AS t;
```

Possible output:

```
ctid    xmin  xmax  id  amount
(0,1)   850   0     1   100.00
```

The exact transaction identifiers and tuple locations depend on your instance.

`pg_column_size()` measures the stored representation of the supplied value. It is not the complete on-disk cost including the page item identifier, indexes, free space and related structures.

## **5.3 UPDATE creates a new tuple version**

```
UPDATE lab_pg_tuple
SET amount = 150.00
WHERE id = 1;
```

Run the inspection query again.

A simplified physical version chain:

```
Heap page 0

Item 1
    xmin = 850
    xmax = 851
    ctid = (0,2)
    amount = 100

Item 2
    xmin = 851
    xmax = 0
    ctid = (0,2)
    amount = 150
```

This is illustrative. The new version may occupy another page, and pruning or other maintenance can change the observable representation.

The old version remains relevant while transactions may still need it.

## **5.4 HOT — Heap-Only Tuple updates**

A normal PostgreSQL update can require new heap tuple storage and applicable index entries.

HOT updates can avoid creating new ordinary index entries when the relevant conditions are satisfied.

Those conditions include:

- Sufficient space on the original heap page.
- No changes requiring ordinary index-entry updates, with applicable exceptions for summarizing indexes such as BRIN.

**Ordinary update**

**HOT update**

HOT updates can reduce index-maintenance overhead and WAL generation. They do not eliminate the need to create an applicable new tuple version.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



Inspect HOT activity:

```
SELECT
    relname,
    n_tup_upd,
    n_tup_hot_upd,
    n_tup_newpage_upd,

    ROUND(
        100.0 * n_tup_hot_upd
        / NULLIF(n_tup_upd, 0),
        2
    ) AS hot_update_pct

FROM pg_stat_user_tables

ORDER BY n_tup_upd DESC;
```

Use interval deltas when measuring the effect of a particular change.

## **5.5 TOAST — oversized attribute storage**

PostgreSQL uses TOAST to handle applicable large variable-length values through compression and/or out-of-line storage.

```
Main heap tuple
     |
     ├─ Ordinary attributes
     ├─ Small variable-length values
     └─ External TOAST reference
                |
                v
         Associated TOAST relation
             Chunk 0
             Chunk 1
             Chunk 2
             ...
```

An ordinary on-disk external TOAST reference occupies 18 bytes, while the actual value may reside in multiple TOAST chunks.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



Inspect associated TOAST storage:

```
SELECT
    c.relname,

    CASE
        WHEN c.reltoastrelid <> 0
        THEN c.reltoastrelid::regclass::text
    END AS toast_relation,

    pg_size_pretty(
        pg_table_size(c.oid)
    ) AS table_size,

    pg_size_pretty(
        pg_total_relation_size(c.oid)
    ) AS total_size

FROM pg_class c

WHERE c.oid = 'lab_pg_tuple'::regclass;
```

Retrieving a large text value may require extra heap, index and TOAST-page accesses.

A narrow projection can avoid fetching or reconstructing attributes that the query does not require.

## **5.6 Low-level PostgreSQL page inspection**

In an authorized laboratory:

```
CREATE EXTENSION IF NOT EXISTS pageinspect;
```

Inspect the first heap block:

```
SELECT *
FROM page_header(
    get_raw_page('lab_pg_tuple', 0)
);
```

Inspect tuples:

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
    t_hoff

FROM heap_page_items(
    get_raw_page('lab_pg_tuple', 0)
);
```

This exposes raw physical tuple information, including versions that an ordinary SQL SELECT might not return.

`pageinspect` is intended for low-level diagnostics and has privilege requirements.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

low-level inspection of database pages



# **6. InnoDB record and clustered-index architecture**

InnoDB's ordinary table storage is organized around its clustered index.

## **6.1 Clustered versus secondary index**

Consider:

```
CREATE TABLE lab_innodb_orders
(
    order_id BIGINT NOT NULL,
    user_id BIGINT NOT NULL,
    amount DECIMAL(12,2) NOT NULL,
    status VARCHAR(20) NOT NULL,

    PRIMARY KEY (order_id),
    INDEX ix_user_id (user_id)
)
ENGINE = InnoDB
ROW_FORMAT = DYNAMIC;
```

The clustered index contains the complete ordinary row representation.

Secondary index entries contain their indexed columns and the required primary-key columns used to locate the corresponding clustered record.

This explains why the primary-key design affects every secondary index.

## **6.2 InnoDB internal record fields**

InnoDB clustered records contain internal transactional metadata.

Important fields include:

| Field       | Purpose                                                                    |
| ----------- | -------------------------------------------------------------------------- |
| DB_TRX_ID   | Six-byte identifier of the applicable modifying transaction                |
| DB_ROLL_PTR | Seven-byte pointer to applicable undo information                          |
| DB_ROW_ID   | Six-byte generated row identifier when an internal clustered key is needed |

`DB_ROW_ID` is not required for every ordinary record with an explicit suitable clustered key.

These fields support InnoDB's MVCC and transaction mechanisms.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **6.3 InnoDB row formats**

| Row format | General characteristics                                       |
| ---------- | ------------------------------------------------------------- |
| REDUNDANT  | Older record representation                                   |
| COMPACT    | More compact record representation                            |
| DYNAMIC    | Modern default, with flexible off-page value storage          |
| COMPRESSED | Compressed page representation under applicable configuration |

In modern InnoDB deployments, DYNAMIC is ordinarily the default row format.

Inspect:

```
SELECT
    @@innodb_default_row_format,
    @@innodb_page_size,
    @@innodb_file_per_table;
```

Inspect the table:

```
SELECT
    TABLE_NAME,
    ROW_FORMAT,
    AVG_ROW_LENGTH,
    DATA_LENGTH,
    INDEX_LENGTH
FROM information_schema.TABLES
WHERE TABLE_SCHEMA = DATABASE()
  AND TABLE_NAME = 'lab_innodb_orders';
```

DYNAMIC format can move eligible long values entirely off-page, retaining an applicable reference in the clustered record.

Compression and off-page representation introduce additional trade-offs involving CPU, cache residency and I/O.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone+1



## **6.4 Primary-key width amplification**

Suppose an InnoDB table has:

```
Rows:                   50 million
Secondary indexes:       6
Original primary key:    8 bytes
Alternative primary key:16 bytes
```

Assume the full eight-byte difference is added to every secondary index entry and is not already present.

Additional secondary-index payload:

\\[ 50M\times6\times(16-8) =2,400,000,000\text{ bytes} \\]

Approximately 2.24 GiB.

This excludes additional page metadata, changes in page density, upper B-tree levels and compression.

A wider primary key can affect:

- Secondary-index storage.
- Buffer-pool residency.
- B-tree fan-out.
- Index maintenance.
- Redo generation.
- Backup size.

The same general locator-width consideration applies to SQL Server clustered-index keys propagated into applicable nonclustered indexes, although the exact representation differs.

PostgreSQL ordinary secondary indexes instead use heap tuple identifiers; they do not automatically append the complete primary key to every index entry.

## **6.5 Cross-engine physical record comparison**

| Characteristic              | SQL Server rowstore                                | PostgreSQL heap      | InnoDB                             |
| --------------------------- | -------------------------------------------------- | -------------------- | ---------------------------------- |
| Ordinary base record        | Heap or clustered leaf                             | Heap tuple           | Clustered leaf                     |
| Secondary lookup locator    | RID or clustered key                               | TID                  | Primary/clustered key              |
| MVCC version representation | Applicable version store                           | Multiple heap tuples | Undo reconstruction                |
| Large-value storage         | Row-overflow/LOB                                   | TOAST                | Off-page storage                   |
| Update relocation           | Heap forwarding or applicable index modifications  | New tuple version    | Applicable record/index changes    |
| Special update optimization | Engine-dependent in-place and optimized operations | HOT                  | Applicable in-place record updates |

The same SQL UPDATE can therefore generate very different physical storage activity across the three engines.

# **7. Page allocation, extents and free-space management**

## **7.1 SQL Server extents**

An extent contains eight contiguous database pages.

\\[ 8\times8192=65,536\text{ bytes} \\]

A 64 KiB allocation unit of eight pages.

### **SQL Server extent**

P0

8 KiB

P1

8 KiB

P2

8 KiB

P3

8 KiB

P4

8 KiB

P5

8 KiB

P6

8 KiB

P7

8 KiB

Eight database pages = 64 KiB. A database allocation extent is not necessarily physically contiguous on the underlying SSD or storage array.

Important allocation structures:

| Structure | Function                                   |
| --------- | ------------------------------------------ |
| PFS       | Page allocation and free-space information |
| GAM       | Extent allocation status                   |
| SGAM      | Applicable mixed-extent availability       |
| IAM       | Extents associated with an allocation unit |

These structures allow the storage engine to locate usable space without scanning every data page.

## **7.2 PostgreSQL free-space map**

PostgreSQL maintains an FSM to help locate relation blocks with sufficient available space.

Conceptually:

```
Insert needs 300 bytes
         |
Consult free-space map
         |
Find candidate heap block
         |
Verify actual available space
         |
Insert tuple
         |
Update applicable free-space information
```

Inspect in a laboratory:

```
CREATE EXTENSION IF NOT EXISTS pg_freespacemap;

SELECT
    blkno,
    avail
FROM pg_freespace('lab_pg_tuple')
ORDER BY blkno;
```

FSM information is approximate and maintained as the engine processes the relation.

## **7.3 PostgreSQL visibility map**

The visibility map helps identify heap pages whose tuples satisfy applicable visibility or freezing conditions.

An all-visible page can permit certain index-only scans to avoid fetching heap tuples for visibility verification.

```
Index Only Scan
      |
Locate index entry
      |
Check visibility-map information
      |
All-visible page?
   /       \
 Yes        No
  |          |
Return     Fetch heap
index data and verify
```

Observe:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT id
FROM lab_pg_tuple
WHERE id = 1;
```

If an Index Only Scan is chosen, inspect:

```
Heap Fetches: ...
```

A covering index alone does not guarantee zero heap fetches.

## **7.4 InnoDB allocation**

InnoDB organizes tablespace storage into pages, extents and segments.

For the standard 16 KiB page size, a typical extent contains 64 pages:

\\[ 64\times16384=1,048,576\text{ bytes} \\]

One MiB.

Different page-size configurations have applicable extent-management rules.

B-tree structures use segment allocation mechanisms to organize leaf and nonleaf storage.

Inspect persistent index statistics:

```
SELECT
    database_name,
    table_name,
    index_name,
    stat_name,
    stat_value,
    stat_description

FROM mysql.innodb_index_stats

WHERE database_name = DATABASE()
  AND table_name = 'lab_innodb_orders'
  AND stat_name IN ('size', 'n_leaf_pages');
```

These statistics are maintained or estimated by InnoDB. They are useful for approximate structural analysis but should not be treated as a live raw-page inventory.

# **8. B-tree insertion, deletion and page splits**

In Lesson 03, we learned how B-tree indexes locate records efficiently.

Now we will investigate what happens when those physical structures are modified.

## **8.1 B-tree structure**

A B-tree contains a hierarchy of pages.

An insertion normally needs to:

1. Locate the appropriate leaf page.
2. Verify applicable uniqueness and concurrency conditions.
3. Obtain internal access protection.
4. Insert the index record.
5. Generate required recovery information.
6. Modify parent structures if the insertion changes the tree.

The cost of an insertion is not necessarily just one leaf-page modification.

## **8.2 B-tree fan-out and height**

Suppose a simplified nonleaf page has:

```
Page size:                 8,192 bytes
Fixed page overhead:         128 bytes
Average separator entry:      24 bytes
```

Modeled fan-out:

\\[ F=\left\lfloor\frac{8192-128}{24}\right\rfloor=336 \\]

Suppose a leaf page contains 100 records and the index contains 50 million records.

Leaf pages:

\\[ L=50,000,000/100=500,000 \\]

Approximate tree structure:

| Level                 | Modeled pages |
| --------------------- | ------------- |
| Leaf level            | 500,000       |
| First internal level  | 1,489         |
| Second internal level | 5             |
| Root                  | 1             |

A lookup would traverse approximately four B-tree pages in this model.

This explains why searching tens of millions of indexed rows does not necessarily require tens of millions of page accesses.

It also explains why key width matters: wider separator entries reduce fan-out and can increase tree height.

## **8.3 What is a page split?**

A page split can occur when an insertion requires space that cannot be accommodated in its target page using applicable space-reclamation mechanisms.

The engine allocates another page, redistributes applicable records and updates relevant tree structures.

Consider a teaching B-tree page with capacity for six records.

```
[10, 20, 30, 40, 50, 60]
```

Insert key 35.

The existing page cannot hold a seventh record.

### **Interactive B-tree page split**

1\. Insert2. Allocate3. Split

Illustrates a middle-of-tree split using equal-capacity teaching pages. Real split policies vary with key distribution, record sizes and engine implementation.

## **8.4 Why page splits are expensive**

A middle-of-tree split can introduce:

| Resource         | Additional work                                        |
| ---------------- | ------------------------------------------------------ |
| CPU              | Copying and rearranging records                        |
| Memory           | Additional cached pages and access protection          |
| Logging          | Structural and record-change information               |
| Storage          | Eventual writes of modified pages                      |
| Concurrency      | Latch protection and possible contention               |
| Tree maintenance | Parent separator updates and possible cascading splits |

A split may propagate upward if the parent page also cannot accommodate its new separator entry.

A root split can increase the height of the entire B-tree.

However, not every leaf-page allocation is an expensive middle-page split.

Sequential inserts can extend the right-hand edge of a B-tree without redistributing existing records in the same way.

## **8.5 Sequential versus random insertion**

**Sequential keys**

New keys concentrate near the rightmost leaf.

**Random keys**

New keys can target many existing leaf pages.

| Characteristic               | Sequential key       | Random key                           |
| ---------------------------- | -------------------- | ------------------------------------ |
| Insertion locality           | Generally high       | Generally lower                      |
| Middle-page split likelihood | Often lower          | Potentially higher                   |
| Last-page latch contention   | Potentially higher   | More distributed                     |
| Cache locality               | Often better         | Workload-dependent                   |
| Identifier distribution      | Predictable ordering | Can support decentralized generation |

Neither design is universally optimal.

A high-concurrency sequential-key system may suffer last-page latch contention, as we studied in Lesson 12.

A random-key system may distribute that contention while increasing page splits, index footprint and cache misses.

## **8.6 Deletion and physical cleanup**

A logical DELETE does not always immediately reclaim every affected physical record or page.

| Engine     | Applicable physical behavior                                           |
| ---------- | ---------------------------------------------------------------------- |
| SQL Server | Ghost records and subsequent cleanup; versioning can affect retention  |
| PostgreSQL | Obsolete tuples and index entries reclaimed through pruning and vacuum |
| InnoDB     | Delete-marked records and subsequent purge                             |

This separation supports concurrency and recovery.

It also means that a table containing fewer logically visible rows does not necessarily occupy proportionally less storage.

# **9. Fragmentation, page density and fill factor**

Fragmentation is one of the most misunderstood database-maintenance topics.

## **9.1 Logical fragmentation versus page density**

These are separate properties.

### **Logical page order**

Ordered allocation example

100

101

102

103

104

105

Fragmented logical traversal example

100

709

102

412

104

839

### **Page density**

| Concept                | Meaning                                                                            |
| ---------------------- | ---------------------------------------------------------------------------------- |
| Logical fragmentation  | Logical key traversal order differs from applicable physical page allocation order |
| Low page density       | Pages contain substantial unused capacity                                          |
| Bloat                  | Physical relation storage exceeds what the currently useful data requires          |
| External fragmentation | Applicable filesystem or storage allocation fragmentation                          |

Low logical fragmentation does not guarantee high page density.

A dense index can also have substantial logical fragmentation.

## **9.2 Why page density can matter more than fragmentation**

Suppose an index has a useful payload requiring 20 GiB of space at an idealized 100% density.

At 95% density:

\\[ 20/0.95=21.05\text{ GiB} \\]

At 50% density:

\\[ 20/0.50=40\text{ GiB} \\]

The sparse representation requires approximately 1.9 times as much page capacity.

This affects:

- Full and range scans.
- Buffer-cache residency.
- Backup and maintenance workload.
- B-tree size.
- Optimizer I/O costing.

On modern SSD storage, low page density may be more important than logical fragmentation percentage. Measure the relevant workload instead of rebuilding indexes according to universal percentage thresholds.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **9.3 Interactive density calculator**

### **Page density and storage amplification**

Idealized useful payload

**20 GiB**

Original page density

**55%**

Alternative page density

**90%**

Original

**36.36 GiB**

Alternative

**22.22 GiB**

Modeled change in page volume

# **38.9% reduction**

A negative reduction indicates increased space. Assumes identical useful payload, page format and compression.

## **9.4 SQL Server fill factor**

Fill factor determines applicable leaf-page fullness when an index is created or rebuilt.

For example:

```
ALTER INDEX IX_orders_user_status
ON dbo.orders
REBUILD WITH
(
    FILLFACTOR = 85
);
```

This requests space to be left on leaf pages during the rebuild, potentially accommodating future insertions.

It does not continuously maintain every page at 85% occupancy.

### **Fill-factor trade-off**

| Lower fill factor                    | Higher fill factor                         |
| ------------------------------------ | ------------------------------------------ |
| More initial free space              | More compact initial index                 |
| May reduce future middle-page splits | May cause more splits for random insertion |
| More pages to scan and cache         | Fewer pages to scan and cache              |
| Larger initial storage footprint     | Better initial density                     |

For an append-only increasing-key index, reserving large amounts of space across historical leaf pages may provide little benefit.

New rows are typically inserted near the rightmost edge, not into all historical pages.

SQL Server treats fill factor zero and 100 equivalently in this context.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **9.5 SQL Server inspect fragmentation and density**

```
SELECT
    OBJECT_NAME(ps.object_id) AS table_name,
    i.name AS index_name,

    ps.partition_number,
    ps.index_level,
    ps.alloc_unit_type_desc,

    ps.page_count,
    ps.avg_fragmentation_in_percent,
    ps.avg_page_space_used_in_percent,

    ps.avg_record_size_in_bytes

FROM sys.dm_db_index_physical_stats
(
    DB_ID(),
    OBJECT_ID('dbo.orders'),
    NULL,
    NULL,
    'SAMPLED'
) ps

JOIN sys.indexes i
    ON i.object_id = ps.object_id
   AND i.index_id = ps.index_id

WHERE ps.index_level = 0
  AND ps.alloc_unit_type_desc = 'IN_ROW_DATA'

ORDER BY ps.page_count DESC;
```

Use a targeted object rather than scanning every large table on a busy server.

The physical-stats function itself can consume resources and acquire locks.

## **9.6 SQL Server inspect operational activity**

```
SELECT
    OBJECT_NAME(os.object_id) AS table_name,
    i.name AS index_name,

    os.leaf_insert_count,
    os.leaf_update_count,
    os.leaf_delete_count,

    os.leaf_allocation_count,
    os.leaf_page_merge_count,

    os.page_latch_wait_count,
    os.page_latch_wait_in_ms,

    os.page_io_latch_wait_count,
    os.page_io_latch_wait_in_ms

FROM sys.dm_db_index_operational_stats
(
    DB_ID(),
    OBJECT_ID('dbo.orders'),
    NULL,
    NULL
) os

JOIN sys.indexes i
    ON i.object_id = os.object_id
   AND i.index_id = os.index_id;
```

For B-tree indexes, leaf allocation activity includes pages allocated through splits. It does not independently distinguish every costly middle-page split from ordinary right-edge growth.

Interpret the counters with the key distribution and workload.

## **9.7 PostgreSQL fill factor**

PostgreSQL supports fill factor for heap tables and B-tree indexes, but the two settings have different effects.

```
CREATE TABLE lab_hot_orders
(
    order_id BIGINT PRIMARY KEY,
    amount NUMERIC(12,2),
    status TEXT
)
WITH (fillfactor = 80);
```

Heap fill factor can leave room for subsequent updates on the same page, increasing the possibility of HOT updates.

Index fill factor:

```
CREATE INDEX ix_lab_hot_status
ON lab_hot_orders(status)
WITH (fillfactor = 90);
```

Changing a storage parameter on an existing relation does not automatically rewrite every existing page.

The effect depends on subsequent operations or an explicit appropriate rewrite.

## **9.8 PostgreSQL bloat investigation**

```
SELECT
    relname,
    n_live_tup,
    n_dead_tup,

    pg_size_pretty(
        pg_total_relation_size(relid)
    ) AS total_size,

    last_autovacuum

FROM pg_stat_user_tables

ORDER BY pg_total_relation_size(relid) DESC;
```

In an authorized laboratory:

```
CREATE EXTENSION IF NOT EXISTS pgstattuple;

SELECT *
FROM pgstattuple('lab_hot_orders');
```

For a B-tree index:

```
SELECT *
FROM pgstatindex('lab_hot_orders_pkey');
```

These diagnostics can inspect substantial physical storage. Use targeted execution and understand their locking and I/O overhead.

## **9.9 InnoDB fill behavior**

InnoDB has an `innodb_fill_factor` setting relevant to applicable sorted index-build operations.

It is not equivalent to continuously maintaining a user-selected fullness percentage on every existing leaf page.

Inspect:

```
SHOW VARIABLES LIKE 'innodb_fill_factor';
```

For table size and index structure:

```
ANALYZE TABLE lab_innodb_orders;
```

```
SELECT
    index_name,
    stat_name,
    stat_value
FROM mysql.innodb_index_stats
WHERE database_name = DATABASE()
  AND table_name = 'lab_innodb_orders'
  AND stat_name IN ('size', 'n_leaf_pages');
```

An `OPTIMIZE TABLE` operation on an InnoDB table can involve rebuilding its physical representation.

Do not run it routinely without evidence of a benefit and a plan for storage, logging, concurrency and replication impact.

# **10. Random versus sequential I/O**

A database execution plan can generate different physical I/O patterns even when it accesses the same number of records.

## **10.1 The access-pattern difference**

### **Sequential access**

### **Random access**

Sequential access often benefits from larger combined requests, read-ahead and predictable access patterns.

Random access can introduce smaller requests, reduced prefetch effectiveness and poorer locality.

## **10.2 HDD versus SSD versus NVMe**

On an HDD, random access may require mechanical seek and rotational delay.

SSDs eliminate those mechanical delays but still have:

- Controller and firmware processing.
- NAND flash organization.
- Internal mapping and garbage collection.
- Different read and write characteristics.
- Queueing and bandwidth constraints.

NVMe provides an interface designed for high-concurrency storage access, but its performance still depends on the device, request size, workload, temperature and infrastructure.

Random I/O is not free merely because a database runs on SSD storage.

## **10.3 Nested Loop access amplification**

Recall Lesson 04.

Suppose a Nested Loop plan performs one million noncovering index lookups.

If each lookup requires an average of two uncached page reads in this model:

\\[ 1,000,000\times2=2,000,000 \\]

Two million storage-read requests.

At 100 microseconds per request, if performed serially without overlap:

\\[ 2,000,000\times0.0001=200\text{ seconds} \\]

A different plan might sequentially scan a 20 GiB relation at 1 GiB/s:

\\[ 20/1=20\text{ seconds} \\]

Even though the scan reads a large relation, it can outperform repeated random access.

These are simplified service-time calculations. Actual execution depends on page reuse, request coalescing, asynchronous I/O, CPU and storage saturation.

## **10.4 Access strategy comparison**

| Operation                    | Common storage pattern                              |
| ---------------------------- | --------------------------------------------------- |
| Clustered/index point lookup | Small targeted accesses                             |
| Noncovering Nested Loop      | Potentially repeated random lookups                 |
| Sequential table scan        | Large predictable relation access                   |
| Bitmap Heap Scan             | Groups tuple locations by heap block                |
| Merge Join                   | Ordered access to both inputs when available        |
| Hash Join                    | Often scans inputs; can add temporary partition I/O |
| External Sort                | Temporary run writes and merge reads                |
| Index maintenance            | Data-dependent leaf modifications                   |

This is why physical execution strategy and storage architecture cannot be tuned independently.

# **11. Asynchronous I/O, read-ahead and prefetching**

## **11.1 Synchronous I/O**

A simplified synchronous read pattern:

```
Request page A
Wait for A
Process A

Request page B
Wait for B
Process B

Request page C
Wait for C
Process C
```

If every read blocks progress, storage latency can accumulate directly along the query's critical path.

## **11.2 Asynchronous I/O**

Asynchronous I/O permits requests to be outstanding while the engine performs other work.

```
Submit reads A, B, C and D

Process previously cached page Z

Read A completes
Process A

Read B completes
Process B

Continue processing and submitting reads
```

Asynchronous does not mean that the query never waits.

It means useful overlap may be possible.

## **11.3 Compare execution timelines**

Read service

CPU processing

## **11.4 SQL Server read-ahead**

SQL Server access methods can issue read-ahead requests for pages expected to be needed by an execution operation.

Observe:

```
SET STATISTICS IO ON;

SELECT SUM(total_amount)
FROM dbo.orders;

SET STATISTICS IO OFF;
```

Illustrative output:

```
Table 'orders'.

Scan count 1,
logical reads 850000,
physical reads 2000,
read-ahead reads 400000.
```

The low demand physical-read count does not mean there was almost no storage-read activity.

The read-ahead count is significant.

Read-ahead can improve throughput while reducing synchronous page-wait exposure.

## **11.5 PostgreSQL 18 asynchronous I/O**

PostgreSQL 18 introduces asynchronous I/O support for applicable operations including sequential scans, bitmap heap scans and vacuum.

Inspect:

```
SELECT
    name,
    setting,
    unit,
    context,
    pending_restart

FROM pg_settings

WHERE name IN (
    'io_method',
    'io_workers',
    'io_max_concurrency',
    'effective_io_concurrency',
    'maintenance_io_concurrency'
);
```

Relevant `io_method` choices include:

| Method   | General behavior                                                               |
| -------- | ------------------------------------------------------------------------------ |
| sync     | Execute I/O synchronously                                                      |
| worker   | Use applicable I/O worker processes                                            |
| io_uring | Use Linux io_uring where the required build and platform support are available |

PostgreSQL's documentation describes the applicable resource controls and supported AIO paths.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



Do not assume every PostgreSQL storage operation automatically uses asynchronous I/O.

Some settings require a restart, and their available values depend on the build and operating system.

## **11.6 InnoDB asynchronous I/O and prefetch**

InnoDB supports background I/O processing and read-ahead mechanisms.

Inspect:

```
SHOW VARIABLES
WHERE Variable_name IN (
    'innodb_use_native_aio',
    'innodb_read_io_threads',
    'innodb_write_io_threads',
    'innodb_read_ahead_threshold',
    'innodb_random_read_ahead',
    'innodb_io_capacity',
    'innodb_io_capacity_max',
    'innodb_flush_method'
);
```

The `innodb_io_capacity` settings influence applicable background I/O behavior.

They are not guaranteed hard limits on every foreground and background storage request.

Use:

```
SHOW ENGINE INNODB STATUS;
```

And examine file I/O and buffer-pool information.

The correct tuning target is sustainable I/O under representative workload conditions, not merely the highest possible number of outstanding requests.

# **12. IOPS, throughput, latency and queue depth**

These four measurements must be understood together.

## **12.1 Definitions**

| Metric      | Meaning                                                                      |
| ----------- | ---------------------------------------------------------------------------- |
| IOPS        | Completed I/O operations per second                                          |
| Throughput  | Bytes transferred per second                                                 |
| Latency     | Time required to complete an I/O request                                     |
| Queue depth | Number of outstanding requests, including applicable service and queued work |

A device capable of high IOPS may deliver a different throughput depending on request size.

## **12.2 IOPS-to-throughput calculation**

Suppose the database performs 20,000 read operations per second with an average request size of 8 KiB.

\\[ 20,000\times8192 =163,840,000\text{ bytes/s} \\]

Approximately:

\\[ 156.25\text{ MiB/s} \\]

Now suppose the same IOPS uses 128 KiB requests:

\\[ 20,000\times131072 =2,621,440,000\text{ bytes/s} \\]

Approximately 2,500 MiB/s.

The IOPS value is unchanged, but throughput is sixteen times higher.

A real device may not sustain the same IOPS when request size increases.

## **12.3 Queue depth and Little's Law**

For a stable I/O workload:

\\[ L=\lambda W \\]

Where:

- \\(L\\) is average outstanding I/O.
- \\(\lambda\\) is completed I/O operations per second.
- \\(W\\) is average I/O residence time in seconds.

Suppose:

```
Average outstanding I/O: 32
Average I/O latency:      1 ms
```

Then:

\\[ \lambda\approx32/0.001=32,000\text{ IOPS} \\]

At 8 KiB per request:

\\[ 32000\times8192/1048576=250\text{ MiB/s} \\]

This is a consistency relationship for the modeled operating point, not a device performance guarantee.

## **12.4 Interactive I/O performance calculator**

### **Storage queue, latency and throughput model**

Average outstanding requests

**32**

Average request latency

**1.0 ms**

Average request size

8 KiB16 KiB64 KiB128 KiB

Implied IOPS

# **32,000**

Implied throughput

# **250.00**

MiB/s

Little's Law model using an entered average outstanding-request count and observed latency. Actual devices impose bandwidth, IOPS, queueing and other limits.

## **12.5 Storage saturation curve**

Increasing outstanding I/O may initially improve throughput.

Eventually, the storage system can reach its sustainable service capacity.

Additional outstanding work then primarily increases latency.

09K18K27K36K148163264128

0 ms2 ms4 ms6 ms148163264128

Constructed saturation curve with average latency calculated consistently from outstanding requests divided by completed IOPS.

Moving from queue depth 32 to 128 increases throughput only slightly, while average latency increases substantially.

For transactional workloads, maximizing queue depth can be counterproductive.

## **12.6 Worked production-style example**

During a 60-second observation interval:

```
Completed reads:       120,000
Bytes read:          12,288,000,000
Accumulated latency:    360,000 ms
```

Calculate IOPS:

\\[ 120000/60=2000 \\]

Average request size:

\\[ 12,288,000,000/120000=102400 \\]

100 KiB per request.

Throughput:

\\[ 12,288,000,000/60/1048576 =195.3125\text{ MiB/s} \\]

Average read latency:

\\[ 360000/120000=3\text{ ms} \\]

Approximate average outstanding reads:

\\[ 2000\times0.003=6 \\]

These measurements are mutually consistent within the simplified steady-state model.

In a real investigation, ensure that the counters cover the same device, operation class and observation interval.

## **12.7 Average latency versus tail latency**

| Storage profile | Average | p95  | p99   |
| --------------- | ------- | ---- | ----- |
| A               | 1 ms    | 2 ms | 4 ms  |
| B               | 1 ms    | 3 ms | 50 ms |

Both profiles have the same average.

But Profile B can cause much worse application tail latency.

If one critical transaction depends on multiple storage operations, an unusually slow operation can dominate the entire request's critical path.

For payment authorization, order processing and financial transactions, p95 and p99 storage and commit latency can be more important than an attractive average.

# **13. Read amplification and write amplification**

Amplification describes how much physical work a system performs relative to the logical work requested by the application.

## **13.1 Read amplification**

Suppose an application needs one 200-byte record.

The database retrieves three uncached 8 KiB index/data pages in a simplified example.

Physical page volume:

\\[ 3\times8192=24,576\text{ bytes} \\]

Read amplification relative to returned user payload:

\\[ 24576/200=122.88 \\]

Approximately 123 times.

However, those pages may contain useful information for future queries and may remain cached.

This is a page-traffic model, not an assertion that every lookup requires three physical reads.

## **13.2 Write amplification layers**

An UPDATE can generate much more storage activity than the number of bytes changed in the logical column.

There are several different amplification boundaries.

| Boundary                 | Example                                       |
| ------------------------ | --------------------------------------------- |
| SQL-level                | Number of rows affected versus rows requested |
| Database-engine level    | Data, index, log and version writes           |
| Host storage level       | Bytes sent to persistent devices              |
| SSD internal level       | NAND writes compared with host writes         |
| Distributed-system level | Replication and additional durable copies     |

Specify the boundary when reporting write amplification.

## **13.3 Numerical write-amplification example**

Suppose 100,000 updates each modify an eight-byte value.

Logical changed payload:

\\[ 100000\times8=800,000\text{ bytes} \\]

Suppose the observed interval contains the following illustrative nonoverlapping host write categories:

| Category                                         | Bytes  |
| ------------------------------------------------ | ------ |
| Data and index file writes                       | 32 MiB |
| Transaction-log writes                           | 12 MiB |
| Version/undo-related writes not already included | 4 MiB  |
| Total                                            | 48 MiB |

Host write amplification relative to changed payload:

\\[ \frac{48\times1048576}{800000} =62.91 \\]

Approximately 63 times.

The value is not necessarily abnormal. Database durability and page-oriented storage inherently introduce physical work beyond logical changed bytes.

It is most useful for comparing the same workload before and after an optimization.

## **13.4 Index maintenance and write amplification**

Consider an orders table with six secondary indexes.

```
UPDATE orders
SET status = 'completed'
WHERE order_id = 1001;
```

If `status` appears in four of those indexes, the engine may need to modify multiple index entries.

A covering index that improves a read workload can therefore worsen a write workload.

The correct engineering decision balances:

```
Read benefit
      versus
Additional storage
Additional log generation
Additional index maintenance
Additional cache pressure
```

A database architect should not evaluate an index solely by its effect on one SELECT execution plan.

# **14. Write-ahead logging fundamentals**

Write-ahead logging is one of the most important principles in transactional database design.

## **14.1 The crash-consistency problem**

Suppose a transaction changes two accounts:

```
Account A: 1,000 → 900
Account B: 2,000 → 2,100
```

If the database writes Account A's modified page to persistent storage and crashes before persisting Account B's page, the database files alone may contain an incomplete transfer.

The storage engine needs enough durable recovery information to determine what should happen after restart.

## **14.2 Two fundamental WAL rules**

A simplified statement of the required ordering:

**Rule 1 — Log before data**

Before a modified data page can be persisted, the recovery information required for that modification must have reached the applicable durable log position.

**Rule 2 — Durable commit**

Under fully durable commit settings, the transaction's required commit-related recovery information must be durable before successful commit is acknowledged.

## **14.3 LSN ordering example**

Suppose a dirty page contains changes through log position 5000.

```
Page LSN:       5000
Durable log:    4500
```

The required recovery information for the page's latest change is not yet durable.

Before persisting the page, the engine must establish the applicable WAL ordering.

After flushing the log:

```
Page LSN:       5000
Durable log:    5200
```

The required log position has been persisted, so this particular ordering requirement is satisfied.

The engine still needs to satisfy its other write and concurrency requirements.

## **14.4 Why data pages do not need to flush at every commit**

A transaction can commit durably while modified data pages remain in RAM.

```
Transaction modifies 100 data pages.

The required transaction log is flushed.

COMMIT succeeds.

The 100 data pages remain dirty in memory.

Background processing writes them later.
```

If the server crashes before those pages are flushed, the recovery log can be used to reconstruct the required changes.

This architecture allows:

- Sequential or otherwise efficient log writes.
- Consolidated data-page writes.
- Deferred dirty-page flushing.
- Reduced commit latency compared with forcing every modified page to storage.

## **14.5 Recovery log versus audit log**

Do not confuse internal recovery logs with application audit records.

| Recovery log                           | Business audit log                                    |
| -------------------------------------- | ----------------------------------------------------- |
| Designed for engine recovery           | Designed for business traceability                    |
| Contains engine-specific operations    | Contains meaningful business events                   |
| May be recycled or truncated           | Retained according to audit policy                    |
| Not generally a stable application API | Designed to be queried and interpreted                |
| Supports rollback and recovery         | Supports compliance, investigation and accountability |

For a banking system, the transaction log is not a replacement for a durable financial ledger or business audit trail.

# **15. SQL Server transaction-log architecture**

SQL Server maintains a transaction log for each database.

## **15.1 Logical architecture**

The log includes information used for applicable transaction modifications, rollback, recovery, allocation changes and other engine operations.

It does not necessarily contain a complete textual copy of every SQL statement.

## **15.2 Log records versus log blocks**

A useful distinction:

| Structure         | Responsibility                                      |
| ----------------- | --------------------------------------------------- |
| Log record        | Describes an applicable recovery-relevant operation |
| Log block         | Groups records for applicable physical log I/O      |
| Virtual Log File  | Internal subdivision of the physical log file       |
| Physical log file | Persistent file containing VLFs                     |

A log record is not an ordinary 8 KiB data page.

Multiple transactions' log records can appear within the same logical stream and physical log block.

## **15.3 Conceptual transaction log**

| LSN | Transaction | Operation           |
| --- | ----------- | ------------------- |
| 100 | T1          | Begin transaction   |
| 110 | T1          | Modify Account A    |
| 120 | T2          | Begin transaction   |
| 130 | T2          | Insert order        |
| 140 | T1          | Modify Account B    |
| 150 | T1          | Commit              |
| 160 | T2          | Modify order status |
| 170 | T2          | Commit              |

The numbers are simplified teaching identifiers.

Actual SQL Server LSNs have an engine-specific structured representation.

The important property is that the log establishes an ordered recovery history.

## **15.4 Log usage diagnostics**

```
SELECT
    total_log_size_in_bytes / 1048576.0
        AS total_log_mib,

    used_log_space_in_bytes / 1048576.0
        AS used_log_mib,

    used_log_space_in_percent,

    log_space_in_bytes_since_last_backup
        / 1048576.0 AS log_since_backup_mib

FROM sys.dm_db_log_space_usage;
```

For a broader view:

```
SELECT
    name,
    recovery_model_desc,
    log_reuse_wait_desc
FROM sys.databases
ORDER BY name;
```

These answer different questions:

```
How large is the physical log?

How much logical log capacity is currently used?

What prevents eligible log space from being reused?
```

## **15.5 Recovery models**

| Model       | General recovery capability                                                                |
| ----------- | ------------------------------------------------------------------------------------------ |
| SIMPLE      | Recovery to available backup endpoints; ordinary transaction-log backups are not supported |
| FULL        | Transaction-log backup chain and supported point-in-time restoration                       |
| BULK_LOGGED | Log backups with special behavior for eligible minimally logged operations                 |

SIMPLE recovery does not mean that transactions are unlogged.

FULL recovery does not mean that every operation necessarily produces the same volume of log records.

Minimally logged operations still generate required recovery information. Their eligibility and restore implications depend on the operation, recovery model and configuration.

# **16. Log Sequence Numbers and Virtual Log Files**

## **16.1 SQL Server LSN representation**

An SQL Server LSN conceptually contains information identifying its position in the logical transaction log, including applicable VLF sequence, log-block position and record position.

An illustrative formatted value:

```
0000002A:00000150:0003
```

Do not treat this like an ordinary decimal byte counter.

Unlike PostgreSQL WAL positions, SQL Server's formatted LSNs should not be directly subtracted as integers to calculate a byte distance.

## **16.2 Why VLFs exist**

SQL Server internally divides physical log files into Virtual Log Files.

VLFs are management subdivisions, not separately created operating-system files.

As transactions generate logging, SQL Server advances through the available logical log.

When earlier VLFs become reusable, the engine can reuse their physical capacity.

### **Virtual Log File reuse lifecycle**

WriteTruncateWrap

Simplified circular log lifecycle. Actual active VLF boundaries and reuse eligibility depend on recovery requirements.

If SQL Server cannot reuse sufficient earlier VLF space, it may need to grow the physical log file.

If growth cannot succeed, the database can encounter transaction-log-full errors.

## **16.3 VLF allocation rules**

The number and size of new VLFs depend on the growth increment, existing log size and SQL Server version.

For SQL Server 2022 and later, small growth events of up to 64 MiB generally create a single VLF. The current-log-size rule and larger growth-size rules also influence allocation.

This differs from older releases that could create more VLFs for the same small growth increment.

Consult the version-specific transaction-log architecture guide before calculating an exact VLF layout.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **16.4 Inspect VLF distribution**

```
SELECT
    file_id,
    vlf_sequence_number,
    vlf_begin_offset,
    vlf_size_mb,
    vlf_active,
    vlf_status,
    vlf_first_lsn,
    vlf_create_lsn

FROM sys.dm_db_log_info(DB_ID())

ORDER BY
    file_id,
    vlf_begin_offset;
```

Summarize:

```
SELECT
    file_id,

    COUNT(*) AS total_vlfs,

    SUM(
        CASE
            WHEN vlf_active = 1
            THEN 1
            ELSE 0
        END
    ) AS active_vlfs,

    MIN(vlf_size_mb) AS min_vlf_mib,
    MAX(vlf_size_mb) AS max_vlf_mib,

    SUM(vlf_size_mb) AS vlf_capacity_mib

FROM sys.dm_db_log_info(DB_ID())

GROUP BY file_id;
```

Excessive numbers of small VLFs can increase applicable startup, restore, recovery and log-management overhead.

A very small number of very large VLFs can also make certain reuse and space-management patterns less convenient.

There is no universal ideal VLF count independent of database size and workload.

## **16.5 Inspect recovery-related log statistics**

```
SELECT
    database_id,
    recovery_model,

    total_vlf_count,
    active_vlf_count,

    total_log_size_mb,
    active_log_size_mb,

    log_truncation_holdup_reason,
    log_backup_time,
    log_since_last_log_backup_mb,

    log_recovery_size_mb,
    recovery_vlf_count

FROM sys.dm_db_log_stats(DB_ID());
```

The log statistics and VLF information functions expose complementary recovery and log-layout measurements.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



# **17. SQL Server log truncation, growth and retention**

## **17.1 Log truncation is not log shrinking**

This distinction is fundamental.

| Operation      | Effect                                                                      |
| -------------- | --------------------------------------------------------------------------- |
| Log truncation | Makes eligible inactive logical log capacity reusable                       |
| Log backup     | Copies applicable transaction-log records to backup storage                 |
| Log growth     | Increases the physical log-file size                                        |
| Log shrink     | Attempts to release eligible physical file capacity to the operating system |

Suppose:

```
Physical log size: 100 GiB
Used log space:     80 GiB
```

After successful truncation:

```
Physical log size: 100 GiB
Used log space:     10 GiB
Reusable capacity: approximately 90 GiB
```

The operating system still sees the 100 GiB file.

The engine can reuse the available space without requiring further file growth.

## **17.2 Recovery model and log reuse**

Under ordinary conditions:

- SIMPLE recovery permits eligible log truncation following checkpoints.
- FULL and BULK_LOGGED recovery generally require appropriate transaction-log backups to support truncation once the log backup chain is established.

Other dependencies can prevent reuse regardless of recovery model.

Inspect the actual reuse-wait reason instead of assuming every large log merely needs a backup.

## **17.3 Common log retention causes**

| log_reuse_wait_desc      | Primary investigation                           |
| ------------------------ | ----------------------------------------------- |
| NOTHING                  | No current reported reuse holdup                |
| LOG_BACKUP               | Transaction-log backup requirements             |
| ACTIVE_TRANSACTION       | Open transaction retaining required log history |
| CHECKPOINT               | Applicable checkpoint progress                  |
| AVAILABILITY_REPLICA     | Availability Group replica dependencies         |
| REPLICATION              | Replication or applicable CDC log consumption   |
| ACTIVE_BACKUP_OR_RESTORE | Backup or restore dependency                    |
| OTHER_TRANSIENT          | Applicable temporary engine conditions          |

Additional reasons exist and can vary by version.

The reuse-wait value represents the engine's reported truncation holdup; it does not necessarily describe every contributing resource problem.

## **17.4 Investigate active transactions**

```
SELECT
    at.transaction_id,
    at.transaction_begin_time,
    at.transaction_type,
    at.transaction_state,

    st.session_id,

    dt.database_id,

    dt.database_transaction_log_bytes_used,
    dt.database_transaction_log_bytes_reserved,

    es.program_name,
    es.status AS session_status

FROM sys.dm_tran_active_transactions at

JOIN sys.dm_tran_database_transactions dt
    ON dt.transaction_id = at.transaction_id

LEFT JOIN sys.dm_tran_session_transactions st
    ON st.transaction_id = at.transaction_id

LEFT JOIN sys.dm_exec_sessions es
    ON es.session_id = st.session_id

WHERE dt.database_id = DB_ID()

ORDER BY at.transaction_begin_time;
```

Also:

```
DBCC OPENTRAN;
```

A transaction's own logged bytes may be much smaller than the total log volume retained because of its presence.

For example, one old transaction can prevent reuse of a long span containing logging from many other transactions.

ADR can change this relationship significantly; we will discuss it in Section 26.

## **17.5 Log capacity calculation**

Suppose:

```
Average log generation rate: 80 MiB/minute
Log-backup interruption:     90 minutes
```

If the entire generated volume must remain retained:

\\[ 80\times90=7200\text{ MiB} \\]

Approximately 7.03 GiB of additional log capacity.

A real capacity plan also needs to accommodate:

- Current active log.
- Large transactions.
- Maintenance bursts.
- Replication and backup interruptions.
- Recovery requirements.
- Operational safety reserve.

### **Transaction-log retention capacity model**

Average generated log

**80 MiB/min**

Modeled retention interruption

**2.0 hours**

Available capacity for additional retained log

**32 GiB**

Additional retained log

# **9.38 GiB**

Capacity remaining

# **22.63 GiB**

Time to exhaust the entered capacity at this constant rate

# **6.83 hours**

Assumes no log reuse during the modeled interruption and constant generation. Excludes growth overhead and other storage consumers.

## **17.6 Log-file growth strategy**

Inspect:

```
SELECT
    name,
    size / 128.0 AS size_mib,

    CASE
        WHEN is_percent_growth = 0
        THEN growth / 128.0
    END AS fixed_growth_mib,

    CASE
        WHEN is_percent_growth = 1
        THEN growth
    END AS growth_percent,

    max_size

FROM sys.database_files

WHERE type_desc = 'LOG';
```

For an appropriately sized laboratory database:

```
ALTER DATABASE StorageLab
MODIFY FILE
(
    NAME = N'StorageLab_log',
    SIZE = 512MB,
    FILEGROWTH = 128MB
);
```

Replace the database and logical file names with actual laboratory values.

The requested size must be compatible with the existing file size and available storage.

General principles:

- Pre-size logs using measured demand.
- Avoid relying on repeated emergency growth.
- Prefer predictable growth increments.
- Preserve sufficient storage headroom.
- Investigate VLF distribution.
- Maintain the required backup and recovery strategy.

SQL Server 2022 supports applicable instant log-file initialization for growth events up to 64 MiB, subject to prerequisites. Larger log growth still requires initialization work. Do not assume that ordinary data-file instant initialization applies universally to the transaction log.

## **17.7 Why multiple log files usually do not improve throughput**

Adding a second transaction-log file is not equivalent to striping transaction-log writes across two independent devices.

SQL Server advances through its logical log using applicable VLFs and files.

A second file can sometimes provide additional emergency capacity, but it is not a general solution to high `WRITELOG` latency.

Investigate actual log-write latency, transaction frequency, log generation and storage configuration first.

# **18. PostgreSQL WAL architecture**

PostgreSQL's Write-Ahead Log, commonly called WAL, is central to crash recovery, physical replication and point-in-time recovery.

Unlike SQL Server, where each database has its own transaction log, PostgreSQL maintains a WAL stream for the database cluster.

## **18.1 PostgreSQL WAL architecture diagram**

Conceptual cluster-wide WAL architecture. Backends and background processes participate in the actual writing and flushing mechanisms.

## **18.2 WAL segments**

PostgreSQL normally uses WAL segment files of 16 MiB.

The segment size can be selected when initializing the database cluster.

Inspect:

```
SHOW wal_segment_size;

SHOW wal_buffers;

SHOW wal_level;
```

WAL segment files have names resembling:

```
0000000100000000000000AF
```

This naming scheme incorporates timeline and log-segment positioning information.

A WAL segment is not the same as a SQL Server VLF:

| SQL Server VLF                           | PostgreSQL WAL segment            |
| ---------------------------------------- | --------------------------------- |
| Subdivision within a physical log file   | Separate segment file             |
| Variable size according to allocation    | Fixed configured segment size     |
| Per-database log architecture            | Cluster-wide WAL architecture     |
| Reused as part of logical log management | Recycled or removed when eligible |

PostgreSQL stores checkpoint information in `pg_control` and uses WAL segment files to establish recovery progress.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **18.3 PostgreSQL LSNs**

PostgreSQL represents WAL positions using the `pg_lsn` data type.

Example:

```
0/16B6C50
```

Inspect the current WAL positions on a primary server:

```
SELECT
    pg_current_wal_insert_lsn()
        AS insert_lsn,

    pg_current_wal_lsn()
        AS write_lsn,

    pg_current_wal_flush_lsn()
        AS flush_lsn;
```

These positions describe different stages of WAL processing.

| Position   | General interpretation                             |
| ---------- | -------------------------------------------------- |
| Insert LSN | WAL generated into the applicable insertion stream |
| Write LSN  | WAL written through the applicable write path      |
| Flush LSN  | WAL flushed according to durability requirements   |

Suppose:

```
Insert LSN: 0/02000000
Flush LSN:  0/01F00000
```

Calculate the distance using the supported function:

```
SELECT pg_wal_lsn_diff(
    '0/02000000'::pg_lsn,
    '0/01F00000'::pg_lsn
) AS wal_distance_bytes;
```

Result:

```
1048576
```

One MiB.

This is a WAL-position distance, not necessarily an exact measurement of outstanding physical storage writes.

## **18.4 WAL resource managers**

PostgreSQL WAL records identify applicable resource managers responsible for replaying different kinds of operations.

Examples include:

| Resource manager | General recovery responsibility             |
| ---------------- | ------------------------------------------- |
| Heap             | Heap tuple changes                          |
| Btree            | B-tree structural and entry changes         |
| Transaction      | Transaction completion information          |
| XLOG             | Applicable WAL and checkpoint operations    |
| MultiXact        | Applicable multiple-transaction information |
| Storage          | Applicable relation storage operations      |

WAL contains engine-specific recovery representations rather than a universal list of executable SQL statements.

Physical WAL replay reproduces applicable physical and transactional effects.

Logical decoding interprets suitable WAL information to expose logical changes under its own requirements.

## **18.5 Inspect WAL generation**

```
SELECT
    wal_records,
    wal_fpi,

    wal_bytes,

    pg_size_pretty(wal_bytes)
        AS generated_wal,

    wal_buffers_full,
    stats_reset

FROM pg_stat_wal;
```

Important distinctions:

```
wal_records:
    Number of generated WAL records.

wal_fpi:
    Number of full-page images generated.

wal_bytes:
    Recorded WAL generation volume.

wal_buffers_full:
    Applicable events involving insufficient
    immediately available WAL buffer space.
```

These are cumulative cluster-level statistics. Compare deltas over comparable observation intervals.

## **18.6 PostgreSQL pg_walinspect**

The `pg_walinspect` extension allows authorized users to investigate low-level WAL records.

In a laboratory:

```
CREATE EXTENSION IF NOT EXISTS pg_walinspect;
```

Using `psql`:

```
SELECT pg_current_wal_insert_lsn() AS start_lsn
\gset
```

Perform a controlled modification:

```
UPDATE lab_pg_tuple
SET amount = amount + 1
WHERE id = 1;
```

Capture the ending position:

```
SELECT pg_current_wal_insert_lsn() AS end_lsn
\gset
```

Inspect the applicable record range:

```
SELECT
    start_lsn,
    end_lsn,
    resource_manager,
    record_type,
    record_length,
    main_data_length,
    fpi_length

FROM pg_get_wal_records_info(
    :'start_lsn'::pg_lsn,
    :'end_lsn'::pg_lsn
)

LIMIT 100;
```

The `\gset` commands and variable substitution are `psql` client features. In another SQL client, capture the positions and supply them explicitly.

The WAL range may include activity from other sessions. The requested records also need to remain available in the instance's WAL storage.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

low-level WAL inspection



## **18.7 Statement-level WAL profiling**

PostgreSQL can expose WAL generation in actual execution plans.

```
BEGIN;

EXPLAIN (
    ANALYZE,
    BUFFERS,
    WAL
)
UPDATE lab_pg_tuple
SET amount = amount + 1
WHERE id = 1;

ROLLBACK;
```

Illustrative output:

```
Update on lab_pg_tuple
  (actual time=0.090..0.091 rows=0 loops=1)

  Buffers: shared hit=8

  WAL:
    records=2
    fpi=1
    bytes=8240

  -> Index Scan using lab_pg_tuple_pkey
       Index Cond: (id = 1)
```

The rollback restores applicable logical data changes, but it does not erase WAL generation or guarantee that every physical side effect disappears.

This is a particularly valuable experiment for learning how updates, indexes and full-page images influence logging.

# **19. PostgreSQL full-page images and WAL retention**

## **19.1 The torn-page problem**

A database page can be larger than the storage system's guaranteed atomic write unit.

For example:

```
PostgreSQL page: 8 KiB
Illustrative storage atomic unit: 4 KiB
```

If the database writes the page and the system crashes after only part of the write becomes durable, the persistent page may contain a mixture of old and new contents.

## **19.2 How full-page images help**

With `full_page_writes` enabled, PostgreSQL ordinarily records a full-page image when a page is first modified in the applicable period following a checkpoint.

This supplies a recoverable page representation if the later physical page write is incomplete.

Simplified example in which all three updates affect the same page. Additional conditions can cause full-page images to be recorded.

The purpose is crash reliability, not simply transaction rollback.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **19.3 Calculate potential full-page-image volume**

Suppose a workload modifies 200,000 distinct heap and index pages for the first time following a checkpoint.

With an 8 KiB block size:

\\[ 200000\times8192 =1,638,400,000\text{ bytes} \\]

Approximately 1.53 GiB of uncompressed raw page-image capacity.

Actual recorded WAL volume can be lower because PostgreSQL can omit applicable unused page regions and compress full-page images.

It can also be higher overall because WAL contains other record types.

This explains why WAL generation may increase significantly immediately after checkpoints.

## **19.4 WAL compression**

Inspect:

```
SHOW wal_compression;

SHOW full_page_writes;
```

WAL compression can reduce the size of applicable full-page images.

It is not general compression of every WAL record.

Consider a hypothetical workload:

| Component         | Uncompressed | With image compression |
| ----------------- | ------------ | ---------------------- |
| Full-page images  | 1,600 MiB    | 480 MiB                |
| Other WAL records | 400 MiB      | 400 MiB                |
| Total             | 2,000 MiB    | 880 MiB                |

Modeled reduction:

\\[ 1-\frac{880}{2000}=56\\% \\]

Compression can reduce storage bandwidth, replication traffic and archive volume, at the cost of additional processing.

The available compression algorithms depend on PostgreSQL configuration and build support.

Do not disable `full_page_writes` as a routine performance optimization.

## **19.5 WAL retention mechanisms**

PostgreSQL may retain WAL because of:

| Mechanism                 | Reason                                                |
| ------------------------- | ----------------------------------------------------- |
| Crash recovery            | WAL needed from the relevant checkpoint redo position |
| WAL archiving             | Segments awaiting successful archival                 |
| Physical replication slot | WAL still required by the consumer                    |
| Logical replication slot  | WAL needed for logical decoding and consumption       |
| wal_keep_size             | Configured minimum retention behavior                 |
| Backup activity           | Applicable backup recovery requirements               |

A large `pg_wal` directory does not necessarily mean checkpoint processing is defective.

## **19.6 max_wal_size is a soft limit**

Inspect:

```
SELECT
    name,
    setting,
    unit

FROM pg_settings

WHERE name IN (
    'max_wal_size',
    'min_wal_size',
    'wal_keep_size',
    'max_slot_wal_keep_size',
    'checkpoint_timeout',
    'checkpoint_completion_target',
    'archive_mode'
);
```

`max_wal_size` influences checkpoint scheduling; it is not an absolute storage limit for `pg_wal`.

The directory can grow beyond it when archiving, replication retention or other conditions require additional WAL.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **19.7 Investigate replication-slot retention**

On a primary server:

```
SELECT
    slot_name,
    slot_type,
    active,

    restart_lsn,
    confirmed_flush_lsn,

    wal_status,
    safe_wal_size,

    CASE
        WHEN restart_lsn IS NOT NULL
        THEN pg_size_pretty(
            pg_wal_lsn_diff(
                pg_current_wal_lsn(),
                restart_lsn
            )
        )
    END AS estimated_retention_distance

FROM pg_replication_slots

ORDER BY
    restart_lsn NULLS LAST;
```

The distance from the current WAL position to `restart_lsn` is useful for assessing potential retention requirements.

It is not necessarily the exact amount of disk space attributable exclusively to that slot.

Multiple slots can require overlapping WAL ranges. Do not simply add every slot's retention distance.

An inactive slot may intentionally preserve recovery or replication capability. Removing it can force consumer reinitialization.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **19.8 Investigate WAL archiving**

```
SELECT
    archived_count,
    last_archived_wal,
    last_archived_time,

    failed_count,
    last_failed_wal,
    last_failed_time,

    stats_reset

FROM pg_stat_archiver;
```

A repeated archive failure can cause increasing WAL retention.

The correction is to restore the archive pipeline, permissions, destination capacity or other responsible dependency.

Manually deleting WAL files is not an acceptable way to resolve this problem.

# **20. InnoDB redo-log architecture**

InnoDB uses redo logging to recover applicable page changes after an unexpected shutdown.

Its redo log is separate from its undo storage and MySQL's server-level binary log.

## **20.1 Three important logging mechanisms**

| Mechanism        | Primary purpose                                                |
| ---------------- | -------------------------------------------------------------- |
| InnoDB redo log  | Physical storage-engine crash recovery                         |
| InnoDB undo log  | Transaction rollback and earlier row-version reconstruction    |
| MySQL binary log | Replication, logical change history and point-in-time recovery |

These mechanisms cooperate, but they are not interchangeable.

## **20.2 InnoDB write architecture**

Conceptual InnoDB data and redo paths. Undo pages are themselves part of the engine's applicable persistent storage and logging architecture.

## **20.3 Modern redo files**

MySQL 8.4 uses the modern InnoDB redo-log architecture.

The redo capacity is controlled by:

```
SHOW VARIABLES
LIKE 'innodb_redo_log_capacity';
```

Inspect the log buffer separately:

```
SHOW VARIABLES
LIKE 'innodb_log_buffer_size';
```

These settings govern different resources.

| Setting                  | Responsibility                          |
| ------------------------ | --------------------------------------- |
| innodb_redo_log_capacity | Applicable persistent redo-log capacity |
| innodb_log_buffer_size   | In-memory redo buffer                   |

Increasing the memory buffer is not equivalent to increasing persistent redo capacity.

The modern redo files are ordinarily maintained under the `#innodb_redo` directory in the applicable location.

Do not use historical `ib_logfile0`/`ib_logfile1` administration procedures without checking the target version.

Inspect active redo files:

```
SELECT
    FILE_NAME,
    START_LSN,
    END_LSN

FROM performance_schema.innodb_redo_log_files

ORDER BY START_LSN;
```

The supported capacity and redo-file management mechanisms are described in the MySQL 8.4 manual.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **20.4 Mini-transactions**

InnoDB internally uses mini-transactions, commonly abbreviated MTRs, to coordinate applicable low-level changes to pages and related structures.

An SQL transaction can contain many mini-transactions.

```
SQL transaction
    |
    ├─ Mini-transaction
    |     Modify index page
    |
    ├─ Mini-transaction
    |     Modify another page
    |
    ├─ Mini-transaction
    |     Modify undo-related structures
    |
    └─ SQL transaction commit
```

An MTR's completion does not mean the user's SQL transaction has committed.

The mini-transaction concept helps the storage engine organize low-level consistency and redo information.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **20.5 Redo LSN positions**

Inspect:

```
SHOW GLOBAL STATUS
WHERE Variable_name IN (
    'Innodb_redo_log_current_lsn',
    'Innodb_redo_log_flushed_to_disk_lsn',
    'Innodb_redo_log_checkpoint_lsn',
    'Innodb_redo_log_capacity_resized',
    'Innodb_redo_log_logical_size',
    'Innodb_redo_log_physical_size'
);
```

The three fundamental positions are:

```
Checkpoint LSN
       |
       | Older changes can be eligible for redo reuse
       |
Flushed-to-disk LSN
       |
       | Applicable generated redo not yet flushed
       |
Current LSN
```

In a normal conceptual ordering:

\\[ LSN\_{\text{checkpoint}} \leq LSN\_{\text{flushed}} \leq LSN\_{\text{current}} \\]

## **20.6 Checkpoint age**

A useful InnoDB storage metric is checkpoint age:

\\[ A=LSN\_{\text{current}}-LSN\_{\text{checkpoint}} \\]

Suppose:

```
Current LSN:    90,000,000,000
Checkpoint LSN: 84,000,000,000
```

Checkpoint age:

\\[ 6,000,000,000\text{ bytes} \\]

Approximately 5.59 GiB of redo-position distance.

Suppose configured redo capacity is 8 GiB.

Modeled capacity utilization:

\\[ \frac{6,000,000,000}{8\times1024^3} \times100 \approx69.85\\% \\]

This ratio is useful for capacity reasoning but does not represent the exact internal usable-space threshold. InnoDB reserves space and applies its own capacity-management mechanisms.

## **20.7 Why insufficient redo capacity can slow writes**

If redo generation consistently advances faster than checkpoint progress, the remaining reusable capacity declines.

```
High modification throughput
             |
Redo generation increases
             |
Checkpoint age increases
             |
Need to flush older dirty pages
             |
More aggressive background I/O
             |
Potential foreground throttling or waiting
```

A larger redo capacity can allow more flexibility in dirty-page flushing.

However, it cannot permanently solve a workload whose sustained write demand exceeds the available storage capacity.

## **20.8 Interactive redo pressure model**

### **InnoDB redo checkpoint-age model**

Modeled redo capacity

**16 GiB**

Existing checkpoint age

**6 GiB**

Redo generation rate

**180 MiB/s**

Checkpoint advance rate

**120 MiB/s**

Modeled capacity occupied

**37.5%**

Net age change

# **+60 MiB/s**

Remaining nominal capacity

# **10 GiB**

Modeled time to nominal capacity boundary

# **2.84 min**

Constant-rate teaching model. Checkpoint advancement is measured as LSN progress, not data-page write bandwidth. Real InnoDB begins managing pressure before nominal capacity is exhausted.

# **21. InnoDB undo logs, MVCC and purge**

Redo answers:

> How can the engine reproduce an applicable change that must survive a crash?

Undo answers:

> How can the engine reverse uncommitted work or reconstruct an earlier visible version?

## **21.1 Undo version chain**

Suppose a record is updated three times.

Conceptual undo chain. Undo records do not necessarily contain complete copies of entire rows.

An older snapshot may need to reconstruct a record that was visible before recent modifications.

This is one reason long-running consistent reads can increase undo retention.

## **21.2 Insert undo versus update undo**

InnoDB distinguishes undo information associated with insertions and updates.

Insert undo supports rolling back applicable insert operations.

Update undo can also be needed after transaction commit to reconstruct earlier row versions for consistent reads.

Consequently, commit does not necessarily make all undo information immediately reusable.

## **21.3 Undo tablespaces**

Inspect:

```
SELECT
    SPACE,
    NAME,
    SPACE_TYPE,
    FILE_SIZE,
    ALLOCATED_SIZE,
    STATE

FROM information_schema.INNODB_TABLESPACES

WHERE SPACE_TYPE = 'Undo';
```

Undo tablespaces provide persistent storage for applicable rollback and versioning structures.

The engine manages their allocation, reuse and applicable truncation mechanisms.

Do not remove undo tablespace files manually.

## **21.4 Purge architecture**

```
Transaction commits
        |
Undo information may remain needed
        |
Older read views eventually finish
        |
Purge determines eligible history
        |
Reclaim obsolete versions and
applicable delete-marked index entries
```

Purge cannot remove information that active visibility requirements still need.

A growing undo history may therefore result from:

| Cause                           | Investigation                          |
| ------------------------------- | -------------------------------------- |
| Old consistent-read transaction | Read view and transaction age          |
| Heavy modification workload     | Undo generation rate                   |
| Purge unable to keep pace       | Purge throughput and resource pressure |
| Long-lived application sessions | Transaction boundary management        |

Inspect:

```
SHOW ENGINE INNODB STATUS;
```

Look for:

```
History list length
```

Also inspect:

```
SELECT
    trx_id,
    trx_state,
    trx_started,
    trx_mysql_thread_id,
    trx_rows_modified,
    trx_query

FROM information_schema.INNODB_TRX

ORDER BY trx_started;
```

History list length is not a direct count of bytes or deleted rows.

Interpret it together with transaction ages, modification rates and undo-tablespace behavior.

## **21.5 Cross-engine version-retention comparison**

| Engine                 | Retained physical state                           | Cleanup mechanism     |
| ---------------------- | ------------------------------------------------- | --------------------- |
| SQL Server without ADR | Applicable traditional row versions               | Version-store cleanup |
| SQL Server with ADR    | Persistent version-store information              | ADR version cleanup   |
| PostgreSQL             | Obsolete heap tuple versions                      | Pruning and vacuum    |
| InnoDB                 | Applicable undo history and delete-marked entries | Purge                 |

The architectural principle is shared:

**Old visibility requirements can prevent storage from being reclaimed, even when the application has finished modifying the original records.**

# **22. Group commit and durability**

Lesson 12 introduced commit-related waiting. Now we will investigate the physical durability mechanism behind it.

## **22.1 The independent-flush problem**

Suppose four transactions finish their modifications at nearly the same time.

Without applicable group commit:

```
Transaction 1 → Flush → Acknowledge
Transaction 2 → Flush → Acknowledge
Transaction 3 → Flush → Acknowledge
Transaction 4 → Flush → Acknowledge
```

If each flush costs four milliseconds and the operations are completely serialized:

\\[ 4\times4=16\text{ ms} \\]

With group commit, the engine may combine durability work.

```
Transaction 1 ─┐
Transaction 2 ─┤
Transaction 3 ─┼─ Combined durable flush
Transaction 4 ─┘
```

A single coordinated flush may satisfy the local log durability requirements of all four transactions.

## **22.2 Group commit architecture**

Group commit does not combine four business transactions into one logical transaction.

Each retains its own transactional identity and commit semantics.

## **22.3 Group commit versus application batching**

| Group commit                              | Application batching                          |
| ----------------------------------------- | --------------------------------------------- |
| Engine coordinates durability operations  | Application changes transaction boundaries    |
| Transactions remain logically independent | Multiple operations may share one transaction |
| Can reduce physical flush frequency       | Can reduce logical commit frequency           |
| Generally preserves independent atomicity | Can change atomicity and rollback behavior    |

Both can improve throughput, but they solve different problems.

## **22.4 Commit throughput calculation**

Suppose an idealized log device completes 500 serialized durable flushes per second.

If every flush satisfies only one commit:

\\[ 500\times1=500\text{ commits/s} \\]

If an average group contains eight commits:

\\[ 500\times8=4000\text{ commits/s} \\]

### **Group commit capacity model**

Independent durable-flush latency

**2.0 ms**

Average commits satisfied per flush

**8**

Modeled flushes/sec

# **500**

Modeled commits/sec

# **4,000**

Serialized-flush teaching model. Actual capacity is also constrained by log bytes, CPU, group formation, storage throughput, locking and replication.

## **22.5 SQL Server durability**

Inspect database configuration:

```
SELECT
    name,
    delayed_durability_desc

FROM sys.databases

WHERE database_id = DB_ID();
```

SQL Server supports delayed durability for applicable transactions under appropriate configuration.

Delayed durability can acknowledge an eligible commit before its required log records are flushed to durable storage.

An unexpected failure can therefore lose transactions that the application believed were committed.

It is a change to durability guarantees, not merely a query-optimization setting.

## **22.6 PostgreSQL durability**

```
SHOW fsync;

SHOW synchronous_commit;

SHOW wal_sync_method;

SHOW full_page_writes;
```

These settings address different mechanisms.

| Setting            | Responsibility                                                        |
| ------------------ | --------------------------------------------------------------------- |
| fsync              | Required synchronization of applicable persistent data                |
| synchronous_commit | When a commit waits for applicable durability or replication progress |
| wal_sync_method    | Method used to establish WAL synchronization                          |
| full_page_writes   | Applicable protection against incomplete data-page writes             |

For example, `synchronous_commit = off` can allow acknowledged transactions to be lost following a crash without intentionally abandoning the engine's ordinary WAL consistency protocol.

By contrast, disabling `fsync` can expose the database to much more serious consistency and corruption risks.

Do not treat these two settings as equivalent.

## **22.7 MySQL InnoDB durability**

```
SELECT
    @@innodb_flush_log_at_trx_commit,
    @@sync_binlog,
    @@log_bin;
```

Important InnoDB settings:

| innodb_flush_log_at_trx_commit | General behavior                                       |
| ------------------------------ | ------------------------------------------------------ |
| 1                              | Required redo write and flush at commit                |
| 2                              | Applicable redo write at commit, periodic flush        |
| 0                              | Applicable redo write and flush performed periodically |

Periodic behavior is not an exact guaranteed one-second failure-loss boundary.

When binary logging is enabled, `sync_binlog` controls applicable binary-log synchronization.

A durable InnoDB configuration must consider both redo and binary-log consistency.

For conventional fully durable transactional behavior, `innodb_flush_log_at_trx_commit = 1` and `sync_binlog = 1` are important settings.

MySQL coordinates InnoDB transaction completion with binary-log processing using its applicable internal commit protocol.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **22.8 Binary-log and redo coordination**

Consider a transaction that must be represented both in InnoDB and in the binary log.

A simplified conceptual sequence:

```
Prepare InnoDB transaction
            |
Write applicable binary-log information
            |
Establish required durability
            |
Complete coordinated transaction commit
```

Actual group-commit stages, synchronization behavior and internal transaction coordination are more detailed.

The purpose is to prevent incompatible outcomes where one log permanently represents a transaction as committed while the other cannot establish a consistent outcome.

This relationship is especially important for replication and point-in-time recovery.

## **22.9 Enterprise durability decision**

For a financial ledger, a payment system or an order-fulfillment platform:

- Preserve the required commit guarantees.
- Measure log-flush latency and its distribution.
- Improve transaction design where atomicity permits.
- Use appropriate storage and group-commit behavior.
- Evaluate synchronous replication requirements.
- Do not silently trade away durability to improve benchmark throughput.

Performance and correctness are both architectural requirements.

# **23. Checkpoint internals**

A checkpoint establishes recovery progress so that a database does not necessarily need to replay its entire historical log after a crash.

It also influences dirty-page management and log reuse.

## **23.1 Dirty-page accumulation**

Suppose a workload changes many data pages.

```
Buffer pool:
    10 million pages

Dirty pages:
    1 million pages
```

Using an 8 KiB page size:

\\[ 1,000,000\times8192 =8,192,000,000\text{ bytes} \\]

Approximately 7.63 GiB of dirty page volume.

These pages need eventual writeback, subject to the engine's recovery and flushing architecture.

## **23.2 Why checkpoints matter**

Without a useful recovery starting point:

```
Start recovery
     |
Scan extensive historical log
     |
Determine relevant modifications
     |
Redo and reconcile transactional state
```

With checkpoint progress:

```
Find appropriate recovery starting position
     |
Replay required log range
     |
Complete applicable transaction recovery
```

The important checkpoint objective is not necessarily to make the entire database clean at one exact instant.

Modern database engines permit concurrent modifications while checkpoint-related work is performed.

## **23.3 Fuzzy checkpoint concept**

The generic fuzzy-checkpoint concept explains why recovery metadata must identify the appropriate redo and transaction state rather than simply saying every page was clean at the same instant.

Exact checkpoint implementations differ across engines.

## **23.4 SQL Server checkpoint mechanisms**

SQL Server supports applicable automatic, indirect, manual and internal checkpoint behavior.

Inspect:

```
SELECT
    name,
    target_recovery_time_in_seconds

FROM sys.databases

WHERE database_id = DB_ID();
```

Indirect checkpoints use a database-level target recovery time to influence applicable dirty-page flushing behavior.

The target is not an unconditional guarantee that every possible crash recovery completes within that time.

A long rollback or unusual recovery dependency can still influence recovery duration.

A manual checkpoint:

```
CHECKPOINT;
```

This can initiate substantial I/O. Use it deliberately in laboratories and appropriate administrative workflows.

## **23.5 PostgreSQL checkpoint behavior**

Inspect:

```
SHOW checkpoint_timeout;

SHOW checkpoint_completion_target;

SHOW max_wal_size;

SHOW min_wal_size;
```

PostgreSQL schedules checkpoints based on applicable elapsed-time and WAL-volume conditions.

`checkpoint_completion_target` helps spread checkpoint-related I/O over an appropriate interval rather than creating an unnecessarily concentrated write burst.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



Inspect PostgreSQL 18:

```
SELECT *
FROM pg_stat_checkpointer;
```

Use cumulative counter deltas for:

```
Timed checkpoints
Requested checkpoints
Checkpoint write time
Checkpoint synchronization time
Buffers written
Applicable recovery restartpoints
```

Column availability differs across major PostgreSQL versions.

## **23.6 InnoDB checkpoints**

InnoDB uses checkpoint progress in conjunction with continuous dirty-page flushing and redo capacity.

Conceptually:

```
Dirty page contains changes
associated with earlier redo positions
              |
Flush applicable dirty page
              |
Earlier recovery history becomes
eligible for checkpoint advancement
              |
Older redo capacity becomes reusable
```

InnoDB does not need to stop every transaction and flush the entire buffer pool for ordinary checkpoint progress.

The flush list and applicable dirty-page metadata help coordinate recovery requirements.

## **23.7 Checkpoint frequency trade-offs**

| More frequent checkpoint pressure             | Less frequent checkpoint pressure                     |
| --------------------------------------------- | ----------------------------------------------------- |
| Smaller potential redo distance               | Larger potential redo distance                        |
| May increase repeated page writes             | Can consolidate more modifications                    |
| PostgreSQL may generate more full-page images | Can reduce repeated full-page-image generation        |
| Less flexibility during write bursts          | More capacity required to retain recovery information |
| Can introduce foreground I/O competition      | Can increase recovery work after a crash              |

The optimal configuration depends on measured workload behavior, storage capacity and recovery objectives.

## **23.8 Dirty-page writeback model**

Suppose:

```
New dirty-page demand: 200 MiB/s
Sustainable flushing:   160 MiB/s
```

Under a simplified nonoverlapping dirty-page model:

\\[ 200-160=40\text{ MiB/s} \\]

Over five minutes:

\\[ 40\times300=12000\text{ MiB} \\]

Approximately 11.72 GiB of modeled additional dirty-page backlog.

Real page modifications can repeatedly affect already-dirty pages, so modification bytes and unique dirty-page demand are not identical.

## **23.9 Checkpoint smoothing example**

Suppose an engine needs to write 30 GiB of applicable dirty pages.

If those writes are concentrated into 30 seconds:

\\[ 30/30=1\text{ GiB/s} \\]

If they can be distributed across 240 seconds:

\\[ 30/240=0.125\text{ GiB/s} \\]

128 MiB/s.

0 MiB/s300 MiB/s600 MiB/s900 MiB/s1.2K MiB/sConcentratedDistributed

The same total write volume can create very different levels of interference with foreground transactions.

Checkpoint scheduling is therefore also a workload-latency issue.

# **24. STEAL, NO-STEAL, FORCE and NO-FORCE**

These four concepts are fundamental to understanding transaction recovery.

They describe two independent storage-management decisions.

## **24.1 STEAL versus NO-STEAL**

**STEAL** permits eligible pages containing uncommitted modifications to be written to persistent storage.

This allows a buffer manager to reclaim resources without waiting for every modifying transaction to commit.

**NO-STEAL** prevents such uncommitted changes from becoming persistent in the relevant data-page representation.

That can simplify certain recovery requirements, but it restricts buffer reuse.

## **24.2 FORCE versus NO-FORCE**

**FORCE** requires applicable modified data pages to be made durable when a transaction commits.

**NO-FORCE** allows a transaction to commit after satisfying the relevant log durability requirements without forcing every modified data page to persistent storage immediately.

## **24.3 Recovery implications**

| Buffer policy | Commit policy | Typical recovery requirement                                                                 |
| ------------- | ------------- | -------------------------------------------------------------------------------------------- |
| NO-STEAL      | FORCE         | Neither ordinary loser-page undo nor ordinary committed-page redo under the simplified model |
| NO-STEAL      | NO-FORCE      | REDO                                                                                         |
| STEAL         | FORCE         | UNDO                                                                                         |
| STEAL         | NO-FORCE      | REDO and a mechanism to resolve uncommitted effects                                          |

This is a classical teaching matrix assuming a simplified page-update architecture.

Actual engines require additional recovery mechanisms for page consistency, metadata, transaction state and other structures.

## **24.4 Visualize the four policies**

**NO-STEAL + FORCE**

Uncommitted pages remain protected; committed pages are persisted.

Simpler recovery, more restrictive runtime behavior.

**NO-STEAL + NO-FORCE**

Uncommitted page effects stay off disk; committed pages can remain dirty.

Committed changes may require redo.

**STEAL + FORCE**

Uncommitted page effects may reach disk; commit forces applicable pages.

Uncommitted changes must be resolved.

**STEAL + NO-FORCE**

Pages can flush before commit or remain dirty after commit.

Flexible execution requires robust recovery.

## **24.5 Why modern databases use flexible writeback**

Imagine a single transaction modifies 100 GiB of data on a server with a 32 GiB effective buffer cache.

A strict NO-STEAL implementation could not simply retain every modified page in the ordinary cache until transaction completion.

It would need additional architectural mechanisms.

Similarly, forcing thousands of randomly distributed modified pages to disk before every commit can create substantial commit latency.

Flexible page writeback, recovery logging and transactional version mechanisms allow modern engines to avoid these restrictions.

SQL Server and InnoDB broadly exhibit STEAL/NO-FORCE-style behavior for applicable ordinary storage operations.

PostgreSQL also allows flexible dirty-page persistence, but its MVCC recovery design does not require the same conventional physical UNDO pass as classical ARIES.

That distinction is essential.

# **25. ARIES recovery architecture**

ARIES stands for Algorithms for Recovery and Isolation Exploiting Semantics.

It is a foundational recovery architecture described in the 1992 work by C. Mohan and colleagues.

Understanding ARIES helps explain many storage-engine concepts, even when a particular database uses a different or extended recovery implementation.

## **25.1 Fundamental ARIES concepts**

| Concept           | Responsibility                                           |
| ----------------- | -------------------------------------------------------- |
| LSN               | Identify a record's location in ordered recovery history |
| pageLSN           | Track applicable recovery progress represented by a page |
| prevLSN           | Link recovery history for a transaction                  |
| Transaction table | Track applicable active transaction state                |
| Dirty page table  | Track pages requiring potential redo                     |
| recLSN            | Earliest relevant recovery record for a dirty page       |
| CLR               | Compensation Log Record representing completed undo work |

These are classical ARIES concepts, not guaranteed names of exposed database fields in SQL Server, PostgreSQL or MySQL.

## **25.2 The three recovery phases**

The important ARIES distinction is that redo can repeat logged history, including applicable loser-transaction actions, before undo resolves incomplete transactions.

It is not simply a replay of committed SQL statements.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dbms.engineering\&sz=32)

DBMS Engineering Group



## **25.3 Complete worked ARIES example**

Initial state:

| Page | Logical value | pageLSN |
| ---- | ------------- | ------- |
| P1   | 100           | 0       |
| P2   | 200           | 0       |
| P3   | 300           | 0       |

Recovery log:

| LSN | Transaction | Operation | Before | After |
| --- | ----------- | --------- | ------ | ----- |
| 10  | T1          | BEGIN     | —      | —     |
| 20  | T1          | UPDATE P1 | 100    | 110   |
| 30  | T2          | BEGIN     | —      | —     |
| 40  | T2          | UPDATE P2 | 200    | 250   |
| 50  | T1          | UPDATE P3 | 300    | 290   |
| 60  | T1          | COMMIT    | —      | —     |
| 70  | T2          | UPDATE P2 | 250    | 260   |

Assume all listed log records are durable.

A crash occurs after LSN 70.

The persistent data files contain:

| Page | Persistent value | pageLSN |
| ---- | ---------------- | ------- |
| P1   | 110              | 20      |
| P2   | 250              | 40      |
| P3   | 300              | 0       |

Notice:

- T1 has committed.
- T1's P3 change has not been persisted.
- T2 has not committed.
- One of T2's changes has already reached persistent storage.

This is a classical STEAL/NO-FORCE recovery problem.

## **25.4 Phase 1 — Analysis**

The transaction state is reconstructed.

| Transaction | State at crash | Last illustrated LSN |
| ----------- | -------------- | -------------------- |
| T1          | Committed      | 60                   |
| T2          | Incomplete     | 70                   |

A conservative dirty-page table could include:

| Page | recLSN |
| ---- | ------ |
| P1   | 20     |
| P2   | 40     |
| P3   | 50     |

The actual persisted state of a page is subsequently checked during applicable redo processing.

The earliest modeled redo starting position is LSN 20.

## **25.5 Phase 2 — Redo**

The engine examines applicable logged changes.

| Log record | Persistent pageLSN | Illustrative action       |
| ---------- | ------------------ | ------------------------- |
| LSN 20, P1 | 20                 | Already represented; skip |
| LSN 40, P2 | 40                 | Already represented; skip |
| LSN 50, P3 | 0                  | Apply required change     |
| LSN 70, P2 | 40                 | Apply required change     |

After the modeled redo phase:

| Page | Value | pageLSN |
| ---- | ----- | ------- |
| P1   | 110   | 20      |
| P2   | 260   | 70      |
| P3   | 290   | 50      |

The state now reflects the applicable logged history, including T2's incomplete work.

## **25.6 Phase 3 — Undo**

T2 is a loser transaction.

Its changes must be resolved in reverse applicable order.

```
Undo LSN 70:
    P2 changes from 260 back to 250.

Undo LSN 40:
    P2 changes from 250 back to 200.
```

Classical ARIES records compensation information for the completed undo operations.

The final logical state becomes:

| Page | Final value |
| ---- | ----------- |
| P1   | 110         |
| P2   | 200         |
| P3   | 290         |

T1's committed effects survive.

T2's uncommitted effects do not survive.

## **25.7 Interactive crash recovery demonstration**

### **Classical ARIES recovery simulator**

CrashAnalysisRedoUndo

**Crash state**

Page P1

# **110**

pageLSN 20

Page P2

# **250**

pageLSN 40

Page P3

# **300**

pageLSN 0

P2 contains an uncommitted change; P3 lacks a committed change.

| Transaction T1 | Committed                        |
| -------------- | -------------------------------- |
| Transaction T2 | Incomplete / requires resolution |

&#x20;Previous

Next phase&#x20;

Teaching simulation of classical ARIES. Compensation LSNs are illustrative and not actual engine-generated values.

## **25.8 Why compensation log records matter**

Recovery itself can experience another crash.

Suppose the recovery process has successfully undone T2's LSN 70, but crashes before undoing LSN 40.

Without adequate recovery bookkeeping, a subsequent restart could incorrectly repeat undo work or fail to determine where rollback should resume.

A CLR records applicable compensation information.

Classical ARIES can redo completed compensation actions and use the associated undo-next information to continue remaining rollback work.

This makes the recovery process restartable.

## **25.9 ARIES versus actual database engines**

| Engine                          | Recovery relationship                                                                 |
| ------------------------------- | ------------------------------------------------------------------------------------- |
| SQL Server traditional recovery | Uses analysis, redo and undo concepts associated with ARIES-style recovery            |
| SQL Server ADR                  | Extends and changes recovery through persistent versioning and logical revert         |
| PostgreSQL                      | Uses WAL redo and transaction visibility; not a conventional ARIES physical-undo pass |
| InnoDB                          | Uses redo replay and undo-based transaction rollback with its own implementation      |

Do not claim that every relational database implements the original ARIES algorithm exactly.

Its concepts provide a foundation, not a universal implementation specification.

# **26. SQL Server crash recovery and Accelerated Database Recovery**

SQL Server traditionally performs database recovery through analysis, redo and undo phases.

Accelerated Database Recovery (ADR), introduced in SQL Server 2019, changes important aspects of this architecture.

## **26.1 Traditional crash recovery**

\#chatgpt-mermaid-\_r_aq0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_aq0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_aq0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_aq0\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_aq0\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_aq0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_aq0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_aq0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_aq0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_aq0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_aq0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_aq0\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_aq0\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_aq0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_aq0\_ p{margin:0;}#chatgpt-mermaid-\_r_aq0\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_aq0\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_aq0\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_aq0\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_aq0\_ .label text,#chatgpt-mermaid-\_r_aq0\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_aq0\_ .node rect,#chatgpt-mermaid-\_r_aq0\_ .node circle,#chatgpt-mermaid-\_r_aq0\_ .node ellipse,#chatgpt-mermaid-\_r_aq0\_ .node polygon,#chatgpt-mermaid-\_r_aq0\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_aq0\_ .rough-node .label text,#chatgpt-mermaid-\_r_aq0\_ .node .label text,#chatgpt-mermaid-\_r_aq0\_ .image-shape .label,#chatgpt-mermaid-\_r_aq0\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_aq0\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_aq0\_ .rough-node .label,#chatgpt-mermaid-\_r_aq0\_ .node .label,#chatgpt-mermaid-\_r_aq0\_ .image-shape .label,#chatgpt-mermaid-\_r_aq0\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_aq0\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_aq0\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_aq0\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_aq0\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_aq0\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_aq0\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_aq0\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_aq0\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_aq0\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_aq0\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_aq0\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_aq0\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_aq0\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_aq0\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_aq0\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_aq0\_ .icon-shape,#chatgpt-mermaid-\_r_aq0\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_aq0\_ .icon-shape p,#chatgpt-mermaid-\_r_aq0\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_aq0\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_aq0\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_aq0\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_aq0\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_aq0\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_aq0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_aq0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_aq0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_aq0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aq0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_aq0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_aq0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_aq0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aq0\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_aq0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_aq0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aq0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_aq0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_aq0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aq0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_aq0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aq0\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_aq0\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_aq0\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_aq0\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_aq0\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_aq0\_ .node rect,#chatgpt-mermaid-\_r_aq0\_ .node circle,#chatgpt-mermaid-\_r_aq0\_ .node ellipse,#chatgpt-mermaid-\_r_aq0\_ .node polygon,#chatgpt-mermaid-\_r_aq0\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_aq0\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_aq0\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_aq0\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_aq0\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_aq0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL Server startsDiscover database and logfilesAnalysis phaseIdentify required recoveryhistoryRedo phaseUndo incompletetransactionsRecovered database

Depending on version, edition and recovery behavior, database availability and background recovery work can overlap in applicable circumstances.

### **Traditional recovery phases**

| Phase    | Responsibility                                    |
| -------- | ------------------------------------------------- |
| Analysis | Determine relevant recovery and transaction state |
| Redo     | Reapply required logged modifications             |
| Undo     | Resolve applicable incomplete transactions        |

The traditional undo phase can be expensive when a transaction has performed a large amount of work before the failure.

## **26.2 The long-running transaction problem**

Suppose a maintenance transaction updates 100 million rows.

```
Transaction starts: 01:00

Updates 100 million rows.

Server crashes: 03:00

Transaction has not committed.
```

Traditional recovery must resolve the incomplete transaction.

The required undo work can be substantial.

The same problem can occur without a crash when an administrator cancels a large modification transaction.

A cancellation that takes milliseconds to request can require a much longer rollback.

## **26.3 Accelerated Database Recovery architecture**

ADR introduces or relies on four important components.

| Component                      | Responsibility                                    |
| ------------------------------ | ------------------------------------------------- |
| Persistent Version Store (PVS) | Retain persistent row-version information         |
| Logical revert                 | Resolve applicable versioned modifications        |
| Secondary log stream (SLOG)    | Track applicable nonversioned recovery operations |
| Cleaner                        | Reclaim eligible obsolete version information     |

Conceptual ADR architecture. ADR still depends on the transaction log and required physical recovery processing.

ADR reduces the dependency of rollback and recovery duration on the amount of versioned work performed by a long-running transaction.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **26.4 Traditional rollback versus ADR**

Suppose a transaction updates millions of rows.

**Traditional recovery**

Cancel transaction

Traverse applicable log history

Reverse modifications

Complete rollback

Rollback duration can grow substantially with transaction work.

**ADR**

Cancel transaction

Resolve transaction visibility

Make prior committed state available

Perform eligible background cleanup

Applicable logical rollback can complete much sooner than physical cleanup.

ADR does not eliminate every recovery or rollback cost.

It changes how applicable transaction effects are resolved and when physical cleanup needs to occur.

## **26.5 Persistent Version Store**

PVS retains applicable row versions in the database's persistent storage.

This introduces important capacity considerations.

```
Frequent updates
       |
More persistent version information
       |
Old snapshots or cleanup delays
       |
Increasing PVS occupancy
       |
Additional storage and maintenance work
```

ADR can trade a difficult foreground rollback problem for additional persistent version-management work.

Monitor the complete workload.

## **26.6 Inspect ADR configuration**

```
SELECT
    name,
    is_accelerated_database_recovery_on,
    recovery_model_desc,
    log_reuse_wait_desc

FROM sys.databases

ORDER BY name;
```

For a disposable laboratory database:

```
ALTER DATABASE StorageLab
SET ACCELERATED_DATABASE_RECOVERY = ON;
```

Availability and defaults differ across SQL Server versions and deployment platforms.

Do not change production ADR configuration without evaluating workload behavior, persistent storage and feature interactions.

## **26.7 Monitor PVS storage**

```
SELECT
    database_id,
    DB_NAME(database_id) AS database_name,

    persistent_version_store_size_kb / 1024.0
        AS pvs_mib

FROM sys.dm_tran_persistent_version_store_stats

ORDER BY persistent_version_store_size_kb DESC;
```

The DMV provides applicable ADR persistent-version-store diagnostics.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **26.8 ADR and log truncation**

Without ADR, a long-running transaction can retain extensive transaction-log history.

With ADR, applicable version-based recovery can reduce that dependency and permit more aggressive log truncation.

However, ADR does not remove unrelated retention requirements.

For example:

```
Missing transaction-log backups
Availability Group replication lag
Replication or CDC consumption delay
```

These can still prevent expected log reuse.

Always inspect `log_reuse_wait_desc` and applicable runtime evidence.

## **26.9 ADR trade-off summary**

| Benefit                                       | Cost or consideration                   |
| --------------------------------------------- | --------------------------------------- |
| Faster applicable transaction rollback        | Persistent version storage              |
| Faster recovery in long-transaction scenarios | Version cleanup work                    |
| Reduced long-transaction log retention        | Other log-retention causes remain       |
| Improved availability                         | Requires workload-specific validation   |
| Supports modern concurrency features          | Version and configuration prerequisites |

# **27. PostgreSQL crash recovery**

PostgreSQL uses a different recovery model from traditional ARIES-style physical undo.

Its architecture combines WAL replay, transaction-status information and MVCC visibility.

## **27.1 Recovery startup**

\#chatgpt-mermaid-\_r_as3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_as3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_as3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_as3\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_as3\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_as3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_as3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_as3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_as3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_as3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_as3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_as3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_as3\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_as3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_as3\_ p{margin:0;}#chatgpt-mermaid-\_r_as3\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_as3\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_as3\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_as3\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_as3\_ .label text,#chatgpt-mermaid-\_r_as3\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_as3\_ .node rect,#chatgpt-mermaid-\_r_as3\_ .node circle,#chatgpt-mermaid-\_r_as3\_ .node ellipse,#chatgpt-mermaid-\_r_as3\_ .node polygon,#chatgpt-mermaid-\_r_as3\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_as3\_ .rough-node .label text,#chatgpt-mermaid-\_r_as3\_ .node .label text,#chatgpt-mermaid-\_r_as3\_ .image-shape .label,#chatgpt-mermaid-\_r_as3\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_as3\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_as3\_ .rough-node .label,#chatgpt-mermaid-\_r_as3\_ .node .label,#chatgpt-mermaid-\_r_as3\_ .image-shape .label,#chatgpt-mermaid-\_r_as3\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_as3\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_as3\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_as3\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_as3\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_as3\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_as3\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_as3\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_as3\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_as3\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_as3\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_as3\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_as3\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_as3\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_as3\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_as3\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_as3\_ .icon-shape,#chatgpt-mermaid-\_r_as3\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_as3\_ .icon-shape p,#chatgpt-mermaid-\_r_as3\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_as3\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_as3\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_as3\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_as3\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_as3\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_as3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_as3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_as3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_as3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_as3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_as3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_as3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_as3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_as3\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_as3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_as3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_as3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_as3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_as3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_as3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_as3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_as3\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_as3\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_as3\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_as3\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_as3\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_as3\_ .node rect,#chatgpt-mermaid-\_r_as3\_ .node circle,#chatgpt-mermaid-\_r_as3\_ .node ellipse,#chatgpt-mermaid-\_r_as3\_ .node polygon,#chatgpt-mermaid-\_r_as3\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_as3\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_as3\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_as3\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_as3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_as3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}PostgreSQL startsInspect pg_controlLocate checkpoint and redopositionRead required WAL recordsReplay applicable physicalchangesEstablish transactionvisibilityComplete recovery andaccept normal workload

PostgreSQL starts redo processing from the relevant checkpoint redo position and replays the required WAL history.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **27.2 Why PostgreSQL does not need conventional physical undo**

Consider an uncommitted transaction that updates a row.

Before:

```
Tuple A
    xmin = T1
    amount = 100
```

After the incomplete update:

```
Tuple A
    xmin = T1
    xmax = T2
    amount = 100

Tuple B
    xmin = T2
    amount = 150
```

Suppose T2 has not committed when the server crashes.

Recovery may reproduce applicable physical changes associated with T2, but the absence of a successful committed transaction state prevents T2's new tuple from becoming an ordinary visible committed result.

The old version remains applicable under PostgreSQL visibility rules.

The obsolete or aborted tuple state can subsequently be reclaimed.

Simplified MVCC recovery example. Real tuple visibility also involves transaction status, tuple flags and snapshot rules.

This is a major architectural difference between PostgreSQL and classical physical undo recovery.

## **27.3 Transaction-status storage**

PostgreSQL maintains applicable transaction-status information through internal structures such as `pg_xact`.

The engine combines transaction status with tuple metadata and visibility rules.

An ordinary SELECT does not decide whether a record is valid simply by examining its physical bytes.

The physical tuple and the transaction visibility state must be interpreted together.

## **27.4 Recovery prefetching**

WAL replay may need to access many data pages.

PostgreSQL supports applicable recovery prefetch mechanisms to initiate reads before replay requires the corresponding blocks.

Inspect:

```
SHOW recovery_prefetch;
```

```
SELECT *
FROM pg_stat_recovery_prefetch;
```

This helps examine applicable recovery-prefetch activity.

Recovery throughput can be constrained by CPU processing, random page reads, WAL decoding and storage latency.

## **27.5 Crash recovery versus point-in-time recovery**

| Crash recovery                                              | Point-in-time recovery                                      |
| ----------------------------------------------------------- | ----------------------------------------------------------- |
| Recover an existing cluster following an unexpected failure | Restore from a suitable base backup and replay archived WAL |
| Uses available local recovery history                       | Can use externally retained WAL history                     |
| Establishes a consistent current recoverable state          | Can stop at an appropriate historical recovery target       |
| Does not undo an arbitrary committed business mistake       | Can support recovery to before an unwanted committed change |

A recovery timeline can be established when applicable archive recovery ends or a standby is promoted.

The PostgreSQL base backup and archived WAL chain must remain complete and compatible.

# **28. InnoDB crash recovery and doublewrite buffer**

## **28.1 InnoDB recovery architecture**

InnoDB crash recovery combines several mechanisms:

\#chatgpt-mermaid-\_r_at1\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_at1\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_at1\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_at1\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_at1\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_at1\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_at1\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_at1\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_at1\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_at1\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_at1\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_at1\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_at1\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_at1\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_at1\_ p{margin:0;}#chatgpt-mermaid-\_r_at1\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_at1\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_at1\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_at1\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_at1\_ .label text,#chatgpt-mermaid-\_r_at1\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_at1\_ .node rect,#chatgpt-mermaid-\_r_at1\_ .node circle,#chatgpt-mermaid-\_r_at1\_ .node ellipse,#chatgpt-mermaid-\_r_at1\_ .node polygon,#chatgpt-mermaid-\_r_at1\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_at1\_ .rough-node .label text,#chatgpt-mermaid-\_r_at1\_ .node .label text,#chatgpt-mermaid-\_r_at1\_ .image-shape .label,#chatgpt-mermaid-\_r_at1\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_at1\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_at1\_ .rough-node .label,#chatgpt-mermaid-\_r_at1\_ .node .label,#chatgpt-mermaid-\_r_at1\_ .image-shape .label,#chatgpt-mermaid-\_r_at1\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_at1\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_at1\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_at1\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_at1\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_at1\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_at1\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_at1\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_at1\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_at1\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_at1\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_at1\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_at1\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_at1\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_at1\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_at1\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_at1\_ .icon-shape,#chatgpt-mermaid-\_r_at1\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_at1\_ .icon-shape p,#chatgpt-mermaid-\_r_at1\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_at1\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_at1\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_at1\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_at1\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_at1\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_at1\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_at1\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_at1\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_at1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_at1\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_at1\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_at1\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_at1\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_at1\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_at1\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_at1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_at1\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_at1\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_at1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_at1\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_at1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_at1\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_at1\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_at1\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_at1\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_at1\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_at1\_ .node rect,#chatgpt-mermaid-\_r_at1\_ .node circle,#chatgpt-mermaid-\_r_at1\_ .node ellipse,#chatgpt-mermaid-\_r_at1\_ .node polygon,#chatgpt-mermaid-\_r_at1\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_at1\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_at1\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_at1\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_at1\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_at1\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}MySQL starts afterunexpected shutdownInspect InnoDB recoverystateIdentify checkpoint andrequired redoRestore applicableincomplete page writesApply required redoResolve incompletetransactions through undoContinue eligible backgroundcleanup

This is a conceptual recovery flow, not a guarantee that every internal task executes in the exact displayed order.

Some recovery and rollback work can continue in the background after the engine reaches an appropriate availability state.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **28.2 Redo and undo responsibilities**

Suppose:

```
T1:
    Committed transaction whose data page is not yet durable.

T2:
    Incomplete transaction whose modified page has reached storage.
```

InnoDB needs:

| Transaction | Recovery requirement                                               |
| ----------- | ------------------------------------------------------------------ |
| T1          | Reproduce required committed modification through redo             |
| T2          | Resolve uncommitted modification using applicable undo information |

Redo records may also reproduce the undo-related structures necessary for transaction recovery.

The recovery system must establish a consistent transactional outcome, not merely replay the last visible page contents.

## **28.3 The doublewrite buffer**

Recall the torn-page problem.

InnoDB uses its doublewrite mechanism to retain recoverable page images before applicable writes reach their final tablespace locations.

The doublewrite mechanism allows InnoDB to recover from applicable incomplete physical page writes using a valid page copy.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **28.4 Doublewrite does not necessarily double latency**

Suppose InnoDB flushes 10,000 uncompressed 16 KiB pages.

Final tablespace payload:

\\[ 10000\times16384=163,840,000\text{ bytes} \\]

156.25 MiB.

If every page also requires a full-sized doublewrite copy, the simplified combined page-write payload is:

\\[ 156.25\times2=312.5\text{ MiB} \\]

However, the doublewrite path can consolidate writes into efficient batches.

Twice the page payload does not necessarily mean twice the elapsed time or twice the number of storage synchronization operations.

## **28.5 Inspect doublewrite settings**

```
SHOW VARIABLES LIKE 'innodb_doublewrite%';
```

```
SHOW GLOBAL STATUS LIKE 'Innodb_dblwr%';
```

MySQL 8.4 supports several applicable doublewrite modes, including detection-and-recovery behavior and a detection-only mode.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



Detection-only protection is not equivalent to retaining complete recoverable page copies.

Do not disable doublewrite protection as a general-purpose optimization.

## **28.6 PostgreSQL full-page images versus InnoDB doublewrite**

| Characteristic                  | PostgreSQL full-page images                         | InnoDB doublewrite                           |
| ------------------------------- | --------------------------------------------------- | -------------------------------------------- |
| Recoverable page representation | Stored in WAL                                       | Stored through doublewrite mechanism         |
| Common trigger                  | First applicable page modification after checkpoint | Applicable dirty-page flushing               |
| Additional resource use         | WAL generation and replication/archive traffic      | Additional page-write activity               |
| Main objective                  | Protect recovery from incomplete page writes        | Protect recovery from incomplete page writes |

Both address related storage reliability problems through different architectures.

## **28.7 Forced recovery is not normal recovery**

MySQL provides `innodb_force_recovery` for exceptional situations involving severely damaged instances.

It can suppress normal recovery mechanisms and, at higher settings, introduce serious consistency risks.

Its purpose is emergency salvage under carefully controlled procedures, not routine performance tuning.

Never use forced recovery as a shortcut around ordinary crash recovery or a long rollback.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



# **29. Storage-engine corruption and protection**

Durability does not mean corruption is impossible.

Database recovery assumes the relevant storage and infrastructure components satisfy their persistence and ordering guarantees.

## **29.1 Important protection mechanisms**

| Mechanism         | Primary responsibility                              |
| ----------------- | --------------------------------------------------- |
| WAL / redo        | Reproduce required changes                          |
| Undo / versioning | Resolve incomplete work and visibility              |
| Page checksum     | Detect applicable page corruption                   |
| Full-page image   | Recover applicable incomplete page writes           |
| Doublewrite       | Recover applicable incomplete page writes           |
| ECC memory        | Reduce applicable memory corruption risk            |
| Backups           | Restore data following loss or corruption           |
| Replication       | Improve availability and maintain additional copies |

No single mechanism provides protection against every failure mode.

## **29.2 SQL Server integrity diagnostics**

Inspect page-verification configuration:

```
SELECT
    name,
    page_verify_option_desc

FROM sys.databases;
```

For a disposable database:

```
DBCC CHECKDB (N'StorageLab')
WITH NO_INFOMSGS, ALL_ERRORMSGS;
```

`DBCC CHECKDB` examines applicable physical and logical database consistency.

It can be resource-intensive on large databases.

For production systems, plan integrity checks according to maintenance capacity, database size and availability requirements.

Do not use data-loss repair options as a routine response to corruption. Preserve evidence and evaluate restoration from known-good backups first.

## **29.3 PostgreSQL integrity diagnostics**

```
SHOW data_checksums;
```

Authorized laboratory extension:

```
CREATE EXTENSION IF NOT EXISTS amcheck;
```

Check an ordinary B-tree index:

```
SELECT bt_index_check(
    'lab_pg_tuple_pkey'::regclass
);
```

PostgreSQL also provides the `pg_checksums` administrative program for applicable offline cluster checks and checksum management.

The `amcheck` facilities inspect supported logical relation and index consistency. They are complementary to physical page checksums.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



## **29.4 MySQL integrity diagnostics**

```
SHOW VARIABLES LIKE 'innodb_checksum_algorithm';
```

For a disposable table:

```
CHECK TABLE lab_innodb_orders;
```

Also inspect:

```
SHOW ENGINE INNODB STATUS;
```

Review the MySQL error log for reported page corruption and recovery problems.

Do not assume a successful table check provides complete proof that every possible physical and logical failure mode is absent.

## **29.5 Crash recovery is not disaster recovery**

| Failure                                                | Is ordinary crash recovery sufficient?     |
| ------------------------------------------------------ | ------------------------------------------ |
| Unexpected process termination                         | Often                                      |
| Power failure with correct storage durability behavior | Often                                      |
| Incomplete data-page write                             | Applicable engine protection may handle it |
| Complete loss of database storage                      | No                                         |
| Accidental committed DELETE                            | No                                         |
| Ransomware or malicious modification                   | No                                         |
| Corruption affecting required data and recovery copies | Not necessarily                            |
| Entire data-center loss                                | No                                         |

This is why enterprise database architecture must include tested backups, recovery procedures, replication policies and explicit RPO/RTO objectives.

# **30. Cross-engine storage diagnostics**

We now have the internal architecture needed to interpret actual storage evidence.

## **30.1 SQL Server storage I/O**

```
SELECT
    DB_NAME(v.database_id) AS database_name,
    f.name AS logical_file_name,
    f.type_desc,

    v.num_of_reads,
    v.num_of_writes,

    v.num_of_bytes_read / 1048576.0
        AS read_mib,

    v.num_of_bytes_written / 1048576.0
        AS written_mib,

    v.io_stall_read_ms * 1.0
        / NULLIF(v.num_of_reads, 0)
        AS avg_read_ms,

    v.io_stall_write_ms * 1.0
        / NULLIF(v.num_of_writes, 0)
        AS avg_write_ms

FROM sys.dm_io_virtual_file_stats(NULL, NULL) v

JOIN sys.master_files f
    ON f.database_id = v.database_id
   AND f.file_id = v.file_id

ORDER BY v.io_stall_read_ms
       + v.io_stall_write_ms DESC;
```

This distinguishes data-file and log-file activity.

Use interval deltas rather than lifetime averages when investigating a current incident.

### **SQL Server interval sampling script**

```
SELECT
    database_id,
    file_id,
    num_of_reads,
    num_of_writes,
    num_of_bytes_read,
    num_of_bytes_written,
    io_stall_read_ms,
    io_stall_write_ms

INTO #io_before

FROM sys.dm_io_virtual_file_stats(NULL, NULL);

DECLARE @started DATETIME2 = SYSDATETIME();

WAITFOR DELAY '00:00:10';

DECLARE @seconds DECIMAL(18,3) =
    DATEDIFF_BIG(
        MILLISECOND,
        @started,
        SYSDATETIME()
    ) / 1000.0;

WITH delta AS
(
    SELECT
        v.database_id,
        v.file_id,

        v.num_of_reads
            - b.num_of_reads AS reads,

        v.num_of_writes
            - b.num_of_writes AS writes,

        v.num_of_bytes_read
            - b.num_of_bytes_read AS bytes_read,

        v.num_of_bytes_written
            - b.num_of_bytes_written AS bytes_written,

        v.io_stall_read_ms
            - b.io_stall_read_ms AS read_stall_ms,

        v.io_stall_write_ms
            - b.io_stall_write_ms AS write_stall_ms

    FROM sys.dm_io_virtual_file_stats(NULL, NULL) v

    JOIN #io_before b
        ON b.database_id = v.database_id
       AND b.file_id = v.file_id
)
SELECT
    DB_NAME(d.database_id) AS database_name,
    f.name,
    f.type_desc,

    d.reads / NULLIF(@seconds, 0)
        AS read_iops,

    d.writes / NULLIF(@seconds, 0)
        AS write_iops,

    d.bytes_read / 1048576.0
        / NULLIF(@seconds, 0)
        AS read_mib_per_second,

    d.bytes_written / 1048576.0
        / NULLIF(@seconds, 0)
        AS write_mib_per_second,

    d.read_stall_ms * 1.0
        / NULLIF(d.reads, 0)
        AS avg_read_ms,

    d.write_stall_ms * 1.0
        / NULLIF(d.writes, 0)
        AS avg_write_ms

FROM delta d

JOIN sys.master_files f
    ON f.database_id = d.database_id
   AND f.file_id = d.file_id

WHERE d.reads >= 0
  AND d.writes >= 0
  AND d.bytes_read >= 0
  AND d.bytes_written >= 0
  AND d.read_stall_ms >= 0
  AND d.write_stall_ms >= 0

ORDER BY d.read_stall_ms
       + d.write_stall_ms DESC;

DROP TABLE #io_before;
```

This is a simple observation-window sampler.

It assumes the relevant database files and counters remain comparable throughout the interval. Restarts, file recreation and other lifecycle changes can invalidate the baseline.

## **30.2 SQL Server storage monitoring matrix**

| Evidence                    | Diagnostic interface                       |
| --------------------------- | ------------------------------------------ |
| File I/O volume and latency | sys.dm_io_virtual_file_stats               |
| Statement logical reads     | STATISTICS IO                              |
| Runtime page waits          | sys.dm_os_wait_stats                       |
| Page structure              | sys.dm_db_page_info                        |
| Page density                | sys.dm_db_index_physical_stats             |
| Index modification activity | sys.dm_db_index_operational_stats          |
| Log utilization             | sys.dm_db_log_space_usage                  |
| VLF layout                  | sys.dm_db_log_info                         |
| Log recovery distance       | sys.dm_db_log_stats                        |
| Log retention               | sys.databases                              |
| Persistent versions         | sys.dm_tran_persistent_version_store_stats |

## **30.3 PostgreSQL 18 I/O statistics**

```
SELECT
    backend_type,
    object,
    context,

    reads,
    read_bytes,
    read_time,

    writes,
    write_bytes,
    write_time,

    hits,
    evictions,

    fsyncs,
    fsync_time

FROM pg_stat_io

ORDER BY
    read_bytes DESC NULLS LAST;
```

PostgreSQL 18 exposes applicable byte-level I/O statistics, including WAL-related accounting.

The view is aggregated by backend type, I/O object and context. It is not a direct per-query or per-device trace.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



Inspect timing configuration:

```
SHOW track_io_timing;

SHOW track_wal_io_timing;
```

Calculate WAL synchronization latency:

```
SELECT
    SUM(fsyncs) AS wal_sync_operations,

    SUM(fsync_time)
        / NULLIF(SUM(fsyncs), 0)
        AS avg_wal_sync_ms

FROM pg_stat_io

WHERE object = 'wal';
```

A zero timing value may reflect disabled timing collection rather than genuinely zero I/O latency.

## **30.4 PostgreSQL statement-level storage analysis**

```
SELECT
    queryid,
    calls,

    total_exec_time,

    shared_blks_hit,
    shared_blks_read,
    shared_blks_dirtied,
    shared_blks_written,

    temp_blks_read,
    temp_blks_written,

    wal_records,
    wal_fpi,

    pg_size_pretty(wal_bytes)
        AS generated_wal,

    query

FROM pg_stat_statements

ORDER BY wal_bytes DESC

LIMIT 30;
```

This requires the extension to be configured.

`shared_blks_written` does not represent every future background write caused by the statement's modifications.

The query may dirty many pages that are later flushed by another backend or background process.

## **30.5 MySQL Performance Schema file I/O**

```
SELECT
    FILE_NAME,
    EVENT_NAME,

    COUNT_READ,
    COUNT_WRITE,

    SUM_NUMBER_OF_BYTES_READ
        / 1048576.0 AS read_mib,

    SUM_NUMBER_OF_BYTES_WRITE
        / 1048576.0 AS write_mib,

    SUM_TIMER_READ
        / NULLIF(COUNT_READ, 0)
        / 1000000000.0 AS avg_read_ms,

    SUM_TIMER_WRITE
        / NULLIF(COUNT_WRITE, 0)
        / 1000000000.0 AS avg_write_ms

FROM performance_schema
    .file_summary_by_instance

ORDER BY SUM_TIMER_WAIT DESC

LIMIT 30;
```

Performance Schema timer values use normalized picosecond units.

Observe relevant instrumentation coverage and use interval differences.

## **30.6 MySQL InnoDB storage counters**

```
SHOW GLOBAL STATUS
WHERE Variable_name IN (
    'Innodb_data_reads',
    'Innodb_data_writes',
    'Innodb_data_read',
    'Innodb_data_written',

    'Innodb_buffer_pool_reads',
    'Innodb_buffer_pool_read_requests',
    'Innodb_buffer_pool_pages_dirty',
    'Innodb_buffer_pool_wait_free',

    'Innodb_os_log_written',
    'Innodb_log_waits',

    'Innodb_dblwr_writes',
    'Innodb_dblwr_pages_written'
);
```

Do not add all these counters together as though they measure mutually exclusive I/O categories.

Some measure operations, some measure bytes, some describe buffer state, and some account for overlapping activity.

## **30.7 Cross-engine operating system diagnostics**

On Linux:

```
iostat -xz 1
```

```
vmstat 1
```

```
pidstat -d 1
```

```
df -h
```

Investigate:

| Metric                  | Meaning                                   |
| ----------------------- | ----------------------------------------- |
| Read/write IOPS         | Completed storage operations              |
| Read/write throughput   | Transferred bytes                         |
| await                   | Average observed request duration         |
| aqu-sz                  | Applicable average outstanding queue size |
| %util                   | Device activity accounting                |
| Available disk capacity | Remaining filesystem allocation space     |

A modern multiqueue SSD can require more nuanced saturation interpretation than a simple `%util = 100%` rule.

On cloud systems, also inspect provisioned IOPS, bandwidth quotas, burst-credit behavior and storage-volume throttling.

## **30.8 Interactive storage incident worksheet**

### **Storage performance interval analyzer**

Enter counter differences from the same file, device or comparable measurement scope.

Observation seconds

Completed I/O operations

Transferred bytes

Accumulated I/O latency (ms)

IOPS

# **2,000**

Throughput

# **195.31 MiB/s**

Average request size

# **100.00 KiB**

Average request latency

# **3.000 ms**

Approximate average outstanding I/O

# **6.00**

&#x20;Copy measurements as CSVThe outstanding-I/O calculation assumes accumulated request latency represents comparable service and queue residence intervals. Boundary effects and counter semantics can limit accuracy.

# **31. Before-and-after storage optimizations**

The following scenarios combine physical architecture with execution-plan analysis.

All numerical performance results are illustrative.

## **31.1 Scenario A — eliminate repeated random lookups**

Original:

```
SELECT
    order_id,
    total_amount
FROM orders
WHERE user_id = 1001
  AND status = 'completed';
```

Existing index:

```
CREATE INDEX ix_orders_user
ON orders(user_id);
```

Suppose this user has 100,000 orders but only 1,000 completed orders.

Before:

```
Index Seek / Index Scan
    Candidate rows: 100,000
          |
Repeated base-row retrieval
          |
Filter status = completed
          |
Return 1,000 rows
```

Candidate SQL Server and PostgreSQL index:

```
CREATE INDEX ix_orders_user_status
ON orders(user_id, status)
INCLUDE (order_id, total_amount);
```

For SQL Server, explicitly including `order_id` may be unnecessary when it is already the clustered key.

MySQL:

```
CREATE INDEX ix_orders_user_status
ON orders(user_id, status, total_amount);
```

Assuming `order_id` is the InnoDB primary key, it is already available through applicable secondary-index representation.

Potential after-plan:

```
Targeted covering index access
              |
Return 1,000 rows
```

| Metric                             | Before   | After                         |
| ---------------------------------- | -------- | ----------------------------- |
| Candidate rows                     | 100,000  | 1,000                         |
| Base-row lookup requirement        | High     | Eliminated or greatly reduced |
| Illustrative logical page accesses | 300,000  | 15                            |
| Illustrative elapsed               | 1,200 ms | 10 ms                         |

The primary improvement comes from eliminating unnecessary access.

A storage upgrade would not remove the 99,000 unnecessary candidate rows.

## **31.2 Scenario B — increase page density**

Suppose an index has:

```
Leaf pages: 2 million
Page size: 8 KiB
Average density: 55%
```

Original leaf-page volume:

\\[ 2M\times8192\approx15.26\text{ GiB} \\]

If the same useful payload can be represented at 90% density:

\\[ 2M\times\frac{55}{90} \approx1,222,222\text{ pages} \\]

Modeled new leaf volume:

\\[ 1,222,222\times8192\approx9.32\text{ GiB} \\]

### **Modeled leaf-page footprint**

55% density

**15.26 GiB**

90% density

**9.32 GiB**

Approximately 39% fewer modeled leaf pages, assuming unchanged useful payload and record representation.

Potential benefits include:

- Fewer page reads for large scans.
- Improved cache residency.
- Lower storage footprint.

However, a rebuild consumes CPU, I/O, temporary space and recovery-log capacity.

The benefits must justify those costs.

## **31.3 Scenario C — PostgreSQL HOT optimization**

Original:

```
CREATE TABLE lab_hot_before
(
    id BIGINT PRIMARY KEY,
    balance NUMERIC(14,2)
)
WITH (fillfactor = 100);
```

Alternative:

```
CREATE TABLE lab_hot_after
(
    id BIGINT PRIMARY KEY,
    balance NUMERIC(14,2)
)
WITH (fillfactor = 80);
```

Assume balance is not indexed and there is no indexed expression depending on it.

Update workload:

```
UPDATE lab_hot_after
SET balance = balance + 1
WHERE id BETWEEN 1 AND 100000;
```

Illustrative comparison:

| Measurement                | Fill factor 100 | Fill factor 80 |
| -------------------------- | --------------- | -------------- |
| Initial heap size          | 20 MiB          | 25 MiB         |
| Updates                    | 100,000         | 100,000        |
| HOT updates                | 5,000           | 70,000         |
| New ordinary index entries | More            | Fewer          |
| WAL generation             | 80 MiB          | 35 MiB         |

The alternative reserves more initial heap capacity but can reduce subsequent update amplification.

The HOT improvement is not guaranteed. Actual results depend on tuple size, page space, update distribution and visibility cleanup.

## **31.4 Scenario D — reduce unnecessary index maintenance**

Suppose an order table has six secondary indexes, including three that have overlapping keys and payload.

A modification workload performs:

```
50,000 updates/minute
Four secondary indexes affected per update
```

Modeled index modifications:

\\[ 50000\times4=200000 \\]

If careful workload analysis demonstrates that two of the affected indexes are redundant and can safely be removed:

\\[ 50000\times2=100000 \\]

A 50% reduction in the modeled affected secondary-index modifications.

This is not necessarily a 50% reduction in total physical writes because base-table updates, page flushing and logging still occur.

Before removing an index, verify:

| Requirement            | Validation                                                  |
| ---------------------- | ----------------------------------------------------------- |
| Constraint enforcement | Does it support uniqueness or another requirement?          |
| Read workload          | Do important query plans depend on it?                      |
| Historical usage       | Is the observation interval representative?                 |
| Write savings          | Does the removal reduce measured logging or maintenance?    |
| Rollback plan          | Can the index be restored within acceptable time and space? |

## **31.5 Scenario E — checkpoint and WAL pressure**

Suppose a PostgreSQL bulk-loading workload produces:

```
Generated WAL: 500 MiB/min
Requested checkpoints: frequent
Storage latency spikes: during checkpoints
```

Potential investigation:

```
SELECT *
FROM pg_stat_checkpointer;
```

```
SELECT
    wal_records,
    wal_fpi,
    wal_bytes
FROM pg_stat_wal;
```

Evaluate whether `max_wal_size` and checkpoint scheduling provide sufficient capacity for the measured workload.

A controlled alternative may reduce unnecessary checkpoint frequency and repeated full-page-image generation.

| Metric                      | Illustrative before | Illustrative after |
| --------------------------- | ------------------- | ------------------ |
| Checkpoints/hour            | 30                  | 8                  |
| WAL generated/hour          | 30 GiB              | 20 GiB             |
| Storage p99 latency         | 25 ms               | 8 ms               |
| Potential recovery distance | Smaller             | Larger             |

The optimization introduces a recovery-distance and storage-capacity trade-off.

Validate the recovery objective before implementing it.

## **31.6 Scenario F — InnoDB redo capacity pressure**

Suppose:

```
Redo capacity: 4 GiB
Checkpoint age: approaching applicable capacity limits
Foreground write throughput: unstable
Dirty-page flushing: highly aggressive
```

A larger redo capacity may absorb temporary write bursts and permit more flexible page flushing.

But if sustained redo generation and modification demand exceed available storage throughput, increasing capacity only postpones the pressure.

Measure both:

```
Redo generation rate
Checkpoint LSN advance rate
```

Then determine whether the workload suffers from insufficient burst capacity or an underlying sustained throughput imbalance.

## **31.7 Scenario G — transaction-log capacity and backup interruption**

SQL Server database:

```
Log-file size: 64 GiB
Used logical log: 60 GiB
Log reuse wait: LOG_BACKUP
Log generation: 200 MiB/min
```

Remaining nominal capacity:

\\[ 64-60=4\text{ GiB} \\]

Modeled time to consume the remaining capacity without reuse or growth:

\\[ 4096/200=20.48\text{ minutes} \\]

The immediate objective is to restore the appropriate transaction-log backup process and protect available capacity.

Adding another log file or shrinking the existing log does not correct the missing backup pipeline.

## **31.8 Scenario H — optimize commit frequency without reducing durability**

Suppose an ingestion pipeline writes independent staging records.

| Measurement                        | One record/transaction | 100 records/transaction |
| ---------------------------------- | ---------------------- | ----------------------- |
| Records                            | 100,000                | 100,000                 |
| Logical commits                    | 100,000                | 1,000                   |
| Modeled independent flush cost     | 2 ms                   | 2 ms                    |
| Modeled serialized flush component | 200 s                  | 2 s                     |

The amount of row data is unchanged.

The transaction-boundary overhead can be substantially reduced.

Actual results depend on group commit and engine behavior. Larger transaction batches must also satisfy application atomicity, recovery and retry requirements.

# **32. Complete six-table anchor-query storage investigation**

We now integrate physical storage, runtime resources and the optimizer concepts developed in Lessons 01–13.

## **32.1 Established database**

| Table       | Logical rows | Important physical access           |
| ----------- | ------------ | ----------------------------------- |
| users       | 5M           | User filters and primary-key access |
| orders      | 50M          | User, status and date filtering     |
| order_items | 150M         | Order/product relationships         |
| products    | 500K         | Product and category access         |
| reviews     | 20M          | Product-based review access         |
| categories  | 5K           | Category lookup and grouping        |

## **32.2 Original query**

PostgreSQL syntax:

```
SELECT
    c.category_id,
    c.name AS category_name,

    COUNT(DISTINCT o.user_id)
        AS unique_buyers,

    SUM(oi.quantity * oi.unit_price)
        AS total_revenue,

    AVG(r.rating)
        AS avg_rating,

    COUNT(DISTINCT oi.product_id)
        AS products_sold

FROM orders o

JOIN users u
    ON u.user_id = o.user_id

JOIN order_items oi
    ON oi.order_id = o.order_id

JOIN products p
    ON p.product_id = oi.product_id

JOIN categories c
    ON c.category_id = p.category_id

JOIN reviews r
    ON r.product_id = oi.product_id

WHERE o.status = 'completed'
  AND o.created_at >=
      TIMESTAMP '2026-09-06 00:00:00'
  AND u.country_code IN ('SG', 'MY')
  AND u.tier IN ('premium', 'enterprise')
  AND p.is_published = TRUE

GROUP BY
    c.category_id,
    c.name

HAVING AVG(r.rating) > 4.0

ORDER BY
    total_revenue DESC,
    c.category_id

LIMIT 5;
```

For SQL Server, adapt to `TOP (5)`, the applicable Boolean representation and an explicit decimal AVG input if ratings are integers.

The fixed date supports reproducible laboratory comparisons.

## **32.3 Logical data versus physical storage footprint**

Suppose the six tables have the following illustrative useful physical record widths.

| Table       | Rows | Modeled bytes/record | Raw payload |
| ----------- | ---- | -------------------- | ----------- |
| users       | 5M   | 160                  | 800 MB      |
| orders      | 50M  | 120                  | 6 GB        |
| order_items | 150M | 64                   | 9.6 GB      |
| products    | 500K | 200                  | 100 MB      |
| reviews     | 20M  | 96                   | 1.92 GB     |
| categories  | 5K   | 120                  | 0.6 MB      |
| Total       | —    | —                    | 18.42 GB    |

Approximately 17.16 GiB of modeled raw payload.

If effective page occupancy is 80%:

\\[ 17.16/0.80\approx21.45\text{ GiB} \\]

This excludes additional indexes, upper B-tree levels, allocation structures, obsolete versions, large-value storage and recovery logs.

A logical schema's row count is not enough to determine its physical capacity requirements.

## **32.4 Original query row flow**

| Stage                | Estimated rows | Actual rows |
| -------------------- | -------------- | ----------- |
| Eligible users       | 300            | 150,000     |
| Eligible orders      | 1,200          | 600,000     |
| Eligible order items | 3,600          | 1,800,000   |
| Review-expanded join | 36,000         | 72,000,000  |
| Category groups      | 500            | 3,500       |
| HAVING output        | 150            | 1,240       |
| Final result         | 5              | 5           |

The query returns five rows but processes up to 72 million records at an intermediate stage.

## **32.5 Storage-engine workload behind the plan**

```
Eligible users access
         |
Repeated orders access
         |
Repeated order_items access
         |
Product and category access
         |
Repeated reviews index traversal
         |
72 million joined records
         |
Sort / DISTINCT / Aggregate processing
         |
Potential temporary storage
         |
Top five categories
```

A problematic physical plan can combine:

- Random index access.
- Repeated traversal of cached pages.
- Base-row retrieval.
- Buffer-cache misses.
- Large temporary reads and writes.
- Excessive CPU processing.
- Memory and worker occupancy.

## **32.6 Distinguish logical reads from physical I/O**

Suppose SQL Server reports:

```
Logical page accesses: 18,000,000
Physical demand reads:    400,000
Read-ahead reads:         900,000
```

Logical page-access equivalent:

\\[ 18M\times8192=147,456,000,000\text{ bytes} \\]

Approximately 137.33 GiB.

Demand-read page volume:

\\[ 400000\times8192\approx3.05\text{ GiB} \\]

Read-ahead page volume:

\\[ 900000\times8192\approx6.87\text{ GiB} \\]

These counters describe different page-access activities.

They do not establish that 137.33 GiB was transferred from persistent storage.

Use file and operating system counters for observed physical I/O.

## **32.7 PostgreSQL plan example**

```
Sort
  Sort Method: top-N heapsort

  -> GroupAggregate
       -> Sort
            Sort Method: external merge
            Disk: 6710886kB

            -> Nested Loop
                 -> Eligible sales subtree
                 -> Index Scan on reviews
                      loops=1800000
```

Additional illustrative counters:

```
Shared hit: 12,000,000 blocks
Shared read:  800,000 blocks

Temp read:    1,572,864 blocks
Temp written: 1,572,864 blocks
```

Temporary read volume:

\\[ 1,572,864\times8192=12\text{ GiB} \\]

Temporary write volume:

\\[ 1,572,864\times8192=12\text{ GiB} \\]

Total modeled temporary block traffic:

\\[ 24\text{ GiB} \\]

The displayed `Disk` figure describes the Sort's applicable disk footprint, not necessarily its accumulated read/write traffic.

## **32.8 MySQL plan example**

```
-> Limit: 5
    -> Sort: total_revenue DESC
        -> Filter: avg_rating > 4
            -> Table scan on <temporary>
                -> Aggregate using temporary table
                    -> Nested loop inner join
                        -> Eligible sales subtree
                        -> Index lookup on reviews
```

Investigate:

```
ROWS_EXAMINED
SORT_MERGE_PASSES
CREATED_TMP_DISK_TABLES
InnoDB buffer-pool misses
File I/O summaries
Actual iterator execution counts
```

A SELECT query can generate substantial temporary writes without generating transaction-log activity equivalent to a permanent-table UPDATE.

Temporary storage, internal recovery logging and permanent data modifications must be accounted for separately.

## **32.9 Factorize review multiplicity**

As established in our earlier lessons, the review join inflates revenue and expands intermediate row counts.

We can preserve the original mathematical structure while avoiding explicit generation of every item-review pair.

```
WITH review_stats AS
(
    SELECT
        product_id,

        COUNT(*) AS review_count,

        COUNT(rating) AS rating_count,

        SUM(
            CAST(rating AS DECIMAL(20,6))
        ) AS rating_sum

    FROM reviews

    GROUP BY product_id
)
SELECT
    c.category_id,
    c.name AS category_name,

    COUNT(DISTINCT o.user_id)
        AS unique_buyers,

    SUM(
        oi.quantity
        * oi.unit_price
        * rs.review_count
    ) AS total_revenue,

    SUM(rs.rating_sum)
        / NULLIF(SUM(rs.rating_count), 0)
        AS avg_rating,

    COUNT(DISTINCT oi.product_id)
        AS products_sold

FROM orders o

JOIN users u
    ON u.user_id = o.user_id

JOIN order_items oi
    ON oi.order_id = o.order_id

JOIN products p
    ON p.product_id = oi.product_id

JOIN categories c
    ON c.category_id = p.category_id

JOIN review_stats rs
    ON rs.product_id = oi.product_id

WHERE o.status = 'completed'
  AND o.created_at >=
      TIMESTAMP '2026-09-06 00:00:00'
  AND u.country_code IN ('SG', 'MY')
  AND u.tier IN ('premium', 'enterprise')
  AND p.is_published = TRUE

GROUP BY
    c.category_id,
    c.name

HAVING
    SUM(rs.rating_sum)
        / NULLIF(SUM(rs.rating_count), 0) > 4.0

ORDER BY
    total_revenue DESC,
    c.category_id

LIMIT 5;
```

This factorization retains the original review-count-weighted revenue and sales-item-weighted rating calculation under appropriate numeric and NULL-handling assumptions.

It does not correct the business error in the original revenue metric.

Validate decimal precision, overflow behavior and mathematical equivalence in the target engine.

## **32.10 Physical data movement reduction**

### **Downstream intermediate processing**

Original review join

**72M rows**

Review summary join

**1.8M rows**

Original payload at 96 bytes/row

# **6.44 GiB**

Alternative at 112 bytes/row

# **192.26 MiB**

Modeled downstream payload reduction of approximately 34.29×. The review-summary construction requires its own processing and storage access.

This can remove substantial downstream sorting, deduplication and temporary I/O requirements.

## **32.11 Combined illustrative optimization**

| Metric                       | Before  | After   |
| ---------------------------- | ------- | ------- |
| Downstream intermediate rows | 72M     | 1.8M    |
| Logical page accesses        | 18M     | 1.2M    |
| Physical read volume         | 9.9 GiB | 2.5 GiB |
| Temporary I/O                | 48 GiB  | 0.3 GiB |
| CPU                          | 420 s   | 18 s    |
| Elapsed                      | 180 s   | 6 s     |

### **Original resource usage normalized to 100%**

Intermediate records

**2.50%**

Logical page accesses

**6.67%**

Physical read volume

**25.25%**

Temporary I/O

**0.63%**

CPU

**4.29%**

Elapsed

**3.33%**

Constructed combined optimization scenario, not measured execution results.

The most important outcome is not merely that the query becomes faster.

It performs less work at every applicable resource layer:

```
Less relational expansion
        ↓
Less CPU and memory processing
        ↓
Less temporary storage activity
        ↓
Less interference with transactional I/O
        ↓
Lower worker and resource occupancy
        ↓
Better workload stability
```

## **32.12 Business-corrected query architecture**

For a genuine revenue report, aggregate sales revenue independently of review count.

\#chatgpt-mermaid-\_r_b7n\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b7n\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b7n\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b7n\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_b7n\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b7n\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b7n\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b7n\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b7n\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b7n\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b7n\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b7n\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_b7n\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_b7n\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b7n\_ p{margin:0;}#chatgpt-mermaid-\_r_b7n\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b7n\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b7n\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b7n\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b7n\_ .label text,#chatgpt-mermaid-\_r_b7n\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b7n\_ .node rect,#chatgpt-mermaid-\_r_b7n\_ .node circle,#chatgpt-mermaid-\_r_b7n\_ .node ellipse,#chatgpt-mermaid-\_r_b7n\_ .node polygon,#chatgpt-mermaid-\_r_b7n\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_b7n\_ .rough-node .label text,#chatgpt-mermaid-\_r_b7n\_ .node .label text,#chatgpt-mermaid-\_r_b7n\_ .image-shape .label,#chatgpt-mermaid-\_r_b7n\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b7n\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b7n\_ .rough-node .label,#chatgpt-mermaid-\_r_b7n\_ .node .label,#chatgpt-mermaid-\_r_b7n\_ .image-shape .label,#chatgpt-mermaid-\_r_b7n\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b7n\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b7n\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_b7n\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_b7n\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_b7n\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_b7n\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_b7n\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_b7n\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_b7n\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_b7n\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b7n\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b7n\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b7n\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b7n\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b7n\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b7n\_ .icon-shape,#chatgpt-mermaid-\_r_b7n\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_b7n\_ .icon-shape p,#chatgpt-mermaid-\_r_b7n\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_b7n\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b7n\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_b7n\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b7n\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b7n\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_b7n\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b7n\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b7n\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b7n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b7n\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b7n\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b7n\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b7n\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b7n\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_b7n\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b7n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b7n\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b7n\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b7n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b7n\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b7n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b7n\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_b7n\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_b7n\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b7n\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b7n\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_b7n\_ .node rect,#chatgpt-mermaid-\_r_b7n\_ .node circle,#chatgpt-mermaid-\_r_b7n\_ .node ellipse,#chatgpt-mermaid-\_r_b7n\_ .node polygon,#chatgpt-mermaid-\_r_b7n\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b7n\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b7n\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b7n\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b7n\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_b7n\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Eligible sales itemsRevenue by categoryDistinct buyers by categoryDistinct sold products bycategoryEligible review populationAgreed rating metricCombine categorysummariesFilter and return top five

The appropriate average-rating definition must be explicitly established.

A review-weighted average, product-weighted average and sales-weighted average are different business metrics.

Correctness comes before performance comparison.

# **33. Practical laboratories**

These laboratories are designed to reproduce storage-engine behavior without requiring a production-size database.

Use disposable environments, appropriate permissions and sufficient storage headroom. No laboratory requires disabling ordinary durability protections.

## **33.1 Common storage laboratory dataset**

```
CREATE TABLE lab_storage_orders
(
    order_id BIGINT NOT NULL PRIMARY KEY,
    user_id INT NOT NULL,
    status VARCHAR(20) NOT NULL,
    amount DECIMAL(14,2) NOT NULL,
    created_at DATE NOT NULL,
    payload VARCHAR(200) NOT NULL
);
```

The main dataset contains 100,000 records.

You can increase it to one million records once you have verified resource capacity.

### **SQL Server generator**

```
;WITH digits AS
(
    SELECT n
    FROM (VALUES
        (0),(1),(2),(3),(4),
        (5),(6),(7),(8),(9)
    ) AS d(n)
),
numbers AS
(
    SELECT
        ROW_NUMBER() OVER
        (
            ORDER BY (SELECT NULL)
        ) AS n

    FROM digits a
    CROSS JOIN digits b
    CROSS JOIN digits c
    CROSS JOIN digits d
    CROSS JOIN digits e
)
INSERT INTO dbo.lab_storage_orders
SELECT
    n,
    1 + n % 10000,

    CASE
        WHEN n % 10 < 7
        THEN 'completed'
        ELSE 'pending'
    END,

    (n % 10000) / 10.0,

    DATEADD(
        DAY,
        CAST(n % 730 AS INT),
        CAST('2025-01-01' AS DATE)
    ),

    REPLICATE(
        CONVERT(
            VARCHAR(32),
            HASHBYTES('MD5', CONVERT(VARCHAR(20), n)),
            2
        ),
        6
    ) + 'abcdefgh'

FROM numbers;

UPDATE STATISTICS dbo.lab_storage_orders
WITH FULLSCAN;
```

### **PostgreSQL generator**

```
INSERT INTO lab_storage_orders
SELECT
    n,
    1 + n % 10000,

    CASE
        WHEN n % 10 < 7
        THEN 'completed'
        ELSE 'pending'
    END,

    (n % 10000) / 10.0,

    DATE '2025-01-01' + (n % 730),

    REPEAT(MD5(n::text), 6)
        || 'abcdefgh'

FROM generate_series(1, 100000) AS g(n);

ANALYZE lab_storage_orders;
```

### **MySQL generator**

```
INSERT INTO lab_storage_orders

WITH digits AS
(
    SELECT 0 AS n UNION ALL
    SELECT 1 UNION ALL
    SELECT 2 UNION ALL
    SELECT 3 UNION ALL
    SELECT 4 UNION ALL
    SELECT 5 UNION ALL
    SELECT 6 UNION ALL
    SELECT 7 UNION ALL
    SELECT 8 UNION ALL
    SELECT 9
),
numbers AS
(
    SELECT
        1 + a.n
          + 10 * b.n
          + 100 * c.n
          + 1000 * d.n
          + 10000 * e.n AS n

    FROM digits a
    CROSS JOIN digits b
    CROSS JOIN digits c
    CROSS JOIN digits d
    CROSS JOIN digits e
)
SELECT
    n,
    1 + MOD(n, 10000),

    CASE
        WHEN MOD(n, 10) < 7
        THEN 'completed'
        ELSE 'pending'
    END,

    MOD(n, 10000) / 10.0,

    DATE_ADD(
        '2025-01-01',
        INTERVAL (MOD(n, 730)) DAY
    ),

    CONCAT(
        REPEAT(MD5(CAST(n AS CHAR)), 6),
        'abcdefgh'
    )

FROM numbers;

ANALYZE TABLE lab_storage_orders;
```

MD5 is used here only to generate deterministic teaching data.

The repeated text is compressible, so logical payload width should not be mistaken for measured physical storage size.

### **Verify expected results**

```
SELECT
    COUNT(*) AS total_rows,
    COUNT(DISTINCT user_id) AS distinct_users,
    SUM(amount) AS total_amount

FROM lab_storage_orders;
```

| Measurement      | Expected       |
| ---------------- | -------------- |
| Rows             | 100,000        |
| Distinct users   | 10,000         |
| Orders per user  | 10             |
| Completed orders | 70,000         |
| Pending orders   | 30,000         |
| Total amount     | 49,995,000.00  |
| Payload length   | 200 characters |

The distributions are intentionally correlated.

## **Laboratory 01 — Physical database-file inventory**

**Objective:** Understand where the database physically stores its data.

SQL Server:

```
SELECT
    file_id,
    name,
    type_desc,
    physical_name,
    size * 8.0 / 1024 AS size_mib

FROM sys.database_files;
```

PostgreSQL:

```
SELECT
    pg_relation_filepath('lab_storage_orders'),
    pg_size_pretty(
        pg_total_relation_size('lab_storage_orders')
    );
```

MySQL:

```
SELECT
    NAME,
    PAGE_SIZE,
    FILE_SIZE,
    ALLOCATED_SIZE

FROM information_schema.INNODB_TABLESPACES

WHERE NAME = CONCAT(
    DATABASE(),
    '/lab_storage_orders'
);
```

Record the table size and associated index/storage structures.

**Expected learning outcome:** database files, relation segments and tablespaces are different physical representations of logical database objects.

## **Laboratory 02 — Compare row widths and page capacity**

SQL Server:

```
SELECT
    page_count,
    record_count,
    avg_record_size_in_bytes,
    avg_page_space_used_in_percent

FROM sys.dm_db_index_physical_stats
(
    DB_ID(),
    OBJECT_ID('dbo.lab_storage_orders'),
    1,
    NULL,
    'DETAILED'
)

WHERE index_level = 0;
```

PostgreSQL:

```
SELECT
    AVG(pg_column_size(t)) AS avg_row_value_size

FROM lab_storage_orders t;
```

MySQL:

```
SELECT
    TABLE_ROWS,
    AVG_ROW_LENGTH,
    DATA_LENGTH,
    INDEX_LENGTH

FROM information_schema.TABLES

WHERE TABLE_SCHEMA = DATABASE()
  AND TABLE_NAME = 'lab_storage_orders';
```

Compare your measurements against the page-capacity model from Section 3.

The engine measurements have different accounting scopes; they are not expected to match exactly.

## **Laboratory 03 — PostgreSQL inspect a physical heap page**

```
CREATE EXTENSION IF NOT EXISTS pageinspect;
```

```
SELECT *
FROM page_header(
    get_raw_page('lab_storage_orders', 0)
);
```

```
SELECT
    lp,
    lp_off,
    lp_len,
    t_xmin,
    t_xmax,
    t_ctid,
    t_hoff

FROM heap_page_items(
    get_raw_page('lab_storage_orders', 0)
);
```

Identify the page header, item offsets, tuple lengths and transaction metadata.

Do not modify raw page contents.

## **Laboratory 04 — PostgreSQL tuple versioning**

```
CREATE TABLE lab_tuple_versions
(
    id INT PRIMARY KEY,
    amount NUMERIC(12,2)
)
WITH (fillfactor = 80);
```

```
INSERT INTO lab_tuple_versions
VALUES (1, 100);
```

```
SELECT ctid, xmin, xmax, *
FROM lab_tuple_versions;
```

Execute separate committed updates:

```
UPDATE lab_tuple_versions
SET amount = 150
WHERE id = 1;
```

```
UPDATE lab_tuple_versions
SET amount = 200
WHERE id = 1;
```

Inspect visible and physical records:

```
SELECT ctid, xmin, xmax, *
FROM lab_tuple_versions;
```

```
SELECT
    lp,
    t_xmin,
    t_xmax,
    t_ctid,
    t_infomask

FROM heap_page_items(
    get_raw_page('lab_tuple_versions', 0)
);
```

Pruning may already have removed or transformed some earlier tuple representations.

That is part of the intended storage lifecycle.

## **Laboratory 05 — SQL Server heap forwarded records**

```
CREATE TABLE dbo.lab_forwarded
(
    id INT NOT NULL,
    payload VARCHAR(4000) NOT NULL
);
```

Insert compact records:

```
INSERT INTO dbo.lab_forwarded
SELECT TOP (10000)
    CAST(order_id AS INT),
    REPLICATE('X', 50)

FROM dbo.lab_storage_orders

ORDER BY order_id;
```

Create a nonclustered index:

```
CREATE UNIQUE INDEX ix_lab_forwarded_id
ON dbo.lab_forwarded(id);
```

Enlarge a subset of existing records:

```
UPDATE dbo.lab_forwarded
SET payload = REPLICATE('Y', 3000)
WHERE id % 10 = 0;
```

Inspect:

```
SELECT
    page_count,
    record_count,
    forwarded_record_count

FROM sys.dm_db_index_physical_stats
(
    DB_ID(),
    OBJECT_ID('dbo.lab_forwarded'),
    0,
    NULL,
    'DETAILED'
);
```

Compare the access plan and logical reads of:

```
SELECT payload
FROM dbo.lab_forwarded
WHERE id = 100;
```

The experiment may produce forwarded records depending on actual free space and storage layout.

## **Laboratory 06 — InnoDB primary-key width amplification**

Create two tables:

```
CREATE TABLE lab_narrow_pk
(
    id BIGINT NOT NULL PRIMARY KEY,
    user_id INT NOT NULL,
    amount DECIMAL(14,2) NOT NULL,

    INDEX ix_user(user_id),
    INDEX ix_amount(amount)
)
ENGINE = InnoDB;
```

```
CREATE TABLE lab_wide_pk
(
    id BINARY(16) NOT NULL PRIMARY KEY,
    user_id INT NOT NULL,
    amount DECIMAL(14,2) NOT NULL,

    INDEX ix_user(user_id),
    INDEX ix_amount(amount)
)
ENGINE = InnoDB;
```

Populate:

```
INSERT INTO lab_narrow_pk
SELECT
    order_id,
    user_id,
    amount
FROM lab_storage_orders
ORDER BY order_id;
```

```
INSERT INTO lab_wide_pk
SELECT
    UNHEX(LPAD(HEX(order_id), 32, '0')),
    user_id,
    amount
FROM lab_storage_orders
ORDER BY order_id;
```

Using a fixed-width ordered binary representation helps isolate key width rather than changing both width and insertion randomness.

Refresh statistics:

```
ANALYZE TABLE lab_narrow_pk, lab_wide_pk;
```

Compare:

```
SELECT
    table_name,
    index_name,
    stat_name,
    stat_value

FROM mysql.innodb_index_stats

WHERE database_name = DATABASE()
  AND table_name IN (
      'lab_narrow_pk',
      'lab_wide_pk'
  )
  AND stat_name IN (
      'size',
      'n_leaf_pages'
  );
```

Expected learning outcome: wider clustered keys can increase secondary-index storage.

## **Laboratory 07 — SQL Server sequential versus random key insertion**

Create two comparable clustered tables:

```
CREATE TABLE dbo.lab_guid_sequential
(
    id UNIQUEIDENTIFIER NOT NULL
        DEFAULT NEWSEQUENTIALID(),

    payload VARCHAR(100) NOT NULL,

    CONSTRAINT PK_lab_guid_sequential
        PRIMARY KEY CLUSTERED(id)
);
```

```
CREATE TABLE dbo.lab_guid_random
(
    id UNIQUEIDENTIFIER NOT NULL
        DEFAULT NEWID(),

    payload VARCHAR(100) NOT NULL,

    CONSTRAINT PK_lab_guid_random
        PRIMARY KEY CLUSTERED(id)
);
```

Populate each:

```
INSERT INTO dbo.lab_guid_sequential(payload)
SELECT TOP (50000)
    REPLICATE('X', 100)
FROM dbo.lab_storage_orders;
```

```
INSERT INTO dbo.lab_guid_random(payload)
SELECT TOP (50000)
    REPLICATE('X', 100)
FROM dbo.lab_storage_orders;
```

Compare fragmentation, page density and page counts using `sys.dm_db_index_physical_stats`.

The experiment holds key width constant while changing key-generation behavior.

Bulk insertion and optimizer-selected sorting can influence observed fragmentation. For a sustained-insertion experiment, add comparable controlled batches after the initial population.

## **Laboratory 08 — Fill factor and page-density comparison**

Use the random-GUID laboratory index.

```
ALTER INDEX PK_lab_guid_random
ON dbo.lab_guid_random

REBUILD WITH
(
    FILLFACTOR = 80
);
```

Capture its physical statistics.

Insert an additional controlled batch of random keys.

Capture physical statistics and index operational counters again.

Compare with a separate identically populated table rebuilt at fill factor 100.

Record:

| Metric                      | FF 80 | FF 100 |
| --------------------------- | ----- | ------ |
| Initial page count          |       |        |
| Initial page density        |       |        |
| Subsequent leaf allocations |       |        |
| Final page density          |       |        |
| Insert duration             |       |        |
| Log-generation evidence     |       |        |

A lower fill factor is beneficial only if subsequent workload behavior justifies its additional storage footprint.

## **Laboratory 09 — PostgreSQL HOT update comparison**

```
CREATE TABLE lab_hot_100
(
    id INT PRIMARY KEY,
    balance NUMERIC(12,2)
)
WITH (fillfactor = 100);
```

```
CREATE TABLE lab_hot_80
(
    id INT PRIMARY KEY,
    balance NUMERIC(12,2)
)
WITH (fillfactor = 80);
```

```
INSERT INTO lab_hot_100
SELECT n, 100
FROM generate_series(1, 10000) AS g(n);
```

```
INSERT INTO lab_hot_80
SELECT n, 100
FROM generate_series(1, 10000) AS g(n);
```

Run equivalent update workloads:

```
UPDATE lab_hot_100
SET balance = balance + 1;
```

```
UPDATE lab_hot_80
SET balance = balance + 1;
```

Inspect statistics after allowing applicable statistics reporting to update:

```
SELECT
    relname,
    n_tup_upd,
    n_tup_hot_upd,

    pg_size_pretty(
        pg_total_relation_size(relid)
    ) AS total_size

FROM pg_stat_user_tables

WHERE relname IN (
    'lab_hot_100',
    'lab_hot_80'
);
```

Repeat with several separately committed update cycles.

Compare HOT ratios and storage growth.

## **Laboratory 10 — Random lookup versus scan**

Create:

```
CREATE INDEX ix_lab_storage_user
ON lab_storage_orders(user_id);
```

Execute:

```
SELECT
    SUM(amount)
FROM lab_storage_orders
WHERE user_id BETWEEN 1 AND 100;
```

Compare with:

```
SELECT
    SUM(amount)
FROM lab_storage_orders
WHERE user_id BETWEEN 1 AND 9000;
```

Use the appropriate actual-plan interface:

SQL Server:

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
```

PostgreSQL:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT SUM(amount)
FROM lab_storage_orders
WHERE user_id BETWEEN 1 AND 9000;
```

MySQL:

```
EXPLAIN ANALYZE
SELECT SUM(amount)
FROM lab_storage_orders
WHERE user_id BETWEEN 1 AND 9000;
```

The optimizer may choose different access paths depending on selectivity, coverage and costing.

Do not assume that the index must be selected in both cases.

## **Laboratory 11 — Read-ahead and cache behavior**

Run twice:

```
SELECT SUM(amount)
FROM lab_storage_orders;
```

Capture applicable:

| SQL Server       | PostgreSQL         | MySQL                 |
| ---------------- | ------------------ | --------------------- |
| Physical reads   | Shared read blocks | Buffer-pool reads     |
| Read-ahead reads | I/O statistics     | Read-ahead counters   |
| Logical reads    | Shared hit blocks  | Logical read requests |

The dataset may already be cached following creation.

Do not flush shared production caches to force an experiment.

## **Laboratory 12 — SQL Server transaction-log generation**

Use a separate disposable table:

```
SELECT
    order_id,
    amount

INTO dbo.lab_log_updates

FROM dbo.lab_storage_orders;
```

Begin a transaction:

```
BEGIN TRANSACTION;

UPDATE dbo.lab_log_updates
SET amount = amount + 1
WHERE order_id <= 10000;
```

In the same connection, inspect:

```
SELECT
    dt.database_transaction_log_bytes_used,
    dt.database_transaction_log_bytes_reserved

FROM sys.dm_tran_database_transactions dt

JOIN sys.dm_tran_session_transactions st
    ON st.transaction_id = dt.transaction_id

WHERE st.session_id = @@SPID
  AND dt.database_id = DB_ID();
```

Cleanup:

```
ROLLBACK;
```

Observe that rollback restores the logical values but may itself require additional logging.

The transaction-log usage does not simply become zero because the data values were restored.

## **Laboratory 13 — SQL Server VLF inspection**

```
SELECT
    vlf_sequence_number,
    vlf_begin_offset,
    vlf_size_mb,
    vlf_active,
    vlf_status

FROM sys.dm_db_log_info(DB_ID())

ORDER BY vlf_begin_offset;
```

In an isolated database with sufficient disk space, deliberately grow the log by one planned increment using `ALTER DATABASE ... MODIFY FILE`.

Then repeat the inventory.

Record:

```
Original physical log size
Original VLF count
Growth increment
New physical log size
New VLF count
New VLF sizes
```

Compare the observed results with the allocation rules for your SQL Server version.

Do not intentionally exhaust the transaction log.

## **Laboratory 14 — SQL Server log truncation versus physical size**

Use a dedicated SIMPLE recovery laboratory database.

Capture:

```
SELECT *
FROM sys.dm_db_log_space_usage;
```

Create and commit a controlled modification workload.

Then:

```
CHECKPOINT;
```

Capture log utilization and physical file size again.

The logical used space may decrease while the physical file remains unchanged.

This demonstrates log reuse without file shrink.

## **Laboratory 15 — PostgreSQL statement WAL generation**

```
BEGIN;

EXPLAIN (
    ANALYZE,
    BUFFERS,
    WAL
)
UPDATE lab_storage_orders
SET amount = amount + 1
WHERE order_id <= 1000;

ROLLBACK;
```

Record:

```
Actual modified-row population
Shared blocks dirtied
WAL records
Full-page images
WAL bytes
Elapsed time
```

Repeat using an alternative index configuration on a disposable copy of the table.

Compare the effects of maintaining indexed versus nonindexed columns.

## **Laboratory 16 — PostgreSQL checkpoint and full-page images**

Use a small dedicated table:

```
CREATE TABLE lab_fpi
(
    id INT PRIMARY KEY,
    amount INT
)
WITH (fillfactor = 80);
```

```
INSERT INTO lab_fpi
SELECT n, 100
FROM generate_series(1, 10000) AS g(n);
```

In an authorized isolated cluster:

```
CHECKPOINT;
```

Run:

```
EXPLAIN (ANALYZE, BUFFERS, WAL)
UPDATE lab_fpi
SET amount = amount + 1
WHERE id <= 1000;
```

Immediately repeat the UPDATE.

Compare the full-page-image counts and WAL bytes.

Run another checkpoint and repeat once more.

The first applicable modification of previously checkpointed pages may require additional full-page-image logging.

Avoid forcing frequent checkpoints on a production cluster.

## **Laboratory 17 — PostgreSQL inspect WAL records**

Install `pg_walinspect` in a disposable environment.

```
CREATE EXTENSION IF NOT EXISTS pg_walinspect;
```

Capture a starting LSN, perform a small committed UPDATE and capture an ending LSN.

Supply those positions to:

```
SELECT
    resource_manager,
    record_type,

    COUNT(*) AS records,

    SUM(record_length) AS record_bytes,

    SUM(fpi_length) AS image_bytes

FROM pg_get_wal_records_info(
    'START_LSN'::pg_lsn,
    'END_LSN'::pg_lsn
)

GROUP BY
    resource_manager,
    record_type;
```

Replace `START_LSN` and `END_LSN` with the actual recorded positions.

Identify heap, transaction and any applicable B-tree operations.

The range can contain unrelated concurrent WAL records.

## **Laboratory 18 — InnoDB redo generation**

Capture:

```
SHOW GLOBAL STATUS
WHERE Variable_name IN (
    'Innodb_redo_log_current_lsn',
    'Innodb_redo_log_flushed_to_disk_lsn',
    'Innodb_redo_log_checkpoint_lsn'
);
```

Execute:

```
START TRANSACTION;

UPDATE lab_storage_orders
SET amount = amount + 1
WHERE order_id <= 10000;

COMMIT;
```

Capture the counters again.

Calculate:

```
Redo-position advance
Change in checkpoint position
Change in checkpoint age
```

These are instance-wide measurements, so use a quiet laboratory when attributing activity to one statement.

## **Laboratory 19 — InnoDB undo retention**

Session A:

```
SET TRANSACTION ISOLATION LEVEL
    REPEATABLE READ;

START TRANSACTION;

SELECT amount
FROM lab_storage_orders
WHERE order_id = 1;
```

Session B:

```
START TRANSACTION;

UPDATE lab_storage_orders
SET amount = amount + 100
WHERE order_id = 1;

COMMIT;
```

Session A:

```
SELECT amount
FROM lab_storage_orders
WHERE order_id = 1;
```

Compare the result with a new session's current consistent read.

Inspect:

```
SHOW ENGINE INNODB STATUS;
```

Finish Session A:

```
COMMIT;
```

The earlier snapshot may retain applicable undo information until it is no longer needed.

This small experiment demonstrates version visibility rather than significant production-scale undo pressure.

## **Laboratory 20 — Group commit versus individual commit cost**

Create:

```
CREATE TABLE lab_commit_storage
(
    id INT PRIMARY KEY,
    amount DECIMAL(14,2)
);
```

Compare application-side workloads:

| Strategy                       | Transactions | Records |
| ------------------------------ | ------------ | ------- |
| Serial individual inserts      | 1,000        | 1,000   |
| Concurrent independent inserts | 1,000        | 1,000   |
| Batches of 100                 | 10           | 1,000   |

Keep durability settings unchanged.

Use distinct IDs and recreate or clear the laboratory table between runs.

Capture commit throughput, log-write volume, synchronization latency and CPU.

The concurrent strategy can benefit from engine-level group commit. The batched strategy deliberately changes transaction boundaries.

## **Laboratory 21 — Checkpoint observation**

SQL Server:

```
CHECKPOINT;
```

Compare dirty-page counts and file-write activity using the diagnostics from Lessons 11 and 13.

PostgreSQL:

```
SELECT *
FROM pg_stat_checkpointer;
```

In an authorized isolated cluster, issue a checkpoint and compare the counters.

MySQL:

```
SHOW GLOBAL STATUS
WHERE Variable_name IN (
    'Innodb_buffer_pool_pages_dirty',
    'Innodb_redo_log_current_lsn',
    'Innodb_redo_log_checkpoint_lsn'
);
```

Observe ordinary checkpoint advancement during and after a controlled write workload.

InnoDB does not require an equivalent general SQL `CHECKPOINT` command for this experiment.

## **Laboratory 22 — SQL Server ADR rollback comparison**

Prepare two identically configured disposable SQL Server databases, with ADR disabled in one and enabled in the other.

Use the same controlled data population and update workload.

```
BEGIN TRANSACTION;

UPDATE dbo.lab_storage_orders
SET amount = amount + 1;

ROLLBACK;
```

Measure separately:

```
UPDATE duration
Foreground ROLLBACK duration
Total transaction duration
Transaction-log consumption
PVS storage
Subsequent cleanup activity
```

Repeat with equivalent warm-cache conditions.

ADR may greatly reduce foreground rollback latency while increasing applicable version-storage and cleanup activity.

The experiment's objective is to measure both sides of that trade-off.

## **Laboratory 23 — Controlled crash recovery**

**Run only in a dedicated disposable virtual machine or container with no valuable data or shared database volumes.**

Create:

```
CREATE TABLE lab_recovery
(
    id INT PRIMARY KEY,
    amount INT
);
```

Insert and commit:

```
INSERT INTO lab_recovery
VALUES (1, 100), (2, 200);
```

Next:

```
Session A:
    Begin transaction.
    Update row 1 to 150.
    Commit.

Session B:
    Begin transaction.
    Update row 2 to 300.
    Do not commit.
```

Confirm that Session B's transaction remains open.

Using the isolated environment's management controls, perform an abrupt stop of the disposable database process or container. Restart using the same persistent laboratory data volume.

Expected ordinary durable-recovery result:

| ID | Expected value |
| -- | -------------- |
| 1  | 150            |
| 2  | 200            |

Capture the engine startup and recovery logs.

The objective is to verify logical durability and transaction atomicity—not to simulate storage corruption or prove that a particular dirty page was physically written before the crash.

Repeat with SQL Server, PostgreSQL and MySQL if suitable isolated environments are available.

## **Laboratory 24 — Database integrity checks**

SQL Server:

```
DBCC CHECKDB (N'StorageLab')
WITH NO_INFOMSGS, ALL_ERRORMSGS;
```

PostgreSQL:

```
CREATE EXTENSION IF NOT EXISTS amcheck;

SELECT bt_index_check(
    'lab_storage_orders_pkey'::regclass
);
```

MySQL:

```
CHECK TABLE lab_storage_orders;
```

Record the checks performed and their results.

Do not intentionally corrupt database files for this laboratory.

## **Laboratory 25 — Storage and logging integration**

Run a complete controlled performance investigation against the six-table anchor-query workload.

Compare:

| Variant | Primary optimization                           |
| ------- | ---------------------------------------------- |
| A       | Original query and physical design             |
| B       | Covering access paths                          |
| C       | Improved statistics and plan selection         |
| D       | Page-density and cache-efficiency improvements |
| E       | Workspace and spill optimization               |
| F       | Review multiplicity factorization              |
| G       | Combined equivalent-result design              |

For each variant, capture:

```
Actual execution plan
Estimated and actual cardinality
Logical page accesses
Physical read evidence
Data-file IOPS and throughput
Temporary read/write activity
Storage latency
CPU and elapsed time
Memory occupancy
Worker and wait evidence
Result correctness
```

For a separate modification workload, also capture:

```
Log/WAL/redo generation
Applicable index-maintenance activity
Dirty-page generation
Checkpoint progress
Commit throughput
Version or undo retention
```

This is the integration laboratory for the complete 13-lesson foundation.

## **Laboratory progress tracker**

### **Lesson 13 practical laboratories**

0 / 25 completed

01 — Physical file inventory

02 — Row width and page capacity

03 — PostgreSQL physical pages

04 — PostgreSQL tuple versions

05 — SQL Server forwarded records

06 — InnoDB primary-key width

07 — Sequential versus random keys

08 — Fill factor and density

09 — PostgreSQL HOT updates

10 — Random lookup versus scan

11 — Read-ahead and cache behavior

12 — SQL Server log generation

13 — VLF inspection

14 — Log truncation

15 — PostgreSQL statement WAL

16 — Full-page images

17 — WAL record inspection

18 — InnoDB redo generation

19 — InnoDB undo retention

20 — Group commit

21 — Checkpoint observation

22 — ADR rollback

23 — Controlled crash recovery

24 — Integrity checks

25 — Complete storage integration

&#x20;Copy laboratory checklist

# **34. Production storage troubleshooting framework**

## **34.1 Identify the limiting storage path**

Database storage incidents can involve different physical subsystems.

**1**

**Data-file reads**

Investigate physical page misses, scan volume, random lookups and storage latency.

**2**

**Data-file writes**

Investigate dirty-page generation, index maintenance, page splits and checkpoint activity.

**3**

**Transaction-log writes**

Investigate commit frequency, durable flush latency, log generation and capacity.

**4**

**Temporary storage**

Investigate Sort, Hash, materialization and temporary-relation processing.

**5**

**Version or undo storage**

Investigate old transactions, snapshot retention and background cleanup.

**6**

**Log retention**

Investigate backups, archive failures, replication dependencies and checkpoint progress.

**7**

**Recovery and integrity**

Investigate crash recovery, storage errors, checksums and available recovery copies.

## **34.2 Storage incident decision matrix**

| Symptom                            | Investigation                                   | Candidate correction                            |
| ---------------------------------- | ----------------------------------------------- | ----------------------------------------------- |
| High PAGEIOLATCH waits             | Read volume and file latency                    | Improve access paths or storage capacity        |
| High WRITELOG waits                | Commit frequency and log latency                | Transaction design and log-storage improvements |
| Excessive random reads             | Repeated noncovering access                     | Covering indexes or alternative joins           |
| Low page density                   | Physical footprint and split activity           | Evidence-based maintenance                      |
| High middle-page split activity    | Key distribution and available page space       | Appropriate key and fill-factor design          |
| PostgreSQL heap growth             | Updates, dead tuples and vacuum                 | HOT opportunities and cleanup                   |
| PostgreSQL excessive WAL           | FPI, indexes and modification volume            | Reduce amplification and tune checkpoint policy |
| PostgreSQL pg_wal growth           | Archiving and replication slots                 | Restore consumption or archival progress        |
| SQL Server log-full condition      | Log reuse holdup and capacity                   | Address the actual retention dependency         |
| Excessive VLF counts               | Historical log growth                           | Planned log-layout maintenance                  |
| InnoDB checkpoint pressure         | Redo generation versus advancement              | Capacity and sustainable flushing               |
| InnoDB undo growth                 | Old snapshots and purge                         | Transaction lifetime and purge investigation    |
| Large SQL Server PVS               | ADR version retention                           | Cleanup and transaction investigation           |
| High storage latency with low IOPS | Small random operations or external constraints | Investigate device and infrastructure           |
| High queue depth, flat throughput  | Storage saturation                              | Reduce demand or increase sustainable capacity  |
| Checkpoint latency spikes          | Concentrated writeback                          | Evaluate checkpoint smoothing                   |
| Checksum or corruption errors      | Physical and logical integrity                  | Preserve evidence and restore appropriately     |

## **34.3 Recovery-time capacity calculation**

Suppose a crash requires replaying 120 GiB of recovery history.

If observed effective recovery throughput is 300 MiB/s:

\\[ T\_{\text{redo}} = \frac{120\times1024}{300} =409.6\text{ seconds} \\]

Approximately 6.83 minutes.

This excludes startup overhead, applicable undo or visibility reconciliation, random page retrieval, storage contention and other recovery work.

### **Recovery capacity and RTO model**

Recovery history to process

**120 GiB**

Observed effective replay throughput

**300 MiB/s**

Additional modeled recovery overhead

**60 s**

Modeled redo duration

# **6.83 min**

Total modeled recovery

# **7.83 min**

Capacity-planning estimate only. Effective replay throughput must be measured through representative recovery tests; raw device bandwidth alone is insufficient.

## **34.4 Production storage anti-patterns**

| Anti-pattern                                                | Why it is problematic                                |
| ----------------------------------------------------------- | ---------------------------------------------------- |
| Add indexes without evaluating write cost                   | Increases maintenance and logging                    |
| Rebuild every fragmented index                              | Can waste resources and create log pressure          |
| Apply low fill factor universally                           | Expands unnecessary page capacity                    |
| Assume random GUIDs are always better                       | Can increase fragmentation and page splits           |
| Assume sequential keys are always better                    | Can create hot-page contention                       |
| Treat cache misses as exact device I/O                      | Ignores intermediate caching and counter scope       |
| Compare IOPS without request size                           | Ignores actual bandwidth                             |
| Increase queue depth indefinitely                           | Can worsen tail latency                              |
| Shrink logs after every workload burst                      | Causes repeated growth and maintenance               |
| Switch recovery model to solve routine log pressure         | Can break required recovery capabilities             |
| Delete PostgreSQL WAL files manually                        | Can destroy required recovery history                |
| Delete InnoDB redo or undo files manually                   | Can prevent correct recovery                         |
| Disable fsync, doublewrite or full-page protection casually | Exposes durability or consistency to additional risk |
| Treat checkpoint targets as guaranteed RTOs                 | Recovery has other constraints                       |
| Assume replication replaces backups                         | Replicas can reproduce destructive changes           |
| Never test crash or backup recovery                         | Leaves actual recovery capability unknown            |

# **35. Reference cheat sheet**

## **35.1 Cross-engine storage architecture**

| Component                | SQL Server                                      | PostgreSQL 18                     | MySQL InnoDB 8.4                  |
| ------------------------ | ----------------------------------------------- | --------------------------------- | --------------------------------- |
| Default/common page size | 8 KiB                                           | 8 KiB                             | 16 KiB                            |
| Ordinary table           | Heap or clustered index                         | Heap                              | Clustered index                   |
| Allocation organization  | Pages/extents/filegroups                        | Relation blocks/files/tablespaces | Pages/extents/segments            |
| Secondary locator        | RID or clustered key                            | Heap TID                          | Clustered key                     |
| Large-value storage      | Row-overflow/LOB                                | TOAST                             | Off-page values                   |
| Free-space management    | PFS and allocation structures                   | FSM                               | Applicable page/extent structures |
| Visibility optimization  | Engine-specific mechanisms                      | Visibility map                    | MVCC/read-view mechanisms         |
| Modification log         | Transaction log                                 | WAL                               | Redo log                          |
| Log scope                | Per database                                    | Cluster-wide                      | InnoDB instance                   |
| Log subdivision          | VLF                                             | WAL segment                       | Redo file                         |
| Version storage          | Version store/PVS                               | Heap tuple versions               | Undo                              |
| Version cleanup          | Applicable cleanup processes                    | Vacuum/pruning                    | Purge                             |
| Torn-page protection     | Applicable storage/page-verification mechanisms | Full-page images                  | Doublewrite                       |
| Recovery model           | Analysis, redo, undo; ADR variant               | WAL redo and visibility           | Redo and undo                     |
| Historical recovery      | Backup/log chain                                | Base backup and archived WAL      | Backup and binary log             |

## **35.2 Essential storage formulas**

| Measurement                       | Formula                                              |
| --------------------------------- | ---------------------------------------------------- |
| Records per page                  | Floor(usable page bytes / effective record width)    |
| Modeled leaf pages                | Ceiling(rows / records per page)                     |
| Physical page capacity            | Page count × page size                               |
| Approximate density-adjusted size | Useful payload / density fraction                    |
| B-tree fan-out                    | Usable internal page bytes / separator entry width   |
| Logical page-access equivalent    | Logical accesses × page size                         |
| Read amplification                | Read bytes / required logical bytes                  |
| Write amplification               | Physical write bytes / logical changed bytes         |
| IOPS                              | I/O operations / observation seconds                 |
| Throughput                        | Transferred bytes / observation seconds              |
| Average I/O size                  | Transferred bytes / operations                       |
| Average I/O latency               | Accumulated latency / operations                     |
| Outstanding I/O model             | IOPS × latency in seconds                            |
| SQL Server retained log estimate  | Generation rate × retention duration                 |
| PostgreSQL WAL distance           | pg_wal_lsn_diff                                      |
| InnoDB checkpoint age             | Current LSN − checkpoint LSN                         |
| Modeled recovery duration         | Required replay volume / effective replay throughput |

These are engineering reasoning models, not exact implementation formulas for all database operations.

## **35.3 Essential diagnostic commands**

### **SQL Server**

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
```

```
SELECT *
FROM sys.dm_db_log_space_usage;
```

```
SELECT *
FROM sys.dm_db_log_stats(DB_ID());
```

```
SELECT *
FROM sys.dm_db_log_info(DB_ID());
```

```
SELECT
    name,
    recovery_model_desc,
    log_reuse_wait_desc
FROM sys.databases;
```

```
SELECT *
FROM sys.dm_io_virtual_file_stats(NULL, NULL);
```

### **PostgreSQL**

```
EXPLAIN (ANALYZE, BUFFERS, WAL)
SELECT *
FROM lab_storage_orders
WHERE order_id = 1;
```

```
SELECT * FROM pg_stat_io;
SELECT * FROM pg_stat_wal;
SELECT * FROM pg_stat_checkpointer;
SELECT * FROM pg_stat_archiver;
SELECT * FROM pg_replication_slots;
```

### **MySQL**

```
SHOW ENGINE INNODB STATUS;
```

```
SHOW GLOBAL STATUS LIKE 'Innodb_redo_log%';
```

```
SHOW GLOBAL STATUS LIKE 'Innodb_buffer_pool%';
```

```
SHOW GLOBAL STATUS LIKE 'Innodb_dblwr%';
```

```
SELECT *
FROM performance_schema.innodb_redo_log_files;
```

```
SELECT *
FROM performance_schema.file_summary_by_instance;
```

# **36. Technical references**

## **SQL Server**

| Documentation                                                                                                                                                                  | Subject                       |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ----------------------------- |
| [Page and Extent Architecture](https://learn.microsoft.com/en-us/sql/relational-databases/pages-and-extents-architecture-guide?utm_source=chatgpt.com)                         | Physical pages and allocation |
| [Transaction Log Architecture](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-log-architecture-and-management-guide?utm_source=chatgpt.com) | LSNs, VLFs and log management |
| [Writing Pages](https://learn.microsoft.com/en-us/sql/relational-databases/writing-pages?utm_source=chatgpt.com)                                                               | WAL and dirty-page flushing   |
| [Index Maintenance](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/reorganize-and-rebuild-indexes?utm_source=chatgpt.com)                                  | Fragmentation and density     |
| [Accelerated Database Recovery](https://learn.microsoft.com/en-us/sql/relational-databases/performance/accelerated-database-recovery-concepts?utm_source=chatgpt.com)          | ADR and logical recovery      |
| [Manage ADR](https://learn.microsoft.com/en-us/sql/relational-databases/accelerated-database-recovery-management?utm_source=chatgpt.com)                                       | Configuration and PVS         |
| [Restore and Recovery Overview](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/restore-and-recovery-overview-sql-server?utm_source=chatgpt.com)     | Backup and recovery behavior  |

## **PostgreSQL**

| Documentation                                                                                                        | Subject                               |
| -------------------------------------------------------------------------------------------------------------------- | ------------------------------------- |
| [Database Physical Storage](https://www.postgresql.org/docs/18/storage.html?utm_source=chatgpt.com)                  | Relations and physical representation |
| [Database Page Layout](https://www.postgresql.org/docs/18/storage-page-layout.html?utm_source=chatgpt.com)           | Page and tuple internals              |
| [TOAST](https://www.postgresql.org/docs/18/storage-toast.html?utm_source=chatgpt.com)                                | Oversized attribute storage           |
| [Heap-Only Tuples](https://www.postgresql.org/docs/18/storage-hot.html?utm_source=chatgpt.com)                       | Update amplification                  |
| [WAL Internals](https://www.postgresql.org/docs/18/wal-internals.html?utm_source=chatgpt.com)                        | Recovery logging architecture         |
| [WAL Configuration](https://www.postgresql.org/docs/18/wal-configuration.html?utm_source=chatgpt.com)                | Checkpoint and WAL behavior           |
| [WAL Runtime Settings](https://www.postgresql.org/docs/18/runtime-config-wal.html?utm_source=chatgpt.com)            | Durability and retention              |
| [Monitoring Statistics](https://www.postgresql.org/docs/18/monitoring-stats.html?utm_source=chatgpt.com)             | I/O, checkpoint and WAL metrics       |
| [pageinspect](https://www.postgresql.org/docs/18/pageinspect.html?utm_source=chatgpt.com)                            | Physical page diagnostics             |
| [pg_walinspect](https://www.postgresql.org/docs/18/pgwalinspect.html?utm_source=chatgpt.com)                         | Low-level WAL inspection              |
| [Continuous Archiving and PITR](https://www.postgresql.org/docs/18/continuous-archiving.html?utm_source=chatgpt.com) | Historical recovery                   |

## **MySQL**

| Documentation                                                                                                       | Subject                                  |
| ------------------------------------------------------------------------------------------------------------------- | ---------------------------------------- |
| [InnoDB Storage Engine](https://dev.mysql.com/doc/refman/8.4/en/innodb-storage-engine.html?utm_source=chatgpt.com)  | Overall storage architecture             |
| [InnoDB Row Formats](https://dev.mysql.com/doc/refman/8.4/en/innodb-row-format.html?utm_source=chatgpt.com)         | Physical records                         |
| [File Space Management](https://dev.mysql.com/doc/refman/8.4/en/innodb-file-space.html?utm_source=chatgpt.com)      | Pages and extents                        |
| [Redo Log](https://dev.mysql.com/doc/refman/8.4/en/innodb-redo-log.html?utm_source=chatgpt.com)                     | Redo files and LSN progress              |
| [Multi-Versioning](https://dev.mysql.com/doc/refman/8.4/en/innodb-multi-versioning.html?utm_source=chatgpt.com)     | Undo and visibility                      |
| [Doublewrite Buffer](https://dev.mysql.com/doc/refman/8.4/en/innodb-doublewrite-buffer.html?utm_source=chatgpt.com) | Torn-page protection                     |
| [InnoDB Checkpoints](https://dev.mysql.com/doc/refman/8.4/en/innodb-checkpoints.html?utm_source=chatgpt.com)        | Dirty-page flushing                      |
| [InnoDB Recovery](https://dev.mysql.com/doc/refman/8.4/en/innodb-recovery.html?utm_source=chatgpt.com)              | Crash recovery                           |
| [Binary Log](https://dev.mysql.com/doc/refman/8.4/en/binary-log.html?utm_source=chatgpt.com)                        | Replication and transaction coordination |

**Validation scope:** I selected SQL Server 2022/2025, PostgreSQL 18 and MySQL 8.4 for continuity with our previous lessons. Version-specific mechanisms were researched using official technical documentation. Internal diagrams are simplified representations, and the numerical models and benchmark examples are constructed teaching scenarios. The laboratory scripts have not been executed against live instances of these three engines; actual execution plans, storage measurements, recovery durations and permissions must be verified in your environment.

# **37. What you must remember from Lesson 13**

| Fundamental principle                            | Meaning                                                            |
| ------------------------------------------------ | ------------------------------------------------------------------ |
| Records require physical metadata                | Logical column sizes underestimate complete storage cost           |
| Pages determine access granularity               | Small logical requests can produce much larger page traffic        |
| Index keys influence physical structure          | Width and ordering affect density, fan-out and maintenance         |
| Fragmentation and density differ                 | Measure both before rebuilding                                     |
| Cache misses and physical I/O differ             | Understand every accounting layer                                  |
| Queue depth and throughput differ                | More outstanding work can worsen latency                           |
| Write amplification is unavoidable               | Optimize unnecessary amplification without sacrificing correctness |
| WAL establishes recovery ordering                | Required log durability precedes applicable data-page persistence  |
| Commit does not require every data page to flush | Recovery information permits deferred writeback                    |
| Checkpoints establish recovery progress          | Balance runtime I/O, capacity and recovery requirements            |
| Log truncation is not file shrink                | Reusable space can remain physically allocated                     |
| Redo and undo serve different purposes           | Restore required history and resolve incomplete transactions       |
| Recovery architectures differ                    | PostgreSQL is not traditional physical-undo ARIES                  |
| ADR changes rollback architecture                | Faster logical rollback can introduce version-management costs     |
| Doublewrite and full-page images protect pages   | Do not casually disable reliability mechanisms                     |
| Recovery must be tested                          | Configuration alone does not demonstrate recoverability            |

**The most important principle of Lesson 13 is that a database engine must coordinate performance and correctness simultaneously.**

It is not sufficient to make a query faster if the optimization increases write amplification, exhausts log capacity, violates transaction guarantees or makes the database unrecoverable.

# **Learning progress — Lessons 01–13**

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

13 lessons covered. Practical laboratory completion is tracked separately.

You have now covered the foundational database-performance architecture from SQL compilation all the way down to physical storage and crash recovery.

**Execution engine**

Operators, joins, sorting and parallel execution

**Query optimizer**

Cardinality, statistics, plan costing and transformations

**Runtime resources**

CPU, memory, waits, workers and concurrency

**Storage engine**

Pages, indexes, I/O, logging and recovery

# **Next lesson — Lesson 14**

## **Advanced Index Engineering, Physical Database Design & Workload Optimization**

The recommended next phase is to combine everything we have learned into practical physical database design.

Earlier lessons explained how an index works and how the optimizer uses it. The next lesson will investigate how to design an entire indexing strategy for complex enterprise workloads.

| Topic                             | Deep-dive focus                                 |
| --------------------------------- | ----------------------------------------------- |
| Composite index engineering       | Equality, range and ordering key design         |
| Covering indexes                  | Included columns and lookup elimination         |
| Filtered and partial indexes      | Workload-specific index structures              |
| Expression and functional indexes | Computed access paths                           |
| Index intersection                | Combining applicable indexes                    |
| Index skip scans                  | Access with incomplete leading-key restrictions |
| Clustered-key design              | Width, locality and write amplification         |
| Columnstore indexes               | Rowgroups, segments and compression             |
| PostgreSQL BRIN, GIN and GiST     | Specialized access methods                      |
| MySQL invisible indexes           | Controlled index-removal experiments            |
| Partitioned indexes               | Locality and partition elimination              |
| Index compression                 | Storage, CPU and cache trade-offs               |
| Unique indexes and constraints    | Correctness and optimizer information           |
| Index costing                     | Mathematical read/write break-even analysis     |
| Redundant indexes                 | Overlapping keys and workload consolidation     |
| Missing-index recommendations     | Interpretation and limitations                  |
| Index maintenance                 | Page density, bloat and lifecycle               |
| Enterprise banking workloads      | Payments, ledger and reconciliation indexes     |
| Workload-driven index selection   | Evaluate complete read/write workload           |
| Practical laboratories            | Design, measure, compare and validate           |

Start Lesson 14 — Advanced Index Engineering&#x20;
