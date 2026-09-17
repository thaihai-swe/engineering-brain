# FAANG SWE Roadmap — Unified Edition
### The End-to-End Engineering Roadmap for Self-Taught Engineers

**Language:** Pick **one** primary statically typed language — **Go, Java, or C++** — and stay with it for all interviews and implementations. Use C only for labs that require it.  
**Pace:** Unset. Checkpoints are binary — fail means stay.  
**Philosophy:** Self-taught applicants cannot lean on university pedigree. This roadmap replaces generic demo apps with artifacts you can draw, implement from memory, and defend.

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

1. **Placement check** — Can you draw the invariant, name it, and implement the artifact from memory? If yes, skip to the checkpoint.
2. **Draw / trace before code** — Nail the last decision, invariant, and one counterexample on paper first.
3. **Build the named artifact from memory** — No tab-completing through a tutorial repo.
4. **Use it in a small system** — Every artifact should serve a later pillar or the capstone.
5. **Checkpoint** — Spoken + written + running. Fail means stay.

> **Working rule:** Draw first → implement from memory → speak the invariant → keep the test that fails if you delete the critical branch. Then move.

---

## End-to-End Phase Map

| Stage   | Pillars       | What It Produces                                                      |
|---------|---------------|-----------------------------------------------------------------------|
| Phase 1 | A B H I E D Q | Language, math, memory, architecture, OOP/LLD, patterns, testing     |
| Phase 2 | J K L V W     | OS, networking, tooling, cryptography essentials, web platform        |
| Phase 3 | M N R         | Storage engines, databases, API contracts, application security       |
| Phase 4 | F G O S P     | Architecture, HLD, distributed systems, cloud, infra/SRE              |
| Phase 5 | T             | Capstone + open-source credentials                                    |
| Phase 6 | U             | Interview execution, referrals, behavioral                            |

**Suggested pillar order:**  
A → B → Q → H → I → E → D → J → L → K → V → W → M → N → R → F → G → O → S → P → T → U

---

# Phase 1 — Runtime, Memory, Primitives & Craft

**Pillars: A B H I E D Q**  
**Focus:** Hardware, virtual address space, memory structures, object-oriented/modular design, testing.

---

### A — Language

Pick **one** primary language and master its runtime rather than treating it as abstract syntax.

**Surface**
- Syntax, types, values vs references/pointers, equality vs identity.
- Collections and their contracts.
- Errors, I/O, resource lifetime.
- Stdlib: I/O, time, containers, concurrency entry points.
- A clean clone must run.

**Language-specific runtime**
- **Java:** Object header, TLAB, mark-sweep + generational collectors (G1, ZGC), virtual vs platform threads, JMM happens-before.
- **Go:** Work-stealing scheduler, growable goroutine stacks, channels as happens-before, GC tri-color marking.
- **C++:** RAII, lifetime, move semantics, undefined behavior, `std::atomic` memory model.

**Universal runtime models (all languages)**
- Execution models: Native machine-code compilation vs bytecode interpretation vs Just-In-Time (JIT) compilation.
- Memory lifecycle: Deterministic manual allocation/deallocation (RAII, scope lifetimes) vs automatic GC (mark-sweep, compacting, generational, reference counting with cycle detection).
- Thread execution models: 1:1 kernel threading (OS threads) vs M:N cooperative green threading (user-space scheduling, work-stealing runtimes).
- Concurrency semantics: Memory models, happens-before guarantees, instruction reordering by compilers/CPUs, and atomics.

**Resources:** *Effective Java* (Bloch) **or** *The Go Programming Language* (Donovan & Kernighan) **or** C++ Core Guidelines.

**Checkpoint:** Idiomatic repo with tests. Contrast your lightweight concurrency primitive with a raw OS thread.

---

### B — Math + Complexity

Big-O, Big-Ω, Big-Θ as a language for **systems costs** — not a puzzle-set track.

- Recurrences for divide-and-conquer and geometric growth.
- Induction and loop invariants.
- Hashing and Bloom filter expectations.
- Stack-frame space vs heap space.
- Asymptotic cost applied to hardware latencies: CPU cycles → memory bus → disk I/O → network RTT.
- Graphs as mathematics.

