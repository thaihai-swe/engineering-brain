# FAANG Software Engineering Roadmap — Consolidated

**Edition:** systems, craft, design, production.  
**Merged from:** Base Roadmap, SWE Roadmap, FAANG SWE Roadmap Final.  
**Out of this edition:** pillar **C** (DSA / LeetCode / NeetCode / Grind 75 / family calendars). Structures you implement under **H** are memory and runtime labs, not a puzzle syllabus.  
**Language:** pick **one** primary statically typed language — **Go, Java, or C++** — and stay with it for interviews and implementations. Use C only for labs that need it.  
**Pace:** unset. Checkpoints are binary — fail means stay.

```
Phase 1  Language runtime, memory topology, primitives, craft
   │
Phase 2  OS, concurrency, network plumbing, Linux, Git, crypto, web platform
   │
Phase 3  Storage engines, databases, API contracts, application security
   │
Phase 4  Architecture, HLD, distributed systems, cloud, SRE
   │
Phase 5  Capstone + open-source credentials
   │
Phase 6  Interview execution, referrals, behavioral
```

Self-taught applicants cannot lean on university pedigree. This roadmap replaces generic demo apps with artifacts you can draw, implement from memory, and defend.

---

## How to use a pillar

1. **Placement check** — Can you draw it, name the invariant, and implement the artifact from memory? If yes, skip to the checkpoint.
2. **Draw / trace before code** — Last decision, invariant, and a counterexample on paper.
3. **Build the named artifact from memory** — No tab-complete tour of a tutorial repo.
4. **Use it in a small system** — The artifact should serve a later pillar or the capstone.
5. **Checkpoint** — Spoken + written + running. Fail means stay.

Working rule: draw first, implement from memory, speak the invariant, keep the test that would fail if you deleted the branch. Then move.

---

## Suggested order

A Language → B Math + complexity → Q Testing → H Runtime + memory → I Architecture → E OOP/LLD → D Patterns → J OS → L Tooling → K Networking → V Crypto → W Web platform → M Storage/DB → N APIs → R Security → F Architecture → G System design → O Distributed → S Cloud → P Infra/SRE → T Capstone + OSS → U Interview + referrals.

---

## End-to-end map

| Stage   | Pillars       | What it produces                                                    |
|---------|---------------|---------------------------------------------------------------------|
| Phase 1 | A B H I E D Q | Language, math, memory, architecture, OOP/LLD, patterns, testing    |
| Phase 2 | J K L V W     | OS, networking, tooling, crypto essentials, web platform            |
| Phase 3 | M N R         | Storage engines, databases, API contracts, application security     |
| Phase 4 | F G O S P     | Architecture, HLD, distributed systems, cloud, infra/SRE            |
| Phase 5 | T             | Capstone + open-source credentials                                  |
| Phase 6 | U             | Interview execution, referrals, behavioral                          |

Pillar **C** is omitted on purpose.

---

# Phase 1 — Runtime, memory, primitives, craft

**Pillars: A B H I E D Q**

Focus: hardware, virtual address space, memory structures, object-oriented / modular design, testing.

### A — Language

Pick **one** primary language and master its runtime rather than treating it as abstract syntax.

**Surface**

- Syntax, types, values vs references / pointers, equality vs identity.
- Collections and their contracts.
- Errors, I/O, resource lifetime.
- Stdlib: I/O, time, containers, concurrency entry points.
- A clean clone must run.

**Runtime (your language only)**

- **Java:** object header, TLAB, mark-sweep + generational collectors (G1, ZGC idea), virtual vs platform threads, JMM happens-before.
- **Go:** work-stealing scheduler, growable goroutine stacks, channels as happens-before, GC coloring cartoon.
- **C++:** RAII, lifetime, move semantics, undefined behavior, `std::atomic` memory model.

**Universal runtime models (all languages)**

- Execution models: native machine-code compilation vs bytecode interpretation vs Just-In-Time (JIT).
- Memory lifecycle: deterministic manual allocation / deallocation (RAII, scope lifetimes) vs automatic GC (mark-sweep, compacting, generational, reference counting with cycle detection).
- Thread execution models: 1:1 kernel threading (OS threads) vs M:N cooperative green threading (user-space scheduling, work-stealing runtimes).
- Concurrency semantics: memory models, happens-before guarantees, instruction reordering by compilers / CPUs, and atomics.

