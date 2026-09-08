---
---
# shared-counter
> [!note]+ Definition
> How will we handle millions of write requests coming against the likes on thousands of tweets per minute? The challenge is that writing takes more time than reading, and concurrent activity makes this problem harder. As the number of concurrent writes increases for some counter (which might be a variable residing in a node’s memory), the lock contention increases non-linearly. After some point, we might spend most of the time acquiring the lock so that we could safely update the counter.
> 
> For instance, an image is posted on a Facebook page that has millions of followers, and the post’s likes rapidly increase after each millisecond. Here, it might be easy to count the likes for this single image, but what will we do when thousands of such images or videos are uploaded simultaneously by many celebrities, each with millions of followers. This problem is known as the **heavy hitters problem**.
> 
> Sharded counters solved significant issues, including the heavy hitters and Top K problems, that are very common in large-scale applications.

> [!note]+ High level
> > [!note]+ Problem
> > A single counter for each tweet posted by a celebrity is not enough to handle millions of users. The solution to this problem is a **sharded counter**, also known as a distributed counter, where each counter has a specified number of shards as needed. These shards run on different computational units in parallel. We can improve performance and reduce contention by balancing the millions of write requests across shards.
> > 
> > ![](images/shared-counter-06.png)
> 
> API: 
> > [!note]+ Create
> > | **Parameter** | **Description** |
> > | --- | --- |
> > | `counter_id` | It represents the unique ID of the counter. The caller of this API can use a sequencer to get a unique identifier. See the lesson on sequencer building blocks for more details. |
> > | `number_of_shards` | It specifies the number of shards for the counter. |
> > 
> > The `\createCounter` API is used when a user posts something on social media. For instance, if a user posts a tweet on Twitter, the application server calls the `\createCounter` API
> > 
> > To find an appropriate value for `number_of_shards`, we can use the following heuristics:
> > 
> > - The `followers_count` parameter denotes the followers’ count of the user who posts a tweet.
> > - The `post_type` parameter specifies whether the post is public or protected. Protected tweets are for the followers only, and in this case, we have a better predictor of the number of shards.
> 
> > [!note]+ Write
> > The `\writeCo.unter` API is used when we want to increment (or decrement) a counter. In reality, a specific shard of the counter is incremented or decremented, and our service makes that decision based on multiple factors. The `\writeCounter` API is used when we want to increment (or decrement) a counter. In reality, a specific shard of the counter is incremented or decremented, and our service makes that decision based on multiple factors,
> > 
> > | **Parameter** | **Description** |
> > | --- | --- |
> > | `counter_id` | It is the unique identifier (provided at the time of counter creation). |
> > | `action_type` | It specifies the intended action (increment or decrement value of the counter). We extract the required information about the counter from our data store. |
> 
> > [!note]+ Read
> > The `\readCounter` API is used when we want to know the current value of the counter. Our system fetches appropriate information from the datastore to collect value from all shards.
> 
> ![](images/shared-counter-01.png)
> 

> [!note]+ Detail design
> - How many shards should be created against each new tweet?
> - How will the shard value be incremented for a specific tweet?
> - What will happen in the system when read requests come from the end users?

> [!note]+ Shared counter creation
> The system creates multiple counters for each newly created post by the user
>     Like counter
>     Reply counter
>     View counter
> 
> How does the system decide the number of shards in each counter? The number of shards is critical for good performance. If the shard count is small for a specific write workload, we face high write contention, which results in slow writes. On the other hand, if the shard count is too high for a particular write profile, we encounter a higher overhead on the read operation. The reason for slower reads is because of the collection of values from different shards that might reside on different nodes inside geographically distributed data centers. The reading cost of a counter value rises linearly with the number of shards because the values of all shards of a respective counter are added. The writes scale linearly as we add new shards due to increasing requests. Therefore, there is a trade-off between making writes quick versus read performance
> 
> Many human-centered activities often have a long-tailed activity pattern, where many people are concentrated on a relatively small set of activities. Perhaps shortened attention spans might be playing a role here. It means that after some time, the flurry of likes will die down, and we might not need as many shards now for a counter as were once needed. Similarly, our initial prediction for future writes might turn out to be wrong, and we might need more shards to handle write requests. We require that our system can dynamically expand or shrink the number of shards based on the current need.
> 
> We need to monitor the write load for all the shards to appropriately route requests to specific shards, possibly using load balancers. Such a feedback mechanism can also help us decide when to close down some of the shards for a counter and when to add additional shards. This process does not only provide good performance for the end user but also utilizes our resources at near-optimal levels.
> 
> ![](images/shared-counter-05.png)

