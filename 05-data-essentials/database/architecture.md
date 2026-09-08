---
Tags: []
---
# architecture

![](images/architecture-02.png)

> [!note]+ Query processor
> The** query processor** is responsible for receiving the user input and translating it into an execution format suitable for the execution engine. The query processor includes two submodules:
> 
> > [!note]+ Query parser
> > The query parser reads the user input and translates it into an **Abstract Syntax Tree (AST)**, which serves as an intermediate representation of the query for execution. This process involves parsing, tokenization, syntax validation, semantic analysis, and tree construction. AST is a syntactic representation of the user input in a hierarchical structure.
> > 
> > ![](images/architecture-01.png)
> 
> > [!note]+ Query optimizer
> > The **query optimizer** reads the AST from the query parser and arrives at an imperative optimized plan to execute the user input. It uses internal statistics such as data cardinality, placement, and local and remote execution costs to arrive at multiple execution plans.
> > 
> > An **execution plan** is a sequence of steps in the form of a directed dependency graph executed in a specific order to complete the user input. The query optimizer picks the most economical execution plan based on the internal statistics from multiple execution plans and passes it on to the execution engine.

> [!note]+ Execution engine
> The **execution engine** receives the execution plan from the query processor and executes it to fulfill the user input.
> 
> The execution engine coordinates with the storage engine to access and manipulate the data stored in the database and maintain the data's integrity and durability. The execution engine is also responsible for orchestrating the execution plan across distributed nodes in a distributed database.

> [!note]+ Storage engine
> The **storage engine** is the core module of DBMS. It is responsible for handling the storage and recovery of data in the database and facilitating access and manipulating data in the filesystem.
> 
> > [!note]+ Transaction manager
> > The **transaction manager** is responsible for coordinating one or more operations on the data structures part of the storage structures module. It ensures that the entire sequence of operations is either executed successfully or rolled back, leaving no partial updates.
> > 
> > This guarantee allows end users to work with the assumption that the database will always be consistent before and after the execution of database operations. The transaction manager leverages the lock manager and the recovery manager to ensure that the visible data is always consistent with what the end user expects.
> > 
> 
> > [!note]+ Lock manager
> > The **lock manager** is responsible for holding lock objects on database entities for currently executing database operations and ensures that concurrently running processes do not overwrite each other's values. This provides consistency and predictability.
> > 
> > The lock manager employs a data structure called a lock table to hold locks on database entities. The lock table is essentially a hash table that uses the hash of the entity identifier as the key. The value is a linked list of transactions that want to operate on database entities.
> > 
> > The transactions can request an exclusive write lock or shared read lock on database entities. Depending on the type of lock, the lock manager will either grant the appropriate access to the transaction or queue them up for execution.
> > 
> > ![](images/architecture-03.png)
> 
> > [!note]+ Catalog
> > The **catalog** is a metadata store containing schema definitions of various database objects and indexes, users and their roles, and statistical information such as index cardinality and data placement.

> [!note]+ Storage structure
> Storage structures are the data structures laid out on the disk or memory for storing data for efficient retrieval and manipulation.
> 
> There are several on-disk data structures such as B-tree, B+ tree, and LSM; Similarly, there are several in-memory data structures such as hash index and bloom filter. The files stored on the filesystem can be data files or index files.
> 
> Data files are the primary files that store actual data records, and index files are additional metadata that act as a fast lookup pointer to data files. Multiple index files can point to a single data file, allowing for multidimensional lookups.

> [!note]+ Disk layout
> Database systems store the data on filesystems in the disk. The system further breaks down files into fixed-size units called pages. A **page** is a basic structure to organize data and index files on disk and the data transfer unit. Each page in the filesystem can hold from 4kb to 16kb.
> 
> ![](images/architecture-04.png)
> 
> > [!note]+ Fixed-size page
> > The layout with fixed-size pages includes a group of pages, each with a constant size. A page or group of pages includes records of primitive and complex types. Every page contains data and a pointer to the next page. Each record on a fixed-size page should fit into a page. If the record size exceeds the page size, the layout uses pointers to connect multiple pages to store a single record.
> > 
> > The major problem with fixed-size pages is variable-size records. If the record size is less than the size of the page, the layout can only partially fit the data record. Unfortunately, this process leads to fragmentation and wasted space. The extra space remains unused unless there is a matching record with a similar size.
> > 
> > If the count of variable size records exceeds a threshold, the page layout will have a lot of fragmented free pages and is unable to fit new data records even though the cumulative free space is sufficient to hold it.
> > 
> > ![](data:image/svg+xml;base64,PHN2ZyB3aWR0aD0iNjUxIiBoZWlnaHQ9IjEwMSIgeG1sbnM9Imh0dHA6Ly93d3cudzMub3JnLzIwMDAvc3ZnIiB2ZXJzaW9uPSIxLjEiLz4=)
> > 
> > ![](images/architecture-05.png)
> 
> > [!note]+ Slotted page
> > ### **Header**
> > 
> > A slotted page includes a header with metadata about the entire page. For example, it provides information about the layout of the page, the free pages available, checksum, and the location and size of the records. The header acts as an interface to the outside pages and encapsulates the internal slotted structure of the page.
> > 
> > ### **Pointers and cells**
> > 
> > **Cells** are the fundamental data storage units in a slotted page, which include the data's key and value. A slotted page is divided into variable-sized cells to augment the shortcomings of the fixed-size page layout. The pointers in the slotted page point to the appropriate cells. The header includes information to assemble the cells in a sequence for insertion and deletion.
> > 
> > Thus, the slotted page gives an illusion of a fixed-size page for the operating system, but it is fragmented into cells and pointers to provide a variable-sized layout.
> > 
> > ![](images/architecture-06.png)
> 
> > [!note]+ Overflow page
> > **Overflow pages** are pages that hold records that cannot fit on a single page. When the record size exceeds a page's size, the system creates an additional page called an overflow page. The initial page is called the **primary page**. The primary page is updated to hold the pointer to the overflow page.
> > 
> > If a single overflow page is insufficient, the system creates multiple overflow pages and links the new overflow page identifier to the previous page, creating a chain of pages. The system uses pointers in the pages to navigate through multiple overflow pages for read and write operations.
> > 
> > Overflow pages lead to additional bookkeeping operations, but it is insignificant compared to the benefits.
> > 
> > ![](images/architecture-07.png)
> 