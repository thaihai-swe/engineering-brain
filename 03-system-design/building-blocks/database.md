---
---
# database
> [!note]+ Compare SQL and No-SQL
> | Characteristics | SQL Databases | NoSQL Database |
> | --- | --- | --- |
> | Data volume | A relational database is best suited for storing data that doesn’t fit in memory. | NoSQL databases are also good for storing data that’s larger than memory. |
> | Data schema | A relational database is good for data that has a predefined schema. | A NoSQL database is most useful when we need to store data that doesn’t have a predefined schema. |
> | Data processing | A relational database is most useful when we need to perform complex queries on our data. Also, it’s best for applications where most operations are full table scans. | A NoSQL database is best for when most operations are MapReduce jobs. |
> | Data access | A relational database is best for random read/write access. | A NoSQL database is best for sequential read/write access. |

> [!note]+ Why dont use file storage instead of database - Limitation of database
> - We can’t offer concurrent management to separate users accessing the storage files from different locations.
> - We can’t grant different access rights to different users.
> - How will the system scale and be available when adding thousands of entries?
> - How will we search content for different users in a short time?
> 
> ![](images/database-08.png)

> [!note]+ SQL and No-SQL
> | **Relational Database** | **Non-relational Database** |
> | --- | --- |
> | If the data to be stored is structured | If the data to be stored is unstructured |
> | If ACID properties are required | If there’s a need to serialize and deserialize data |
> | If the size of the data is relatively small and can fit on a node) | If the size of the data to be stored is large |

> [!note]+ Replication
> Replication means keeping a copy of the same data on multiple machines that are connected via a network. Replication means having multiple copies of the exact same data in multiple nodes so that failure in one or more does not necessarily impact the system operation.
> 
> > [!note]+ Advantages:
> > - **High availability**
> > - **Load distribution**: The database can redistribute the read and write queries to multiple host machines, thus preventing the load on single host machines.
> > - **Reduced latency**: The replicated host machines can be placed geographically closer to the user, thus reducing the latency on the end user.
> 
> ![](images/database-01.png)
> 
> Sync: what if one of the followers crashes and cannot report success? Unfortunately, in this case, that particular write-request cannot succeed and the leader will have to block all writes until the follower is back. This is a major bottleneck of synchronous replication
> 
> > **Note**: In a hybrid approach, one or a few nodes are made synchronous, whereas other nodes are asynchronous. This means a write-request is successful as soon as a fixed number of followers have processed the write on their sides. Other followers can process it asynchronously.
> 
> > [!note]+ Handle temporary follower outages
> > - Each follower has a log in its storage. The log keeps all the data changes from the leader.
> > - When a follower comes back after a temporary outage, it can look up its log and decide from which point the follower needs to begin catching up.
> > - The follower then requests corresponding changes from the leader and recovers from the outage.
> 
> > [!note]+ Handle temporary leader outages
> > - Promote a follower 
> > - Route write-request
> 
> > [!note]+ **Primary-secondary (single leader) replication**
> > In **primary-secondary replication,** data is replicated across multiple nodes. One node is designated as the primary. It’s responsible for processing any writes to data stored on the cluster. It also sends all the writes to the secondary nodes and keeps them in sync.
> > 
> > Primary-secondary replication is appropriate when our workload is read-heavy. To better scale with increasing readers, we can add more followers and distribute the read load across the available followers. However, replicating data to many followers can make a primary bottleneck. Additionally, primary-secondary replication is inappropriate if our workload is write-heavy.
> > 
> > Another advantage of primary-secondary replication is that it’s read resilient. Secondary nodes can still handle read requests in case of primary node failure. Therefore, it’s a helpful approach for read-intensive applications.
> > 
> > Replication via this approach comes with inconsistency if we use asynchronous replication. Clients reading from different replicas may see inconsistent data in the case of failure of the primary node that couldn’t propagate updated data to the secondary nodes. So, if the primary node fails, any missed updates not passed on to the secondary nodes can be lost.
> > 
> > | Advantages | Disadvantages |   |
> > | --- | --- | --- |
> > | Simple to understand and implement | The process of failing over to a follower node when the leader node crashes, is not instant. This may create some downtime and also introduce the risk of errors |   |
> > | It is scalable for read-heavy workloads, because the capacity for reading requests can be increased by adding more read replicas | It is not very scalable for write-heavy workloads, because a single node (the leader)’s capacity determines the capacity for writes |   |
> > |   | Scaling the read capacity by adding more follower nodes can create a bottleneck in the network bandwidth of the leader node, if there’s a large number of followers listening for updates |   |
> > |   | Has some limitations in terms of performance, scalability, and availability. |   |
> > 
> > ![](images/database-02.png)
> > 
> > ![](images/database-04.png)
> > 
> 
> > [!note]+ **Multi-leader replication**
> > As discussed above, single leader replication using asynchronous replication has a drawback. There’s only one primary node, and all the writes have to go through it, which limits the performance. In case of failure of the primary node, the secondary nodes may not have the updated database.
> > 
> > **Multi-leader replication** is an alternative to single leader replication. There are multiple primary nodes that process the writes and send them to all other primary and secondary nodes to replicate. This type of replication is used in databases along with external tools like the Tungsten Replicator for MySQL.
> > 
> > This kind of replication is quite useful in applications in which we can continue work even if we’re offline—for example, a calendar application in which we can set our meetings even if we don’t have access to the internet. Once we’re online, it replicates its changes from our local database (our mobile phone or laptop acts as a primary node) to other nodes.
> > 
> > ![](images/database-03.png)
> > 
> > ![](images/database-05.png)

