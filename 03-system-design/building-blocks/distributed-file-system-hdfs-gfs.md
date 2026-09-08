---
---
# distributed-file-system-hdfs-gfs
> [!note]+ Overview
> This distributed file system is designed to handle large-scale data storage and retrieval across multiple servers. It splits files into smaller chunks, distributes them across different servers for redundancy and scalability, and uses a manager to coordinate access and metadata. The key components are:
> 
> 1. **Client**: The entity (user or application) that interacts with the distributed file system to read or write data.
> 2. **Manager (namenode)**: A central coordinator that manages metadata and directs clients to the appropriate servers for data access.
> 3. **ChunkServers (datanodes)**: Servers that store the actual data in the form of chunks. There are multiple ChunkServers (A, B, C in the diagram) for redundancy and load balancing.
> 4. **Chunks**: Small, fixed-size blocks of data that make up a file. Each chunk is replicated across multiple ChunkServers for fault tolerance.

> [!note]+ Non-functional requirements
> **Fault tolerance**: The system should continue to function despite any node failures.
>     Data replication across multiple ChunkServers ensures that the system can tolerate server failures. If ChunkServer A fails, chunks like 5246 can still be accessed from ChunkServer B or C.
> 
> **Scalability: **The system should be able to scale to huge volumes of stored information.
>     The system can scale to handle petabytes of data by adding more ChunkServers. The Manager only handles metadata, so it doesn’t become a bottleneck for data transfer.
> 
> > [!note]+ **Optimized for batch operations:** 
> > The system should be optimized for use-cases that involve batch operations, such as applications that perform processing and analysis of huge datasets. This implies that *throughput* is more important than *latency*, and most of the files are expected to be mutated by appending data rather than overwriting existing data.

> [!note]+ Architecture
> ![](images/distributed-file-system-hdfs-gfs-01.png)
> 
> A GFS cluster consists of a single **master node** and multiple **chunk server nodes**.
> 
> - Chunk server nodes store and serve the data of the files.
> - Master node maintains the file system metadata, informing clients about which chunk servers store a specific part of a file and performing necessary administration tasks, such as garbage collection of orphaned chunks or data migration during failures.
> - The master node is not involved in the transfer of file data to ensure good performance and scalability.
> 

> [!note]+ Potential challenges
> **Manager as a Single Point of Failure**:
> • If the Manager fails, the entire system becomes unusable because clients cannot locate their data. Real-world systems often have a secondary Manager or use distributed metadata to mitigate this.**Consistency**:
> • Ensuring consistency across replicas can be challenging, especially during failures or network partitions. The system might need mechanisms like quorum-based reads/writes to ensure data consistency.**Storage Overhead**:
> • A replication factor of 3 means that each chunk takes up three times the storage space. This trade-off between reliability and storage efficiency needs to be carefully managed.
> 
> - **Manager as a Single Point of Failure**:
>     - • If the Manager fails, the entire system becomes unusable because clients cannot locate their data. Real-world systems often have a secondary Manager or use distributed metadata to mitigate this.
> - **Consistency**:
>     - • Ensuring consistency across replicas can be challenging, especially during failures or network partitions. The system might need mechanisms like quorum-based reads/writes to ensure data consistency.
> - **Storage Overhead**:
>     - • A replication factor of 3 means that each chunk takes up three times the storage space. This trade-off between reliability and storage efficiency needs to be carefully managed.

> [!note]+ Partitioning and replication
> Each file is divided into fixed-size chunks, identified by an immutable and globally unique 64-bit chunk handle assigned by the manager during chunk creation.
> 
> Chunk servers store chunks on local disks as regular files. The system employs both partitioning and replication:
> 
> - Partitions files across different chunk servers.
> - Replicates each chunk on multiple chunk servers.
> 
> The former improves *performance* and the latter improves *availability* and *data reliability*.

> [!note]+ Network topology, Balancing disk and network bandwidth
> The system considers the network topology of a data center, which usually consists of multiple racks of servers. This has several implications, e.g., bandwidth into or out of a rack may be less than the aggregate bandwidth of all the  machines within the rack, and a failure of a single shared resource in a rack (a network switch or power circuit) can essentially bring all the  machines of the rack down.
> 
> When GFS creates a new chunk and places its initially empty replicas, a manager tries to use chunk servers with below-average disk space utilization. It also tries to use chunk servers with low numbers of recent creations since that can reliably predict imminent heavy write traffic. In this way, the manager attempts to balance disk and network bandwidth utilization across the cluster.

