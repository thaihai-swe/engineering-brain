# System Design Engineering Master Roadmap v3.0

**260 lessons · 26 phases · 26 milestones · Zero to Architect & Staff Engineer**

## Learning contract

Start from zero system design knowledge. Prioritize fundamentals, correctness, mathematics, internals and measured engineering trade-offs over interview memorization. Use C#/.NET, Python for experiments, Azure, SQL Server/PostgreSQL, Redis, Kafka, RabbitMQ, Docker and Kubernetes as appropriate. No knowledge assessments or quizzes; software tests are required. Mastery requires practical experience beyond curriculum completion.

## Curriculum and progress checklist
### Phase 01 — System Design & Engineering Fundamentals
**Prerequisites:** None; introduce programming as needed.
**Book mapping:** B09, B10
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 001 | Systems and system design |
| [ ] | 002 | Systems thinking, components, interfaces and boundaries |
| [ ] | 003 | Functional and business requirements |
| [ ] | 004 | Non-functional requirements and quality attributes |
| [ ] | 005 | Client-server and request-response |
| [ ] | 006 | State, sessions and persistence |
| [ ] | 007 | Correctness, invariants and contracts |
| [ ] | 008 | Abstraction, encapsulation, coupling and cohesion |
| [ ] | 009 | HLD, LLD and architecture diagrams |
| [ ] | 010 | Engineering trade-offs and design methodology |
**Milestone M01 — MiniSystem v0.1:** Basic client-server application.
**Practical lab:** Implement or model basic client-server application; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 02 — Performance, Mathematics & Measurement
**Prerequisites:** Phases 01–01; revisit relevant foundations.
**Book mapping:** B02, B06, B01
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 011 | Time, units and engineering calculations |
| [ ] | 012 | Latency, response, service and waiting time |
| [ ] | 013 | Throughput, goodput, bandwidth, RPS, QPS, TPS and IOPS |
| [ ] | 014 | Concurrency, parallelism and in-flight requests |
| [ ] | 015 | Utilization, saturation, capacity and bottlenecks |
| [ ] | 016 | Mean, median, variance, standard deviation and probability |
| [ ] | 017 | Percentiles, quantiles, histograms and distributions |
| [ ] | 018 | Tail latency, fan-out, jitter and amplification |
| [ ] | 019 | Queueing fundamentals and Little's Law |
| [ ] | 020 | Benchmarking, sampling, bias and coordinated omission |
**Milestone M02 — MiniSystem v0.2:** Performance measurement framework.
**Practical lab:** Implement or model performance measurement framework; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 03 — Computer Architecture, OS & Runtime
**Prerequisites:** Phases 01–02; revisit relevant foundations.
**Book mapping:** B02, B03, B04
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 021 | CPU, instructions, cores and hardware threads |
| [ ] | 022 | Memory hierarchy, caches, NUMA and locality |
| [ ] | 023 | RAM, virtual memory, paging and allocation |
| [ ] | 024 | SSDs, file systems and I/O |
| [ ] | 025 | Processes, operating systems and system calls |
| [ ] | 026 | Threads, scheduling, context switching and pools |
| [ ] | 027 | Locks, semaphores, atomics, races and deadlocks |
| [ ] | 028 | Async I/O, event loops and completion models |
| [ ] | 029 | .NET GC, JIT and managed runtimes |
| [ ] | 030 | Resource limits, multiplexing and hardware bottlenecks |
**Milestone M03 — MiniSystem v0.3:** Concurrent server.
**Practical lab:** Implement or model concurrent server; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 04 — Networking & Communication
**Prerequisites:** Phases 01–03; revisit relevant foundations.
**Book mapping:** B03, B05
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 031 | OSI and TCP/IP |
| [ ] | 032 | Ethernet, IP, subnets, routing and NAT |
| [ ] | 033 | TCP connections, flow and congestion control |
| [ ] | 034 | UDP, QUIC and transport trade-offs |
| [ ] | 035 | DNS resolution, caching and routing |
| [ ] | 036 | RTT, loss, jitter and bandwidth-delay product |
| [ ] | 037 | HTTP versions, keep-alive and multiplexing |
| [ ] | 038 | TLS, HTTPS and connection pooling |
| [ ] | 039 | Proxies, VPN and network boundaries |
| [ ] | 040 | Network diagnostics and end-to-end communication |
**Milestone M04 — MiniSystem v0.4:** Network testbed.
**Practical lab:** Implement or model network testbed; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 05 — Architecture Requirements & Methodology
**Prerequisites:** Phases 01–04; revisit relevant foundations.
**Book mapping:** B09, B10, B20
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 041 | Workload modeling, user journeys and access patterns |
| [ ] | 042 | Business invariants and data ownership |
| [ ] | 043 | Performance, availability and reliability requirements |
| [ ] | 044 | Maintainability, modifiability, testability and operability |
| [ ] | 045 | Quality attribute scenarios and tactics |
| [ ] | 046 | Capacity estimation |
| [ ] | 047 | Latency, error and resource budgets |
| [ ] | 048 | C4, UML and sequence diagrams |
| [ ] | 049 | ADRs, ATAM and trade-off matrices |
| [ ] | 050 | Complete architecture design process |
**Milestone M05 — MiniSystem v0.5:** Architecture and workload specification.
**Practical lab:** Implement or model architecture and workload specification; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 06 — API & Service Communication
**Prerequisites:** Phases 01–05; revisit relevant foundations.
**Book mapping:** B05, B12, B13
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 051 | Resource modeling and HTTP semantics |
| [ ] | 052 | REST, status codes and error contracts |
| [ ] | 053 | Pagination, filtering and sorting |
| [ ] | 054 | Schema evolution, versioning and compatibility |
| [ ] | 055 | Idempotency, deduplication and conditional requests |
| [ ] | 056 | RPC, gRPC, Protobuf and serialization |
| [ ] | 057 | GraphQL, composition and BFF |
| [ ] | 058 | WebSockets, SSE, long polling and webhooks |
| [ ] | 059 | Gateways, discovery and routing |
| [ ] | 060 | Rate limiting, quotas and contract testing |
**Milestone M06 — MiniSystem v0.6:** Versioned idempotent API.
**Practical lab:** Implement or model versioned idempotent api; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 07 — Database & Storage Architecture
**Prerequisites:** Phases 01–06; revisit relevant foundations.
**Book mapping:** B01, B08
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 061 | Storage models and database selection |
| [ ] | 062 | Relational modeling, constraints and normalization |
| [ ] | 063 | ACID, isolation and concurrency control |
| [ ] | 064 | Indexes, query execution and access amplification |
| [ ] | 065 | B-trees, LSM, SSTables and compaction |
| [ ] | 066 | WAL, checkpoints, recovery and durability |
| [ ] | 067 | Document, key-value and wide-column databases |
| [ ] | 068 | Graph, time-series, search and vector databases |
| [ ] | 069 | Object, block and distributed file storage |
| [ ] | 070 | OLTP, OLAP, HTAP and polyglot persistence |
**Milestone M07 — MiniSystem v0.7:** Persistent storage.
**Practical lab:** Implement or model persistent storage; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 08 — Scalability, Queueing & Capacity
**Prerequisites:** Phases 01–07; revisit relevant foundations.
**Book mapping:** B02, B06, B20
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 071 | Vertical and horizontal scaling |
| [ ] | 072 | M/M/1, M/M/c and G/G/1 models |
| [ ] | 073 | Arrival rates, service rates and scheduling |
| [ ] | 074 | Load balancing and health checks |
| [ ] | 075 | Stateless scaling and sticky sessions |
| [ ] | 076 | Amdahl, Gustafson and Universal Scalability Law |
| [ ] | 077 | CPU, memory, storage and network capacity |
| [ ] | 078 | Skew, hotspots, contention and noisy neighbors |
| [ ] | 079 | Admission control, backpressure, shedding and fairness |
| [ ] | 080 | Autoscaling, forecasting and cost-performance |
**Milestone M08 — MiniSystem v0.8:** Scalable request processing.
**Practical lab:** Implement or model scalable request processing; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 09 — Caching, CDN & Probabilistic Structures
**Prerequisites:** Phases 01–08; revisit relevant foundations.
**Book mapping:** B01, B02, B20
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 081 | Cache hierarchy and locality |
| [ ] | 082 | Cache-aside, read-through and write-through |
| [ ] | 083 | Write-behind, TTL and invalidation |
| [ ] | 084 | LRU, LFU, FIFO, CLOCK and admission |
| [ ] | 085 | Redis and distributed caches |
| [ ] | 086 | Stampedes, hot keys and penetration |
| [ ] | 087 | Bloom and cuckoo filters |
| [ ] | 088 | HyperLogLog and Count-Min Sketch |
| [ ] | 089 | CDN, edge and HTTP caching |
| [ ] | 090 | Multi-level caching and hit-ratio modeling |
**Milestone M09 — MiniSystem v0.9:** Multi-level cache.
**Practical lab:** Implement or model multi-level cache; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 10 — Distributed Foundations & Correctness
**Prerequisites:** Phases 01–09; revisit relevant foundations.
**Book mapping:** B01, B07
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 091 | Distributed models, partial failures and partitions |
| [ ] | 092 | Synchronous, asynchronous and partially synchronous systems |
| [ ] | 093 | Physical clocks, NTP and monotonic time |
| [ ] | 094 | Lamport and vector clocks |
| [ ] | 095 | Happens-before and causality |
| [ ] | 096 | Linearizability, sequential and causal consistency |
| [ ] | 097 | Eventual consistency, sessions and staleness |
| [ ] | 098 | CAP and PACELC |
| [ ] | 099 | Safety, liveness and formal verification |
| [ ] | 100 | Failure detection and Jepsen-style testing |
**Milestone M10 — MiniSystem v0.10:** Deterministic distributed simulator.
**Practical lab:** Implement or model deterministic distributed simulator; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 11 — Replication, Consensus & Distributed Storage
**Prerequisites:** Phases 01–10; revisit relevant foundations.
**Book mapping:** B01, B07, B08
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 101 | Synchronous and asynchronous replication |
| [ ] | 102 | Single-leader, multi-leader and leaderless replication |
| [ ] | 103 | Quorums, read repair, anti-entropy and Merkle trees |
| [ ] | 104 | Sharding, consistent hashing and rebalancing |
| [ ] | 105 | Consensus, FLP, Paxos and Multi-Paxos |
| [ ] | 106 | Raft elections, replication and safety |
| [ ] | 107 | Locks, leases and fencing tokens |
| [ ] | 108 | Distributed transactions, 2PC and 3PC |
| [ ] | 109 | Conflict resolution, CRDTs and Byzantine faults |
| [ ] | 110 | Dynamo, Bigtable and Spanner |
**Milestone M11 — MiniSystem v0.11:** Replicated partitioned store.
**Practical lab:** Implement or model replicated partitioned store; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 12 — Messaging & Enterprise Integration
**Prerequisites:** Phases 01–11; revisit relevant foundations.
**Book mapping:** B13, B14
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 111 | Synchronous and asynchronous communication |
| [ ] | 112 | Queues, pub-sub and brokers |
| [ ] | 113 | Channels, routing, filtering and transformation |
| [ ] | 114 | Competing consumers and consumer groups |
| [ ] | 115 | Acknowledgements, ordering and delivery semantics |
| [ ] | 116 | Correlation, request-reply and aggregation |
| [ ] | 117 | RabbitMQ and Azure Service Bus |
| [ ] | 118 | Kafka logs, partitions and offsets |
| [ ] | 119 | Retries, DLQs, poison messages and lag |
| [ ] | 120 | Transactional outbox, inbox and CDC |
**Milestone M12 — MiniSystem v0.12:** Reliable messaging pipeline.
**Practical lab:** Implement or model reliable messaging pipeline; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 13 — Stream Processing & Data Architecture
**Prerequisites:** Phases 01–12; revisit relevant foundations.
**Book mapping:** B01, B15
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 121 | Batch, streaming and dataflows |
| [ ] | 122 | Event, processing and ingestion time |
| [ ] | 123 | Tumbling, sliding and session windows |
| [ ] | 124 | Watermarks and late events |
| [ ] | 125 | State stores and checkpoints |
| [ ] | 126 | Stream joins and aggregations |
| [ ] | 127 | Exactly-once effects and replay |
| [ ] | 128 | MapReduce and Spark |
| [ ] | 129 | Lambda, Kappa and lakehouse architectures |
| [ ] | 130 | Streaming scalability, backpressure and recovery |
**Milestone M13 — MiniSystem v0.13:** Stateful streaming pipeline.
**Practical lab:** Implement or model stateful streaming pipeline; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 14 — Software Architecture & Microservices
**Prerequisites:** Phases 01–13; revisit relevant foundations.
**Book mapping:** B09, B11, B12, B13
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 131 | Layered, N-tier and monolithic architecture |
| [ ] | 132 | Modular monolith, microkernel and plugins |
| [ ] | 133 | Clean, hexagonal and onion architecture |
| [ ] | 134 | DDD, subdomains and bounded contexts |
| [ ] | 135 | Microservices decomposition and ownership |
| [ ] | 136 | Event-driven architecture, event sourcing and CQRS |
| [ ] | 137 | Sagas, compensation and workflows |
| [ ] | 138 | Service mesh, sidecar and configuration |
| [ ] | 139 | Strangler fig and anti-corruption layer |
| [ ] | 140 | Architecture evaluation and evolution |
**Milestone M14 — MiniSystem v0.14:** Modular banking services.
**Practical lab:** Implement or model modular banking services; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 15 — Reliability, Resilience & DR
**Prerequisites:** Phases 01–14; revisit relevant foundations.
**Book mapping:** B16, B17, B18
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 141 | Reliability, availability, durability and failures |
| [ ] | 142 | SLI, SLO, SLA, budgets and burn rates |
| [ ] | 143 | MTBF, MTTR and reliability mathematics |
| [ ] | 144 | Timeouts, deadlines and cancellation |
| [ ] | 145 | Retries, backoff, jitter and amplification |
| [ ] | 146 | Circuit breaker, bulkhead and degradation |
| [ ] | 147 | Redundancy, failover and failure domains |
| [ ] | 148 | Hedged requests and overload protection |
| [ ] | 149 | Disaster recovery, RPO, RTO and multi-region failover |
| [ ] | 150 | Chaos engineering and cascading failures |
**Milestone M15 — MiniSystem v0.15:** Resilience and recovery.
**Practical lab:** Implement or model resilience and recovery; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 16 — Security & Enterprise Trust
**Prerequisites:** Phases 01–15; revisit relevant foundations.
**Book mapping:** B19
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 151 | Threat modeling and trust boundaries |
| [ ] | 152 | Authentication, authorization and identity |
| [ ] | 153 | OAuth, OIDC, JWT, SAML and federation |
| [ ] | 154 | TLS, mTLS, encryption and signatures |
| [ ] | 155 | Keys, secrets and rotation |
| [ ] | 156 | Zero trust and workload identity |
| [ ] | 157 | API security, abuse and DDoS |
| [ ] | 158 | Multi-tenancy, isolation and privacy |
| [ ] | 159 | Audit, governance and banking controls |
| [ ] | 160 | Secure SDLC and supply chain security |
**Milestone M16 — MiniSystem v0.16:** Identity and audit controls.
**Practical lab:** Implement or model identity and audit controls; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 17 — Observability, Testing & Diagnostics
**Prerequisites:** Phases 01–16; revisit relevant foundations.
**Book mapping:** B02, B17, B18
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 161 | Metrics, logs, traces and events |
| [ ] | 162 | Golden signals, RED and USE |
| [ ] | 163 | Histograms, metric cardinality and aggregation |
| [ ] | 164 | OpenTelemetry and critical paths |
| [ ] | 165 | CPU, memory, I/O and lock profiling |
| [ ] | 166 | Load, stress, spike and soak tests |
| [ ] | 167 | Open and closed workloads and benchmark validity |
| [ ] | 168 | Contract, property and concurrency tests |
| [ ] | 169 | Regression detection and statistical comparison |
| [ ] | 170 | Incident response and root cause analysis |
**Milestone M17 — MiniSystem v0.17:** Observability and regression suite.
**Practical lab:** Implement or model observability and regression suite; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 18 — Cloud & Infrastructure
**Prerequisites:** Phases 01–17; revisit relevant foundations.
**Book mapping:** B12, B17, B19
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 171 | Cloud models and shared responsibility |
| [ ] | 172 | VMs, containers, namespaces and isolation |
| [ ] | 173 | Kubernetes control plane and controllers |
| [ ] | 174 | Scheduling, quotas and placement |
| [ ] | 175 | Kubernetes networking and storage |
| [ ] | 176 | Serverless and cold starts |
| [ ] | 177 | Regions, zones and global routing |
| [ ] | 178 | Terraform, Bicep and configuration |
| [ ] | 179 | CI/CD, GitOps, canary and blue-green |
| [ ] | 180 | Azure Well-Architected, FinOps and capacity |
**Milestone M18 — MiniSystem v0.18:** Reproducible cloud deployment.
**Practical lab:** Implement or model reproducible cloud deployment; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 19 — Large-Scale Case Studies
**Prerequisites:** Phases 01–18; revisit relevant foundations.
**Book mapping:** B20, B01
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 181 | URL shortener and distributed IDs |
| [ ] | 182 | Distributed rate limiter and gateway |
| [ ] | 183 | Notification and job scheduling |
| [ ] | 184 | Chat and messaging |
| [ ] | 185 | Social media and news feed |
| [ ] | 186 | Search engine and crawler |
| [ ] | 187 | Video streaming and CDN |
| [ ] | 188 | File storage and synchronization |
| [ ] | 189 | Ride-hailing and location services |
| [ ] | 190 | E-commerce, reservation and inventory |
**Milestone M19 — MiniSystem v0.19:** Reusable design prototypes.
**Practical lab:** Implement or model reusable design prototypes; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 20 — Enterprise Banking Capstone
**Prerequisites:** Phases 01–19; revisit relevant foundations.
**Book mapping:** B01, B10, B11, B13, B17, B19
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 191 | Core banking domain architecture |
| [ ] | 192 | Distributed double-entry ledger |
| [ ] | 193 | Real-time payments |
| [ ] | 194 | High-concurrency accounts and transactions |
| [ ] | 195 | Fraud and risk |
| [ ] | 196 | Reconciliation and settlement |
| [ ] | 197 | Banking data and analytics |
| [ ] | 198 | Multi-region banking |
| [ ] | 199 | Modernization, migration and review |
| [ ] | 200 | Integrated core banking capstone |
**Milestone M20 — MiniSystem v1.0:** Integrated banking reference platform.
**Practical lab:** Implement or model integrated banking reference platform; document assumptions, compare alternatives, exercise normal and failure paths, and retain reproducible tests and measured results where executable.

