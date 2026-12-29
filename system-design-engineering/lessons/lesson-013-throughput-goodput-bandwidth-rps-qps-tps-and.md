# **Lesson 013 — Throughput, Goodput, Bandwidth, RPS, QPS, TPS and IOPS**

## **Phase 02 — Performance, Mathematics and Measurement Fundamentals**

# **1. Lesson Context and Engineering Motivation**

In Lesson 011, we established the foundations of engineering calculations, including time, data sizes, bandwidth and unit conversions.

In Lesson 012, we investigated latency, response time, service time, queueing delay, critical paths and resource contention.

We now investigate the other fundamental dimension of performance engineering:

**How much useful work can a system complete per unit of time?**

Consider an enterprise banking platform with the following operational metrics.

| Metric                               | Observed value — illustrative |
| ------------------------------------ | ----------------------------- |
| Incoming API requests                | 10,000 RPS                    |
| Successful API responses             | 9,500 RPS                     |
| Database queries                     | 45,000 QPS                    |
| Database transactions                | 3,000 TPS                     |
| Unique committed financial transfers | 2,500 TPS                     |
| Journal entries inserted             | 5,000 rows/s                  |
| Storage operations                   | 18,000 IOPS                   |
| Transaction-log generation           | 24 MB/s                       |
| Network traffic                      | 400 Mbit/s                    |
| Published events                     | 7,500 events/s                |

All these metrics describe throughput, but they measure fundamentally different kinds of work.

A banking platform processing 45,000 database queries per second is not necessarily processing 45,000 financial transactions per second.

A system generating 10,000 HTTP responses per second may still complete very few successful business operations if most responses are errors, retries or duplicate requests.

Incoming API requestsAPI GatewayApplication ServicesDatabase QueriesFinancial TransactionsDurable Journal EntriesTransaction LogBusiness EventsStorageReplication

Each architectural layer has its own:

- Unit of work.
- Arrival rate.
- Completion rate.
- Service capacity.
- Resource consumption.
- Throughput limitations.
- Definition of successful completion.

A performance engineer must understand how these measurements relate to one another.

The ultimate objective is not to maximize CPU utilization, network traffic, database QPS or even HTTP RPS.

**The objective is to maximize sustainable useful business throughput while preserving correctness, latency, reliability, security and cost requirements.**

# **2. Prerequisites and Learning Objectives**

## **2.1. Prerequisites**

| Previous lesson                   | Relevant foundation                          |
| --------------------------------- | -------------------------------------------- |
| 004 — Non-Functional Requirements | Performance and scalability requirements     |
| 005 — Client-Server Architecture  | Request processing and connection models     |
| 007 — Correctness and Invariants  | Definition of successful business operations |
| 010 — Engineering Trade-offs      | Capacity and architecture decisions          |
| 011 — Engineering Calculations    | Units, bandwidth and data volumes            |
| 012 — Latency and Response Time   | Service time, waiting time and queueing      |

## **2.2. Learning objectives**

By the end of this lesson, you should be able to calculate resource capacity from service demand, translate business workloads into infrastructure workloads, identify system bottlenecks, distinguish peak throughput from sustainable throughput, analyze throughput saturation and collapse, and design controlled throughput experiments.

You will also learn to apply operational performance laws to CPU, memory, storage, networks, connection pools, database transactions, replication and messaging infrastructure.

# **3. Terminology and Foundational Concepts**

## **3.1. Core throughput terminology**

| Term             | Definition                                                         | Typical unit                 |
| ---------------- | ------------------------------------------------------------------ | ---------------------------- |
| Throughput       | Work completed across a defined boundary per unit time             | Operations/s                 |
| Goodput          | Useful, successfully delivered work per unit time                  | Useful operations/s or bit/s |
| Bandwidth        | Data-transfer capacity of a communication or storage path          | bit/s or B/s                 |
| Arrival rate     | Rate at which work arrives at a boundary                           | Requests/s                   |
| Offered load     | Work presented to a system, including work it may reject           | Requests/s                   |
| Admitted load    | Work accepted into the system                                      | Requests/s                   |
| Completion rate  | Rate at which admitted operations terminate                        | Operations/s                 |
| RPS              | Requests per second                                                | Requests/s                   |
| QPS              | Queries per second                                                 | Queries/s                    |
| TPS              | Transactions per second                                            | Transactions/s               |
| MPS              | Messages per second                                                | Messages/s                   |
| EPS              | Events per second                                                  | Events/s                     |
| IOPS             | Input/output operations per second                                 | I/O operations/s             |
| Service demand   | Resource occupancy required per completed operation                | Resource-seconds/operation   |
| Service capacity | Maximum work rate supported by a resource under defined conditions | Operations/s                 |

Bandwidth can also refer to a frequency range in signal processing. Throughout this lesson, we use its data-transfer meaning.

## **3.2. Throughput formula**

Let:

- \\(N\\): number of completed operations.
- \\(T\\): measurement interval.

Then:

\\[ \boxed{X=\frac{N}{T}} \\]

Suppose an application completes 600,000 requests during a 60-second interval.

\\[ X=\frac{600000}{60} \\]

\\[ X=10000\ RPS \\]

This is the average completion throughput during that interval.

It does not establish that the system maintained exactly 10,000 RPS throughout the interval.

## **3.3. Arrival rate versus completion rate**

Arrival rate:

\\[ \lambda=\frac{N\_{arrived}}{T} \\]

Completion rate:

\\[ X=\frac{N\_{completed}}{T} \\]

These quantities may differ significantly during overload, startup, shutdown or workload bursts.

Suppose a service receives 1,200 requests per second but completes only 1,000 requests per second.

If every request is admitted and none are cancelled or dropped:

\\[ \frac{dQ}{dt}=\lambda-X \\]

\\[ \frac{dQ}{dt}=200\ requests/s \\]

After 30 seconds:

\\[ Q=200\times30=6000 \\]

The system accumulates 6,000 additional outstanding requests.

## **3.4. Offered load, admitted load and goodput**

Illustrative steady-state workload. Rejected requests, failures and duplicate successful attempts reduce useful throughput.

In this example:

\\[ X\_{offered}=12000 \\]

\\[ X\_{admitted}=10000 \\]

\\[ X\_{successful}=9500 \\]

\\[ X\_{goodput}=8000 \\]

Business efficiency relative to offered load:

\\[ \eta\_{business}=\frac{8000}{12000}=66.67\\% \\]

A dashboard showing only 10,000 completed requests per second would hide substantial wasted work.

## **3.5. RPS versus QPS versus TPS**

Consider a transfer API that performs:

1. One idempotency lookup.
2. Two account reads.
3. Two account updates.
4. One transfer insert.
5. Two journal inserts.
6. One outbox insert.

This produces nine SQL statements per successful transfer in our simplified implementation.

If the platform completes 1,000 transfers per second:

\\[ QPS=1000\times9=9000 \\]

Assuming each transfer uses one database transaction:

\\[ TPS=1000 \\]

Journal throughput:

\\[ X\_{journal}=1000\times2=2000\ rows/s \\]

These calculations depend on implementation boundaries. A stored procedure may execute nine internal statements while requiring only one application-to-database command.

Therefore, always specify whether QPS counts:

- Database commands.
- SQL statements.
- Stored-procedure invocations.
- Read queries only.
- All read and write statements.

## **3.6. Transaction terminology**

A transaction can mean different things at different layers.

| Transaction type        | Completion boundary                               |
| ----------------------- | ------------------------------------------------- |
| HTTP transaction        | Request-response exchange completed               |
| Database transaction    | Commit or rollback completed                      |
| Financial transaction   | Defined financial business outcome completed      |
| Distributed transaction | Required distributed atomicity protocol completed |
| Business workflow       | All required business stages completed            |

A single business transfer may involve multiple database transactions and multiple HTTP requests.

Never assume these TPS measurements are interchangeable.

# **4. Conceptual Mental Models**

## **4.1. A system as a production pipeline**

Imagine a banking system as a factory.

Gateway: 15,000 RPSApplication: 12,000 RPSDatabase: 8,000 RPSequivalentDurability: 10,000 RPSequivalentCompleted operations

After normalizing every stage to the same unit of work, the slowest required stage limits the system's theoretical throughput.

\\[ X\_{max}\leq\min(15000,12000,8000,10000) \\]

\\[ X\_{max}\leq8000\ RPS \\]

Adding application servers cannot eliminate the database bottleneck.

It may simply cause more requests to wait for database resources.

## **4.2. Throughput is a flow, concurrency is a stock**

Throughput is measured in operations per second.

Concurrency is measured in operations.

Latency is measured in seconds per operation.

Their relationship is central to performance engineering:

\\[ Concurrency\approx Throughput\times Latency \\]

This is Little's Law under appropriate stable-system and measurement-boundary conditions.

## **4.3. Resource occupancy versus useful work**

A system can have:

- High CPU utilization but low business goodput.
- High database QPS caused by inefficient queries.
- High network throughput caused by retransmissions.
- High storage IOPS caused by write amplification.
- High message throughput caused by duplicate delivery.
- High HTTP RPS caused by retries.

These are examples of resource consumption that may not translate into additional useful business outcomes.

## **4.4. Three distinct capacity concepts**

| Capacity concept     | Meaning                                                                                           |
| -------------------- | ------------------------------------------------------------------------------------------------- |
| Theoretical maximum  | Upper bound derived from resource demand and capacity                                             |
| Observed peak        | Highest throughput observed during a specified experiment                                         |
| Sustainable capacity | Throughput maintainable while satisfying latency, errors, correctness and operational constraints |

A system that briefly reaches 20,000 RPS but violates its latency SLO above 12,000 RPS should not automatically be provisioned on the assumption that 20,000 RPS is its sustainable capacity.

# **5. Mathematical Foundations and Operational Performance Laws**

Operational analysis derives useful performance relationships from measurable system quantities, without necessarily requiring exponential service-time or Poisson-arrival assumptions.

## **5.1. Fundamental notation**

| Symbol    | Meaning                                               |
| --------- | ----------------------------------------------------- |
| \\(T\\)   | Observation duration                                  |
| \\(A\\)   | Number of arrivals                                    |
| \\(C\\)   | Number of completions                                 |
| \\(B_k\\) | Busy time at resource \\(k\\)                         |
| \\(C_k\\) | Completions or visits at resource \\(k\\)             |
| \\(X\\)   | System throughput                                     |
| \\(X_k\\) | Resource throughput                                   |
| \\(V_k\\) | Mean visits to resource \\(k\\) per system completion |
| \\(S_k\\) | Mean service time per resource visit                  |
| \\(D_k\\) | Mean resource demand per system completion            |
| \\(U_k\\) | Resource utilization                                  |
| \\(m_k\\) | Number of equivalent parallel resource units          |
| \\(N\\)   | Mean population or closed-system concurrency          |
| \\(R\\)   | Mean response time                                    |
| \\(Z\\)   | Mean client think time                                |

## **5.2. Utilization law**

For a single resource:

\\[ U_k=\frac{B_k}{T} \\]

Mean service time:

\\[ S_k=\frac{B_k}{C_k} \\]

Resource throughput:

\\[ X_k=\frac{C_k}{T} \\]

Substituting:

\\[ U_k= \frac{C_k}{T} \frac{B_k}{C_k} \\]

Therefore:

\\[ \boxed{U_k=X_kS_k} \\]

Example:

A single CPU core processes 200 operations per second, each requiring 3 ms of CPU time.

\\[ U=200\times0.003=0.6 \\]

\\[ U=60\\% \\]

This is an operational relationship for consistently measured quantities. Finite observation windows may require accounting for partially completed work.

## **5.3. Forced-flow law**

Suppose each business operation visits a database resource \\(V_k\\) times on average.

\\[ V_k=\frac{C_k}{C} \\]

Then:

\\[ X_k=\frac{C_k}{T} \\]

\\[ X_k=\frac{C}{T}\frac{C_k}{C} \\]

Therefore:

\\[ \boxed{X_k=V_kX} \\]

Example:

\\[ X=2500\ transfers/s \\]

\\[ V\_{DB}=9\ statements/transfer \\]

\\[ X\_{DB}=2500\times9=22500\ statements/s \\]

The forced-flow law is fundamental to translating business throughput into infrastructure workloads.

## **5.4. Service demand law**

Service demand is the total resource service required per completed system operation.

\\[ D_k=V_kS_k \\]

Substituting the forced-flow law into the utilization law:

\\[ U_k=X_kS_k \\]

\\[ U_k=XV_kS_k \\]

Therefore:

\\[ \boxed{U_k=XD_k} \\]

For a resource with \\(m_k\\) equivalent parallel units, average utilization per unit is:

\\[ \boxed{U_k=\frac{XD_k}{m_k}} \\]

Here \\(D_k\\) is aggregate resource-seconds consumed per operation.

For CPU capacity, this means core-seconds per completed operation.

## **5.5. Bottleneck law**

Since utilization cannot exceed 100% of available capacity:

\\[ \frac{XD_k}{m_k}\leq1 \\]

Rearranging:

\\[ X\leq\frac{m_k}{D_k} \\]

For every required resource:

\\[ \boxed{X\_{max}\leq \min_k\left(\frac{m_k}{D_k}\right)} \\]

For a single-unit resource at each stage:

\\[ D\_{max}=\max_k D_k \\]

\\[ X\_{max}\leq\frac{1}{D\_{max}} \\]

This is an upper bound, not a guarantee. Resource imbalance, synchronization, workload variability and queueing can reduce achievable throughput.

## **5.6. Worked bottleneck example**

| Resource            | Parallel units  | Demand per operation | Theoretical capacity |
| ------------------- | --------------- | -------------------- | -------------------- |
| Application CPU     | 8 cores         | 2 ms                 | 4,000 operations/s   |
| Database CPU        | 16 cores        | 6 ms                 | 2,666.7 operations/s |
| Connection pool     | 100 connections | 50 ms                | 2,000 operations/s   |
| Serialized resource | 1               | 0.2 ms               | 5,000 operations/s   |

The system capacity bound is:

\\[ X\_{max}\leq\min(4000,2666.7,2000,5000) \\]

\\[ \boxed{X\_{max}\leq2000\ operations/s} \\]

The connection pool is the modeled bottleneck.

If connection occupancy is reduced from 50 ms to 25 ms:

\\[ X\_{pool}=\frac{100}{0.025}=4000 \\]

The new bottleneck becomes database CPU:

\\[ X\_{max}\leq2666.7 \\]

This illustrates **bottleneck migration**.

## **5.7. Interactive resource bottleneck calculator**

Application CPU cores

**8 cores**

Application CPU demand

**2 ms/op**

Database CPU cores

**16 cores**

Database CPU demand

**6 ms/op**

Connection pool size

**100**

Connection occupancy

**50 ms**

Planning utilization ceiling

**70%**

Application CPU

**4,000 ops/s**

Database CPU

**2,667 ops/s**

Connection pool

**2,000 ops/s**

Theoretical capacity bound

# **2,000**

operations/s

Headroom-adjusted planning rate

# **1,400**

operations/s

Current bottleneck: **Connection pool**

Assumes constant service demands and balanced parallel resources. The planning rate is not a measured SLO-compliant throughput guarantee.

## **5.8. Little's Law**

For a stable system with consistent boundaries:

\\[ \boxed{L=XR} \\]

Where \\(L\\) is the average number of operations inside the system.

Rearranging:

\\[ X=\frac{L}{R} \\]

Suppose 500 requests are in flight on average and mean response time is 100 ms.

\\[ X=\frac{500}{0.1}=5000\ RPS \\]

If mean response time rises to 250 ms while average concurrency remains 500:

\\[ X=\frac{500}{0.25}=2000\ RPS \\]