> [!note]+ Placing replicas: 
> When deciding where to place the replicas, the master also follows a chunk replica placement policy that is configurable. By default, it will attempt to store two replicas at two different nodes that reside in the same rack while storing the third replica at a node that resides in a separate rack. This process is a trade-off between high *network bandwidth* and *data reliability*.

> [!note]+ Creating files
> The manager node maintains the metadata about the filesystem. As a result, an operation that  creates a file needs only to contact the manager node, which creates the file locally.
> 
> The manager node uses locking while creating new files to handle the concurrent requests safely. More specifically, a read lock is acquired on the directory  name, and a write lock is acquired on the file name.
> 

> [!note]+  Client
> Clients cache the metadata for chunk locations locally, so they only have to contact the manager for new chunks or when the cache has expired.
> 
> During the migration of chunks due to failures, clients organically request fresh data from the manager when they realize the old chunk servers cannot serve the datafor the specified chunk anymore.
> 
> The client communicates with the **Manager** to get metadata about where the data chunks are stored.
> 
> Once the client knows the locations of the chunks (e.g., which ChunkServers hold the data), it directly interacts with the ChunkServers to read or write data, bypassing the Manager for actual data transfer. This reduces the load on the Manager and improves scalability.

> [!note]+ Manager
> The manager storing metadata:
> 
> - the file and chunk namespaces
> - the mapping from files to chunks
> - the chunk locations
> 
> The Manager does not store the actual data; it only keeps track of where the data resides. This makes the Manager a critical component—if it fails, the system cannot locate the data. To mitigate this, real-world systems often have a secondary Manager or backup mechanisms for the metadata.
> 
> The namespaces and the mappings are also kept persistent by logging mutating operations (e.g. file creation, renaming etc.) to an operation log that is stored on the master’s local disk and replicated on remote machines
> 
> ![](images/distributed-file-system-hdfs-gfs-02.png)

> [!note]+ Chunk
> Files in the distributed file system are split into smaller, fixed-size chunks (e.g., 64 MB or 128 MB in systems like HDFS). This allows for parallel processing and efficient storage.Each chunk is assigned a unique identifier (e.g., 1362, 5246, 8257, etc.).Chunks are replicated across multiple ChunkServers to ensure fault tolerance. For example:
> 
> • Chunk 5246 is stored on ChunkServer A, B, and C.
> • Chunk 8257 is stored on ChunkServer A and C.The replication factor (number of copies of each chunk) is typically configurable. A replication factor of 3 (as seen for chunk 5246) is common in many distributed file systems to balance reliability and storage overhead.
> 
> - Files in the distributed file system are split into smaller, fixed-size chunks (e.g., 64 MB or 128 MB in systems like HDFS). This allows for parallel processing and efficient storage.
> - Each chunk is assigned a unique identifier (e.g., 1362, 5246, 8257, etc.).
> - Chunks are replicated across multiple ChunkServers to ensure fault tolerance. For example:
>     - • Chunk 5246 is stored on ChunkServer A, B, and C.
>     - • Chunk 8257 is stored on ChunkServer A and C.
> - The replication factor (number of copies of each chunk) is typically configurable. A replication factor of 3 (as seen for chunk 5246) is common in many distributed file systems to balance reliability and storage overhead.

> [!note]+ Chunk server
> The ChunkServers, labeled as **datanodes**, are the workhorses of the system. They store the actual data in the form of chunks.Each ChunkServer holds multiple chunks, and each chunk is typically replicated across multiple ChunkServers for fault tolerance. For example:
> 
> • **ChunkServer A** stores chunks 1362, 5246, and 8257.
> • **ChunkServer B** stores chunks 5246, 1382, and 4368.
> • **ChunkServer C** stores chunks 8257, 5246, and 7467.The replication ensures that if one ChunkServer fails, the data can still be retrieved from another server. In the diagram, chunk 5246 is stored on all three ChunkServers (A, B, C), indicating a replication factor of 3 for that chunk.ChunkServers periodically report their status to the Manager, informing it of the chunks they hold and their health. If a ChunkServer fails, the Manager can re-replicate the missing chunks to other servers to maintain the desired replication factor.
> 
> - The ChunkServers, labeled as **datanodes**, are the workhorses of the system. They store the actual data in the form of chunks.
> - Each ChunkServer holds multiple chunks, and each chunk is typically replicated across multiple ChunkServers for fault tolerance. For example:
>     - • **ChunkServer A** stores chunks 1362, 5246, and 8257.
>     - • **ChunkServer B** stores chunks 5246, 1382, and 4368.
>     - • **ChunkServer C** stores chunks 8257, 5246, and 7467.
> - 
> - 
> - 
> - The replication ensures that if one ChunkServer fails, the data can still be retrieved from another server. In the diagram, chunk 5246 is stored on all three ChunkServers (A, B, C), indicating a replication factor of 3 for that chunk.
> - ChunkServers periodically report their status to the Manager, informing it of the chunks they hold and their health. If a ChunkServer fails, the Manager can re-replicate the missing chunks to other servers to maintain the desired replication factor.

