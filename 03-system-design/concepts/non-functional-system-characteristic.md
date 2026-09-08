---
---
# non-functional-system-characteristic
> [!note]+ **Scalability**
> ![](images/non-functional-system-characteristic-01.png)
> 
> Latency
>     *Network latency* is the time that the network takes to send a data packet from point *A* to point *B*. The network should be efficient enough to handle the increased traffic load on the website. To cut down the network latency, businesses use a *CDN* (Content Delivery Network) to deploy their servers across the globe as close to the end-user as possible. These close to the user locations are also known as *Edge* locations.
>     *Application latency* is the time the application takes to process a user request. There are more than a few ways to cut down the application latency. The first step is to run *stress* and *load tests* on the application and scan for the *bottlenecks* that slow down the system as a whole. I’ll talk more about it in the upcoming lessons.
> 
> **Scalability**: The ability of a system to handle increasing amounts of load or traffic. It’s important to understand different scalability approaches such as horizontal scaling (adding more machines to a system) and vertical scaling (adding more resources to a single machine). Scalability lets us store and process datasets much larger than what we could with a single machine.
> 
> > [!note]+ Mechanism to achieve Scalability:
> > **Partition: C**an improve the scalability and performance of a system by distributing data and request load to multiple nodes.
> > 
> > Use load balancers, microservices, or sharding.

> [!note]+ **Availability**
> **Availability **refers to the ability of the system to remain functional despite failures in parts of it.
> 
> **Availability** is the percentage of time that some service or infrastructure is accessible to clients and is operated upon under normal conditions. For example, if a service has 100% availability, it means that the said service functions and responds as intended (operates normally) all the time.
> 
> Example: High availability through redundancy (e.g., no single point of failure).
> 
> > [!note]+ Measure
> > A = (total time - downtime) / total time
> 
> > [!note]+ Mechanism to achieve:
> > **Replication** is the main technique used in distributed systems to increase availability. It consists of storing the same piece of data in multiple nodes (called replicas) so that if one of them crashes, data is not lost, and requests can be served from the other nodes in the meanwhile.
> > 

> [!note]+ **Fault tolerance**
>  Fault tolerance is a system’s ability to continue operating correctly even when a specific component or process fails. It’s about designing the system to handle errors or breakdowns without crashing or producing wrong outputs.. Techniques such as redundancy and load balancing can help increase a system’s fault tolerance.
> 
> Fault tolerance refers to a system’s ability to execute persistently even if one or more of its components fail. Here, components can be software or hardware. Conceiving a system that is hundred percent fault-tolerant is practically very difficult.

> [!note]+ **Scalability**
> Scalability is the capability of a system, network, or process to handle a growing amount of work, or its potential to be enlarged to accommodate that growth.
> 
> **Scalability** is the ability of a system to handle an increasing amount of workload without compromising performance. A search engine, for example, must accommodate increasing numbers of users, as well as the amount of data it indexes.
> 
> The workload can be of different types, including the following:
> 
> - **Request workload**: This is the number of requests served by the system.
> - **Data/storage workload**: This is the amount of data stored by the system.

> [!note]+ Performance
> How efficiently the system operates under load.
> Examples: Throughput (e.g., requests per second), latency (e.g., response time), and resource utilization (e.g., CPU/memory usage).

> [!note]+ Maintainability
> How easily the system can be updated, fixed, or extended.
> Example: Modular design for quick bug fixes or feature additions.

> [!note]+ Reliability
> The system’s ability to function correctly and consistently over time.
> 
> Implement retries, circuit breakers, or redundancy.

> [!note]+ Security
> The system’s ability to protect data and resist attacks.
> Examples: Encryption, authentication, and resistance to SQL injection.