Little's Law relates observed quantities. It does not independently predict how latency changes when concurrency increases.

## **5.9. Interactive response-time law**

For a closed interactive workload with \\(N\\) clients, each alternating between request execution and think time:

\\[ N=X(R+Z) \\]

Therefore:

\\[ \boxed{X=\frac{N}{R+Z}} \\]

Suppose:

\\[ N=1000 \\]

\\[ R=0.2\ seconds \\]

\\[ Z=1.8\ seconds \\]

Then:

\\[ X=\frac{1000}{2}=500\ RPS \\]

Without think time:

\\[ X=\frac{1000}{0.2}=5000\ RPS \\]

This explains why 1,000 active banking customers do not necessarily generate 1,000 concurrent requests.

## **5.10. Asymptotic throughput bounds**

For a simplified closed queueing network:

\\[ X(N)\leq \min\left( \frac{N}{D+Z}, \frac{1}{D\_{max}} \right) \\]

Where:

- \\(D\\) is total service demand along the modeled route.
- \\(D\_{max}\\) is the largest single-resource service demand.

At low concurrency, throughput is population-limited.

At high concurrency, throughput becomes bottleneck-limited.

The approximate intersection is:

\\[ N^\*\approx\frac{D+Z}{D\_{max}} \\]

This is the intersection of theoretical bounds, not necessarily the actual saturation knee.

# **6. Internal Architecture and Resource Throughput Mechanisms**

## **6.1. Complete resource architecture**

A banking request consumes resources across multiple layers of the technology stack.

Incoming trafficNetwork interfaceOperating system networkstackAPI gatewayApplication thread poolApplication CPUDatabase connection poolDatabase query engineDatabase CPUBuffer poolStorage I/O subsystemTransaction log managerDurable log storageReplication networkReplica databaseTransactional outboxMessage brokerConsumers

Each resource has a different capacity dimension.

| Resource            | Primary capacity dimensions                      |
| ------------------- | ------------------------------------------------ |
| CPU                 | Core-seconds/s, instructions/s                   |
| Memory              | Capacity, memory bandwidth                       |
| Network             | Bit/s, packets/s, connections                    |
| Storage             | IOPS, MB/s, queue depth                          |
| Database            | CPU, statements/s, transactions/s, log bandwidth |
| Connection pool     | Concurrent occupied connections                  |
| Message broker      | Messages/s, bytes/s, partitions                  |
| Application runtime | CPU, allocations, worker availability            |

A system design must normalize these dimensions into a common business workload before comparing capacities.

## **6.2. CPU throughput**

For \\(m\\) CPU cores, with mean CPU demand \\(D\_{CPU}\\):

\\[ X\_{CPU}\leq\frac{m}{D\_{CPU}} \\]

Suppose an application has 16 cores and each request requires 4 ms of aggregate CPU time.

\\[ X\_{CPU}\leq\frac{16}{0.004} \\]

\\[ X\_{CPU}\leq4000\ RPS \\]

At a 70% planning utilization:

\\[ X\_{plan}=\frac{16(0.7)}{0.004} \\]

\\[ X\_{plan}=2800\ RPS \\]

### **Instruction-level approximation**

CPU execution time can also be approximated using:

\\[ T\_{CPU}= \frac{InstructionCount\times CPI} {ClockFrequency} \\]

Where CPI means cycles per instruction.

Assume:

- Clock frequency: 3 GHz.
- Instructions per request: 6 million.
- Average CPI: 1.5.

\\[ T\_{CPU}= \frac{6\times10^6\times1.5} {3\times10^9} \\]

\\[ T\_{CPU}=3\ ms \\]

A single core has an approximate theoretical capacity of:

\\[ X=\frac{1}{0.003}=333.33\ RPS \\]

Actual CPU capacity depends on cache misses, branch prediction, instruction-level parallelism, simultaneous multithreading, frequency scaling and memory stalls.

We will investigate these mechanisms in Phase 03.

## **6.3. Memory bandwidth throughput**

Suppose an analytical operation reads 20 MB of memory per execution.

The available effective memory bandwidth is 40 GB/s.

Using decimal units:

\\[ X\_{memory}\leq \frac{40000\ MB/s}{20\ MB/op} \\]

\\[ X\_{memory}\leq2000\ operations/s \\]

Adding CPU cores may provide little improvement when the workload already saturates memory bandwidth.

## **6.4. Connection pool throughput**

A connection pool is a finite-capacity resource.

Incoming requestsConnection wait queueConnection 1Connection 2Connection 3DatabaseRelease connection

For pool size \\(P\\) and mean connection occupancy \\(H\\):

\\[ X\_{pool}\leq\frac{P}{H} \\]

Suppose:

\\[ P=100,\quad H=40\ ms \\]

\\[ X\_{pool}\leq2500\ operations/s \\]

If connection occupancy increases to 100 ms:

\\[ X\_{pool}\leq1000\ operations/s \\]

0 ops/s3K ops/s6K ops/s9K ops/s12K ops/s1060110160200

Connection occupancy includes the entire interval from acquisition to release, including database execution, lock waits, network exchanges and application work performed while holding the connection.

A common architectural mistake is acquiring a database connection before calling an unrelated external service.

```csharp
// Inefficient resource occupancy pattern.

await connection.OpenAsync(cancellationToken);

// Connection remains occupied during unrelated I/O.
await fraudClient.CheckAsync(
    transfer,
    cancellationToken
);

await ExecuteTransactionAsync(
    connection,
    cancellationToken
);
```

Where business semantics permit, perform independent prechecks before acquiring the database connection.

```csharp
// Reduced connection occupancy.

await fraudClient.CheckAsync(
    transfer,
    cancellationToken
);

await connection.OpenAsync(cancellationToken);

await ExecuteTransactionAsync(
    connection,
    cancellationToken
);
```

Authoritative balance, idempotency and other transactional invariants must still be checked within the appropriate transaction boundary.

# **7. Network Bandwidth, Throughput and Goodput**

## **7.1. Network throughput layers**

A network can carry several layers of overhead.

Conceptual protocol layering. Relative widths are illustrative, not actual protocol overhead ratios.

Network line rate includes transmitted data that may not be useful application payload.

Overhead can include Ethernet framing, IP headers, TCP or UDP headers, TLS records, HTTP headers, acknowledgments, retransmissions and application metadata.

## **7.2. Payload efficiency**

Define:

\\[ \eta\_{payload}= \frac{UsefulPayloadBytes}{TotalTransmittedBytes} \\]

Then:

\\[ Goodput=WireThroughput\times\eta\_{payload} \\]

Suppose a 1 Gbit/s link carries traffic with 90% useful payload efficiency.

\\[ Goodput=10^9\times0.9 \\]

\\[ Goodput=900\ Mbit/s \\]

Converting to bytes:

\\[ Goodput=\frac{900}{8}=112.5\ MB/s \\]

## **7.3. Ethernet and TCP overhead example**

Consider an illustrative full-sized Ethernet transmission with:

| Component                     | Size    |
| ----------------------------- | ------- |
| TCP application payload       | 1,460 B |
| TCP header                    | 20 B    |
| IPv4 header                   | 20 B    |
| Ethernet header               | 14 B    |
| Ethernet frame check sequence | 4 B     |
| Preamble and start delimiter  | 8 B     |
| Interframe gap equivalent     | 12 B    |
| Total wire-time equivalent    | 1,538 B |

Assumptions include a 1,500-byte IP MTU, no TCP options, no VLAN tag and no additional TLS or application overhead.

Payload efficiency:

\\[ \eta=\frac{1460}{1538} \\]

\\[ \eta\approx94.93\\% \\]

The corresponding idealized payload rate on a 1 Gbit/s link is approximately:

\\[ 949.3\ Mbit/s \\]

This excludes reverse-direction acknowledgments, retransmissions, congestion and host processing limitations.

## **7.4. Retransmission overhead**

Suppose a system must transmit 100 MB of useful data, but retransmissions add 5 MB.

\\[ \eta\_{retransmission}= \frac{100}{105} \\]

\\[ \eta=95.24\\% \\]

A more general model:

\\[ X\_{useful}= \frac{B\_{wire}\eta\_{protocol}} {1+r} \\]

Where \\(r\\) is retransmitted bytes divided by original transmitted bytes.

This is a byte-accounting model. TCP congestion control may reduce actual throughput substantially beyond the direct retransmission overhead.

## **7.5. Bandwidth-delay product**

A transport connection needs sufficient outstanding data to utilize a high-bandwidth, high-latency path.

\\[ BDP=Bandwidth\times RTT \\]

For a 1 Gbit/s link and 80 ms RTT:

\\[ BDP=10^9\times0.08 \\]

\\[ BDP=80,000,000\ bits \\]

\\[ BDP=10\ MB \\]

Approximately 10 MB of outstanding data is required to fill this idealized network path.

If the effective transport window is only 1 MB:

\\[ X\_{window}\leq\frac{Window}{RTT} \\]

\\[ X\_{window}\leq\frac{1}{0.08} \\]

\\[ X\_{window}\leq12.5\ MB/s \\]

Despite the 1 Gbit/s physical link, the window-limited throughput is approximately 100 Mbit/s.

## **7.6. Interactive network goodput calculator**

Network line rate

**1000 Mbit/s**

Protocol payload efficiency

**95%**

Retransmitted bytes / original bytes

**2%**

Round-trip time

**80 ms**

Effective useful-data window

**4 MB**

Modeled goodput ceiling

# **50.00 MB/s**

Bandwidth-delay product

# **10.00 MB**

Protocol-adjusted capacity

## **116.42 MB/s**

Window-limited capacity

## **50.00 MB/s**

**Current modeled bottleneck:** Transport window and RTT

Simplified steady-state model. Excludes congestion-control dynamics, packet-processing limits and startup behavior.

## **7.7. Network packet-rate bottlenecks**

A network device can reach its packet-processing limit before reaching its bandwidth limit.

Suppose a device supports 500,000 packets per second.

For an average 100-byte wire-equivalent packet:

\\[ X=500000\times100\times8 \\]

\\[ X=400\ Mbit/s \\]

For an average 1,500-byte wire-equivalent packet:

\\[ X=500000\times1500\times8 \\]

\\[ X=6\ Gbit/s \\]

Small packets can therefore impose high CPU and packet-processing costs despite modest aggregate bandwidth.

# **8. Storage Throughput, IOPS and I/O Architecture**

## **8.1. IOPS versus bandwidth**

IOPS measures the number of I/O operations completed per second.

Storage bandwidth measures the number of bytes transferred per second.

For fixed I/O size:

\\[ \boxed{Bandwidth=IOPS\times BlockSize} \\]

Suppose a storage device completes 10,000 IOPS using 4 KiB blocks.

\\[ Bandwidth=10000\times4096 \\]

\\[ =40,960,000\ B/s \\]

\\[ =40.96\ MB/s \\]

\\[ =39.0625\ MiB/s \\]

The same IOPS rate with 64 KiB operations would require:

\\[ 10000\times65536 =655.36\ MB/s \\]

## **8.2. Internal storage architecture**

Database storage engineOperating system I/OinterfaceBlock layerSubmission queuesStorage controllerDevice cacheFlash translation layerNAND channels and diesCompletion queuesApplication completion

Modern NVMe storage can process multiple outstanding operations using submission and completion queues.

Storage performance depends on device parallelism, controller behavior, block size, queue depth, access pattern, read/write mixture, cache behavior and durability requirements.

## **8.3. Sequential versus random I/O**

**Sequential access**

Adjacent blocks. Typical of log writes, scans and large file transfers.

**Random access**

Nonadjacent blocks. Typical of index lookups and transactional workloads.

| Characteristic     | Sequential I/O           | Random I/O              |
| ------------------ | ------------------------ | ----------------------- |
| Access locality    | High                     | Lower                   |
| Typical block size | Larger                   | Often smaller           |
| HDD seek overhead  | Lower                    | Higher                  |
| SSD behavior       | Often bandwidth-oriented | Often IOPS-oriented     |
| Banking example    | WAL, backups             | Account and index pages |

SSDs eliminate mechanical seek latency but do not eliminate all performance differences between sequential and random access.

## **8.4. Storage queue depth**

Queue depth is the number of outstanding I/O operations within a defined storage boundary.

Using Little's Law:

\\[ QD=IOPS\times T\_{IO} \\]

Therefore:

\\[ IOPS=\frac{QD}{T\_{IO}} \\]

Suppose average I/O latency is 0.2 ms and average queue depth is 32.

\\[ IOPS=\frac{32}{0.0002} \\]

\\[ IOPS=160000 \\]

This is a relationship between average outstanding I/O and observed latency. Treating latency as constant while increasing queue depth is only a planning approximation.

At high queue depths, storage latency may increase substantially.

## **8.5. Joint IOPS and bandwidth limits**

Suppose a storage volume has:

- Maximum 20,000 IOPS.
- Maximum 500 MB/s bandwidth.

For I/O size \\(b\\):

\\[ IOPS\_{effective}\leq \min\left( IOPS\_{limit}, \frac{Bandwidth\_{limit}}{b} \right) \\]

| Block size | IOPS ceiling | Effective bandwidth ceiling |
| ---------- | ------------ | --------------------------- |
| 4 KiB      | 20,000       | 81.92 MB/s                  |
| 8 KiB      | 20,000       | 163.84 MB/s                 |
| 16 KiB     | 20,000       | 327.68 MB/s                 |
| 32 KiB     | 15,259       | 500 MB/s                    |
| 64 KiB     | 7,629        | 500 MB/s                    |
| 128 KiB    | 3,815        | 500 MB/s                    |

The crossover block size is:

\\[ b^\*=\frac{500000000}{20000} \\]

\\[ b^\*=25000\ B \\]

Approximately 24.41 KiB.

Below this point, the simplified model is IOPS-limited. Above it, the model is bandwidth-limited.

## **8.6. Interactive storage capacity calculator**

Provisioned IOPS

**20,000**

Storage bandwidth

**500 MB/s**

Block size

4 KiB8 KiB16 KiB64 KiB128 KiB

Average outstanding I/O

**32**

Assumed mean I/O latency

**0.5 ms**

Provisioned IOPS

**20,000 IOPS**

Bandwidth limit

**61,035 IOPS**

Queue-depth model

**64,000 IOPS**

Modeled effective IOPS

# **20,000**

Effective data throughput

# **163.84 MB/s**

Assumes fixed block size and latency. Actual device throughput and latency must be measured together.

## **8.7. Read and write workload mixtures**

Suppose a database workload generates 70% reads and 30% writes.

Assume:

- Read service demand: 0.1 ms.
- Write service demand: 0.4 ms.

For an idealized single serialized storage resource:

\\[ D\_{mixed}=0.7(0.1)+0.3(0.4) \\]

\\[ D\_{mixed}=0.19\ ms \\]

\\[ X\_{max}\leq\frac{1000}{0.19} \\]

\\[ X\_{max}\leq5263.16\ IOPS \\]

Real storage devices have internal parallelism and shared read/write behavior, so independently measured read and write maximum IOPS cannot simply be combined using this formula unless the service-demand model is appropriate.

## **8.8. Logical versus physical IOPS**

A database may execute 50,000 logical page reads per second but only 2,000 physical reads per second because many pages are already in memory.

For a simplified cache model:

\\[ IOPS\_{physical,read} = Reads\_{logical}(1-h) \\]

With a 96% buffer hit ratio:

\\[ 50000(1-0.96)=2000 \\]

Physical write IOPS may additionally include dirty-page flushing, transaction logs, checkpoints, temporary files and maintenance operations.

**Database QPS, logical page operations and physical storage IOPS are three different measurement layers.**

