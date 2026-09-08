# Base Roadmap
### The End-to-End FAANG Engineering Roadmap for Self-Taught Engineers

```
Continuous Dual-Track: Daily Algorithmic Problem Solving (LeetCode / NeetCode) & Idiomatic Language Mastery
   │
Phase 1: Language Runtime Internals, Memory Topology, & Primitive Implementations
   │
Phase 2: CS Systems, OS Concurrency, Network Plumbing, & Tooling
   │
Phase 3: Production Storage Engines, Database Systems, & Enterprise API Contracts
   │
Phase 4: Distributed Systems Architecture, SRE Patterns, & Infrastructure
   │
Phase 5: Proof-of-Competence Capstone & Open-Source Engineering Credentials
   │
Phase 6: High-Yield Interview Execution, Referral Sourcing, & Behavioral Mastery
```

### Dual-Track: Continuous Algorithmic Problem Solving (Day 1 to Offer)

Algorithmic pattern recognition requires spatial spaced repetition over months. Do not defer this to later phases; run this concurrently with systems study (e.g., 70% systems, 30% algorithmic problem solving).

  

- **Phase-Aligned Problem Progression:**
    - _Weeks 1–4:_ Two Pointers (collision, fast/slow cycle detection), Sliding Window (expansion and contraction invariants), and Universal Binary Search (bounds, monotonic solution spaces).
    - _Weeks 5–8:_ Monotonic Stacks and Queues (next greater/smaller queries), Hash Table lookups, and Linked List manipulations using sentinel/dummy nodes.
    - _Weeks 9–14:_ Graphs (BFS level-order, DFS cycle detection, Kahn’s topological sort, Disjoint Set Union / Union-Find with path compression and rank heuristics).
    - _Weeks 15–20:_ Dynamic Programming (the 4-step framework: State Variables $\rightarrow$ Choices $\rightarrow$ Base Cases $\rightarrow$ State Transitions across Knapsack, LCS, and interval variants).
- **Core Curated Resource:** NeetCode 150, Grind 75, and `labuladong/fucking-algorithm`.
    
      
    

### Phase 1: Language Runtime Internals, Memory Models, & Software Craftsmanship

Pick **one** primary statically typed language (Go, Java, or C++) to anchor your interviews and implementations. Master its runtime mechanics rather than treating it as abstract syntax.

  

- **Language Runtime Internals:**
    - Garbage collection and memory management: Mark-and-sweep, generational collectors (G1, ZGC), or Go work-stealing scheduler with dynamic goroutine stack management.
    - Concurrency runtime models: OS threads vs. green threads/goroutines, channel mechanics, and synchronization primitives.
- **Hardware Mental Models & Memory Layouts:**
    - Physical memory topology: Contiguous physical layout of dynamic arrays vs. fragmented, pointer-based heap layouts of linked lists.
    - Hardware cache locality: Spatial vs. temporal locality; understanding L1/L2/L3 cache lines and how pointer chasing causes cache misses.
    - Asymptotic analysis: Rigorous definitions for Big-$O$, Big-$\Omega$, and Big-$\Theta$. Space complexity of stack frames in recursion vs. dynamic heap allocations.
- **Primitive Data Structures from Scratch:**
    - Implement dynamic resizing arrays ($O(1)$ amortized geometric resizing).
    - Singly, doubly, and circular linked lists with sentinel nodes.
    - Stacks, circular-buffer queues, and double-ended queues (deques).
    - Hash tables: Custom hash functions, dynamic resizing thresholds based on load factors, and collision resolution (chaining vs. open addressing).
    - Binary search trees, balanced tree concepts (AVL/Red-Black), and binary min/max heaps (sift-up, sift-down heapify logic).
- **OOP & Software Craftsmanship:**
    - Practical application of SOLID principles.
    - Gang of Four patterns: Factory Method, Strategy, Decorator, Observer, Adapter, and Builder.
    - Unit testing: Test-Driven Development (TDD) cycles, dependency injection, and mocking frameworks.
        
          
        

