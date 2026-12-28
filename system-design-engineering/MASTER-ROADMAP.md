# System Design Engineering Master Roadmap

**330 lessons · 33 phases · 33 milestones · Zero to Architect & Staff Engineer**

## Learning contract

Start from zero system design knowledge. Prioritize fundamentals, correctness, mathematics, internals and measured engineering trade-offs over interview memorization. Use C#/.NET, Python for experiments, Azure, SQL Server/PostgreSQL, Redis, Kafka, RabbitMQ, Docker and Kubernetes as appropriate. No knowledge assessments or quizzes; software tests are required. Mastery requires practical experience beyond curriculum completion.

## Curriculum and progress checklist
### Phase 01 — System Design & Engineering Fundamentals
**Prerequisites:** None; introduce programming as needed.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 001 | Systems and system design | System boundaries, inputs and outputs, feedback loops; design versus implementation; monolith-first evolution |
| [ ] | 002 | Systems thinking, components, interfaces and boundaries | Component contracts, dependency graphs, feedback and emergent behavior; ownership boundaries |
| [ ] | 003 | Functional and business requirements | Use cases, acceptance criteria, business rules, scope and constraints; stakeholder conflicts |
| [ ] | 004 | Non-functional requirements and quality attributes | Quality attribute scenarios, measurable SLOs, availability and security constraints; prioritization; Accessibility, usability, sustainability, portability, quality attribute conflicts |
| [ ] | 005 | Client-server and request-response | Request lifecycle, synchronous calls, client/server roles, connection reuse; failure propagation |
| [ ] | 006 | State, sessions and persistence | Session cookies, server-side sessions, durable versus ephemeral state; stateless computation |
| [ ] | 007 | Correctness, invariants and contracts | Safety properties, preconditions, postconditions, invariant preservation; ledger conservation |
| [ ] | 008 | Abstraction, encapsulation, coupling and cohesion | Information hiding, dependency inversion, cohesion metrics, complexity and modularity; Deep modules, information leakage, abstraction depth, exception API design |
| [ ] | 009 | HLD, LLD and architecture diagrams | C4 context/container/component views, UML sequences, deployment views; HLD versus LLD |
| [ ] | 010 | Engineering trade-offs and design methodology | Simplicity budgets, reversible decisions, build versus buy, trade-off tables; design review; Attribute-driven design (ADD), architecture fitness functions, decision reversibility |
**Milestone M01 — MiniSystem v0.1:** Basic client-server application.
**Practical lab:** Implement or model basic client-server application; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 02 — Performance, Mathematics & Measurement
**Prerequisites:** Phase 01; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 011 | Time, units and engineering calculations | SI versus IEC units, bits versus bytes, time conversions, orders of magnitude; rounding assumptions |
| [ ] | 012 | Latency, response, service and waiting time | Service and queue time, network and serialization overhead, latency budgets; critical paths; Service demand, latency decomposition, queue versus processing time, latency distributions |
| [ ] | 013 | Throughput, goodput, bandwidth, RPS, QPS, TPS and IOPS | RPS/QPS/TPS/IOPS, goodput, bandwidth, payload sizes, read/write ratios; throughput ceilings |
| [ ] | 014 | Concurrency, parallelism and in-flight requests | Concurrency versus parallel execution, in-flight work, worker pools, asynchronous tasks |
| [ ] | 015 | Utilization, saturation, capacity and bottlenecks | Resource demand, utilization, saturation curves, bottleneck migration; headroom; Operational bottleneck law, utilization law, service demand per transaction |
| [ ] | 016 | Mean, median, variance, standard deviation and probability | Probability distributions, expectation, variance, standard deviation, conditional probability; sampling; Poisson processes, exponential interarrival times, conditional probability, Markov chains and stationary probabilities, renewal processes |
| [ ] | 017 | Percentiles, quantiles, histograms and distributions | Empirical CDF, nearest-rank quantiles, P50/P95/P99/P99.9/P99.99, HDR histograms, t-digest; merge distributions not percentiles; Empirical CDF, complementary CDF, nearest-rank quantiles, HDR Histogram and t-digest error |
| [ ] | 018 | Tail latency, fan-out, jitter and amplification | Tail amplification, independent versus correlated fan-out, jitter, stragglers; latency budgets; Heavy-tailed service distributions, correlated tail events, extreme quantiles |
| [ ] | 019 | Queueing fundamentals and Little's Law | Arrival/service rates, queue length, Little’s Law boundaries and stability; queue disciplines; M/G/1 Pollaczek–Khinchine formula, G/G/1 Kingman approximation, stability conditions |
| [ ] | 020 | Benchmarking, sampling, bias and coordinated omission | Open/closed workload models, warmup, coordinated omission, sampling bias, reproducibility; confidence intervals; Confidence intervals, bootstrap, warm-up, random seeds, statistical power, accounting for coordinated omission |
**Milestone M02 — MiniSystem v0.2:** Performance measurement framework.
**Practical lab:** Implement or model performance measurement framework; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 03 — Computer Architecture, OS & Runtime
**Prerequisites:** Phases 01–02; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 021 | CPU, instructions, cores and hardware threads | Instruction pipelines, branch prediction, IPC, SMT, frequency scaling; CPU-bound workloads; Binary and hexadecimal representation, signed integers, IEEE 754, machine instructions, assembly, linking and loading, SIMD |
| [ ] | 022 | Memory hierarchy, caches, NUMA and locality | Cache lines, L1/L2/L3, coherence, false sharing, NUMA locality; memory bandwidth; Cache coherence, false sharing, cache-line alignment, performance monitoring counters |
| [ ] | 023 | RAM, virtual memory, paging and allocation | Virtual address translation, TLB, page faults, allocation, fragmentation, swapping; Page replacement, TLB misses, memory mapping, working sets, copy-on-write |
| [ ] | 024 | SSDs, file systems and I/O | SSD flash pages, erase blocks, filesystem metadata, fsync, direct/buffered I/O; write amplification; File-system journals, fsync semantics, write barriers, direct versus buffered I/O |
| [ ] | 025 | Processes, operating systems and system calls | Kernel/user mode, processes, syscalls, interrupts, descriptors; isolation; Exception control flow, traps, interrupts, signals, process lifecycle and ELF/PE linking |
| [ ] | 026 | Threads, scheduling, context switching and pools | Scheduler queues, context switches, thread pools, starvation, work stealing; MLFQ, priority inversion and inheritance, scheduling policies, context-switch cost |
| [ ] | 027 | Locks, semaphores, atomics, races and deadlocks | Mutexes, semaphores, atomics, memory ordering, CAS, deadlock detection; lock-free trade-offs |
| [ ] | 028 | Async I/O, event loops and completion models | Blocking versus nonblocking I/O, epoll/kqueue/IOCP, async completion, cancellation |
| [ ] | 029 | .NET GC, JIT and managed runtimes | Generational GC, LOH, allocation pressure, JIT tiering, thread-pool starvation; .NET diagnostics |
| [ ] | 030 | Resource limits, multiplexing and hardware bottlenecks | File descriptor limits, socket buffers, cgroups, resource quotas, CPU throttling; profiling; Hardware-aware performance, PMU sampling, eBPF, Ftrace, perf, Windows ETW |
**Milestone M03 — MiniSystem v0.3:** Concurrent server.
**Practical lab:** Implement or model concurrent server; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 04 — Networking & Communication
**Prerequisites:** Phases 01–03; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 031 | OSI and TCP/IP | Layering, encapsulation, addressing, packet versus stream semantics; TCP/IP stack |
| [ ] | 032 | Ethernet, IP, subnets, routing and NAT | CIDR, ARP, IPv6, routing tables, NAT/SNAT, ephemeral port exhaustion; Wi-Fi and cellular access networks, packet framing, congestion and mobility trade-offs |
| [ ] | 033 | TCP connections, flow and congestion control | Handshake, retransmission, congestion window, receive window, slow start, congestion algorithms; Slow start, congestion avoidance, fast retransmit/recovery, CUBIC and BBR, receive/congestion windows |
| [ ] | 034 | UDP, QUIC and transport trade-offs | Datagrams, loss handling, QUIC streams, connection migration, head-of-line blocking trade-offs; QUIC stream recovery, connection migration, UDP application reliability |
| [ ] | 035 | DNS resolution, caching and routing | Recursive/iterative resolution, DNS records, TTL, negative caching, DNSSEC, DoH/DoT, split horizon, GeoDNS, weighted routing; dig diagnostics |
| [ ] | 036 | RTT, loss, jitter and bandwidth-delay product | RTT, bandwidth-delay product, packet loss, jitter, serialization delay, path MTU; Network emulation, bandwidth-delay product and queue buffer experiments |
| [ ] | 037 | HTTP versions, keep-alive and multiplexing | HTTP methods, persistent connections, multiplexing, HPACK/QPACK, head-of-line blocking; Browser resource discovery, prioritization, connection coalescing, critical rendering path |
| [ ] | 038 | TLS, HTTPS and connection pooling | TLS handshake, certificates, termination, mTLS, connection pool sizing, idle timeout |
| [ ] | 039 | Proxies, VPN and network boundaries | Forward/reverse proxies, L4/L7 routing, VPN, ingress/egress, trust boundaries |
| [ ] | 040 | Network diagnostics and end-to-end communication | Packet captures, traceroute, socket statistics, DNS timing, network partitions; protocol troubleshooting; Packet captures, protocol conformance, network fault experiments, DNS/TCP/TLS timing breakdown |
**Milestone M04 — MiniSystem v0.4:** Network testbed.
**Practical lab:** Implement or model network testbed; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 05 — Architecture Requirements & Methodology
**Prerequisites:** Phases 01–04; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 041 | Workload modeling, user journeys and access patterns | Traffic distributions, read/write mix, burstiness, seasonality, user journeys; workload assumptions |
| [ ] | 042 | Business invariants and data ownership | Domain invariants, ownership, bounded contexts, source of truth, transaction boundaries |
| [ ] | 043 | Performance, availability and reliability requirements | Latency and availability targets, durability, throughput, recovery requirements; measurable scenarios |
| [ ] | 044 | Maintainability, modifiability, testability and operability | Modifiability, testability, operability, maintainability; architecture fitness functions; Accessibility, usability, sustainability and maintainability measures |
| [ ] | 045 | Quality attribute scenarios and tactics | Stimulus/environment/response scenarios, tactics, quality conflicts; evaluation criteria; ADD, quality attribute scenarios, architecture tactics and measurable fitness functions |
| [ ] | 046 | Capacity estimation | Peak/average traffic, payload size, storage growth, bandwidth, headroom; estimation uncertainty |
| [ ] | 047 | Latency, error and resource budgets | End-to-end latency allocation, error budget, resource budgets, deadline propagation |
| [ ] | 048 | C4, UML and sequence diagrams | C4, UML, sequence and deployment diagrams, data flow and trust boundaries |
| [ ] | 049 | ADRs, ATAM and trade-off matrices | ADRs, ATAM, sensitivity points, risk trade-offs, alternatives and decision reversibility; ATAM sensitivity points, trade-off points, risk themes, architecture reconstruction |
| [ ] | 050 | Complete architecture design process | Requirements discovery, baseline architecture, iterative refinement, review and validation; Architecture evaluation lifecycle, business drivers to quality attributes to candidate architectures |
**Milestone M05 — MiniSystem v0.5:** Architecture and workload specification.
**Practical lab:** Implement or model architecture and workload specification; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 06 — API & Service Communication
**Prerequisites:** Phases 01–05; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 051 | Resource modeling and HTTP semantics | Resource identity, URI conventions, HTTP semantics, contracts, safe/idempotent methods |
| [ ] | 052 | REST, status codes and error contracts | Endpoint design, request/response schemas, status codes, problem details, validation |
| [ ] | 053 | Pagination, filtering and sorting | Offset/keyset pagination, cursor stability, filtering, sorting, field projection |
| [ ] | 054 | Schema evolution, versioning and compatibility | Compatibility, additive changes, version negotiation, deprecation, consumer migration; Wire and storage encoding evolution, backward/forward/full compatibility |
| [ ] | 055 | Idempotency, deduplication and conditional requests | Idempotency keys, request fingerprints, deduplication windows, ETags, conditional writes |
| [ ] | 056 | RPC, gRPC, Protobuf and serialization | RPC contracts, gRPC streams, protobuf evolution, serialization costs, deadlines |
| [ ] | 057 | GraphQL, composition and BFF | GraphQL schemas, resolvers, N+1, query complexity, BFF and aggregation |
| [ ] | 058 | WebSockets, SSE, long polling and webhooks | WebSocket lifecycle, SSE reconnect, polling, webhook signatures, delivery retries; WebRTC, ICE, STUN, TURN, SRTP, NAT traversal, conferencing topology and adaptive media |
| [ ] | 059 | Gateways, discovery and routing | Gateway routing, service discovery, authentication, load balancing, gateway failure modes |
| [ ] | 060 | Rate limiting, quotas and contract testing | Token/leaky bucket, fixed/sliding windows, distributed quotas, contract testing; Consumer-driven contract tests, compatibility gates and distributed quota trade-offs |
**Milestone M06 — MiniSystem v0.6:** Versioned idempotent API.
**Practical lab:** Implement or model versioned idempotent api; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 07 — Database & Storage Architecture
**Prerequisites:** Phases 01–06; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 061 | Storage models and database selection | Access patterns, storage selection, relational/document/key-value trade-offs, durability; Systems of record versus derived data, storage access paths |
| [ ] | 062 | Relational modeling, constraints and normalization | Entities, cardinality, normalization, denormalization, keys, foreign keys, constraints; Slotted pages, page layouts, physical versus logical models |
| [ ] | 063 | ACID, isolation and concurrency control | ACID, isolation anomalies, MVCC visibility, locking, deadlocks, optimistic concurrency; Transaction dependency graphs, serialization anomalies, SSI, optimistic and pessimistic offline locks |
| [ ] | 064 | Indexes, query execution and access amplification | Composite/covering indexes, selectivity, execution plans, access amplification, full-text indexes; Buffer pools, query cardinality and plan inspection, index-only scans, B-tree concurrency and latches |
| [ ] | 065 | B-trees, LSM, SSTables and compaction | B+ trees, LSM, memtables, SSTables, compaction, Bloom filters, amplification; Page splits, concurrent B-link trees, LSM tombstones and compaction policies |
| [ ] | 066 | WAL, checkpoints, recovery and durability | WAL, fsync, checkpoints, redo/undo, backup and restore, crash consistency |
| [ ] | 067 | Document, key-value and wide-column databases | Key-value, document, wide-column and in-memory stores; partition keys and query limits; Data encoding evolution, global secondary index maintenance, distributed query routing |
| [ ] | 068 | Graph, time-series, search and vector databases | Graph traversal, time-series retention, inverted and vector indexes; workload fit |
| [ ] | 069 | Object, block and distributed file storage | Block/object/file storage, erasure coding, checksums, lifecycle tiers, access semantics |
| [ ] | 070 | OLTP, OLAP, HTAP and polyglot persistence | Row versus column formats, OLTP/OLAP/HTAP, analytical queries, polyglot persistence; Distributed query planning, shuffle/exchange, federated joins, derived-data correctness |
**Milestone M07 — MiniSystem v0.7:** Persistent storage.
**Practical lab:** Implement or model persistent storage; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 08 — Scalability, Queueing & Capacity
**Prerequisites:** Phases 01–07; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 071 | Vertical and horizontal scaling | Scale up/out, stateful versus stateless, shared-nothing, vertical limits |
| [ ] | 072 | M/M/1, M/M/c and G/G/1 models | M/M/1, M/M/c, G/G/1, Erlang C, stability, waiting-time distributions; M/G/1, Erlang-C, G/G/1 assumptions, M/G/1 processor sharing |
| [ ] | 073 | Arrival rates, service rates and scheduling | Arrival processes, service distributions, FIFO/priority/fair scheduling, head-of-line blocking; Renewal arrivals, heavy tails, FCFS, PS and SRPT, closed queueing networks and mean value analysis |
| [ ] | 074 | Load balancing and health checks | Round robin, weighted routing, least connections, EWMA, power of two choices, health probes |
| [ ] | 075 | Stateless scaling and sticky sessions | Session affinity, distributed session stores, state externalization, reconnect behavior |
| [ ] | 076 | Amdahl, Gustafson and Universal Scalability Law | Amdahl, Gustafson, USL, contention and coherency penalties, scaling efficiency; Service demand bottleneck law, interactive response-time law and scalability model fitting |
| [ ] | 077 | CPU, memory, storage and network capacity | CPU service demand, memory working set, disk IOPS, bandwidth and capacity ceilings; Resource-specific ceilings, closed-network throughput bounds |
| [ ] | 078 | Skew, hotspots, contention and noisy neighbors | Hot keys, skew, noisy neighbors, tenant isolation, resource contention |
| [ ] | 079 | Admission control, backpressure, shedding and fairness | Admission control, bounded queues, backpressure, load shedding, queue leveling, fairness; Priority queues, fair scheduling, retry budgets, admission versus scheduling |
| [ ] | 080 | Autoscaling, forecasting and cost-performance | Autoscaling signals, cooldowns, forecasting, headroom, scaling checklist and economics; Seasonality, prediction intervals, queue-depth-based scaling, control-loop oscillation |
**Milestone M08 — MiniSystem v0.8:** Scalable request processing.
**Practical lab:** Implement or model scalable request processing; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 09 — Caching, CDN & Probabilistic Structures
**Prerequisites:** Phases 01–08; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 081 | Cache hierarchy and locality | Temporal/spatial locality, local/shared cache, use cases, cache hierarchy |
| [ ] | 082 | Cache-aside, read-through and write-through | Cache-aside, read-through, write-through, write-around, consistency trade-offs |
| [ ] | 083 | Write-behind, TTL and invalidation | Write-back, TTL jitter, refresh-ahead, invalidation, stale-while-revalidate |
| [ ] | 084 | LRU, LFU, FIFO, CLOCK and admission | LRU/LFU/FIFO/CLOCK, TinyLFU admission, eviction costs, cache pollution |
| [ ] | 085 | Redis and distributed caches | Redis data structures, persistence, cluster slots, Memcached comparison, failure modes; Redis RDB/AOF, Sentinel, Cluster hash slots, Lua atomicity, failover and consistency |
| [ ] | 086 | Stampedes, hot keys and penetration | Stampedes, request coalescing, negative caching, hot keys, warming |
| [ ] | 087 | Bloom and cuckoo filters | Bloom and cuckoo filters, false positives, sizing and deletion constraints |
| [ ] | 088 | HyperLogLog and Count-Min Sketch | HyperLogLog, Count-Min Sketch, approximation, sampling, error bounds |
| [ ] | 089 | CDN, edge and HTTP caching | Browser/edge/CDN caching, cache-control, origin shielding, invalidation, cache keys |
| [ ] | 090 | Multi-level caching and hit-ratio modeling | Hit ratio, miss penalty, cache sizing, consistency, observability, benchmark and outage tests |
**Milestone M09 — MiniSystem v0.9:** Multi-level cache.
**Practical lab:** Implement or model multi-level cache; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 10 — Distributed Foundations & Correctness
**Prerequisites:** Phases 01–09; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 091 | Distributed models, partial failures and partitions | Partial failure, partitions, asymmetric connectivity, fault models, network uncertainty; Distributed naming, directory services, membership and overlays, failure models |
| [ ] | 092 | Synchronous, asynchronous and partially synchronous systems | Synchrony assumptions, bounded delays, partial synchrony, impossibility boundaries; Chandy–Lamport distributed snapshots, consistent cuts, channel assumptions |
| [ ] | 093 | Physical clocks, NTP and monotonic time | Wall/monotonic clocks, NTP, skew, drift, clock jumps, timestamp uncertainty; Clock uncertainty, TrueTime intervals, commit wait, leap and clock skew handling |
| [ ] | 094 | Lamport and vector clocks | Lamport and vector clocks, merge rules, concurrent events, metadata growth |
| [ ] | 095 | Happens-before and causality | Happens-before, causal ordering, message dependencies, concurrent histories; Distributed garbage collection, causal stability and reference tracking |
| [ ] | 096 | Linearizability, sequential and causal consistency | Linearizability, sequential and causal consistency, strict serializability distinctions |
| [ ] | 097 | Eventual consistency, sessions and staleness | Eventual consistency, read-your-writes, monotonic reads, bounded staleness |
| [ ] | 098 | CAP and PACELC | CAP partition trade-offs, PACELC, consistency versus latency, availability definitions |
| [ ] | 099 | Safety, liveness and formal verification | Safety/liveness, state machines, invariants, TLA+ specifications, model checking; TLA+ specifications, TLC model checking, bounded-state safety/liveness, explicit assumptions |
| [ ] | 100 | Failure detection and Jepsen-style testing | Failure detectors, gossip membership, deterministic simulation, Jepsen histories; Phi accrual failure detector, membership/suspicion, fault injection, history checking and linearizability |
**Milestone M10 — MiniSystem v0.10:** Deterministic distributed simulator.
**Practical lab:** Implement or model deterministic distributed simulator; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 11 — Replication, Consensus & Distributed Storage
**Prerequisites:** Phases 01–10; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 101 | Synchronous and asynchronous replication | Sync/async replication, lag, read replicas, commit acknowledgments, durability |
| [ ] | 102 | Single-leader, multi-leader and leaderless replication | Single/multi-leader and leaderless replication, conflict handling, failover |
| [ ] | 103 | Quorums, read repair, anti-entropy and Merkle trees | Quorum overlap assumptions, read repair, hinted handoff, anti-entropy, Merkle trees; Sloppy quorums, hinted handoff and repair scheduling, quorum assumptions |
| [ ] | 104 | Sharding, consistent hashing and rebalancing | Range/hash/tenant/time/geographic partitioning, consistent/rendezvous hashing, rebalancing; Shard relocation, rebalancing throttles, directory epochs, global secondary indexes |
| [ ] | 105 | Consensus, FLP, Paxos and Multi-Paxos | Consensus properties, FLP assumptions, Paxos and Multi-Paxos, quorum intersection; Paxos quorum intersection, ballot safety, acceptor durability, simulator |
| [ ] | 106 | Raft elections, replication and safety | Raft terms, elections, log matching, commit rules, snapshots, membership changes; Raft log matching and membership changes, partition/invariant lab |
| [ ] | 107 | Locks, leases and fencing tokens | Leases, fencing, ZooKeeper sessions, watches, ephemeral nodes, split brain; Chubby-style lock services, fencing checks, lease clock assumptions |
| [ ] | 108 | Distributed transactions, 2PC and 3PC | 2PC coordinator failure, prepared transactions, 3PC assumptions, recovery and alternatives |
| [ ] | 109 | Conflict resolution, CRDTs and Byzantine faults | CRDT merge laws, conflict resolution, Byzantine fault model, quorum assumptions; Byzantine quorum assumptions, PBFT-style agreement, authenticated messages and fault thresholds |
| [ ] | 110 | Dynamo, Bigtable and Spanner | Dynamo, Bigtable, Spanner, storage placement, replication and timestamp trade-offs; Bigtable tablets, Dynamo sloppy quorum and Spanner TrueTime, compare primary research designs |
**Milestone M11 — MiniSystem v0.11:** Replicated partitioned store.
**Practical lab:** Implement or model replicated partitioned store; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 12 — Messaging & Enterprise Integration
**Prerequisites:** Phases 01–11; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 111 | Synchronous and asynchronous communication | Synchronous/asynchronous coupling, request-reply, latency and failure propagation; Message, message channel, pipes and filters, message router, message translator, message endpoint |
| [ ] | 112 | Queues, pub-sub and brokers | Queues, pub/sub, durable logs, broker routing, producer/consumer roles; Point-to-point, publish-subscribe, datatype channel, invalid message channel, dead letter channel, guaranteed delivery, channel adapter, messaging bridge, message bus |
| [ ] | 113 | Channels, routing, filtering and transformation | Channels, routing keys, filtering, transformation, integration adapters; Content-based router, message filter, dynamic router, recipient list, splitter, aggregator, resequencer, composed message processor, scatter-gather, routing slip, process manager, message broker, envelope wrapper, content enricher/filter, claim check, normalizer, canonical data model |
| [ ] | 114 | Competing consumers and consumer groups | Competing consumers, consumer groups, partition assignment, rebalancing; Polling consumer, event-driven consumer, competing consumers, message dispatcher, selective consumer, durable subscriber, service activator |
| [ ] | 115 | Acknowledgements, ordering and delivery semantics | Acknowledgments, ordering scope, at-most/at-least-once, exactly-once effects; Command/document/event messages, message sequence, expiration, format indicator, return address, correlation identifier, idempotent receiver |
| [ ] | 116 | Correlation, request-reply and aggregation | Correlation IDs, aggregation, scatter-gather, request-reply, timeout handling; Request-reply, messaging gateway, messaging mapper, smart proxy, correlation identifier |
| [ ] | 117 | RabbitMQ and Azure Service Bus | RabbitMQ exchanges, Azure Service Bus, SQS visibility leases, broker flow control; Transactional client, control bus, detour, wire tap, message history, message store, test message, channel purger |
| [ ] | 118 | Kafka logs, partitions and offsets | Kafka partitions, offsets, ISR, producer batching, retention, schema registry; Idempotent producer, Kafka transactions, isolation levels, consumer group offsets, rebalance protocols |
| [ ] | 119 | Retries, DLQs, poison messages and lag | Delayed delivery, retries, DLQs, poison messages, consumer lag, backpressure |
| [ ] | 120 | Transactional outbox, inbox and CDC | Outbox/inbox, CDC, event schema compatibility, replay, deduplication; Outbox polling versus log-based CDC, transactional clients and delivery boundaries |
**Milestone M12 — MiniSystem v0.12:** Reliable messaging pipeline.
**Practical lab:** Implement or model reliable messaging pipeline; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 13 — Stream Processing & Data Architecture
**Prerequisites:** Phases 01–12; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 121 | Batch, streaming and dataflows | Bounded/unbounded data, batch/stream execution, DAGs, replayable inputs |
| [ ] | 122 | Event, processing and ingestion time | Event/processing/ingestion time, clock uncertainty, timestamp extraction; Event-time correctness, deterministic replay and timestamp assignment |
| [ ] | 123 | Tumbling, sliding and session windows | Tumbling/sliding/session windows, triggers, state bounds; Triggers, accumulation and retraction modes |
| [ ] | 124 | Watermarks and late events | Watermarks, late data, out-of-order events, allowed lateness, corrections; Watermark estimators, allowed lateness, idle partitions and late-data correction |
| [ ] | 125 | State stores and checkpoints | State stores, checkpoints, recovery, changelogs, state migration, state TTL; Durable state stores, checkpoint barriers, incremental snapshots, changelogs, state TTL and recovery |
| [ ] | 126 | Stream joins and aggregations | Stream joins, aggregation, incremental updates, skew; Stream-stream and stream-table joins, temporal joins, aggregations, state bounds and retractions |
| [ ] | 127 | Exactly-once effects and replay | Exactly-once processing versus external effects, transactions, replay and idempotency; End-to-end exactly-once effects versus processing guarantees, sink idempotency |
| [ ] | 128 | MapReduce and Spark | MapReduce, Spark stages, shuffle, partitioning, stragglers, fault recovery |
| [ ] | 129 | Lambda, Kappa and lakehouse architectures | Lambda/Kappa, lakehouse, ETL/ELT, pipeline boundaries and governance |
| [ ] | 130 | Streaming scalability, backpressure and recovery | Stream capacity, backpressure, lag, debugging, real-time analytics and recovery |
**Milestone M13 — MiniSystem v0.13:** Stateful streaming pipeline.
**Practical lab:** Implement or model stateful streaming pipeline; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 14 — Software Architecture & Microservices
**Prerequisites:** Phases 01–13; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 131 | Layered, N-tier and monolithic architecture | Layered architecture, monoliths, dependency direction, deployment boundaries; Space-based, service-based, SOA, pipeline and filters, peer-to-peer and mediator styles; architecture quantum |
| [ ] | 132 | Modular monolith, microkernel and plugins | Modular monoliths, plugin contracts, microkernel, module isolation; Dependency rules, plugin contracts, microkernel extension boundaries |
| [ ] | 133 | Clean, hexagonal and onion architecture | Clean/hexagonal/onion architecture, ports/adapters, dependency inversion; Deep modules, information hiding, transaction script, domain model, table module, service layer |
| [ ] | 134 | DDD, subdomains and bounded contexts | DDD subdomains, bounded contexts, context maps, aggregates, domain events; Ubiquitous language, EventStorming, context mapping, entities, value objects, aggregates, domain services, factories, repositories, specification pattern |
| [ ] | 135 | Microservices decomposition and ownership | Service granularity, data ownership, decomposition, distributed monolith risks; Granularity, architecture quantum, consumer-driven contracts, service ownership and integration tests |
| [ ] | 136 | Event-driven architecture, event sourcing and CQRS | Event sourcing, CQRS, projections, snapshots, replay and event evolution; Domain events versus integration events, process managers, projection rebuild and ordering |
| [ ] | 137 | Sagas, compensation and workflows | Saga orchestration/choreography, compensation, business invariants, failure recovery; Durable execution, deterministic replay and compensation limits |
| [ ] | 138 | Service mesh, sidecar and configuration | Service mesh, sidecar, ambassador, config distribution, control/data planes |
| [ ] | 139 | Strangler fig and anti-corruption layer | Strangler fig, anti-corruption layer, expand-contract, migration and rollback; Unit of Work, Identity Map, Data Mapper, Active Record, DTO, Remote Facade, Gateway, expand-contract and anti-corruption |
| [ ] | 140 | Architecture evaluation and evolution | Architecture fitness functions, erosion, evolutionary design, evaluation and trade-offs; Architecture reconstruction, fitness functions, quality attribute scenarios and architecture drift |
**Milestone M14 — MiniSystem v0.14:** Modular banking services.
**Practical lab:** Implement or model modular banking services; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 15 — Reliability, Resilience & DR
**Prerequisites:** Phases 01–14; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 141 | Reliability, availability, durability and failures | Fault/error/failure, availability, reliability, durability, dependency failure |
| [ ] | 142 | SLI, SLO, SLA, budgets and burn rates | SLI/SLO/SLA, error budgets, burn rates, SLO dashboards, alerting; Multiwindow multi-burn rate alerting, error budget policies and weighted SLIs |
| [ ] | 143 | MTBF, MTTR and reliability mathematics | MTBF/MTTR, failure rates, series/parallel availability, correlated failures |
| [ ] | 144 | Timeouts, deadlines and cancellation | Timeouts, deadlines, cancellation, budget propagation, connection timeouts |
| [ ] | 145 | Retries, backoff, jitter and amplification | Retry policy, exponential backoff, jitter, retry amplification, idempotency; Retry budgets, retry layers and positive-feedback amplification |
| [ ] | 146 | Circuit breaker, bulkhead and degradation | Circuit breakers, bulkheads, isolation, brownouts, graceful degradation; Static stability, poison traffic isolation, brownouts, bulkheads and blocked threads |
| [ ] | 147 | Redundancy, failover and failure domains | Redundancy, health checks, quorum, failover, failure domains, split brain; Shuffle sharding, cell-based architecture, control/data-plane isolation |
| [ ] | 148 | Hedged requests and overload protection | Hedging, request coalescing, overload protection, adaptive concurrency, tail costs; Priority-based load shedding, bounded work queues, overload collapse |
| [ ] | 149 | Disaster recovery, RPO, RTO and multi-region failover | RPO/RTO, backup strategy, active-active/passive, regional outages, recovery drills |
| [ ] | 150 | Chaos engineering and cascading failures | Chaos experiments, cascading failure, partial outages, dependency failure, resilience tests; Metastable failures, resource leaks, game days, safe restoration and feedback loops |
**Milestone M15 — MiniSystem v0.15:** Resilience and recovery.
**Practical lab:** Implement or model resilience and recovery; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 16 — Security & Enterprise Trust
**Prerequisites:** Phases 01–15; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 151 | Threat modeling and trust boundaries | Threat modeling, STRIDE, trust boundaries, least privilege, secure defaults; Defense in depth, OWASP ASVS threat-driven verification, misuse cases |
| [ ] | 152 | Authentication, authorization and identity | Authentication, authorization, sessions, API keys, password hashing, RBAC/ABAC; Session fixation, session lifecycle, privileged and emergency access |
| [ ] | 153 | OAuth, OIDC, JWT, SAML and federation | OAuth/OIDC, JWT, SAML, token lifecycle, replay protection, federation; Replay prevention, audience/issuer validation, token expiry, key rotation and session revocation |
| [ ] | 154 | TLS, mTLS, encryption and signatures | TLS/mTLS, encryption at rest/in transit, hashes, signatures, integrity |
| [ ] | 155 | Keys, secrets and rotation | KMS/HSM, secrets rotation, envelope encryption, key lifecycle; Envelope encryption, key versioning, emergency rotation and compromise recovery |
| [ ] | 156 | Zero trust and workload identity | Zero trust, segmentation, workload identity, network isolation, policy enforcement; Break-glass access, audit and least privilege, workload attestation |
| [ ] | 157 | API security, abuse and DDoS | Input validation, injection, SSRF, XSS, CSRF, abuse limits, DDoS mitigation |
| [ ] | 158 | Multi-tenancy, isolation and privacy | Tenant isolation, privacy by design, minimization, retention, deletion, legal holds |
| [ ] | 159 | Audit, governance and banking controls | Audit logs, tamper evidence, compliance basics, governance, banking controls |
| [ ] | 160 | Secure SDLC and supply chain security | Secure SDLC, supply chain, threat review checklist, dependency scanning; Secure build provenance, dependency review, signed releases, secure rollback and release gates |
**Milestone M16 — MiniSystem v0.16:** Identity and audit controls.
**Practical lab:** Implement or model identity and audit controls; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 17 — Observability, Testing & Diagnostics
**Prerequisites:** Phases 01–16; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 161 | Metrics, logs, traces and events | Structured logs, metrics, traces, events, correlation IDs, error tracking; OpenTelemetry collector/exporter pipelines, structured telemetry and signal correlation |
| [ ] | 162 | Golden signals, RED and USE | RED/USE, golden signals, business metrics, instrumentation checklist |
| [ ] | 163 | Histograms, metric cardinality and aggregation | Counters/gauges/histograms, cardinality, aggregation, sampling and retention |
| [ ] | 164 | OpenTelemetry and critical paths | OpenTelemetry, trace context, head/tail sampling, critical path, propagation; Context propagation, collector processors, tail sampling, exporter backpressure |
| [ ] | 165 | CPU, memory, I/O and lock profiling | CPU/memory/I/O/lock profiling, flame graphs, runtime diagnostics; Off-CPU profiling, flame graphs, PMU counters, eBPF/Ftrace/perf and ETW, lock waits and blocked threads; PostgreSQL pg_stat, EXPLAIN, vacuum and locks |
| [ ] | 166 | Load, stress, spike and soak tests | Load/stress/spike/soak tests, workload generators, capacity validation |
| [ ] | 167 | Open and closed workloads and benchmark validity | Open/closed workloads, coordinated omission, warmup, measurement validity |
| [ ] | 168 | Contract, property and concurrency tests | Contract/property/concurrency tests, deterministic seeds, invariants, regression |
| [ ] | 169 | Regression detection and statistical comparison | Baseline comparison, confidence intervals, effect sizes, performance regression gates |
| [ ] | 170 | Incident response and root cause analysis | Incident command, production debugging, postmortems, mitigation and remediation; Outage tracking, toil, automation ROI, incident command, blameless postmortem and corrective action tracking |
**Milestone M17 — MiniSystem v0.17:** Observability and regression suite.
**Practical lab:** Implement or model observability and regression suite; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 18 — Cloud & Infrastructure
**Prerequisites:** Phases 01–17; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 171 | Cloud models and shared responsibility | Cloud service models, shared responsibility, managed versus self-hosted |
| [ ] | 172 | VMs, containers, namespaces and isolation | VMs, containers, namespaces, cgroups, isolation and resource limits |
| [ ] | 173 | Kubernetes control plane and controllers | Kubernetes API, control plane, pods, controllers, reconciliation; CRDs, operators, reconciliation loops, control plane static stability |
| [ ] | 174 | Scheduling, quotas and placement | Scheduling, requests/limits, quotas, affinity, placement and eviction; PodDisruptionBudget, priority classes, affinity, topology spread and eviction |
| [ ] | 175 | Kubernetes networking and storage | Service discovery, ingress, CNI, persistent volumes, network policies; Readiness/liveness/startup probes, service discovery, network policies, CSI failure modes |
| [ ] | 176 | Serverless and cold starts | Serverless cold starts, concurrency limits, event triggers, managed services |
| [ ] | 177 | Regions, zones and global routing | Regions/zones, global routing, private networking, failure domains |
| [ ] | 178 | Terraform, Bicep and configuration | Terraform/Bicep, state, drift, secrets in deployment, policy as code |
| [ ] | 179 | CI/CD, GitOps, canary and blue-green | CI/CD, GitOps, blue-green/canary, rollback, database migration coordination |
| [ ] | 180 | Azure Well-Architected, FinOps and capacity | Well-Architected pillars, FinOps, capacity planning, operational maturity; AWS/GCP/Azure well-architected pillars including sustainability, cost and operational excellence |
**Milestone M18 — MiniSystem v0.18:** Reproducible cloud deployment.
**Practical lab:** Implement or model reproducible cloud deployment; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 19 — Large-Scale Case Studies
**Prerequisites:** Phases 01–18; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 181 | URL shortener and distributed IDs | URL shortening, collision handling, ID allocation, redirect caching |
| [ ] | 182 | Distributed rate limiter and gateway | Distributed quotas, token buckets, gateway routing, overload handling |
| [ ] | 183 | Notification and job scheduling | Notification channels, delivery receipts, scheduling, retries and deduplication |
| [ ] | 184 | Chat and messaging | Chat sessions, message ordering, offline delivery, presence and fan-out; Real-time conferencing, detection of presence failures, WebRTC mesh/SFU/MCU trade-offs |
| [ ] | 185 | Social media and news feed | Photo sharing, news feed, fan-out on read/write, ranking and media storage |
| [ ] | 186 | Search engine and crawler | Crawler frontier, deduplication, inverted index, ranking and freshness |
| [ ] | 187 | Video streaming and CDN | Video encoding, adaptive bitrate, CDN, origin capacity and buffering |
| [ ] | 188 | File storage and synchronization | File chunks, metadata, sync conflicts, checksums, object storage |
| [ ] | 189 | Ride-hailing and location services | Geospatial lookup, dispatch, location updates, matching and ETA constraints |
| [ ] | 190 | E-commerce, reservation and inventory | Marketplace, booking, inventory reservations, oversell prevention, payment workflow |
**Milestone M19 — MiniSystem v0.19:** Reusable design prototypes.
**Practical lab:** Implement or model reusable design prototypes; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 20 — Enterprise Banking Capstone
**Prerequisites:** Phases 01–19; revisit relevant foundations.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 191 | Core banking domain architecture | Banking domains, account/customer/payment boundaries, capability maps |
| [ ] | 192 | Distributed double-entry ledger | Double-entry ledger, atomic postings, reconciliation, immutable journal |
| [ ] | 193 | Real-time payments | Payment state machine, idempotency, settlement, unknown outcomes |
| [ ] | 194 | High-concurrency accounts and transactions | Account contention, transaction isolation, hot accounts, partitioning |
| [ ] | 195 | Fraud and risk | Fraud signals, streaming features, model/rule evaluation, false positives |
| [ ] | 196 | Reconciliation and settlement | Reconciliation, settlement batches, exceptions, audit evidence |
| [ ] | 197 | Banking data and analytics | Banking analytics, lineage, data quality, lakehouse and governance |
| [ ] | 198 | Multi-region banking | Multi-region banking, failover, data residency, recovery and consistency |
| [ ] | 199 | Modernization, migration and review | Modernization, migration sequencing, architecture review, dependency risks |
| [ ] | 200 | Integrated core banking capstone | Integrated banking design, correctness tests, recovery evidence, cost and operations |
**Milestone M20 — MiniSystem v1.0:** Integrated banking reference platform.
**Practical lab:** Implement or model integrated banking reference platform; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 21 — Advanced Solution Architecture Engineering
**Prerequisites:** Core phases 01–18; relevant case studies from 19–20. 
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 201 | Solution Architect roles, responsibilities and scope | Architect scope, stakeholders, business outcomes, architecture ownership; Architecture accountability, stakeholders, ADD and decision boundaries |
| [ ] | 202 | Business architecture, capability mapping and value streams | Capability maps, value streams, business processes, domain boundaries; Business capability maps, value stream mapping, outcome measures and dependency analysis |
| [ ] | 203 | Enterprise requirements engineering and stakeholder analysis | Stakeholder discovery, requirements conflicts, acceptance criteria, scope; Usability/accessibility, sustainability, architecture drivers and traceable requirements |
| [ ] | 204 | Architecture governance, standards and principles | Architecture principles, standards, exceptions, governance and decision rights; Fitness functions, governance exceptions, architecture reconstruction and continuous compliance |
| [ ] | 205 | TOGAF, ADM and ArchiMate | TOGAF ADM, ArchiMate viewpoints, baseline/target architecture, gaps; ADM preliminary, A–H and requirements management; architecture viewpoints, ArchiMate layers, catalogs, matrices, diagrams, ABB/SBB, transition architectures |
| [ ] | 206 | Solution options, build vs. buy and vendor evaluation | Build/buy, vendor evaluation, portability, procurement risks, option scoring |
| [ ] | 207 | TCO, ROI, business cases and cost modeling | TCO, ROI, unit economics, sensitivity, business case and uncertainty; FinOps maturity, commitment utilization, anomaly detection, budgets and ROI uncertainty |
| [ ] | 208 | Architecture risk, compliance and decision governance | Risk register, compliance, controls, decision governance, residual risk |
| [ ] | 209 | Solution architecture documents and executive presentations | Architecture documents, executive summaries, diagrams, review facilitation |
| [ ] | 210 | Enterprise solution architecture capstone | Solution proposal, alternatives, cost, security, migration and operating model |
**Milestone M21 — MiniSystem v1.1:** Enterprise solution proposal.
**Practical lab:** Produce a capability map, stakeholder requirements, three solution options, weighted decision matrix, five-year TCO with sensitivity analysis, risk register and executive presentation.

