---
status: learning
tags: [system-design, building-blocks, traffic-and-control]
updated: 2026-12
---

# Content Delivery Network (CDN)

## **Problem statement**:: If millions of users worldwide use our data-intensive applications, and our service is deployed in a single data center to serve the users' requests

- **High latency**: CDN brings the content closer to end users. Therefore, it reduces the physical distance and latency.
The user-perceived latency will be high due to the physical distance from the serving data center. User-perceived latency has many components, such as transmission delays (a function of available bandwidth), propagation delays (a function of distance), queuing delays (a function of network congestion), and nodal processing delays. Therefore, data transmission over a large distance results in higher latency. Real-time applications require a latency below 200 milliseconds (ms) in general. For the Voice over Internet Protocol (VoIP), latency should not be more than 150 ms, whereas video streaming applications cannot tolerate a latency above a few seconds.
- **Data-intensive applications**: Data-intensive applications require transferring large traffic. Over a longer distance, this could be a problem due to the network path stretching through different kinds of ISPs.
- **Scarcity of data center resources**: A CDN is used to serve popular content. Due to this reason, most of the traffic is handled at the CDN instead of the origin servers. So, different local or distributed CDN components share the load on origin servers.
Important data center resources like computational capacity and bandwidth become a limitation when the number of users of a service increases significantly. Services engaging millions of users simultaneously need scaling. Even if scaling is achieved in a single data center, it can still suffer from becoming a single point of failure when the data center goes offline due to natural calamity or connectivity issues with the Internet.

## Introduction

A CDN is a group of geographically distributed proxy servers.

A **proxy server** is an intermediate server between a client and the origin server. The proxy servers are placed on the network edge.

As the network edge is close to the end users, the placement of proxy servers helps quickly deliver the content to the end users by reducing latency and saving bandwidth

Static data is the type of data does not change frequently and remains on the server for a long period

We can bring data close to the user by placing a small data center near the user and storing copies of the data there. CDN mainly stores two types of data: static and dynamic. A CDN primarily targets propagation delay by bringing the data closer to its users. CDN providers make the extra effort to have sufficient bandwidth available through the path and bring data closer to the users (possibly within their ISP). They also try to reduce transmission and queuing delays because the ISP presumably has more bandwidth available within the autonomous system.

## Functional requirements:

**Retrieve**: Depending upon the type of CDN models (pull / push), a CDN should be able to retrieve content from the origin servers. We'll cover CDN models in the coming lesson.

Request: Content delivery from the proxy server is made upon the user's request. CDN proxy servers should be able to respond to each user's request in this regard.
Deliver: In the case of the push model, the origin servers should be able to send the content to the CDN proxy servers.
Search: The CDN should be able to execute a search against a user query for cached or otherwise stored content within the CDN infrastructure.
Update: In most cases, content comes from the origin server, but if we run a script in a CDN, the CDN should be able to update the content within peer CDN proxy servers in a PoP.
Delete: Depending upon the type of content (static or dynamic), it should be possible to delete cached entries from the CDN servers after a certain period.

## Non-functional requirements

**Performance**: Minimizing latency is one of the core missions of a CDN. The proposed design should have the minimum possible latency.
**Availability**: CDNs are expected to be available at all times because of their effectiveness. Availability includes protection against attacks like DDoS.
**Scalability**: An increasing number of users will request content from CDNs. Our proposed CDN design should be able to scale horizontally as the requirements increase.
**Reliability and security**: Our CDN design should ensure no single point of failure. Apart from failures, the designed CDN must reliably handle massive traffic loads. Furthermore, CDNs should provide protection to hosted content from various attacks.