# **9. Throughput, Latency, Concurrency and Saturation**

## **9.1. Fundamental throughput curve**

At low concurrency, additional concurrent operations can improve resource utilization.

Eventually, a resource becomes saturated.

Beyond saturation, additional concurrency primarily increases waiting time.

0 ops/s1K ops/s2K ops/s3K ops/s4K ops/s1101201301400

Illustrative saturation and collapse curve, not measured production data.

Three operating regions are visible.

| Region        | Behavior                                      |
| ------------- | --------------------------------------------- |
| Underutilized | Throughput increases as concurrency increases |
| Saturated     | Throughput approaches a capacity ceiling      |
| Overloaded    | Contention and overhead may reduce throughput |

Throughput collapse is not inevitable. A well-controlled system may plateau instead of collapsing.

## **9.2. Throughput collapse mechanisms**

Possible causes include excessive context switching, cache thrashing, garbage collection pressure, lock contention, deadlocks and transaction retries, connection exhaustion, storage congestion, network retransmissions and retry storms.

Concurrency increasesResource saturationWaiting time increasesMore outstanding requestsMemory and contentionincreaseEffective service demandincreasesUseful throughput decreasesTimeouts and retries

The important distinction is that service demand may itself become load-dependent.

Instead of:

\\[ X\_{max}=\frac{m}{D} \\]

We may need:

\\[ X\_{max}(N)\leq\frac{m}{D(N)} \\]

As contention increases, \\(D(N)\\) may grow.

## **9.3. Universal Scalability Law — introduction**

The Universal Scalability Law provides an empirical model for normalized capacity.

\\[ C(N)= \frac{N} {1+\alpha(N-1)+\beta N(N-1)} \\]

Where:

- \\(N\\): concurrency or parallel resource count, depending on the experiment.
- \\(\alpha\\): fitted contention parameter.
- \\(\beta\\): fitted coherency or coordination parameter.
- \\(C(N)\\): capacity normalized to single-unit throughput.

If:

\\[ \alpha=0,\quad\beta=0 \\]

Then:

\\[ C(N)=N \\]

This represents ideal linear scaling.

If \\(\alpha>0\\), scalability is limited by contention.

If \\(\beta>0\\), coordination overhead can eventually produce retrograde scalability.

The full mathematical treatment will appear in Lesson 076.

## **9.4. Interactive scalability demonstration**

Concurrency

**32**

Contention parameter α

**0.030**

Coordination parameter β

**0.0010**

Normalized throughput

# **10.95×**

Scaling efficiency

# **34.2%**

Best concurrency in tested range

## **31**

Modeled peak capacity

## **10.95×**

Illustrative Universal Scalability Law model. Parameters are adjustable assumptions, not fitted measurements.

## **9.5. Why maximum throughput is not the best operating point**

Consider the following illustrative load-test results.

| Offered load | Goodput   | p99 latency | Error rate |
| ------------ | --------- | ----------- | ---------- |
| 1,000 RPS    | 999 RPS   | 45 ms       | 0.1%       |
| 2,000 RPS    | 1,998 RPS | 80 ms       | 0.1%       |
| 3,000 RPS    | 2,994 RPS | 150 ms      | 0.2%       |
| 4,000 RPS    | 3,960 RPS | 290 ms      | 1.0%       |
| 5,000 RPS    | 4,700 RPS | 850 ms      | 6.0%       |
| 6,000 RPS    | 4,500 RPS | 2,400 ms    | 25.0%      |

Suppose the requirements are:

\\[ p99\leq300\ ms \\]

\\[ ErrorRate\leq0.5\\% \\]

The highest tested compliant offered load is 3,000 RPS, even though peak observed goodput is 4,700 RPS.

Sustainable capacity must be defined by the complete service contract.

# **10. Architectural Alternatives and Throughput Optimization**

## **10.1. Serial processing versus pipelining**

Consider three processing stages:

| Stage         | Service duration |
| ------------- | ---------------- |
| A — Validate  | 2 ms             |
| B — Process   | 5 ms             |
| C — Serialize | 3 ms             |

Without overlap:

\\[ T\_{operation}=2+5+3=10\ ms \\]

\\[ X\_{serial}=100\ operations/s \\]

With independent pipelined stages, steady-state throughput is limited by the slowest stage:

\\[ X\_{pipeline}=\frac{1000}{5}=200\ operations/s \\]

The first operation completes after 10 ms.

Subsequent operations can complete every 5 ms once the pipeline is filled.

Pipelining improves throughput without necessarily improving the latency of an individual operation.

## **10.2. Pipeline completion time**

For \\(k\\) stages with durations \\(S_1,\ldots,S_k\\), and \\(n\\) operations:

\\[ T\_{pipeline}(n)= \sum\_{i=1}^{k}S_i+ (n-1)\max_i(S_i) \\]

For 100 operations:

\\[ T=10+99(5) \\]

\\[ T=505\ ms \\]

Throughput:

\\[ X=\frac{100}{0.505} \\]

\\[ X=198.02\ operations/s \\]

As the workload grows:

\\[ \lim\_{n\to\infty}X(n) =\frac{1}{S\_{max}} \\]

This assumes deterministic service times, sufficient buffering and independent stage resources.

## **10.3. Batching**

Batching amortizes fixed overhead across multiple operations.

Suppose:

- Fixed request overhead: 2 ms.
- Incremental processing cost: 0.1 ms per record.
- Batch size: \\(b\\).

Then:

\\[ T\_{batch}=2+0.1b \\]

\\[ X\_{batch}=\frac{1000b}{2+0.1b} \\]

| Batch size | Batch duration | Throughput      |
| ---------- | -------------- | --------------- |
| 1          | 2.1 ms         | 476 records/s   |
| 10         | 3 ms           | 3,333 records/s |
| 50         | 7 ms           | 7,143 records/s |
| 100        | 12 ms          | 8,333 records/s |
| 500        | 52 ms          | 9,615 records/s |

The asymptotic throughput ceiling is:

\\[ \lim\_{b\to\infty} \frac{1000b}{2+0.1b} =10000\ records/s \\]

Batching cannot eliminate the incremental processing cost.

## **10.4. Batch-fill latency**

For evenly spaced arrivals at rate \\(\lambda\\), a full batch of size \\(b\\) has approximate average batch-fill waiting time:

\\[ E[W\_{fill}]=\frac{b-1}{2\lambda} \\]

At 1,000 records/s and batch size 100:

\\[ E[W\_{fill}]=\frac{99}{2000} \\]

\\[ E[W\_{fill}]=49.5\ ms \\]

Batching improves throughput but introduces additional waiting before processing begins.

## **10.5. Interactive batching calculator**

Batch size

**50 records**

Fixed batch overhead

**2 ms**

Incremental processing cost

**0.10 ms/record**

Record arrival rate

**1,000/s**

Batch service capacity

# **7,142/s**

Average batch-fill delay

# **24.50 ms**

Batch execution time

## **7.00 ms**

Throughput gain over single record

## **15.00×**

Fill plus service latency, excluding additional queueing: 31.50 ms.

## **10.6. Architectural trade-off matrix**

| Technique          | Throughput mechanism             | Potential cost                        |
| ------------------ | -------------------------------- | ------------------------------------- |
| Batching           | Amortizes fixed overhead         | Batch-fill latency                    |
| Pipelining         | Overlaps independent stages      | Buffering and flow control            |
| Parallel execution | Uses additional resources        | Contention and coordination           |
| Async I/O          | Reduces blocked worker occupancy | Async state and scheduling            |
| Caching            | Reduces downstream demand        | Invalidation and consistency          |
| Compression        | Reduces byte-transfer demand     | Additional CPU demand                 |
| Partitioning       | Distributes workload             | Skew and cross-partition coordination |
| Read replicas      | Distributes read workload        | Replication lag                       |
| Connection pooling | Avoids establishment overhead    | Finite pool capacity                  |
| Load shedding      | Protects useful throughput       | Rejected requests                     |
| Group commit       | Amortizes durable log flushes    | Commit coordination delay             |

# **11. Database Transaction Throughput and Durable Storage**

## **11.1. Database throughput is multidimensional**

A database does not have one universal TPS capacity.

Its achievable throughput depends on the workload.

| Workload                  | Dominant resources                          |
| ------------------------- | ------------------------------------------- |
| Primary-key reads         | CPU, memory, random I/O                     |
| Large analytical scans    | CPU, memory bandwidth, sequential I/O       |
| Small inserts             | Transaction log, indexes, CPU               |
| Account updates           | Locks, log generation, CPU                  |
| Large batch inserts       | Log bandwidth, storage bandwidth            |
| Complex joins             | CPU, memory grants, temporary storage       |
| High-contention transfers | Lock serialization and transaction duration |

A database benchmark reporting 100,000 read-only TPS cannot establish that the same database supports 100,000 durable financial transfer TPS.

## **11.2. Financial transaction execution**

BEGIN TRANSACTIONIdempotency lookupAcquire account locksValidate balance and limitsDebit source accountCredit destination accountInsert journal entriesInsert transfer and outboxrecordsGenerate transaction-logrecordsRequired durable log flushRequired replicaacknowledgmentCOMMIT acknowledgedRelease transactionalresources

This is a conceptual execution flow. Real database engines can generate log records throughout the transaction and overlap logging, flushing and replication.

Each committed transfer consumes:

\\[ D\_{transfer}= \begin{cases} CPU\ demand\\\ Connection\ occupancy\\\ Lock\ occupancy\\\ Logical\ page\ operations\\\ Physical\ I/O\\\ Log\ bytes\\\ Replication\ bytes \end{cases} \\]

Each dimension must be modeled separately.

## **11.3. WAL and transaction-log throughput**

Write-ahead logging requires the appropriate log records to become durable before corresponding dirty data pages can be written durably, and before a fully durable commit is acknowledged.

A simplified log-generation model is:

\\[ B\_{log}=X\_{TPS}\times L\_{txn} \\]

Where:

- \\(B\_{log}\\): generated log bytes per second.
- \\(X\_{TPS}\\): committed transactions per second.
- \\(L\_{txn}\\): average generated log bytes per transaction.

Suppose:

\\[ X\_{TPS}=5000 \\]

\\[ L\_{txn}=12\ KiB=12288\ B \\]

Then:

\\[ B\_{log}=5000\times12288 \\]

\\[ B\_{log}=61.44\ MB/s \\]

If the available sustainable log-write bandwidth is 100 MB/s:

\\[ X\_{log}\leq\frac{100000000}{12288} \\]

\\[ X\_{log}\leq8138\ TPS \\]

This excludes unrelated database transactions and additional logging overhead.

## **11.4. Log bandwidth versus log flush latency**

A transaction log may be limited by either byte throughput or durable flush frequency.

Suppose:

- Durable flush latency: 2 ms.
- Each transaction requires its own serialized flush.
- No overlapping flushes or group commit.

Then:

\\[ X\_{flush}\leq\frac{1}{0.002} \\]

\\[ X\_{flush}\leq500\ TPS \\]

Even if log storage supports 1 GB/s of sequential writes, the transaction workload may still be limited to approximately 500 TPS by the serialized flush requirement.

This is why storage bandwidth alone cannot predict commit throughput.

## **11.5. Group commit**

Group commit allows multiple transactions to share a durable log flush.

The diagram illustrates flush sharing, not an exact database timing trace.

If an average of \\(g\\) transactions share each serialized flush:

\\[ X\_{flush}\leq\frac{g}{T\_{flush}} \\]

For:

\\[ g=16,\quad T\_{flush}=2\ ms \\]

\\[ X\_{flush}\leq8000\ TPS \\]

Group commit does not inherently weaken durability. Every transaction must still satisfy the configured durable acknowledgment contract.

## **11.6. Combined transaction-log capacity model**

The combined upper bound is:

\\[ \boxed{ X\_{log}\leq \min\left( \frac{B\_{log,max}}{L\_{txn}}, \frac{g}{T\_{flush}} \right) } \\]

Using:

- Log bandwidth: 100 MB/s.
- Log generation: 12 KiB/transaction.
- Flush latency: 2 ms.
- Group size: 16.

\\[ X\_{log}\leq\min(8138,8000) \\]

\\[ X\_{log}\leq8000\ TPS \\]

Actual group size and flush latency are workload-dependent and often interact with transaction concurrency.

## **11.7. Interactive database commit capacity model**

Transaction-log bandwidth

**100 MB/s**

Log bytes per transaction

**12 KiB**

Durable flush latency

**2 ms**

Mean transactions per flush

**16**

Log bandwidth limit

## **8,138 TPS**

Flush frequency limit

## **8,000 TPS**

Combined modeled commit ceiling

# **8,000 TPS**

**Bottleneck:** Durable flush frequency

Assumes serialized flushes, fixed average group size and no competing log workload. Not a database benchmark.

## **11.8. Hot-account transaction bottlenecks**

Suppose every transfer involving a particular settlement account requires an exclusive lock held for 4 ms.

The maximum rate for transactions contending on that serialized account resource is approximately:

\\[ X\_{hotAccount}\leq\frac{1}{0.004} \\]

\\[ X\_{hotAccount}\leq250\ TPS \\]

The database may support thousands of TPS across independent accounts while supporting only 250 TPS against this particular hot account.

This is a fundamental example of logical serialization limiting horizontal scalability.

Possible design approaches include shortening the critical section, eliminating unnecessary shared updates, redesigning aggregation and partitioning business operations where their invariants permit.

Simply removing the lock would not be a valid optimization if doing so violates financial correctness.

# **12. Workload Mixtures, Throughput Amplification and Goodput**

## **12.1. Mixed-workload service demand**

Enterprise systems rarely execute one homogeneous operation.

Suppose a banking API has the following workload mix.

| Operation           | Workload proportion | CPU demand |
| ------------------- | ------------------- | ---------- |
| Balance inquiry     | 50%                 | 1 ms       |
| Transaction history | 30%                 | 4 ms       |
| Transfer            | 15%                 | 6 ms       |
| Statement export    | 5%                  | 30 ms      |

Weighted mean CPU demand:

\\[ D\_{mix}=\sum_i p_iD_i \\]

\\[ D\_{mix} =0.5(1)+0.3(4)+0.15(6)+0.05(30) \\]

\\[ D\_{mix}=4.1\ ms \\]

For eight CPU cores:

\\[ X\_{CPU}\leq\frac{8}{0.0041} \\]

\\[ X\_{CPU}\leq1951.22\ RPS \\]

Although statement exports represent only 5% of requests, they consume:

\\[ \frac{0.05(30)}{4.1} =36.59\\% \\]

of modeled CPU demand.

Balance inquiries

Statement exports

Transaction history

Transfers

This is why workload composition is as important as aggregate RPS.

## **12.2. Multi-class utilization law**

For workload classes \\(c=1,\ldots,n\\):

\\[ \boxed{ U_k=\frac{\sum_cX_cD\_{kc}}{m_k} } \\]

Each workload class contributes its own resource demand.

For a database supporting reads, transfers and reports:

\\[ U\_{DB}= \frac{ X\_{read}D\_{read}+ X\_{transfer}D\_{transfer}+ X\_{report}D\_{report} }{m\_{DB}} \\]

Capacity planning becomes a set of simultaneous resource constraints:

\\[ \sum_cX_cD\_{kc}\leq m_kU\_{target,k} \\]

This is the basis of more advanced capacity-region and optimization models.

## **12.3. Throughput amplification**

One business operation can generate many downstream operations.

Define:

\\[ A_k=\frac{X_k}{X\_{business}} \\]

For a successful transfer producing:

- Nine SQL statements.
- Two journal entries.
- Three events.
- Two replica copies of the generated log.