### Phase 22 — Advanced Cloud & Hybrid Architecture
**Prerequisites:** Core phases 01–18; relevant case studies from 19–20. Phase 21 recommended. 
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 211 | Azure, AWS and GCP architecture comparison | Cloud service comparison, portability, shared responsibility, trade-offs; Cross-cloud service selection for identity, monitoring, compute, data, networking, DR and sustainability |
| [ ] | 212 | Enterprise cloud landing zones | Landing zones, subscriptions/accounts, policy, identity, network topology; Cloud Adoption Framework strategy, plan, ready, adopt, govern, manage and landing-zone operating model |
| [ ] | 213 | Hybrid networking, VPN and private connectivity | Hybrid VPN/private links, routing, DNS, connectivity resilience |
| [ ] | 214 | Hub-and-spoke, transit networks and segmentation | Hub-spoke, transit routing, segmentation, firewalls, network costs |
| [ ] | 215 | Enterprise identity, federation and governance | Federation, enterprise identity, governance, privileged access |
| [ ] | 216 | Resource organization, policies and guardrails | Resource hierarchy, tags, policies, guardrails, exception handling |
| [ ] | 217 | Platform engineering and internal developer platforms | Internal developer platforms, golden paths, self-service, platform SLOs; Platform operating model, platform as product, paved roads, team APIs, self-service and developer experience |
| [ ] | 218 | Multi-cloud, portability and vendor lock-in | Multi-cloud costs, lock-in, portability, operational complexity |
| [ ] | 219 | Cloud migration and application portfolio assessment | Portfolio assessment, migration strategies, dependency sequencing, rollback |
| [ ] | 220 | Azure Well-Architected enterprise capstone | Hybrid banking architecture, governance, connectivity, resilience and costs; Azure identity, network, compute, storage, data platform, monitoring, DR design and cross-cloud alternatives |
**Milestone M22 — MiniSystem v1.2:** Hybrid cloud reference architecture.
**Practical lab:** Design a landing zone with hub-and-spoke networking, private connectivity, identity, policy guardrails, IaC and migration waves; validate policies in a sandbox or document unexecuted checks.