> This is the cost language used in pillars H, I, M, and O.

**Checkpoint:** Costs spoken without "hash is always O(1)."

---

### H — Runtime + Memory

**Address space and layout**
- Process Virtual Address Space (VAS): Text segment, data/BSS segments, dynamic heap, execution call stack, memory-mapped (`mmap`) regions.
- Data representations: Two's complement integer encoding, IEEE-754 floating-point, byte endianness (Big vs Little Endian), struct padding, data boundary alignment, object/array headers.
- Memory allocators: Bump allocation, free lists, slab allocation, internal vs external fragmentation, geometric resizing growth factors.
- GC or ownership model for your chosen language.
- Physical layout trade-offs: Cache-friendly contiguous flat layouts (dynamic arrays) vs pointer-chased fragmented layouts (linked lists).

**Implement from scratch (labs — not puzzles)**

| Structure | Key Mechanics |
|---|---|
| Dynamic array | O(1) amortized geometric resizing |
| Linked lists | Singly, doubly, and circular with sentinel/dummy boundary nodes |
| Stacks, Queues, Deques | Circular-buffer bounded queues, double-ended queues |
| Hash tables | Custom hash functions, load-factor resize thresholds, separate chaining vs open addressing (linear probing / Robin Hood) |
| BST / Heaps | AVL/Red-Black rotation mechanics; array-backed binary heaps (sift-up, sift-down, O(n) heapify) |

**Checkpoint:** Hash table + heap + dynamic array from memory. Draw a list-walk cache miss on paper. Recite structural invariants for dynamic-array resizing, hash-table rehashing, and binary-heap balancing.

---

### I — Computer Architecture

- Stack frames and calling conventions.
- L1/L2/L3 caches, ~64-byte cache lines, spatial vs temporal locality, pointer chasing, MESI coherence protocol, false sharing across cores.
- Latency hierarchy: register < L1 < LLC < DRAM < SSD < network RTT.

**Do:** Row-major vs column-major timing experiment; blocked-walk or tiny cache simulator. Draw on paper a CPU cache miss caused by pointer chasing and a false-sharing scenario across two cores.

**Checkpoint:** A drawing that correctly predicts a cache miss and a false-share.

---

### Q — Testing Strategy

- Test pyramid: Unit → Integration → **Contract** → End-to-End.
- TDD as a short, tight loop.
- Test doubles: Fakes, stubs, mocks, spies — know when to use each.
- Dependency Injection (DI) to isolate clocks, file systems, and network boundaries.
- Property-based tests where the invariant is stable.
- **Load, soak, and chaos** experiments — define the hypothesis and metric here; execute them on the capstone under Pillar P.

**Checkpoint:** Deleting a critical branch fails a test. One contract test between two modules. CI green on a clean clone.

---

### E — OOP + Low-Level Design

**Principles & Refactoring**
- SOLID with one deliberate violation of each principle.
- GRASP: Information expert, controller, cohesion, coupling.
- Dependency injection.
- UML to interview level: class, sequence, state diagrams.
- Named refactorings: extract method/class, replace conditional with polymorphism, introduce parameter object, move method, replace temp with query, decompose god class. Practice on a tangled ~80-line service.

**Machine-coding drills (thread-safe, timed 35–45 min)**

1. In-memory key-value store with TTL and eviction (LRU / LFU)
2. Local token-bucket rate limiter
3. Multi-level parking lot
4. Concurrent seat-reservation / movie-ticket booking engine
5. Elevator controller
6. Logger with pluggable sinks

> Protect shared state, minimize the critical section, prevent deadlocks in every drill.

**Checkpoint:** One drill completed in ~35 minutes — types, invariant, thread-safety, full/empty/conflict tests. One named refactoring applied with tests still green.

---

### D — Design Patterns

