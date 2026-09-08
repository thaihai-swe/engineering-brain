---
Tags: []
---
# acid-base

A **database transaction** represents a logical unit of work. It is a sequence of operations executed as a single unit so that the database either executes all the operations successfully or rolls back.

The main goal of a transaction is to ensure that the database maintains consistency and integrity

> [!note]+ **Properties of transaction ACID:**
> > [!note]+ **Atomicity** ensures the database executes a sequence of operations as one logical unit of work. The database either executes all the operations successfully or rolls back all the operations undoing the changes.
> > A **transaction** refers to the entire sequence of operations being executed together as one unit of work.
> > 
> > **Atomicity** is a property of a transaction that ensures it behaves as a single, indivisible unit—meaning all changes are made, or none are, ensuring the database remains consistent.
> > 
> > > [!note]+ **Implementation**
> > > - Shadow copy: transaction wnt to change database ⇒ create a new copy of db file ⇒ db update the copy of db file.  
> > >           Db pointer point to old copy (transaction in progress), new copy (transaction commit). 
> > >         Shadow copy is inefficient because it cannot handle concurrently running transactions limiting throughput.
> > > - Log based recovery
> > >            Log-based recovery includes an additional append-only data structure along with the actual database structure. Every update operation to the database appends a log entry to WAL ( write ahead logging)
> > > 
> > > 
> > 
> > This concept of **atomicity** extends to distributed systems, where the system might need to execute the same operation in multiple nodes of the system in an atomic way. So, the operation is either executed to all the nodes or none.
> 
> > [!note]+ **Consistency** guarantees that a transaction only transitions the database from one valid state to another valid state. During a transition phase, the database ensures it has satisfied all the rules and constraints. Consistency is a user-defined guarantee. The responsibility of defining the rules and constraints lies with the application developers. Therefore, the database doesn’t play a significant role in maintaining consistency guarantees. Databases provide many different mechanisms that maintain consistency. This includes constraints, cascades, triggers, etc. The application is responsible for defining any constraints through these mechanisms. Meanwhile, the database is responsible for checking these conditions while executing transactions and aborting any transactions that violate them.
> > For example, consider an application that has a table A with records that refer to records in table B through a [foreign key relationship](https://en.wikipedia.org/wiki/Foreign_key). The database prevents a transaction from deleting a record from table A, unless any records in table B referenced from this record are already deleted.
> > 
> > Consistency is a user-controlled property. Therefore, the application must define all the valid rules and constraints that map to a consistent final state. An example of a consistency guarantee is that the balance of a bank account should always remain positive. This example is an application-defined guarantee, and the database plays no role in ensuring the correctness of this rule.
> > 
> > Consistency ensures that a transaction transitions the database from a valid state to another valid state, while maintaining all the invariants that the application defines.
> > 
> > As an example, a financial application defines an invariant that states that the balance of every account should always be positive. The database then ensures that this invariant is maintained at all times while executing transactions.
> 
> > [!note]+ **Isolation:** In the case of multiple transactions running concurrently, they shouldn’t be affected by each other. The final state of the database should be the same as the transactions were executed sequentially. In a typical database, there can be multiple database operations running concurrently. The isolation guarantee ensures that the concurrent transactions do not step onto each other's. Defines how concurrently running transactions see each other's data. It establishes the visibility semantics of the transaction, i.e., how and when parts of the transaction should be visible to other concurrently running transactions. Isolation levels define the degree to which a transaction must be isolated from the data modifications made by any other transaction in the database system. Isolation guarantees that transactions are executed concurrently, without interfering with each other.
> 
> 
> > [!note]+ **Durability** guarantees ensures that once the transaction commits, the database ensures that the changes are permanent and available even in the event of a database crash. Durability is guaranteed by persisting transactions at non-volatile storage when they commit.
> > In the context of single-node, centralized systems, this usually means that completed transactions and their effects are recorded in non-volatile storage.
> > 
> > In the context of distributed systems, this means that transactions need to be durably stored in multiple nodes. This way, recovery is possible even in the presence of total failures of a node, alongside its storage facilities.
> 
> While ACID-compliant databases provide high consistency and integrity of data, they can fail under certain circumstances:
> 
> - When the data is too large to fit on a single machine, the database distributes the data across multiple physical nodes. In this case, ACID properties are not trivial to achieve.
> - When the application's throughput increases beyond what a single machine can handle, we must create replicas and distribute the load across multiple nodes. In this case, ACID properties become difficult to achieve.
> 
> [[What Are ACID Transactions in Databases.pdf.pdf]]

> [!note]+  **BASE**
> NoSQL databases are designed for high availability and eventual consistency and follow the BASE model
> 
> - **Basically Available: **Databases that favor the BASE model prefer high availability over immediate data consistency. They achieve this by replicating data over multiple nodes. If a single node fails, part of the data will be unavailable, but the database as a whole is operational.
> - **Soft State: **Since the database replicates data over multiple nodes, immediate consistency is a distant reality. Hence, the data values change over time, so the interpretation of data consistency is on the application developers.
> - **Eventual Consistency: **Since the database replicates data to multiple nodes, the database performs asynchronous replication to some nodes to achieve low latency. Hence, the data converges over time on all the nodes leading to eventual consistency.

> [!note]+ **Compare ACID and BASE**
> | Properties | MACID model | BASE Model |
> | --- | --- | --- |
> | Scalability | Vertical scaling. The nodes can be upgraded with increased disk, cpu and memory | Horizontal scaling. The nodes can be scaled by adding additional physical nodes |
> | Data consistency | Strong consistency | Eventual consistency |
> | Availability | A physical node outage can cause disruption unless the data is replicated | Provides high availability as the data is replicated and distributed over multiple physical nodes |
> | Throughput | Can't support high throughput beyond a certain point that a single node can handle | Can support high throughput by load balancing the load across multiple machines |
> | Data growth | Can't support data growth beyond a certain point that a single node can handle | Can support data growth by load balancing the data across multiple machines |
> | Example | RDBMS like MySQL | NoSQL databases like Cassandra, MongoDB |

> [!note]+ **Isolation concurrency / Anomalies**
> > [!note]+ **Dirty read data**: A **dirty read** occurs when a transaction reads a value that has been written by another transaction that has not yet been committed. 
> > If a transaction includes a series of write operations and executes certain write operations, and if another transaction reads the values written by the first transaction before the commit, it is a **dirty read**. Dirty reads are problematic because, if the first transaction aborts, the second transaction will have read values that do not exist later. Thus, the database allows reading an uncommitted value, which is later rolled back in a dirty read. This scenario leads to inconsistent results.
> > 
> > ![](images/acid-base-08.png)
> > 
> > ![](images/acid-base-07.jpg)
> > 
> > ![](images/acid-base-09.png)
> 
> > [!note]+ **Dirty write data: **A **dirty write** occurs when a transaction overwrites a value that was previously written by another transaction that is still in-flight and has not been committed yet.
> > A **dirty write** occurs when a transaction overwrites a value that was previously written by another transaction that is still in-flight and has not been committed yet.
> > 
> > Let’s consider two concurrently running transactions that are writing data values to the same set of rows. Suppose the first transaction executes some write operations, followed by the second transaction overwriting the values written by the first transaction before the commit. In that case, the situation is considered a **dirty write**. Dirty writes are problematic because if the first transaction aborts, the second transaction would have written values using the first transaction value that does not exist later.
> > 
> > ![](images/acid-base-04.png)
> > 
> > ![](images/acid-base-01.png)
> 
> > [!note]+ **Non-repeatable read (read committed data): ** occurs when a value is retrieved twice during a transaction (without it being updated in the same transaction), and the value is different.
> > A nonrepeatable read occurs if the transactions read the same row(s) multiple times and get different outputs each time. This scenario is also called a read skew. Read skew is problematic when we take a database snapshot and get different results on each run within the same transaction.
> > 
> > One transaction reads the same data twice, but another transaction changes the data in between, so the values don’t match.
> > ![](images/acid-base-10.png)
> > 
> > ![](images/acid-base-02.png)
> 
> > [!note]+ **Phantom read**
> > The phantom reads scenario happens if the transaction query reads some rows and gets a different number of rows on each execution. The phantom reads can occur if rows are inserted or deleted in the middle of the transaction.
> > 
> > An example of phantom reads could involve booking a meeting room. Two clients want to book a meeting room at the same time interval. Both the clients check availability, conclude that it is free for that interval, and book the room, creating conflicts.
> > 
> > **Example**: A transaction reads rows that match a condition, but another transaction inserts new rows that also match that condition before the first transaction finishes.
> > ![](images/acid-base-11.png)
> > 
> > ![](images/acid-base-03.png)
> 
> > [!note]+ **Lost update**: A **lost update** occurs when two transactions read the same value and then try to update it to two different values. The end result is that one of the two updates survives, but the process executing the other update is not informed that its update did not take effect. Thus it is called a lost update.
> > ![](images/acid-base-12.png)
> 
> | **Anomaly** | **Definition** | **How it Happens** | **Example** | **Impact** | **Concurrency Control Violation** | Key Issue | Prevention |
> | --- | --- | --- | --- | --- | --- | --- | --- |
> | **Dirty Read** | A dirty read occurs when a transaction reads data that has been modified by another transaction but not yet committed. If the modifying transaction rolls back, the data read becomes invalid. | Transaction T1 modifies a data item but doesn’t commit. Transaction T2 reads the uncommitted (dirty) data. T1 rolls back, leaving T2 with data that never officially existed. | **T1**: Updates account balance from 100 to 150 (not committed). <br>**T2**: Reads balance as 150. <br>**T1**: Rolls back to 100. <br>**T2**: Operates based on the invalid 150. | Leads to incorrect computations or decisions based on temporary, uncommitted data that may not persist. | Violates the "write-read" conflict rule, allowing reads of uncommitted changes. | Reading temporary, uncommitted data. | Use isolation level Read Committed or higher; apply locks to prevent reading uncommitted data. |
> | **Non-Repeatable Read** | A non-repeatable read occurs when a transaction reads the same data item twice and gets different values because another transaction modified and committed the data between the reads. | Transaction T1 reads a data item. Transaction T2 modifies and commits that data item. T1 reads the same data item again and sees a different value. | T1: Reads balance = 100. T2: Updates balance to 200 and commits. T1: Reads balance again and gets 200 (not 100). | Inconsistent results within the same transaction, which can confuse logic relying on stable data. | Violates the "read-write" conflict rule, where a committed write interferes with repeated reads. | Inconsistent repeated reads. | Use Repeatable Read isolation level; apply shared locks on read data until transaction completes. |
> | **Phantom Read** | A phantom read occurs when a transaction re-executes a query and finds additional or fewer rows (phantoms) due to another transaction inserting or deleting rows and committing those changes. | Transaction T1 queries a set of rows based on a condition. Transaction T2 inserts or deletes rows matching that condition and commits. T1 re-runs the same query and sees a different rowset. | T1: Queries accounts with balance > 100, finds 2 rows. T2: Inserts a new account with balance 150 and commits. T1: Re-queries and now finds 3 rows. | Inconsistent rowsets within a transaction, affecting operations like aggregations or counts. | Violates the "read-write" conflict rule at the rowset level, where committed inserts/deletes alter query results. | nconsistent rowsets from inserts/deletes. | Use Serializable isolation level; lock the entire table or range to prevent row changes. |
> | **Dirty Write** | A dirty write occurs when one transaction overwrites the uncommitted changes made by another transaction, leading to potential inconsistency if the first transaction rolls back. | Transaction T1 modifies a data item but doesn’t commit. Transaction T2 overwrites that uncommitted change. If T1 rolls back, T2’s change is based on an invalid intermediate state. | T1: Updates balance from 100 to 150 (not committed). T2: Updates balance to 200 (overwrites 150, not committed). T1: Rolls back, but 200 remains, which is inconsistent. | Data inconsistency due to reliance on uncommitted changes that may be undone. | Violates the "write-write" conflict rule, allowing overwrites of uncommitted data. | Overwriting uncommitted data. | Use strict locking (e.g., two-phase locking) or Serializable isolation to enforce write order. |
> | **Lost Update** | A lost update occurs when one transaction’s committed changes are overwritten by another transaction, causing the first transaction’s update to be lost due to lack of coordination. | Transaction T1 reads a data item and plans to update it. Transaction T2 reads the same data, updates it, and commits. T1 writes its update, overwriting T2’s committed change. | T1: Reads balance = 100, plans to set it to 150. T2: Reads balance = 100, sets it to 80, commits. T1: Writes 150, overwriting 80 (T2’s update is lost). | Loss of legitimate updates, leading to incorrect final data. | Violates the "write-write" or "read-write" conflict rule, where updates are not properly isolated. | Loss of a committed update. | Use locking (e.g., exclusive locks), optimistic concurrency with versioning, or Repeatable Read/Serializable isolation. |
> | Read Skew | A read skew occurs when a transaction reads two related data items from a snapshot, but another transaction updates both items consistently and commits, causing the first transaction to see an inconsistent view. | Transaction T1 reads data items A and B from a snapshot. Transaction T2 updates A and B together and commits. T1 reads B again (or relies on earlier reads), seeing an inconsistent state. | T1: Reads account balance = 100 and reserve = 50 (snapshot). T2: Transfers 30 (balance = 70, reserve = 80) and commits. T1: Sees balance = 100, reserve = 80 (inconsistent). | Inconsistent view of related data, breaking application logic or constraints. | Not a direct read-write conflict; occurs due to snapshot isolation’s lack of serializability. | Inconsistent snapshot of related data. | Use Serializable isolation; enforce constraints or locks to ensure consistent reads of related data. |
> | **Write Skew** | A write skew occurs when two transactions read overlapping data, each updates different parts based on the read, and both commit, resulting in an inconsistent state violating a constraint. | Transaction T1 reads A and B, updates A based on B. Transaction T2 reads A and B, updates B based on A. Both commit, breaking a dependency or constraint between A and B. | T1: Reads doctors on call (A=1, B=1), sets A=0 if B=1. T2: Reads same, sets B=0 if A=1. Both commit, leaving A=0, B=0 (violates "at least one on call"). | Violates logical constraints or invariants, leading to invalid database state. | Not a direct write-write conflict; occurs due to snapshot isolation’s failure to detect dependency conflicts. | Concurrent writes breaking constraints. | Use Serializable isolation; add explicit locks or materialized constraints to prevent conflicting updates. |
> 

> [!note]+ **Isolation level: **Determines how much information is shared between different transactions, controls visibility of data changes made by one transaction to other concurrent transactions. To resolve **Anomalies**
> > [!note]+ Read uncommitted:
> > Transaction can read data that has been modified by other transactions but not yet committed ⇒ can lead to **dirty reads** where a transaction reads data that might later be rolled back.
> > 
> > **Behavior**: Allows transactions to read uncommitted changes made by others.
> > 
> > **Example Use Case**: Useful for scenarios where performance is critical than consistency and the risk of reading uncommitted data is acceptable, and inconsistencies are tolerable, like logging or analytics systems that work with approximate data.
> 
> > [!note]+ Read Committed
> > Transactions can only read data that has been committed by other transactions ⇒ prevent **dirty reads** but still allow for **non-repeatable read** where a transaction read the same data twice and finds it has changed due to another committed transaction
> > 
> > Prevent dirty reading and writing
> > 
> > Databases prevent dirty reads by keeping two copies of the data values—the old (committed) copy, and the new (uncommitted) copy written by the ongoing transaction. The database serves the read requests from the old copy. The new copy is visible only to the ongoing write transaction. Once the transaction commits, the database makes the new data value live and atomically disables the old data value.
> > 
> > Databases prevent dirty writes by setting row-level locks on the data values subject to modification. Concurrent write operations on the same rows will wait until the transaction commits or aborts to release the lock.
> > 
> > Read committed isolation level does not prevent read skew problems.
> > 
> > Each query in a transaction only sees committed changes by other transactions
> > **Behavior**: Only reads changes that have been committed.
> > 
> > **Locks used: **Shared lock for reading, exclusive lock for writing
> >     Shared lock used to read data, ensuring that only committed data is read
> >     Exclusive lock used to ensure that other transactions do not read or modify the data until the transaction is completed
> > 
> > **Example: ** Transaction A reads a record, B updates the same record and committed. If transaction A reads a record again, it might see different data. 
> > **Example Use Case**: 
> >     - Ideal for most OLTP systems, such as e-commerce platforms, where it's critical to avoid dirty reads while maintaining good performance.
> >     - Want to ensure that data read is committed, such as in many financial systems where data consistency is essential, but occasional non-repeatable reads are acceptable
> 
> > [!note]+ Repeatable read: 
> > It ensures that the data once read by a transaction will not change throughout its scope. Ensures that if a transaction reads a records, it will the same value if it reads it again within the same transaction ⇒ prevent both **dirty read, non-repeatable read** ⇒ still allows for **phantom read** - where new rows added by others transactions can affect the result set of a query.
> > 
> > The transaction will make sure that when a query reads a row, that row will remain unchanged while its running.
> > 
> > The transaction holds read locks on all rows it references and writes locks on referenced rows for update and delete actions. Since other transactions cannot read, update or delete these rows, consequently it avoids non-repeatable read.
> > 
> > Prevent dirty reads, dirty writes, and read skew. In short, it extends the read committed isolation level, preventing read skew.
> > 
> > Snapshot: Each query in a transaction only sees changes that have been committed up to the start of the transaction. It's like a snapshot version of the database at that moment.
> > 
> > **Locks used:**
> >     Shared lock are held for the duration of the transaction to prevent non-repeatable read ensure that  it will not be changed by other transactions
> >     Exclusive lock used to ensure that other transactions do not read or modify the data until the transaction is completed
> > 
> > **Example:**
> >     - Transaction A reads a set of records
> >     - Transaction B inserts a new record into the database that would affect the result set of Transaciton A query
> >     - Transaction A will not see the new records if it run the query again in the same transaction.
> > 
> > 
> > **Behavior**: Once a value is read, it will be the same for the rest of the transaction.
> > **Example Use Case**: 
> > 
> > - Appropriate for scenarios where consistent results are required across multiple reads in a transaction such as in retail application where inventory levels must be consistent during checkout process
> > - Suitable for banking or financial applications where consistency during a transaction, like verifying balances, is essential.
> 
> > [!note]+ Serializable: It essentially states that two transactions, when executed concurrently, should give the same result as though executed sequentially.
> > Prevent dirty reads, dirty writes, read skew, and phantom reads. In short, it extends the repeatable reads isolation level, preventing phantom reads.
> > 
> > This guarantees that we’ll see the same results if we run the same query multiple times, preventing other transactions from modifying our data. It’s the most restrictive of all the isolation levels. Concurrent transactions are guaranteed to be executed in sequence. It essentially states that two transactions, when executed concurrently, should give the same result as though executed sequentially.
> > 
> > Transactions are run as if they serialized one after the other
> > **Behavior**: The highest level of isolation; makes sure transactions happen in a way that could have happened one by one.
> > 
> > **Example:**
> >     - Transaction A reads a set of records
> >     - Transaction B inserts a records that could have affected Transaciton A result set ⇒ Transaction B will be delayed until A completed, ensuring that A’s result remain consistent
> > 
> > **Example Use Case**: 
> >     - Suitable for critical systems where data consistency and accuracy such as in banking systems where transactions need to fully isolated to avoid inconsistencies or incorrect data
> >     - Necessary for systems like inventory management where overselling or data conflicts must be entirely avoided.
> > 
> > 
> > 
> 
> > [!note]+ Summary
> > > [!note]+ Performance trade off
> > > - Higher isolation levels provide stronger consistency but reduce concurrency and performance.
> > > - Lower isolation levels improve performance but increase the risk of data anomalies.
> > 
> > > [!note]+ Factor to choose isolation level
> > > - Read Uncommitted when speed is critical, and some inconsistency is acceptable.
> > > - Read Committed for general-purpose applications requiring basic consistency.
> > > - Repeatable Read when calculations or business logic depend on consistent reads.
> > > - Serializable when data integrity is critical, and performance can be sacrificed.
> > 
> > ![](images/acid-base-13.png)
> > 
> > ![](images/acid-base-14.png)
> > 
> > ![](images/acid-base-05.png)