### Phase 23 — AI & Machine Learning System Design
**Prerequisites:** Core phases 01–18; relevant case studies from 19–20. 
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 221 | AI and ML system architecture fundamentals | ML lifecycle, training/inference split, data and model dependencies; Supervised/unsupervised learning, evaluation datasets, train/serve skew, ML system lifecycle |
| [ ] | 222 | Data collection, feature engineering and feature stores | Feature engineering, offline/online stores, point-in-time correctness; Point-in-time correctness, label leakage, feature freshness, feature backfills |
| [ ] | 223 | Training, model registries and MLOps | Training pipelines, registries, versioning, drift, reproducibility; Fine-tuning, LoRA, continual learning, data lineage and drift, experiment tracking |
| [ ] | 224 | Online and offline inference | Online/offline inference, latency budgets, batching, model rollout; Offline/online evaluation, model routing, shadow traffic, precision/recall and calibration |
| [ ] | 225 | GPU infrastructure, model serving, batching and scheduling | GPU memory, scheduling, dynamic batching, utilization, serving capacity; Continuous batching, paged attention, tensor/pipeline parallelism, GPU memory and utilization, quantization |
| [ ] | 226 | Embeddings, vector databases and similarity search | Embeddings, similarity metrics, vector indexes, recall/latency trade-offs; Recall@k, MRR, NDCG, approximate nearest neighbor evaluation and hybrid retrieval |
| [ ] | 227 | Retrieval-augmented generation architecture | RAG ingestion, chunking, retrieval, reranking, grounding, access control; Grounding, retrieval evaluation, structured outputs, citation quality and prompt injection defenses |
| [ ] | 228 | LLM serving, tokens, KV cache, TTFT and throughput | Tokens, KV cache, TTFT, inter-token latency, throughput, prompt caching; Transformer prefill/decode, KV-cache calculation, speculative decoding, quantization and token throughput |
| [ ] | 229 | AI agents, evaluation, observability, security and cost | Agent workflows, evaluation, observability, prompt injection defenses, cost; Agent tool permissions, evaluation datasets, red teaming, human review, prompt security and governance |
| [ ] | 230 | Enterprise AI platform and RAG capstone | Enterprise AI prototype, retrieval evaluation, serving benchmarks and safety; Multimodal document understanding, machine translation, autocomplete, diffusion image/video generation and model routing variants |
**Milestone M23 — MiniSystem v1.3:** Enterprise AI retrieval prototype.
**Practical lab:** Implement a small retrieval pipeline with an evaluation dataset; measure retrieval quality, latency, token cost and failure behavior; test access isolation and prompt injection defenses.

