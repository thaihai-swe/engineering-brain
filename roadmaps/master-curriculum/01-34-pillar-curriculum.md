---
status: learning
tags: [roadmaps, master-curriculum]
updated: 2026-12
---

# 34-Pillar Master Curriculum

The canonical pillar reference for the engineering, architecture, and AI master curriculum. It is organized in career progression from hardware and CS fundamentals through database mastery, system design, technical leadership, solution architecture, and production AI engineering.

> **How to use:** Pick a pillar and a single sub-bullet, then run it through the [7-Step Mastery Pipeline](02-mastery-pipeline.md). For a sequenced study plan, use the [Five-Stage Career Roadmap](03-five-stage-roadmap.md).

## Curriculum map

| Part | Theme | Pillars |
| :--- | :--- | :--- |
| I | Core Computer Science & Software Engineering Fundamentals | 1–6 |
| II | Database Specialist & Data Engineering Mastery | 7–11 |
| III | System Design & Distributed Systems Mastery | 12–17 |
| IV | Technical Leadership & Execution | 18–22 |
| V | Cloud, Solution Architecture & Technical Architect Mastery | 23–28 |
| VI | Production AI Engineering & MLOps Mastery | 29–34 |

## Part I: Core Computer Science & Software Engineering Fundamentals

Master how software executes on silicon, across networks, and inside runtimes.

### Pillar 1: Hardware, Operating Systems & Kernel Internals

- **CPU & Memory Hardware Mechanics:** CPU caches (L1/L2/L3), cache lines, false sharing, branch prediction, SIMD, NUMA architectures, virtual memory, page tables, TLB (Translation Lookaside Buffer), and memory-mapped files (mmap).
- **OS Processes, Threads & Scheduling:** User space vs. kernel space, system calls (syscalls), context switching costs, preemptive vs. cooperative multitasking, CPU affinity, and zombie/orphan processes.
- **Concurrency & Synchronization Internals:** Race conditions, deadlocks, livelocks, mutexes, spinlocks, read-write locks, semaphores, condition variables, atomic operations (Compare-And-Swap), lock-free data structures, and memory barriers.
- **I/O Models & File Systems:** Blocking vs. non-blocking I/O, I/O multiplexing (select, poll, epoll, kqueue, io_uring), zero-copy (sendfile), page cache, fsync/durability guarantees, inodes, and journaling file systems (ext4, XFS, ZFS).

### Pillar 2: Core Computer Science & Software Craftsmanship