- **GoF Creational/Structural/Behavioral:** Factory Method, Builder, Adapter, Decorator, Proxy, Strategy, Observer, State, Command. Singleton only as a counterexample.
- **Concurrency patterns:** Thread pool, producer-consumer, future/promise.
- **Resilience patterns:** Retry with full jitter, timeout, circuit breaker, bulkhead, dead-letter queue (DLQ).
- **Enterprise patterns:** Repository, Unit of Work, DTO, transactional outbox, Saga, BFF/API gateway.

**Checkpoint:** Implement Decorator + State + circuit breaker, each with a clear "do not use when" rationale.

---

### Phase 1 — Binary Checkpoint

- [ ] Draw on paper a CPU cache miss caused by pointer chasing and a false-sharing scenario across two cores.
- [ ] Recite structural invariants for dynamic-array resizing, hash-table rehashing, and binary-heap balancing from memory.
- [ ] Complete a 35-minute thread-safe LLD design specification (types + invariant + thread-safety + tests).
- [ ] Deleting a branch in your test suite causes a test to fail. CI is green on a clean clone.

---

# Phase 2 — OS, Network, Tooling, Crypto & Web

**Pillars: J K L V W**  
**Focus:** OS kernels, network stacks, systems introspection, cryptography, web platform.

---

### J — Operating Systems

- **Processes vs threads:** Virtual address space isolation, Process Control Blocks (PCB), Thread Control Blocks (TCB), context-switch overhead.
- **Kernel synchronization:** Mutexes, condition variables, counting semaphores, spinlocks, atomic Compare-And-Swap (CAS) instructions.
- **Concurrency hazards:** Data race conditions, priority inversion, thread starvation, lost wakeups, the 4 Coffman deadlock conditions.
- **Memory virtualization:** Multi-level page tables, Translation Lookaside Buffers (TLB), page faults, page replacement algorithms.
- **Container isolation:** Linux kernel namespaces and control groups (`cgroups`).

**Labs**
- Mini-shell process manager using `fork`, `exec`, `wait`.
- Bounded buffer using condition variables with predicate loop guards (prevents lost wakeups).
- Label `/proc/self/maps` — identify each segment.

**Resource:** *Operating Systems: Three Easy Pieces (OSTEP)* (Arpaci-Dusseau).

**Checkpoint:** Narrate the full lifecycle of `ls`; name deadlock by all 4 Coffman conditions; demonstrate no lost wakeup in your bounded buffer.

---

### K — Networking

- **Transport:** TCP 3-way handshake (`SYN` → `SYN-ACK` → `ACK`), 4-way teardown, `TIME_WAIT` socket state, sliding-window flow control, congestion control (slow start, congestion avoidance).
- **I/O multiplexing:** Blocking vs non-blocking I/O, event-driven reactive loops (`epoll`, `kqueue`, Java NIO), level-triggered vs edge-triggered notification.
- **Application protocols:** DNS resolution lifecycle; HTTP/1.1 head-of-line blocking vs HTTP/2 binary framing and multiplexed streams vs HTTP/3/QUIC over UDP.
- **Bidirectional comms:** WebSockets vs HTTP long-polling vs Server-Sent Events (SSE).
- **Proxies & load balancers:** Idle timeouts, keep-alive semantics. TLS construction lives in Pillar V.

**Labs**
- Framed TCP echo server that respects sequential stream boundaries (1000 messages intact).
- Minimal HTTP/1.1 static file server.

**Resource:** *Computer Networking: A Top-Down Approach* (Kurose & Ross).

**Checkpoint:** 1000 framed messages intact. Articulate the precise network lifecycle that produces a `TIME_WAIT` socket.

---

### L — Tooling

- **POSIX filesystem:** `/proc` virtual filesystem, file descriptors, `stdin`/`stdout`/`stderr`, pipes, redirection.
- **Diagnostics:** `htop` (process states), `vmstat` (memory paging), `iostat` (disk I/O), `ss`/`netstat` (sockets), `lsof` (open files), `strace` (system call interception).
- **Debuggers:** `gdb` (C/Go) or `jdb`/`jcmd` (Java) — breakpoints, backtrace, watchpoints.
- **Profilers:** `perf`/pprof/JFR, flame graphs. Sanitizers: ASan, TSan, UBSan.
- **Git DAG internals:** Blobs, trees, commits, annotated tags as SHA-hashed objects; detached HEAD; interactive rebase (`git rebase -i`); squash; cherry-pick; disaster recovery via `git reflog`. CI pipelines.