> [!note]+ Create operation
> The Client sends a request to the Manager: “Create a new file called report.pdf.”
> 
> The Manager creates an entry for report.pdf in its file-to-chunk mapping.Since the file is empty (no data has been written yet), it has no chunks associated with it.The Manager’s metadata now includes:
> • report.pdf: [] (empty list of chunks)The Manager confirms to the Client: “File report.pdf has been created.”
> 
> - The Manager creates an entry for report.pdf in its file-to-chunk mapping.
> - Since the file is empty (no data has been written yet), it has no chunks associated with it.
> - The Manager’s metadata now includes:
>     - • report.pdf: [] (empty list of chunks)
> - The Manager confirms to the Client: “File report.pdf has been created.”

> [!note]+ Read operation
> **Client Requests the File**:
> • The Client sends a request to the Manager: “I want to read document1.txt.”**Manager Provides Metadata**:
> • The Manager looks up document1.txt in its metadata.
> • It finds that document1.txt consists of chunks 1362 and 5246.
> • It checks the locations of these chunks:
>     ◦ Chunk 1362: ChunkServer A, B
>     ◦ Chunk 5246: ChunkServer A, B, C
> • The Manager responds to the Client with this information: “Chunk 1362 is on ChunkServer A and B; Chunk 5246 is on ChunkServer A, B, and C.”**Client Contacts ChunkServers**:
> • The Client decides which ChunkServers to contact based on factors like network latency, server load, or proximity.
> • For chunk 1362, it might choose ChunkServer A (since it’s available on A and B).
> • For chunk 5246, it might choose ChunkServer C (since it’s available on A, B, and C, and C might be less busy).
> • The Client sends requests to:
>     ◦ ChunkServer A: “Give me chunk 1362.”
>     ◦ ChunkServer C: “Give me chunk 5246.”**ChunkServers Send Data**:
> • ChunkServer A sends chunk 1362 to the Client.
> • ChunkServer C sends chunk 5246 to the Client.**Client Reassembles the File**:
> • The Client receives the chunks and reassembles them in the correct order (1362 followed by 5246) to reconstruct document1.txt.
> 
> - **Client Requests the File**:
>     - • The Client sends a request to the Manager: “I want to read document1.txt.”
> - **Manager Provides Metadata**:
>     - • The Manager looks up document1.txt in its metadata.
>     - • It finds that document1.txt consists of chunks 1362 and 5246.
>     - • It checks the locations of these chunks:
>         - ◦ Chunk 1362: ChunkServer A, B
>         - ◦ Chunk 5246: ChunkServer A, B, C
>     - • The Manager responds to the Client with this information: “Chunk 1362 is on ChunkServer A and B; Chunk 5246 is on ChunkServer A, B, and C.”                
> - **Client Contacts ChunkServers**:
>     - • The Client decides which ChunkServers to contact based on factors like network latency, server load, or proximity.
>     - • For chunk 1362, it might choose ChunkServer A (since it’s available on A and B).
>     - • For chunk 5246, it might choose ChunkServer C (since it’s available on A, B, and C, and C might be less busy).
>     - • The Client sends requests to:
>         - ◦ ChunkServer A: “Give me chunk 1362.”
>         - ◦ ChunkServer C: “Give me chunk 5246.”
> - **ChunkServers Send Data**:
>     - • ChunkServer A sends chunk 1362 to the Client.
>     - • ChunkServer C sends chunk 5246 to the Client.
> - **Client Reassembles the File**:
>     - • The Client receives the chunks and reassembles them in the correct order (1362 followed by 5246) to reconstruct document1.txt.

