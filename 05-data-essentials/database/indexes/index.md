---
Tags: []
---
# index
> [!note]+ Definition
> - **Definition**: Indexing is a technique used to improve the speed of data retrieval operations on a database table. It involves creating a data structure (index) that allows for efficient access to records.
> Index tells you EXACTLY which page to fetch in heap instead of taking the hit to scan every page in the heap
>     The index is also stored as pages and cost IO to pull entries of the index
> - **Purpose**:
>     - **Performance**: Enhances query performance by reducing the amount of data that needs to be scanned.
>     - **Access Speed**: Provides faster access paths to data based on indexed columns.
> - **Index Structure**: Indexes are typically implemented as data structures that map search keys to data locations. The most common index structures include B-trees and hash tables.
> - **Index Key**: The attribute or set of attributes used to create an index. It determines how the index organizes and retrieves data.
> 
> ![](images/index-04.png)
> 
> ![](images/index-01.png)

> [!note]+ **When to use index**
> - **Index columns that you search on** - after discovering how indexes work, this one should be obvious to you. If you filter your records by the `last_name` column, put an index there. There are countless examples of cases when you can use filtering to narrow search results.
> - **Index columns for database-level validation** - it’s not enough to have validation on the backend or frontend (or both). It is considered to be a good practice to use indexes to validate the data presence and integrity.
> - **Index columns used for join operations** - putting an index on a column that you use to join table can improve the performance.
> - **Index column that you often use for sorting** - index organizes the data in a way that makes the sorting more efficient, reducing the need for expensive sort operations.
> 

> [!note]+ Type of indexes
> [[different-types-of-indexes]]
> 
> Depending on the number of lookups required to locate the data, database indexes are one of two types:
> 
> > [!note]+ **Single-level indexing **is a type of indexing that has only one level. An index entry directly points to an offset of the block on disk. We can further classify single-level indexing into three categories:
> > > [!note]+ Primary/clustered index
> > > A** primary index **is a type of index created on the record's primary key. The index entries and database files are ordered based on the primary key. The index can be dense or sparse. It uses binary search to do range queries in the case of the sparse index. There can only be one clustered index for a table or collection.
> > 
> > > [!note]+ Secondary index
> > > A **secondary index **is an index created on the record's nonprimary key. But the index and database entries are unordered. Hence, the index structure is always dense.
> > > 
> > > ![]()
> > 
> 
> > [!note]+ **Multi-level indexing**
> > **Multi-level indexing **is a type of indexing that has multiple levels. Single-level indexing is suitable for small data sets, but starts to fail when the index size becomes too large to fit into the main memory.
> > 
> > Multi-level indexing segregates the index structure into smaller, multilevel blocks. The indexing divides the outer block into inner blocks, which can continue on multi-levels. The innermost block finally points to the data block. The main memory can easily store this multi-level structure with less overhead.
> > 
> > ![](images/index-02.png)

> [!note]+ Covering index
> While most database indexes act as a signpost pointing to the offset in the disk block, a **covering index **does not hit the disk offset. Instead, a covering index** **includes all the data fields to answer the user's query without seeking a database file on the disk. A covering index is the most efficient form of an index that can resolve a user's input query from the main memory.
> 
> ![](images/index-03.png)

[[index-maintenance]]