### Phase 21 — Advanced Solution Architecture Engineering
**Prerequisites:** Core phases 01–18; relevant case studies from 19–20. 
**Book mapping:** B09, B10, B11, B26, B27, B28
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 201 | Solution Architect roles, responsibilities and scope |
| [ ] | 202 | Business architecture, capability mapping and value streams |
| [ ] | 203 | Enterprise requirements engineering and stakeholder analysis |
| [ ] | 204 | Architecture governance, standards and principles |
| [ ] | 205 | TOGAF, ADM and ArchiMate |
| [ ] | 206 | Solution options, build vs. buy and vendor evaluation |
| [ ] | 207 | TCO, ROI, business cases and cost modeling |
| [ ] | 208 | Architecture risk, compliance and decision governance |
| [ ] | 209 | Solution architecture documents and executive presentations |
| [ ] | 210 | Enterprise solution architecture capstone |
**Milestone M21 — MiniSystem v1.1:** Enterprise solution proposal.
**Practical lab:** Produce a capability map, stakeholder requirements, three solution options, weighted decision matrix, five-year TCO with sensitivity analysis, risk register and executive presentation.

### Phase 22 — Advanced Cloud & Hybrid Architecture
**Prerequisites:** Core phases 01–18; relevant case studies from 19–20. Phase 21 recommended. 
**Book mapping:** B10, B19, B26, B32
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 211 | Azure, AWS and GCP architecture comparison |
| [ ] | 212 | Enterprise cloud landing zones |
| [ ] | 213 | Hybrid networking, VPN and private connectivity |
| [ ] | 214 | Hub-and-spoke, transit networks and segmentation |
| [ ] | 215 | Enterprise identity, federation and governance |
| [ ] | 216 | Resource organization, policies and guardrails |
| [ ] | 217 | Platform engineering and internal developer platforms |
| [ ] | 218 | Multi-cloud, portability and vendor lock-in |
| [ ] | 219 | Cloud migration and application portfolio assessment |
| [ ] | 220 | Azure Well-Architected enterprise capstone |
**Milestone M22 — MiniSystem v1.2:** Hybrid cloud reference architecture.
**Practical lab:** Design a landing zone with hub-and-spoke networking, private connectivity, identity, policy guardrails, IaC and migration waves; validate policies in a sandbox or document unexecuted checks.