> [!note]+ Partitioning
> ![](images/database-06.png)
> 
> Vertical
> 
> Horizontal (range, hash)

> [!note]+ Centralize and distributed
> |   | Centralize | Distributed |
> | --- | --- | --- |
> | Advantages | Data maintenance, such as updating and taking backups of a centralized database, is easy. |  It’s fast and easy to access data in a distributed database because data is retrieved from the nearest database shard or the one frequently used. |
> |   | Provide stronger consistency and ACID transactions | Data with different **levels of distribution transparency** can be stored in separate places. |
> |   | Provide a much simpler programming model for the end programmers | Intensive transactions consisting of queries can be divided into multiple optimized subqueries, which can be processed in a parallel fashion. |
> |   | It’s more efficient for businesses that have a small amount of data to store that can reside on a single node |   |
> | Disadvantage | Can slow down, causing high latency for end users, when the number of queries per second accessing the centralized database is approaching single-node limits. | It’s difficult to maintain consistency of data across sites in the distributed database, and it requires extra measures. |
> |   | Has a single point of failure. Because of this, its probability of not being accessible is much higher. | Updations and backups in distributed databases take time to synchronize data. |
> |   |   | • Relations are partitioned vertically or horizontally among different nodes. Therefore, operations such as joins need to reconstruct complete relations by carefully fetching data. These operations can become much more expensive and complex. |

> [!note]+ Strong/Eventual consistency
> > [!note]+ Strong consistency
> > *Strong consistency* simply means the data has to be strongly consistent at all times; all the server nodes across the world should contain the same value of an entity at any point in time.  
> > 
> > If a system guarantees strong consistency, then all the nodes will always have the exact same copy of the data when a read request is fired at any point in time. So if there are 5 nodes in the cluster, it does not matter which node is hit for fetching data from the system. All nodes are capable of serving the latest version of the data.
> > 
> > ![](images/database-07.png)
> 
> > [!note]+ Eventual consistency
> > In this model, at any given point in time, the same read request may result in two different results if sent to two different followers. There is no guarantee that stale data won’t be returned. But the expectation is that at some point, the nodes will reach a consistent state.
> 
> > [!note]+ Consistency Level
> > Consistency level describes the number of nodes that must acknowledge a read or write before a request is marked as successful. We need to consider two types of consistency levels:
> > 
> > - **Read consistency level** denotes the number of replica nodes that must respond to the read request with the latest data they have.
> > - **Write consistency level** denotes how many replica nodes should acknowledge that the request has been processed on their side.
> 
> Sync(strong consistency) Async(eventual consistency)
> 
> Which one you choose will depend on what your business requires and what your usecases are ⇒ a system may not need to be a completely strong consistent or eventually consistent system. For example, Facebook has a news feed, profiles, events, payments, videos—all these are different services. Not all parts of Facebook have to adopt strong consistency or eventual consistency. Payments and profiles can be strongly consistent, whereas other parts can be eventually consistent.
> 
> - Strong consistency is suitable for systems where data consistency is a must have. Otherwise, most systems tend to choose eventual consistency.
> - Eventual consistency is suitable for systems with the need for high availability.
> - You need to carefully evaluate your business needs and choose the consistency model that suits your use cases.

