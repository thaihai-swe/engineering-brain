---
---
# cache-distributed-cache

> [!note]+ **Definition**
> A **cache** is a **nonpersistent** **storage** area used to keep repeatedly read and written data, which provides the end user with lower latency. Therefore, a cache must serve data from a storage component that is fast, has enough storage, and is affordable in terms of dollar cost as we scale the caching service.
> 
> ![](images/cache-distributed-cache-09.png)
> 
> Implementing caching in a web application means copying frequently accessed data from the database, which is disk-based hardware, and storing it in RAM (random access memory) for quick response.  A cache is a temporary data storage that can serve data faster by keeping data entries in memory. Caches store only the most frequently accessed data
> 
> Caches are generally small, frequently accessed, short-term storage with fast read time
> 
> The number of users increases ⇒ the database queries also increase ⇒ the service providers are overburdened ⇒resulting in slow performance.
> 
> | System Layer | Technology in Use | Usage |
> | --- | --- | --- |
> | Web | HTTP cache headers, web accelerators, key-value store, CDNs, and so on | Accelerate retrieval of static web content, and manage sessions |
> | Application | Local cache and key-value data store | Accelerate application-level computations and data retrieval |
> | Database | Database cache, buffers, and key-value data store | Reduce data retrieval latency and I/O load from database |
> 
> > [!note]+ Data temperature
> > Data can be classified into three temperature regions depending on the access frequency:
> > 
> > - **Hot**: This is highly accessed data.
> > - **Warm**: This is less frequently accessed data.
> > - **Cold**: This is rarely accessed data.

> [!note]+ **Distributed Cache**
> A **distributed cache** is a caching system where multiple cache servers coordinate to store frequently accessed data to provide low-latency access, high throughput, and scalability.. Distributed caches are needed in environments where a single cache server isn’t enough to store all the data. At the same time, it’s scalable and guarantees a higher degree of availability.
> 
> > [!note]+ Why distributed cache
> > When the size of data  required in the cache increases, storing the entire data in one system  is impractical. This is because of the following three reasons:
> > 
> > - It can be a potential single point of failure (SPOF).
> > - A system is designed in layers, and each layer should have it caching mechanism to ensure the decoupling of sensitive data from different layers.
> > - Caching at different locations helps reduce the serving latency at that layer.