**Resources:** *Effective Java* **or** *The Go Programming Language* **or** C++ Core Guidelines.

**Checkpoint:** idiomatic repo + tests + wrapper. Contrast your lightweight concurrency with an OS thread.

### B — Math + complexity

Big-O, Big-Ω, Big-Θ as a way to talk about **systems costs**, not a problem-set track.

- Recurrences for divide-and-conquer and geometric growth.
- Graphs as mathematics.
- Induction and loop invariants.
- Hashing / Bloom expectation.
- Stack-frame space vs heap space.
- Asymptotic cost applied to hardware latencies: CPU cycles, memory bus traffic, disk I/O, network transfers.

This is the cost language for H / I / M / O.

**Checkpoint:** costs spoken without “hash is always O(1).”

### H — Runtime + memory

**Address space and layout**

- Process virtual address space: text segment, data / BSS, dynamic heap, execution call stack, memory-mapped (`mmap`) regions.
- Data representations: two’s complement, IEEE-754, byte endianness (big vs little), struct padding, alignment, object / array headers.
- Allocators: bump allocation, free lists, slab allocation, internal vs external fragmentation, geometric resizing growth factors.
- GC or ownership.
- Physical layout trade-offs: cache-friendly contiguous flat layouts (dynamic arrays) vs pointer-chased fragmented layouts (linked lists).

**Implement from scratch (labs, not puzzles)**

- Dynamic array: $O(1)$ amortized geometric resizing.
- Singly, doubly, and circular linked lists with sentinel / dummy boundary nodes.
- Stacks; circular-buffer bounded queues; double-ended queues (deques).
- Hash tables: custom hash functions, load-factor resize thresholds, separate chaining vs open addressing (linear probing / Robin Hood).
- Binary search trees; what AVL / Red-Black rotations are *for*; array-backed binary heaps (sift-up, sift-down, $O(n)$ heapify).

**Checkpoint:** hash table + heap + dynamic array from memory. Draw a list-walk cache miss. Provide structural invariant logic for dynamic-array resizing, hash-table rehashing, and binary-heap balancing.

### I — Computer architecture

- Stack frames.
- L1 / L2 / L3 caches, ~64-byte cache lines, spatial vs temporal locality, pointer chasing, MESI coherence, false sharing.
- Latency numbers: register / L1 / LLC / DRAM / SSD / network RTT.

**Do:** row-major vs column-major timing; blocked walk or a tiny cache simulator. Draw on paper a CPU cache miss caused by pointer chasing and a false-sharing scenario across two cores.

**Checkpoint:** a drawing that predicts a miss and a false-share.

### Q — Testing strategy

- Test pyramid: unit, integration, **contract**, end-to-end.
- TDD as a short loop.
- Test doubles: fakes, stubs, mocks, spies.
- Dependency injection to isolate clocks, file systems, and network boundaries.
- Property tests where the invariant is stable.
- **Load, soak, chaos** as experiments you will rerun under P: define the hypothesis and the metric here; execute them on the capstone.

**Checkpoint:** deleting a branch fails a test. One contract test between two modules. CI green on a clean clone.

### E — OOP + low-level design

- SOLID with one deliberate violation of each principle. GRASP (information expert, controller, cohesion, coupling).
- Dependency injection.
- UML enough to interview: class, sequence, state.
- Named refactorings: extract method / class, replace conditional with polymorphism, introduce parameter object, move method, replace temp with query, decompose god class. Practice on a tangled ~80-line service.

**Machine-coding drills (thread-safe, timed)**

- In-memory key-value store with TTL and eviction (LRU / LFU).
- Local token-bucket rate limiter.
- Multi-level parking lot.
- Concurrent seat-reservation / movie-ticket booking engine.
- Elevator controller.
- Logger with pluggable sinks.

Protect shared state, minimize the critical section, prevent deadlocks.

**Checkpoint:** one drill in ~35 minutes — types, invariant, thread-safety, full / empty / conflict tests. One named refactoring applied with tests still green.

### D — Design patterns