### Phase 24 — Technical Leadership & Staff Engineering
**Prerequisites:** Core phases 01–18; relevant case studies from 19–20. 
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 231 | Senior, Tech Lead, Staff and Principal roles | Role expectations, scope, impact, ownership, career evidence; Staff archetypes, sponsorship, organizational leverage and influence without authority |
| [ ] | 232 | Technical vision, strategy and roadmap ownership | Technical vision, strategy, roadmap, prioritization, measurable outcomes; Technical direction, big-picture strategy and high-leverage bets |
| [ ] | 233 | Project scoping, estimation, decomposition and delivery | Project decomposition, estimation uncertainty, dependencies, delivery risk; Sizing, organizational capacity, dependencies, delivery risk and DORA metrics |
| [ ] | 234 | Architecture reviews, RFCs and decision facilitation | RFCs, architecture reviews, decision facilitation, disagreement resolution |
| [ ] | 235 | Technical debt, quality and refactoring strategy | Technical debt, refactoring, quality gates, architecture fitness functions; Code smells, characterization tests, dependency seams, safe incremental refactoring, technical debt economics |
| [ ] | 236 | Team Topologies, Conway’s Law and organizational architecture | Conway’s Law, team boundaries, cognitive load, team interaction modes; Four Team Topologies types, three interaction modes, team API, sensing and cognitive load |
| [ ] | 237 | Mentoring, delegation, code review and standards | Mentoring, delegation, code review, standards, feedback; One-on-ones, feedback, delegation, team health, performance management partnership |
| [ ] | 238 | Stakeholder communication, negotiation and conflict resolution | Stakeholder communication, negotiation, conflict resolution, executive framing |
| [ ] | 239 | Cross-team programs, influence and risk management | Cross-team dependencies, influence without authority, risk and escalation; Lean value streams, culture, cross-team dependency negotiation, sponsorship |
| [ ] | 240 | Technical leadership and architecture strategy capstone | Technical strategy, delivery plan, RFC, migration ownership and metrics |
**Milestone M24 — MiniSystem v1.4:** Technical strategy and delivery portfolio.
**Practical lab:** Write an RFC, migration plan, dependency graph, delivery milestones, risk register and mentoring plan; seek real peer feedback when available.