The corresponding amplification factors are:

| Downstream work   | Amplification        |
| ----------------- | -------------------- |
| SQL statements    | 9×                   |
| Journal entries   | 2×                   |
| Events            | 3×                   |
| Replica log bytes | 2× primary log bytes |

These factors are not directly additive because they have different units.

## **12.4. Retry amplification**

Suppose an attempt fails independently with probability \\(p\\), and the operation permits at most \\(r\\) retries after the initial attempt.

Expected number of attempts:

\\[ E[A]=\sum\_{k=0}^{r}p^k \\]

For \\(p\neq1\\):

\\[ \boxed{ E[A]=\frac{1-p^{r+1}}{1-p} } \\]

With a 10% failure probability and two retries:

\\[ E[A]=1+0.1+0.01 \\]

\\[ E[A]=1.11 \\]

At 10,000 new business operations per second:

\\[ X\_{attempts}=10000(1.11) \\]

\\[ X\_{attempts}=11100\ attempts/s \\]

The eventual success probability under these assumptions is:

\\[ P\_{success}=1-p^{r+1} \\]

\\[ P\_{success}=1-0.1^3=0.999 \\]

Expected business goodput, assuming successful attempts correspond to distinct correctly completed operations:

\\[ X\_{goodput}=10000(0.999) \\]

\\[ X\_{goodput}=9990\ operations/s \\]

Independent failure probabilities are often unrealistic during infrastructure outages. Retries may experience strongly correlated failures.

## **12.5. Goodput efficiency**

Define attempt efficiency:

\\[ \eta\_{attempt}= \frac{UniqueSuccessfulOperations}{TotalAttempts} \\]

For the preceding example:

\\[ \eta\_{attempt}= \frac{9990}{11100} =90\\% \\]

Under the independent, constant-failure-probability model, this ratio equals \\(1-p\\).

However, increasing retries changes total demand and may itself increase failure probability under overload.

## **12.6. Interactive retry and goodput calculator**

New business operations

**10,000/s**

Failure probability per attempt

**10%**

Maximum retries

01235

Attempt-processing capacity

**12,000/s**

Required attempt throughput

# **11,100/s**

Expected successful operations\*

# **9,990/s**

Retry amplification

## **1.110×**

Required capacity utilization

## **92.5%**

\*Assumes independent failures, constant failure probability, correct deduplication and sufficient capacity.

## **12.7. Idempotency and duplicate throughput**

Suppose a transfer API receives:

| Outcome                                        | Rate    |
| ---------------------------------------------- | ------- |
| New unique transfers committed                 | 2,000/s |
| Duplicate requests returning existing receipts | 300/s   |
| Failed requests                                | 100/s   |
| Total completed requests                       | 2,400/s |

Successful HTTP response throughput:

\\[ X\_{HTTP,success}=2300\ RPS \\]

Financial goodput:

\\[ X\_{financial}=2000\ TPS \\]

Returning an existing receipt is useful to the customer, but it must not be counted as a new financial transfer.

The correct measurement boundary depends on the business metric.

# **13. Failure Scenarios, Reliability and Throughput Protection**

## **13.1. Conservation of work**

For a system boundary over a measurement interval:

\\[ L\_{end}=L\_{start}+A-C-D \\]

Where:

- \\(A\\): admitted operations.
- \\(C\\): completed operations, including defined terminal failures.
- \\(D\\): operations removed without completion under the chosen accounting convention.

Rejected requests that were never admitted are accounted for separately.

Suppose:

\\[ L\_{start}=100 \\]

\\[ A=10000,\quad C=9500,\quad D=200 \\]

Then:

\\[ L\_{end}=100+10000-9500-200 \\]

\\[ L\_{end}=400 \\]

This accounting identity is valuable for detecting missing telemetry and growing backlogs.

## **13.2. Backpressure**

Backpressure prevents upstream producers from overwhelming downstream consumers.

ProducerBounded queueConsumerDatabaseCapacity feedbackResource pressure

If the producer generates 5,000 messages/s but consumers process only 4,000 messages/s:

\\[ GrowthRate=1000\ messages/s \\]

A queue with 100,000 free message slots fills in approximately:

\\[ T\_{fill}=\frac{100000}{1000} \\]

\\[ T\_{fill}=100\ seconds \\]

A queue absorbs temporary bursts. It does not create additional sustained processing capacity.

## **13.3. Backlog drain time**

Suppose a message backlog contains 1 million messages.

Consumer capacity:

\\[ \mu=5000\ messages/s \\]

Continuing arrivals:

\\[ \lambda=3000\ messages/s \\]

Net drain rate:

\\[ X\_{drain}=\mu-\lambda=2000 \\]

Drain time:

\\[ T\_{drain}= \frac{1000000}{2000} \\]

\\[ T\_{drain}=500\ seconds \\]

Approximately 8 minutes and 20 seconds.

If arrival rate equals or exceeds consumer capacity, the backlog cannot drain under this constant-rate model.

## **13.4. Admission control and load shedding**

A system should protect the resources required for successful business processing.

For example, during banking overload:

| Workload                    | Possible admission policy                |
| --------------------------- | ---------------------------------------- |
| Financial transfer          | Reserved capacity and strict correctness |
| Balance inquiry             | Bounded concurrency and rate limits      |
| Statement export            | Defer or queue                           |
| Background reporting        | Reduce processing rate                   |
| Nonessential refresh        | Temporarily reject                       |
| Repeated duplicate requests | Efficient idempotent lookup              |

A rejected request is preferable to an uncontrolled resource collapse that prevents all customers from completing critical transactions.

Admission control must be explicit, observable and consistent with business and fairness requirements.

## **13.5. Reliability and financial correctness invariants**

| Invariant | Requirement                                                       |
| --------- | ----------------------------------------------------------------- |
| INV01     | Count unique financial outcomes independently of request attempts |
| INV02     | Never acknowledge financial success before required commit        |
| INV03     | Preserve double-entry conservation                                |
| INV04     | Preserve idempotency under retries                                |
| INV05     | Bound outstanding work                                            |
| INV06     | Record failures, rejections and cancellations                     |
| INV07     | Distinguish accepted operations from completed operations         |
| INV08     | Preserve required durability under optimization                   |
| INV09     | Prevent uncontrolled retry amplification                          |
| INV10     | Measure throughput alongside latency and error rate               |

# **14. Technology Comparison and Implementation Investigation**

## **14.1. Throughput instrumentation by technology**

| Technology        | Relevant measurements                                   |
| ----------------- | ------------------------------------------------------- |
| ASP.NET Core      | HTTP request rate, active requests, request duration    |
| .NET runtime      | CPU, allocation rate, thread-pool activity              |
| SQL Server        | Batch requests/s, transactions/s, log bytes flushed/s   |
| PostgreSQL        | Commits, rollbacks, statements, WAL generation          |
| MySQL             | Queries, transactions, redo generation, buffer activity |
| Redis             | Operations/s, network bytes/s, latency                  |
| Kafka             | Records/s, bytes/s, consumer lag                        |
| Azure Service Bus | Incoming/outgoing messages, throttling                  |
| Linux             | CPU, block I/O, network throughput                      |
| Prometheus        | Counter rates, histogram rates                          |
| OpenTelemetry     | Standardized metrics and tracing                        |

## **14.2. SQL Server throughput counters**

```sql
SELECT
    object_name,
    counter_name,
    instance_name,
    cntr_value,
    cntr_type
FROM sys.dm_os_performance_counters
WHERE counter_name IN (
    'Batch Requests/sec',
    'Transactions/sec',
    'Log Bytes Flushed/sec',
    'Log Flushes/sec',
    'Page reads/sec',
    'Page writes/sec'
)
ORDER BY object_name, counter_name, instance_name;
```

Despite names ending in `/sec`, some DMV counter values are cumulative and require two samples.

For cumulative counters:

\\[ Rate= \frac{Counter(t_2)-Counter(t_1)} {t_2-t_1} \\]

Always interpret `cntr_type` and the counter's documented semantics.

`Batch Requests/sec` is not equivalent to SQL statement QPS or unique committed banking transfers.

## **14.3. PostgreSQL transaction counters**

```sql
SELECT
    datname,
    xact_commit,
    xact_rollback,
    blks_read,
    blks_hit,
    tup_inserted,
    tup_updated,
    tup_deleted,
    stats_reset
FROM pg_stat_database
WHERE datname = current_database();
```

Capture two snapshots to calculate transaction rates:

\\[ TPS\_{commit}= \frac{\Delta xact\\\_commit}{\Delta t} \\]

WAL generation:

```sql
SELECT
    wal_records,
    wal_fpi,
    wal_bytes,
    stats_reset
FROM pg_stat_wal;
```

\\[ WAL\_{MB/s}= \frac{\Delta wal\\\_bytes} {\Delta t\times10^6} \\]

These statistics have different scopes. Database transaction statistics and cluster-level WAL statistics cannot always be directly attributed to the same workload.

## **14.4. MySQL throughput counters**

```sql
SHOW GLOBAL STATUS
WHERE Variable_name IN (
    'Questions',
    'Queries',
    'Com_commit',
    'Com_rollback',
    'Innodb_os_log_written',
    'Innodb_buffer_pool_reads',
    'Innodb_buffer_pool_read_requests',
    'Innodb_data_reads',
    'Innodb_data_writes'
);
```

Counter availability and semantics depend on the MySQL version.

`Com_commit` counts explicit commit statements and should not be treated as a complete measure of all committed transactions, particularly when autocommit is used.

## **14.5. Prometheus throughput calculations**

API request rate:

```promql
sum(rate(http_requests_total[5m]))
```

Successful response rate:

```promql
sum(
  rate(http_requests_total{status=~"2.."}[5m])
)
```

Unique committed transfer rate:

```promql
sum(
  rate(banking_transfers_committed_total[5m])
)
```

Retry amplification:

```promql
sum(rate(banking_transfer_attempts_total[5m]))
/
sum(rate(banking_transfer_requests_total[5m]))
```

The metric names above are illustrative application-defined names.

For authoritative financial reporting, derive unique committed transfer counts from durable transaction records or an appropriately deduplicated durable event pipeline. An in-memory application counter alone is not a financial source of truth.

## **14.6. Linux performance investigation**

```bash
# CPU and scheduling
mpstat -P ALL 1

# Extended block-device statistics
iostat -xz 1

# Network interface throughput
sar -n DEV 1

# Per-process resource consumption
pidstat -u -d -w 1

# Memory, scheduling and I/O overview
vmstat 1
```

Useful correlations:

| Observation                      | Investigation                                |
| -------------------------------- | -------------------------------------------- |
| High CPU and flat throughput     | CPU saturation                               |
| Low CPU and high storage latency | Storage bottleneck                           |
| High IOPS but low MB/s           | Small-block workload                         |
| High MB/s but modest IOPS        | Large-block workload                         |
| High database waits and low CPU  | Locks, I/O or resource contention            |
| Increasing consumer lag          | Producer rate exceeds consumer capacity      |
| High RPS but low financial TPS   | Errors, duplicates or workload amplification |

# **15. Standalone C#/.NET and Python Implementations**

## **15.1. C# throughput and bounded-concurrency laboratory**

This implementation measures a finite burst of simulated asynchronous operations using a fixed number of workers.

Create the application:

```bash
dotnet new console -n ThroughputLab
cd ThroughputLab
```

Replace `Program.cs`:

```csharp

using System.Diagnostics;

public sealed record ExperimentResult(
    int Workers,
    int Completed,
    double ElapsedSeconds,
    double Throughput,
    double MeanServiceMs,
    double MeanResponseMs,
    double P95ResponseMs
);

public static class ThroughputExperiment
{
    public static async Task<ExperimentResult> RunAsync(
        int requests,
        int workers,
        int serviceMs,
        CancellationToken cancellationToken = default)
    {
        if (requests <= 0 ||
            workers <= 0 ||
            serviceMs <= 0)
        {
            throw new ArgumentOutOfRangeException();
        }

        int next = -1;
        int completed = 0;

        var serviceTimes = new double[requests];
        var responseTimes = new double[requests];

        long arrival = Stopwatch.GetTimestamp();

        async Task WorkerAsync()
        {
            while (true)
            {
                cancellationToken.ThrowIfCancellationRequested();

                int id = Interlocked.Increment(ref next);

                if (id >= requests)
                    return;

                long started = Stopwatch.GetTimestamp();

                // Simulated nonblocking I/O.
                await Task.Delay(
                    serviceMs,
                    cancellationToken
                );

                long ended = Stopwatch.GetTimestamp();

                serviceTimes[id] =
                    Stopwatch.GetElapsedTime(
                        started,
                        ended
                    ).TotalMilliseconds;

                responseTimes[id] =
                    Stopwatch.GetElapsedTime(
                        arrival,
                        ended
                    ).TotalMilliseconds;

                Interlocked.Increment(ref completed);
            }
        }

        Task[] tasks = Enumerable
            .Range(0, workers)
            .Select(_ => WorkerAsync())
            .ToArray();

        await Task.WhenAll(tasks);

        double elapsed =
            Stopwatch.GetElapsedTime(arrival)
                .TotalSeconds;

        Array.Sort(responseTimes);

        int rank = (int)Math.Ceiling(
            requests * 0.95
        );

        return new ExperimentResult(
            workers,
            completed,
            elapsed,
            completed / elapsed,
            serviceTimes.Average(),
            responseTimes.Average(),
            responseTimes[rank - 1]
        );
    }
}

public static class Program
{
    public static async Task Main()
    {
        // Warm-up.
        await ThroughputExperiment.RunAsync(
            requests: 32,
            workers: 4,
            serviceMs: 5
        );

        foreach (int workers in new[] { 1, 4, 16, 32 })
        {
            var result =
                await ThroughputExperiment.RunAsync(
                    requests: 240,
                    workers: workers,
                    serviceMs: 5
                );

            Console.WriteLine(
                $"Workers: {result.Workers}"
            );

            Console.WriteLine(
                $"Completed: {result.Completed}"
            );

            Console.WriteLine(
                $"Throughput: {result.Throughput:F2} ops/s"
            );

            Console.WriteLine(
                $"Mean service: {result.MeanServiceMs:F3} ms"
            );

            Console.WriteLine(
                $"Mean response: {result.MeanResponseMs:F3} ms"
            );

            Console.WriteLine(
                $"p95 response: {result.P95ResponseMs:F3} ms"
            );

            Console.WriteLine();
        }
    }
}

```

Run:

```bash
dotnet run -c Release
```

### **Internal implementation behavior**

The workers represent independent service slots.

`Interlocked.Increment` assigns unique request identifiers without requiring a global monitor lock.

`Task.Delay` simulates asynchronous waiting rather than CPU-intensive computation.

`Stopwatch` provides monotonic elapsed-time measurements.

All requests are modeled as arriving at the beginning of the experiment. Therefore, response time includes waiting for a worker.

This is a finite-burst experiment, not an open-loop steady-state load test.

## **15.2. C# throughput counter implementation**

The following class maintains separate counters for attempts, successes, failures, rejections and unique business completions.

```csharp
using System.Diagnostics.Metrics;

public sealed class BankingMetrics
{
    private static readonly Meter Meter =
        new("Banking.Throughput");

    private readonly Counter<long> _attempts =
        Meter.CreateCounter<long>(
            "banking.transfer.attempts"
        );

    private readonly Counter<long> _successes =
        Meter.CreateCounter<long>(
            "banking.transfer.successful_responses"
        );

    private readonly Counter<long> _failures =
        Meter.CreateCounter<long>(
            "banking.transfer.failures"
        );

    private readonly Counter<long> _rejections =
        Meter.CreateCounter<long>(
            "banking.transfer.rejections"
        );

    private readonly Counter<long> _committed =
        Meter.CreateCounter<long>(
            "banking.transfer.new_commits"
        );

    public void AttemptStarted() =>
        _attempts.Add(1);

    public void SuccessfulResponse() =>
        _successes.Add(1);

    public void Failed() =>
        _failures.Add(1);

    public void Rejected() =>
        _rejections.Add(1);

    public void NewCommitObserved() =>
        _committed.Add(1);
}
```