> [!note]+ **Redis**
> > [!note]+ Why is it so fast?
> > 1. **In-Memory Storage:** Unlike traditional databases that rely on disks, Redis stores its data entirely in RAM (Random Access Memory). Accessing data from RAM is significantly faster than reading and writing from a disk drive. RAM has much lower latency (access time) and higher throughput (data transfer rate) than disks.
> > 2. **Optimized Data Structures:** Redis uses specialized data structures like hash tables, skip lists, and sorted sets for efficient data storage and retrieval. These structures are designed for fast inserts, lookups, and updates, making them ideal for high-performance applications.
> > 3. **Single-Threaded Model:** This might initially seem counter-intuitive, but Redis utilizes a single-threaded architecture. This simplifies the codebase and eliminates the overhead of managing multiple threads and potential race conditions. While it doesn't leverage all CPU cores, it allows for a streamlined and predictable execution flow, contributing to Redis's stability and performance.
> > 4. **Asynchronous and non-blocking I/O**: Redis employs a non-blocking socket I/O and an event-driven programming model. It can concurrently handle replication, persistence, and client handling without blocking the main thread.
> 
> [https://architecturenotes.co/redis](https://architecturenotes.co/redis)
> 

> [!note]+ **What needs to be cached**
> Taking time/resources (CPU, disk IOPS, network bandwidth,file descriptor
> 
> Reused many time
> 
> Stale data
> 
> 

> [!note]+ Functional and non-functional requirements
> ![](images/cache-distributed-cache-10.png)
> 
> - **High performance**: The primary reason for the cache is to enable fast retrieval of data. Therefore, both the `insert` and `retrieve` operations must be fast.
> - **Scalability:** The cache system should scale horizontally with no bottlenecks on an increasing number of requests.
> - **High availability**: The unavailability of the cache
> will put an extra burden on the database servers, which can also go down at peak load intervals. We also require our system to survive
> occasional failures of components and network, as well as power outages.
> - **Consistency:** Data stored on the cache servers should be consistent. For example, different cache clients retrieving the same data from different cache servers (primary or secondary) should be up
> to date.
> - **Affordability:** Ideally, the caching system should be designed from commodity hardware instead of an expensive supporting
> component within the design of a system.
> 
> ## API design

> [!note]+ **Where to cache**
> In memory(in-process): 
>     Dont need to serilize
>     Insanely fast
>     Suitable for app can share memory during requests
>     Low latency, high frequency, less memory 
>     Use case: configuration, common data that all request need,
> 
> Local file (store file direct on server): store binary or string
>     Need to serialize
>     Fast(depends on disk IO)
>     Suitable for app dont share memory during requests
>     Data size is bigger or native file
>     Use case: static asset, session data
> 
> Remote memory storage
>     Fast but depend on network
>     Scalable
> 
> 

> [!note]+ **Writing policies: The order in which data writing happens has performance implications. **
> > [!note]+ Write through cache
> > The write-through mechanism writes on the cache as well as on the database. Writing on both storages can happen concurrently or one after the other. This **increases the write latency **but **ensures strong consistency** between the database and the cache.
> > 
> > Write-through cache has high write latency because it writes to the database as well as cache.
> > 
> > Similar to `Read-Through`, when a written request occurs, `Write-Through` transfers the writing responsibility to the cache system, and the cache abstraction layer completes the update of cache data and database data.
> > 
> > The main benefit of `Write-Through` is that the application system does not need to consider fault handling and retry logic, and is handed over to the cache abstraction layer to manage the implementation.
> > 
> > It is meaningless to use this strategy directly because this strategy needs to write to the cache first, and then write to the database, which brings extra delay to the write operation.
> > 
> > When `Write-Through` is used in conjunction with `Read-Through`, the advantages of Read-Through can be fully utilized, data consistency can be ensured at the same time, and there is no need to consider how to invalidate the cache settings.
> > 
> > ![](images/cache-distributed-cache-07.png)
> > 
> > In this strategy, the cache sits in line with the database. Every write goes through the cache before updating the database.
> > 
> > This maintains high data consistency between the cache and the database. However, it adds a little latency during the write operations since the data has to be additionally written to the cache. Well, this is a trade-off.
> > 
> > This caching strategy works well for use cases where we need strict data consistency between the cache and the database. It is generally used with other caching strategies to achieve optimized performance.
> > 
> > ![](https://miro.medium.com/v2/resize:fit:1400/1*ZeJT2RtzIKMrg_1hhb7L4A.png)
> > 
> > This strategy reverses the order which `Cache-Aside` fills the cache. Instead of lazy loading to the cache after a cache miss, the data is written to the cache first, and then the cache component writes the data to the database.
> > 
> > **Advantage**
> > 
> > - Cache and database data are always up to date.
> > - Query performance is best because the data to be queried may have already been written to the cache.
> > - Strong consistency between database and cache
> > 
> > **Disadvantage:**
> > 
> > - Increase write latency
> > 
> > **Shortcoming**
> > 
> > - Infrequently requested data is also written to the cache, resulting in a larger and more expensive cache.
> 
> > [!note]+ Write back cache
> > Data is first written to the cache and later synchronized with the primary storage. This reduces the number of write operations but risks data loss if the stock fails before syncing. We should use it in write-heavy places where a slight data loss is acceptable.
> > 
> > **Advantages**:
> > 
> > - Faster writes since cache update is decoupled from the origin (improves write performance).
> > - Reduces load on the origin database for writes.
> > 
> > **Disadvantages**:
> > 
> > - Potential data inconsistency during failures (data might be in cache but not origin).
> > - Requires additional logic to handle retries and ensure eventual consistency (data eventually gets written to the origin).
> > 
> > Although the cache has updated data, inconsistency is inevitable in scenarios where a client reads stale data from the database. However, systems using this strategy will have small writing latency.
> > 
> > Inconsistency may rise because data is written asynchronously to the source of truth(db)
> > 
> > ```mermaid
> > sequenceDiagram
> >     App->>Cache: Write
> >     Cache-->>Database: Async
> > ```
> 
> > [!note]+ Write around cache
> > Data is written directly to the primary storage, bypassing the cache. This strategy is effective when writing is frequent, and reading is less common. We should use it when written data doesn’t need to be immediately read from the cache.
> > 
> > **Advantages:**
> > 
> > - Fastest writes since the only cache is updated (reduces the load on origin).
> > - The database is always up to date and acts as the one source of truth.
> > 
> > **Disadvantages:**
> > 
> > - Data becomes inconsistent (cache holds data not reflected in the origin).
> > - Rarely used due to the high risk of data divergence (stale data in cache).
> > 
> > ```mermaid
> > sequenceDiagram
> >     App->>Database: Write
> >     Cache-->>Database: Async
> > ```

> [!note]+ **Caching dynamic data**
> With caching, we can cache both the static and the dynamic data. Dynamic data changes more often and has an expiry time or a TTL (Time to live). After the TTL ends, the data is purged from the cache, and the newly updated data is stored in it. This process is known as cache invalidation.
> 
> Though the data TTL should be long enough to make effective use of caching, caching won’t help much if the data changes too often, for instance, the price of a stock, the score of a cricket or a baseball match.

> [!note]+ **Caching static data**
> Static data consists of images, font files, CSS, and similar files. It also includes data such as customer data, their name, age, address, social id, photos, etc. This is the kind of data that doesn’t change often and can easily be cached either on the client-side in their browser, CDN or on the server, depending on the sensitivity.

> [!note]+ **Caching strategy**
> ![](images/cache-distributed-cache-01.gif)
> 
> ![](images/cache-distributed-cache-02.jpeg)
> 
> > [!note]+ Reading
> > > [!note]+ Cache aside
> > > ![](images/1-itqaus713sgkd4rkm-4-dg.webp)
> > > 
> > > **Advantage: **
> > > 
> > > - Only the data actually requested by the application is included in the cache, helping to keep the cache size cost-effective.
> > > - It is simple to implement and can get a performance improvement.
> > > 
> > > **Shortcoming**
> > > 
> > > Since data is only loaded into the cache after a cache miss, the response time of the data request for the first call adds some overhead due to the additional cache fill and database query time required.
> > > 
> > > This caching strategy works best with read-heavy workloads. The data that does not get updated too frequently, like customer data (name, account number, etc.) is cached using the cache aside strategy. We can assign a long TTL to this kind of data.
> > > 
> > > **Update data**
> > > 
> > > ![](images/cache-distributed-cache-04.png)
> > > 
> > > **Advantages:**
> > > 
> > > - Simpler implementation. Application logic handles cache updates.
> > > - More granular control over what's cached.
> > > - The cache only holds actively requested data.
> > > 
> > > **Disadvantages:**
> > > 
> > > - Extra database access on cache miss (potentially 3 round trips).
> > > - Data can become stale if the origin isn't updated through the cache.
> > 
> > > [!note]+ Read through cache
> > > Although `read-through` is very similar to `cache-aside`, in `cache-aside` the application is responsible for fetching data from the database and populating the cache.
> > > 
> > > `Read-Through`, on the other hand, shifts the responsibility for fetching the value from the datastore to the cache provider.
> > > 
> > > ![](images/cache-distributed-cache-05.png)
> > > 
> > > ![](https://miro.medium.com/v2/resize:fit:804/1*aBa-Ll-NXM8mcAO9G9gk8A.png)
> > > 
> > > `Read-Through` implements the principle of separation of concerns. The code only interacts with the cache, and the cache component manages the data synchronization between itself and the database.
> > > 
> > > **Advantages:**
> > > 
> > > - Simpler application code, cache handles data retrieval.
> > > - Ensures data consistency (cache and origin are always the same).
> > > 
> > > **Disadvantages:**
> > > 
> > > - More database load on reads (cache might not be hit every time, unnecessary database access).
> > > - Increased complexity of cache and origin have different data formats (data transformation might be needed).
> > 
> 
> > [!note]+ What wrong with cache system
> > - **The Thundering Herd Problem. **When the cache expires, numerous requests bombard the backend simultaneously, overwhelming it. We can solve this problem by implementing staggered cache expiration and using locks or message queues to manage request flow. This will prevent the overload and ensure smooth backend operations. Also, we should not set all cache keys to expire simultaneously. Add a bit of randomness to spread out the load.
> > - **Cache Breakdown. **During intense load, the cache fails, directing all traffic to the database and causing performance bottlenecks. We can solve it by setting optimal cache expiration times, employing rate limiting, and layer caching mechanisms (like in-memory and distributed caches) to distribute the load and protect the backend.
> > - **Cache Crash. **The caching service crashes, causing a complete loss of cached data and direct database querying. To solve this, we can design a resilient caching architecture (cache cluster) with regular backups and a secondary failover cache to ensure continuity and performance stability. We can also implement a circuit breaker mechanism. When the cache fails repeatedly, the application temporarily bypasses it to prevent overloading the database.
> > - **Cache Penetration **happens when queries for non-existent data bypass the cache, increasing database load unnecessarily. We can solve it by adopting a cache-aside pattern, where all data requests check the cache first. We use negative caching to handle missing data efficiently, reducing unnecessary database hits. Also, we can store a placeholder (like "null") for non-existent keys in the cache, preventing unnecessary database queries.
> 
> > [!note]+ Summary
> > # **Analysis of Coherence Problems in Cache-Aside**
> > 
> > The Cache-Aside strategy is the most used in business scenarios. Under this strategy, the client reads the data from the cache first and returns if it hits. Write the data to the cache, so read operations will not cause inconsistencies between the cache and the database.
> > 
> > The focus is on writing operations. Both the database and the cache need to be modified, and there will be a sequence between the two, which may lead to data no longer being consistent. For writing, we need to consider two issues:
> > 
> > - Update the cache first or update the database?
> > - When the data changes, choose to modify the cache (update) or delete the cache (delete)?
> > 
> > Combining these two problems, four scenarios emerge:
> > 
> > - Update the cache first, then update the database.
> > - Update the database first, then update the cache.
> > - Delete the cache first, then update the database.
> > - Update the database first, then delete the cache.
> > 
> > ## **1. Update the cache first, then update the database.**
> > 
> > ![](https://miro.medium.com/v2/resize:fit:1400/1*MjIomYwUaHgK4k_pfDJbew.png)
> > 
> > If the cache is updated first and the database is written fails, the cache is the latest data, the database is the old data, and the cache is dirty data.
> > 
> > After that, other queries will get this data when they come in immediately, but this data does not exist in the database.
> > 
> > Data that doesn’t exist in the database is meaningless to cache and return to the client.
> > 
> > The program directly passes.
> > 
> > ## **2. Update the database first, then update the cache.**
> > 
> > Everything works fine as follows:
> > 
> > - Write the database first, success.
> > - Then update the cache, success.
> > 
> > If the update cache failed.
> > 
> > At this time, let’s infer that if the atomicity of these two operations is broken: what will happen if the first step succeeds and the second step fails?
> > 
> > It will cause the database to be the latest data and the cache to be the old data, resulting in consistency problems.
> > 
> > I will not draw this picture. Similar to the previous picture, just change the positions of Redis and MySQL.
> > 
> > In a high concurrency scenario, if multiple threads write data at the same time and then write to the cache, there will definitely be an inconsistency between the old value of the cache and the latest value of the database.
> > 
> > # **What are the consistent solutions?**
> > 
> > ## ***1. Cache delay double deletion***
> > 
> > - Delete the cache first.
> > - Write database.
> > - Sleep for 500 milliseconds, then delete the cache.
> > 
> > In this way, there will only be a maximum of 500 milliseconds of dirty data read the time. The key is how to determine sleep time?
> > 
> > The purpose of the delay time is to ensure that the read request ends, and the write request can delete the cached dirty data caused by the read request.
> > 
> > Therefore, we need to evaluate the time-consuming of the project’s data reading business logic by ourselves, and add a few hundred milliseconds as the delay time on the basis of the reading time.
> > 
> > ## ***2. Remove cache retry mechanism***
> > 
> > What should I do if the cache deletion fails? For example, if the second deletion of delayed double deletion fails, it means that dirty data cannot be deleted.
> > 
> > Use the retry mechanism to ensure that the cache deletion is successful.
> > 
> > For example, if it retries three times and fails three times, it will record the log to the database and send a warning for manual intervention.
> > 
> > In high concurrency scenarios, it is best to use asynchronous methods for retry, such as sending messages to MQ middleware to achieve asynchronous decoupling.
> > 
> > ![](https://miro.medium.com/v2/resize:fit:1400/1*ntzTYp1NmX9H637gmU1DqA.png)
> > 
> > Step (5) If the deletion fails and the maximum number of retries is not reached, the message will be re-queued until the deletion is successful, otherwise, it will be recorded in the database for manual intervention.
> > 
> > The disadvantage of this scheme is that it causes intrusion into the business code, so there is the next scheme, starting a service that specifically subscribes to the database bin-log to read the data to be deleted and perform the cache deletion operation.
> > 
> > ## ***3. Read bin-log asynchronously delete***
> > 
> > - Update the database.
> > - The database will record the operation information in the bin-log log.
> > - Use canal to subscribe bin-log log to get target data and key.
> > - The cache deletion system obtains canal data, parses the target key, and tries to delete the cache.
> > - If the deletion fails, send the message to the message queue.
> > - The cache deletion system obtains data from the message queue again and performs the deletion operation again.
> > 
> > # **Summary**
> > 
> > The best practice for caching strategies is the Cache Aside Pattern. They are divided into reading caching best practices and writing caching best practices.
> > 
> > Read cache best practice: read the cache first, and return if it hits. Query the database if it misses, and then write to the cache.
> > 
> > Write caching best practices:
> > 
> > - Write the database first, then operate the cache.
> > - Delete the cache directly, instead of modifying it.
> > 
> > Because when the update cost of the cache is very high, it is necessary to access multiple tables for joint calculation, it is recommended to delete the cache directly instead of updating it.
> > 
> > In addition, the operation of deleting the cache is simple, and the side effect is only an increase in a cache miss. It is recommended that you use this strategy.
> > 
> > Under the above best practices, in order to ensure consistency between the cache and the database as much as possible, we can use delayed double deletion.
> > 
> > To prevent deletion from failure, we use an asynchronous retry mechanism to ensure correct deletion. With an asynchronous mechanism, we can send deletion messages to the MQ message middleware, or use a canal to subscribe to MySQL bin-log logs to monitor write requests to delete the corresponding cache.

> [!note]+ **Caching invalidation**
> **Cache invalidation** is the process of removing or updating cache entries when the underlying data changes or becomes stale, ensuring the cache remains consistent with the source of truth (e.g., a database). It’s about **data correctness** and is triggered by changes in the data or predefined rules.
> 
> **Purpose**: Ensure cached data reflects the latest state of the source data to avoid serving outdated or incorrect information.**Trigger**: When the data in the source (e.g., database, API) is updated, deleted, or expires.**Mechanism**: Explicitly mark cache entries as invalid or update them based on application logic or policies.
> 
> - **Purpose**: Ensure cached data reflects the latest state of the source data to avoid serving outdated or incorrect information.
> - **Trigger**: When the data in the source (e.g., database, API) is updated, deleted, or expires.
> - **Mechanism**: Explicitly mark cache entries as invalid or update them based on application logic or policies.
> - **Key Characteristic**: Invalidation is driven by **data staleness** or correctness, not space constraints.
> - **Types of Cache Invalidation**
>     - **Write-Through**: Update the cache immediately when the source data is updated.
>     - **Write-Behind (Write-Back)**: Update the source asynchronously and invalidate/update the cache later.
>     - **Time-Based (TTL)**: Invalidate entries after a fixed duration (e.g., 5 minutes).
>     - **Event-Based**: Invalidate when specific events occur (e.g., a database write).
>     - **Manual Invalidation**: Application explicitly removes or updates cache entries.
> 
> 
> Apart from the eviction of less frequently accessed data, some data residing in the cache may become stale or outdated over time. Such cache entries are invalid and must be marked for deletion.
> 
> Maintaining a time-to-live (TTL) value to deal with outdated cache items.
>     - **Active expiration**: This method actively checks the TTL of cache entries through a daemon process or thread.
>     - **Passive expiration**: This method checks the TTL of a cache entry at the time of access.
> 
> | **Aspect** | **Eviction Policies** | **Cache Invalidation** |
> | --- | --- | --- |
> | **Purpose** | Manage cache capacity by removing items to free space. | Ensure cache data is fresh and consistent with the source. |
> | **Trigger** | Cache is full or near capacity. | Source data changes or cache entry expires. |
> | **Goal** | Optimize resource usage (memory/storage). | Maintain data accuracy and consistency. |
> | **Driven By** | Space constraints. | Data staleness or application logic. |
> | **Examples** | LRU, LFU, FIFO, Random, TTL-based eviction. | Write-through, Write-behind, TTL, Event-based. |
> | **Decision Criteria** | Usage patterns (e.g., recency, frequency). | Data updates or expiration rules. |
> | **Impact** | Removes data regardless of its validity. | Removes or updates data to reflect source changes. |
> | **Example** | Evict least recently used item when cache is full. | Invalidate a user’s profile cache after an update. |
> | **Overlap with TTL** | TTL can act as an eviction policy if space is tight. | TTL is primarily for invalidation to prevent staleness. |
> 
> ---
> 

> [!note]+ **Cache eviction policies:**
> **Eviction policies** determine which items to remove from a cache when it reaches its capacity (e.g., when memory or storage is full) to make room for new data. They are primarily about **resource management** and are triggered automatically by the cache’s size constraints.
> 
> - **Purpose**: Manage limited cache space by deciding which entries to evict when adding a new item would exceed capacity.
> - **Trigger**: When the cache is full (or near full) and a new item needs to be added.
> - **Mechanism**: Based on heuristics or algorithms that prioritize which data is least likely to be needed soon.
> - **Key Characteristic**: Eviction is driven by **space constraints**, not data correctness.
> 
> The cache does not have a vast amount of space like a database. Also, in the case of stale data, we may need to remove them from the cache. So, cache eviction policies are important factors to consider while designing a cache. Below we may check some of the most common cache eviction policies:
> 
> 1. **First In First Out (FIFO):** In this policy, the cache behaves in the same way as a [queue](https://en.wikipedia.org/wiki/FIFO_(computing_and_electronics)). The cache evicts the data that is accessed first. It does not consider how often or how many times it was accessed before.
> 2. **Last In First Out (LIFO):** This one is the opposite of the FIFO technique. The cache removes data that is most recently added. Again no consideration of how many times that data is accessed.
> 3. **Least Recently Used (LRU):** In this policy, the cache discards the least recently used data. If data is not used recently, we assume there is less chance of them being called, so removing them provides options for more recent data in the cache. Can be a good choice for social media services where recently uploaded content will likely get the most views.
> 4. **Least Frequently Used (LFU):** Here, we need to count how often a cache item is accessed. Those that have the least use frequency are discarded first. It is a notion that the least used data are wasting space of cache. So, remove them and update the cache with fresh data.
> 5. **Most recently used (MRU)**
> 6. **Most frequently used (MFU)**
> 7. **Random Selection:** Here, the system randomly selects a data item from the cache and removes it to make the cache space when necessary. When the cache is almost full, this policy can be used. Otherwise, randomly you might remove the data item which is most needed.
> 8. **TTL-Based (Time-To-Live)**: Evict items that have expired after a fixed duration (though this overlaps with invalidation in some cases).
> 
> ![](images/cache-distributed-cache-11.gif)
> 
> Eviction policy is something that depends on the system that you are designing. According to the requirements, we may select an eviction policy for the system.The choice of each of these algorithms depends on the system the cache is being developed for. Cold data frequently gets evicted from the cache and gets replaced with hot or warm data. The following image shows the spectrum of data temperatures:
>     - **Hot**: This is highly accessed data.
>     - **Warm**: This is less frequently accessed data.
>     - **Cold**: This is rarely accessed data.

> [!note]+ **Requirement**
> > [!note]+ Functional
> > - **Insert data:** The user of a distributed cache system must be able to insert an entry to the cache.
> > - **Retrieve data:** The user should be able to retrieve data corresponding to a specific key.
> 
> > [!note]+ Non functional
> > - **High performance**: The primary reason for the cache is to enable fast retrieval of data. Therefore, both the `insert` and `retrieve` operations must be fast.
> > - **Scalability:** The cache system should scale horizontally with no bottlenecks on an increasing number of requests.
> > - **High availability**: The unavailability of the cache will put an extra burden on the database servers, which can also go down at peak load intervals. We also require our system to survive occasional failures of components and network, as well as power outages.
> > - **Consistency:** Data stored on the cache servers should be consistent. For example, different cache clients retrieving the same data from different cache servers (primary or secondary) should be up to date.
> > - **Affordability:** Ideally, the caching system should be designed from commodity hardware instead of an expensive supporting component within the design of a system.

> [!note]+ **High-level design**
> ![](images/cache-distributed-cache-06.png)
> 
> - **Flow**
>     - The client’s requests reach the service hosts through the load balancers where the cache clients reside.
>     - Each cache client uses consistent hashing to identify the cache server. Next, the cache client forwards the request to the cache server maintaining a specific shard.
>     - Each cache server has primary and replica servers. Internally, every server uses the same mechanisms to store and evict cache entries.
>     - Configuration service ensures that all the clients see an updated and consistent view of the cache servers.
>     - Monitoring services can be additionally used to log and report different metrics of the caching service.
> - **Cache client**: This library resides in the service application servers. It holds all the information regarding cache servers. The cache client will choose one of the cache servers using a hash and search algorithm for each incoming `insert` and `retrieve` request. All the cache clients should have a consistent view of all the cache servers. Also, the resolution technique to move data to and from the cache servers should be the same. Otherwise, different clients will request different servers for the same data.
> - **Cache servers**: These servers maintain the cache of the data. Each cache server is accessible by all the cache clients. Each server is connected to the database to store or retrieve data. Cache clients use TCP or UDP protocol to perform data transfer to or from the cache servers. However, if any cache server is down, requests to those servers are resolved as a missed cache by the cache clients.
> 

> [!note]+ Q&A
> > [!note]+ The API design of the distributed cache looks exactly like the key-value store. What are the possible differences between a key-value store and a distributed cache?
> > - Key-value stores need to durably store data (persistence). A cache is used in addition to persistent storage to increase reading performance.
> > - A cache serves data from the RAM. A key-value store writes data to non-volatile storage.
> > - Key-value stores are robust and should survive failures. However, caches can crash and be populated from scratch after recovery.
> > 
> 
> > [!note]+ You are designing a cache system for a financial service application that needs to ensure strong consistency between the cache and database. Which *write strategy* should you use, and why?
> Write-through cache should be used, as it ensures that every write operation is immediately reflected in both the cache and the database, ensuring consistency. This is critical in financial applications where data consistency is paramount to avoid discrepancies between the cache and the database.
> 

![](images/cache-distributed-cache-08.png)