**Curated Resources:**

  

- Language Internals: _The Go Programming Language_ (Alan Donovan & Brian Kernighan) or _Effective Java_ (Joshua Bloch).
- DSA & Memory: `krahets/hello-algo`, `jwasham/coding-interview-university`.
- Design Patterns: _Refactoring.Guru_, _Clean Code_ & _Clean Architecture_ (Robert C. Martin).
    
      
    

### Phase 2: CS Internals, Linux Environments, & Tooling Plumbing

Bridge your chosen language with operating system fundamentals, network mechanics, and low-level tools.

  

- **Operating Systems & Concurrency:**
    - Processes vs. threads: Virtual address spaces, Process Control Blocks (PCB), Thread Control Blocks (TCB), and context-switch overhead.
    - Synchronization: Mutexes, condition variables, semaphores, spinlocks, and atomic Compare-And-Swap (CAS) operations.
    - Concurrency pitfalls: Race conditions, starvation, and the 4 Coffman deadlock conditions.
    - Memory management: Virtual-to-physical address translation, Page Tables, Translation Lookaside Buffers (TLB), page faults, and page replacement policies.
- **Computer Networking & Protocols:**
    - Transport Layer: TCP 3-way handshake (`SYN` $\rightarrow$ `SYN-ACK` $\rightarrow$ `ACK`), 4-way termination, `TIME_WAIT` socket states, flow control (sliding window), and congestion control algorithms.
    - Application Layer: DNS resolution life-cycle, HTTP/1.1 (head-of-line blocking) vs. HTTP/2 (binary framing, multiplexed streams) vs. HTTP/3 (QUIC over UDP).
    - Security & Real-Time: TLS 1.3 handshake mechanics, WebSockets vs. Long-Polling for bidirectional streams.
- **Linux Systems & Shell Tooling:**
    - The Linux `/proc` filesystem, file descriptors, `stdin`/`stdout`/`stderr`, pipes, and redirection.
    - Systems diagnostics & process introspection: `htop`, `vmstat`, `iostat`, `netstat`/`ss`, `lsof`, and `strace`.
- **Git Internals & Plumbing:**
    - Directed Acyclic Graph (DAG) model: Blobs, Trees, Commits, and Annotated Tags stored as SHA-hashed objects.
    - Branch management, detached HEAD states, interactive rebasing (`git rebase -i`), squashing, cherry-picking, and disaster recovery via `git reflog`.
        
          
        

**Curated Resources:**

  

- Operating Systems: _Operating Systems: Three Easy Pieces (OSTEP)_.
- Networking: _Computer Networking: A Top-Down Approach_.
- Quick Reference: `CyC2018/CS-Notes`, `huihut/interview`.
- Git Mechanics: _Pro Git_ (Scott Chacon & Ben Straub–specifically Chapter 10: _Git Internals_).
    
      
    

### Phase 3: Production Database Systems, Storage Engines, & API Contracts

Master how data is laid out on physical disk, queried under high concurrency, and communicated across services.

  

- **Storage Engines & Physical Layout:**
    - B+ Trees: High fan-out, shallow depth, sequential leaf linked lists, and read-heavy workloads.
    - Log-Structured Merge (LSM) Trees & SSTables: Write-Ahead Logging (WAL), immutable memtables, sequential disk writes, and compaction processes.
- **Relational Modeling & Query Optimization:**
    - Normalization (1NF to BCNF) vs. pragmatic denormalization for low-latency reads.
    - Indexing strategies: Clustered vs. secondary non-clustered indexes, covering indexes, partial indexes, and the Leftmost Prefix Rule for composite indexes.
    - Execution plan analysis: Interpreting `EXPLAIN (ANALYZE, BUFFERS)` output to eliminate sequential scans and evaluate join algorithms (Hash, Nested Loop, Merge).
    - Primary keys: Auto-increment vs. UUIDv4 (random write fragmentation) vs. UUIDv7 / ULID (time-ordered, index-friendly).
