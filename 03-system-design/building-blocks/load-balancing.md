---
---
# load-balancing

The job of the load balancer is to fairly divide all clients’ requests among the pool of available servers. Load balancers perform this job to avoid overloading or crashing servers.

The load balancing layer is the first point of contact within a data center after the firewall. A load balancer may not be required if a service entertains a few hundred or even a few thousand requests per second. However, for increasing client requests, load balancers provide the following capabilities:

- **Scalability**: By adding servers, the capacity of the application/service can be increased seamlessly. Load balancers make such upscaling or downscaling transparent to the end users.
- **Availability**: Even if some servers go down or suffer a fault, the system still remains available. One of the jobs of the load balancers is to hide faults and failures of servers.
- **Performance**: Load balancers can forward requests to servers with a lesser load so the user can get a quicker response time. This not only improves performance but also improves resource utilization.

Other services offered by LB:

    **Health checking:** LBs use the heartbeat protocol to monitor the health and, therefore, reliability of end-servers. Another advantage of health checking is the improved user experience.

**TLS termination**: LBs reduce the burden on end-servers by handling TLS termination with the client.

**Predictive analytics**: LBs can predict traffic patterns through analytics performed over traffic passing through them or using statistics of traffic obtained over time.

**Reduced human intervention**: Because of LB automation, reduced system administration efforts are required in handling failures.

**Service discovery**: An advantage of LBs is that the clients’ requests are forwarded to appropriate hosting servers by inquiring about the service registry.

**Security**: LBs may also improve security by mitigating attacks like denial-of-service (DoS) at different layers of the OSI model (layers 3, 4, and 7).

> [!note]+ 👉What if load balancers fail? Are they not a single point of failure (SPOF)?
> Load balancers are usually deployed in pairs as a means of disaster recovery. If one load balancer fails, and there’s nothing to failover to, the overall service will go down. Generally, to maintain high availability, enterprises use clusters of load balancers that use heartbeat communication to check the health of load balancers at all times. On failure of primary LB, the backup can take over. But, if the entire cluster fails, manual rerouting can also be performed in case of emergencies.

> [!note]+ FAQ:
> > [!note]+ How would you ensure consistent routing for user sessions (e.g., a shopping cart) in a system using multiple load balancers to prevent single points of failure?
> > 1. **Sticky Sessions (Session Affinity):** Use sticky sessions to route requests from the same user to the same backend server, often achieved through cookies or IP-based affinity.
> > 2. **Distributed Caching for Centralized Session Management:** Implement a distributed caching system like Redis or Memcached to store session data centrally, allowing consistent access to session information regardless of which server processes the request.
> 
> > [!note]+ solutions for maintaining session persistence in a highly available load-balancing setup.
> > 1. **Distributed Caching:** Utilize a distributed cache (e.g., Redis or Memcached) to store session data, enabling all servers to access and update session information consistently.
> > 2. **Application-Level Session Management:** Implement mechanisms such as:
> >     - **JWT (JSON Web Tokens):** Store session state within the token itself, eliminating the need for server-side storage.
> >     - **Database-Backed Sessions:** Persist session data in a centralized database accessible to all application servers.
> > 3. **Multi-Layer Load Balancing:** Ensure that load balancers are highly available, potentially using DNS-based load balancing to avoid introducing single points of failure.

> [!note]+ Global LB
> ![](images/load-balancing-02.png)

> [!note]+ **Algorithm**
> - **Round-robin scheduling**: In this algorithm, each request is forwarded to a server in the pool in a repeating sequential manner.
> - **Weighted round-robin**: If some servers have a higher capability of serving clients’ requests, then it’s preferred to use a weighted round-robin algorithm. In a weighted round-robin algorithm, each node is assigned a weight. LBs forward clients’ requests according to the weight of the node. The higher the weight, the higher the number of assignments.
> - **Least connections**: In certain cases, even if all the servers have the same capacity to serve clients, uneven load on certain servers is still a possibility. For example, some clients may have a request that requires longer to serve. Or some clients may have subsequent requests on the same connection. In that case, we can use algorithms like least connections where newer arriving requests are assigned to servers with fewer existing connections. LBs keep a state of the number and mapping of existing connections in such a scenario. We’ll discuss more about state maintenance later in the lesson.
> - **Least response time**: In performance-sensitive services, algorithms such as least response time are required. This algorithm ensures that the server with the least response time is requested to serve the clients.
> - **IP hash**: Some applications provide a different level of service to users based on their IP addresses. In that case, hashing the IP address is performed to assign users’ requests to servers.
> - **URL hash**: It may be possible that some services within the application are provided by specific servers only. In that case, a client requesting service from a URL is assigned to a certain cluster or set of servers. The URL hashing algorithm is used in those scenarios.
> 
> ![](images/load-balancing-01.gif)

> [!note]+ **Type**
> - **Layer 4 load balancers**: Layer 4 refers to the load balancing performed on the basis of transport protocols like TCP and UDP. These types of LBs maintain connection/session with the clients and ensure that the same (TCP/UDP) communication ends up being forwarded to the same back-end server. Even though TLS termination is performed at layer 7 LBs, some layer 4 LBs also support it.
> - **Layer 7 load balancers**: Layer 7 load balancers are based on the data of application layer protocols. It’s possible to make application-aware forwarding decisions based on HTTP headers, URLs, cookies, and other application-specific data—for example, user ID. Apart from performing TLS termination, these LBs can take responsibilities like rate limiting users, HTTP routing, and header rewriting.

![](images/load-balancing-03.png)