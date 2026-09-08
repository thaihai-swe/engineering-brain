---
---
# how-to-do-system-design
> [!note]+ Requirement
> During this step, we gather all the requirements of the design problem and define its scope. Requirements include understanding what the service is, how it works, and what its main features are. Our goal in this step is to gather the functional and non-functional requirements of a service we are about to design.
> 
> > [!note]+ Non-functions
> > **Goal**: Address scalability, availability, reliability, and performance to show your system can handle real-world demands.
> > 
> > - What is the expected scale of the system in terms of users and requests?
> > - How much data volume is expected to be handled by the system?
> > - What are the inputs and outputs of the system?
> > - What is the expected read-to-write ratio?
> > - Can the system have some downtime, or does it need to be highly available?
> > - Are there any specific latency requirements?
> > - How critical is data consistency? Can some eventual consistency be tolerated for the sake of availability?
> > - What are the expectations for scalability, latency, availability, and consistency? (E.g., 99.9% uptime, <100ms latency.)
> > - Focus on scalability, availability, reliability, and performance.
> > - **Reliability**:
> >     - Implement retries for transient failures (e.g., network timeouts).
> >     - Use circuit breakers to prevent cascading failures.
> >     - Example: “If the notification queue fails, we’ll retry up to 3 times before logging an error.”
> > - **Latency**: E.g., <100ms for reads, <500ms for writes. Minimize latency with caching and CDNs.
> > - **Availability**: E.g., 99.99% (four nines) → <53 minutes of downtime/year.
> >     - Use replication (e.g., primary-replica DB setup) to handle failures.
> >     - Deploy across multiple availability zones (e.g., AWS regions) for redundancy.
> >     - Example: “To achieve 99.99% uptime, we’ll use multi-region failover with DNS routing.”
> > - **Consistency**: Strong (e.g., banking) or eventual (e.g., social media)?
> > - **Scale: **Estimate traffic and data volume:
> >     - How many daily/monthly active users? (E.g., 10M DAU.)
> >     - Requests per second (RPS)? (E.g., 1K writes, 10K reads.)
> >     - Data storage needs? (E.g., 1TB/month for logs.)
> 
> > [!note]+ Functions
> > Define the scope (e.g., what features to focus on).
> > 
> > Particular features are more critical than other
> > 
> > Who will use the system?
> > 
> > Type of system (web, mobile,..)
> > 
> > Key data types that the system must handle (text, image, video,..) ⇒ influence db choice
> > 
> > External-system or 3rd party need to integrate
> > 
> > **Scope**: Are there specific features to prioritize? (E.g., for a messaging app, focus on text messaging, not video calls.)

> [!note]+ Estimation-Capacity estimations - back of the envelope
> As the name suggests, this step estimates the resources required to provide the service to a defined number of users. By resources, we mean the hardware or infrastructural resources.
> 
> - **Users: **Estimate the number of daily users and maximum concurrent users during peak hours. Example: For 10M DAU, assume 10% are active concurrently → 1M concurrent users.
> - **Traffic:** Calculate expected read/write per second. Consider peak traffic periods and potential spikes in usage. Estimate RPS: If each user posts 1 tweet/day, that’s 10M/86,400 ≈ 115 writes/sec. Reads (timeline) are typically 10x higher → ~1,150 reads/sec.
> - **Storage:** Consider the different types of data (structured, unstructured, multimedia) and estimate the total amount of storage required (and its growth rate).
> - **Memory: **Evaluate the potential benefits of caching to reduce latency and improve performance.** **Estimate how much memory you might need to store frequently accessed data.
> - **Network: **Estimate bandwidth requirements based on the estimated traffic volume and data transfer sizes.