- **Transactions & Concurrency:**
    - ACID properties and Write-Ahead Logging (WAL) for durability and crash recovery.
    - Isolation levels: Read Uncommitted, Read Committed, Repeatable Read, and Serializable.
    - Concurrency anomalies: Dirty reads, non-repeatable reads, phantom reads, and write skew.
    - Concurrency control mechanisms: Multi-Version Concurrency Control (MVCC), Pessimistic locking (`SELECT FOR UPDATE`), and Optimistic Concurrency Control (OCC).
- **NoSQL Database Architecture:**
    - Key-Value (Redis): Threading model, in-memory data structures (Strings, Hashes, Sorted Sets), and eviction policies.
    - Wide-Column (Cassandra/ScyllaDB): Partition key vs. clustering key design and read/write paths.
    - Document (MongoDB): Embedding vs. referencing patterns and document-level locking.
- **Modern API Contracts & Network Plumbing:**
    - gRPC & Protocol Buffers: Schema definition (.proto), code generation, unary vs. bidirectional streaming RPCs, and gRPC status code mapping.
    - API Resiliency: Idempotency keys, safe retries, distributed deduplication, and HMAC-signed webhook delivery pipelines.
        
          
        

**Curated Resources:**

  

- Storage Internals: _Database Internals_ (Alex Petrov), _High Performance MySQL_ (Silvia Botros & Jeremy Tinley).
- Video Course: CMU 15-445/645 _Intro to Database Systems_ (Andy Pavlo).
- Core Theory: _Designing Data-Intensive Applications (DDIA)_ (Chapters 2, 3, and 7).
- API Protocols: _gRPC: Up and Running_ (Kasun Indrasiri).
    
      
    

### Phase 4: Distributed Systems, Low-Level Design (LLD), & Infrastructure

Learn how to design scalable architectures under load, pass machine-coding interviews, and deploy to modern environments.

  

- **Low-Level Design (LLD / Machine Coding):**
    - Structuring clean OOP schemas, class diagrams, interfaces, and state machines under time constraints.
    - Thread-safety inside LLD code: Protecting shared states, minimizing critical sections, and preventing deadlocks.
    - High-frequency drills: In-Memory Key-Value Store with TTL and Eviction, Distributed/Local Rate Limiter, Multi-level Parking Lot, Movie Ticket / Concurrent Seat Booking Engine, Elevator Controller System.
- **Distributed Systems Foundations:**
    - CAP Theorem and PACELC Theorem.
    - Consistent Hashing with virtual nodes for minimal re-sharding overhead.
    - Replication topologies: Single-leader, multi-leader, and leaderless quorum models ($R + W > N$).
    - Sharding: Range-based vs. hash-based partitioning.
    - Distributed transactions: Two-Phase Commit (2PC) vs. the Saga Pattern (orchestration vs. choreography).
- **High-Level Design (HLD) Interview Framework:**
    - 4-Step Routine: Scope & SLAs $\rightarrow$ Capacity Estimation (QPS, Bandwidth, Disk) $\rightarrow$ High-Level Diagram $\rightarrow$ Bottleneck Deep Dive.
    - Core Systems: URL Shortener, Distributed Rate Limiter, Social Media News Feed (Push vs. Pull Fan-out), Distributed Message Queue, and Global In-Memory Cache.
- **Messaging & DevOps Infrastructure:**
    - Queueing vs. Log Streaming: RabbitMQ (push, message ack, routing) vs. Apache Kafka (pull, partitions, consumer groups, offset retention).
    - Delivery semantics: At-most-once, at-least-once, and exactly-once processing (via consumer idempotency).
    - Containerization & K8s: Docker internals (namespaces, cgroups, copy-on-write layers), Kubernetes core objects (Pods, Deployments, Services, Ingress).
    - Deployment patterns: Rolling updates, Blue-Green deployments, and Canary releases.
