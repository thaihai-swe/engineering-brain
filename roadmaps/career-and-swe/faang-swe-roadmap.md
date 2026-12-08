---
status: learning
tags: [roadmaps, career-and-swe]
updated: 2026-12
---

# FAANG SWE Roadmap — Complete Unified Master Edition
### The End-to-End Engineering Roadmap for Self-Taught Engineers

**Edition:** Systems, software craft, low-level design, distributed architecture, production SRE.  
**Merged and synthesized from:** Base Roadmap, SWE Roadmap (`another-roadmap.md` / `swe-rodmap.md`), FAANG SWE Roadmap Consolidated, and FAANG SWE Roadmap Unified Edition.  
**Out of this edition:** Pillar **C** (DSA / LeetCode / NeetCode / Grind 75 / Striver's / family calendars). Memory structures you implement under Pillar **H** are memory and runtime labs, not a puzzle syllabus.  
**Language:** Pick **one** primary statically typed language — **Go, Java, or C++** — and stay with it for all interviews and systems implementations. Use C only for labs that explicitly require it.  
**Pace:** Unset. Checkpoints are binary — fail means stay.  
**Philosophy:** Self-taught applicants cannot rely on university pedigree to pass the initial resume screen. You must replace generic demo apps with non-trivial engineering artifacts you can draw, implement from memory, and defend under live scrutiny.

```
Phase 1  Language runtime, memory topology, primitives & craft      [Pillars: A B H I E D Q]
   │
Phase 2  OS, concurrency, network, tooling, crypto & web platform   [Pillars: J K L V W]
   │
Phase 3  Storage engines, databases, API contracts & security        [Pillars: M N R]
   │
Phase 4  Architecture, HLD, distributed systems, cloud & SRE         [Pillars: F G O S P]
   │
Phase 5  Production capstone & open-source credentials               [Pillar:  T]
   │
Phase 6  Interview execution, referrals & behavioral mastery         [Pillar:  U]
```

---

## How to Use This Roadmap

1. **Placement check** — Can you draw the invariant, name it, and implement the artifact from memory? If yes, skip directly to the checkpoint.
2. **Draw / trace before code** — Nail the last decision, invariant, and one counterexample on paper first.
3. **Build the named artifact from memory** — No tab-completing through a tutorial repo.
4. **Use it in a small system** — Every artifact should serve a later pillar or the production capstone.
5. **Checkpoint** — Spoken + written + running. Checkpoints are binary: fail means stay.

> **Working rule:** Draw first → implement from memory → speak the invariant → keep the test that fails if you delete the critical branch. Then move.

---

## End-to-End Phase Map

| Stage   | Pillars       | What It Produces                                                      |
|---------|---------------|-----------------------------------------------------------------------|
| Phase 1 | A B H I E D Q | Language runtime, math, memory, architecture, OOP/LLD, patterns, testing |
| Phase 2 | J K L V W     | OS, networking, tooling plumbing, cryptography essentials, web platform |
| Phase 3 | M N R         | Storage engines, databases, API contracts, application security       |
| Phase 4 | F G O S P     | Architecture, HLD, distributed systems, cloud, infra/SRE              |
| Phase 5 | T             | Production capstone + open-source credentials                         |
| Phase 6 | U             | Live interview execution, referrals, behavioral mastery               |

**Suggested pillar order:**  
A → B → Q → H → I → E → D → J → L → K → V → W → M → N → R → F → G → O → S → P → T → U

Pillar **C** is omitted on purpose across all phases.

---

# Phase 1 — Runtime, Memory, Primitives & Craft

**Pillars: A B H I E D Q**  
**Focus:** Hardware, virtual address space, memory structures, object-oriented/modular design, testing rigor.

Bridge your chosen language with hardware mental models, primitive implementations, and software craftsmanship before touching the operating system.

---

### A — Language

Pick **one** primary statically typed language and master its runtime mechanics rather than treating it as abstract syntax.

**Surface**
- Syntax, types, values vs references/pointers, equality vs identity.
- Collections and their contracts.
- Errors, I/O, resource lifetime.
- Standard library (`stdlib`): I/O, time, containers, concurrency entry points.
- A clean clone must compile and run without hidden environment rituals.

**Language-specific runtime (master your language only)**
- **Java:** Object header, Thread-Local Allocation Buffers (TLAB), mark-and-sweep + generational collectors (G1, ZGC concepts), virtual threads (Project Loom) vs platform threads, Java Memory Model (JMM) happens-before guarantees.
- **Go:** Work-stealing runtime scheduler, growable / dynamic goroutine stack management, channels as happens-before synchronization, GC tri-color marking (GC coloring cartoon).
- **C++:** Resource Acquisition Is Initialization (RAII), scope lifetimes, move semantics, undefined behavior (UB), `std::atomic` memory model and memory ordering flags.

**Universal runtime models (all languages)**
- **Execution models:** Native machine-code compilation vs bytecode interpretation vs Just-In-Time (JIT) compilation.
- **Memory lifecycle management:** Deterministic manual allocation/deallocation (RAII, scope lifetimes) vs automatic Garbage Collection (mark-sweep, compacting, generational, and reference counting with cycle detection).
- **Thread execution models:** 1:1 kernel threading (OS threads) vs M:N cooperative green threading (user-space scheduling, work-stealing runtimes). Channel mechanics and synchronization primitives.
- **Concurrency semantics:** Memory models, happens-before guarantees, instruction reordering by compilers/CPUs, and atomics.

**Curated Resources:**  
- *Effective Java* (Joshua Bloch) **or**  
- *The Go Programming Language* (Alan Donovan & Brian Kernighan) **or**  
- *C++ Core Guidelines* (Bjarne Stroustrup & Herb Sutter).

**Checkpoint:** Idiomatic repo with tests + wrapper. Contrast your lightweight concurrency primitive (goroutine / virtual thread / green thread) with a raw OS thread.

---

### B — Math + Complexity

Big-O, Big-Ω, Big-Θ as a language for **systems costs** — not a puzzle-set track. Rigorous mathematical definitions applied directly to hardware.

- Recurrences for divide-and-conquer and geometric growth.
- Mathematical induction and loop invariants.
- Hashing and Bloom filter mathematical expectations.
- Stack-frame space costs in deep recursion vs heap dynamic allocations.
- Asymptotic cost applied to hardware latencies: CPU cycles → memory bus traffic → disk I/O → network RTT.
- Graphs as mathematics.

> This is the cost language used throughout Pillars H, I, M, and O.

**Checkpoint:** Costs spoken without hesitation, and without saying "hash is always O(1)."

---

### H — Runtime + Memory

**Address space and physical layout**
- Process Virtual Address Space (VAS): Text segment, data/BSS segments, dynamic heap, execution call stack, and memory-mapped (`mmap`) regions.
- Data representations: Two's complement integer encoding, IEEE-754 floating-point specifications, byte endianness (Big vs Little Endian), struct padding, data boundary alignment, and object/array headers.
- Memory allocators: Bump allocation, free lists, slab allocation, internal vs external fragmentation, and geometric resizing growth factors.
- GC or ownership model for your chosen language.
- Physical layout trade-offs: Cache-friendly contiguous flat layouts (dynamic arrays) vs pointer-chased fragmented layouts (linked lists).

**Implement from scratch (primitive memory labs — not puzzles)**

| Structure | Key Mechanics |
|---|---|
| Dynamic array | $O(1)$ amortized geometric resizing mechanics |
| Linked lists | Singly, doubly, and circular with sentinel/dummy boundary nodes |
| Stacks, Queues, Deques | Circular-buffer bounded queues, double-ended queues (deques) |
| Hash tables | Custom hash functions, dynamic load-factor resize thresholds, collision resolution: separate chaining vs open addressing (linear probing / Robin Hood hashing) |
| BST / Heaps | Binary search tree invariants; what AVL/Red-Black rotations are *for*; array-backed binary min/max heaps (sift-up, sift-down, $O(n)$ heapify logic) |

**Curated Resources:** `krahets/hello-algo`, `jwasham/coding-interview-university` (use strictly as memory/data structure *lab* references, not puzzle tracks).

**Checkpoint:** Hash table + heap + dynamic array implemented from memory. Draw a list-walk cache miss on paper. Recite structural invariants for dynamic-array resizing, hash-table rehashing, and binary-heap balancing.

---

### I — Computer Architecture

- Stack frames and calling conventions.
- Hardware cache hierarchy: L1/L2/L3 caches, ~64-byte cache lines, spatial vs temporal locality, pointer chasing (how it causes cache misses), MESI coherence protocol, and false sharing across processor cores.
- Latency hierarchy: Register < L1 cache < LLC (Last-Level Cache) < DRAM < SSD / NVMe < network RTT.

**Do:** Row-major vs column-major matrix traversal timing experiment; blocked-walk or tiny cache simulator. Draw on paper a CPU cache miss caused by pointer chasing and a false-sharing scenario across two processor cores.

**Checkpoint:** A drawing that correctly predicts a cache miss and a false-share.

---

### Q — Testing Strategy & Craft

- Test pyramid: Unit → Integration → **Contract** → End-to-End (E2E).
- Test-Driven Development (TDD) as a short, tight, disciplined loop.
- Test doubles: Fakes, stubs, mocks, and spies — know precisely when to use each. Mocking frameworks idiomatic to your language.
- Dependency Injection (DI) to isolate clocks, file systems, and network boundaries.
- Property-based testing where the system invariant is mathematically stable.
- **Load, soak, and chaos experiments:** Define the hypothesis and metric here; execute them on the production capstone under Pillar P.

**Checkpoint:** Deleting a critical branch fails a test. One contract test between two modules. CI pipeline green on a clean clone.

---

### E — OOP + Low-Level Design (LLD)

**Principles, Craftsmanship & Refactoring**
- SOLID principles applied to isolate dependencies and minimize coupling — with one deliberate violation of each principle to explain the trade-off.
- GRASP design principles: Information expert, controller, high cohesion, low coupling.
- Dependency injection (DI) patterns.
- UML to interview level: Class diagrams, sequence diagrams, state diagrams / state machines, and interface definitions.
- Named refactorings: Extract method/class, replace conditional with polymorphism, introduce parameter object, move method, replace temp with query, decompose god class. Practice on a tangled ~80-line service.
- *Clean Code* & *Clean Architecture* (Robert C. Martin, selected chapters), *Refactoring.Guru*.

**Machine-coding drills (thread-safe, timed 35–45 minutes)**

Structuring clean OOP schemas, class diagrams, interfaces, and state machines under strict time constraints. Protect shared states, minimize critical sections, and prevent deadlocks in every drill.

1. In-memory key-value store with TTL and eviction (LRU / LFU)
2. Local / distributed token-bucket rate limiter
3. Multi-level parking lot
4. Concurrent seat-reservation / movie-ticket booking engine
5. Elevator controller system
6. Logger with pluggable sinks

**Curated Drill Prompts:** `ashishps1/awesome-low-level-design`.

**Checkpoint:** One drill completed in ~35 minutes — types, invariant, thread-safety, full/empty/conflict tests. One named refactoring applied with tests remaining green.

---

### D — Design Patterns

- **GoF Patterns (Creational, Structural, Behavioral):** Factory Method, Builder, Adapter, Decorator, Proxy, Strategy, Observer, State, Command. Singleton only as an explicit anti-pattern / counterexample.
- **Concurrency patterns:** Thread pool, producer-consumer, future/promise.
- **Resilience patterns:** Retry with full jitter, timeout, circuit breaker, bulkhead, dead-letter queue (DLQ).
- **Enterprise patterns:** Repository, Unit of Work, Data Transfer Object (DTO), transactional outbox, Saga pattern, BFF (Backend for Frontend) / API gateway.

**Checkpoint:** Implement Decorator + State + Circuit Breaker, each accompanied by a clear "do not use when" rationale.

---

### Phase 1 — Binary Checkpoint

- [ ] Draw on paper a CPU cache miss caused by pointer chasing and a false-sharing scenario across two processor cores.
- [ ] Recite structural invariants for dynamic-array resizing, hash-table rehashing, and binary-heap balancing from memory.
- [ ] Complete a 35-minute thread-safe LLD design specification (types + invariant + thread-safety + tests).
- [ ] Deleting a branch in your test suite causes a test to fail. CI is green on a clean clone.

---

# Phase 2 — OS, Network, Tooling, Crypto & Web

**Pillars: J K L V W**  
**Focus:** OS kernels, network stacks, systems introspection, Linux plumbing, cryptography essentials, web platform.

Bridge your chosen language with operating system fundamentals, network mechanics, and low-level tools.

---

### J — Operating Systems & Concurrency

- **Processes vs threads:** Virtual address space isolation, Process Control Blocks (PCB), Thread Control Blocks (TCB), context-switch overhead.
- **Kernel synchronization:** Mutexes, condition variables, counting semaphores, spinlocks, and atomic Compare-And-Swap (CAS) instructions.
- **Concurrency hazards:** Data race conditions, priority inversion, thread starvation, lost wakeups, and the 4 Coffman deadlock conditions (Mutual Exclusion, Hold and Wait, No Preemption, Circular Wait).
- **Memory virtualization:** Virtual-to-physical address translation, multi-level page tables, Translation Lookaside Buffers (TLB), page faults, and page replacement algorithms / policies.
- **Container isolation:** Linux kernel namespaces (PID, NET, MNT, IPC, UTS) and control groups (`cgroups`).

**Labs**
- Mini-shell process manager using `fork`, `exec`, and `wait`.
- Bounded buffer using condition variables with predicate loop guards (guarantees prevention of lost wakeups).
- Label `/proc/self/maps` — inspect and identify each memory segment.

**Resource:** *Operating Systems: Three Easy Pieces (OSTEP)* (Remzi & Andrea Arpaci-Dusseau).

**Checkpoint:** Narrate the full lifecycle of `ls`; name deadlock by all 4 Coffman conditions; demonstrate zero lost wakeups in your bounded buffer.

---

### K — Computer Networking & Protocols

- **Transport layer:** TCP 3-way handshake (`SYN` → `SYN-ACK` → `ACK`), 4-way teardown / termination, `TIME_WAIT` socket state, sliding-window flow control, congestion control algorithms (slow start, congestion avoidance, fast retransmit/recovery).
- **I/O multiplexing models:** Blocking vs non-blocking I/O, event-driven reactive loops (`epoll`, `kqueue`, Java NIO), level-triggered vs edge-triggered notification.
- **Application protocols:** DNS resolution lifecycle; HTTP/1.1 head-of-line blocking vs HTTP/2 binary framing and multiplexed streams vs HTTP/3 / QUIC over UDP.
- **Bidirectional communication:** WebSockets vs HTTP long-polling vs Server-Sent Events (SSE).
- **Proxies & load balancers:** Idle timeouts, keep-alive semantics. TLS sits above TCP — constructions live in Pillar V.

**Labs**
- Framed TCP echo server that respects sequential stream boundaries (1000 messages arrive intact).
- Minimal HTTP/1.1 static file server.

**Resource:** *Computer Networking: A Top-Down Approach* (James Kurose & Keith Ross), selected chapters.

**Checkpoint:** 1000 framed messages intact. Articulate the precise network lifecycle that produces a `TIME_WAIT` socket.

---

### L — Tooling & Git Plumbing

- **POSIX filesystem:** `/proc` virtual filesystem, file descriptors, standard I/O streams (`stdin`, `stdout`, `stderr`), pipes, and file redirection.
- **Diagnostics & process introspection:** `htop` (process states), `vmstat` (memory paging metrics), `iostat` (disk I/O metrics), `ss`/`netstat` (socket inspection), `lsof` (open files), `strace` (system call interception).
- **Debuggers:** `gdb` (C/Go) or `jdb`/`jcmd` (Java) — breakpoints, backtrace, watchpoints.
- **Profilers & Sanitizers:** `perf` / pprof / JFR, CPU flame graphs, memory leak detection, thread contention analysis. Sanitizers: AddressSanitizer (ASan), ThreadSanitizer (TSan), UndefinedBehaviorSanitizer (UBSan).
- **Git Directed Acyclic Graph (DAG) plumbing:** Immutable objects — blobs, trees, commits, and annotated tags stored as SHA-hashed objects; detached HEAD mechanics; interactive rebase (`git rebase -i`); squashing; cherry-picking; disaster recovery via `git reflog`. CI pipelines.

**Resources:**  
- *Pro Git* (Scott Chacon & Ben Straub), specifically Chapter 10: *Git Internals*.  
- MIT *The Missing Semester of Your CS Education*.  
- Quick Reference: `CyC2018/CS-Notes`, `huihut/interview`.

**Checkpoint:** `gdb`/`jdb` backtrace on a crash you deliberately caused; a before/after performance number in a lab note; a lost dangling commit recovered via `git reflog`.

---

### V — Cryptography Essentials

- **Threat model:** Confidentiality, integrity, authenticity. Cryptographically Secure Pseudorandom Number Generators (CSPRNG).
- **Symmetric/asymmetric primitives:** Authenticated Encryption with Associated Data (AEAD / AES-GCM), collision-resistant cryptographic hashes, public-key key exchange (Diffie-Hellman / Elliptic Curve).
- **Critical distinctions:** Password hashing (Argon2, bcrypt + salt) ≠ general message digests; Hash-based Message Authentication Codes (HMAC) ≠ digital signatures.
- **Public Key Infrastructure (PKI):** Certificate chains, Certificate Authorities (CA), Certificate Signing Requests (CSR), hostname verification, revocation.
- **TLS 1.3:** Handshake mechanics; what is encrypted, what is authenticated, what Server Name Indication (SNI) leaks.
- **Cryptographic footguns:** Roll-your-own crypto, Electronic Codebook (ECB) mode, unauthenticated ciphertext, JWT `alg=none`, missing hostname verification.

**Resources:** Dan Boneh *Cryptography I* (selected lectures); Jean-Philippe Aumasson *Serious Cryptography* (selected chapters).

**Checkpoint:** 90-second contrast of AEAD vs hash vs MAC vs signature vs TLS. Hostname verification named and explained.

---

### W — Web Platform

- **Browser navigation pipeline:** URL resolution → DNS → TCP/TLS → HTTP request/response → DOM/CSSOM tree construction → Layout → Paint → Composite.
- **Browser security models:** Same-Origin Policy (SOP); Cross-Origin Resource Sharing (CORS) as a **browser** enforcement fence (not a server fence); Cross-Site Scripting (XSS); Cross-Site Request Forgery (CSRF); open redirect vulnerabilities.
- **State & storage:** HTTP cookies (`HttpOnly`, `Secure`, `SameSite`), LocalStorage, SessionStorage, IndexedDB.
- **HTTP cache:** `Cache-Control`, `ETag`, `Vary`.
- **JavaScript event loop:** Macro tasks vs micro tasks.

**Checkpoint:** SOP vs CORS vs CSRF defined in three distinct, non-overlapping sentences.

---

### Phase 2 — Binary Checkpoint

- [ ] Articulate the precise network lifecycle that causes `TIME_WAIT`.
- [ ] Define SOP vs CORS vs CSRF in three non-colliding statements.
- [ ] Inspect an intentionally hung/crashed process with a debugger and trace the call stack.
- [ ] Recover a lost dangling commit using `git reflog`.

---

# Phase 3 — Storage Engines, Contracts & Security

**Pillars: M N R**  
**Focus:** Physical disk layout, relational theory, ACID transactions, distributed API contracts, OWASP.

Master how data is laid out on physical disk, queried under high concurrency, and communicated across services.

---

### M — Storage + Databases

**Physical storage engines**
- **B+ Trees:** High fan-out, shallow search depth, sequential linked leaf pages — optimal for read-heavy disk I/O.
- **LSM Trees:** Write-Ahead Logging (WAL) for durability, mutable memtables, sequential append-only SSTables on disk, Bloom filters to cut read amplification, tombstones, background multi-level compaction.

**Relational schema & query optimization**
- Normalization 1NF through BCNF vs pragmatic denormalization for low-latency reads.
- Index types: Clustered vs secondary non-clustered, covering indexes, partial indexes, leftmost-prefix rule for composite indexes.
- Execution plans: Interpreting `EXPLAIN (ANALYZE, BUFFERS)` output to eliminate sequential / full-table scans; hash vs nested-loop vs merge joins.
- Primary key selection: Sequential auto-incrementing integers vs random UUIDv4 (B-Tree page fragmentation and random I/O) vs time-ordered UUIDv7 / ULID (index-friendly).

**Transactions & concurrency control**
- ACID properties + WAL crash recovery for durability.
- Isolation levels: Read Uncommitted → Read Committed → Repeatable Read → Serializable (ANSI SQL).
- Concurrency anomalies: Dirty reads, non-repeatable reads, phantom reads, write skew.
- Mechanisms: Multi-Version Concurrency Control (MVCC), pessimistic row locking (`SELECT FOR UPDATE`), Optimistic Concurrency Control (OCC) with version vectors.

**NoSQL database models**
- **Key-Value (Redis):** Single-threaded event loop / threading model, primitive collections (Strings, Hashes, Sorted Sets), eviction policies (LRU / LFU), snapshot / AOF (append-only file) persistence.
- **Wide-Column (Cassandra / ScyllaDB):** Partition key (data placement) vs clustering key (on-disk sort order); read/write paths.
- **Document (MongoDB):** Embed vs reference trade-offs; document-level atomicity / locking.

**Do:** Crash the database mid-write and prove WAL replay; produce each isolation anomaly deliberately; prove an index change with `EXPLAIN`; implement a Redis-backed rate limiter.

**Resources:**  
- *Database Internals* (Alex Petrov).  
- CMU 15-445/645 *Intro to Database Systems* (Andy Pavlo).  
- *Designing Data-Intensive Applications (DDIA)* chapters 2, 3, 7 (Martin Kleppmann).  
- *High Performance MySQL* (Silvia Botros & Jeremy Tinley).

**Checkpoint:** Only committed data survives a crash + WAL replay. Articulate when LSM beats B+Tree and why.

---

### N — Modern API Contracts & Network Plumbing

- **REST:** Resource-oriented design, standard HTTP status / response codes, structured errors, keyset/cursor pagination patterns.
- **Reliability:** Distributed idempotency keys, safe retry semantics, deduplication tables, conditional requests (`ETag` / `If-Match`).
- **gRPC / Protocol Buffers:** `.proto` schema / Interface Definition Language (IDL), code generation, unary vs bidirectional streaming RPCs, gRPC status-code mapping, field-number evolution / wire-format rules for backward/forward compatibility.
- **Webhooks:** HMAC-SHA256 signature verification and delivery retries with exponential backoff.
- **AuthN vs AuthZ:** Enforce authorization server-side, never as a hidden UI element.

**Resource:** *gRPC: Up and Running* (Kasun Indrasiri).

**Checkpoint:** Two duplicate POSTs with the same idempotency key mutate state exactly once. An old client survives a newly added field. An unauthorized mutate is rejected on the server.

---

### R — Application Security

- **OWASP Top 10 on your API:** SQL injection (parameterized queries), XSS, CSRF, Server-Side Request Forgery (SSRF) against cloud metadata endpoints, Insecure Direct Object References (IDOR) / broken object-level authorization.
- **Session & token security:** Stateful sessions vs stateless JWT failure modes (`alg=none`, lack of immediate revocation).
- **CORS policy:** Server-side enforcement as a complement to Pillar W's browser-side model (what the server actually emits).
- **Secrets & hygiene:** Rotation, least privilege, pinned dependencies.
- **STRIDE threat modeling:** Spoofing, Tampering, Repudiation, Information disclosure, Denial of service, Elevation of privilege applied across all API boundaries and to the capstone.

**Checkpoint:** Two vulnerabilities exploited and then fixed with regression tests. Authorization is enforced on the server — never just a hidden button.

---

### Phase 3 — Binary Checkpoint

- [ ] Kill the database during an active write and prove zero uncommitted data survived WAL replay.
- [ ] Write a query-optimization analysis proving a sequential scan was eliminated by an index (`EXPLAIN` output included).
- [ ] Build a contract test: two duplicate POSTs with the same idempotency key mutate state exactly once.

---

# Phase 4 — Many Machines & Distributed Systems

**Pillars: F G O S P** (Pillar E LLD machine-coding continues here)  
**Focus:** Consensus, partitioning, scalability, high-level architecture, site reliability engineering.

Learn how to design scalable architectures under load, pass machine-coding interviews, and deploy to modern environments.

---

### F — Software Architecture Paradigms

- **Styles:** Layered, hexagonal (ports and adapters), modular monolith. Microservices only when failure isolation and team / domain boundaries justify the operational cost.
- **Domain-Driven Design (DDD) tactical patterns:** Entities, value objects, aggregates, repositories, bounded contexts.
- **Async integration:** Event-driven choreography vs orchestrator workflows, CQRS (Command Query Responsibility Segregation), transactional outbox pattern.
- **Architecture Decision Records (ADRs):** Document trade-offs, constraints, and rejected alternatives for every non-trivial decision.

**Checkpoint:** An ADR that explicitly rejects "two services sharing one database" with reasoned trade-offs.

---

### G — System Design (HLD) Framework

**4-Step Architecture Routine (45 minutes)**

1. Scope, constraints, and SLAs.
2. Back-of-the-envelope capacity estimation: QPS, IOPS, read/write bandwidth, disk / storage projections.
3. High-level block diagram.
4. Deep dive: bottlenecks, data sharding, replication lag, failure cascades, observability.

**Building blocks to master:** L4/L7 load balancers, consistent hashing + virtual nodes, cache-aside / write-through / write-behind + stampede control, SQL vs KV vs search vs blob storage, replication, sharding, unique ID generation, rate limiting, log queues vs message brokers, CDN, WebSocket / SSE.

### System Archetypes (timed practice / timer set)

| System | Key Focus Areas |
|---|---|
| URL Shortener | Hash collision, redirect latency, analytics |
| Distributed Rate Limiter | Token bucket, sliding window, Redis atomic ops |
| Social News Feed | Push vs pull fan-out, cache warming |
| Distributed Message Queue | At-least-once, ordering, dead-letter |
| Global In-Memory Cache | Eviction, consistency, stampede control |
| Chat / Real-Time Collaboration | WebSocket management, presence, conflict resolution |
| Autocomplete / Typeahead | Trie vs inverted index, latency budget |
| Web Crawler | Politeness, dedup, distributed frontier |
| Notification System | Fan-out, delivery guarantees, throttling |
| Video / File Sync (lite) | Chunking, dedup, CDN, resumable upload |
| Booking / Matching (lite) | Seat lock, optimistic concurrency |
| Ledger (lite) | Double-entry, idempotency, audit trail |
| Metrics Pipeline | Cardinality, aggregation, retention |
| Distributed Unique ID Generator | Snowflake, ULID, clock skew |

**Resources:**  
- *System Design Interview – An Insider's Guide* Vols. 1 & 2 (Alex Xu).  
- `donnemartin/system-design-primer`.  
- *Designing Data-Intensive Applications (DDIA)* (Martin Kleppmann).

**Checkpoint:** Uninterrupted 45-minute recording with capacity numbers, one deep-dive section, and two failure modes discussed.

---

### O — Distributed Systems Foundations

- **Theorems:** CAP theorem and PACELC theorem.
- **Consistency spectrum:** Linearizability → sequential consistency → eventual consistency → session guarantees.
- **Data partitioning:** Consistent hashing with virtual nodes to minimize data migration / re-sharding overhead; range-based vs hash-based shards.
- **Replication topologies:** Single-leader, multi-leader, leaderless quorum ($R + W > N$), vector clocks for version tracking, fencing tokens.
- **Raft consensus protocol:** Leader election, term validation, log replication, commit rules for *the current term only*, log compaction / snapshotting.
- **Distributed transactions:** Two-Phase Commit (2PC) limitations vs Saga pattern (orchestration vs choreography).
- **Delivery semantics:** At-most-once, at-least-once, effectively-once / exactly-once via idempotent consumers + transactional outbox.
- **Messaging infrastructure:** Push-based broker-tracked queues (RabbitMQ — message ack, routing, DLQ) vs pull-based append-only log partitions (Apache Kafka — consumer groups, offsets, compaction, offset retention).

**Do:** 3-process quorum simulation; vector clock merge; Raft election + log replication; transactional outbox demo.

**Resources:**  
- *Designing Data-Intensive Applications* (Martin Kleppmann).  
- Ongaro & Ousterhout, *In Search of an Understandable Consensus Algorithm (Raft)*.

**Checkpoint:** An isolated, partitioned leader cannot commit a previous-term entry without quorum. A retried `Put` does not double-apply.

---

### S — Cloud Architecture & Primitives

- **Topology:** Regions, Availability Zones (AZs), blast-radius isolation, VPCs, public/private subnets, security groups, least-privilege IAM policies.
- **Compute spectrum:** VMs vs containers vs serverless functions.
- **Storage spectrum:** Block storage vs object storage vs managed SQL / KV / search. Managed bus / queue.
- **Edge:** DNS, TLS termination at load balancer / CDN layer.
- **High availability:** Multi-AZ failover design and disaster recovery validation. Restore a backup at least once. Cost is a first-class requirement.

**Checkpoint:** Multi-AZ sketch of your API; identify what fails with one AZ down; define which IAM role may assume which other role.

---

### P — Infra & Site Reliability Engineering (SRE)

**Containers & Orchestration**
- Docker internals: Linux namespaces (PID, NET, MNT), `cgroups` (CPU / memory throttling), copy-on-write (CoW) union filesystems / layers.
- Kubernetes: Pods, Deployments, Services, Ingress controllers, liveness / readiness probes, Horizontal Pod Autoscaling (HPA), Pod Disruption Budgets (PDB), resource requests / limits.
- Deployment patterns: Rolling updates, blue-green cutovers, canary releases.

**Reliability Engineering**
- Service Level Indicators (SLIs) / Service Level Objectives (SLOs) / error budget (example: 99.9% → 43.2 min downtime / 30 days).
- Observability three pillars: Structured logging; Prometheus metrics — counters, gauges, histograms (p50 / p95 / p99 latencies); OpenTelemetry + W3C Trace Context distributed tracing.
- Cascading-failure / stability defenses: Circuit breakers, exponential backoff with full jitter, bulkheads, dead-letter queues. Blameless postmortems.
- Execute the load / chaos hypotheses defined in Pillar Q.

**Optional extension (not a locked pillar):** Applied AI Design — Retrieval-Augmented Generation (RAG), vector embeddings, vector databases (Pinecone, Qdrant), Approximate Nearest Neighbor (ANN) search via HNSW graphs.

**Do:** Containerize and deploy locally; inject a staged failure + write a one-page postmortem; trace one request from API to database using a single trace ID.

**Resources:** Google Site Reliability Engineering Books (`sre.google/books`).

**Checkpoint:** User-visible SLO defined; service survives a killed pod; one complete request traced end-to-end by a single trace identifier.

---

### Phase 4 — Binary Checkpoint

- [ ] Record an uninterrupted 45-minute system-design defense with capacity calculations and failover handling.
- [ ] Prove on a simulated 3-node cluster that an isolated partitioned leader cannot commit without quorum.
- [ ] Trace one request through network, service, and database layers using a single trace ID.

---

# Phase 5 — Proof of Competence (Capstone & Open Source)

**Pillar: T**  
**Focus:** Real systems implementation, benchmarking, performance profiling, open-source collaboration.

Self-taught engineers must replace pedagogical portfolio projects with verifiable, production-grade systems artifacts.

```
                ┌─────────────────────────────────────────────────────────┐
                │             SELECT ONE PRODUCTION CAPSTONE              │
                └───────────────────────────┬─────────────────────────────┘
                                            │
           ┌────────────────────────────────┼────────────────────────────────┐
           ▼                                ▼                                ▼
   Consensus KV Engine            Telemetry Aggregator             Embedded LSM-Tree
 (Raft protocol, elections,      (High-throughput ingest,         (Memtable, SSTables, WAL,
  snapshotting, deduplication)    ring buffers, WAL, metrics)      Bloom filters, compaction)
```

### Capstone Architecture — Pick One

**Option A — Distributed Consensus Engine**  
Implement a replicated, distributed key-value store using the Raft consensus algorithm from scratch: leader election, heartbeat timeouts, replicated append-only log, snapshotting, and client session / sequence numbers so retries do not double-apply.

**Option B — High-Throughput Telemetry Aggregator**  
A Go / Java ingest engine processing 50,000+ simulated events per second using internal ring buffers, disk-backed write-ahead logging (WAL), memory compaction, and exported Prometheus histograms / custom metrics endpoints. CPU / memory flame graphs live in the repository.

**Option C — Disk-Backed Embedded LSM-Tree Engine**  
A persistent key-value store with memtables, immutable SSTables, Bloom filters, append-only WAL, and background multi-level compaction threads. Crash + WAL replay must be demonstrated.

### Engineering Production Standards

- **Self-contained setup:** `clone` + standard build / run commands — no hidden environment ritual.
- **Deterministic test coverage:** Full unit, integration, and chaos / failure-injection suites. Coverage is a signal, not a religion (target >85% as a useful bar, not a dogma).
- **Performance profiling:** CPU / memory flame graphs (`pprof` or JMH) and latency benchmark reports checked into the repo.
- **Architectural documentation:** ADRs covering requirements, non-goals, data model, design constraints, performance trade-offs, failure modes, and rollout plan.
- **Automated CI/CD** (GitHub Actions or equivalent) green on a clean clone.

### Strategic Open-Source Contributions

Target mature repositories: CNCF-adjacent tools, databases, distributed runtimes, language / developer libraries (Kubernetes ecosystem tools, Prometheus exporters, Go / Java ORMs, LangChain / LlamaIndex core).

**Contribution trajectory:**
1. Author a deterministic bug-reproduction test case.
2. Clarify documentation and protocol invariants.
3. Resolve a reported functional bug in open issues.
4. Implement an optimization backed by benchmark data.

> Review comments *are* the credential. Listing merged PRs into established codebases demonstrates code-review competence and production-grade software collaboration to hiring managers.

**Checkpoint:** Clone-and-run README works on a fresh machine. 10-minute architectural walkthrough: schema, primary design trade-offs, hardest bug resolved, behavior under 10× traffic. One merged PR that changed runtime logic, tests, or performance in an external repo.

---

# Phase 6 — Interview Execution, Referrals & Behavioral

**Pillar: U**  
**Focus:** Live technical execution, architecture defense, targeted referrals, structured storytelling.

Transition from technical preparation to direct pipeline generation and final interview rounds.

> This roadmap does not run a LeetCode queue. If an interviewer drops an isolated puzzle, treat it as a one-off — do not rebuild Pillar C.

---

### Strategic Referral Sourcing

- Ditch cold career-portal spray. Target **3–5 internal referrals** per open role.
- Open-source networking: Message maintainers, contributors, and engineers whose PRs you have reviewed or interacted with.
- Targeted outreach on LinkedIn / X to Engineering Managers and Staff+ ICs — short, concrete notes that cite *their* engineering writing (blog posts, a specific database migration, a latency problem), not generic phrases like "I'm passionate about scale."

---

### Live Interview Execution

**Stranger-code navigation:** Live review, debugging, and refactoring of an unfamiliar ~150-line module under observation. Trace execution flows, identify bugs, write the missing unit tests.

**6-Step live coding routine** (when a loop still asks for it)
1. Clarify inputs and edge cases.
2. State the brute-force solution.
3. Propose the optimal pattern with asymptotic bounds.
4. Dry-run a sample test case on paper.
5. Code clean, modular, production-level syntax.
6. Trace edge cases aloud.

**Low-level design (machine coding):** Phase 1 drills, timed 35–45 minutes, modular, domain encapsulation, thread-safe, zero deadlocks.

**High-level design:** Pillar G 4-step routine, spoken and visual, 45 minutes, with numbers — covering capacity estimations, storage engines, distributed consensus, and resilience patterns.

---

### Behavioral Delivery (STAR Method)

Prepare 6–8 authentic first-person accounts detailing:

1. A production outage or system failure — and how you resolved it.
2. A technical disagreement with a peer and the compromise reached.
3. A cross-team blocker you unstuck.
4. A trade-off where you incurred or paid down technical debt.
5. An instance of pushing back on a requirement to protect availability or performance.
6. Ownership of a decision that went wrong.
7. Teaching or raising the bar for a team.

Use quantitative metrics (latency reductions, error rates, throughput improvements). Emphasize explicit personal actions — "I investigated," "I isolated," "I designed." No ambiguous group phrasing.

---

### Mock Practice

Pramp, interviewing.io, or peer / human mocks. `yangshun/tech-interview-handbook` for loop *shape* only.

**Checkpoint:** Timed LLD in under 45 min + 45-min HLD mock + STAR stories that survive "what did *you* specifically do?" + teaching note on hash-table resize **or** MVCC visibility **or** Raft commit safety. Then apply in batches.

---

### Phase 6 — Binary Checkpoint

- [ ] Pass a mock LLD drill in under 45 minutes (modular, thread-safe, tested).
- [ ] Pass a 45-minute HLD mock session with capacity numbers.
- [ ] Deliver a clear verbal explanation of MVCC visibility, hash-table collision handling, or Raft commit safety.
- [ ] Complete all STAR behavioral stories without ambiguous group phrasing.

---

# Appendices

---

## A1 — Pillar Index

| # | Pillar                | Phase   | What Is Inside                                                                  |
|---|-----------------------|---------|---------------------------------------------------------------------------------|
| A | Language              | 1       | Syntax, types, collections, errors/I/O, stdlib, runtime (GC, threads, atomics) |
| B | Math + complexity     | 1       | Cost language for systems — not a problem set                                   |
| C | DSA                   | **OUT** | Dropped. No LeetCode / NeetCode / Grind 75 / family calendars                   |
| D | Design patterns       | 1       | GoF + concurrency + resilience + enterprise patterns                            |
| E | OOP + LLD             | 1, 4, 6 | SOLID, GRASP, DI, refactoring, timed machine-coding drills                      |
| F | Software architecture | 4       | Layered, hexagonal, modular monolith, events, DDD, ADRs                         |
| G | System design (HLD)   | 4       | Building blocks and the 45-minute problem set                                   |
| H | Runtime + memory      | 1       | Address space, allocators, GC/ownership, structures you implement from scratch  |
| I | Computer architecture | 1       | Caches, stack frames, calling conventions, latency numbers, false sharing       |
| J | Operating systems     | 2       | Processes, threads, VM, synchronization, cgroups, container isolation           |
| K | Networking            | 2       | TCP, epoll/NIO, HTTP/1/2/3, DNS, proxies, WebSockets, SSE                       |
| L | Tooling               | 2       | perf/pprof, gdb, sanitizers, Git DAG internals, CI                              |
| M | Storage + databases   | 3       | B+Tree, LSM, WAL, MVCC, SQL planner, Redis, NoSQL                               |
| N | APIs                  | 3       | REST contracts, gRPC, idempotency, authn/authz                                  |
| O | Distributed systems   | 4       | Consistency, replication, sharding, Raft, queues, delivery semantics            |
| P | Infra + SRE           | 4       | Docker, K8s, SLOs, incidents, traces, canaries                                  |
| Q | Testing strategy      | 1 → P   | Pyramid, test doubles, contract tests, property tests, load/chaos               |
| R | Security              | 3       | OWASP, sessions/JWT, CORS, secrets management, STRIDE                           |
| S | Cloud primitives      | 4       | IAM, VPC, compute spectrum, managed stores/queues, multi-AZ HA                  |
| T | Engineering practice  | 5       | Capstone, design docs, code review, merged OSS PR                               |
| U | Interview / hiring    | 6       | Referrals + LLD + HLD + behavioral STAR                                         |
| V | Cryptography          | 2       | AEAD, hash vs MAC vs signature, PKI, TLS 1.3 mechanics                          |
| W | Web platform          | 2       | Browser pipeline, SOP/CORS, cookies, HTTP cache, event loop                     |

---

## A2 — Mastery Bars

Before claiming readiness, verify each bar:

- [ ] Draw the invariant of any H/E artifact on paper before touching code
- [ ] Dynamic array, hash table, heap, and bounded buffer implemented from memory (H labs)
- [ ] One named refactoring + `gdb`/`jdb` backtrace in the repo history
- [ ] Explain: cache miss, page fault, `TIME_WAIT`, write skew, old-leader Raft commit attempt
- [ ] Distinguish: SOP vs CORS vs CSRF; TLS hostname verify; AEAD vs hash vs MAC vs signature
- [ ] `EXPLAIN` query plan change you caused; WAL replay you caused and verified
- [ ] Idempotent POST contract test between two modules
- [ ] 45-minute system design with real capacity numbers
- [ ] Capstone clone-runs cleanly; one merged OSS PR; 6–8 STAR behavioral stories
- [ ] Teaching note on hash-table resize **or** MVCC visibility **or** Raft commit safety

---

## A3 — Resource Map

| Area                    | Primary Resources                                                                                        |
|-------------------------|----------------------------------------------------------------------------------------------------------|
| Language runtime        | *Effective Java* (Bloch) / *The Go Programming Language* (Donovan & Kernighan) / C++ Core Guidelines    |
| Memory structures (H)   | Implement from H list; `krahets/hello-algo` and `jwasham/coding-interview-university` as *lab* references only |
| Craft + architecture    | *Clean Code* / *Clean Architecture* (Robert C. Martin, selected chapters); Refactoring.Guru              |
| Operating systems       | *Operating Systems: Three Easy Pieces (OSTEP)* (Arpaci-Dusseau)                                         |
| Computer networking     | *Computer Networking: A Top-Down Approach* (Kurose & Ross)                                               |
| Git + tooling           | *Pro Git* Chapter 10 (Chacon & Straub); MIT *The Missing Semester of Your CS Education*                  |
| Storage + databases     | *Database Internals* (Petrov); CMU 15-445/645 (Pavlo); *DDIA* ch. 2/3/7; *High Performance MySQL* (Botros & Tinley) |
| APIs                    | *gRPC: Up and Running* (Kasun Indrasiri)                                                                 |
| Distributed systems     | *Designing Data-Intensive Applications* (Kleppmann); Ongaro Raft paper                                   |
| System design (HLD)     | *System Design Interview* Vols. 1 & 2 (Alex Xu); `donnemartin/system-design-primer`                     |
| LLD drills              | `ashishps1/awesome-low-level-design` (as a drill-prompt list)                                            |
| SRE                     | Google SRE Books (`sre.google/books`)                                                                    |
| Security + web          | OWASP Top 10; MDN Web Docs (SOP, CORS, cookies, HTTP caching)                                            |
| Cryptography            | Boneh Crypto I (selected); Aumasson *Serious Cryptography* (selected)                                    |
| Interview process       | Human mocks (Pramp, interviewing.io); `yangshun/tech-interview-handbook` for loop shape only             |
| Quick reference         | `CyC2018/CS-Notes`; `huihut/interview`                                                                   |

---

## A4 — Language-Agnostic Core Reading List

| Domain | Primary Text / Resource |
| --- | --- |
| **Operating Systems** | *Operating Systems: Three Easy Pieces (OSTEP)* (Remzi & Andrea Arpaci-Dusseau) |
| **Computer Networking** | *Computer Networking: A Top-Down Approach* (James Kurose & Keith Ross) |
| **Storage & Databases** | *Database Internals* (Alex Petrov); CMU 15-445 *Intro to Database Systems* (Andy Pavlo) |
| **Distributed Systems** | *Designing Data-Intensive Applications (DDIA)* (Martin Kleppmann); *In Search of an Understandable Consensus Algorithm (Raft)* (Diego Ongaro) |
| **System Design (HLD)** | *System Design Interview – An Insider's Guide (Vols. 1 & 2)* (Alex Xu); `donnemartin/system-design-primer` |
| **Low-Level Design (LLD)** | `ashishps1/awesome-low-level-design` (as a drill prompt list); *Refactoring.Guru* |
| **Systems Tooling & Git** | *Pro Git* (Chapter 10: Git Internals); MIT *The Missing Semester of Your CS Education* |
| **Infrastructure & SRE** | Google Site Reliability Engineering Books (`sre.google/books`) |
| **Security & Web** | OWASP Top 10 Documentation; MDN Web Docs (SOP, CORS, Cookies, HTTP Caching) |

---

## A5 — Outside This Roadmap

The following are explicitly excluded:

- Pillar **C** and all branded DSA syllabi (LeetCode, NeetCode, Grind 75, family calendars).
- Compilers, automata theory, and a dedicated file-systems course.
- ML/AI as a primary job track. Graphics programming.
- RAG / HNSW / vector databases — available as an optional extension under Pillar P, not a locked requirement.

---

## A6 — How the Source Documents Were Merged

| Source | What was kept |
|---|---|
| **Base Roadmap** | FAANG / self-taught framing; language-runtime specifics (G1, ZGC, goroutine stacks); 6-step live-coding routine; capstone throughput target (50k events/s); referral tactics; optional applied-AI note; author names on resources (Bloch, Donovan & Kernighan, Botros & Tinley, Chacon & Straub); `>85%` coverage bar as a signal; Redis threading model; MongoDB document-level locking; Kafka offset retention |
| **SWE Roadmap** (`another-roadmap.md` / `swe-rodmap.md`) | Binary checkpoints; labs (mini-shell, framed TCP, WAL crash); crypto + web platform; DDD / hexagonal / ADR depth; language-agnostic runtime models (JIT, RAII vs GC, 1:1 vs M:N); reading-list density; MESI, two's complement, IEEE-754, allocators, Robin Hood hashing; SSE; STRIDE; predicate loop guards; calling-convention-level cache work |
| **FAANG SWE Roadmap Consolidated** | Pillar letters A–W; explicit drop of pillar C; "how to use a pillar"; suggested order; mastery bars; working rule; precise spoken checkpoints; Java NIO; sanitizers (ASan/TSan/UBSan); fencing tokens; session guarantees; PDB / requests / limits; JS event loop; open redirect; CSPRNG; CSRF as server-side complement |
| **FAANG SWE Roadmap Unified Edition** | HLD archetype focus-area table (14 systems with named techniques: Snowflake, trie, stampede, double-entry); Phase 6 binary checkpoint as a checklist; diagnostic tool annotations (`htop` = process states, `vmstat` = paging, etc.); "keep-alive semantics"; "disaster recovery validation"; GRASP named roles; future/promise; tri-color marking; calling conventions |

Nothing in the four sources that belonged to systems, craft, design, or production was dropped. Puzzle calendars were. `another-roadmap.md` and `swe-rodmap.md` were byte-identical, so they count as one source.
