---
status: learning
tags: [system-design, building-blocks, messaging-and-caching]
updated: 2026-12
---

# Distributed Monitoring

## Introduction

**Distributed Systems Complexity**: Modern IT infrastructure consists of interconnected hardware, distributed services, and network resources spread across multiple locations, making it challenging to maintain smooth operation and avoid application downtime.
**Failure Modes**: Components in distributed systems can experience failures such as hardware overload, unreachable servers, resource exhaustion in containers, or response latency issues, which can cascade and cause broader service disruptions.
**Service Interdependencies**: When one service fails, it can trigger failures in dependent services, leading to application unavailability, highlighting the need for early detection and isolation of issues.
**Monitoring Importance**: Monitoring is critical for analyzing complex, failure-prone distributed systems by collecting, interpreting, and visualizing data on interactions between concurrent processes.
**Proactive Issue Detection**: Effective monitoring enables early detection of trends and signals (e.g., performance degradation or impending failures) to address issues before they escalate, ensuring compliance with service-level agreements (SLAs).
What to measure/unit(metrics)
define threshold values of all metrics and the ability to inform appropriate stakeholders (alerts) when values are out of acceptable ranges
Monitoring systems that collect measurements, show data, and send warnings when something appears wrong are helpful for the support team.

## Metrics

**Metrics** objectively define what we should measure and what units will be appropriate. Metric values provide an insight into the system at any point in time

## What monitoring system do

- Monitor critical local processes on a server for crashes.
- Monitor any anomalies in the use of CPU/memory/disk/network bandwidth by a process on a server.
- Monitor overall server health, such as CPU, memory, disk, network bandwidth, average load, and so on.
- Monitor hardware component faults on a server, such as memory failures, failing or slowing disk, and so on.
- Monitor the server's ability to reach out-of-server critical services, such as network file systems and so on.
- Monitor all network switches, load balancers, and any other specialized hardware inside a data center.
- Monitor power consumption at the server, rack, and data center levels.
- Monitor any power events on the servers, racks, and data center.
- Monitor routing information and DNS for external clients.
- Monitor network links and paths' latency inside and across the data centers.
- Monitor network status at the peering points.
- Monitor overall service health that might span multiple data centers—for example, a CDN and its performance.

## What happens if a local or global monitoring system is down?

We can store the data locally and wait for the system to be up and running again. But there's a limit for the local data storage. So, either we delete previous data or we don't store new data. To make a decision, relevant policies need to be created.
![](assets/monitor-01.png)
![](assets/monitor-02.png)
