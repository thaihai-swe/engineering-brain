---
status: learning
tags: [roadmaps, master-curriculum, career]
updated: 2026-12
---

# Five-Stage Engineering Career Roadmap

A five-stage "T-shaped" progression from software engineering fundamentals → technical leadership → distributed systems and system design → cloud and solution architecture → production AI engineering. Each stage pairs first-principles theory with an Adrian Cantrill-style capstone build.

The detailed deep-curriculum topics and the earlier stage outlines have been merged here into one progression. For the full pillar reference, see the [34-Pillar Master Curriculum](01-34-pillar-curriculum.md); for the step-by-step study method, see the [7-Step Mastery Pipeline](02-mastery-pipeline.md).

## Roadmap at a glance

| Stage | Target Role Level | Primary Focus | Key Deliverable |
|---|---|---|---|
| 1. Fundamentals | Junior / Mid SWE | Python/Go, Linux, Networking, SQL, Docker | Tested, containerized REST API |
| 2. Tech Lead | Senior SWE / Tech Lead | Clean Architecture, CI/CD, Observability, ADRs | Observed, secure app + Architecture Decision Records |
| 3. System Design | Staff / Systems Eng | Caching, Sharding, Kafka/Queues, Load Testing | Event-driven, load-tested distributed system |
| 4. Solution Arch | Solutions Architect | AWS/Azure, VPCs, Terraform, High Availability, FinOps | Multi-AZ cloud deployment built 100% in Terraform |
| 5. AI Engineering | AI / Platform Eng | Transformers, RAG, pgvector, Agents, Evals | Production RAG/Agent service with automated evals |

## Stage 1: Deep Computer Science & Software Engineering Fundamentals (Months 1–4)

**Goal:** Write clean, production-grade backend code and understand how code executes on hardware, across networks, and on disk before relying on frameworks or cloud abstractions.

### Core topics to master

- **Programming & CS basics:** Choose Python (best for transitioning smoothly into AI later) or Go (best for cloud/distributed systems). Master data structures, algorithms, memory, and concurrency.
- **Computer architecture & operating systems internals:**
  - **Memory management:** Stack vs. heap, pointers/references, garbage collection algorithms (mark-and-sweep, generational GC) vs. manual memory/ownership.
  - **Concurrency & parallelism:** OS processes vs. kernel threads vs. green threads/coroutines, context switching overhead, mutexes, semaphores, deadlocks, race conditions, and async I/O event loops (epoll/kqueue).
  - **Linux & POSIX internals:** File descriptors, inodes, virtual memory/paging, systemd, signals, process tracing (strace, tcpdump, htop), and shell scripting.
- **Data structures, algorithms & complexity:**
  - **Core structures:** Dynamic arrays, linked lists, hash tables (collision resolution, load factors), binary search trees, balanced trees (AVL, Red-Black), B-Trees/B+ Trees, heaps, tries, and graphs.
  - **Algorithmic thinking:** Big-O time/space trade-offs, recursion, dynamic programming, graph traversal (BFS/DFS, Dijkstra), and sorting internals.
- **Network engineering (from Layer 1 to Layer 7):**
  - **Transport & Internet layers:** IPv4/IPv6 subnetting, CIDR, ARP, ICMP, BGP/routing fundamentals, NAT, TCP 3-way handshake, TCP flow control, congestion control, and UDP vs. QUIC.
  - **Application & security protocols:** DNS resolution hierarchy, HTTP/1.1 vs. HTTP/2 vs. HTTP/3, TLS 1.3 handshake, X.509 certificates, mTLS, and WebSockets/gRPC (Protobufs).