### Phase 25 — Advanced System Design Patterns & Case Studies
**Prerequisites:** Core phases 01–18; relevant case studies from 19–20. 
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 241 | Distributed ID generation, Snowflake and global uniqueness | Snowflake-style IDs, UUID variants, clock rollback, uniqueness and ordering |
| [ ] | 242 | Distributed scheduling, task execution and workflows | Schedulers, leases, durable workflows, retries, cron semantics, execution guarantees |
| [ ] | 243 | Real-time collaboration, OT and CRDTs | OT, CRDT collaboration, causal ordering, conflict resolution, offline sync |
| [ ] | 244 | Geospatial indexing, geohash, quadtrees and location systems | Geohash, quadtrees, spatial indexes, proximity queries, partitioning |
| [ ] | 245 | Search, inverted indexes, ranking and autocomplete | Inverted indexes, BM25, ranking, autocomplete, query routing; BM25, autocomplete, real-time search indexing and ranking metrics |
| [ ] | 246 | Recommendation, personalization and advertising | Recommendation candidates, ranking, feedback loops, advertising constraints |
| [ ] | 247 | Reservation, inventory, flash sales and contention | Reservations, inventory, flash sales, contention, expiration and compensation |
| [ ] | 248 | Distributed file systems, object storage and synchronization | Distributed file systems, object metadata, chunking, synchronization, erasure coding |
| [ ] | 249 | Distributed observability and telemetry platforms | Telemetry ingestion, logs/metrics/traces, cardinality, retention, query scaling |
| [ ] | 250 | Multi-tenant SaaS and platform architecture | Multi-tenant SaaS, tenant isolation, billing/metering, control/data planes |
**Milestone M25 — MiniSystem v1.5:** Advanced design pattern portfolio.
**Practical lab:** Build selected ID generation, scheduling, search and reservation prototypes; test uniqueness, contention, retries and tenant isolation; document all case-study trade-offs.

### Phase 26 — Big Tech System Design Interview Masterclass
**Prerequisites:** Core phases 01–18; relevant case studies from 19–20. 
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 251 | Interview expectations by engineering level | Interview expectations, level-dependent scope, communication and trade-offs |
| [ ] | 252 | Structured 45-minute system design methodology | 45-minute framework, scope, architecture sketch, deep dives and summary |
| [ ] | 253 | Rapid capacity estimation and engineering numbers | Rapid estimates, peak traffic, storage, bandwidth, headroom, assumptions |
| [ ] | 254 | Requirement clarification and ambiguous problem framing | Clarifying questions, ambiguity, functional/nonfunctional requirements, scope |
| [ ] | 255 | Rapid API, data model and architecture design | API sketches, data models, request flows, storage and consistency selection |
| [ ] | 256 | Deep dives, bottlenecks and trade-off communication | Bottlenecks, failure modes, trade-off communication, scaling and migration plans |
| [ ] | 257 | High-level vs. low-level design interviews | HLD versus LLD, interfaces, components, data flows, deployment |
| [ ] | 258 | Object-oriented design and design pattern interviews | SOLID, GRASP, design patterns, UML, concurrency-safe object design; All 23 GoF patterns: Abstract Factory, Builder, Factory Method, Prototype, Singleton, Adapter, Bridge, Composite, Decorator, Facade, Flyweight, Proxy, Chain of Responsibility, Command, Interpreter, Iterator, Mediator, Memento, Observer, State, Strategy, Template Method, Visitor; SOLID and GRASP |
| [ ] | 259 | Senior and Staff architecture interview scenarios | Senior/staff ambiguity, multi-team impact, architecture evolution and risk |
| [ ] | 260 | Complete Big Tech interview preparation portfolio | Timed design walkthroughs, startup/enterprise/global variants, design rubric |
**Milestone M26 — MiniSystem v1.6:** Interview preparation portfolio.
**Practical lab:** Create timed 45-minute guided design walkthroughs and 30–60-minute LLD examples; document requirements, APIs, data models, deep dives and alternatives. Optional independent mock interviews only on request.

### Phase 27 — Advanced API & Protocol Engineering
**Prerequisites:** Phases 04, 06, 16.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 261 | Wire formats, framing and compression: JSON, Protobuf, Avro, MessagePack; framing, compression ratios and CPU cost | Length prefixes, varints, schema evolution, compression negotiation; Binary framing, compression negotiation, schema registry and encoding benchmarks |
| [ ] | 262 | HTTP caching and conditional operations: ETag, Vary, Cache-Control, conditional writes and lost-update prevention | Cache validators, freshness, private/public directives, conditional GET |
| [ ] | 263 | Bulk and partial API operations: PATCH, batch limits, partial failure and per-item idempotency | JSON Patch versus merge patch, atomicity boundaries, per-item errors |
| [ ] | 264 | Long-running operations: 202 Accepted, operation resources, polling, cancellation and expiry | Operation status, progress, cancellation races, retry-after |
| [ ] | 265 | Asynchronous API contracts: AsyncAPI, event contracts, callbacks and webhook delivery | Event schemas, correlation, callback authentication, delivery guarantees |
| [ ] | 266 | OpenAPI and contract-first development: Schema validation, generated clients and compatibility checks | Schema-first contracts, breaking-change detection, documentation generation; .NET typed clients, dependency injection, async cancellation, schema contract tests |
| [ ] | 267 | SDK engineering: Client retries, connection reuse, pagination iterators and error handling | SDK ergonomics, authentication, timeout defaults, compatibility testing |
| [ ] | 268 | API lifecycle governance: Deprecation, version migration, documentation and consumer inventories | Consumer migration, version sunset, API inventory, ownership |
| [ ] | 269 | Protocol selection and debugging: Packet captures, TLS termination, pool exhaustion and serialization benchmarks | Protocol selection matrix, packet traces, latency/CPU trade-offs; Packet trace, TLS handshake and protocol conformance testing |
| [ ] | 270 | API engineering capstone: Implement a versioned bulk payment API with generated SDK and contract tests | Bulk payments, partial failures, SDK contract regression |
**Milestone M27 — MiniSystem v1.7:** Contract-first API platform.
**Practical lab:** Implement a versioned bulk payment API with generated SDK and contract tests. Preserve baseline, commands, regression tests, measurements and limitations.