The application should increment `NewCommitObserved` only when it observes a newly committed transfer, not when it returns an existing idempotent result.

There remains a crash window between database commit and metric recording. Durable financial records must remain authoritative.

## **15.3. C# resource capacity estimator**

```csharp
public sealed record ResourceCapacity(
    string Name,
    double AvailableUnits,
    double DemandPerOperation,
    double TargetUtilization
)
{
    public double MaximumThroughput =>
        AvailableUnits / DemandPerOperation;

    public double PlanningThroughput =>
        MaximumThroughput * TargetUtilization;
}

public static class CapacityEstimator
{
    public static ResourceCapacity FindBottleneck(
        IEnumerable<ResourceCapacity> resources)
    {
        var items = resources.ToArray();

        if (items.Length == 0)
            throw new ArgumentException(
                "At least one resource is required."
            );

        foreach (var resource in items)
        {
            if (!double.IsFinite(resource.AvailableUnits) ||
                !double.IsFinite(resource.DemandPerOperation) ||
                !double.IsFinite(resource.TargetUtilization) ||
                resource.AvailableUnits <= 0 ||
                resource.DemandPerOperation <= 0 ||
                resource.TargetUtilization <= 0 ||
                resource.TargetUtilization > 1)
            {
                throw new ArgumentException(
                    $"Invalid resource: {resource.Name}"
                );
            }
        }

        return items.MinBy(
            x => x.PlanningThroughput
        )!;
    }
}
```

Usage:

```csharp
ResourceCapacity[] resources =
{
    new("Application CPU", 8, 0.002, 0.70),
    new("Database CPU", 16, 0.006, 0.70),
    new("Connections", 100, 0.050, 0.80)
};

var bottleneck =
    CapacityEstimator.FindBottleneck(resources);

Console.WriteLine(bottleneck.Name);

Console.WriteLine(
    bottleneck.PlanningThroughput
);
```

Expected result:

```plaintext
Connections
1600
```

The input units must be compatible. CPU demand is measured in core-seconds per operation, while connection demand is measured in connection-seconds per operation.

## **15.4. Python mixed-workload capacity model**

```python

from dataclasses import dataclass
import math


@dataclass(frozen=True)
class Workload:
    name: str
    fraction: float
    cpu_ms: float
    sql_statements: float
    physical_ios: float
    log_bytes: float


workloads = [
    Workload("balance", 0.50, 1, 1, 0.2, 0),
    Workload("history", 0.30, 4, 2, 2, 0),
    Workload("transfer", 0.15, 6, 9, 8, 12288),
    Workload("export", 0.05, 30, 4, 40, 0),
]


def estimate(workloads, offered_rps):
    if not math.isfinite(offered_rps) or offered_rps < 0:
        raise ValueError("Invalid offered load")

    if not math.isclose(
        sum(w.fraction for w in workloads),
        1.0
    ):
        raise ValueError("Fractions must sum to one")

    for w in workloads:
        values = (
            w.fraction,
            w.cpu_ms,
            w.sql_statements,
            w.physical_ios,
            w.log_bytes,
        )

        if any(
            not math.isfinite(v) or v < 0
            for v in values
        ):
            raise ValueError("Invalid workload demand")

    return {
        "cpu_cores": sum(
            offered_rps * w.fraction * w.cpu_ms / 1000
            for w in workloads
        ),
        "sql_qps": sum(
            offered_rps * w.fraction * w.sql_statements
            for w in workloads
        ),
        "storage_iops": sum(
            offered_rps * w.fraction * w.physical_ios
            for w in workloads
        ),
        "log_mb_s": sum(
            offered_rps * w.fraction * w.log_bytes / 1e6
            for w in workloads
        ),
    }


result = estimate(workloads, 2000)

for name, value in result.items():
    print(f"{name}: {value:.4f}")

```

Expected mathematical output:

```plaintext
cpu_cores: 8.2000
sql_qps: 5300.0000
storage_iops: 7800.0000
log_mb_s: 3.6864
```

The workload model allows application-level throughput to be translated into several infrastructure capacity dimensions.

# **16. Enterprise Banking Engineering Scenario — Complete Throughput and Capacity Case Study**

We will extend the conceptual banking workload used in Lessons 011 and 012.

The objective is to translate business traffic into API, CPU, database, storage, transaction-log, replication and messaging capacity requirements.

All production workload assumptions in this section are illustrative. The synthetic experiments in Section 17 are actual executions.

## **16.1. Business workload requirements**

| Requirement                        | Assumption                                            |
| ---------------------------------- | ----------------------------------------------------- |
| Daily financial transfers          | 2,000,000                                             |
| Daily API requests                 | 22,000,000                                            |
| Peak-to-average traffic multiplier | 10×                                                   |
| Peak financial transfer throughput | Approximately 232 TPS                                 |
| Peak combined API throughput       | Approximately 2,546 RPS                               |
| Transfer latency SLO               | p99 ≤ 300 ms                                          |
| Financial correctness              | Atomic double-entry transfer                          |
| Durability                         | Local durable commit and required synchronous replica |
| Replication topology               | Primary plus two replicas                             |
| Journal entries per transfer       | 2                                                     |
| Business events per transfer       | 3                                                     |

Average transfer throughput:

\\[ X\_{transfer,avg}= \frac{2000000}{86400} \\]

\\[ X\_{transfer,avg}=23.15\ TPS \\]

Peak planning throughput:

\\[ X\_{transfer,peak}=23.15\times10 \\]

\\[ X\_{transfer,peak}\approx232\ TPS \\]

Average API throughput:

\\[ X\_{API,avg}= \frac{22000000}{86400} \\]

\\[ X\_{API,avg}=254.63\ RPS \\]

Peak:

\\[ X\_{API,peak}\approx2546\ RPS \\]

## **16.2. High-level banking architecture**

Mobile and web clientsLoad balancer and APIgatewayStateless banking APIinstancesBalance serviceHistory serviceTransfer serviceFraud serviceDatabase connection poolsPrimary financial databaseTransaction log storageSynchronous replicaAsynchronous replicaTransactional outboxEvent publisherMessage brokerNotificationsReconciliationAnalytics and risk

The database remains authoritative for financial balances, transfer outcomes and journal records.

The outbox enables reliable asynchronous event publication without requiring notification and analytics consumers to execute inside the financial transaction.

## **16.3. Peak workload composition**

Assume the following peak request mixture.

| Operation           | Peak rate | Proportion |
| ------------------- | --------- | ---------- |
| Balance inquiries   | 1,800 RPS | 70.70%     |
| Transaction history | 514 RPS   | 20.19%     |
| Financial transfers | 232 RPS   | 9.11%      |
| Total               | 2,546 RPS | 100%       |

For the baseline model, every transfer request represents a distinct successful transfer. Retries and failures will be introduced separately.

## **16.4. Resource demand assumptions**

| Resource demand per operation | Balance | History | Transfer |
| ----------------------------- | ------- | ------- | -------- |
| Application CPU               | 1 ms    | 3 ms    | 5 ms     |
| Database CPU                  | 0.5 ms  | 4 ms    | 8 ms     |
| SQL statements                | 1       | 2       | 9        |
| Connection occupancy          | 4 ms    | 15 ms   | 35 ms    |
| Physical data I/O             | 0.2     | 3       | 8        |
| Generated transaction log     | 0       | 0       | 12 KiB   |
| Request payload               | 0.5 KiB | 1 KiB   | 2 KiB    |
| Response payload              | 1 KiB   | 20 KiB  | 2 KiB    |

Fractional I/O demand represents an average across many operations.

The physical data I/O assumptions exclude transaction-log writes, which are modeled separately.

## **16.5. Application CPU capacity**

Using the multi-class utilization law:

\\[ D\_{CPU,total} =\sum_cX_cD_c \\]

Balance inquiries:

\\[ 1800(0.001)=1.8\ cores \\]

Transaction history:

\\[ 514(0.003)=1.542\ cores \\]

Transfers:

\\[ 232(0.005)=1.16\ cores \\]

Total:

\\[ D\_{app}=1.8+1.542+1.16 \\]

\\[ \boxed{D\_{app}=4.502\ CPU\ cores} \\]

Suppose we deploy three application instances, each with four equivalent CPU cores.

\\[ m\_{app}=12 \\]

Modeled utilization:

\\[ U\_{app}=\frac{4.502}{12} \\]

\\[ U\_{app}=37.52\\% \\]

After losing one application instance:

\\[ m\_{remaining}=8 \\]

\\[ U\_{failover}=\frac{4.502}{8} \\]

\\[ U\_{failover}=56.28\\% \\]

The deployment satisfies an illustrative 70% CPU planning ceiling even after one instance is lost.

This calculation does not establish memory, network or runtime capacity.

## **16.6. Database CPU capacity**

Balance inquiries:

\\[ 1800(0.0005)=0.9\ cores \\]

Transaction history:

\\[ 514(0.004)=2.056\ cores \\]

Transfers:

\\[ 232(0.008)=1.856\ cores \\]

Total:

\\[ D\_{DB}=0.9+2.056+1.856 \\]

\\[ \boxed{D\_{DB}=4.812\ cores} \\]

With eight equivalent database CPU cores:

\\[ U\_{DB}=\frac{4.812}{8}=60.15\\% \\]

At a 70% target utilization:

\\[ AvailablePlanningCPU=8(0.7)=5.6 \\]

Fixed-workload-mix scaling factor:

\\[ F\_{DB,plan}=\frac{5.6}{4.812} \\]

\\[ F\_{DB,plan}=1.164 \\]

Planning API throughput:

\\[ X\_{DB,plan}=2546(1.164) \\]

\\[ \boxed{X\_{DB,plan}\approx2963\ RPS} \\]

The database CPU model suggests approximately 16.4% additional peak workload headroom before reaching the chosen utilization ceiling.

## **16.7. Database QPS**

Balance inquiries:

\\[ QPS\_{balance}=1800(1)=1800 \\]

Transaction history:

\\[ QPS\_{history}=514(2)=1028 \\]

Transfers:

\\[ QPS\_{transfer}=232(9)=2088 \\]

Total:

\\[ QPS\_{total}=1800+1028+2088 \\]

\\[ \boxed{QPS\_{total}=4916} \\]

The database receives approximately 4,916 modeled SQL statements per second, despite the financial transfer rate being only 232 TPS.

## **16.8. Financial journal throughput**

Each transfer generates two journal entries.

\\[ X\_{journal}=232(2) \\]

\\[ \boxed{X\_{journal}=464\ rows/s} \\]

Daily journal growth:

\\[ 2000000(2)=4000000\ rows/day \\]

Annual journal growth:

\\[ 4000000(365) \\]

\\[ =1.46\ billion\ rows/year \\]

For an assumed 256-byte logical journal record:

\\[ B\_{journal,peak}=464(256) \\]

\\[ =118784\ B/s \\]

\\[ =0.118784\ MB/s \\]

This is logical record payload, not total physical database-write bandwidth.

Indexes, page modifications, transaction logging, replication and storage-engine overhead increase resource consumption.

## **16.9. Database connection pool capacity**

Balance connections:

\\[ L\_{balance}=1800(0.004)=7.2 \\]

History connections:

\\[ L\_{history}=514(0.015)=7.71 \\]

Transfer connections:

\\[ L\_{transfer}=232(0.035)=8.12 \\]

Total:

\\[ L\_{connections}=7.2+7.71+8.12 \\]

\\[ \boxed{L\_{connections}=23.03} \\]

Suppose the database has a shared application connection budget of 90 connections.

The three application instances are each configured with a maximum pool size of 30.

Average modeled occupancy:

\\[ U\_{pool}=\frac{23.03}{90} \\]

\\[ U\_{pool}=25.59\\% \\]

At a planning occupancy ceiling of 80%:

\\[ F\_{pool,plan}= \frac{90(0.8)}{23.03} \\]

\\[ F\_{pool,plan}=3.126 \\]

This assumes balanced connection usage across application instances and compatible connection pools.

### **Important implementation detail**

ADO.NET pools are generally scoped by process and connection configuration, not automatically shared globally across all application instances.

A maximum pool size of 100 configured on ten application instances may allow approximately 1,000 connections for a matching pool configuration, subject to database and provider limits.

Always calculate aggregate connection budgets.

## **16.10. Storage IOPS requirements**

Balance physical I/O:

\\[ IOPS\_{balance}=1800(0.2)=360 \\]

History physical I/O:

\\[ IOPS\_{history}=514(3)=1542 \\]

Transfer physical I/O:

\\[ IOPS\_{transfer}=232(8)=1856 \\]

Total data IOPS:

\\[ IOPS\_{data}=360+1542+1856 \\]

\\[ \boxed{IOPS\_{data}=3758} \\]

Assume an average physical I/O size of 8 KiB:

\\[ B\_{data}=3758(8192) \\]

\\[ B\_{data}=30.785536\ MB/s \\]

Suppose the data volume supports:

- 10,000 IOPS.
- 200 MB/s.
- Planning utilization ceiling: 70%.

IOPS utilization:

\\[ U\_{IOPS}=\frac{3758}{10000} \\]

\\[ U\_{IOPS}=37.58\\% \\]

Bandwidth utilization:

\\[ U\_{BW}=\frac{30.785536}{200} \\]

\\[ U\_{BW}=15.39\\% \\]

The modeled data-storage resource is more constrained by IOPS than bandwidth.

## **16.11. Transaction-log bandwidth**

Each transfer generates an assumed 12 KiB of log records.

\\[ B\_{log}=232(12288) \\]

\\[ B\_{log}=2850816\ B/s \\]

\\[ \boxed{B\_{log}=2.850816\ MB/s} \\]

Daily log generation:

\\[ 2000000(12288) \\]

\\[ =24.576\ GB/day \\]

Annual log generation:

\\[ 24.576(365) \\]

\\[ =8969.24\ GB/year \\]

Approximately 8.97 TB/year of generated log data, excluding unrelated database activity.

This is cumulative generated data, not necessarily retained log-file capacity. Log truncation, backup and retention policies determine storage occupancy.

## **16.12. Durable log flush capacity**

Assume:

- Log storage bandwidth: 50 MB/s.
- Mean durable flush latency: 2 ms.
- Average group commit size: four transactions.

Bandwidth limit:

\\[ X\_{log,BW}= \frac{50000000}{12288} \\]

\\[ X\_{log,BW}=4069.01\ TPS \\]

Flush limit:

\\[ X\_{flush}=\frac{4}{0.002} \\]

\\[ X\_{flush}=2000\ TPS \\]

Combined bound:

\\[ X\_{commit}\leq2000\ TPS \\]

At the baseline 232 TPS:

\\[ U\_{flush,model}=\frac{232}{2000} \\]

\\[ U\_{flush,model}=11.6\\% \\]

The assumed group size of four may not hold at low load. If each transfer requires a separate flush, the serialized flush ceiling becomes 500 TPS.

This sensitivity must be investigated using actual database measurements.

## **16.13. Replication traffic**

The architecture has one primary and two replicas.

Assume both replicas receive the generated transaction-log stream.

\\[ B\_{replication}=2B\_{log} \\]

\\[ B\_{replication}=2(2.850816) \\]

\\[ =5.701632\ MB/s \\]