### Phase 23 — AI & Machine Learning System Design
**Prerequisites:** Core phases 01–18; relevant case studies from 19–20. 
**Book mapping:** B01, B15, B33, B34, B35
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 221 | AI and ML system architecture fundamentals |
| [ ] | 222 | Data collection, feature engineering and feature stores |
| [ ] | 223 | Training, model registries and MLOps |
| [ ] | 224 | Online and offline inference |
| [ ] | 225 | GPU infrastructure, model serving, batching and scheduling |
| [ ] | 226 | Embeddings, vector databases and similarity search |
| [ ] | 227 | Retrieval-augmented generation architecture |
| [ ] | 228 | LLM serving, tokens, KV cache, TTFT and throughput |
| [ ] | 229 | AI agents, evaluation, observability, security and cost |
| [ ] | 230 | Enterprise AI platform and RAG capstone |
**Milestone M23 — MiniSystem v1.3:** Enterprise AI retrieval prototype.
**Practical lab:** Implement a small retrieval pipeline with an evaluation dataset; measure retrieval quality, latency, token cost and failure behavior; test access isolation and prompt injection defenses.

### Phase 24 — Technical Leadership & Staff Engineering
**Prerequisites:** Core phases 01–18; relevant case studies from 19–20. 
**Book mapping:** B22, B23, B24, B25, B26, B30, B31, B32
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 231 | Senior, Tech Lead, Staff and Principal roles |
| [ ] | 232 | Technical vision, strategy and roadmap ownership |
| [ ] | 233 | Project scoping, estimation, decomposition and delivery |
| [ ] | 234 | Architecture reviews, RFCs and decision facilitation |
| [ ] | 235 | Technical debt, quality and refactoring strategy |
| [ ] | 236 | Team Topologies, Conway’s Law and organizational architecture |
| [ ] | 237 | Mentoring, delegation, code review and standards |
| [ ] | 238 | Stakeholder communication, negotiation and conflict resolution |
| [ ] | 239 | Cross-team programs, influence and risk management |
| [ ] | 240 | Technical leadership and architecture strategy capstone |
**Milestone M24 — MiniSystem v1.4:** Technical strategy and delivery portfolio.
**Practical lab:** Write an RFC, migration plan, dependency graph, delivery milestones, risk register and mentoring plan; seek real peer feedback when available.