- **Data Structures & Memory Layout:** Arrays vs. linked lists (cache locality), open-addressing vs. chaining hash maps, skip lists, Bloom filters, Count-Min Sketch, HyperLogLog, roaring bitmaps, B-Trees, B+ Trees, LSM-Trees, tries, and radix trees.
- **Algorithms & Complexity:** Amortized analysis, graph algorithms (Dijkstra, A*, topological sort, Tarjan's strongly connected components), dynamic programming, greedy algorithms, and string matching (KMP, Rabin-Karp).
- **Language Runtime Internals:** Stack vs. heap allocation, garbage collection internals (mark-and-sweep, generational, G1/ZGC, stop-the-world pauses), reference counting, JIT compilation, and event loops (Node.js/Python asyncio/Go runtime scheduler).
- **Software Design & Refactoring:** SOLID, DRY/KISS/YAGNI, Gang of Four design patterns, Domain-Driven Design (DDD: bounded contexts, aggregates, entities, value objects, domain events), Hexagonal/Clean Architecture, and dependency injection.
- **Testing & Code Quality:** Unit, integration, contract testing (Pact), property-based testing, mutation testing, chaos testing, and Testcontainers.

### Pillar 3: Compilers, Parsing & Language Tooling

- **How Code Executes:** Lexing/tokenization, parsing, Abstract Syntax Trees (ASTs), type checking, intermediate representations (IR/LLVM), bytecode vs. native machine code, and static vs. dynamic linking.
- **Memory & Runtime Diagnostics:** Stack traces, core dumps, memory leaks, static code analysis, linters, and build systems (Make, Bazel, Cargo).

### Pillar 4: Network Engineering & Wire Protocols

- **Lower-Layer Networking:** Ethernet frames, MTU/MSS, fragmentation, ARP, IPv4/IPv6 subnetting, CIDR, NAT/CGNAT, ICMP, VLANs, BGP (Anycast, ASN routing), and software-defined networking (VXLAN, overlays).
- **Transport Layer Deep Dive:** TCP 3-way & 4-way handshakes, sequence/acknowledgment numbers, sliding window flow control, congestion control algorithms (Cubic, BBR), head-of-line blocking, TIME_WAIT, keep-alives, UDP, and QUIC.
- **Application & RPC Protocols:** DNS (recursive vs. authoritative, TTLs, DNSSEC, GeoDNS), HTTP/1.1 vs. HTTP/2 (multiplexing, HPACK) vs. HTTP/3, TLS 1.3 handshake, cipher suites, X.509 PKI, mTLS, WebSockets, Server-Sent Events (SSE), gRPC, and binary serialization (Protobuf, Avro, Thrift, MessagePack).

### Pillar 5: Mathematics for Systems, Performance & Capacity Planning

- **Queueing Theory & Latency Math:** Little's Law (L = λ W), M/M/1 and M/M/c queues, why utilization above 70–80% causes exponential tail-latency spikes, and Amdahl's Law vs. Universal Scalability Law (USL) (modeling contention and coherency delays).
- **Probability, Statistics & Estimation:** Percentiles vs. averages, normal vs. heavy-tailed/Pareto distributions, Poisson arrival processes (modeling random traffic bursts), Bloom filter false-positive probability math, and birthday paradox collision math (for UUIDs/hashing).
- **Discrete Math & Graph Theory:** State machines (Finite State Automata), Directed Acyclic Graphs (DAGs for workflow engines/build systems), Boolean logic minimization, and set theory (SQL joins, data reconciliation).

### Pillar 6: Deep Debugging, Forensics & Root Cause Analysis (RCA)

- **Systematic Debugging Methodologies:** Hypothesis-driven debugging, binary search isolation, USE Method (Utilization, Saturation, Errors), RED Method (Rate, Errors, Duration), and golden signals.
- **Production Forensics & Live Inspection:** Capturing and reading TCP packet captures (tcpdump / Wireshark), JVM/Python/Go thread dumps and heap dumps, Linux kernel profiling (perf, strace, lsof, vmstat, iostat), and diagnosing memory leaks, file descriptor exhaustion, and DNS/TLS expiration outages.
- **Cascading Failure Mechanics:** Retry storms, thundering herds, metastable failures (where a system stays broken even after the initial traffic spike ends), connection pool exhaustion, and thread starvation.

## Part II: Database Specialist & Data Engineering Mastery

Master data storage engines, query planners, zero-downtime migrations, distributed SQL, and analytical pipelines.

### Pillar 7: Database Internals, Storage Engines & Query Execution

- **Physical Storage & Memory Architecture:** Slotted pages, heap files vs. index-organized tables (clustered indexes), TOAST/overflow pages, shared buffer pools, OS page cache double-buffering, direct I/O (O_DIRECT), and memory alignment.
- **Indexing Data Structures Deep Dive:** B+ Trees (page splits, fill factor, prefix compression), LSM-Trees (memtables, SSTables, leveled vs. size-tiered compaction, write/read/space amplification), Bloom filters per SSTable, Hash indexes, GIN (inverted indexes for JSONB/full-text), GiST, and BRIN (Block Range Indexes).
- **Query Optimizer & Execution Engine:** Parsing, logical vs. physical query plans, cost-based optimization (CBO), table statistics/histograms, cardinality estimation errors, join algorithms (Nested Loop, Hash Join, Merge Join), index-only scans, and vectorized execution.
- **Concurrency Control & Recovery Mechanics:** ACID guarantees, isolation levels (Read Uncommitted, Read Committed, Repeatable Read, Snapshot Isolation, Serializable), MVCC implementations (PostgreSQL tuple versioning/XID wraparound vs. MySQL/InnoDB undo logs), Write-Ahead Logging (WAL) internals, checkpoints, ARIES crash recovery, vacuuming/autovacuum tuning, and bloat management.

### Pillar 8: Data Modeling, Schema Evolution & Domain Boundaries

- **Deep Data Modeling:** Relational normalization (1NF through BCNF) vs. intentional denormalization, Entity-Attribute-Value (EAV) anti-patterns, polymorphic associations, adjacency lists vs. nested sets vs. closure tables (for hierarchical/tree data), and bi-temporal data modeling (valid time vs. transaction time).
- **Zero-Downtime Evolution:** The Expand-and-Contract (Parallel Change) pattern, dual-writing with shadow reads, online index creation (CREATE INDEX CONCURRENTLY), avoiding table locks on multi-terabyte tables, and backwards-compatible schema registries (Avro/Protobuf evolution rules).
- **Service Boundary Decomposition:** Event Storming workshops, identifying true bounded contexts vs. distributed monoliths, avoiding shared-database anti-patterns, and managing cross-domain data ownership.

### Pillar 9: Production Database Reliability, Tuning & Operations (DBA/DBRE)

- **High Availability & Replication Topologies:** Physical (streaming/block-level) vs. logical (row/statement-level) replication, synchronous vs. semi-synchronous vs. asynchronous replication, failover orchestration (Patroni, Orchestrator), split-brain fencing, and read-replica routing.
- **Connection Management & Proxy Layer:** Thread-per-connection vs. process-per-connection overhead, connection pooling modes (session, transaction, statement pooling via PgBouncer/ProxySQL), and database proxies (Vitess, Citus, RDS Proxy).
- **Backup, Point-in-Time Recovery (PITR) & Disaster Recovery:** Physical base backups (pg_basebackup), continuous WAL archiving, PITR testing drills, logical dumps vs. snapshots, and cross-region disaster recovery.
- **Production Database Diagnostics:** Identifying lock contention (pg_locks), blocking queries, deadlocks, long-running transaction hazards, IOPS/disk throughput bottlenecks, buffer cache hit ratios, and slow query log forensics (pg_stat_statements).

### Pillar 10: Distributed Databases, NoSQL & Global Data Architecture

- **NoSQL & Specialized Storage Internals:** Key-value stores (Redis internals, single-threaded event loop, RDB/AOF persistence), document stores (MongoDB), wide-column stores (Cassandra/ScyllaDB SSTables, memtables, compaction strategies), graph databases (Neo4j), time-series databases (TimescaleDB, ClickHouse), and object storage (S3 internals).
- **Distributed Storage & NewSQL Internals:** Shared-nothing vs. shared-disk vs. disaggregated storage-compute architectures (Aurora, Neon, Snowflake, TiDB); Spanner, CockroachDB, and YugabyteDB (combining SQL/ACID with Raft/Paxos consensus groups).
- **Sharding & Multi-Region Topologies:** Shard key selection (preventing hot shards), resharding without downtime, cross-shard distributed queries/joins, global secondary indexes, geo-partitioning (pinning user data to regions for GDPR/latency), and active-active multi-master conflict resolution.

### Pillar 11: Data Warehousing, Streaming & Modern Data Stack

- **Streaming & Event Engines:** Batch vs. stream processing, Apache Kafka internals (brokers, partitions, ISR, consumer groups, log compaction, zero-copy), Change Data Capture (CDC / Debezium), and exactly-once stream processing (Apache Flink).
- **OLAP Internals & Columnar Storage:** Row-oriented vs. column-oriented storage, compression encodings (Run-Length Encoding, dictionary encoding, bit-packing), predicate pushdown, partition pruning, and vectorized query execution (ClickHouse, DuckDB, Snowflake, BigQuery).
- **Data Modeling & Lakehouses:** Star schema, Snowflake schema, fact vs. dimension tables, Slowly Changing Dimensions (SCD Types 1, 2, 3), open table formats (Apache Iceberg, Delta Lake, Hudi), and Medallion architecture (Bronze/Silver/Gold).

## Part III: System Design & Distributed Systems Mastery

Design, size, verify, and scale high-throughput, low-latency distributed systems.

### Pillar 12: Distributed Systems Theory, Latency & Resilience

- **Latency, Throughput & Profiling:** Latency numbers every engineer should know (L1/L2 vs. RAM vs. NVMe vs. cross-AZ vs. cross-region); p50/p95/p99/p99.9 tail latency; hedged requests; flame graphs; and load/stress/soak testing (k6, Gatling, Locust).
- **Time, Ordering & Consensus:** Physical clock drift, NTP, Google TrueTime, Lamport clocks, Vector clocks, Hybrid Logical Clocks (HLC), CAP and PACELC theorems, linearizability vs. causal vs. eventual consistency, Quorums (R + W > N), Raft, Paxos, and distributed locks (Redlock, etcd leases, fencing tokens).
- **Scaling, Caching & Fault Tolerance:** Consistent hashing with virtual nodes; CDN/edge/application caching (cache-aside, write-through, write-behind, cache stampede/penetration/avalanche); L4/L7 load balancing; rate limiting (Token Bucket, Leaky Bucket, Sliding Window); circuit breakers; bulkheads; retries with exponential backoff + jitter; idempotency keys; Saga pattern; and Transactional Outbox.

### Pillar 13: System Design Trade-Off Analysis & Capacity Modeling

- **Systematic Design Framework:** Clarifying functional vs. non-functional requirements, defining SLAs/SLOs upfront, identifying read-heavy vs. write-heavy vs. compute-heavy workloads, and evolving architectures from 1K → 100K → 10M → 100M users.
- **Back-of-the-Envelope & Capacity Sizing:** Calculating daily/5-year storage footprint (including indexes, replication factor, and WAL/backups), peak QPS (80/20 rule and seasonal spikes), network ingress/egress bandwidth, and cache memory sizing (working set estimation).
- **Deep Trade-Off Matrices:** Push vs. Pull (fan-out on write vs. fan-out on read vs. hybrid), SQL vs. NoSQL vs. NewSQL, REST vs. gRPC vs. GraphQL, Kafka vs. RabbitMQ vs. SQS, and consistency vs. latency trade-offs.

### Pillar 14: Core & Advanced System Design Blueprints

- **Foundational Blueprints:** URL Shortener, Distributed Rate Limiter & API Gateway, Distributed Key-Value Store & Cache, Distributed Unique ID Generator (Snowflake), and Web Crawler.
- **Social, Media & Real-Time Blueprints:** Real-Time Chat & Presence (WhatsApp/Slack), News Feed & Social Graph (Twitter/X), Notification Engine, Video Streaming & Transcoding Pipeline (YouTube/Netflix), and Search Engine / Autocomplete (Elasticsearch/Inverted Indexes).
- **High-Throughput & High-Contention Blueprints:** Metrics/Logging Ingestion Pipeline (Datadog/Prometheus), Durable Workflow & Distributed Task Scheduler (Temporal/Airflow), Ride-Hailing & Geospatial Matching (Uber), Payment System & Double-Entry Ledger (Stripe), Flash Sale / Ticket Booking Seat Reservation (Ticketmaster), and Real-Time Ad Bidding (RTB < 100ms).

### Pillar 15: Real-Time Media, Edge Computing & Client-Side Architecture

- **Real-Time Audio/Video & Collaborative Sync:** WebRTC (STUN, TURN, ICE, SFU vs. MCU), adaptive bitrate streaming (HLS, DASH), Operational Transformation (OT), and CRDTs (Conflict-Free Replicated Data Types) for multiplayer collaboration (Figma/Google Docs).
- **Edge & Client-Side Performance:** Edge workers (Cloudflare Workers/Lambda@Edge), browser rendering pipeline, Core Web Vitals, offline-first sync engines, push notification infrastructure (APNs/FCM), and GraphQL federation.

### Pillar 16: High-Precision Domains (Fintech, Ledgers & Geospatial)

- **Financial & Ledger Engineering:** Double-entry bookkeeping schemas, immutable append-only ledgers, fixed-point decimal math (never using floats for money), multi-currency FX rounding, reconciliation engines, and PCI-DSS tokenization.
- **Geospatial & Time-Series Indexing:** Geohashing, Quadtrees, R-Trees, S2 Geometry (Google) / H3 Hexagonal Grids (Uber), PostGIS, and handling time zones, daylight saving shifts, and leap seconds cleanly.

### Pillar 17: Formal Verification & Deterministic Simulation Testing

- **Formal Specification & Model Checking:** TLA+ (Temporal Logic of Actions), Alloy, state-space explosion, and proving liveness vs. safety invariants (used by AWS S3/DynamoDB).
- **Deterministic Simulation Testing (DST):** Building deterministic runtimes (controlling virtual clocks, simulated packet drops, and disk corruption) to replay complex distributed failures deterministically (used by FoundationDB/TigerBeetle), plus fuzz testing (AFL/libFuzzer) and Jepsen testing.

## Part IV: Technical Leadership & Execution

Scale engineering teams, enforce operational excellence, and drive technical direction.

### Pillar 18: Technical Lead Execution, Influence & Mentorship

- **Technical Decision-Making & Alignment:** Writing crisp RFCs and ADRs that force clear thinking; running structured architecture review sessions; disagree-and-commit mechanics; and translating complex technical debt into business risk so leadership funds it.
- **Estimation, Scoping & Risk Management:** De-risking unknowns first (time-boxed spikes/prototypes), identifying critical paths, milestone slicing (delivering end-to-end thin slices early), and managing scope creep.
- **Multiplying the Team:** Conducting high-leverage code reviews (focusing on architecture, edge cases, and maintainability), pair/mob programming on hard problems, delegating technical ownership to grow mid-level engineers, and shielding the team during deep work.

### Pillar 19: Engineering Process, Release Engineering & Operational Readiness

- **Branching, Versioning & Release Mechanics:** Trunk-Based Development vs. GitFlow, Semantic Versioning (SemVer), feature flags/toggles (kill switches, percentage rollouts, lifecycle cleanup), dark launches, and canary analysis with automated rollback.
- **Production Readiness Reviews (PRRs):** Checklists before launching critical services—capacity sign-off, runbooks, on-call rotation setup, alert tuning (eliminating alert fatigue), backup/restore drills, and dependency failure testing (GameDays).
- **Configuration & Secrets Lifecycle:** Twelve-Factor App principles, dynamic vs. build-time configuration, safe config rollouts, and zero-downtime certificate/credential rotation.

### Pillar 20: Developer Experience (DevEx) & Internal Developer Platforms (IDPs)

- **Platform Engineering:** Internal Developer Platforms (Backstage), self-service golden paths, ephemeral preview environments per pull request, and standardized service templates.
- **Build & CI/CD Speed Engineering:** Remote build caching (Bazel/Nx/Turborepo), hermetic builds, test parallelization, dependency graph pruning, and sub-10-minute deployment pipelines.
- **Developer Productivity Metrics:** DORA metrics (Deployment Frequency, Lead Time, MTTR, Change Failure Rate) vs. SPACE framework (measuring cognitive load and flow state without toxic vanity metrics).

### Pillar 21: Offensive Security, Cryptography & Threat Modeling

- **Identity, Access & AppSec:** OAuth 2.0 flows, OpenID Connect (OIDC), JWT anatomy and vulnerabilities, RBAC vs. ABAC, OWASP Top 10 (SQLi, XSS, CSRF, SSRF, broken object-level auth), and Zero-Trust Network Access (ZTNA).
- **Applied Cryptography:** Symmetric (AES-GCM) vs. asymmetric (RSA, Elliptic Curve/Ed25519) encryption, cryptographic hashing (SHA-256, Argon2/bcrypt for passwords), HMAC, digital signatures, KMS envelope encryption, and Hardware Security Modules (HSMs).
- **Threat Modeling & Supply Chain Security:** STRIDE threat modeling, defense-in-depth, Software Bill of Materials (SBOM), container image signing (Cosign), dependency vulnerability scanning, and automated secret scanning.

### Pillar 22: Human-Computer Interaction (HCI), Accessibility & API Ergonomics

- **Developer Ergonomics & SDK Design:** Designing intuitive SDKs, clear error codes/messages, predictable defaults, idempotent APIs, comprehensive documentation (Diátaxis framework: tutorials, how-to guides, reference, explanation), and API versioning/deprecation policies.
- **Accessibility & Inclusive Design:** WCAG standards, screen reader semantics, keyboard navigation, localization/internationalization (i18n, RTL layouts, Unicode normalization), and low-bandwidth/offline resilience.

## Part V: Cloud, Solution Architecture & Technical Architect Mastery

Bridge deep technical blueprints with cloud infrastructure, legacy integration, governance, and business strategy.

### Pillar 23: Cloud Infrastructure, Containers & Kubernetes

- **Containers & Linux Namespaces:** cgroups, namespaces (pid, net, mnt, uts, ipc), UnionFS/OverlayFS, multi-stage Docker builds, and container security (rootless, distroless).
- **Kubernetes Internals:** Control plane (kube-apiserver, etcd, kube-scheduler, kube-controller-manager), worker nodes (kubelet, kube-proxy, containerd), CNI plugins (Cilium/Calico), CSI storage, Ingress/Gateway API, HPA/VPA/KEDA autoscaling, Pod Disruption Budgets, and GitOps (ArgoCD/Flux).
- **Cloud Networking & Multi-Account Governance (AWS / Azure):** Multi-account landing zones, SCPs/Azure Policies, VPC/VNet CIDR planning, Transit Gateway/Virtual WAN, PrivateLink/Private Endpoints, Direct Connect/ExpressRoute, Infrastructure as Code (modular Terraform state, drift detection, policy-as-code), and OpenTelemetry observability.

### Pillar 24: Technical Architect Discipline (Quality Attributes, C4 & ATAM)

- **Architectural Modeling & Notation:** The C4 Model (Context, Containers, Components, Code), UML sequence/state/deployment diagrams, ArchiMate, and living architecture documentation (Docs-as-Code, Structurizr).
- **Non-Functional Requirements (NFRs) & "-ilities" Engineering:** Quantifying and engineering for Availability, Reliability, Durability, Maintainability, Extensibility, Scalability, Testability, Portability, and Auditability—and resolving trade-offs when two "-ilities" collide.
- **Architecture Evaluation & Standards:** ATAM (Architecture Tradeoff Analysis Method), identifying sensitivity points and architectural risks upfront, building enterprise reference architectures, and managing a Technology Radar (Adopt / Trial / Assess / Hold).

### Pillar 25: Enterprise Integration & Legacy Modernization

- **Enterprise Integration Patterns (EIP):** API gateways vs. service meshes vs. Enterprise Service Buses (ESB), webhooks (signing, retries, replay protection), BFF (Backend-for-Frontend) pattern, and Anti-Corruption Layers (ACL).
- **Legacy Modernization & Migrations:** Strangler Fig pattern, Branch by Abstraction, parallel runs, shadow traffic testing, Change Data Capture (CDC) synchronization, and legacy mainframe/monolith decomposition.

### Pillar 26: Solution Architecture Strategy, Disaster Recovery & FinOps

- **Architectural Trade-Offs:** Modular monolith vs. microservices vs. serverless; buy vs. build; multi-tenancy models (silo, pool, bridge).
- **Business Continuity & Disaster Recovery:** Multi-AZ vs. Multi-Region Active-Passive (Backup & Restore, Pilot Light, Warm Standby) vs. Multi-Region Active-Active, RTO, RPO, and chaos engineering drills.
- **FinOps & Compliance Governance:** Cloud unit economics (cost per transaction/user), compute rightsizing, spot/reserved capacity, network egress optimization, data lifecycle tiering, and regulatory compliance (SOC2, ISO 27001, GDPR, HIPAA, PCI-DSS).

### Pillar 27: Product Sense, Business Acumen & Stakeholder Strategy

- **Product & Business Metrics:** Connecting latency and uptime to business KPIs (conversion rate, churn, Gross Margin, CAC/LTV), ROI calculation for engineering initiatives, and build-vs-buy Total Cost of Ownership (TCO).
- **Technical Discovery & Consulting Skills:** Running discovery workshops with non-technical stakeholders, uncovering hidden NFRs, vendor evaluation scorecards (RFPs), and managing executive expectations.

### Pillar 28: Organizational Topology & Socio-Technical Architecture

- **Team Topologies (Conway's Law):** Stream-aligned teams, platform teams, enabling teams, and complicated-subsystem teams; managing cognitive load and minimizing cross-team handoffs.
- **Enterprise Technical Governance:** Architecture Review Boards (that enable rather than bottleneck), InnerSource practices, post-acquisition technical due diligence, and sunsetting legacy systems gracefully.

## Part VI: Production AI Engineering & MLOps Mastery

Build, evaluate, optimize, govern, and scale production AI systems on top of solid software and cloud architecture.

### Pillar 29: Deep Learning & Transformer Mechanics

- **Foundations:** Tensors, matrix multiplication, dot products, cosine similarity, gradient descent, backpropagation, overfitting/regularization, and precision/recall/F1 metrics.
- **Transformer Internals:** Tokenization (BPE, WordPiece), dense embeddings, positional encodings (RoPE), multi-head self-attention, Mixture of Experts (MoE), KV-cache memory math, and context length scaling.
- **Model Adaptation:** Pre-training vs. Supervised Fine-Tuning (SFT), RLHF, DPO, LoRA / QLoRA parameter-efficient fine-tuning, and dataset curation.

### Pillar 30: Retrieval-Augmented Generation (RAG) & Search Architecture

- **Document Ingestion & Chunking:** Layout-aware parsing/OCR (PDFs, tables, code), semantic & recursive chunking, metadata enrichment, and asynchronous ingestion queues.
- **Hybrid Search & Vector Databases:** Vector indexing algorithms (HNSW, IVF-Flat, Product Quantization), vector databases (pgvector, Qdrant, Pinecone), hybrid search (dense vector + BM25 sparse keyword search), Reciprocal Rank Fusion (RRF), cross-encoder reranking, and GraphRAG.

### Pillar 31: Agentic Systems, Tool Use & Guardrails

- **Agent Design Patterns:** Function/tool calling schemas, Model Context Protocol (MCP), planning & reflection loops, state machines (LangGraph), short-term vs. long-term episodic memory, multi-agent orchestration, and human-in-the-loop (HITL) approvals.
- **Safety & Guardrails:** Input/output guardrails, prompt injection defenses, PII redaction, constrained decoding (guaranteed JSON schemas), and semantic caching.

### Pillar 32: AI Evaluation, Inference Optimization & MLOps

- **Automated Evaluation (Evals):** Golden evaluation datasets, deterministic assertions, LLM-as-a-Judge, RAG faithfulness/groundedness scoring, and CI/CD regression testing for prompts and models.
- **Inference Serving & GPU Optimization:** GPU hardware basics (VRAM bandwidth, Tensor Cores, NVLink), quantization (FP8, INT8, INT4, AWQ, GPTQ), serving engines (vLLM & PagedAttention, TensorRT-LLM), continuous batching, speculative decoding, TTFT (Time to First Token) vs. ITL (Inter-Token Latency), and multi-model cost routing.

### Pillar 33: Classical ML, Data Governance & AI Privacy

- **Classical ML & Tabular Systems:** Knowing when not to use an LLM—using XGBoost, LightGBM, linear/logistic regression, or recommendation systems (collaborative filtering, two-tower retrieval models); feature stores (Feast) and data drift detection.
- **Privacy & AI Governance:** Differential privacy, data anonymization/tokenization, GDPR "right to be forgotten" in databases and vector stores, EU AI Act / ISO 42001 compliance, and data lineage tracking.

### Pillar 34: Sovereign AI, Edge AI & AI-Native Engineering Workflows

- **Multimodal, Edge & Sovereign AI:** Vision-Language Models (VLMs), real-time voice agents (WebRTC + ASR/TTS sub-500ms latency), on-device Small Language Models (llama.cpp, ONNX, WebGPU, CoreML), and air-gapped/sovereign LLM deployments for regulated industries.
- **AI-Native Software Development:** Context engineering for coding agents, automated test generation, AI-assisted legacy codebase mapping, automated PR review pipelines, and preventing subtle AI-generated architectural or security flaws.

## Quick-reference role mapping

| Target Role | Core Pillars to Prioritize |
|---|---|
| Strong Software Engineer | Pillars 1, 2, 3, 4, 5, 6, 7, 8 |
| Database Specialist (Internals / DBA / Data) | Pillars 7, 8, 9, 10, 11 |
| System Design Specialist | Pillars 12, 13, 14, 15, 16, 17 |
| Technical Lead | Pillars 18, 19, 20, 21, 22 |
| Solution & Technical Architect | Pillars 23, 24, 25, 26, 27, 28 |
| AI & MLOps Engineer | Pillars 29, 30, 31, 32, 33, 34 |