- **GoF:** Factory Method, Builder, Adapter, Decorator, Proxy, Strategy, Observer, State, Command. Singleton only as a counterexample.
- **Concurrency:** pool, producer-consumer, future.
- **Resilience:** retry with full jitter, timeout, circuit breaker, bulkhead, dead-letter queue (DLQ).
- **Enterprise:** Repository, Unit of Work, DTO, transactional outbox, saga, BFF / gateway.

**Checkpoint:** Decorator + State + breaker, each with a “do not use when.”

### Phase 1 binary checkpoint

Draw on paper a CPU cache miss caused by pointer chasing and a false-sharing scenario. Recite structural invariants for dynamic-array resizing, hash-table rehashing, and binary-heap balancing from memory. Complete a 35-minute thread-safe LLD design specification.

---

# Phase 2 — Machine and wire

**Pillars: J K L V W**

Focus: OS kernels, network stacks, systems introspection, cryptography, web platform.

### J — Operating systems

- Processes vs threads: virtual address space isolation, Process Control Blocks (PCB), Thread Control Blocks (TCB), context-switch overhead.
- Kernel synchronization: mutexes, condition variables, counting semaphores, spinlocks, atomic Compare-And-Swap (CAS).
- Concurrency hazards: data races, priority inversion, thread starvation, lost wakeups, the four Coffman deadlock conditions.
- Memory virtualization: multi-level page tables, Translation Lookaside Buffers (TLB), page faults, page replacement algorithms.
- Container isolation: Linux namespaces and control groups (`cgroups`).

**Labs:** mini-shell process manager (`fork`, `exec`, `wait`); bounded buffer using condition variables with predicate loop guards; label `/proc/self/maps`.

**Resource:** *Operating Systems: Three Easy Pieces (OSTEP)*.

**Checkpoint:** narrate `ls`; name deadlock by Coffman; no lost wakeup.

### L — Tooling

- POSIX filesystem: `/proc` virtual filesystem, file descriptors, `stdin` / `stdout` / `stderr`, pipes, redirection.
- Diagnostics: `htop`, `vmstat`, `iostat`, `ss` / `netstat`, `lsof`, `strace`.
- Debuggers: `gdb` (C / Go) or `jdb` / `jcmd` (Java) — breakpoints, backtrace, watch.
- Profiles: `perf` / pprof / JFR, flame graphs. Sanitizers: ASan, TSan, UBSan.
- Git DAG internals: blobs, trees, commits, annotated tags as SHA-hashed objects; detached HEAD; interactive rebase (`git rebase -i`); squash; cherry-pick; disaster recovery via `git reflog`. CI.

**Resources:** *Pro Git* Chapter 10; MIT *The Missing Semester of Your CS Education*.

**Checkpoint:** gdb / jdb backtrace on a crash you caused; before / after number in a lab note; lost dangling commit recovered via `reflog`.

### K — Networking

- Transport: TCP 3-way handshake (`SYN` → `SYN-ACK` → `ACK`), 4-way teardown, `TIME_WAIT` socket state, sliding-window flow control, congestion control (slow start, congestion avoidance).
- I/O multiplexing: blocking vs non-blocking I/O, event-driven loops (`epoll`, `kqueue`, Java NIO), level-triggered vs edge-triggered notification.
- Application protocols: DNS resolution lifecycle; HTTP/1.1 head-of-line blocking vs HTTP/2 binary framing and multiplexed streams vs HTTP/3 / QUIC over UDP.
- Bidirectional communication: WebSockets vs HTTP long-polling vs Server-Sent Events (SSE).
- Proxies, load-balancer idle timeouts. TLS sits above TCP — constructions live in V.

**Labs:** framed TCP echo server that respects sequential stream boundaries; minimal HTTP/1.1 static file server.

**Resource:** *Computer Networking: A Top-Down Approach* (Kurose & Ross), selected chapters.

**Checkpoint:** 1000 framed messages intact. Articulate the precise network lifecycle that produces `TIME_WAIT`.

### V — Cryptography essentials