- **Relational databases:** PostgreSQL, SQL queries, indexing (B-trees), ACID transactions, and connection pooling.
- **Database internals (storage & query execution):**
  - **Storage engines:** B-Tree vs. LSM-Tree (Log-Structured Merge-Tree) storage engines, Write-Ahead Logging (WAL), pages, and buffer pools.
  - **Concurrency & transactions:** ACID guarantees, isolation levels (Read Uncommitted, Read Committed, Repeatable Read, Serializable), MVCC (Multi-Version Concurrency Control), and pessimistic vs. optimistic locking.
  - **Query optimization:** Reading EXPLAIN ANALYZE execution plans, composite indexes, covering indexes, index selectivity, and connection pooling (PgBouncer).
- **Software craftsmanship & testing:**
  - **Clean code & paradigms:** Object-Oriented vs. Functional programming principles, SOLID, composition over inheritance, and refactoring legacy code.
  - **Testing pyramid:** Unit tests, integration tests (Testcontainers), contract testing, mocking vs. faking, and Test-Driven Development (TDD).
- **Version control & containers:** Git workflows, Dockerfiles, and Docker Compose.

### Cantrill-style capstone project

Build a production-ready REST API (e.g., an expense tracker or booking engine) in Python/FastAPI or Go, backed by PostgreSQL with proper indexes, containerized with Docker, and automated with unit/integration tests.

## Stage 2: Senior Engineering & Technical Leadership (Months 5–7)

**Goal:** Move beyond "making code work" to making systems reliable, maintainable, secure, and scalable for a team, while mastering codebase longevity, operational excellence, security, and team alignment.

### Core topics to master

- **Application architecture & domain modeling:**
  - **Architectural styles:** Layered architecture, Hexagonal (Ports & Adapters), Clean Architecture, and Event-Driven Architecture; SOLID principles, dependency injection, and modular monoliths vs. microservices.
  - **Domain-Driven Design (DDD):** Bounded contexts, ubiquitous language, aggregates, entities, value objects, and domain events—essential for knowing where to split services.
  - **API lifecycle & contracts:** Backward/forward compatibility, API versioning, idempotency keys, pagination (cursor vs. offset), and OpenAPI/Swagger specifications.
- **Security engineering (AppSec & CloudSec):**
  - **Identity & access:** OAuth 2.0 flows, OpenID Connect (OIDC), JWT anatomy and vulnerabilities, RBAC vs. ABAC, and Zero-Trust principles.
  - **Application hardening:** OWASP Top 10 (SQLi, XSS, CSRF, SSRF, broken object-level auth), encryption at rest vs. in transit, KMS, secrets management, and secret rotation.
- **Production operations & SRE principles:**
  - **Observability triad:** Structured JSON logging, RED/USE metrics (Prometheus/Grafana), distributed tracing across service boundaries (OpenTelemetry), and correlation IDs.
  - **Reliability engineering:** SLIs, SLOs, SLAs, error budgets, graceful degradation, health checks (liveness vs. readiness probes), and blameless post-mortems.
  - **CI/CD:** GitHub Actions, automated testing pipelines, and release automation.
- **Technical leadership & execution:**
  - **Technical communication:** Writing RFCs (Request for Comments) and ADRs (Architecture Decision Records) that clearly weigh trade-offs for stakeholders.
  - **Execution & delivery:** Breaking down ambiguous epics into vertical slices, estimating risk, managing technical debt systematically, balancing tech debt vs. delivery speed, and mentoring junior/mid engineers through high-signal code reviews.

### Cantrill-style capstone project

Take your Stage 1 app, add OAuth2 authentication, set up a full CI/CD pipeline, instrument it with OpenTelemetry traces and Grafana dashboards, and write an ADR documenting why you chose your database and architecture.

## Stage 3: Distributed Systems & Deep System Design (Months 8–10)

**Goal:** Design systems that handle millions of users, survive hardware failures, and scale horizontally when physics, network partitions, and clock drift become primary adversaries.

### Core topics to master