- **SRE, Observability, & AI System Extensions:**
    - Three Pillars: Structured logging, Prometheus metrics (counters, gauges, histograms for p50/p95/p99 latencies), and distributed tracing (OpenTelemetry, W3C Trace Context).
    - Cascading failure defenses: Circuit breakers, exponential backoff with full jitter, bulkheads, and dead-letter queues (DLQ).
    - Applied AI Design: Retrieval-Augmented Generation (RAG), vector embeddings, vector databases (Pinecone, Qdrant), and Approximate Nearest Neighbor (ANN) search via HNSW graphs.
        
          
        

**Curated Resources:**

  

- Distributed Systems: _Designing Data-Intensive Applications (DDIA)_.
- System Design Interview: _System Design Interview–An Insider's Guide (Vols. 1 & 2)_ (Alex Xu), `donnemartin/system-design-primer`.
- Machine Coding: `ashishps1/awesome-low-level-design`.
- SRE Architecture: _Site Reliability Engineering_ (`sre.google/books`).
    
      
    

### Phase 5: Proof-of-Competence Portfolio & Open Source Credentials

Self-taught applicants cannot rely on university pedigree to pass the initial resume screen. You must replace generic demo apps with non-trivial engineering artifacts.

  

- **The Capstone Architecture (Build 1 Production-Grade System):**
    - _Option A: Distributed Consensus Engine:_ Implement a replicated, distributed key-value store using the Raft consensus algorithm from scratch (leader election, log replication, heartbeat mechanism, snapshotting).
    - _Option B: High-Throughput Telemetry Aggregator:_ Build a Go/Java engine processing 50,000+ simulated events per second using internal ring buffers, Write-Ahead Logging (WAL), memory compaction, and custom Prometheus metrics exporting.
    - _Option C: Custom LSM-Tree Embedded Storage Engine:_ Write a disk-backed key-value engine with memtables, SSTables, Bloom filters, and background compaction threads.
    - _Engineering Standards:_ Complete test suites (>85% coverage), benchmark reports (`pprof` flame graphs or JMH benchmarks), automated CI/CD GitHub Actions pipelines, and structured architectural documentation.
- **Strategic Open-Source Contributions:**
    - Target repositories: Established CNCF tools, databases, or developer libraries (e.g., Kubernetes ecosystem tools, Prometheus exporters, Go/Java ORMs, LangChain/LlamaIndex core).
    - Contribution roadmap: Begin with reproduction test cases $\rightarrow$ Documentation clarifications $\rightarrow$ Bug fixes in open issues $\rightarrow$ Performance optimization PRs.
    - Resume Value: Listing merged PRs into established codebases demonstrates code-review competence and production-grade software collaboration to hiring managers.
        
          
        

### Phase 6: Strategic Referral Sourcing & Interview Execution

Transition from technical preparation to direct pipeline generation and final interview rounds.

  

- **Strategic Sourcing & Referral Engine:**
    - Ditch the cold career portal applications. For every job opening, target 3 to 5 internal referrals.
    - Open-Source Networking: Message maintainers and engineers whose PRs you have interacted with or reviewed.
    - Targeted Engineering Outreach: Send short, concrete notes on LinkedIn/X to Engineering Managers and Staff+ ICs. Reference specific technical challenges their team works on (e.g., their engineering blog posts, specific database migrations, or latency challenges).
- **Live Interview Execution:**
    - The 6-Step Live Coding Routine: Clarify inputs and edge cases $\rightarrow$ State brute force $\rightarrow$ Propose optimal pattern with asymptotic bounds $\rightarrow$ Dry run sample test case $\rightarrow$ Code clean, modular production-level syntax $\rightarrow$ Trace edge cases aloud.
    - Behavioral Delivery (STAR Method): Prepare 6–8 distinct stories covering production outages, technical disagreements, cross-team blockers, and technical debt trade-offs. Emphasize ownership, measurable results, and operational trade-offs.
        
          
        

**Curated Resources:**

  

- Soft Skills & Interview Playbook: `yangshun/tech-interview-handbook`.
- Mock Interviews: Pramp, Interviewing.io.