> [!note]+ Database design
> > [!note]+ Data modeling
> > - Identify the main data entities or objects that the system needs to store and manage (e.g., users, products, orders).
> > - Consider the relationships between these entities and how they interact with each other.
> > - Determine the attributes or properties associated with each entity (e.g., a user has an email, name, address).
> > - Identify any unique identifiers or primary keys for each entity.
> > - Consider normalization techniques to ensure data integrity and minimize redundancy.
> 
> > [!note]+ Choose the right store
> > 
> > ![](https://ci3.googleusercontent.com/meips/ADKq_Na5RxBSJb-A2RGG1NR3tVcBFvPJlhmhDLhmloo7uSSXhVU2mehX7o4un22Mf___CPgYQb0Bo9XpxufGJ4dn8ymEHyNxZK2H6AViNTR-2MdIJPCcnp0nlNaiB2fZEN3o4YyZXjXIDMkDxIXmn188EFC6is7ODmWJNMM1UfK5C_M7glHrHKwUqvBGHiMhwvbvGlxU4FVgfDe8BnUGEBS6MAMCuSDtKcGDN0o6Kua42yhSZtPSsWJnrsd8rzbfMeEs0t2iOB5bzhT-u7FTSRnOiYn-gJ_nPacIthGajXunkCJjTeTDCEZh7LBJDUM=s0-d-e1-ft#https://substackcdn.com/image/fetch/w_1320,c_limit,f_auto,q_auto:good,fl_progressive:steep/https%3A%2F%2Fsubstack-post-media.s3.amazonaws.com%2Fpublic%2Fimages%2F1b3caa9c-f706-4e8e-85ca-e32d3106d504_2164x1074.png)
> > 
> > - Evaluate the requirements and characteristics of the data to determine the most suitable database type.
> > - Consider factors such as data structure, scalability, performance, consistency, and query patterns.
> > - Relational databases (e.g., MySQL, PostgreSQL) are suitable for structured data with complex relationships and ACID properties.
> > - NoSQL databases (e.g., MongoDB, Cassandra) are suitable for unstructured or semi-structured data, high scalability, and eventual consistency.
> > - Consider using a combination of databases if different data subsets have distinct requirements.
> > - SQL ensures ACID but struggles with high write loads. NoSQL sacrifices some consistency for scalability.
> > - Caching reduces DB load but introduces complexity in cache invalidation.
> > 
> 
> > [!note]+ Database schema:
> > - Define tables/collections and their fields.
> > - Index fields for performance (e.g., index on userID for fast tweet lookups).
> > - Discuss partitioning/sharding (e.g., shard tweets by userID to distribute load).

> [!note]+ High level design (building block)
> This step involves identifying the main components and building blocks we’ll use to design our desired system. We do this by getting inspiration from our functional and non-functional requirements. This is considered the first step toward the complete design of our system and therefore requires further iteration and improvement. Primarily, this section will focus on fulfilling the functional requirements.
> 
> - **Client Applications: **Indicates how users will interact with the system (web browser, mobile app, desktop application etc.).
> - **Web Servers: **Servers that handle incoming requests from clients.
> - **Load Balancers: **Used to evenly distribute traffic to servers to handle significant traffic.
> - **Application Services: **The backend logic layer where the core functionalities of the system are implemented.
> - **Databases: **Specify the type of database: SQL vs. NoSQL, and briefly explain why.
> - **Caching Layer: **Specify caching (eg.. Redis, Memcached) if you're using to reduce load on the database.
> - **API Gateway**: Routes requests, handles authentication.
> - **Message Queues: **If using asynchronous communication.
> - **External Services: **If the system relies on third-party APIs (e.g., payment gateways), include them.
> - **Data Flow**: Show how data moves (e.g., client → API gateway → app server → database).
> - Discuss trade-off
>     - Example: “REST is simpler but has higher latency than gRPC. Since this is a consumer app, REST should suffice.”
>     - Example: “NoSQL scales better horizontally, but SQL is better for complex joins. Given our scale, NoSQL is likely better.”

> [!note]+ API design
> he goal in this phase is to build interfaces for our service. Using these interfaces, users can call various services within our system. These interfaces are in the form of API calls and are generally a translation of our functional requirements.
> 
> - Define key endpoints with inputs/outputs
>     Discuss rate limiting to prevent abuse (e.g., 100 requests/min per user).

> [!note]+ Detailed Design
> The detailed design starts by recognizing the limitations of the high-level design. We’ll capitalize on these limitations to evolve our design. During this step, we’ll finalize our design by mentioning all the components and building blocks that we’ll use.
> We also define the workflow of our design and its usage of different technologies. The detailed design aims to fulfill the functional as well as non-functional requirements of the problem.

> [!note]+ API and communication protocol
> > [!note]+ API styles
> > - Select an appropriate API style based on the system's requirements and the clients' needs.
> > - RESTful APIs (Representational State Transfer) are commonly used for web-based systems and provide a uniform interface for resource manipulation.
> > - GraphQL APIs offer a flexible and efficient approach for clients to query and retrieve specific data fields.
> > - RPC (Remote Procedure Call) APIs are suitable for systems with well-defined procedures or functions.
> 
> > [!note]+ API endpoint
> 
> 
> > [!note]+ Communication protocol
> > - **HTTPS:** Commonly used for RESTful APIs and web-based communication.
> > - **WebSockets: **Useful for real-time, bidirectional communication between clients and servers (e.g., chat applications).
> > - **gRPC (gRPC Remote Procedure Call): **Efficient for inter-service communication in microservices architectures.
> > - **Messaging Protocols:** AMQP, MQTT for asynchronous messaging (often used with message queues).

> [!note]+ Dive deeper into key components
> - **Databases:** How would you handle a massive increase in data volume? Discuss sharding (splitting data across multiple databases), replication (read/write replicas).
> - **Web Servers/Application Servers:** How do you add more servers behind the load balancer for increased traffic?
> - **Load Balancers: **Which Load Balancing techniques and algorithms to use (e.g., round-robin, least connections).
> - **Caching:** Where do you add more cache layers (in front of web servers? in the application layer?), and how do you deal with cache invalidation?
> - **Single Points of Failure:** Identify components whose failure would take down the system and discuss how to address it.
> - **Authentication/Authorization:** How do you manage user access and permissions securely?
> - **Rate Limiting:** How do you prevent excessive use or abuse of your APIs?

> [!note]+ Address key issue
> > [!note]+ Scalability & Performance
> > - Scale horizontally (Scale-out) by adding more nodes and use load balancers to evenly distribute the traffic among the nodes.
> > - Scale vertically (Scale-up) by increasing the capacity of individual resources (e.g., CPU, memory, storage).
> > - Implement caching to reduce the load on backend systems and improve response times.
> > - Select efficient data structures and algorithms for critical operations.
> > - Optimize database queries and indexes.
> > - Denormalize data when necessary to reduce join operations.
> > - Use database partitioning and sharding for improved query performance.
> > - Implement content delivery networks (CDNs) to serve static assets from geographically distributed servers.
> > - Utilize asynchronous programming models to handle concurrent requests efficiently.
> 
> > [!note]+ Reliability
> > - Analyze the system architecture and identify potential single point of failures.
> > - Design redundancy into the system components (multiple load balancers, database replicas) to eliminate single points of failure.
> > - Consider geographical redundancy to protect against regional failures or disasters.
> > - Implement data replication strategies to ensure data availability and durability.
> > - Implement circuit breaker patterns to prevent cascading failures and protect the system from overload.
> > - Implement retry mechanisms with exponential backoff to handle temporary failures and prevent overwhelming the system during recovery.
> > - Implement comprehensive monitoring and alerting systems to detect failures, performance issues, and anomalies.

> [!note]+ Evaluation: This step will measure the effectiveness of our solution. In other words, we justify how our design fulfills the functional and non-functional requirements.

> [!note]+ **Approach**
> **Requirements**: During this step, we gather all the requirements of the design problem and define its scope. Requirements include understanding what the service is, how it works, and what its main features are. Our goal in this step is to gather the functional and non-functional requirements of a service we are about to design.
>     1. **Functional requirements:** These represent the eatures a user of the designed system will be able to use. For example, the system will allow a user to search for content using the search bar.
>     2. **Non-functional requirements (NFRs):** The non-functional requirements are criteria based on which the user of a system will consider the system usable. NFR may include requirements
>  like high availability, low latency, scalability, and so on.
> 
> **Estimation**: As the name suggests, this step estimates the resources required to provide the service to a defined number of users. By resources, we mean the hardware or infrastructural resources. Some sample estimation questions are the following:
> 
> 1. How many servers will we require to provide smooth services to 500 million daily active users (DAU)?
> 2. How much storage do we need if we have to store 125 million tweets per day, and 20% of tweets contain media?
> 
> Estimations are important because they help us understand the scale of the system we’ll design. We’ll make key decisions based on the estimate. For example, we’ll decide what type of database to use for storing our data, which data structure will give optimal performance, and so on.
> 
> **Storage schema (optional)**: This step involves articulating our data model—that is, we define which tables we need and what type of fields are part of each table. However, this is an optional step, and we may not exercise this effort in every design problem.
> 
> **High-level design**: This step involves identifying the main components and building blocks we’ll use to design our desired system. We do this by getting inspiration from our functional and non-functional requirements.
> 
> This is considered the first step toward the complete design of our system and therefore requires further iteration and improvement. Primarily, this section will focus on fulfilling the functional requirements.
> 
> **API design**: The goal in this phase is to build interfaces for our service. Using these interfaces, users can call various services within our system. These interfaces are in the form of API calls and are generally a translation of our functional requirements.
> 
> **Detailed design**: The detailed design starts by recognizing the limitations of the high-level design. We’ll capitalize on these limitations to evolve our design. During this step, we’ll finalize our design by mentioning all the components and building blocks that we’ll use.
> 
> We also define the workflow of our design and its usage of different technologies. The detailed design aims to fulfill the functional as well as non-functional requirements of the problem.
> 
> **Evaluation**: This step will measure the effectiveness of our solution. In other words, we justify how our design fulfills the functional and non-functional requirements.
> 
> We discuss different trade-offs we made in our solution and also identify room for improvement.
> 
> **Distinctive component/feature**: At the start of this lesson, we discussed how no one-size-fits-all solution exists. This step is to identify a unique aspect for each design problem and discuss it. For example, the Uber design problem has payment service and fraud detection as its unique feature. In contrast, Google Docs has concurrency control, which is required when different users want to edit the same section of a document simultaneously.

> [!note]+ Golden rule
> 1. For a Read-Heavy System - Consider using a Cache.
> 
> 2. For a Write-Heavy System - Use Message Queues for async processing
> 
> 3. For a Low Latency Requirement - Consider using a Cache and CDN.
> 
> 4. Need 𝐀tomicity, 𝐂onsistency, 𝐈solation, 𝐃urability Compliant DB - Go for RDBMS/SQL Database.
> 
> 5. Have unstructured data - Go for NoSQL Database.
> 
> 6. Have Complex Data (Videos, Images, Files) - Go for Blob/Object storage.
> 
> 7. Complex Pre-computation - Use Message Queue & Cache.
> 
> 8. High-Volume Data Search - Consider search index, tries or search engine.
> 
> 9. Scaling SQL Database - Implement Database Sharding.
> 
> 10. High Availability, Performance, & Throughput - Use a Load Balancer.
> 
> 11. Global Data Delivery - Consider using a CDN.
> 
> 12. Graph Data (data with nodes, edges, and relationships) - Utilize Graph Database.
> 
> 13. Scaling Various Components - Implement Horizontal Scaling.
> 
> 14. High-Performing Database Queries - Use Database Indexes.
> 
> 15. Bulk Job Processing - Consider Batch Processing & Message Queues.
> 
> 16. Server Load Management & Preventing DOS Attacks- Use a Rate Limiter.
> 
> 17. Microservices Architecture - Use an API Gateway.
> 
> 18. For Single Point of Failure - Implement Redundancy.
> 
> 19. For Fault-Tolerance and Durability - Implement Data Replication.
> 
> 20. For User-to-User fast communication - Use Websockets.
> 
> 21. Failure Detection in Distributed Systems - Implement a Heartbeat.
> 
> 22. Data Integrity - Use Checksum Algorithm.
> 
> 23. Efficient Server Scaling - Implement Consistent Hashing.
> 
> 24. Decentralized Data Transfer - Consider Gossip Protocol.
> 
> 25. Location-Based Functionality - Use Quadtree, Geohash, etc.
> 
> 26. Avoid Specific Technology Names - Use generic terms.
> 
> 27. High Availability and Consistency Trade-Off - Eventual Consistency.
> 
> 28. For IP resolution & Domain Name Query - Mention DNS.
> 
> 29. Handling Large Data in Network Requests - Implement Pagination.
> 
> 30. Cache Eviction Policy - Preferred is LRU (Least Recently Used) Cache.
> 
> 31. To handle traffic spikes: Implement Autoscaling to manage resources dynamically
> 
> 32. Need analytics and audit trails - Consider using data lakes or append-only databases
> 
> 33.
>  Handling Large-Scale Simultaneous Connections - Use Connection Pooling 
> and consider using Protobuf to minimize data payload .. many more