- **Distributed systems theory & failure modes:**
  - **The Fallacies of Distributed Computing:** Partial failures, network partitions, split-brain scenarios, and Byzantine vs. crash-recovery fault models.
  - **Time & ordering:** Physical clocks vs. NTP drift, Logical Clocks (Lamport timestamps), Vector Clocks, and Hybrid Logical Clocks (HLC).
  - **Consistency & consensus:** CAP and PACELC theorems, strong vs. eventual vs. causal consistency, Quorum reads/writes (R + W > N), Two-Phase Commit (2PC), and consensus protocols (Raft / Paxos), plus distributed locks.
- **Data scaling & distributed storage:**
  - **Replication:** Single-leader, multi-leader, and leaderless replication; replication lag, read-your-writes consistency, and conflict resolution (CRDTs, Last-Write-Wins).
  - **Partitioning / sharding:** Hash-based vs. range-based sharding, consistent hashing (virtual nodes), hot-spot mitigation, and cross-shard queries.
  - **Distributed caching:** Cache-aside, read-through, write-through, write-behind, cache stampede/thundering herd mitigation, and eviction policies (LRU, LFU, TinyLFU); Redis caching strategies (cache-aside, write-through).
- **Asynchronous & event-driven systems:**
  - **Messaging internals:** Log-based brokers (Apache Kafka partitions, consumer groups, offsets) vs. traditional message queues (RabbitMQ/SQS); message queues and event streaming.
  - **Reliability patterns:** At-least-once vs. at-most-once vs. exactly-once semantics, idempotency, Transactional Outbox pattern, Saga pattern (orchestration vs. choreography), Dead-Letter Queues (DLQs), and eventual consistency.
- **Traffic engineering & resilience:**
  - **Edge & routing:** Anycast DNS, CDNs, L4 vs. L7 load balancing, reverse proxies (Envoy/Nginx), and API Gateways.
  - **Resilience patterns:** Rate limiting algorithms (Token Bucket, Leaky Bucket, Sliding Window), circuit breakers, bulkheads, exponential backoff with jitter, and load shedding.

### Cantrill-style capstone project

Re-architect your app into an event-driven system—add Redis caching, introduce Kafka/RabbitMQ for background jobs (like notifications or billing), and run load tests (using k6 or Locust) to find and fix bottlenecks.

## Stage 4: Cloud & Enterprise Solution Architecture (Months 11–13)

**Goal:** Translate business requirements into secure, resilient, cost-effective cloud infrastructures, while handling business constraints, compliance, governance, and cost.

### Core topics to master

- **Cloud infrastructure & networking mastery (AWS or Azure):**
  - **Multi-Account / Multi-Subscription Landing Zones:** Organizational governance, SCPs (Service Control Policies), centralized logging, and IAM permission boundaries; IAM least-privilege.
  - **Hybrid & Enterprise Networking:** VPC/VNet design, subnets, peering, Transit Gateway / Virtual WAN, PrivateLink / Private Endpoints, VPN vs. Direct Connect / ExpressRoute, and hybrid DNS forwarding.
  - **Infrastructure as Code (IaC):** Terraform for Infrastructure as Code, modular Terraform state management, drift detection, policy-as-code (OPA / Checkov), and immutable infrastructure.
- **Compute orchestration & platform engineering:**
  - **Containers & orchestration:** Docker internals, Kubernetes architecture, service meshes, and Helm.
  - **Kubernetes internals:** Control plane (etcd, API server, scheduler, controller manager), kubelet, CNI networking, ingress controllers, HPA/KEDA autoscaling, and GitOps (ArgoCD).
  - **Compute trade-offs:** Bare metal vs. VMs vs. containers (ECS/EKS) vs. Serverless (Lambda/Fargate) across cold starts, throughput, and operational overhead.