- Threat model: confidentiality, integrity, authenticity. CSPRNG.
- Symmetric / asymmetric primitives: AEAD (AES-GCM), collision-resistant hashes, public-key key exchange (Diffie-Hellman / ECC).
- Distinctions: password hashing (Argon2, bcrypt + salt) ≠ general message digests; HMAC ≠ digital signatures.
- PKI: certificate chains, CAs, CSR, hostname verification, revocation as an idea.
- TLS 1.3: what is encrypted, what is authenticated, what SNI leaks.
- Footguns: roll-your-own crypto, ECB, unauthenticated ciphertext, JWT `alg=none`, missing hostname verification.

**Checkpoint:** 90-second contrast of AEAD vs hash vs MAC vs signature vs TLS; hostname verify named.

### W — Web platform

- Browser navigation pipeline: URL resolution → DNS → TCP / TLS → HTTP request / response → DOM / CSSOM → layout → paint → composite.
- Browser security models: Same-Origin Policy (SOP); CORS as a **browser** enforcement fence, not a server fence; XSS; CSRF; open redirect.
- State and storage: cookies (`HttpOnly`, `Secure`, `SameSite`), LocalStorage, SessionStorage, IndexedDB.
- HTTP cache: `Cache-Control`, `ETag`, `Vary`.
- JS event loop: macro vs micro tasks.

**Checkpoint:** SOP vs CORS vs CSRF in three distinct, non-overlapping sentences.

### Phase 2 binary checkpoint

Articulate the network lifecycle that causes `TIME_WAIT`. Define SOP vs CORS vs CSRF in three non-colliding statements. Inspect an intentionally hung / crashed process with a debugger and trace the call stack. Recover a lost dangling commit using `git reflog`.

---

# Phase 3 — Data, contracts, security

**Pillars: M N R**

Focus: physical disk layout, relational theory, ACID transactions, distributed API contracts, OWASP.

### M — Storage + databases

**Physical engines**

- **B+ Trees:** high fan-out, shallow depth, sequential linked leaf pages, balance trade-offs for read-heavy disk I/O.
- **LSM Trees:** write-ahead log (WAL) for durability, mutable memtables, sequential append-only SSTables, Bloom filters to cut read amplification, tombstones, background compaction.

**Relational schema and query optimization**

- Normalization 1NF through BCNF vs pragmatic denormalization for low-latency reads.
- Indexes: clustered vs secondary non-clustered, covering, partial, leftmost-prefix rule for composite indexes.
- Execution plans: `EXPLAIN (ANALYZE, BUFFERS)` to kill sequential scans; hash vs nested-loop vs merge joins.
- Primary keys: auto-increment vs UUIDv4 (random write fragmentation) vs time-ordered UUIDv7 / ULID.

**Transactions and concurrency**

- ACID + WAL recovery for crash durability.
- Isolation: Read Uncommitted, Read Committed, Repeatable Read, Serializable.
- Anomalies: dirty reads, non-repeatable reads, phantom reads, write skew.
- Mechanisms: MVCC, pessimistic locking (`SELECT FOR UPDATE`), optimistic concurrency control (OCC) with version vectors.

**NoSQL models**

- Key-value (Redis): single-threaded event loop, Strings / Hashes / Sorted Sets, eviction (LRU / LFU), snapshot / AOF persistence.
- Wide-column (Cassandra / ScyllaDB): partition key (placement) vs clustering key (on-disk sort).
- Document (MongoDB): embed vs reference; document-level atomicity.

**Do:** crash the database mid-write and prove WAL replay; produce each isolation anomaly; prove an index with `EXPLAIN`; implement a Redis-backed limiter.

**Resources:** *Database Internals* (Alex Petrov); CMU 15-445/645 *Intro to Database Systems* (Andy Pavlo); *Designing Data-Intensive Applications* chapters 2, 3, 7; *High Performance MySQL* (selected).

**Checkpoint:** only committed data survives a crash + replay. Speak when LSM beats B+Tree.

### N — APIs

- REST: resource-oriented design, standard status codes, structured errors, keyset / cursor pagination.
- Reliability: distributed idempotency keys, safe retries, deduplication tables, conditional requests (`ETag` / `If-Match`).
- gRPC / Protocol Buffers: `.proto` schema, code generation, unary vs bidirectional streaming, status-code mapping, field-number evolution for backward / forward compatibility.
- Webhooks: HMAC-SHA256 signature verification and delivery retries with exponential backoff.
- AuthN vs AuthZ.