### Phase 28 — Advanced Data Modeling & Lifecycle
**Prerequisites:** Phases 07, 11, 16.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 271 | Identity and key design: Natural, surrogate and composite keys; uniqueness scope and key migration | Identifier scope, composite keys, migration and collision risks |
| [ ] | 272 | Logical and physical modeling: Denormalization, access paths, foreign keys and constraints | Write models, validation, physical access paths, modeling alternatives |
| [ ] | 273 | Temporal data modeling: Event time, effective time, system time and bitemporal records | Valid/system time, temporal queries, audit history |
| [ ] | 274 | Deletion and retention: Soft deletion, tombstones, legal holds and privacy erasure | Retention policy, deletion propagation, backup expiry, legal holds |
| [ ] | 275 | Tenant data models: Shared tables, separate schemas and databases; tenant isolation | Tenant partition keys, isolation tests, per-tenant limits |
| [ ] | 276 | Read models and materialized views: Refresh, freshness, incremental maintenance and reconciliation | Projection lag, incremental refresh, aggregation tables |
| [ ] | 277 | Online schema evolution: Expand-contract, compatibility, backfills and validation | Online DDL, throttled backfills, dual reads, rollback |
| [ ] | 278 | Database application boundaries: Connection pools, triggers, stored procedures and transaction ownership | Pool saturation, stored procedures, triggers, operational pitfalls |
| [ ] | 279 | Data quality and lineage: Validation, provenance, catalogs, ownership and quality contracts | Metadata, lineage, validation rules, ownership and quality metrics |
| [ ] | 280 | Data lifecycle capstone: Migrate a temporal multi-tenant ledger schema with reconciliation tests | Temporal migration, reconciliation, tenant isolation |
**Milestone M28 — MiniSystem v1.8:** Banking data lifecycle model.
**Practical lab:** Migrate a temporal multi-tenant ledger schema with reconciliation tests. Preserve baseline, commands, regression tests, measurements and limitations.

### Phase 29 — Search, Ranking & Retrieval Engineering
**Prerequisites:** Phases 07, 11, 23, 25.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 281 | Text analysis and indexing: Tokenization, normalization, stemming and language handling | Lemmatization, analyzers, inverted postings, stop words |
| [ ] | 282 | Lexical ranking: TF-IDF, BM25 and relevance scoring | Term frequency, inverse document frequency, length normalization |
| [ ] | 283 | Search query features: Facets, filters, sorting, highlighting and stable pagination | Faceting, highlighting, stable cursors, query filters |
| [ ] | 284 | Autocomplete and spelling: Prefix indexes, tries, edit distance and suggestions | Prefix tries, fuzzy matching, edit distance, suggestion ranking |
| [ ] | 285 | Distributed search topology: Shard routing, replicas, scatter-gather and merge | Shard layout, replication, routing, partial results |
| [ ] | 286 | Index lifecycle: Refresh, segment merges, reindexing and freshness guarantees | Index updates, refresh, segment compaction, alias swaps |
| [ ] | 287 | Vector retrieval: Similarity metrics, HNSW, IVF and recall-latency trade-offs | Semantic search, ANN, HNSW/IVF, recall and memory |
| [ ] | 288 | Hybrid retrieval and ranking: Candidate generation, fusion, reranking and learning-to-rank | Ranking pipelines, reciprocal rank fusion, reranking |
| [ ] | 289 | Search evaluation and operations: Precision, recall, MRR, NDCG, tail latency and failure handling | Relevance metrics, search observability, failure modes |
| [ ] | 290 | Search engineering capstone: Build a searchable transaction archive and benchmark relevance and latency | Transaction archive, relevance and tail-latency benchmarks |
**Milestone M29 — MiniSystem v1.9:** Search service with relevance evaluation.
**Practical lab:** Build a searchable transaction archive and benchmark relevance and latency. Preserve baseline, commands, regression tests, measurements and limitations.

### Phase 30 — Real-Time Application Architecture
**Prerequisites:** Phases 06, 12, 13, 25.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 291 | Persistent connection architecture: Connection ownership, heartbeats, reconnects and resumption | WebSocket ownership, heartbeat, resume tokens, connection capacity; Network locality and routing, resource scheduling, end-to-end failure traces |
| [ ] | 292 | Presence and ephemeral state: Leases, expiry, membership and privacy | Presence leases, expiry, privacy, distributed membership |
| [ ] | 293 | Real-time fan-out: Subscription routing, per-client queues and slow consumers | Fan-out routing, slow clients, per-connection backpressure |
| [ ] | 294 | Live counters: Approximate counters, aggregation and convergence | Live counters, aggregation, approximate counts, convergence |
| [ ] | 295 | Activity feeds: Push versus pull, hybrid fan-out and celebrity hotspots | Push/pull feeds, precomputation, celebrity hotspots |
| [ ] | 296 | Notification delivery: Preferences, deduplication, scheduling and provider failure | Notification preferences, retries, deduplication, delivery receipts |
| [ ] | 297 | Collaborative editing: Operational transformation, CRDTs and convergence | OT/CRDT convergence, offline edits, conflict handling |
| [ ] | 298 | Real-time alerting: Windowed alerts, suppression, escalation and replay | Alert windows, suppression, replay, escalation |
| [ ] | 299 | Real-time capacity and diagnostics: Connection memory, reconnect storms and end-to-end freshness | Connection memory, reconnect storms, stream debugging, freshness |
| [ ] | 300 | Real-time capstone: Build a live banking operations dashboard with reconnect and overload tests | Live dashboard, reconnect and overload experiments |
**Milestone M30 — MiniSystem v1.10:** Real-time collaboration and notification service.
**Practical lab:** Build a live banking operations dashboard with reconnect and overload tests. Preserve baseline, commands, regression tests, measurements and limitations.

### Phase 31 — Batch Data & Analytical Architecture
**Prerequisites:** Phases 07, 13.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 301 | ETL and ELT architecture: Batch boundaries, staging, transformation and validation | Batch boundaries, ETL/ELT, staging and validation |
| [ ] | 302 | Warehouse and lakehouse modeling: Facts, dimensions, SCD types and aggregate tables | Data lakes, warehouses, lakehouse, SCD, aggregate tables |
| [ ] | 303 | File formats and compression: Parquet, ORC, Avro, CSV pitfalls and predicate pushdown | Parquet/ORC/Avro, CSV quoting/encoding/null pitfalls, compression |
| [ ] | 304 | Table layout and metadata: Partition pruning, compaction, catalogs and metadata stores | Partitioning, compaction, catalogs, metadata stores |
| [ ] | 305 | Workflow orchestration: DAGs, dependencies, scheduling and retry policies | DAG scheduling, dependency retries, backfill coordination |
| [ ] | 306 | Incremental processing: Watermarks, CDC, checkpoints and idempotent merges | Incremental jobs, deduplication, CDC, idempotent merges |
| [ ] | 307 | Backfill and replay engineering: Versioned inputs, isolation, throttling and reconciliation | Replay, versioned inputs, backfill isolation, reconciliation |
| [ ] | 308 | Data quality and observability: Freshness, completeness, lineage and anomaly detection | Data quality checks, lineage, freshness and observability |
| [ ] | 309 | Batch cost and recovery: Compute sizing, skew, shuffle, recovery and cost per job | Cost control, skew, failure recovery, capacity sizing |
| [ ] | 310 | Batch architecture capstone: Implement a repeatable daily settlement pipeline with late-data backfill | Daily settlement, late data, recovery and reconciliation |
**Milestone M31 — MiniSystem v1.11:** Reproducible banking batch pipeline.
**Practical lab:** Implement a repeatable daily settlement pipeline with late-data backfill. Preserve baseline, commands, regression tests, measurements and limitations.

### Phase 32 — Production Readiness & Operational Engineering
**Prerequisites:** Phases 15–18, 22, 24.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 311 | Production readiness reviews: Dependencies, ownership, launch criteria and risk registers | Dependency reviews, production checklist, launch gates, ownership; Production readiness gates, dependency ownership, game days and launch rollback criteria |
| [ ] | 312 | Configuration and environment isolation: Configuration drift, secret injection and rollback | Configuration, environment separation, secrets, drift |
| [ ] | 313 | Progressive delivery controls: Feature flags, shadow traffic, kill switches and safe rollout | Feature flags, canary, shadow traffic, rollback and kill switches |
| [ ] | 314 | Database release coordination: Compatibility windows, migration ordering and rollback limits | Online schema changes, release ordering, compatibility windows |
| [ ] | 315 | Operational handoff: Runbooks, escalation paths, on-call ownership and incident drills | Runbooks, on-call handoff, incident drills, operational maturity; Break-glass operational access and compromise recovery, toil tracking |
| [ ] | 316 | Recovery verification: Restore drills, corruption detection and recovery evidence | Backup verification, checksums, corruption recovery, restore evidence |
| [ ] | 317 | Telemetry pipeline architecture: Structured events, sampling, cardinality budgets and retention | Telemetry pipelines, sampling, cardinality, retention, instrumentation |
| [ ] | 318 | User and business observability: Synthetic checks, real-user monitoring and business indicators | Synthetic monitoring, real-user monitoring, business metrics |
| [ ] | 319 | Alert engineering: Actionable alerts, deduplication, fatigue and burn-rate alerts | Alert fatigue, burn-rate alerts, deduplication, escalation; Multiwindow multi-burn SLO alerts, synthetic checks and escalation policies |
| [ ] | 320 | Operational readiness capstone: Run a controlled launch and recovery drill; retain evidence and postmortem | Launch simulation, incident response, recovery and postmortem; Game day, restore validation, static stability and metastable-failure scenario |
**Milestone M32 — MiniSystem v1.12:** Operational readiness evidence pack.
**Practical lab:** Run a controlled launch and recovery drill; retain evidence and postmortem. Preserve baseline, commands, regression tests, measurements and limitations.

### Phase 33 — Cost, Capacity & FinOps Engineering
**Prerequisites:** Phases 02, 08, 18, 21, 22.
| Done | Lesson | Topic | Mandatory technical subtopics |
|---|---:|---|---|
| [ ] | 321 | Unit economics: Cost per request, transaction, tenant and business outcome | Cost per successful operation, cost drivers, unit economics |
| [ ] | 322 | Compute economics: Utilization, autoscaling, reservations and interruptible capacity | Compute pricing, overprovisioning, reserved/spot capacity, autoscaling economics |
| [ ] | 323 | Storage economics: Tiering, retention, replication, operations and retrieval costs | Storage pricing, tiering, retention, replication and retrieval |
| [ ] | 324 | Network economics: Egress, cross-zone and cross-region transfer | Egress, cross-zone/region transfer, multi-cloud cost |
| [ ] | 325 | Managed service economics: Database, cache, queue and search cost drivers | Database/cache/queue/search pricing, build versus buy |
| [ ] | 326 | Observability economics: Ingestion, cardinality, sampling and retention costs | Telemetry ingestion, retention, sampling, cost observability |
| [ ] | 327 | Cost allocation: Tagging, shared costs, tenant attribution and chargeback | Tenant cost attribution, allocation, tags, chargeback; FinOps allocation maturity, tagging coverage, sustainability measures and shared cost allocation |
| [ ] | 328 | Capacity forecasting: Growth, seasonality, headroom and sensitivity analysis | Capacity reviews, forecasts, seasonality, load tests, sensitivity |
| [ ] | 329 | Cost regression engineering: Benchmark cost per successful operation and compare alternatives | Benchmark cost regression, cost reduction playbook; Capacity commitments, anomaly detection, budget guardrails and automation ROI |
| [ ] | 330 | FinOps capstone: Create a banking workload cost model with scaling and cost-reduction options | Architecture cost review, FinOps governance, capacity and cost trade-offs |
**Milestone M33 — MiniSystem v1.13:** Architecture economics model.
**Practical lab:** Create a banking workload cost model with scaling and cost-reduction options. Preserve baseline, commands, regression tests, measurements and limitations.