In network units:

\\[ B\_{replication}=45.613056\ Mbit/s \\]

With an assumed 90% payload efficiency:

\\[ B\_{wire}=\frac{45.613056}{0.9} \\]

\\[ \boxed{B\_{wire}\approx50.68\ Mbit/s} \\]

Each replica receives approximately 2.85 MB/s of log payload at peak.

Replication may introduce additional protocol traffic, compression, retransmissions and acknowledgment costs.

The synchronous replica can also limit commit throughput through acknowledgment latency, flow control and available in-flight replication work. Those limits require a separate measured replication model.

## **16.14. API network bandwidth**

### **Incoming request traffic**

Balance:

\\[ 1800(512)=921600\ B/s \\]

History:

\\[ 514(1024)=526336\ B/s \\]

Transfer:

\\[ 232(2048)=475136\ B/s \\]

Total ingress:

\\[ B\_{ingress}=1923072\ B/s \\]

\\[ =1.923072\ MB/s \\]

### **Outgoing response traffic**

Balance:

\\[ 1800(1024)=1843200\ B/s \\]

History:

\\[ 514(20480)=10526720\ B/s \\]

Transfer:

\\[ 232(2048)=475136\ B/s \\]

Total egress:

\\[ B\_{egress}=12845056\ B/s \\]

\\[ =12.845056\ MB/s \\]

At 90% payload efficiency:

\\[ B\_{ingress,wire}\approx17.09\ Mbit/s \\]

\\[ B\_{egress,wire}\approx114.18\ Mbit/s \\]

For a full-duplex link, ingress and egress should normally be evaluated separately.

Transaction-history responses dominate API egress bandwidth despite representing only about 20% of requests.

## **16.15. Message and event throughput**

Each committed transfer generates three logical business events.

\\[ X\_{events}=232(3) \\]

\\[ \boxed{X\_{events}=696\ events/s} \\]

Assume each event is 2 KiB.

\\[ B\_{events}=696(2048) \\]

\\[ B\_{events}=1.425408\ MB/s \\]

If each event is independently delivered to four subscriptions:

\\[ X\_{deliveries}=696(4) \\]

\\[ X\_{deliveries}=2784\ deliveries/s \\]

Consumer payload throughput:

\\[ B\_{delivery}=2784(2048) \\]

\\[ =5.701632\ MB/s \\]

Broker ingress messages, broker replication and consumer deliveries must be measured separately.

## **16.16. Consolidated capacity model**

Peak API workload

# **2,546 RPS**

Financial goodput target

# **232 TPS**

SQL statement throughput

# **4,916 QPS**

Data storage workload

# **3,758 IOPS**

Application CPU

**37.5%**

Database CPU

**60.1%**

Connection occupancy

**25.6%**

Data storage IOPS

**37.6%**

Data storage bandwidth

**15.4%**

Log bandwidth

**5.7%**

Modeled log flush capacity

**11.6%**

API egress, 1 Gbit/s

**11.4%**

Dashed markers represent selected planning utilization ceilings. Database CPU is the closest modeled resource to its planning ceiling.

## **16.17. Theoretical maximum versus planning capacity**

Normalize each resource to the same fixed banking workload mixture.

| Resource                   | Theoretical workload multiplier | Planning multiplier |
| -------------------------- | ------------------------------- | ------------------- |
| Application CPU            | 2.665×                          | 1.866×              |
| Database CPU               | 1.663×                          | 1.164×              |
| Connection pool            | 3.908×                          | 3.126×              |
| Data storage IOPS          | 2.661×                          | 1.863×              |
| Data storage bandwidth     | 6.497×                          | 4.547×              |
| Log bandwidth              | 17.539×                         | 12.277×             |
| Modeled log flush capacity | 8.621×                          | 6.034×              |

Database CPU is the limiting resource among those modeled.

Theoretical API throughput bound:

\\[ X\_{max}\leq2546\frac{8}{4.812} \\]

\\[ \boxed{X\_{max}\leq4232.75\ RPS} \\]

Corresponding financial transfer throughput:

\\[ X\_{transfer,max}\leq232\frac{8}{4.812} \\]

\\[ X\_{transfer,max}\leq385.70\ TPS \\]

At the 70% database CPU planning ceiling:

\\[ X\_{API,plan}\approx2963\ RPS \\]

\\[ X\_{transfer,plan}\approx270\ TPS \\]

These are conditional capacity bounds. Fraud-service capacity, broker limits, synchronous replica behavior, hot-account contention and actual latency distributions have not been quantified.

## **16.18. Retry amplification in the banking workload**

Suppose 5% of transfer attempts fail independently and at most two retries are allowed.

\\[ E[A]=1+0.05+0.05^2 \\]

\\[ E[A]=1.0525 \\]

At 232 new transfer requests per second:

\\[ X\_{attempts}=232(1.0525) \\]

\\[ X\_{attempts}=244.18/s \\]

Additional transfer attempts:

\\[ 244.18-232=12.18/s \\]

Expected successful unique transfers:

\\[ X\_{goodput}=232(1-0.05^3) \\]

\\[ X\_{goodput}=231.971\ TPS \\]

If failed attempts consume the same database CPU demand as successful attempts, the additional database CPU requirement is approximately:

\\[ 12.18(0.008)=0.09744\ cores \\]

Revised database CPU demand:

\\[ D\_{DB}=4.812+0.09744 \\]

\\[ D\_{DB}=4.90944\ cores \\]

Revised utilization:

\\[ U\_{DB}=\frac{4.90944}{8} \\]

\\[ U\_{DB}=61.37\\% \\]

Real failed attempts may consume less or more work than successful attempts. Unknown commit outcomes may require a dedicated idempotency lookup rather than full transaction re-execution.

## **16.19. Interactive banking capacity simulator**

Traffic multiplier

**1.0×**

Application CPU cores

**12**

Database CPU cores

**8**

Total database connections

**90**

Provisioned data IOPS

**10,000**

Transfer attempt failure (%)

**5**

Original API workload

# **2,546 RPS**

Required transfer attempts

# **244.2/s**

Application CPU

38.0%

Database CPU

61.4%

Connection pool

26.1%

Data storage IOPS

38.6%

Resource-headroom planning rate

# **2,904 RPS**

Corresponding modeled financial goodput

# **264.6 TPS**

**Planning bottleneck:** Database CPU\


Four-resource fixed-mix model with two permitted retries. Assumes equal resource demand per transfer attempt. Does not include all production dependencies or establish p99 compliance.

## **16.20. Architectural capacity improvement strategy**

The modeled database CPU bottleneck suggests several engineering alternatives.

| Alternative                               | Expected mechanism                 | Trade-off                    |
| ----------------------------------------- | ---------------------------------- | ---------------------------- |
| Improve query plans                       | Reduce CPU demand per operation    | Index and query maintenance  |
| Cache eligible balance reads              | Reduce database visits             | Freshness and correctness    |
| Move eligible history queries to replicas | Reduce primary CPU demand          | Replica lag                  |
| Increase database CPU capacity            | Increase available core-seconds    | Cost                         |
| Isolate expensive reporting               | Reduce mixed-workload interference | Infrastructure complexity    |
| Reduce duplicate work                     | Improve business goodput           | Idempotency design           |
| Partition suitable workloads              | Distribute resource demand         | Cross-partition coordination |

The correct optimization is determined by measured bottleneck behavior, not simply by the largest infrastructure component.

# **17. Practical Laboratories and Controlled Experiments**

Two Python experiments were actually executed for this lesson:

1. A bounded asynchronous concurrency and throughput experiment.
2. An in-memory SQLite journal batching experiment.

Neither is a production banking benchmark.

## **Laboratory 1 — Concurrency versus throughput**

### **Objective**

Measure how increasing the number of independent asynchronous service slots changes completion throughput.

### **Experimental configuration**

| Parameter                     | Value                 |
| ----------------------------- | --------------------- |
| Operations per run            | 240                   |
| Simulated service duration    | 5 ms                  |
| Worker configurations         | 1, 4, 16, 32          |
| Repetitions per configuration | 3                     |
| Workload                      | Finite burst          |
| Runtime                       | Python asyncio        |
| Timing source                 | `time.perf_counter()` |

### **Mathematical prediction**

For \\(N\\) operations, \\(c\\) workers and fixed service duration \\(S\\):

\\[ T\_{burst}= \left\lceil\frac{N}{c}\right\rceil S \\]

Therefore:

\\[ X\_{burst}= \frac{N} {\lceil N/c\rceil S} \\]

For a large steady workload:

\\[ X\_{steady,max}\approx\frac{c}{S} \\]

The finite-burst equation accounts for a partially occupied final wave.

### **Python implementation**

```python

import asyncio
import time
import statistics


async def trial(concurrency, requests=240):
    queue = asyncio.Queue()

    for i in range(requests):
        queue.put_nowait(i)

    service_times = []
    started = time.perf_counter()

    async def worker():
        while not queue.empty():
            queue.get_nowait()

            service_start = time.perf_counter()

            # Simulated asynchronous I/O.
            await asyncio.sleep(0.005)

            service_times.append(
                time.perf_counter() - service_start
            )

    await asyncio.gather(
        *(worker() for _ in range(concurrency))
    )

    elapsed = time.perf_counter() - started

    return (
        requests / elapsed,
        statistics.mean(service_times) * 1000
    )


async def main():
    for concurrency in [1, 4, 16, 32]:
        results = [
            await trial(concurrency)
            for _ in range(3)
        ]

        median_throughput = statistics.median(
            result[0] for result in results
        )

        median_service = statistics.median(
            result[1] for result in results
        )

        print(
            concurrency,
            round(median_throughput, 2),
            round(median_service, 3)
        )


asyncio.run(main())

```

### **Actual execution results**

| Workers | Theoretical finite-burst throughput | Measured median throughput | Median mean service time |
| ------- | ----------------------------------- | -------------------------- | ------------------------ |
| 1       | 200 ops/s                           | 194.58 ops/s               | 5.138 ms                 |
| 4       | 800 ops/s                           | 779.56 ops/s               | 5.129 ms                 |
| 16      | 3,200 ops/s                         | 3,066.86 ops/s             | 5.207 ms                 |
| 32      | 6,000 ops/s                         | 5,633.53 ops/s             | 5.303 ms                 |

Theoretical finite-burst capacity

Measured median throughput

0 ops/s2K ops/s4K ops/s6K ops/s8K ops/s141632

### **Measured efficiency**

| Workers | Measured/theoretical finite-burst capacity |
| ------- | ------------------------------------------ |
| 1       | 97.29%                                     |
| 4       | 97.45%                                     |
| 16      | 95.84%                                     |
| 32      | 93.89%                                     |

The measured throughput with 32 workers is:

\\[ Speedup=\frac{5633.53}{194.58} \\]

\\[ Speedup\approx28.95 \\]

Relative scaling efficiency:

\\[ \eta\_{scale}=\frac{28.95}{32} \\]

\\[ \eta\_{scale}\approx90.48\\% \\]

### **Interpretation**

The simulated downstream service duration remained close to 5 ms.

Throughput increased because multiple asynchronous waits overlapped.

The experiment demonstrates that concurrency can increase throughput without substantially reducing individual service duration.

It does not demonstrate 32-way CPU parallelism.

### **Experimental limitations**

The workload is a finite burst, timer and event-loop overhead are included, and the final wave at 32 workers is only partially occupied.

Only three repetitions were performed per configuration. No confidence intervals were calculated, and no real network or database dependency was involved.

## **Laboratory 2 — Transaction batching and journal-write throughput**

### **Objective**

Measure how batching multiple logical transfers into a single SQLite transaction changes journal insertion throughput.

Each logical transfer creates two journal entries:

\\[ Debit=-100 \\]

\\[ Credit=+100 \\]

The experiment verifies:

\\[ \sum JournalAmounts=0 \\]

### **Experimental configuration**

| Parameter                 | Value                         |
| ------------------------- | ----------------------------- |
| Database                  | SQLite                        |
| Storage                   | In-memory                     |
| Logical transfers per run | 10,000                        |
| Journal entries per run   | 20,000                        |
| Batch sizes               | 1, 10, 100 transfers          |
| Repetitions               | 3 per batch size              |
| Durability                | No persistent disk durability |

### **Python implementation**

```python

import sqlite3
import time
import statistics


for batch_size in [1, 10, 100]:

    throughputs = []

    for _ in range(3):

        connection = sqlite3.connect(":memory:")

        connection.execute("""
            CREATE TABLE journal (
                id INTEGER PRIMARY KEY,
                transfer_id INTEGER,
                amount INTEGER
            )
        """)

        transfer_count = 10_000

        started = time.perf_counter()

        for start in range(
            0,
            transfer_count,
            batch_size
        ):
            end = min(
                start + batch_size,
                transfer_count
            )

            rows = [
                (transfer_id, amount)
                for transfer_id in range(start, end)
                for amount in (-100, 100)
            ]

            with connection:
                connection.executemany(
                    """
                    INSERT INTO journal(
                        transfer_id,
                        amount
                    )
                    VALUES (?, ?)
                    """,
                    rows
                )

        elapsed = time.perf_counter() - started

        count, total = connection.execute("""
            SELECT COUNT(*), SUM(amount)
            FROM journal
        """).fetchone()

        assert count == 20_000
        assert total == 0

        throughputs.append(
            transfer_count / elapsed
        )

        connection.close()

    print(
        batch_size,
        round(statistics.median(throughputs), 2)
    )

```

### **Actual execution results**

| Batch size | Database transactions per run | Measured logical transfers/s |
| ---------- | ----------------------------- | ---------------------------- |
| 1          | 10,000                        | 212,046.20                   |
| 10         | 1,000                         | 547,527.37                   |
| 100        | 100                           | 619,332.03                   |

0200K400K600K800K1 transfer10 transfers100 transfers

Relative improvement:

\\[ Speedup\_{10}= \frac{547527.37}{212046.20} \\]

\\[ Speedup\_{10}\approx2.58 \\]

\\[ Speedup\_{100}= \frac{619332.03}{212046.20} \\]

\\[ Speedup\_{100}\approx2.92 \\]

### **Logical transfer throughput versus database TPS**

At batch size 100:

\\[ X\_{DB,transactions}= \frac{619332.03}{100} \\]

\\[ X\_{DB,transactions}\approx6193.32\ TPS \\]

Journal-row throughput:

\\[ X\_{rows}=619332.03(2) \\]

\\[ X\_{rows}\approx1238664\ rows/s \\]

The same experiment can therefore report:

| Measurement boundary       | Throughput            |
| -------------------------- | --------------------- |
| Logical transfer pairs     | 619,332/s             |
| Journal rows               | 1,238,664/s           |
| SQLite transaction commits | Approximately 6,193/s |

All three describe different units of work.

### **Actual verification**

Across all nine runs, the row-count and aggregate conservation assertions passed.

Total workload executed:

\\[ 3\ configurations\times3\ runs\times10000 \\]

\\[ =90000\ logical\ transfer\ pairs \\]

Total inserted journal rows:

\\[ 180000 \\]

### **Critical limitations**

This experiment used an in-memory SQLite database, with no persistent disk flush, synchronous replica, account locking, balance validation, network communication, fraud processing or production durability guarantee.

It verifies aggregate journal conservation and expected row count, not complete financial transfer correctness.

The measured rates must not be interpreted as durable banking TPS or compared directly with the production capacity estimate of 232 financial TPS.

Application-level batching also changes the atomicity boundary: a batch of 100 transfers is committed as one database transaction in this experiment.

That is different from database-engine group commit, where multiple independent transactions may share a durable flush.

## **Laboratory 3 — Storage IOPS and bandwidth measurement**