**Checkpoint:** two duplicate POSTs with the same idempotency key mutate state exactly once. An old client survives a newly added field. An unauthorized mutate dies on the server.

### R — Security

- OWASP Top 10 on *your* API: SQL injection via parameterized queries, XSS, CSRF, SSRF against cloud metadata endpoints, IDOR / broken object-level authorization.
- Sessions vs stateless JWT failure modes (`alg=none`, no immediate revocation).
- CORS policy as a complement to W (what the server actually emits).
- Secrets, rotation, least privilege, pinned dependencies.
- STRIDE threat modeling across API boundaries and on the capstone.

**Checkpoint:** two exploited-then-fixed vulnerabilities with tests. Authorization is not a hidden button.

### Phase 3 binary checkpoint

Kill the database during an active write and prove zero uncommitted data survived WAL replay. Write a query-optimization analysis proving a sequential scan was eliminated by an index. Build a contract test where two duplicate POSTs with the same idempotency key mutate state exactly once.

---

# Phase 4 — Many machines

**Pillars: F G O S P** (E LLD continues)

Focus: consensus, partitioning, scalability, high-level architecture, site reliability.

### F — Software architecture

- Layered, hexagonal (ports and adapters), modular monolith.
- Microservices only when failure isolation and team boundaries pay for the operational cost.
- Domain-Driven Design tactical patterns: entities, value objects, aggregates, repositories, bounded contexts.
- Asynchronous integration: event-driven choreography vs orchestrator workflows, CQRS, transactional outbox.
- Architecture Decision Records (ADRs) documenting trade-offs, constraints, and rejected alternatives.

**Checkpoint:** an ADR that rejects “two services, one database.”

### G — System design (HLD)

**4-step routine (45 minutes)**

1. Scope, constraints, and SLAs.
2. Back-of-the-envelope capacity (QPS, IOPS, read / write bandwidth, storage projections).
3. High-level block diagram.
4. Deep dive into bottlenecks, data sharding, replication lag, failure cascades, and observability.

**Building blocks:** L4 / L7 load balancers, consistent hashing + virtual nodes, cache aside / through / behind + stampede control, SQL vs KV vs search vs blob, replication, sharding, unique IDs, rate limits, logs vs queues, CDN, WebSocket / SSE.

**System archetypes (timer set)**

- URL shortener
- Distributed rate limiter
- Social news feed (push vs pull fan-out)
- Distributed message queue
- Global in-memory cache
- Chat / real-time collaboration
- Autocomplete
- Crawler
- Notifications
- Video / file-sync lite
- Booking / matching lite
- Ledger lite
- Metrics pipeline
- Distributed unique ID generator

**Resources:** *System Design Interview – An Insider’s Guide* Vols. 1 & 2 (Alex Xu); `donnemartin/system-design-primer`; DDIA.

**Checkpoint:** 45-minute recording with numbers, one deep dive, two failure modes.

### O — Distributed systems

- CAP theorem and PACELC theorem.
- Consistency spectrum: linearizability, sequential consistency, eventual consistency, session guarantees.
- Data partitioning: consistent hashing with virtual nodes to minimize re-sharding; range-based vs hash-based shards.
- Replication: single-leader, multi-leader, leaderless quorum ($R + W > N$), vector clocks, fencing tokens.
- Raft: leader election, term validation, log replication, commit rules for *this term*, compaction / snapshotting.
- Distributed transactions: two-phase commit (2PC) limitations vs saga (orchestration vs choreography).
- Delivery semantics: at-most-once, at-least-once, effectively-once via idempotent consumers + outbox.
- Messaging: push-based broker-tracked queues (RabbitMQ — ack, routing) vs pull-based append-only log partitions (Kafka — consumer groups, offsets).

**Do:** 3-process quorum; vector clocks; Raft election + log; transactional outbox.

**Resources:** DDIA; Ongaro & Ousterhout, *In Search of an Understandable Consensus Algorithm (Raft)*.

**Checkpoint:** an isolated partitioned leader cannot commit a previous-term entry without quorum. A retried Put does not double-apply.