> [!note]+ Write operation
> For example, the applications can operate based on byte offsets of files. The client library can translate these byte offsets to the associated chunk index and communicate with the manager to retrieve the chunk handle for the provided chunk index as well as the location of associated chunk servers. Finally, it contacts the appropriate chunk server (most likely the closest one) to retrieve the data.
> 
> File namespace mutations are atomic and linearizable. This is achieved by executing this operation in a single node, the manager node. The operation log defines a total global order for these operations. The manager node also uses **read-write locks** on the associated namespace nodes to perform proper serialization on any concurrent writes.
> 
> 1. **Client Prepares the Data**:
>     - The Client splits the 100 MB of data into chunks:
>         - First chunk: 64 MB (chunk ID 9991, assigned by the Manager).
>         - Second chunk: 36 MB (chunk ID 9992, assigned by the Manager).
> 2. **Client Requests Chunk Allocation**:
>     - The Client contacts the Manager: “I need to write two chunks for report.pdf.”
>     - The Manager assigns new chunk IDs (9991 and 9992) and selects ChunkServers to store them, ensuring replication (let’s assume a replication factor of 3).
>     - The Manager decides:
>         - Chunk 9991: Store on ChunkServer A, B, C.
>         - Chunk 9992: Store on ChunkServer B, C, A.
>     - The Manager updates its metadata:
>         - report.pdf: [9991, 9992]
>         - Chunk 9991: ChunkServer A, B, C
>         - Chunk 9992: ChunkServer B, C, A
>     - The Manager tells the Client: “Store chunk 9991 on A, B, C; store chunk 9992 on B, C, A.”
> 3. **Client Writes Data to ChunkServers**:
>     - The Client writes the chunks to the assigned ChunkServers, often using a pipeline for replication to optimize network usage.
>     - For chunk 9991:
>         - The Client sends the 64 MB chunk to ChunkServer A.
>         - ChunkServer A forwards the data to ChunkServer B, and B forwards it to ChunkServer C (pipeline replication).
>         - All three ChunkServers (A, B, C) store chunk 9991.
>     - For chunk 9992:
>         - The Client sends the 36 MB chunk to ChunkServer B.
>         - ChunkServer B forwards the data to ChunkServer C, and C forwards it to ChunkServer A.
>         - All three ChunkServers (B, C, A) store chunk 9992.
>     - Each ChunkServer confirms to the Client that the write is complete.
> 4. **Client Confirms to Manager**:
>     - The Client informs the Manager: “The write operation for chunks 9991 and 9992 is complete.”
>     - The Manager finalizes the metadata update, ensuring the new chunks are officially part of report.pdf.
> 
> ### Key Points:
> 
> - The Manager assigns chunk IDs and decides where to store each chunk, ensuring replication.
> - The Client writes data directly to the ChunkServers, and the ChunkServers handle replication (often in a pipeline to reduce network load).
> - If a ChunkServer fails during the write, the Manager can reassign the chunk to another server and initiate re-replication.
> 
> ![](images/distributed-file-system-hdfs-gfs-03.png)

> [!note]+ Delete operation
> Delete operations are also executed initially at the manager node only. The manager node makes use of the same locking scheme as when creating a file. Instead of completely removing the file, the manager node moves it into a hidden namespace where it can still be accessed (and undeleted) until it’s been permanently deleted. After a specific period of time, if the file still remains in this namespace, it is permanently removed, and all the associated references to chunks, etc. The actual content of the chunks is removed by the chunk servers lazily later on through a process of garbage collection.

> [!note]+ Consistency
> > [!note]+ A region within the file
> > A file region is **consistent** if all clients will always see the same data, regardless of the replica they read from.
> > 
> > A region is defined after a file data mutation if it is consistent and clients will see what the mutation writes in its entirety.
> > 
> > A region can be:
> > 
> > - **Defined and consistent:** When a mutation succeedswithout interference from concurrent writes, the affected region is defined. All clients will always see what the mutation has written.
> > - **Undefined but consistent:** Concurrent successfulmutations leave the region undefined but consistent. All the clients see the same data, but it may not reflect what any one mutation has
> > written. Typically, it consists of mingled fragments from multiplemutations.
> > - **Both inconsistent and undefined:** A failed mutation makes the region inconsistent. Different clients may see different data at times.
> > ![](images/distributed-file-system-hdfs-gfs-04.png)
> > ![](images/distributed-file-system-hdfs-gfs-05.png)
> > ![](images/distributed-file-system-hdfs-gfs-06.png)
> 
> > [!note]+ Mutation
> > - HDFS supports only a single writer at a time.
> > - It supports only append (and not overwrite) operations.
> > - It also does not provide a record append operation, since there are no concurrent writes.
> > - It handles partial failures in the replication pipeline a bit differently, removing failed nodes from the replica set completely to ensure file content is the same in all replicas.

> [!note]+ how to  handles the partitioning and replication of data
> GFS manages the partitioning and replication of data by dividing it into fixed-size chunks, typically 64 MB or 128 MB, and replicating each chunk across multiple chunk servers. This approach ensures fault tolerance and data durability. The system dynamically adjusts the number of replicas based on server availability and load, maintaining data availability and reliability. 