**Resources:** *Pro Git* Chapter 10; MIT *The Missing Semester of Your CS Education*.

**Checkpoint:** `gdb`/`jdb` backtrace on a crash you deliberately caused; a before/after performance number in a lab note; a lost dangling commit recovered via `git reflog`.

---

### V — Cryptography Essentials

- **Threat model:** Confidentiality, integrity, authenticity. CSPRNG.
- **Symmetric/asymmetric primitives:** AEAD (AES-GCM), collision-resistant cryptographic hashes, public-key key exchange (Diffie-Hellman / ECC).
- **Critical distinctions:** Password hashing (Argon2, bcrypt + salt) ≠ general message digests; HMAC ≠ digital signatures.
- **PKI:** Certificate chains, Certificate Authorities (CA), CSR, hostname verification, revocation.
- **TLS 1.3:** What is encrypted, what is authenticated, what SNI leaks.
- **Footguns:** Roll-your-own crypto, ECB mode, unauthenticated ciphertext, JWT `alg=none`, missing hostname verification.

**Checkpoint:** 90-second contrast of AEAD vs hash vs MAC vs signature vs TLS. Hostname verification named and explained.

---

### W — Web Platform

- **Browser navigation pipeline:** URL resolution → DNS → TCP/TLS → HTTP request/response → DOM/CSSOM construction → Layout → Paint → Composite.
- **Browser security models:** Same-Origin Policy (SOP); CORS as a **browser** enforcement fence (not a server fence); XSS; CSRF; open redirect.
- **State & storage:** Cookies (`HttpOnly`, `Secure`, `SameSite`), LocalStorage, SessionStorage, IndexedDB.
- **HTTP cache:** `Cache-Control`, `ETag`, `Vary`.
- **JS event loop:** Macro tasks vs micro tasks.

**Checkpoint:** SOP vs CORS vs CSRF defined in three distinct, non-overlapping sentences.

---

### Phase 2 — Binary Checkpoint

- [ ] Articulate the precise network lifecycle that causes `TIME_WAIT`.
- [ ] Define SOP vs CORS vs CSRF in three non-colliding statements.
- [ ] Inspect an intentionally hung/crashed process with a debugger and trace the call stack.
- [ ] Recover a lost dangling commit using `git reflog`.

---

# Phase 3 — Data, Contracts & Security

**Pillars: M N R**  
**Focus:** Physical disk layout, relational theory, ACID transactions, distributed API contracts, OWASP.

---

### M — Storage + Databases

**Physical storage engines**
- **B+ Trees:** High fan-out, shallow depth, sequential linked leaf pages — optimal for read-heavy disk I/O.
- **LSM Trees:** Write-ahead log (WAL) for durability, mutable memtables, sequential append-only SSTables, Bloom filters to cut read amplification, tombstones, background multi-level compaction.

**Relational schema & query optimization**
- Normalization 1NF through BCNF vs pragmatic denormalization for low-latency reads.
- Index types: Clustered vs secondary non-clustered, covering indexes, partial indexes, leftmost-prefix rule for composite indexes.
- Execution plans: `EXPLAIN (ANALYZE, BUFFERS)` to eliminate sequential scans; hash vs nested-loop vs merge joins.
- Primary key selection: Auto-increment vs UUIDv4 (random write fragmentation) vs time-ordered UUIDv7/ULID (index-friendly).

**Transactions & concurrency**
- ACID properties + WAL crash recovery for durability.
- Isolation levels: Read Uncommitted → Read Committed → Repeatable Read → Serializable.
- Concurrency anomalies: Dirty reads, non-repeatable reads, phantom reads, write skew.
- Mechanisms: Multi-Version Concurrency Control (MVCC), pessimistic locking (`SELECT FOR UPDATE`), Optimistic Concurrency Control (OCC) with version vectors.