- **Enterprise architecture & business alignment:**
  - **Migration & modernization:** Strangler Fig pattern, Change Data Capture (CDC with Debezium), zero-downtime database migrations, and legacy mainframe/monolith decomposition.
  - **Business continuity:** Backup strategies, Active-Passive vs. Active-Active multi-region architectures, RTO (Recovery Time Objective), and RPO (Recovery Point Objective), plus disaster recovery drills.
  - **Well-Architected pillars:** Multi-AZ / Multi-Region high availability, disaster recovery (RTO/RPO), compliance, and FinOps (cloud cost optimization).
  - **FinOps & governance:** Unit economics (cost per transaction/user), reserved capacity vs. spot instances, data egress optimization, and regulatory compliance (GDPR, SOC2, HIPAA, PCI-DSS).

### Cantrill-style capstone project

Deploy your entire Stage 3 distributed architecture onto AWS or Azure using 100% Terraform, complete with private subnets, managed databases, auto-scaling, automated backups, and a cost-estimation breakdown.

## Stage 5: Production AI Engineering & MLOps (Months 14–16+)

**Goal:** Combine your backend, distributed systems, and cloud architecture skills to build production AI systems. Modern AI engineering is 20% model science and 80% distributed data pipelines, retrieval systems, evaluation harnesses, and inference optimization.

### Core topics to master

- **Mathematical & deep learning foundations:**
  - **Core math & ML:** Vectors, matrices, dot products, cosine similarity, gradient descent, backpropagation, overfitting/regularization, and precision/recall/F1 metrics.
  - **Neural networks & transformers under the hood:** Study Andrej Karpathy's Zero to Hero; understand how neural networks, embeddings, tokenization, and transformer architectures work under the hood.
  - **Transformer architecture internals:** Tokenization (BPE), dense embeddings, self-attention mechanisms, KV-caching, context windows, and pre-training vs. post-training (SFT, RLHF, DPO).
- **Data pipelines & retrieval engineering (advanced RAG):**
  - **Document ingestion & chunking:** Layout-aware parsing (PDFs, tables, code), semantic chunking, metadata enrichment, asynchronous ingestion queues, and chunking strategies.
  - **Search & vector databases:** Vector indexing algorithms (HNSW, IVF, Product Quantization), vector databases (pgvector, Qdrant, Pinecone), hybrid search (dense vector + BM25 sparse keyword search), Reciprocal Rank Fusion (RRF), and cross-encoder reranking.
- **Agentic systems & production architecture:**
  - **Agent design patterns:** Tool/function calling schemas, Model Context Protocol (MCP), state graphs (LangGraph), short-term vs. long-term episodic memory, and human-in-the-loop (HITL) approvals.
  - **Safety & guardrails:** Input/output guardrails, prompt injection defenses, PII redaction, structured JSON outputs (constrained decoding), semantic caching, and hallucination detection.
- **Evaluation, inference & MLOps:**
  - **Automated evaluation (Evals):** Building golden datasets, deterministic assertions, LLM-as-a-Judge, faithfulness/groundedness metrics, and CI/CD regression testing for prompts and models (e.g., RAGAs).
  - **Inference optimization & deployment:** Quantization (FP16, INT8, AWQ/GGUF), serving engines (vLLM, TensorRT-LLM), continuous batching, TTFT (Time to First Token) vs. throughput optimization, multi-model routing/fallbacks, GPU scaling, and model monitoring.
  - **AI infrastructure & FinOps:** Model routing (small vs. frontier models), token latency and cost optimization, self-hosting open-weights models (vLLM), and cloud AI services (AWS Bedrock / Azure OpenAI).

### Cantrill-style capstone project

Build an enterprise RAG & AI Agent platform deployed on your cloud infrastructure—ingesting documents asynchronously via queues, storing embeddings in PostgreSQL (pgvector), tracing latency/token costs, and evaluating answer accuracy automatically.

## Related

- [34-Pillar Master Curriculum](01-34-pillar-curriculum.md): deep pillar-by-pillar reference.
- [7-Step Mastery Pipeline](02-mastery-pipeline.md): how to study each topic in depth.
- [Phase-by-Phase Topic Catalog](04-topic-catalog.md): concise topic checklist organized by phase.
