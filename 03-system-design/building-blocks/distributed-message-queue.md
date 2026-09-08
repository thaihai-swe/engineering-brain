---
---
# distributed-message-queue

![](images/distributed-message-queue-01.png)

![](images/distributed-message-queue-02.png)

> [!note]+ **Advantages**
> - **Improved performance:** A messaging queue enables asynchronous communication between the two interacting entities, producers and consumers, and eliminates their relative speed difference. A producer puts messages in the queue without waiting for the consumers. Similarly, a consumer processes the messages when they become available. Moreover, queues are often used to separate out slower operations from the critical path and, therefore, help reduce client-perceived latency. For example, instead of waiting for a specific task that’s taking a long time to complete, the producer process sends a message, which is kept in a queue if there are multiple requests, for the required task and continues its operations. The consumer can notify us about the fate of the processing, whether a success or failure, by using another queue.
> - **Better reliability:** The separation of interacting entities via a messaging queue makes the system more fault tolerant. For example, a producer or consumer can fail independently without affecting the others and restart later. Moreover, replicating the messaging queue on multiple servers ensures the system’s availability if one or more servers are down.
> - **Granular scalability:** Asynchronous communication makes the system more scalable. For example, many processes can communicate via a messaging queue. In addition, when the number of requests increases, we distribute the workload across several consumers. So, an application is in full control to tweak the number of producer or consumer processes according to its current need.
> - **Easy decoupling:** A messaging queue decouples dependencies among different entities in a system. The interacting entities communicate via messages and are kept unaware of each other’s internal working mechanisms.
> - **Rate limiting:** Messaging queues also help absorb any load spikes and prevent services from becoming overloaded, acting as a rudimentary form of rate limiting when there is a need to avoid dropping any incoming request.
> - **Priority queue:** Multiple queues can be used to implement different priorities—for example, one queue for each priority—and give more service time to a higher priority queue.
> 

> [!note]+ **Use cases**
> **Sending many emails:** Emails are used for numerous purposes, such as sharing information, account verification, resetting passwords, marketing campaigns, and more. All of these emails written for different purposes don’t need immediate processing and, therefore, they don’t disturb the system’s core functionality. A messaging queue can help coordinate a large number of emails between different senders and receivers in such cases.
> 
> **Data post-processing:** Many multimedia applications need to process content for different viewer needs, such as for consumption on a mobile phone and a smart television. Oftentimes, applications upload the content into a store and use a messaging queue for post-processing of content offline. Doing this substantially reduces client-perceived latency and enables the service to schedule the offline work at some appropriate time—probably late at night when the compute capacity is less busy.
> 
> **Recommender systems:** Some platforms use recommender systems to provide preferred content or information to a user. The recommender system takes the user’s historical data, processes it, and predicts relevant content or information. Since this is a time-consuming task, a messaging queue can be incorporated between the recommender system and requesting processes to increase and quicken performance.

> [!note]+ Functional requirements
> **Queue creation:** The client should be able to create a queue and set some parameters—for example, queue name, queue size, and maximum message size.
> **Send message: **Producer entities should be able to send messages to a queue that’s intended for them.
> **Receive message:** Consumer entities should be able to receive messages from their respective queues.
> **Delete message:** The consumer processes should be able to delete a message from the queue after a successful processing of the message.
> **Queue deletion:** Clients should be able to delete a specific queue.

> [!note]+ Non-functional requirements
> **Durability**: The data received by the system should be durable and shouldn’t be lost. Producers and consumers can fail independently, and a queue with data durability is critical to make the whole system work, because other entities are relying on the queue.
> **Scalability**: The system needs to be scalable and capable of handling the increased load, queues, producers, consumers, and the number of messages. Similarly, when the load reduces, the system should be able to shrink the resources accordingly.
> **Availability**: The system should be highly available for receiving and sending messages. It should continue operating uninterrupted, even after the failure of one or more of its components.
> **Performance**: The system should provide high throughput and low latency.

> [!note]+ Single server message queue
> **High latency**: As in the case of a single-server messaging queue, a producer or consumer acquires a lock to access the queue. Therefore, this mechanism becomes a bottleneck when many processes try to access the queue. This increases the latency of the service.
> **Low availability**: Due to the lack of replication of the messaging queue, the producer and consumer process might be unable to access the queue in events of failure. This reduces the system’s availability and reliability.
> **Lack of durability**: Due to the absence of replication, the data in the queue might be lost in the event of a system failure.
> **Scalability**: A single-server messaging queue can handle a limited number of messages, producers, and consumers. Therefore, it is not scalable.

> [!note]+ Design consideration
> > [!note]+ Ordering of messages
> > Some operations are critical in that they require strict ordering of the execution of the tasks, driven by the messages in the queue. For example, while chatting over a messenger application with a friend, the messages should be delivered in order; otherwise, such communication can be confusing, to say the least. Similarly, emails received by a user from different users may not require strict ordering. Therefore, in some cases, the strict order of incoming messages in the queue is essential, while many use cases can tolerate some reordering.
> > 
> > > [!note]+ Best-effort ordering
> > > The system puts the messages in a specified queue in the same order that they’re received.
> > > 
> > > ![](images/distributed-message-queue-03.png)
> > 
> > > [!note]+ Strict ordering
> > > Preserves the ordering of messages more rigorously. Through this approach, messages are placed in a queue in the order that they’re produced.
> > > 
> > > Before putting messages in a queue in the correct sequence, it’s crucial to have a mechanism to identify the order in which the messages were produced on the client side. Often, a unique identifier or time-stamp is used to mark a message when it’s produced.
> > > 

> [!note]+ Question
> > [!note]+ Why cant use block stores like s3 to keep message instead of broker’s local storage
> > Blob storage are not optimized for writing and read short-sized data.
> > 
> > Therefore, we use server’s local persistent store with append-based writing. Traditional hard disks are specially tuned to provide good performance with writing to contiguous tracks or sectors. Reading throughput and latency is also good for contiguous regions of the disk because it allows extensive data caching.