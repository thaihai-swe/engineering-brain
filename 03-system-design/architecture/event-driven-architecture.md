---
Tags:
---
# event-driven-architecture
> [!note]+ Microservice
> A microservices architecture is an approach to building a server application as a set of small services. 
> 
> Each service runs in its own process and communicates with other processes using protocols such as HTTP/HTTPS, WebSockets, or [AMQP](https://en.wikipedia.org/wiki/Advanced_Message_Queuing_Protocol)
> 
> > [!note]+ Why
> > It provides long-term agility. Microservices enable better maintainability in complex, large, and highly-scalable systems by letting you create applications based on many independently deployable services that each have granular and autonomous lifecycles.
> > 
> > Scale out independently. Instead of having a single monolithic application that you must scale out as a unit, you can instead scale out specific microservices. That way, you can scale just the functional area that needs more processing power or network bandwidth to support demand, rather than scaling out other areas of the application that don't need to be scaled. That means cost savings because you need less hardware.

> [!note]+ Definitions
> **Event** indicates that something happened in the System. They represent business facts that happened in our system
> 
> Events represent facts in the past. They carry information about something accomplished. It should be named in the past tense, e.g. *"user added"*, *"order confirmed"*. Events are not directed to a specific recipient - they're broadcasted information.
> 
> **EDA **uses events as the mean of communication between services
> 
> **EDA** describes the whole architecture of system while Pub/Sub is the message pattern used by the system. EDA uses mainly pub-sub for inter-service communication , but we can have some REST API  for asynchronous queries. 
> 
> > [!note]+ Type of messages
> > - Command
> > - Reply
> > - Notification
> 
> > [!note]+ Stream
> > Events are logically grouped into streams. In Event Sourcing, streams are the representation of the entities. All the entity state mutations end up as the persisted events. Entity state is retrieved by reading all the stream events and applying them one by one in the order of appearance.
> > 
> > A stream should have a unique identifier representing the specific object. Each event has its own unique position within a stream. This position is usually represented by a numeric, incremental value. This number can be used to define the order of the events while retrieving the state. It can also be used to detect concurrency issues.
> > 
> > Stream represents ordered set of events. Simply speaking stream is an log of the events that happened for the specific aggregate/entity.

> [!note]+ Domain event and integration event
> | Feature | Domain Event | Integration Event |
> | --- | --- | --- |
> | Purpose | Signal changes within the domain | Communicate domain changes to external systems |
> | Scope | Internal to a single domain or microservice | Across multiple microservices or external systems |
> | Communication | In-memory message bus (synchronous) | Message broker (asynchronous) |
> | Consumers | Other parts of the same domain | Other microservices or external systems |

> [!note]+ Characteristics
> 1. Something happened
> 2. Asynchronous
> 3. Never return a response
> 4. Has no idea who handles the event 

> [!note]+ Components
> - Producer
> - Channel
> - Consumer
> 

> [!note]+ Orchestration - Choreography
> <!-- Column 1 -->
> Orchestration
> 
> - Logic is defined in a single place - easier to maintance
> - Central traffic gateway - easier to monitor and log
> 
> ![](images/event-driven-architecture-01.png)
> 
> 
> <!-- Column 2 -->
> Choreography
> 
> - Performance - no middleman
> - Reliability - if one component fails, the rest still work
> 
> ![](images/event-driven-architecture-02.png)
> 
> 
> 
> 
> 
> 
> 

> [!note]+ Approach
> <!-- Column 1 -->
> **Retaining**
> 
> Channel retains the event for future handling
> 
> A retention period is defined which after it expires - the event is removed
> 
> Grate for streaming events when the channel is the source of truth
> 
> Use message queue (kafka - rabitmq)
> 
> 
> <!-- Column 2 -->
> **No retaining**
> 
> Channel publishes event and does not store
> 
> Consumer missed an event - it cannot be replayed 
> 
> Used mainly for in-system events
> 
> Use an event publisher

> [!note]+ Properties that make distributed systems challenging
> **Network asynchrony** is a property of communication networks that cannot provide strong guarantees around delivering events, e.g., a maximum amount of time a message requires for delivery.
> 
> **Partial failures** are the cases where only some components of a distributed system fail. This behavior can contrast with certain kinds of applications a single server deploys. These applications work under the assumption that either everything is working fine, or there has been a server crash. It introduces significant complexity when it requires atomicity across components in a distributed system. Thus, we must ensure that we either apply an operation to all the nodes of a system, or to none of them.
> 
> **Concurrency** is the execution of multiple computations at the same time, and potentially on the same piece of data.

> [!note]+ Category
> A **synchronous system** is one where each node has an accurate clock, and there is a known upper bound on the message transmission delay and processing time. As a result, the execution is split into rounds. This way, every node sends a message to another node, the messages deliver, and every node computes based on the messages it receives. During this, all nodes run in lock-step.
> 
> An **asynchronous system** is one where there is no fixed upper bound on how long it takes for a node to deliver a message, or how much time elapses between consecutive steps of a node. The system nodes do not have a common notion of time and, thus, run at independent rates.

> [!note]+ ACID means in an application
> **Atomicity** implies that our application does not have to take care of all possible failures, but has the conditional logic to bring the database back to a consistent state in the case of a partial failure by rolling back operations that should not have occured.
> 
> **Consistency** allows us to state the invariants of our application in a declarative way and remove redundant code from our application and allow the database to perform these checks whenever necessary.
> 
> **Isolation** allows our applications to leverage concurrency and serve multiple requests by executing transactions in parallel, with the certainty that the database prevents any bugs due to the concurrent execution.
> 
> **Durability** guarantees that when the database declares a transaction committed, it is a final declaration that cannot be reverted. This relieves our application of complicated logic again.
> 
> The aspects of *consistency* and *durability* do not require special treatment in distributed systems and are relatively straightforward, so there is no separate analysis for them in this course.

> [!note]+ Data Sync: Event sourcing and CDC
> ![](images/event-driven-architecture-03.png)
> 
> ![](images/event-driven-architecture-04.png)

> [!note]+ Distributed tracing
> ![](images/event-driven-architecture-05.png)

> [!note]+ Detecting and handling  delivery errors
> > [!note]+ Handling message delivery errors when connecting to broker
> > ![](images/event-driven-architecture-06.png)
> > 
> > > [!note]+ Some reason:
> > > Broker is offline
> > > 
> > > Authentication failed
> > > 
> > > Message broker refuses the request:  in some cases, the publishing application has exceeded the number of messages allowed to be published, resulting in a refusal to accept new messages for publication due to throttling or exceeding the application's rate limit.
> > 
> > - Retry
> > - Store and forward: This pattern consists of saving the message that needs to be published to a local filesystem or data store. At a future time, either using a background thread or at the time of the next message publication, any messages stored due to a publication failure are retried.
> > - Connect to the second broker
> 
> > [!note]+ Handling message publication failure
> > ![](images/event-driven-architecture-07.png)
> > 
> > > [!note]+ Reason
> > > - Application is not authorized to publish 
> > > - Message does not match an expected format
> > > - Network connection fail during the publishing process
> 
> > [!note]+ Handling subscriber message delivery errors
> > ![](images/event-driven-architecture-08.png)
> > 
> > > [!note]+ Reason
> > > - No available subscribers
> > > - The message receiver goes offline
> > > - Message broker is terminated or restarted
> > > 
> > 
> > - Make queues and topics durable
> >     When publishing to a queue-based message channel, sometimes referred to as a point-to-point channel, delivery will only be to one message receiver (even if more than one receiver is connected to the broker concurrently).
> >     If the message broker terminates or restarts before a message is published and the queue or topic is not configured to be durable, the messages will be lost. This may become an issue for any of the reasons listed above that result in the message being undelivered.
> > - Configure durable subscriptions
> >     Default configuration for message brokers handling a topic-based channel is to deliver to any available message receivers that are subscribed to the channel. If a receiver goes offline and returns later, they will not receive any messages published while offline. This can be overcome by establishing a *durable subscription* when connecting to the broker. The broker will then save the message for later delivery if a topic subscriber is offline.
> 
> > [!note]+ Handling message processing errors
> > > [!note]+ Reason
> > > Message format / parsing error
> > > 
> > > Processing takes longer than expected
> > > 
> > > Uncaught errors
> > 
> > - Avoid auto-ack of messages:
> >     If message processing fails and auto-acknowledgement mode is configured for the queue, the message will be assumed to have been delivered successfully by the broker. This means that it will not be re-delivered if one of the errors above is encountered.
> >     By changing the configuration to the client marking the message as processed, a failover or retry process will occur by the broker if the initial receiver fails to process a message successfully for a queue-based message channel within the predefined period of time. The message will be redelivered to another available message receiver.
> > - Configure DLQ

> [!note]+ Data sharing
> ![](images/event-driven-architecture-09.png)