### S — Cloud primitives

- Topology: regions, availability zones, blast-radius isolation, VPCs, public / private subnets, security groups, least-privilege IAM.
- Compute: VMs vs containers vs functions. Block storage vs object storage. Managed SQL / KV, object store, managed bus.
- DNS, TLS termination, CDN.
- High availability: multi-AZ failover. Restore a backup once. Cost is a requirement.

**Checkpoint:** multi-AZ sketch of your API; what dies with one AZ; who may assume which role.

### P — Infra + SRE

- Docker internals: namespaces (PID, NET, MNT), `cgroups` (CPU / memory throttling), copy-on-write union filesystems.
- Kubernetes: Pods, Deployments, Services, Ingress, liveness / readiness probes, HPA, PDB, requests / limits.
- Deployment patterns: rolling updates, blue-green, canary releases.
- SLI / SLO / error budget (example: 99.9% → 43.2 minutes / 30 days).
- Observability pillars: structured logging; Prometheus counters, gauges, histograms (p50 / p95 / p99); OpenTelemetry + W3C Trace Context.
- Stability: circuit breakers, exponential backoff with full jitter, bulkheads, dead-letter queues. Blameless postmortems.
- Execute the load / chaos hypotheses written in Q.

**Optional extension (not a locked pillar):** Retrieval-Augmented Generation (RAG), vector embeddings, vector databases (Pinecone, Qdrant), Approximate Nearest Neighbor search via HNSW graphs.

**Do:** containerize and deploy locally; staged failure + one-page postmortem; follow one request ID from API to database.

**Resources:** Google SRE books (`sre.google/books`).

**Checkpoint:** user-visible SLO; service survives a killed pod; one request followed end-to-end by a single trace identifier.

### Phase 4 binary checkpoint

Record an uninterrupted 45-minute system-design defense with capacity calculations and failover handling. Prove on a simulated 3-node cluster that an isolated partitioned leader cannot commit without quorum. Trace one request through network, service, and database boundaries using a single trace ID.

---

# Phase 5 — Proof of competence

**Pillar: T**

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

### Capstone — pick one

**Option A — Distributed consensus engine**  
Implement a replicated key-value store using Raft from scratch: leader election, heartbeat timeouts, replicated append-only logs, snapshotting, and client session / sequence numbers so retries do not double-apply.

**Option B — High-throughput telemetry aggregator**  
A Go / Java ingest engine processing high concurrent throughput (target 50,000+ simulated events per second) using internal ring buffers, disk-backed WAL, memory compaction, and exported Prometheus histograms. Profile artifacts live in the repository.

**Option C — Disk-backed embedded LSM-tree engine**  
A persistent key-value store with memtables, immutable SSTables, Bloom filters, append-only WAL, and background multi-level compaction. Crash + replay must be demonstrated.

### Engineering production standards

- Self-contained setup: `clone` and standard build / run commands — no hidden environment ritual.
- Deterministic test coverage: unit, integration, and chaos / failure-injection suites. Coverage is a signal, not a religion.
- Performance profiling: CPU / memory flame graphs (`pprof` or JMH) and latency benchmark reports checked into the repo.
- Architectural documentation: ADRs covering requirements, non-goals, data model, failure modes, and rollout.
- Automated CI (GitHub Actions or equivalent) green on a clean clone.

### Strategic open-source contributions

Target mature repositories: CNCF-adjacent tools, databases, distributed runtimes, language libraries (Kubernetes ecosystem, Prometheus exporters, Go / Java ORMs, LangChain / LlamaIndex core).

Contribution trajectory:

1. Author a deterministic bug-reproduction test case.
2. Clarify documentation and protocol invariants.
3. Resolve a reported functional bug.
4. Implement an optimization backed by benchmark data.

Review comments *are* the credential. Listing merged PRs into established codebases demonstrates code-review competence.

**Checkpoint:** clone-and-run README; 10-minute architectural walkthrough (schema, hardest bug resolved, behavior under 10× traffic); one merged PR that changed runtime logic, tests, or performance in an external repository.

---

# Phase 6 — Pipeline + execution

**Pillar: U**

This edition does not run a LeetCode queue. If a loop still drops an isolated puzzle, treat it as a one-off — do not rebuild pillar C.

