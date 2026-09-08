---
Tags: []
---
# concurrency-control
> [!note]+ Definition
> - Concurrency control refers to the techniques used to manage the execution of multiple transactions concurrently while ensuring database consistency and isolation. Concurrency control problems arise when multiple transactions interact with the database simultaneously. These problems can lead to inconsistencies, anomalies, and incorrect results if not properly managed
> - **Importance**:
>     - **Consistency**: Ensures that the database remains in a consistent state despite concurrent transactions.
>     - **Isolation**: Guarantees that transactions do not interfere with each other, preventing phenomena like dirty reads, non-repeatable reads, and phantom reads.
> 

> [!note]+ Problems: [https://www.notion.so/haint97/ACID-BASE-50bf10458f9f4402ae3e04354e8b55b8?pvs=4#5750f8ecabe54d35a0d85f1f67037063](https://www.notion.so/haint97/ACID-BASE-50bf10458f9f4402ae3e04354e8b55b8#5750f8ecabe54d35a0d85f1f67037063)
> ### **1. Dirty Reads**
> 
> - **Definition**: A dirty read occurs when a transaction reads data that has been modified by another transaction but has not yet been committed. If the modifying transaction is rolled back, the data read by the first transaction becomes invalid.
> - **Example**:
>     - **Transaction T1**: Updates a record from $100 to $150 but has not committed the change.
>     - **Transaction T2**: Reads the updated value of $150 from the record.
>     - **Transaction T1**: Rolls back, so the value reverts to $100.
>     - **Result**: Transaction T2 has read an incorrect value that is not part of the committed database state.
> - **Impact**: Leads to unreliable or incorrect results, as the data read is not guaranteed to be final.
> 
> ### **2. Non-Repeatable Reads**
> 
> - **Definition**: A non-repeatable read occurs when a transaction reads the same data item multiple times and gets different values due to modifications by other transactions in between the reads.
> - **Example**:
>     - **Transaction T1**: Reads the value of a record as $200.
>     - **Transaction T2**: Updates the record from $200 to $250 and commits.
>     - **Transaction T1**: Reads the record again and sees $250.
>     - **Result**: The value read by Transaction T1 has changed between the two reads, which can lead to inconsistencies.
> - **Impact**: Results in inconsistencies within a single transaction’s execution, as the transaction sees different values for the same data item.
> 
> ### **3. Phantom Reads**
> 
> - **Definition**: A phantom read occurs when a transaction reads a set of rows that match a condition, but another transaction inserts, deletes, or updates rows, causing the set of rows to change before the first transaction completes.
> - **Example**:
>     - **Transaction T1**: Executes a query to count the number of records with a salary greater than $50,000.
>     - **Transaction T2**: Inserts a new record with a salary of $60,000 and commits.
>     - **Transaction T1**: Re-executes the same query and gets a different count due to the new record.
>     - **Result**: The result of the query changes between the executions, affecting the consistency of the transaction’s results.
> - **Impact**: Can lead to incorrect conclusions or aggregations based on data that changes due to other transactions.
> 
> ### **4. Lost Updates**
> 
> - **Definition**: A lost update occurs when changes made by one transaction are overwritten by another transaction, causing the changes from the first transaction to be lost.
> - **Example**:
>     - **Transaction T1**: Updates a record’s balance from $100 to $150.
>     - **Transaction T2**: Also updates the same record’s balance from $100 to $200, overwriting T1’s update.
>     - **Result**: The balance ends up as $200, and T1’s update is lost.
> - **Impact**: Causes data loss and inconsistencies, as the modifications from one transaction are overwritten by another.
> 
> ### **Concurrency Control Mechanisms**
> 
> To address these concurrency control problems, database systems employ various mechanisms:
> 
> 1. **Lock-Based Protocols**:
>     - **Shared Locks**: Allow transactions to read but not modify data. Multiple transactions can hold shared locks simultaneously.
>     - **Exclusive Locks**: Allow a transaction to both read and modify data. Only one transaction can hold an exclusive lock on a data item.
>     - **Two-Phase Locking (2PL)**: Ensures that all locks are acquired before any are released, providing serializability. Includes strict 2PL, which guarantees serializability by not allowing transactions to release locks before committing.
> 2. **Timestamp-Based Protocols**:
>     - **Timestamp Ordering**: Orders transactions based on their timestamps to ensure that the effects of transactions are serializable. Older transactions are given priority.
>     - **Thomas’ Write Rule**: Allows a transaction to overwrite an earlier write if its timestamp is later, thereby preventing unnecessary rollbacks.
> 3. **Optimistic Concurrency Control**:
>     - **Read Phase**: Transactions operate without locks, assuming conflicts are rare.
>     - **Validation Phase**: Checks if the data read by the transaction has been modified by other transactions before committing.
>     - **Write Phase**: Applies changes if validation succeeds, or rolls back if conflicts are detected.
> 4. **Multiversion Concurrency Control (MVCC)**:
>     - **Versioning**: Maintains multiple versions of data items to provide transactions with a consistent snapshot of the database.
>     - **Snapshot Isolation**: Each transaction sees a consistent view of the database as of its start time, avoiding conflicts between transactions.
> 
> ### **Summary**
> 
> **Concurrency Control Problems** in database systems include:
> 
> 5. **Dirty Reads**: Reading uncommitted changes from other transactions.
> 6. **Non-Repeatable Reads**: Inconsistent results from repeated reads within the same transaction.
> 7. **Phantom Reads**: Changes in the dataset between different executions of the same query.
> 8. **Lost Updates**: Overwriting of changes made by one transaction with those made by another.

> [!note]+ **Deadlock**
> **Deadlock** is a situation where two or more transactions are waiting for each other to release the locks they hold. Deadlock can cause transactions to wait indefinitely and waste resources. Deadlock detection is a technique that identifies and resolves deadlocks by aborting one or more transactions involved in the deadlock. Deadlock prevention is a technique that avoids deadlocks by imposing some rules or ordering on the transactions, such as acquiring locks in a predefined sequence or using timeouts.
> 
> ![](images/concurrency-control-04.png)
> 
> ![](images/concurrency-control-01.jpeg)

> [!note]+ **Lock**
> **Locks** are a special type of mechanism that can control access to data between multiple processes. In PostgreSQL, locks can be applied at the table, row, or page level. When we acquire a lock on a resource within a single transaction, it will remain in place until the transaction is committed or rolled back. This ensures that only one process can modify the data at a time.
> 
> > [!note]+ Lock Type
> > | Shared Lock - Read Lock | Exclusive Lock - Write Lock |
> > | --- | --- |
> > | Allow multiple transactions to read the same data simultaneously, but prevent modification until all shared locks have been released. Used for maintaining read integrity | Allow only one transaction access to read or modify data at a given time. No other transactions can read or modify the data until the current transaction releases its. |
> > | Are acquired when a record is read. |  Are acquired when a record is going to be written (inserted/updated/deleted). |
> > | Does not block a *read* from another transaction. This is why it is also called *shared* because multiple read locks can be acquired at the same time.<br><br>Blocks a *write* from another transaction. The other transaction will have to wait until the read operation is completed and the read lock is released. Then, it will have to acquire a write lock and perform the write operation. | Blocks both *reads* and *writes* from other transactions, which is also the reason it’s also called *exclusive*. The other transactions will have to wait for the write operation to complete and the write lock to be released; then, they will attempt to acquire the proper lock and proceed. |
> > | When we need to read data from a table, but we don’t want other processes to modify the data until we’re done. We can use a shared lock to prevent other processes from modifying the data until the current process has finished reading it. This allows working with the data concurrently without locking other processes out. | When a transaction needs to modify data and ensuring that other transactions  can not interrupt the data change |

> [!note]+ **Concurrency and parallelism definition**
> **Concurrency** is the process of executing more than one task seemingly at the same time. Concurrency increases the application’s throughput by maximizing the utilization of a CPU core.  Ultimately, concurrency is about dealing with a lot of things at once.
> 
> **Parallelism** is about doing a lot of things at once. Parallelism is the process of executing more than one task at the same time, with each task running on a dedicated CPU core.
> 
> **Advantages**:
>     - **High throughput**: Concurrency increases the amount of work done in a unit of time by context switching.
>     - **High responsiveness for I/O operations**: I/O calls usually wait for the operation to complete, and during that time the CPU can do some productive work by executing another task.

> [!note]+ **Optimistic control**
> Optimistic concurrency control is a type of concurrency control that assumes conflicts rarely occur. Multiple transactions run concurrency without taking lock on the shared data resource which leads to higher throughput. Before committing data, the transaction verifies no other concurrently running transaction has modified data during that interval.
> 
> Way to implement: version number, timestamp. Version number is generally considered to be a better option because the server clock can be inaccurate over time
>     - If no transaction has modified the data, the transaction commits persisting the data durably.
>     - If a different transaction modifies the data during that interval, the database rolls back the transaction, and the application can retry the transaction.
> 
> | Advantages | Disadvantages |
> | --- | --- |
> | Lightweight and easy to implement | High data contention can impact performance significantly |
> | Good performance in the absence of locking, usually faster than pessimistic locking | High data contention leads to retries, eventually, starvation |
> 
> ![](images/concurrency-control-03.png)

> [!note]+ **Pessimistic control**
> **Pessimistic concurrency control** is a type of concurrency control that assumes conflicts always occur. Every process takes an exclusive lock on the database records that must be updated and then executes the business logic. Any other process that wants to update will wait until the exclusive lock is released or timed out. This type of locking ensures no other process can modify the database records during the duration of the lock.
> 
> | Advantages | Disadvantages |
> | --- | --- |
> | Sequences and serializes write operations by taking an explicit lock. |  Acquiring locks is expensive since it consumes system resources. |
> | Good for applications that have high data contention. | Indefinitely waiting for locks can lead to deadlocks and starvation. To handle this situation, a process usually has a timeout to wait. |

> [!note]+ **Compare optimistic and pessimistic**
> | **Feature** | **Optimistic** | **Pessimistic** |
> | --- | --- | --- |
> | Approach | It is optimistic in its approach and assumes conflicts rarely happen. | It is pessimistic in approach and assumes conflicts always happen. |
> | Implementation | It allows concurrently running transactions on shared data and detects conflicts on commit. | It takes a lock before the start of the transaction and encourages serial execution. |
> | Stages | Read --> Process --> Validate --> Commit/Abort | Validate --> Read --> Process --> Update |
> | Concurrency | High concurrency | Concurrency is limited |
> 
> ![](images/1-u6tjl1rzzjae1-wdttxbuw.webp)
