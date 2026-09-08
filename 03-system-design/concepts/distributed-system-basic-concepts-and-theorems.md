---
---
# distributed-system-basic-concepts-and-theorems
> [!note]+ Fallacies
> > [!note]+ Network is reliable
> > Networking protocols like [TCP](https://www.educative.io/collection/page/10370001/4891237377638400/5278678164963328#tcp) can make us believe that the network is reliable and never fails. However, this is just an illusion with significant repercussions. Also, we build network connections on top of hardware that will also fail at some point. Hence, we should design our systems accordingly.
> 
> > [!note]+ Latency is zero
> > There’s a large difference (from milliseconds to nanoseconds) in latency between a call to a remote system and that to local memory access. This gets even worse when we consider calls between data centers on different continents. Thus, this is another thing to keep in mind when deciding how to geo-distribute our system.
> 
> > [!note]+ Bandwidth is infinite
> > We can now build high-bandwidth connections in our own data centers. However, this does not mean we can use all of it if our traffic needs to cross the Internet. This is important to consider when we make decisions about our distributed system’s topology, and when requests travel through the Internet.
> 
> > [!note]+ The network is secure
> > This fallacy shows that the wider network used by two nodes to communicate is not necessarily under their control. Thus, we should consider it insecure.
> 
> > [!note]+ Topology does not change
> 
> 
> > [!note]+ Transport cost is zero
> > The transportation of data between two points incurs financial costs. We should factor this in when we build a distributed system.

> [!note]+ Difficulties
> > [!note]+ Network asynchrony
> > Network asynchrony in distributed systems means there’s no guarantee on when messages are delivered, which can lead to messages arriving late, out of order, or not at all. This unpredictability makes designing these systems more complex because developers need to create robust protocols and error-handling mechanisms to deal with these uncertainties, ensuring the system remains reliable and consistent despite potential network issues.
> > 
> > The asynchronous nature of the network in a distributed system can make it very hard for us to differentiate between a crashed node and a node that is just really slow to respond to requests.
> 
> > [!note]+ Partial failure
> > **Partial failures** are the cases where only some components of a distributed system fail. This behavior can contrast with certain kinds of applications a single server deploys. These applications work under the assumption that either everything is working fine, or there has been a server crash. It introduces significant complexity when it requires atomicity across components in a distributed system. Thus, we must ensure that we either apply an operation to all the nodes of a system, or to none of them.
> > 
> > Achieving atomic analyses this problem
> 
> > [!note]+ Concurrency
> > **Concurrency** is the execution of multiple computations at the same time, and potentially on the same piece of data. These computations interleave with each other. This introduces additional complexity since these computations can interfere with each other and create unexpected behaviors. 
> > 
> >  Isolation explains the various types of problematic behaviors that arise from concurrency.
> > 
> > Concurrency in distributed systems introduces challenges such as interleaved execution, which can lead to unpredictable outcomes due to the non-sequential execution of concurrent computations. It also raises the issue of race conditions, where the outcome depends on the sequence of execution, potentially causing inconsistencies. Additionally, deadlocks can occur when concurrent processes wait indefinitely for each other to release resources, halting progress. These challenges necessitate careful design and management to ensure system reliability and consistency.

> [!note]+ Type of failures
> Fail-stop: A node halts and remains halted permanently. Other nodes can detect that the node has failed (i.e., by communicating with it).
> 
> Crash: A node halts, but silently. So, other nodes may not be able to detect this state. They can only assume its failure when they are unable to communicate with it.
> 
> Omission: A node fails to respond to incoming requests.
> 
> Fail-stop failures are the simplest and the most convenient ones from the perspective of someone that builds distributed systems. However, they are not very realistic. This is because there are many cases in real-life systems where it’s not easy for us to identify whether another node crashes or not.

> [!note]+ Message delivery semantics
> > [!note]+ **Exactly-once**
> > As the network is not reliable, these messages might get lost. Of course, to cope with this, nodes can retry with the hope that the network will recover at some point and deliver the message.
> > 
> > However, this means that the nodes may deliver messages multiple times because the sender can’t know what really happens.
> > 
> > To avoid being processed multiple times, we can take multiple approaches to ensure that the nodes only process a message once, even though it may be delivered multiple times.
> >     **Idempotent** is an operation we can apply multiple times without changing the result beyond the initial application.
> >     **De-duplication **approach, we give every message a unique identifier, and every retried message contains the same identifier as the original. In this way, the recipient can remember the set of identifiers it received and executed already. It will also avoid executing operations that are executed.It is important to note that in order to do this, we must have control on both sides of the system: sender and receiver. This is because the ID generation occurs on the sender side, but the de-duplication process occurs on the receiver side.
> > 
> > It’s impossible to have *exactly-once delivery* in a distributed system. However, it’s still sometimes possible to have *exactly-once processing.*
> 
> ***At-most-once*** delivery when we send every message only one time, no matter what happens. 
> 
> ***At-least-once*** delivery when we send a message continuously until we get an acknowledgment from the recipient.

> [!note]+ Detect failure
> **Timeouts** is the main mechanism we can use to detect failures in distributed systems. Since an asynchronous network can infinitely delay messages, timeouts impose an artificial upper bound on these delays. As a result, we can assume that a node fails when it is slower than this bound. 

> [!note]+ During a network partition, the primary node becomes temporarily unreachable. Describe the potential impact on the overall system and the actions that the read replicas might take to maintain **consistency**.
> During a network partition, when the primary node becomes unreachable, the system might promote one of the read replicas to act as a temporary primary node to handle write operations. This ensures that the system remains operational and can continue to process both read and write requests. Once the network partition is resolved, the system will reconcile the changes made to the temporary primary with the original primary node to maintain data consistency across the system. This approach helps in balancing the trade-off between availability and consistency during network partitions.

> [!note]+ Networking
> ![](images/distributed-system-basic-concepts-and-theorems-01.png)
> 
> > [!note]+ Physical layer
> > The **physical layer** is responsible for the transmission of data in the form of raw bits over a physical link between two connected nodes.
> > 
> > Physical layer services are provided to a computer through a **network interface card**. This is a hardware component that connects a computer to other computers via a wired or wireless medium.
> > 
> > A *network interface card* is typically associated with an address called the **MAC address**, which is used to uniquely identify the device in the immediate network of devices.

> [!note]+ Security protocol
> > [!note]+ Transport Layer Security (TLS)
> > The Transport Layer Security (TLS) protocol is a cryptographic protocol designed to provide secure communication over an insecure network.
> > 
> > It can provide *confidentiality*, *authentication*, and *integrity*.
> > 
> > It typically runs above a reliable transport layer protocol, such as TCP.
> > 
> > **Steps**:
> >     In the **handshake part**, the two sides negotiate the parameters to establish a connection.
> >     In the **data exchange part**, the two sides can exchange data securely.