### Strategic referral sourcing

- Ditch cold career-portal spray. Target **3 to 5 internal referrals** per opening.
- Open-source networking: message maintainers and engineers whose PRs you have interacted with or reviewed.
- Targeted outreach on LinkedIn / X to Engineering Managers and Staff+ ICs. Short notes that cite *their* engineering writing — blog posts, a specific migration, a latency problem — not a generic “I’m passionate about scale.”

### Live interview execution

**Stranger-code navigation.** Live review, debugging, and refactoring of an unfamiliar ~150-line module. Trace execution and write the missing unit tests.

**6-step live coding routine** (when a loop still asks for it)

1. Clarify inputs and edge cases.
2. State brute force.
3. Propose the optimal pattern with asymptotic bounds.
4. Dry-run a sample test case.
5. Code clean, modular, production-level syntax.
6. Trace edge cases aloud.

**Low-level design (machine coding).** Phase-1 drills, timed 35–45 minutes, modular, thread-safe, zero deadlocks.

**High-level design.** G routine, spoken, 45 minutes, with numbers.

### Behavioral delivery (STAR)

Prepare 6–8 authentic first-person stories covering:

1. A production outage or system failure and how you resolved it.
2. A technical disagreement with a peer and the compromise reached.
3. A cross-team blocker you unstuck.
4. A trade-off where you incurred or paid down technical debt.
5. An instance of pushing back on a requirement to protect availability or performance.
6. Ownership of a decision that went wrong.
7. Teaching or raising the bar on a team.

Use quantitative metrics (latency, error rate, throughput). Emphasize explicit personal actions — “I investigated,” “I isolated,” “I designed.” No ambiguous group phrasing.

### Mock practice

Pramp, interviewing.io, or human mocks. Handbooks are for loop *shape* only.

**Checkpoint:** timed LLD in under 45 minutes + 45-minute HLD mock + STAR stories that survive “what did *you* do?” Teaching note on hash-table resize **or** MVCC visibility **or** Raft commit safety. Then apply in batches.

---

## Pillar index

| # | Pillar                  | Home      | What is inside                                                              |
|---|-------------------------|-----------|-----------------------------------------------------------------------------|
| A | Language                | Phase 1   | Syntax, types, collections, errors / I/O, stdlib, runtime                   |
| B | Math + complexity       | Phase 1   | Cost language for systems — not a problem set                               |
| C | DSA                     | **OUT**   | Dropped. No LeetCode / NeetCode / family calendar                           |
| D | Design patterns         | Phase 1   | GoF + concurrency + resilience + enterprise                                 |
| E | OOP + LLD               | 1, 4, 6   | SOLID, GRASP, DI, refactoring, timed drills                                 |
| F | Software architecture   | Phase 4   | Layered, hexagonal, modular monolith, events, DDD, ADRs                     |
| G | System design           | Phase 4   | Building blocks and the 45-minute problem set                               |
| H | Runtime + memory        | Phase 1   | Address space, allocators, GC, structures you implement                     |
| I | Computer architecture   | Phase 1   | Caches, stack frames, latency numbers                                       |
| J | Operating systems       | Phase 2   | Processes, threads, VM, sync, cgroups                                       |
| K | Networking              | Phase 2   | TCP, epoll / NIO, HTTP, TLS layering, DNS, proxies                          |
| L | Tooling                 | Phase 2   | perf, gdb, sanitizers, Git internals, CI                                    |
| M | Storage + databases     | Phase 3   | B+Tree, LSM, WAL, MVCC, SQL planner, Redis                                  |
| N | APIs                    | Phase 3   | REST contracts, gRPC, idempotency, authn / authz                            |
| O | Distributed systems     | Phase 4   | Consistency, replication, sharding, Raft, queues                            |
| P | Infra + SRE             | Phase 4   | K8s, SLOs, incidents, traces, canaries                                      |
| Q | Testing strategy        | 1 then P  | Pyramid, doubles, contract, property, load / chaos                          |
| R | Security                | Phase 3   | OWASP, sessions / JWT, CORS, secrets, STRIDE                                |
| S | Cloud primitives        | Phase 4   | IAM, VPC, compute, managed stores / queues, multi-AZ                        |
| T | Engineering practice    | Phase 5   | Capstone, design docs, review, OSS PR                                       |
| U | Interview / hiring      | Phase 6   | Referrals + LLD + HLD + behavioral                                          |
| V | Cryptography            | Phase 2   | AEAD, hash vs MAC vs signature, PKI, TLS 1.3                                |
| W | Web platform            | Phase 2   | Browser path, SOP / CORS, cookies, cache, render, event loop                |

