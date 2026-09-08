---
Tags: []
---
# how-databases-store-data
> [!note]+ Definition
> **A filesystem generally defines its own unit of data, a "block," that it reads/writes at a time.**
> 
> - "Sector" = hard disk storage unit
> - "Block" = filesystem storage unit (1 or more sectors) - software abstraction
> 
> ![](images/how-databases-store-data-04.png)

> [!note]+ **Sectors vs. Blocks/Pages: A Comparison**
> | **Aspect** | **Sectors** | **Blocks (Pages)** |
> | --- | --- | --- |
> | **Definition** | Sectors are the smallest unit of storage on a disk. A sector is a fixed-size segment of a disk track where data is stored. | Blocks (or pages) are the smallest unit of data storage and retrieval within the context of a database management system (DBMS). |
> | **Size** | Typically 512 bytes or 4096 bytes (4 KB), depending on the disk format. | Often larger, ranging from 4 KB to 64 KB or more, depending on the DBMS configuration. |
> | **Purpose** | Sectors are used to organize data on physical storage media, such as hard drives and SSDs. | Blocks are used to manage and organize data within a database system, ensuring efficient data storage and retrieval. |
> | **Structure** | Sectors are part of the disk’s physical structure and are defined by the disk's hardware. Each sector has a fixed size and is typically part of a track. | Blocks are part of the logical structure within a DBMS and are abstracted from the physical storage. They represent the smallest unit of data the DBMS handles. |
> | **Access** | Access to data is performed in units of sectors. Reading or writing data requires accessing entire sectors. | Access to data in a database is performed in units of blocks. Operations such as queries, inserts, and updates are done at the block level. |
> | **Data Organization** | Sectors contain raw data and are managed directly by the file system or operating system. They are less concerned with how data is logically structured. | Blocks can contain one or multiple records and are managed by the DBMS. They handle logical data organization, including indexing and record management. |
> | **Efficiency** | The efficiency of sectors relates to how well data can be accessed and managed at the hardware level. Disk I/O operations are based on sectors. | The efficiency of blocks is related to database performance, such as how effectively data is stored and retrieved, and how well the DBMS can optimize access patterns. |
> | **Metadata** | Sectors do not inherently include database metadata; they are simply physical storage units. | Blocks often include metadata managed by the DBMS, such as pointers to records, transaction logs, and status information. |
> | **Usage** | Sectors are used by the operating system and file system to manage disk storage. They are critical for the low-level management of storage hardware. | Blocks are used by the DBMS to manage and optimize data access. They are essential for the higher-level logical management of data within the database. |
> | Role | Fundamental to disk storage; basic unit of physical storage on a disk. | Represents the smallest unit of data management within a DBMS; optimizes data access and organization. |
> | Operation | Disk read/write operations occur in terms of sectors. File system and OS manage these sectors. | DBMS reads and writes data in blocks; data operations, such as queries, are performed at the block level. |
> | Management | Managed by the disk's firmware and the operating system’s file system. | Managed by the DBMS, which handles data organization, indexing, and metadata within blocks. |

> [!note]+ **Key Components**:
> - **Tracks**: Concentric circles on a disk where data is stored.
> - **Sectors**: Divisions of tracks that store a fixed amount of data.
> - **Blocks**: Basic units of data storage, also known as pages in database terminology.

> [!note]+ **Data Blocks (Pages)**:
> - **Definition**: A block (or page) is the smallest unit of data storage and retrieval. It typically contains multiple records.. Db does not read a single rows, it reads page/block in a single IO and we get a lot of rows in that IO
> - **Size**: Block size is usually fixed and can range from 4KB to 64KB or more.
> - **Key Points**:
>     - **Efficiency**: Larger block sizes can improve performance by reducing the number of I/O operations but may lead to wasted space if records are small.

> [!note]+ **Record Storage**:
> - **Fixed-Length Records**: Records with a predetermined size, simplifying storage but potentially wasting space if actual records are smaller.
> - **Variable-Length Records**: Records with sizes that can vary. Often used for more efficient storage but may require additional overhead for management.

> [!note]+ IO
> IO operation (in/out) is a read request to the disk
> 
> An IO can fetch 1 page or more depending on the disk partitions and other factors
> 
> AN IO can not read a  single row, its a page with many rows in them, we get them for free

[[file-organization]]

Taking an example of traditional disk space that includes blocks to store data. ***Each block has a fixed size in which data is being stored***.

**In traditional hard disk drives (HDD) the block size is usually 512 bytes**, while in solid-state drives (SSD) the block size can vary and it can be 4KB, 8KB or even 16KB.

```plain text
No. of records to be              =Block size / Record size
stored in block
```

![](https://miro.medium.com/v2/resize:fit:1400/1*DlEVhsE8bjcs5_4wWk_OSw.png)

Suppose we have **10,000 employees**, we need **2500 blocks***(keeping in mind, single block can store 4 employees)* to store this amount of data. Suppose we want to fetch a record from a database, then we need to parse all those 2500 block to fetch that particular record from the database.

This is an issue, how can we fix this. Here comes the **INDEXING** part. we can add an index on top of our database that will improve our fetch query to get the record from disk that we required.

![](images/how-databases-store-data-01.png)

![](images/how-databases-store-data-02.png)

![](images/how-databases-store-data-03.png)