## Reference library
Curated selection of 35 titles or series, not a universal ranking. Edition-specific chapter mappings are not verified.
| ID | Book | Coverage | Resource |
|---|---|---|---|
| B01 | Designing Data-Intensive Applications — Martin Kleppmann and Chris Riccomini | Data models, replication, consistency, distributed data | [Author/project resource](https://dataintensive.net/) |
| B02 | Systems Performance — Brendan Gregg | Performance methodology, CPU, memory, I/O, benchmarking | [Author/project resource](https://www.brendangregg.com/systems-performance-2nd-edition-book.html) |
| B03 | Computer Systems: A Programmer’s Perspective — Bryant and O’Hallaron | Hardware, memory, concurrency, networking | [Author/project resource](https://csapp.cs.cmu.edu/) |
| B04 | Operating Systems: Three Easy Pieces — Remzi and Andrea Arpaci-Dusseau | Virtualization, concurrency, persistence | [Author/project resource](https://pages.cs.wisc.edu/~remzi/OSTEP/) |
| B05 | High Performance Browser Networking — Ilya Grigorik | Latency, bandwidth, TCP, HTTP | [Author/project resource](https://hpbn.co/) |
| B06 | Performance Modeling and Design of Computer Systems — Mor Harchol-Balter | Probability, queueing, scheduling | [Author/project resource](https://www.cs.cmu.edu/~harchol/) |
| B07 | Distributed Systems — Maarten van Steen and Andrew Tanenbaum | Coordination, communication, replication | [Author/project resource](https://www.distributed-systems.net/) |
| B08 | Database Internals — Alex Petrov | Storage engines and distributed storage | [Author/project resource](https://www.databass.dev/) |
| B09 | Fundamentals of Software Architecture — Mark Richards and Neal Ford | Architecture styles and characteristics | Publisher catalog |
| B10 | Software Architecture in Practice — Bass, Clements and Kazman | Quality attributes, tactics and evaluation | Publisher catalog |
| B11 | Software Architecture: The Hard Parts — Neal Ford et al. | Service boundaries and trade-offs | Publisher catalog |
| B12 | Building Microservices — Sam Newman | Decomposition, integration and deployment | Publisher catalog |
| B13 | Microservices Patterns — Chris Richardson | Sagas, outbox and CQRS | [Author/project resource](https://microservices.io/) |
| B14 | Enterprise Integration Patterns — Gregor Hohpe and Bobby Woolf | Messaging and integration patterns | [Author/project resource](https://www.enterpriseintegrationpatterns.com/) |
| B15 | Streaming Systems — Akidau, Chernyak and Lax | Event time, windows and watermarks | Publisher catalog |
| B16 | Release It! — Michael Nygard | Stability and resilience patterns | Publisher catalog |
| B17 | Site Reliability Engineering — Google | SLOs and production reliability | [Author/project resource](https://sre.google/books/) |
| B18 | The Site Reliability Workbook — Google | Operational SLO practice | [Author/project resource](https://sre.google/books/) |
| B19 | Building Secure and Reliable Systems — Google | Secure and reliable architecture | [Author/project resource](https://sre.google/books/) |
| B20 | System Design Interview, Volumes 1 and 2 — Alex Xu and collaborators | Capacity estimation and design case studies | Publisher catalog |
| B21 | Understanding Distributed Systems — Roberto Vitillo | Practical distributed engineering | [Author/project resource](https://understandingdistributed.systems/) |
| B22 | Staff Engineer — Will Larson | Technical leadership and influence | [Author/project resource](https://staffeng.com/book/) |
| B23 | The Staff Engineer’s Path — Tanya Reilly | Staff-level impact and technical direction | Publisher catalog |
| B24 | The Manager’s Path — Camille Fournier | Mentoring and engineering leadership | Publisher catalog |
| B25 | An Elegant Puzzle — Will Larson | Engineering organization design | Publisher catalog |
| B26 | Team Topologies — Matthew Skelton and Manuel Pais | Team boundaries and architecture | [Author/project resource](https://teamtopologies.com/) |
| B27 | Domain-Driven Design — Eric Evans | Strategic and tactical domain modeling | Publisher catalog |
| B28 | Learning Domain-Driven Design — Vlad Khononov | Practical domain modeling | Publisher catalog |
| B29 | Patterns of Enterprise Application Architecture — Martin Fowler | Enterprise application patterns | [Author/project resource](https://martinfowler.com/eaaCatalog/) |
| B30 | Refactoring — Martin Fowler | Safe design evolution | [Author/project resource](https://refactoring.com/) |
| B31 | A Philosophy of Software Design — John Ousterhout | Complexity management | Publisher catalog |
| B32 | Accelerate — Nicole Forsgren, Jez Humble and Gene Kim | Engineering delivery effectiveness | Publisher catalog |
| B33 | Designing Machine Learning Systems — Chip Huyen | Production ML architecture | [Author/project resource](https://huyenchip.com/) |
| B34 | Generative AI System Design Interview — Ali Aminian and Hao Sheng | Generative AI design cases | Publisher catalog |
| B35 | AI Engineering — Chip Huyen | Foundation-model application engineering | [Author/project resource](https://huyenchip.com/) |

## Courses and engineering resources
- [MIT Distributed Systems](https://pdos.csail.mit.edu/6.824/)
- [AWS Builders’ Library](https://aws.amazon.com/builders-library/)
- [Azure Architecture Center](https://learn.microsoft.com/azure/architecture/)
- [Azure Architecture Patterns](https://learn.microsoft.com/azure/architecture/patterns/)
- [Jepsen consistency models](https://jepsen.io/consistency)
- [OpenTelemetry](https://opentelemetry.io/docs/)
- [Kubernetes](https://kubernetes.io/docs/)
- [Kafka](https://kafka.apache.org/documentation/)
- [Redis](https://redis.io/docs/)
- [PostgreSQL](https://www.postgresql.org/docs/)
- [C4 model](https://c4model.com/)
- [System Design Primer](https://github.com/donnemartin/system-design-primer)
## Research reading map
| Paper or research topic | Phase |
|---|---|
| The Tail at Scale | 02, 15 |
| SEDA | 08 |
| CAP and PACELC | 10 |
| Raft, FLP and Paxos | 11 |
| Dynamo, Bigtable and Spanner | 11 |
| Chubby and Byzantine Generals Problem | 11 |
| Log-Structured Merge-Tree | 07 |
| MapReduce and The Dataflow Model | 13 |
| Dapper | 17 |
| Borg | 18 |
## Mandatory formula and concept library
| Concept | Formula or interpretation |
|---|---|
| Little’s Law | L = λW, stable system with consistent boundaries |
| Throughput | completed operations / elapsed time |
| Goodput | useful successful work / elapsed time |
| Utilization | busy time / observation time |
| Percentile | quantile of measured distribution; do not average server percentiles |
| M/M/1 | W = 1/(μ−λ), λ < μ, Poisson arrivals and exponential service |
| Fan-out tail | 1−(1−p)^n for independent calls |
| Amdahl | speedup = 1/(1−f+f/N) |
| Availability | uptime / total observed time |
| Error budget | 1−SLO target, for a proportion-based SLO |
| Storage growth | events/day × bytes/event × retention days, before overhead |
| Bandwidth | bytes/second × 8 bits/byte |
## Standard 20-section lesson structure
1. Context and motivation
2. Prerequisites and objectives
3. Terminology and foundations
4. Mental models
5. Mathematics and formal definitions
6. Internal architecture
7. Algorithms and execution flows
8. Diagrams
9. Worked calculations
10. Alternatives and trade-offs
11. Performance and capacity
12. Correctness and invariants
13. Failures, reliability and security
14. Technology comparison and implementation investigation
15. C#/.NET implementation
16. Banking scenario
17. Practical laboratories
18. Software tests and result analysis
19. Best practices and limitations
20. Summary, references and next lesson prompt
## Reusable lesson prompt
```text
Start Lesson [NNN] — [Title]. Follow System Design Engineering Master Roadmap and the 20-section learning standard. Assume zero prior knowledge of this topic. Explain fundamentals, mathematics, internals, diagrams, trade-offs, banking examples and practical labs. Evolve MiniSystem using the actual previous implementation where available. Run software tests where possible and distinguish measured results from simulations and proposals. Include relevant book chapters and official references; do not invent chapter mappings. No knowledge assessment.
```
## Completion criteria
- [ ] All 330 lessons studied.
- [ ] All 33 milestones documented and tested where executable.
- [ ] Architecture decisions, assumptions, invariants and failure models recorded.
- [ ] Banking capstone includes ledger balancing, idempotency, reconciliation, security, observability, capacity and recovery evidence.
## Additional course benchmarks and architecture frameworks

| Resource | Use in this curriculum |
|---|---|
| [Design Gurus Grokking](https://www.designgurus.io/course/grokking-the-system-design-interview) | Interview structure and case studies |
| [Educative](https://www.educative.io/) | Guided designs and optional mock practice |
| [ByteByteGo](https://bytebytego.com/) | Visual design patterns and progressive architecture |
| [Hello Interview](https://www.hellointerview.com/) | Interview communication and deep dives |
| [Exponent](https://www.tryexponent.com/) | Optional interview practice |
| [Azure Well-Architected](https://learn.microsoft.com/azure/well-architected/) | Reliability, security, cost, operations, performance |
| [Azure Cloud Adoption Framework](https://learn.microsoft.com/azure/cloud-adoption-framework/) | Landing zones and transformation |
| [AZ-305](https://learn.microsoft.com/en-us/credentials/certifications/exams/az-305/) | Solution architect competency reference |
| [AWS Well-Architected](https://aws.amazon.com/architecture/well-architected/) | Cross-cloud architecture evaluation |
| [Google Cloud Architecture Framework](https://cloud.google.com/architecture/framework) | Cross-cloud quality attributes |
| [TOGAF](https://www.opengroup.org/togaf) and [ArchiMate](https://www.opengroup.org/archimate-forum) | Enterprise architecture and modeling |
| [FinOps Foundation](https://www.finops.org/) | Unit economics and cost governance |
| [TLA+](https://lamport.azurewebsites.net/tla/tla.html) | Formal specifications and model checking |

## Mandatory concept extensions (integrate into existing lessons)

| Lessons | Required additional coverage |
|---|---|
| 012–020, 163, 167 | P99.99, percentile aggregation, HDR Histogram, t-digest, latency SLOs, open/closed load, confidence intervals, coordinated omission |
| 027–029, 063 | Optimistic/pessimistic concurrency, memory ordering, lock-free algorithms, async cancellation |
| 033–040, 059 | L4/L7, head-of-line blocking, ephemeral ports, connection limits |
| 060, 182 | Token/leaky bucket, fixed/sliding windows, distributed quotas |
| 064–069 | Read/write/space amplification, erasure coding, tiered storage |
| 074–080 | EWMA, least connections, power of two choices, weighted routing, adaptive concurrency |
| 081–090 | Write-around, negative caching, stale-while-revalidate, request coalescing |
| 096–110 | Strict serializability, write skew, lost updates, hinted handoff, monotonic reads, gossip, rendezvous hashing, membership, range/hash/directory/geographic sharding, replication lag, split brain, TLA+ |
| 115–120 | Consumer rebalancing, schema registries, offset management, retry topics |
| 134–140, 257–258 | SOLID, GRASP, UML, design patterns, concurrency-safe design, complexity and extensibility |
| 144–150 | Retry storms, thundering herd, brownouts, cell-based architecture, blast radius, active-active/passive |
| 151–160 | STRIDE, RBAC, ABAC, policy as code, workload identity, confidential computing |
| 179–180, 207, 233 | Feature flags, shadow traffic, progressive delivery, DORA metrics, cost/request, egress, reserved capacity |
| 226, 245 | Inverted indexes, BM25, approximate nearest neighbors |

## Case study library — 90 designs

Use these as supplementary exercises, not 70 additional numbered lessons. For each: clarify requirements, estimate load, specify APIs/data model, draw architecture and request flows, analyze correctness, latency, failure modes, security, cost and alternatives. Prototype selected high-risk components; document evidence and limitations.
### Infrastructure and platform
- [ ] C01 — Distributed ID generator
- [ ] C02 — Distributed rate limiter
- [ ] C03 — Distributed cache
- [ ] C04 — Distributed lock service
- [ ] C05 — Distributed task scheduler
- [ ] C06 — Distributed configuration service
- [ ] C07 — Service discovery platform
- [ ] C08 — Metrics monitoring system
- [ ] C09 — Distributed logging platform
- [ ] C10 — Distributed tracing platform

### Consumer applications
- [ ] C11 — URL shortener
- [ ] C12 — WhatsApp-like chat
- [ ] C13 — Instagram-like photo sharing
- [ ] C14 — Social news feed
- [ ] C15 — YouTube-like video sharing
- [ ] C16 — Netflix-like streaming
- [ ] C17 — Dropbox-like sync
- [ ] C18 — Google Drive-like storage
- [ ] C19 — Google Docs-like collaboration
- [ ] C20 — Notification platform

### Search and location
- [ ] C21 — Web search
- [ ] C22 — Web crawler
- [ ] C23 — Autocomplete
- [ ] C24 — Search indexing
- [ ] C25 — Nearby friends
- [ ] C26 — Local business search
- [ ] C27 — Ride hailing
- [ ] C28 — Maps and routing
- [ ] C29 — Recommendation system
- [ ] C30 — Advertising platform

### Commerce and transactions
- [ ] C31 — Marketplace
- [ ] C32 — Ticket reservation
- [ ] C33 — Hotel reservation
- [ ] C34 — Flight reservation
- [ ] C35 — Flash sales
- [ ] C36 — Shopping cart
- [ ] C37 — Inventory management
- [ ] C38 — Payment gateway
- [ ] C39 — Digital wallet
- [ ] C40 — Stock exchange

### Data and storage
- [ ] C41 — Distributed key-value store
- [ ] C42 — Distributed message queue
- [ ] C43 — Kafka-like event log
- [ ] C44 — Distributed file system
- [ ] C45 — Object storage
- [ ] C46 — Time-series database
- [ ] C47 — Distributed SQL database
- [ ] C48 — Web analytics
- [ ] C49 — Stream processing engine
- [ ] C50 — Distributed workflow engine

### AI and enterprise
- [ ] C51 — AI assistant
- [ ] C52 — RAG knowledge platform
- [ ] C53 — Vector search
- [ ] C54 — Model serving
- [ ] C55 — AI recommendation
- [ ] C56 — Feature store
- [ ] C57 — Real-time fraud detection
- [ ] C58 — Multi-tenant SaaS
- [ ] C59 — Core banking ledger
- [ ] C60 — Multi-region payments

### Additional design exercises

- [ ] C61 — Paste and snippet sharing
- [ ] C62 — Feature flag control plane
- [ ] C63 — Food delivery and dispatch
- [ ] C64 — Live presence service
- [ ] C65 — Live sports scoreboard
- [ ] C66 — Bulk asynchronous export service
- [ ] C67 — Enterprise data catalog and lineage
- [ ] C68 — Multi-tenant billing and metering
- [ ] C69 — Webhook delivery platform
- [ ] C70 — Privacy deletion and retention orchestration

### Advanced design variants

These exercises emphasize distinct constraints, even where a baseline design already exists.

- [ ] C71 — Distributed email service
- [ ] C72 — Real-time gaming leaderboard
- [ ] C73 — Advertising click aggregation
- [ ] C74 — Distributed feature store with point-in-time correctness
- [ ] C75 — Live video conferencing
- [ ] C76 — Distributed API analytics platform
- [ ] C77 — Global DNS service
- [ ] C78 — Distributed web application firewall
- [ ] C79 — Multi-region feature flag platform
- [ ] C80 — Distributed secrets management platform
- [ ] C81 — Distributed workflow orchestration with durable execution
- [ ] C82 — Large-scale collaborative whiteboard
- [ ] C83 — Real-time auction platform
- [ ] C84 — IoT device management and telemetry
- [ ] C85 — Distributed configuration and policy enforcement
- [ ] C86 — ML model training and serving platform
- [ ] C87 — Machine translation service
- [ ] C88 — Text-to-image generation service
- [ ] C89 — Multimodal document understanding platform
- [ ] C90 — Enterprise internal developer platform

## Career pathways and evidence

| Target | Priority phases | Evidence beyond reading |
|---|---|---|
| Senior backend engineer | 01–18, 19, 25–26 | Working services, benchmarks, incident and design experience |
| Solution Architect | 01–18, 20–22 | Stakeholder requirements, options, TCO, governance, architecture review and migration plan |
| Technical Lead / Staff Engineer | 01–20, 24–25 | Real delivery ownership, mentoring, cross-team influence, RFCs and measurable impact |
| Big Tech system design round | 01–12, 14–19, 25–26 | Independent timed HLD/LLD, feedback, adaptive trade-off discussion |
| AI architecture specialization | 01–18, 23, 25 | Evaluated retrieval/model-serving prototype and operational controls |

Begin applying skills at work immediately; completion of every phase is not a prerequisite to applying for jobs. Coding/DSA and behavioral interview preparation are separate tracks. No curriculum guarantees an offer or seniority.

### Interview delivery framework (adapt to interviewer)

| Minutes | Activity |
|---|---|
| 0–5 | Clarify requirements, scope and constraints |
| 5–10 | Estimate relevant load and capacity |
| 10–15 | APIs, data models and core entities |
| 15–25 | High-level design and request flows |
| 25–40 | Deep dives, bottlenecks, correctness and trade-offs |
| 40–45 | Failure handling and summary |

## Portfolio and engineering evidence checklist

- [ ] Banking platform with double-entry ledger, idempotency and reconciliation
- [ ] Replicated key-value store and failure simulator
- [ ] Distributed caching and performance laboratory
- [ ] Reliable messaging and stream processing
- [ ] Multi-region recovery design and recovery evidence
- [ ] Hybrid cloud architecture and governance policies
- [ ] Identity, security and observability platform
- [ ] AI/RAG prototype and evaluation report
- [ ] 90 documented designs
- [ ] ADRs, RFCs, C4 diagrams and architecture review documents
- [ ] Cost/capacity models and sensitivity analysis
- [ ] Technical strategy and delivery plan
- [ ] Timed design walkthroughs; optional mock interview feedback

For every implementation retain source version, environment, commands, test results, raw measurements and known limitations. Never claim tests were executed when they were not. Preserve prior packages and run regression tests before extending them; if unavailable, state that explicitly. MiniSystem v1.0 remains the phase 20 banking baseline; v1.1–v1.6 extend it with architecture artifacts, cloud and AI prototypes, leadership documentation and interview designs rather than forcing unrelated code into one service.

### Learning order and career integration

Lesson identifiers 001–330 remain stable. Phases 27–33 are specialist modules, not prerequisites for earlier lessons. Study 27 after 06; 28 after 07 and 16; 29 after 23 and 25; 30 after 13 and 25; 31 after 13; 32 after 18 and 24; 33 after 22. For interview preparation, prioritize 27, 29 and 30; for solution architecture prioritize 28, 31, 32 and 33; for technical leadership prioritize 27, 28, 32 and 33. Revisit the banking capstone after relevant extensions. Keep the original 20-section lesson standard and 35-book library. No mandatory knowledge assessments.

### Design review deliverable standard

Every major design should document business outcomes, scope, workload assumptions, API and data contracts, architecture and critical flows, alternatives, correctness, security/privacy, latency and capacity budgets, failure modes, recovery, observability, unit cost, rollout and migration, ownership, open risks and decision rationale. Compare a minimal viable architecture with enterprise and global-scale variants where useful. Record measured versus modeled results separately.
 
## Curriculum scope and evidence

All 330 lessons include mandatory technical subtopics; 33 implementation milestones and 90 case studies support the learning path. Use [PRACTICAL-LAB-ROADMAP.md](PRACTICAL-LAB-ROADMAP.md) for the 330 lesson-specific exercises and phase integration labs, [FORMULA-HANDBOOK.md](FORMULA-HANDBOOK.md) for mathematical assumptions, [DESIGN-PATTERN-CATALOG.md](DESIGN-PATTERN-CATALOG.md) for the pattern library, and [ENGINEERING-GLOSSARY.md](ENGINEERING-GLOSSARY.md) for operational vocabulary. These are part of the curriculum. External references are supplementary reading, not required topic identifiers. The topic index at https://brain.tamnd.com/programming/system-design/ informs scope; descriptions are original. Paid content and individual chapters have not been exhaustively audited. Exercises are planned, not executed. Professional mastery requires applying the material to real systems.

## Supplementary technical reading

- [TLA+](https://lamport.azurewebsites.net/tla/tla.html) — specifications and model checking.
- [OWASP ASVS](https://owasp.org/www-project-application-security-verification-standard/) — defensive application verification.
- [PostgreSQL documentation](https://www.postgresql.org/docs/) — query plans, locking, vacuum and statistics.
- [.NET documentation](https://learn.microsoft.com/dotnet/) — runtime, diagnostic and application engineering.
- [FinOps Foundation](https://www.finops.org/framework/) — cost allocation, commitments and operating model.
- [Enterprise Integration Patterns](https://www.enterpriseintegrationpatterns.com/) — messaging pattern vocabulary.
- [Azure Cloud Adoption Framework](https://learn.microsoft.com/azure/cloud-adoption-framework/) — cloud operating model and governance.

Use originals for details and verify edition/product behavior when studying. These resources supplement, rather than replace, the self-contained lesson topics.