---

## Mastery bars

- [ ] Draw the invariant of an H / E artifact on paper before code
- [ ] Dynamic array, hash table, heap, bounded buffer from memory (H labs)
- [ ] One named refactoring + gdb / jdb backtrace in the repo history
- [ ] Explain cache miss, page fault, `TIME_WAIT`, write skew, old-leader Raft commit
- [ ] Distinguish SOP, CORS, CSRF, TLS hostname verify, AEAD vs hash vs signature
- [ ] `EXPLAIN` change you caused; WAL replay you caused
- [ ] Idempotent POST; contract test between two modules
- [ ] 45-minute design with numbers
- [ ] Capstone clone-runs; one merged behavioral PR; 6–8 STAR stories
- [ ] Teaching note on hash resize **or** MVCC visibility **or** Raft commit safety

---

## Resource map

| Area                    | Primary                                                                                          |
|-------------------------|--------------------------------------------------------------------------------------------------|
| Language                | *Effective Java* / *The Go Programming Language* / C++ Core Guidelines                           |
| Structures (H labs)     | Implement from the H list; `krahets/hello-algo` and `jwasham/coding-interview-university` as *lab* references only |
| Craft + architecture    | *Clean Code* / *Clean Architecture* (selected); Refactoring.Guru                                 |
| Operating systems       | *Operating Systems: Three Easy Pieces (OSTEP)*                                                   |
| Computer networking     | *Computer Networking: A Top-Down Approach* (Kurose & Ross)                                       |
| Git + tooling           | *Pro Git* Chapter 10; MIT *The Missing Semester of Your CS Education*                            |
| Storage + databases     | *Database Internals* (Petrov); CMU 15-445; DDIA ch. 2 / 3 / 7; *High Performance MySQL* selected |
| APIs                    | *gRPC: Up and Running* (Kasun Indrasiri)                                                         |
| Distributed + HLD       | DDIA; Ongaro Raft paper; Alex Xu Vols. 1 & 2; `donnemartin/system-design-primer`                 |
| LLD drills              | `ashishps1/awesome-low-level-design` as a drill-prompt list                                      |
| SRE                     | Google SRE books (`sre.google/books`)                                                            |
| Security + web          | OWASP Top 10; MDN (SOP, CORS, cookies, HTTP caching)                                             |
| Crypto                  | Boneh Crypto I (selected); Aumasson (selected)                                                   |
| Interview process       | Human mocks. `yangshun/tech-interview-handbook` for loop shape only                              |
| Quick reference         | `CyC2018/CS-Notes`; `huihut/interview`                                                           |

---

## Outside this lock

- Pillar **C** and every branded DSA syllabus (LeetCode, NeetCode, Grind 75, family calendars).
- Compilers, automata, a dedicated file-systems course.
- ML as a job. Graphics.
- RAG / HNSW stays an optional extension under P, not a locked pillar.

---

## How the three source documents were merged

| Source                         | What was kept                                                                 |
|--------------------------------|-------------------------------------------------------------------------------|
| Base Roadmap                   | FAANG / self-taught framing; language-runtime specifics (G1, ZGC, goroutine stacks); 6-step live-coding routine; capstone throughput target; referral tactics; optional applied-AI note |
| SWE Roadmap                    | Binary checkpoints; labs (mini-shell, framed TCP, WAL crash); crypto + web platform; DDD / hexagonal / ADR depth; language-agnostic runtime models; reading-list density |
| FAANG SWE Roadmap Final        | Pillar letters A–W; explicit drop of pillar C; “how to use a pillar”; suggested order; mastery bars; working rule; precise spoken checkpoints |

Nothing in the three sources that belonged to systems, craft, design, or production was dropped. Puzzle calendars were.