### Phase 25 — Advanced System Design Patterns & Case Studies
**Prerequisites:** Core phases 01–18; relevant case studies from 19–20. 
**Book mapping:** B01, B07, B08, B20, B21, B29
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 241 | Distributed ID generation, Snowflake and global uniqueness |
| [ ] | 242 | Distributed scheduling, task execution and workflows |
| [ ] | 243 | Real-time collaboration, OT and CRDTs |
| [ ] | 244 | Geospatial indexing, geohash, quadtrees and location systems |
| [ ] | 245 | Search, inverted indexes, ranking and autocomplete |
| [ ] | 246 | Recommendation, personalization and advertising |
| [ ] | 247 | Reservation, inventory, flash sales and contention |
| [ ] | 248 | Distributed file systems, object storage and synchronization |
| [ ] | 249 | Distributed observability and telemetry platforms |
| [ ] | 250 | Multi-tenant SaaS and platform architecture |
**Milestone M25 — MiniSystem v1.5:** Advanced design pattern portfolio.
**Practical lab:** Build selected ID generation, scheduling, search and reservation prototypes; test uniqueness, contention, retries and tenant isolation; document all case-study trade-offs.

### Phase 26 — Big Tech System Design Interview Masterclass
**Prerequisites:** Core phases 01–18; relevant case studies from 19–20. 
**Book mapping:** B20, B09, B11, B29, B31
| Done | Lesson | Topic |
|---|---:|---|
| [ ] | 251 | Interview expectations by engineering level |
| [ ] | 252 | Structured 45-minute system design methodology |
| [ ] | 253 | Rapid capacity estimation and engineering numbers |
| [ ] | 254 | Requirement clarification and ambiguous problem framing |
| [ ] | 255 | Rapid API, data model and architecture design |
| [ ] | 256 | Deep dives, bottlenecks and trade-off communication |
| [ ] | 257 | High-level vs. low-level design interviews |
| [ ] | 258 | Object-oriented design and design pattern interviews |
| [ ] | 259 | Senior and Staff architecture interview scenarios |
| [ ] | 260 | Complete Big Tech interview preparation portfolio |
**Milestone M26 — MiniSystem v1.6:** Interview preparation portfolio.
**Practical lab:** Create timed 45-minute guided design walkthroughs and 30–60-minute LLD examples; document requirements, APIs, data models, deep dives and alternatives. Optional independent mock interviews only on request.