This laboratory is provided for execution in a dedicated local test environment.

The objective is to investigate the relationship between block size, queue depth, IOPS, bandwidth and latency using `fio`.

### **Test A — Random 4 KiB reads**

```bash
fio \
  --name=random-read-4k \
  --filename=./fio-test.dat \
  --size=1G \
  --rw=randread \
  --bs=4k \
  --ioengine=libaio \
  --direct=1 \
  --iodepth=32 \
  --numjobs=1 \
  --runtime=30 \
  --time_based \
  --group_reporting
```

### **Test B — Sequential 128 KiB reads**

```bash
fio \
  --name=sequential-read-128k \
  --filename=./fio-test.dat \
  --size=1G \
  --rw=read \
  --bs=128k \
  --ioengine=libaio \
  --direct=1 \
  --iodepth=32 \
  --numjobs=1 \
  --runtime=30 \
  --time_based \
  --group_reporting
```

These examples target Linux with an appropriate `fio` installation and filesystem support. Prepare a populated, dedicated test file before benchmarking reads. Do not point storage benchmarks at production database files or raw production devices.

### **Experiment matrix**

| Test | Block size | Queue depth | Access pattern   |
| ---- | ---------- | ----------- | ---------------- |
| A    | 4 KiB      | 1           | Random read      |
| B    | 4 KiB      | 8           | Random read      |
| C    | 4 KiB      | 32          | Random read      |
| D    | 4 KiB      | 64          | Random read      |
| E    | 128 KiB    | 1           | Sequential read  |
| F    | 128 KiB    | 32          | Sequential read  |
| G    | 8 KiB      | 32          | Mixed read/write |

For the mixed workload, use a separate disposable test file and explicitly configure the read/write ratio.

Record IOPS, bandwidth, mean completion latency, p95/p99 latency and achieved queue depth.

Verify:

\\[ Bandwidth\approx IOPS\times BlockSize \\]

For mixed block sizes, use the sum of bytes transferred rather than multiplying by one assumed block size.

This storage laboratory was not executed during the lesson.

## **Laboratory 4 — Network throughput measurement**

Use `iperf3` between two authorized test machines.

Server:

```bash
iperf3 -s
```

Client:

```bash
iperf3 -c SERVER_IP -t 30 -P 1
```

Multiple parallel streams:

```bash
iperf3 -c SERVER_IP -t 30 -P 4
```

Reverse direction:

```bash
iperf3 -c SERVER_IP -t 30 -P 4 -R
```

### **Experimental objectives**

| Experiment        | Investigate                            |
| ----------------- | -------------------------------------- |
| Single stream     | Per-connection throughput              |
| Multiple streams  | Aggregate transport throughput         |
| Reverse direction | Directional capacity differences       |
| Different RTTs    | Window and bandwidth-delay limitations |
| Longer duration   | Sustained versus initial throughput    |

`iperf3` measures transport-level data transfer rather than banking application goodput.

A 1 Gbit/s network benchmark does not establish the throughput of an API performing authentication, serialization and durable database transactions.

This laboratory was not executed because no dedicated remote test endpoint was available.

## **Laboratory 5 — Open-loop HTTP load testing with k6**

### **Objective**

Measure the throughput saturation curve of a local test API using controlled arrival rates.

Create `throughput-test.js`:

```javascript

import http from "k6/http";
import { check } from "k6";
import { Counter } from "k6/metrics";

const successfulResponses =
    new Counter("successful_responses");

const targetRate = Number(
    __ENV.RATE || 100
);

const baseUrl =
    __ENV.BASE_URL || "http://localhost:5000";

export const options = {
    scenarios: {
        banking_reads: {
            executor: "constant-arrival-rate",
            rate: targetRate,
            timeUnit: "1s",
            duration: "60s",
            preAllocatedVUs: 100,
            maxVUs: 500,
        },
    },

    thresholds: {
        http_req_duration: ["p(99)<300"],
        http_req_failed: ["rate<0.005"],
        dropped_iterations: ["count==0"],
    },
};

export default function () {
    const response = http.get(
        `${baseUrl}/health`,
        { timeout: "2s" }
    );

    const successful = check(response, {
        "status is 200": r => r.status === 200,
    });

    if (successful) {
        successfulResponses.add(1);
    }
}

```

Run separate experiments:

```bash
k6 run -e RATE=100 throughput-test.js
k6 run -e RATE=500 throughput-test.js
k6 run -e RATE=1000 throughput-test.js
k6 run -e RATE=2000 throughput-test.js
k6 run -e RATE=4000 throughput-test.js
```

The `/health` endpoint is a safe starting point for measuring HTTP infrastructure overhead. It is not representative of actual banking database or transfer processing.

Replace it with a representative synthetic read endpoint for application-capacity testing. Use isolated test accounts and a disposable environment for financial write workloads.

### **Metrics to collect**

| Metric                       | Purpose                            |
| ---------------------------- | ---------------------------------- |
| Configured arrival rate      | Offered workload                   |
| Actual started iterations    | Workload delivered by generator    |
| Dropped iterations           | Load-generator capacity limitation |
| Completed requests/s         | HTTP throughput                    |
| Successful responses/s       | HTTP goodput                       |
| Unique committed transfers/s | Financial goodput                  |
| p50, p95, p99                | Latency distribution               |
| Error rate                   | Reliability                        |
| CPU utilization              | Resource pressure                  |
| Connection pool waits        | Connection saturation              |
| Database waits               | Internal bottlenecks               |
| Log generation rate          | Durability workload                |

A dropped iteration is not necessarily a server rejection. It may indicate that the load generator could not start the scheduled operation because sufficient virtual users were unavailable.

This laboratory was not executed during the lesson.

# **18. Software Testing, Regression Testing and Result Analysis**

## **18.1. Throughput measurement boundaries**

Before measuring throughput, define the operation's starting and completion events.

| Measurement                   | Start boundary            | Completion boundary                |
| ----------------------------- | ------------------------- | ---------------------------------- |
| HTTP throughput               | Request accepted          | Response terminated                |
| Database statement throughput | Statement submitted       | Statement completed                |
| Database commit throughput    | Transaction initiated     | Commit acknowledged                |
| Financial goodput             | Unique transfer initiated | Required durable financial outcome |
| Message throughput            | Message published         | Defined broker acknowledgment      |
| Consumer goodput              | Message received          | Unique business effect committed   |
| Storage IOPS                  | I/O submitted             | I/O completed                      |

These boundaries determine what the measured throughput actually means.

## **18.2. Open versus closed workload models**

A closed workload maintains a finite population of clients.

ClientSend requestServer processingReceive responseThink time

When the server slows down, clients submit requests less frequently.

An open workload generates arrivals according to an external schedule.

Arrival generatorScheduled requestsServer queueProcessingCompletions

New requests may continue arriving while existing requests remain outstanding.

| Characteristic        | Closed model                | Open model                                 |
| --------------------- | --------------------------- | ------------------------------------------ |
| Main control variable | Client population           | Arrival rate                               |
| Arrival rate          | Depends on response time    | Externally scheduled                       |
| Overload visibility   | Can be partially hidden     | More explicit                              |
| Typical use           | Interactive user simulation | Traffic and capacity testing               |
| Main risk             | Coordinated omission        | Generator saturation and excessive backlog |

We will study these models in greater detail in Lessons 020 and 167.

## **18.3. Throughput measurement interval**

Suppose a counter records:

\\[ C(t_1)=100000 \\]

\\[ C(t_2)=160000 \\]

\\[ t_2-t_1=10\ seconds \\]

Then:

\\[ X=\frac{160000-100000}{10} \\]

\\[ X=6000\ operations/s \\]

For cumulative counters, detect resets, process restarts, rollover and incompatible measurement intervals.

Do not interpret a cumulative count as an instantaneous rate.

## **18.4. Peak versus sustained throughput**

Consider a service with the following one-minute throughput measurements.

4K RPS6K RPS8K RPS10K RPS12345678910

Illustrative workload showing warm-up, a temporary peak and subsequent degradation.

Peak observed throughput:

\\[ X\_{peak}=9000\ RPS \\]

Mean throughput over the ten-minute interval:

\\[ X\_{mean}= \frac{67900}{10} \\]

\\[ X\_{mean}=6790\ RPS \\]

Neither value independently establishes sustainable capacity.

Long-running experiments may expose memory leaks, GC behavior, checkpoint pressure, cache eviction, storage throttling, replication lag and thermal or resource-credit limitations.

## **18.5. Recommended performance testing sequence**

| Test stage      | Purpose                                    |
| --------------- | ------------------------------------------ |
| Baseline        | Establish low-load service demand          |
| Warm-up         | Initialize runtime, caches and connections |
| Step load       | Identify saturation behavior               |
| Constant load   | Measure sustained throughput               |
| Stress test     | Investigate overload and recovery          |
| Spike test      | Investigate burst tolerance                |
| Soak test       | Detect long-term degradation               |
| Failover test   | Measure reduced-capacity operation         |
| Regression test | Compare architecture or code changes       |

Performance tests should preserve comparable workloads, hardware, runtime settings, dataset distributions and measurement boundaries.

## **18.6. C# capacity regression tests**

Example xUnit tests for the resource estimator from Section 15.

```csharp
using Xunit;

public sealed class CapacityTests
{
    [Fact]
    public void CpuCapacity_IsCalculatedCorrectly()
    {
        var cpu = new ResourceCapacity(
            "CPU",
            AvailableUnits: 8,
            DemandPerOperation: 0.002,
            TargetUtilization: 0.70
        );

        Assert.Equal(
            4000,
            cpu.MaximumThroughput,
            precision: 6
        );

        Assert.Equal(
            2800,
            cpu.PlanningThroughput,
            precision: 6
        );
    }

    [Fact]
    public void ConnectionPool_IsPlanningBottleneck()
    {
        ResourceCapacity[] resources =
        {
            new("CPU", 8, 0.002, 0.70),
            new("Database", 16, 0.006, 0.70),
            new("Pool", 100, 0.050, 0.80)
        };

        var result =
            CapacityEstimator.FindBottleneck(
                resources
            );

        Assert.Equal("Pool", result.Name);

        Assert.Equal(
            1600,
            result.PlanningThroughput,
            precision: 6
        );
    }

    [Fact]
    public void InvalidDemand_IsRejected()
    {
        ResourceCapacity[] resources =
        {
            new("CPU", 8, 0, 0.70)
        };

        Assert.Throws<ArgumentException>(
            () => CapacityEstimator.FindBottleneck(
                resources
            )
        );
    }
}
```

These tests validate deterministic calculations rather than asserting unstable wall-clock performance values.

## **18.7. Performance regression acceptance criteria**

An illustrative banking release policy could require:

| Metric                           | Example acceptance criterion     |
| -------------------------------- | -------------------------------- |
| Financial goodput                | At least baseline target         |
| p99 transfer latency             | ≤ 300 ms                         |
| Technical error rate             | ≤ 0.5%                           |
| CPU demand per transfer          | No unexplained material increase |
| Database statements per transfer | No unexpected amplification      |
| Log bytes per transfer           | No unexplained material increase |
| Duplicate financial effects      | Zero                             |
| Journal conservation violations  | Zero                             |
| Backlog growth                   | No sustained unbounded growth    |
| Required durability              | Unchanged                        |

These thresholds are examples, not regulatory or universal engineering standards.

## **18.8. Resource efficiency metrics**

Throughput alone can hide inefficient implementation changes.

Useful normalized measurements include:

\\[ CPUPerTransfer= \frac{CPUSeconds}{CommittedTransfers} \\]

\\[ LogBytesPerTransfer= \frac{GeneratedLogBytes}{CommittedTransfers} \\]

\\[ QueriesPerTransfer= \frac{ExecutedStatements}{CommittedTransfers} \\]

\\[ IOPerTransfer= \frac{PhysicalIOOperations}{CommittedTransfers} \\]

\\[ CostPerTransfer= \frac{InfrastructureCost}{CommittedTransfers} \\]

These metrics connect performance engineering to architectural efficiency and FinOps.

## **18.9. Actual execution evidence**

| Experiment or implementation              | Verification status               |
| ----------------------------------------- | --------------------------------- |
| Python asynchronous throughput experiment | Executed                          |
| Worker configurations                     | 1, 4, 16, 32                      |
| Repetitions                               | 3 per configuration               |
| Total simulated asynchronous operations   | 2,880                             |
| SQLite batching experiment                | Executed                          |
| Batch configurations                      | 1, 10, 100                        |
| SQLite experiment runs                    | 9                                 |
| Logical transfer pairs inserted           | 90,000                            |
| Journal rows inserted                     | 180,000                           |
| Row-count assertions                      | Passed in all nine runs           |
| Aggregate journal conservation assertions | Passed in all nine runs           |
| C# throughput implementation              | Provided, not compiled            |
| C# resource estimator                     | Provided, not compiled            |
| C# xUnit tests                            | Not executed                      |
| Python mixed-workload estimator           | Provided, not separately executed |
| SQL diagnostic queries                    | Provided, not executed            |
| `fio` storage benchmark                   | Not executed                      |
| `iperf3` network benchmark                | Not executed                      |
| k6 HTTP load test                         | Not executed                      |
| Enterprise banking capacity model         | Illustrative calculations         |

The available execution environment did not provide a .NET SDK or deployed banking infrastructure. The measured Python and SQLite experiments establish specific synthetic behaviors, not production banking capacity.

# **19. Best Practices, Anti-patterns and Engineering Methodology**

## **19.1. Complete throughput engineering methodology**

Define useful businessoperationDefine throughput andlatency requirementsModel workload classes andtraffic mixEstimate resource demandper operationCalculate resource capacityboundsIdentify theoreticalbottleneckInstrument application andinfrastructureRun controlled loadexperimentsMeasure saturation andgoodputCompare theoretical andmeasured behaviorInvestigate discrepancy andcontentionOptimize limiting resourceVerify correctness anddurabilityRepeat capacitymeasurementEstablish sustainableoperating capacity

The methodology is iterative.

Optimizing one bottleneck frequently exposes another.

## **19.2. Common throughput engineering anti-patterns**

| Anti-pattern                                        | Consequence                                    |
| --------------------------------------------------- | ---------------------------------------------- |
| Reporting only HTTP RPS                             | Business failures and duplicates remain hidden |
| Treating QPS as financial TPS                       | Incorrect capacity estimates                   |
| Confusing MB/s with Mbit/s                          | Eightfold bandwidth calculation error          |
| Ignoring KiB versus KB                              | Inconsistent storage estimates                 |
| Treating maximum IOPS as maximum bandwidth          | Incorrect storage sizing                       |
| Ignoring block size                                 | Invalid IOPS comparisons                       |
| Assuming constant latency at increasing queue depth | Overestimated storage capacity                 |
| Increasing thread count indefinitely                | Scheduling and contention overhead             |
| Increasing connection pools blindly                 | Database overload                              |
| Maximizing CPU utilization                          | Insufficient latency headroom                  |
| Treating async I/O as CPU parallelism               | Incorrect scalability expectations             |
| Counting duplicate receipts as new transfers        | Incorrect financial reporting                  |
| Using unlimited retries                             | Throughput collapse                            |
| Using queues as unlimited buffers                   | Backlog and memory growth                      |
| Benchmarking only cached reads                      | Underestimated write workload cost             |
| Comparing in-memory and durable databases directly  | Invalid performance conclusions                |
| Measuring only peak throughput                      | Hidden sustained-load failures                 |
| Ignoring replication throughput                     | Replica lag and commit pressure                |
| Ignoring workload mixtures                          | Incorrect bottleneck identification            |
| Weakening durability to improve TPS                 | Business correctness violations                |