**NoSQL models**
- **Key-Value (Redis):** Single-threaded event loop, Strings/Hashes/Sorted Sets, eviction policies (LRU/LFU), snapshot/AOF persistence.
- **Wide-Column (Cassandra/ScyllaDB):** Partition key (data placement) vs clustering key (on-disk sort order).
- **Document (MongoDB):** Embed vs reference trade-offs; document-level atomicity.

**Do:** Crash the database mid-write and prove WAL replay; produce each isolation anomaly deliberately; prove an index change with `EXPLAIN`; implement a Redis-backed rate limiter.

**Resources:** *Database Internals* (Petrov); CMU 15-445/645 (Pavlo); *DDIA* ch. 2/3/7; *High Performance MySQL*.

**Checkpoint:** Only committed data survives a crash + WAL replay. Articulate when LSM beats B+Tree and why.

---

### N — APIs

- **REST:** Resource-oriented design, standard HTTP status codes, structured errors, keyset/cursor pagination.
- **Reliability:** Distributed idempotency keys, safe retries, deduplication tables, conditional requests (`ETag`/`If-Match`).
- **gRPC / Protocol Buffers:** `.proto` schema, code generation, unary vs bidirectional streaming RPCs, status-code mapping, field-number evolution for backward/forward compatibility.
- **Webhooks:** HMAC-SHA256 signature verification and delivery retries with exponential backoff.
- **AuthN vs AuthZ:** Know the distinction; enforce authorization server-side, never as a hidden UI element.

**Checkpoint:** Two duplicate POSTs with the same idempotency key mutate state exactly once. An old client survives a newly added field. An unauthorized mutate is rejected on the server.

---

### R — Security

- **OWASP Top 10 on your API:** SQL injection (parameterized queries), XSS, CSRF, SSRF against cloud metadata endpoints, IDOR/broken object-level authorization.
- **Session & token security:** Stateful sessions vs stateless JWT failure modes (`alg=none`, lack of immediate revocation).
- **CORS policy:** Server-side enforcement as a complement to Pillar W's browser-side model.
- **Secrets & hygiene:** Rotation, least privilege, pinned dependencies.
- **STRIDE threat modeling** across all API boundaries and applied to the capstone.

**Checkpoint:** Two vulnerabilities exploited and then fixed with regression tests. Authorization is enforced on the server — never just a hidden button.

---

### Phase 3 — Binary Checkpoint

- [ ] Kill the database during an active write and prove zero uncommitted data survived WAL replay.
- [ ] Write a query-optimization analysis proving a sequential scan was eliminated by an index (`EXPLAIN` output included).
- [ ] Build a contract test: two duplicate POSTs with the same idempotency key mutate state exactly once.

---

# Phase 4 — Many Machines

**Pillars: F G O S P** (Pillar E LLD continues here)  
**Focus:** Consensus, partitioning, scalability, high-level architecture, site reliability.

---

### F — Software Architecture

- **Styles:** Layered, hexagonal (ports and adapters), modular monolith. Microservices only when failure isolation and team boundaries justify the operational cost.
- **Domain-Driven Design (DDD):** Entities, value objects, aggregates, repositories, bounded contexts.
- **Async integration:** Event-driven choreography vs orchestrator workflows, CQRS, transactional outbox pattern.
- **Architecture Decision Records (ADRs):** Document trade-offs, constraints, and rejected alternatives for every non-trivial decision.

**Checkpoint:** An ADR that explicitly rejects "two services sharing one database" with reasoned trade-offs.

---

### G — System Design (HLD)

**4-Step routine (45 minutes)**

1. Scope, constraints, and SLAs.
2. Back-of-the-envelope capacity: QPS, IOPS, read/write bandwidth, storage projections.
3. High-level block diagram.
4. Deep dive: bottlenecks, data sharding, replication lag, failure cascades, observability.

**Building blocks to master:** L4/L7 load balancers, consistent hashing + virtual nodes, cache-aside/write-through/write-behind + stampede control, SQL vs KV vs search vs blob storage, replication, sharding, unique ID generation, rate limiting, log queues vs message brokers, CDN, WebSocket/SSE.

**System archetypes (timed practice)**

