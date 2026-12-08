---
status: learning
tags: [system-design, concepts]
updated: 2026-12
---

# System Design Characteristics
A highly available system is one that aims to be online as often as possible. While downtime can still occur in a highly available system, the aim of high availability is to limit the duration of the downtime, not to completely eliminate it. Availability is the probability that a system will be able to respond to a request.
A fault tolerant system is one that can operate through a fault without any downtime. Fault tolerance aims to avoid downtime completely. If a failure within a system occurs, can the system continue to operate without any disruption? If it can, then the system is fault tolerant.
So what is the difference between high availability and fault tolerance? With a highly available system, failures that cause downtime will occur, but rarely.  The system is also able to recover from such failures. **But when the system is down, it cannot respond to requests.**
In a fault tolerant system, the system **can continue to operate in spite of a failure.**
In a complete system failure however, high availability and fault tolerance are not enough. Disaster recovery describes how the system can continue to operate when the cushion of high availability and fault tolerance disappears in a system wide failure.
![](assets/characteristics-01.jpeg)
All in one - high availability, fault tolerance, and disaster recovery in a single architecture