## **19.3. Architecture review checklist**

**Throughput and capacity architecture review**

0/22

Business goodput has an explicit completion definition.

RPS, QPS, TPS, IOPS and event rates have distinct measurement boundaries.

Offered, admitted, completed and rejected work are measured.

Retries and duplicate operations are measured separately.

Peak and sustained workloads are defined.

Workload classes and proportions are documented.

CPU demand is expressed per completed operation.

Connection occupancy is modeled independently of query execution.

Storage IOPS and bandwidth are modeled jointly.

Read/write mixture and block sizes are documented.

Transaction-log generation and durable flush limits are modeled.

Replication traffic and acknowledgment behavior are considered.

Message publication and subscription fan-out are modeled.

All resource capacities are normalized to the same workload.

Bottleneck and utilization laws are applied consistently.

Capacity headroom includes failure scenarios.

Throughput is measured alongside p99 latency and errors.

Load-generator limitations and dropped iterations are monitored.

Backpressure, bounded queues and admission control are implemented.

Financial correctness and durability survive optimization.

Sustainable throughput is verified under representative load.

Theoretical calculations are distinguished from measured evidence.

&#x20;Copy architecture checklist

This is a reusable architecture review checklist, not a knowledge assessment.

## **19.4. Senior engineering decision framework**

When a system cannot sustain its target throughput, the first question should not be which server to upgrade.

The investigation should establish:

| Engineering question                       | Required evidence                            |
| ------------------------------------------ | -------------------------------------------- |
| Is offered load increasing?                | Arrival-rate measurements                    |
| Is useful throughput increasing?           | Unique business completions                  |
| Is resource demand increasing?             | CPU, I/O and bytes per operation             |
| Which resource is saturated?               | Utilization and queueing metrics             |
| Is workload composition changing?          | Per-operation traffic distribution           |
| Is contention increasing?                  | Lock waits, scheduler waits, pool waits      |
| Is work being amplified?                   | Retries, duplicates, downstream visits       |
| Is durability limiting commits?            | Log flush and replica acknowledgment metrics |
| Is the load generator limiting throughput? | Dropped iterations and generator utilization |
| Can the bottleneck be reduced safely?      | Controlled optimization experiments          |

This is the distinction between infrastructure scaling and performance engineering.

Infrastructure scaling adds capacity. Performance engineering also reduces the amount of capacity required to perform useful work.

# **20. Summary, Further Reading and Next Lesson**

## **20.1. Master mathematical formula reference**

### **Operational performance laws**

| Concept                       | Formula                           |
| ----------------------------- | --------------------------------- |
| Throughput                    | \\(X=C/T\\)                       |
| Arrival rate                  | \\(\lambda=A/T\\)                 |
| Utilization law               | \\(U=XS\\)                        |
| Forced-flow law               | \\(X_k=V_kX\\)                    |
| Service demand                | \\(D_k=V_kS_k\\)                  |
| Multi-unit utilization        | \\(U_k=XD_k/m_k\\)                |
| Bottleneck law                | \\(X\_{max}\leq\min_k(m_k/D_k)\\) |
| Little's Law                  | \\(L=XR\\)                        |
| Interactive response-time law | \\(N=X(R+Z)\\)                    |
| Mixed-workload utilization    | \\(U_k=\sum_cX_cD\_{kc}/m_k\\)    |

### **Network and storage**

| Concept                   | Formula                            |
| ------------------------- | ---------------------------------- |
| Payload efficiency        | Useful bytes / transmitted bytes   |
| Network goodput           | \\(B\_{wire}\eta\\)                |
| Bandwidth-delay product   | \\(BDP=B\times RTT\\)              |
| Window throughput bound   | \\(Window/RTT\\)                   |
| Storage bandwidth         | \\(IOPS\times BlockSize\\)         |
| I/O queue depth           | \\(QD=IOPS\times T\_{IO}\\)        |
| Joint storage limit       | \\(\min(IOPS\_{max},B\_{max}/b)\\) |
| Physical cache-miss reads | \\(LogicalReads(1-h)\\)            |

### **Database and application throughput**

| Concept                    | Formula                                    |
| -------------------------- | ------------------------------------------ |
| Connection pool bound      | \\(P/H\\)                                  |
| Transaction-log generation | \\(TPS\times LogBytesPerTxn\\)             |
| Serialized flush capacity  | \\(1/T\_{flush}\\)                         |
| Group commit capacity      | \\(g/T\_{flush}\\)                         |
| Combined log capacity      | \\(\min(B\_{log}/L\_{txn},g/T\_{flush})\\) |
| Pipeline completion time   | \\(\sum S_i+(n-1)\max S_i\\)               |
| Batch throughput           | \\(b/(T\_{fixed}+bT\_{incremental})\\)     |
| Average batch-fill wait    | \\((b-1)/(2\lambda)\\)                     |

### **Goodput and overload**

| Concept                      | Formula                              |
| ---------------------------- | ------------------------------------ |
| Downstream amplification     | \\(X_k/X\_{business}\\)              |
| Expected retry attempts      | \\(\sum\_{k=0}^{r}p^k\\)             |
| Eventual success probability | \\(1-p^{r+1}\\)                      |
| Attempt efficiency           | Unique successes / total attempts    |
| Backlog growth               | \\(\lambda-\mu\\)                    |
| Backlog drain time           | \\(Q/(\mu-\lambda)\\)                |
| Scaling efficiency           | \\(C(N)/N\\)                         |
| Universal Scalability Law    | \\(N/[1+\alpha(N-1)+\beta N(N-1)]\\) |

Every formula has assumptions. Applying a correct formula to incompatible measurement boundaries can still produce an incorrect engineering conclusion.

## **20.2. Fundamental engineering distinctions**

| Concept A               | Concept B                         |
| ----------------------- | --------------------------------- |
| Throughput              | Goodput                           |
| Bandwidth               | Achieved data-transfer rate       |
| Arrival rate            | Completion rate                   |
| Offered load            | Admitted load                     |
| RPS                     | QPS                               |
| Database TPS            | Financial TPS                     |
| Logical I/O             | Physical I/O                      |
| IOPS                    | Storage bandwidth                 |
| CPU time                | Connection occupancy              |
| Concurrency             | Throughput                        |
| Peak throughput         | Sustainable capacity              |
| Batching                | Group commit                      |
| Parallelism             | Pipelining                        |
| Transport goodput       | Business goodput                  |
| Retry attempt           | Unique operation                  |
| Resource utilization    | Resource saturation               |
| Theoretical capacity    | Measured capacity                 |
| Successful API response | Newly committed financial outcome |

## **20.3. Banking case study — final capacity summary**

| Capacity dimension                      | Modeled peak requirement |
| --------------------------------------- | ------------------------ |
| API throughput                          | 2,546 RPS                |
| Financial transfer goodput              | 232 TPS                  |
| SQL statement throughput                | 4,916 QPS                |
| Journal insert throughput               | 464 rows/s               |
| Application CPU demand                  | 4.502 cores              |
| Database CPU demand                     | 4.812 cores              |
| Mean occupied connections               | 23.03                    |
| Physical data IOPS                      | 3,758                    |
| Data storage bandwidth                  | 30.79 MB/s               |
| Transaction-log generation              | 2.85 MB/s                |
| Replication wire traffic                | 50.68 Mbit/s             |
| API ingress wire traffic                | 17.09 Mbit/s             |
| API egress wire traffic                 | 114.18 Mbit/s            |
| Published business events               | 696 events/s             |
| Consumer deliveries, four subscriptions | 2,784/s                  |
| Modeled bottleneck                      | Database CPU             |
| Theoretical fixed-mix API bound         | Approximately 4,233 RPS  |
| Headroom-adjusted planning rate         | Approximately 2,963 RPS  |

The baseline model excludes retry overhead. The theoretical and planning capacity figures are conditional on the assumed workload and modeled resources.

They are not verified sustainable production throughput.

## **20.4. Recommended books**

These references complement our master roadmap's performance engineering and distributed systems reading track.

| Book                                                 | Author                                           | Relevant topics                                    |
| ---------------------------------------------------- | ------------------------------------------------ | -------------------------------------------------- |
| Performance Modeling and Design of Computer Systems  | Mor Harchol-Balter                               | Throughput, queueing and capacity models           |
| Systems Performance                                  | Brendan Gregg                                    | Resource utilization, saturation and diagnostics   |
| Analyzing Computer System Performance with Perl::PDQ | Neil J. Gunther                                  | Operational analysis and scalability modeling      |
| Guerrilla Capacity Planning                          | Neil J. Gunther                                  | Universal Scalability Law and capacity planning    |
| Designing Data-Intensive Applications                | Martin Kleppmann and later-edition collaborators | Storage, replication and distributed data          |
| Database Internals                                   | Alex Petrov                                      | Storage engines, logging and database architecture |
| High Performance Browser Networking                  | Ilya Grigorik                                    | Bandwidth, transport and network performance       |
| Site Reliability Engineering                         | Google SRE authors                               | Overload, capacity and production reliability      |

## **20.5. Research papers and technical references**

| Reference                                                                                                                                                                                        | Relevant topic                            |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ----------------------------------------- |
| Denning and Buzen — *The Operational Analysis of Queueing Network Models*                                                                                                                        | Operational performance laws              |
| Neil J. Gunther — Universal Scalability Law                                                                                                                                                      | Contention and coordination modeling      |
| John D. C. Little — *A Proof for the Queuing Formula: L = λW*                                                                                                                                    | Little's Law                              |
| [The Tail at Scale](https://research.google/pubs/the-tail-at-scale/?utm_source=chatgpt.com)                                                                                                      | Large-scale performance and tail latency  |
| [Brendan Gregg — USE Method](https://www.brendangregg.com/usemethod.html?utm_source=chatgpt.com)                                                                                                 | Utilization, saturation and errors        |
| [PostgreSQL monitoring statistics](https://www.postgresql.org/docs/current/monitoring-stats.html?utm_source=chatgpt.com)                                                                         | Database throughput instrumentation       |
| [SQL Server performance counters](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-performance-counters-transact-sql?utm_source=chatgpt.com) | SQL Server operational metrics            |
| [MySQL Reference Manual](https://dev.mysql.com/doc/?utm_source=chatgpt.com)                                                                                                                      | Transaction and storage metrics           |
| [fio documentation](https://fio.readthedocs.io/en/latest/fio_doc.html?utm_source=chatgpt.com)                                                                                                    | Storage workload testing                  |
| [iperf3 documentation](https://software.es.net/iperf/?utm_source=chatgpt.com)                                                                                                                    | Network throughput measurement            |
| [Grafana k6 documentation](https://grafana.com/docs/k6/latest/?utm_source=chatgpt.com)                                                                                                           | Open and closed workload testing          |
| [Prometheus documentation](https://prometheus.io/docs/?utm_source=chatgpt.com)                                                                                                                   | Counter-rate and throughput analysis      |
| [.NET metrics documentation](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/metrics?utm_source=chatgpt.com)                                                                           | Application instrumentation               |
| [Google SRE books](https://sre.google/books/?utm_source=chatgpt.com)                                                                                                                             | Capacity planning and overload protection |

These are further-reading references. Their latest revisions and version-specific counter availability were not independently checked during this lesson.

## **20.6. Lesson completion and principal conclusions**

The most important engineering conclusions from Lesson 013 are:

- Throughput measures completed work; goodput measures useful completed work.
- Infrastructure throughput must be translated into business throughput using workload amplification and service-demand models.
- The bottleneck law establishes resource-based upper bounds on system capacity.
- Increasing concurrency improves throughput only while useful resource capacity remains available.
- Storage performance is jointly constrained by IOPS, bandwidth, block size and latency.
- Database commit throughput depends on more than transaction-log bandwidth.
- Batching and group commit improve throughput by amortizing overhead, but have different transaction semantics.
- Retries, duplicates and contention can consume substantial capacity without increasing financial goodput.
- Sustainable capacity must satisfy latency, correctness, durability, reliability and operational requirements.

**Implementation and verification limitations:** two synthetic Python experiments were actually executed, covering 2,880 asynchronous operations and 90,000 logical journal transfer pairs. The C# code, infrastructure benchmarks and database diagnostic queries remain unexecuted. The banking workload mixture, hardware capacities, service demands, utilization targets and replication configuration were selected as educational assumptions.

## **20.7. Master roadmap progress**

Phase 02 — Performance, Mathematics and Measurement Fundamentals

# **3 / 10 lessons**

**30%**

011 — Time, Units, Data Sizes and Engineering Calculations

012 — Latency, Response Time, Service Time and Waiting Time

013 — Throughput, Goodput, Bandwidth, RPS, QPS, TPS and IOPS

014 — Concurrency, Parallelism and In-Flight Requests

015 — Utilization, Saturation, Capacity and Bottlenecks

016 — Mean, Median, Variance, Standard Deviation and Probability

017 — Percentiles, Quantiles, Histograms and Distributions

018 — Tail Latency, Fan-Out, Jitter and Latency Amplification

019 — Queueing Theory Fundamentals and Little's Law

020 — Benchmarking, Sampling, Measurement Bias and Coordinated Omission

Overall master roadmap progress

**13 / 330 lessons**

3.94% completed by lesson delivery.

## **20.8. Next lesson**

**Lesson 014 — Concurrency, Parallelism and In-Flight Requests**

We have now established three fundamental dimensions of performance engineering:

Lesson 012 investigated latency. Lesson 013 investigated throughput. Lesson 014 will investigate concurrency and parallelism, connecting these three dimensions into a practical model of resource occupancy, asynchronous execution and system capacity.

## **20.9. Prompt for Lesson 014**

Start Lesson 014 — Concurrency, Parallelism and In-Flight Requests.\
\
Continue Phase 02 — Performance, Mathematics and Measurement Fundamentals of our System Design Engineering Master Roadmap and follow our established 20-section learning standard.\
\
Teach me in full technical detail, including concurrency, parallelism, multitasking, simultaneous versus interleaved execution, processes, threads, tasks, coroutines, asynchronous execution, synchronous execution, blocking and nonblocking operations, CPU-bound versus I/O-bound workloads, hardware parallelism, logical concurrency, request concurrency, active users, concurrent users, in-flight requests, outstanding operations, worker pools, thread pools, connection pools, semaphore-based concurrency control, bounded and unbounded concurrency, fan-out and fan-in, task scheduling, work queues, resource occupancy, Little's Law, interactive response-time law, concurrency versus latency, concurrency versus throughput, concurrency versus utilization, optimal concurrency, concurrency limits, saturation curves, Amdahl's Law, Gustafson's Law, introductory Universal Scalability Law, synchronization overhead, contention, race conditions, thread safety, lock granularity, context switching, cache coherence, false sharing, oversubscription, thread-pool starvation, asynchronous I/O, backpressure, admission control, load shedding, structured concurrency, cancellation, deadlines and concurrency measurement methodology.\
\
Include detailed mathematical derivations, internal architecture diagrams, execution timelines, interactive concurrency and parallelism calculators, standalone C#/.NET and Python implementations, controlled CPU-bound and I/O-bound concurrency experiments, enterprise banking scenarios and practical laboratories.\
\
Include a complete banking concurrency and capacity case study covering active users, API in-flight requests, application worker concurrency, database connection occupancy, transaction concurrency, account-level contention, asynchronous dependency calls, message consumers, bounded queues, resource saturation and overload protection. Compare sequential execution, bounded concurrency, asynchronous I/O and CPU parallelism. Distinguish actual execution results from theoretical models and illustrative assumptions.\
\
No introductory metadata card, cumulative engineering project, ZIP files or knowledge assessment.

&#x20;Copy promptStart Lesson 014&#x20;