| System | Key Focus Areas |
|---|---|
| URL Shortener | Hash collision, redirect latency, analytics |
| Distributed Rate Limiter | Token bucket, sliding window, Redis atomic ops |
| Social News Feed | Push vs pull fan-out, cache warming |
| Distributed Message Queue | At-least-once, ordering, dead-letter |
| Global In-Memory Cache | Eviction, consistency, stampede |
| Chat / Real-Time Collaboration | WebSocket management, presence, conflict resolution |
| Autocomplete / Typeahead | Trie vs inverted index, latency budget |
| Web Crawler | Politeness, dedup, distributed frontier |
| Notification System | Fan-out, delivery guarantees, throttling |
| Video / File Sync (lite) | Chunking, dedup, CDN, resumable upload |
| Booking / Matching (lite) | Seat lock, optimistic concurrency |
| Ledger (lite) | Double-entry, idempotency, audit trail |
| Metrics Pipeline | Cardinality, aggregation, retention |
| Distributed Unique ID Generator | Snowflake, ULID, clock skew |

**Resources:** *System Design Interview* Vols. 1 & 2 (Alex Xu); `donnemartin/system-design-primer`; *DDIA*.

**Checkpoint:** Uninterrupted 45-minute recording with capacity numbers, one deep-dive section, and two failure modes discussed.

---

### O — Distributed Systems

- **Theorems:** CAP theorem and PACELC theorem.
- **Consistency spectrum:** Linearizability → sequential consistency → eventual consistency → session guarantees.
- **Data partitioning:** Consistent hashing with virtual nodes to minimize re-sharding; range-based vs hash-based shards.
- **Replication:** Single-leader, multi-leader, leaderless quorum ($R + W > N$), vector clocks, fencing tokens.
- **Raft consensus:** Leader election, term validation, log replication, commit rules for *the current term only*, log compaction/snapshotting.
- **Distributed transactions:** Two-Phase Commit (2PC) limitations vs Saga pattern (orchestration vs choreography).
- **Delivery semantics:** At-most-once, at-least-once, effectively-once via idempotent consumers + transactional outbox.
- **Messaging:** Push-based broker-tracked queues (RabbitMQ — ack, routing, DLQ) vs pull-based append-only log partitions (Kafka — consumer groups, offsets, compaction).

**Do:** 3-process quorum simulation; vector clock merge; Raft election + log replication; transactional outbox demo.

**Resources:** *DDIA* (Kleppmann); Ongaro & Ousterhout, *In Search of an Understandable Consensus Algorithm (Raft)*.

**Checkpoint:** An isolated, partitioned leader cannot commit a previous-term entry without quorum. A retried `Put` does not double-apply.

---

### S — Cloud Primitives

- **Topology:** Regions, Availability Zones (AZs), blast-radius isolation, VPCs, public/private subnets, security groups, least-privilege IAM.
- **Compute spectrum:** VMs vs containers vs serverless functions.
- **Storage spectrum:** Block storage vs object storage vs managed SQL/KV/search.
- **Edge:** DNS, TLS termination at load balancer/CDN layer.
- **High availability:** Multi-AZ failover design. Restore a backup at least once. Cost is a first-class requirement.

**Checkpoint:** Multi-AZ sketch of your API; identify what fails with one AZ down; define which IAM role may assume which other role.

---

### P — Infra + SRE

**Containers & Orchestration**
- Docker internals: Linux namespaces (PID, NET, MNT), `cgroups` (CPU/memory throttling), copy-on-write union filesystems.
- Kubernetes: Pods, Deployments, Services, Ingress, liveness/readiness probes, HPA, PDB, requests/limits.
- Deployment patterns: Rolling updates, blue-green cutovers, canary releases.

**Reliability Engineering**
- SLI / SLO / error budget (example: 99.9% → 43.2 min downtime / 30 days).
- Observability three pillars: Structured logging; Prometheus counters, gauges, histograms (p50/p95/p99); OpenTelemetry + W3C Trace Context distributed tracing.
- Stability patterns: Circuit breakers, exponential backoff with full jitter, bulkheads, dead-letter queues. Blameless postmortems.
- Execute the load/chaos hypotheses defined in Pillar Q.