> [!note]+ Burst of writing requests
> > [!note]+ Round-robin
> > Usually, round-robin work allocation either overloads or underutilizes resources because scheduling is done without considering the current load conditions. However, if each request is similar (and roughly needs the same time to serve), a round-robin approach can be used and is attractive for its simplicity.
> > 
> > ![](images/shared-counter-03.png)
> > 
> > 
> > 
> > 
> > 
> 
> > [!note]+ Random selection
> > Choose a server or shard for each incoming request based on a random algorithm. This method is simple and does not require keeping track of the state of each server. However, like round-robin it does not consider the current load on each server
> > 
> > The challenge with both round-robin selection and random selection is with variable load changes on the nodes (where shards are hosted). It is hard to appropriately distribute the load on available shards. Load variability on nodes is common because a physical node is often being used for multiple purposes.
> > 
> > Both methods can lead to problems when the load is not uniform:
> >     Hotspots: Some shards may receive a amount of write operation, degrade performance
> >     Underutilization: Other shards may be not used, leading to inefficient use of resources
> >     Load variability: As the load changes, these methods do not adapt, potentially causing some nodes to become overwhelmed while others remain idle
> > 
> 
> > [!note]+ Metrics-based selection
> > Shard selection based on specific metrics. For example, a dedicated node (load balancer) manages the selection of the shards by reading the shards’ status
> > 
> > ![](images/shared-counter-04.png)
> 

> [!note]+ Manage read request
> The system gather data from multiple distributed data stores(shards) and can combine them to produce a single result. This process is resource-intensive and time-consuming because it involves network communication and data aggregation across different nodes. If the system were to sum up the values from all shards every time a user requests to read the total count of a feature (like, comment) it would lead to a bottleneck. The system would struggle to handle a large number of read requests quickly, resulting in low read throughput (fewer reads processed per unit of time) and high read latency (longer wait times for each read operation to complete)
> 
> **Low Read Throughput: **When the system must contact all shards for each read request, the number of read operations that can be processed concurrently is limited by the slowest shard and overhead of coordination. The limits the overall system’s capacity to handle read requests. resulting in low read throughput
> 
> **High Read Latency: **Each shard may take time to respond due to processing, network delay, or load. Waiting for all shards to respond before aggregating their values increases the total time takes to complete a single read request, leading to high read latency
> 
> If the user wants to see the total count, the system must query each shard and sum the counts. This operation is expensive because:
>     It involves multiple network calls to different shards, which adds latency
>     Requires coordination and aggregation of results, which consumes CPU and memory resources
>     It is not scalable as increasing the number of shards or read requests can overwhelm the system.
> 
> The decision of when the system will sum all shards values is also very critical. If there is high write traffic along with reads, it might be virtually impossible to get a real current value because by the time we report a read value to the client, it will have already changed. So, periodically reading all the shards of a counter and caching it should serve most of the use cases. By reducing the accumulation period, we can increase the accuracy of read values. To mitigate these issues, we should caching the aggregated count by periodically reading from all shards, it improves read throughput and reducing latency. This introduces a trade-off between consistency and performance

> [!note]+ Question
> > [!note]+ Should we lock all shards of a counter before accumulating their values?
> > No. Reads can happen concurrently with writes without the need for an across-shards lock. This lock will decimate the write performance, the original reason we used sharded counters. Under a relaxed consistency model, where the value of a counter might not reflect the exact current value, there is no need for simultaneous read locks across all shards.
> > 
> > However, depending on the specific use case, such a mechanism might be used when reads frequency is very low.
> 
> > [!note]+ What happens when a user with just a few followers has a post go viral on Twitter?
> > The system needs to detect such cases where a counter unexpectedly starts getting very high write traffic. We’ll dynamically increase the number of shards of the affected counter to mitigate the situation.

> [!note]+ Fulfill requirement
> ### **Availability**
> 
> A single counter for any feature (such as like, view, or reply) has a high risk of a single point of failure. Sharded counters eliminate a single point of failure by running many shards for a particular counter. The system remains available even if some shards go down or suffer a fault. This way, sharded counters provide high availability.
> 
> ### **Scalability**
> 
> Sharded counters allow high horizontal scaling as needed. Shards running on additional nodes can be easily added to the system to scale up our operation capacity. Eventually, these additional shards also increase the system’s performance.
> 
> ### **Reliability**
> 
> Another primary purpose of the sharded counters is to reduce the massive write request by mapping each write request to a particular shard. Each write request is handled when it comes, and there is no request waiting in the queue. Due to this, the hit ratio increases, and the system’s reliability also increases. Furthermore, the system periodically saves the computed counts in stable storage—Cassandra, in this case.

![](images/shared-counter-02.png)