> [!note]+ CAP 
> **Consistency** means that every successful read request receives the result of the most recent write request. Consistency means that every successful read request will return the result of the most recent write. In fact, this is an oversimplification, because there are many different forms of consistency.
> 
> **Availability** means that every request receives a non-error response, without any guarantees on whether it reflects the most recent write request. The database should always be available to serve read and write requests. But the data returned by the database need not be up to date.
> 
> **Partition tolerance **means that the system can continue to operate despite an arbitrary number of messages being dropped by the network between nodes due to a **network partition**. It is very important to understand that *partition tolerance* is not a property we can abandon. In a distributed system, there is always the risk of a network partition. If this happens, the system needs to decide either to continue operating and compromise *data consistency*, or stop operating and compromise *availability*.
> 
> The CAP theorem states that in case of a network failure, when a few of the system nodes are down, we have to choose between *availability* and *consistency*.
> 
> If we pick **availability**, this means when a few nodes are down, the other nodes are available to the users to perform write operations updating the application data. In this situation, the system is left inconsistent because the nodes that are down don’t get updated with the new data. When they come back online and if a user fetches the data from them, they’ll return the old values they had when they went down.
> 
> If we pick **consistency**, in this scenario, we have to lock down all the nodes for further writes until the nodes that have gone down come back online. This would ensure the strong consistency of the system because all the nodes will have the same entity values.
> 
> Picking between availability and consistency largely depends on our use case and the business requirements. We can’t have both availability and consistency at the same time.
> 
> ![](images/database-10.png)
> 
> We will examine the case where a different node of the system processes each operation. In that case, the system has two options:
> 
> - It can fail one of the operations, and break the *availability* property.
> - It can process both the operations, which will return a stale value from the read and break the *consistency* property.
> 
> It cannot process both of the operations successfully, while also ensuring that the read returns the latest value that is written by the write operation. This is because the results of the write operation cannot be propagated from node A to node B due to the network partition.
> 
> The CAP theorem is really important because it helped establish the basic limitations of all distributed systems.
> 
> The CAP theorem forces designers of distributed systems to make explicit trade-offs between *availability* and *consistency*. Once the engineers become aware of these properties, they choose the appropriate system.
> 
> > [!note]+ Trade-off between latency and consistency
> > When no network partition is present during normal operation, there’s a different trade-off between *latency* and *consistency*.
> > 
> > To guarantee *data consistency*, the system will have to delay write operations until the data has been propagated across the system successfully, thus taking a *latency* hit.
> > 
> > An example of this trade-off is the primary-backup replication scheme. In this setting, the *synchronous replication* approach would favor *consistency* over *latency*. Meanwhile, *asynchronous replication* would reduce *latency* at the cost of *consistency*.
> > 
> > ![](images/database-09.png)
> 
> > [!note]+ How would the system respond based on CAP theorem principles
> > In this scenario, the system prioritizes high Availability and Partition Tolerance due to its design goals. This means that during a network partition, the system will strive to remain operational and accessible, ensuring that users can still access and modify data despite some nodes being isolated. However, this approach leads to a trade-off where Consistency might be compromised. Not all nodes will have the same data at the same time, potentially resulting in “stale” data being served to some users. This is a direct consequence of adhering to the CAP theorem, which posits that a distributed system can only simultaneously guarantee two out of the three properties: Consistency, Availability, and Partition Tolerance.

> [!note]+ **PACELC**
> In the case of a *network partition* (P), the system has to choose between *availability* (A) and *consistency* (C) but *else* (E), when the system  operates normally in the absence of network partitions, the system has to choose between *latency* (L) and *consistency* (C).