**Optional extension (not a locked pillar):** Retrieval-Augmented Generation (RAG), vector embeddings, vector databases (Pinecone, Qdrant), Approximate Nearest Neighbor (ANN) search via HNSW graphs.

**Do:** Containerize and deploy locally; inject a staged failure + write a one-page postmortem; trace one request from API to database using a single trace ID.

**Resources:** Google SRE Books (`sre.google/books`).

**Checkpoint:** User-visible SLO defined; service survives a killed pod; one complete request traced end-to-end by a single trace identifier.

---

### Phase 4 — Binary Checkpoint

- [ ] Record an uninterrupted 45-minute system-design defense with capacity calculations and failover handling.
- [ ] Prove on a simulated 3-node cluster that an isolated partitioned leader cannot commit without quorum.
- [ ] Trace one request through network, service, and database layers using a single trace ID.

---

# Phase 5 — Proof of Competence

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

### Capstone — Pick One

**Option A — Distributed Consensus Engine**  
Implement a replicated key-value store using Raft from scratch: leader election, heartbeat timeouts, replicated append-only log, snapshotting, and client session sequence numbers so retries do not double-apply.

**Option B — High-Throughput Telemetry Aggregator**  
A Go/Java ingest engine processing 50,000+ simulated events/second using internal ring buffers, disk-backed WAL, memory compaction, and exported Prometheus histograms. CPU/memory flame graphs live in the repo.

**Option C — Disk-Backed Embedded LSM-Tree Engine**  
A persistent key-value store with memtables, immutable SSTables, Bloom filters, append-only WAL, and background multi-level compaction. Crash + WAL replay must be demonstrated.

### Engineering Production Standards

- **Self-contained setup:** `clone` + standard build/run — no hidden environment ritual.
- **Deterministic test coverage:** Unit, integration, and chaos/failure-injection suites. Coverage is a signal, not a religion.
- **Performance profiling:** CPU/memory flame graphs (`pprof` or JMH) and latency benchmark reports checked into the repo.
- **Architectural documentation:** ADRs covering requirements, non-goals, data model, failure modes, and rollout plan.
- **Automated CI** (GitHub Actions or equivalent) green on a clean clone.

### Strategic Open-Source Contributions

Target mature repositories: CNCF-adjacent tools, databases, distributed runtimes, language libraries (Kubernetes ecosystem, Prometheus exporters, Go/Java ORMs, LangChain/LlamaIndex core).

**Contribution trajectory:**
1. Author a deterministic bug-reproduction test case.
2. Clarify documentation and protocol invariants.
3. Resolve a reported functional bug.
4. Implement an optimization backed by benchmark data.

> Review comments *are* the credential. Merged PRs into established codebases demonstrate code-review competence to hiring managers.

**Checkpoint:** Clone-and-run README works on a fresh machine. 10-minute architectural walkthrough: schema, hardest bug resolved, behavior under 10× traffic. One merged PR that changed runtime logic, tests, or performance in an external repo.

---

# Phase 6 — Pipeline + Execution

**Pillar: U**  
**Focus:** Live technical execution, architecture defense, targeted referrals, structured storytelling.

> This roadmap does not run a LeetCode queue. If an interviewer drops an isolated puzzle, treat it as a one-off.

---

### Strategic Referral Sourcing

- Ditch cold career-portal spray. Target **3–5 internal referrals** per open role.
- Open-source networking: Message maintainers and engineers whose PRs you have reviewed or interacted with.
- Targeted outreach on LinkedIn/X to Engineering Managers and Staff+ ICs — short notes that cite *their* engineering writing (blog posts, a specific migration, a latency problem), not "I'm passionate about scale."

---

### Live Interview Execution

**Stranger-code navigation:** Live review, debugging, and refactoring of an unfamiliar ~150-line module. Trace execution, identify bugs, write the missing unit tests.

**6-Step live coding routine**
1. Clarify inputs and edge cases.
2. State the brute-force solution.
3. Propose the optimal pattern with asymptotic bounds.
4. Dry-run a sample test case on paper.
5. Code clean, modular, production-level syntax.
6. Trace edge cases aloud.