## Reference library
Curated selection of 20 titles or series, not a universal ranking. Edition-specific chapter mappings are not verified.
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
Start Lesson [NNN] — [Title]. Follow System Design Engineering Master Roadmap v3.0 and the 20-section learning standard. Assume zero prior knowledge of this topic. Explain fundamentals, mathematics, internals, diagrams, trade-offs, banking examples and practical labs. Evolve MiniSystem using the actual previous implementation where available. Run software tests where possible and distinguish measured results from simulations and proposals. Include relevant book chapters and official references; do not invent chapter mappings. No knowledge assessment.
```
## Completion criteria
- [ ] All 260 lessons studied.
- [ ] All 26 milestones documented and tested where executable.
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

## Case study library — 60 designs

Use these as supplementary exercises, not 60 additional numbered lessons. For each: clarify requirements, estimate load, specify APIs/data model, draw architecture and request flows, analyze correctness, latency, failure modes, security, cost and alternatives. Prototype selected high-risk components; document evidence and limitations.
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
- [ ] 60 documented designs
- [ ] ADRs, RFCs, C4 diagrams and architecture review documents
- [ ] Cost/capacity models and sensitivity analysis
- [ ] Technical strategy and delivery plan
- [ ] Timed design walkthroughs; optional mock interview feedback

For every implementation retain source version, environment, commands, test results, raw measurements and known limitations. Never claim tests were executed when they were not. Preserve prior packages and run regression tests before extending them; if unavailable, state that explicitly. MiniSystem v1.0 remains the phase 20 banking baseline; v1.1–v1.6 extend it with architecture artifacts, cloud and AI prototypes, leadership documentation and interview designs rather than forcing unrelated code into one service.

## Scope and revision notes

This v3.0 consolidates the original 200 lessons without renumbering and appends 60 lessons. The 35 reference entries include book series. Reading mappings and labs are phase-level; exact chapter mappings and individual lesson procedures are developed during teaching. Links and course descriptions are starting points, not a newly verified catalog or independent quality ranking. The case library is supplementary, and the career paths are recommended priorities rather than hiring guarantees. No mandatory knowledge assessments; optional mock interviews require learner agreement. Real production and leadership experience remains necessary for professional mastery.