**Low-level design (machine coding):** Phase 1 drills, timed 35–45 minutes, modular, thread-safe, zero deadlocks.

**High-level design:** Pillar G routine, spoken, 45 minutes, with numbers.

---

### Behavioral Delivery (STAR Method)

Prepare 6–8 authentic first-person stories covering:

1. A production outage or system failure — and how you resolved it.
2. A technical disagreement with a peer and the compromise reached.
3. A cross-team blocker you unstuck.
4. A trade-off where you incurred or paid down technical debt.
5. An instance of pushing back on a requirement to protect availability or performance.
6. Ownership of a decision that went wrong.
7. Teaching or raising the bar for a team.

Use quantitative metrics (latency, error rate, throughput). Emphasize explicit personal actions — "I investigated," "I isolated," "I designed." No ambiguous group phrasing.

---

### Mock Practice

Pramp, interviewing.io, or peer mocks. `yangshun/tech-interview-handbook` for loop shape only.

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
| C | DSA                   | **OUT** | Dropped. No LeetCode / NeetCode / Grind 75                                      |
| D | Design patterns       | 1       | GoF + concurrency + resilience + enterprise patterns                            |
| E | OOP + LLD             | 1, 4, 6 | SOLID, GRASP, DI, refactoring, timed machine-coding drills                      |
| F | Software architecture | 4       | Layered, hexagonal, modular monolith, events, DDD, ADRs                         |
| G | System design (HLD)   | 4       | Building blocks and the 45-minute problem set                                   |
| H | Runtime + memory      | 1       | Address space, allocators, GC/ownership, structures you implement from scratch  |
| I | Computer architecture | 1       | Caches, stack frames, latency numbers, false sharing                            |
| J | Operating systems     | 2       | Processes, threads, VM, synchronization, cgroups, container isolation           |
| K | Networking            | 2       | TCP, epoll/NIO, HTTP/1/2/3, DNS, proxies, WebSockets                           |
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
| Memory structures (H)   | Implement from H list; `krahets/hello-algo` and `jwasham/coding-interview-university` as lab references  |
| Craft + architecture    | *Clean Code* / *Clean Architecture* (Martin, selected chapters); Refactoring.Guru                        |
| Operating systems       | *Operating Systems: Three Easy Pieces (OSTEP)* (Arpaci-Dusseau)                                         |
| Computer networking     | *Computer Networking: A Top-Down Approach* (Kurose & Ross)                                               |
| Git + tooling           | *Pro Git* Chapter 10; MIT *The Missing Semester of Your CS Education*                                    |
| Storage + databases     | *Database Internals* (Petrov); CMU 15-445/645 (Pavlo); *DDIA* ch. 2/3/7; *High Performance MySQL*       |
| APIs                    | *gRPC: Up and Running* (Indrasiri)                                                                       |
| Distributed systems     | *Designing Data-Intensive Applications* (Kleppmann); Ongaro Raft paper                                   |
| System design (HLD)     | *System Design Interview* Vols. 1 & 2 (Alex Xu); `donnemartin/system-design-primer`                     |
| LLD drills              | `ashishps1/awesome-low-level-design` (as a drill-prompt list)                                            |
| SRE                     | Google SRE Books (`sre.google/books`)                                                                    |
| Security + web          | OWASP Top 10; MDN Web Docs (SOP, CORS, cookies, HTTP caching)                                            |
| Cryptography            | Boneh Crypto I (selected); Aumasson *Serious Cryptography* (selected)                                    |
| Interview process       | Human mocks; `yangshun/tech-interview-handbook` for loop shape only                                      |
| Quick reference         | `CyC2018/CS-Notes`; `huihut/interview`                                                                   |

---

## A4 — Outside This Roadmap

The following are explicitly excluded:

- Pillar **C** and all branded DSA syllabi (LeetCode, NeetCode, Grind 75).
- Compilers, automata theory, and a dedicated file-systems course.
- ML/AI as a primary job track. Graphics programming.
- RAG/HNSW/vector databases — available as an optional extension under Pillar P, not a locked requirement.
