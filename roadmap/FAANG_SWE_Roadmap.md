# FAANG Software Engineering Roadmap

The end-to-end engineering path for self-taught engineers.

Pick **one** primary statically typed language — **Go, Java, or C++** — and stay with it for interviews and implementations. Use C only when a lab requires it.

Pace is unset. Checkpoints are binary: fail means stay. Self-taught applicants cannot lean on university pedigree, so this roadmap replaces generic demo apps with artifacts you can draw, implement from memory, and defend.

Structures under pillar **H** are memory and runtime labs, not a puzzle syllabus. Pillar **C** (DSA / LeetCode / NeetCode / Grind 75 / family calendars) is out of this edition.

```
Phase 1  Language runtime, memory topology, primitives, craft       [A B H I E D Q]
   │
Phase 2  OS, concurrency, network, tooling, crypto, web platform    [J K L V W]
   │
Phase 3  Storage engines, databases, API contracts, security        [M N R]
   │
Phase 4  Architecture, HLD, distributed systems, cloud, SRE         [F G O S P]
   │
Phase 5  Production capstone and open-source credentials            [T]
   │
Phase 6  Interview execution, referrals, behavioral mastery         [U]
```

---

## How to use a pillar

1. **Placement check.** Can you draw the invariant, name it, and implement the artifact from memory? If yes, skip to the checkpoint.
2. **Draw before code.** Last decision, invariant, and one counterexample on paper.
3. **Build from memory.** No tab-completing through a tutorial repo.
4. **Use it in a small system.** Every artifact should serve a later pillar or the capstone.
5. **Checkpoint.** Spoken, written, and running. Fail means stay.

Working rule: draw first → implement from memory → speak the invariant → keep the test that fails if you delete the critical branch. Then move.

**Suggested order:** A → B → Q → H → I → E → D → J → L → K → V → W → M → N → R → F → G → O → S → P → T → U

| Stage   | Pillars       | What it produces                                                 |
|---------|---------------|------------------------------------------------------------------|
| Phase 1 | A B H I E D Q | Language, math, memory, architecture, OOP/LLD, patterns, testing |
| Phase 2 | J K L V W     | OS, networking, tooling, cryptography, web platform              |
| Phase 3 | M N R         | Storage engines, databases, API contracts, application security  |
| Phase 4 | F G O S P     | Architecture, HLD, distributed systems, cloud, infra/SRE         |
| Phase 5 | T             | Capstone + open-source credentials                               |
| Phase 6 | U             | Interview execution, referrals, behavioral                       |

---

# Phase 1 — Runtime, memory, primitives, craft

**Pillars:** A B H I E D Q  
**Focus:** Hardware, virtual address space, memory structures, object-oriented / modular design, testing.

Master the language runtime, hardware mental models, primitive implementations, and craft before touching the operating system.

---

### A — Language

Master the runtime. Do not treat the language as abstract syntax.

**Surface**

- Syntax, types, values vs references / pointers, equality vs identity.
- Collections and their contracts.
- Errors, I/O, resource lifetime.
- Stdlib: I/O, time, containers, concurrency entry points.
- A clean clone must run.

**Runtime of your language only**

- **Java:** object header, TLAB, mark-sweep + generational collectors (G1, ZGC idea), virtual vs platform threads, JMM happens-before.
- **Go:** work-stealing scheduler, growable / dynamic goroutine stacks, channels as happens-before, GC tri-color marking.
- **C++:** RAII, lifetime, move semantics, undefined behavior, `std::atomic` memory model.

**Universal runtime models (every language)**

- Execution: native machine-code compilation vs bytecode interpretation vs Just-In-Time (JIT).
- Memory lifecycle: deterministic manual allocation / deallocation (RAII, scope lifetimes) vs automatic GC (mark-sweep, compacting, generational, reference counting with cycle detection).
- Threads: 1:1 kernel threading (OS threads) vs M:N cooperative green threading (user-space scheduling, work-stealing runtimes). Channel mechanics and synchronization primitives.
- Concurrency semantics: memory models, happens-before, instruction reordering by compilers / CPUs, atomics.

**Resources:** *Effective Java* (Joshua Bloch) **or** *The Go Programming Language* (Alan Donovan & Brian Kernighan) **or** C++ Core Guidelines.

**Checkpoint:** idiomatic repo with tests and a wrapper. Contrast your lightweight concurrency primitive (goroutine / virtual thread / green thread) with a raw OS thread.

---

### B — Math + complexity

Big-O, Big-Ω, Big-Θ as a language for **systems costs**, not a puzzle track. Learn the rigorous definitions, then apply them to hardware.

- Recurrences for divide-and-conquer and geometric growth.
- Induction and loop invariants.
- Hashing and Bloom-filter expectations.
- Stack-frame space in deep recursion vs heap dynamic allocations.
- Asymptotic cost on hardware latencies: CPU cycles → memory bus traffic → disk I/O → network RTT.
- Graphs as mathematics.

This is the cost language for H, I, M, and O.

**Checkpoint:** costs spoken without “hash is always O(1).”

---

### H — Runtime + memory

**Address space and layout**

- Process virtual address space (VAS): text segment, data / BSS, dynamic heap, execution call stack, memory-mapped (`mmap`) regions.
- Data representations: two’s complement, IEEE-754 floating point, byte endianness (big vs little), struct padding, data-boundary alignment, object / array headers.
- Allocators: bump allocation, free lists, slab allocation, internal vs external fragmentation, geometric resizing growth factors.
- GC or ownership model for your language.
- Physical layout trade-offs: cache-friendly contiguous flat layouts (dynamic arrays) vs pointer-chased fragmented layouts (linked lists).

**Implement from scratch (labs, not puzzles)**

| Structure              | Mechanics |
|------------------------|-----------|
| Dynamic array          | $O(1)$ amortized geometric resizing |
| Linked lists           | Singly, doubly, and circular with sentinel / dummy boundary nodes |
| Stacks, queues, deques | Circular-buffer bounded queues, double-ended queues |
| Hash tables            | Custom hash functions, load-factor resize thresholds, separate chaining vs open addressing (linear probing / Robin Hood hashing) |
| BST / heaps            | Binary-search-tree invariants; what AVL / Red-Black rotations are *for*; array-backed binary min / max heaps (sift-up, sift-down, $O(n)$ heapify) |

**Checkpoint:** hash table + heap + dynamic array from memory. Draw a list-walk cache miss. Recite structural invariants for dynamic-array resizing, hash-table rehashing, and binary-heap balancing.

---

### I — Computer architecture

- Stack frames and calling conventions.
- Cache hierarchy: L1 / L2 / L3, ~64-byte cache lines, spatial vs temporal locality, pointer chasing and the cache misses it causes, MESI coherence, false sharing across cores.
- Latency hierarchy: register < L1 < LLC < DRAM < SSD < network RTT.

**Do:** row-major vs column-major timing; blocked walk or a tiny cache simulator. Draw a CPU cache miss from pointer chasing and a false-sharing scenario across two cores.

**Checkpoint:** a drawing that predicts a miss and a false-share.

---

### Q — Testing strategy

- Test pyramid: unit → integration → **contract** → end-to-end.
- TDD as a short, tight loop.
- Test doubles: fakes, stubs, mocks, spies — and when to use each. Mocking frameworks for your language.
- Dependency injection to isolate clocks, file systems, and network boundaries.
- Property-based tests where the invariant is stable.
- Load, soak, and chaos experiments: define the hypothesis and metric here; execute them on the capstone under P.

**Checkpoint:** deleting a critical branch fails a test. One contract test between two modules. CI green on a clean clone.

---

### E — OOP + low-level design

**Principles and refactoring**

- SOLID, applied to isolate dependencies and cut coupling — with one deliberate violation of each principle.
- GRASP: information expert, controller, cohesion, coupling.
- Dependency injection.
- UML at interview level: class, sequence, and state diagrams / state machines, plus interfaces.
- Named refactorings: extract method / class, replace conditional with polymorphism, introduce parameter object, move method, replace temp with query, decompose god class. Practice on a tangled ~80-line service.

**Machine-coding drills (thread-safe, 35–45 minutes)**

Clean OOP schemas, class diagrams, interfaces, and state machines under time. Protect shared state, minimize the critical section, prevent deadlocks.

1. In-memory key-value store with TTL and eviction (LRU / LFU)
2. Local / distributed token-bucket rate limiter
3. Multi-level parking lot
4. Concurrent seat-reservation / movie-ticket booking engine
5. Elevator controller
6. Logger with pluggable sinks

**Checkpoint:** one drill in ~35 minutes — types, invariant, thread-safety, full / empty / conflict tests. One named refactoring applied with tests still green.

---

### D — Design patterns

- **GoF:** Factory Method, Builder, Adapter, Decorator, Proxy, Strategy, Observer, State, Command. Singleton only as a counterexample.
- **Concurrency:** thread pool, producer-consumer, future / promise.
- **Resilience:** retry with full jitter, timeout, circuit breaker, bulkhead, dead-letter queue (DLQ).
- **Enterprise:** Repository, Unit of Work, DTO, transactional outbox, Saga, BFF / API gateway.

**Checkpoint:** Decorator + State + circuit breaker, each with a “do not use when.”

---

### Phase 1 binary checkpoint

- [ ] Draw a CPU cache miss from pointer chasing and a false-sharing scenario across two cores.
- [ ] Recite structural invariants for dynamic-array resizing, hash-table rehashing, and binary-heap balancing from memory.
- [ ] Complete a 35-minute thread-safe LLD design specification (types + invariant + thread-safety + tests).
- [ ] Deleting a branch fails a test. CI is green on a clean clone.

---

# Phase 2 — OS, network, tooling, crypto, web

**Pillars:** J K L V W  
**Focus:** OS kernels, network stacks, systems introspection, cryptography, web platform.

Bridge the language to operating-system fundamentals, network mechanics, and low-level tools.

---

### J — Operating systems

- **Processes vs threads:** virtual-address-space isolation, Process Control Blocks (PCB), Thread Control Blocks (TCB), context-switch overhead.
- **Kernel synchronization:** mutexes, condition variables, counting semaphores, spinlocks, atomic Compare-And-Swap (CAS).
- **Concurrency hazards:** data races, priority inversion, thread starvation, lost wakeups, the four Coffman deadlock conditions.
- **Memory virtualization:** virtual-to-physical translation, multi-level page tables, Translation Lookaside Buffers (TLB), page faults, page replacement algorithms / policies.
- **Container isolation:** Linux namespaces and control groups (`cgroups`).

**Labs**

- Mini-shell process manager: `fork`, `exec`, `wait`.
- Bounded buffer with condition variables and predicate loop guards (no lost wakeups).
- Label `/proc/self/maps` — identify every segment.

**Resource:** *Operating Systems: Three Easy Pieces (OSTEP)* (Remzi & Andrea Arpaci-Dusseau).

**Checkpoint:** narrate the full lifecycle of `ls`; name deadlock by all four Coffman conditions; demonstrate no lost wakeup in the bounded buffer.

---

### K — Networking

- **Transport:** TCP 3-way handshake (`SYN` → `SYN-ACK` → `ACK`), 4-way teardown, `TIME_WAIT` socket state, sliding-window flow control, congestion control (slow start, congestion avoidance).
- **I/O multiplexing:** blocking vs non-blocking I/O, event-driven loops (`epoll`, `kqueue`, Java NIO), level-triggered vs edge-triggered notification.
- **Application protocols:** DNS resolution lifecycle; HTTP/1.1 head-of-line blocking vs HTTP/2 binary framing and multiplexed streams vs HTTP/3 / QUIC over UDP.
- **Bidirectional comms:** WebSockets vs HTTP long-polling vs Server-Sent Events (SSE).
- **Proxies and load balancers:** idle timeouts, keep-alive semantics. TLS sits above TCP — constructions live in V.

**Labs**

- Framed TCP echo server that respects sequential stream boundaries (1,000 messages intact).
- Minimal HTTP/1.1 static file server.

**Resource:** *Computer Networking: A Top-Down Approach* (James Kurose & Keith Ross), selected chapters.

**Checkpoint:** 1,000 framed messages intact. Articulate the network lifecycle that produces `TIME_WAIT`.

---

### L — Tooling

- **POSIX filesystem:** `/proc` virtual filesystem, file descriptors, `stdin` / `stdout` / `stderr`, pipes, redirection.
- **Diagnostics:** `htop` (process states), `vmstat` (memory paging), `iostat` (disk I/O), `ss` / `netstat` (sockets), `lsof` (open files), `strace` (syscall interception).
- **Debuggers:** `gdb` (C / Go) or `jdb` / `jcmd` (Java) — breakpoints, backtrace, watchpoints.
- **Profilers:** `perf` / pprof / JFR, CPU flame graphs, memory-leak detection, thread-contention analysis. Sanitizers: ASan, TSan, UBSan.
- **Git DAG internals:** immutable objects — blobs, trees, commits, annotated tags as SHA-hashed objects; detached HEAD; interactive rebase (`git rebase -i`); squash; cherry-pick; disaster recovery via `git reflog`. CI pipelines.

**Resources:** *Pro Git* (Scott Chacon & Ben Straub), Chapter 10: *Git Internals*; MIT *The Missing Semester of Your CS Education*.

**Checkpoint:** `gdb` / `jdb` backtrace on a crash you caused; a before / after performance number in a lab note; a lost dangling commit recovered via `git reflog`.

---

### V — Cryptography essentials

- **Threat model:** confidentiality, integrity, authenticity. CSPRNG.
- **Symmetric / asymmetric primitives:** Authenticated Encryption with Associated Data (AEAD / AES-GCM), collision-resistant hashes, public-key key exchange (Diffie-Hellman / elliptic curve).
- **Distinctions:** password hashing (Argon2, bcrypt + salt) ≠ general message digests; HMAC ≠ digital signatures.
- **PKI:** certificate chains, Certificate Authorities (CA), CSR, hostname verification, revocation.
- **TLS 1.3:** handshake mechanics; what is encrypted, what is authenticated, what SNI leaks.
- **Footguns:** roll-your-own crypto, ECB mode, unauthenticated ciphertext, JWT `alg=none`, missing hostname verification.

**Checkpoint:** 90-second contrast of AEAD vs hash vs MAC vs signature vs TLS. Hostname verification named and explained.

---

### W — Web platform

- **Browser navigation pipeline:** URL resolution → DNS → TCP / TLS → HTTP request / response → DOM / CSSOM construction → layout → paint → composite.
- **Browser security models:** Same-Origin Policy (SOP); CORS as a **browser** enforcement fence, not a server fence; XSS; CSRF; open redirect.
- **State and storage:** cookies (`HttpOnly`, `Secure`, `SameSite`), LocalStorage, SessionStorage, IndexedDB.
- **HTTP cache:** `Cache-Control`, `ETag`, `Vary`.
- **JS event loop:** macro tasks vs micro tasks.

**Checkpoint:** SOP vs CORS vs CSRF in three distinct, non-overlapping sentences.

---

### Phase 2 binary checkpoint

- [ ] Articulate the network lifecycle that causes `TIME_WAIT`.
- [ ] Define SOP vs CORS vs CSRF in three non-colliding statements.
- [ ] Inspect an intentionally hung / crashed process with a debugger and trace the call stack.
- [ ] Recover a lost dangling commit using `git reflog`.

---

# Phase 3 — Data, contracts, security

**Pillars:** M N R  
**Focus:** Physical disk layout, relational theory, ACID transactions, distributed API contracts, OWASP.

Master how data is laid out on disk, queried under concurrency, and communicated across services.

---

### M — Storage + databases

**Physical engines**

- **B+ Trees:** high fan-out, shallow search depth, sequential linked leaf pages — optimal for read-heavy disk I/O.
- **LSM Trees:** write-ahead log (WAL) for durability, mutable memtables, sequential append-only SSTables, Bloom filters to cut read amplification, tombstones, background multi-level compaction.

**Relational schema and query optimization**

- Normalization 1NF through BCNF vs pragmatic denormalization for low-latency reads.
- Indexes: clustered vs secondary non-clustered, covering indexes, partial indexes, leftmost-prefix rule for composite indexes.
- Execution plans: `EXPLAIN (ANALYZE, BUFFERS)` to kill sequential / full-table scans; hash vs nested-loop vs merge joins.
- Primary keys: sequential auto-increment vs random UUIDv4 (B-Tree page fragmentation and random I/O) vs time-ordered UUIDv7 / ULID (index-friendly).

**Transactions and concurrency**

- ACID + WAL crash recovery for durability.
- Isolation: Read Uncommitted → Read Committed → Repeatable Read → Serializable (ANSI SQL).
- Anomalies: dirty reads, non-repeatable reads, phantom reads, write skew.
- Mechanisms: Multi-Version Concurrency Control (MVCC), pessimistic row locking (`SELECT FOR UPDATE`), Optimistic Concurrency Control (OCC) with version vectors.

**NoSQL models**

- **Key-value (Redis):** single-threaded event loop, Strings / Hashes / Sorted Sets, eviction (LRU / LFU), snapshot / AOF persistence.
- **Wide-column (Cassandra / ScyllaDB):** partition key (placement) vs clustering key (on-disk sort); read / write paths.
- **Document (MongoDB):** embed vs reference; document-level atomicity / locking.

**Do:** crash the database mid-write and prove WAL replay; produce each isolation anomaly; prove an index change with `EXPLAIN`; implement a Redis-backed rate limiter.

**Resources:** *Database Internals* (Alex Petrov); CMU 15-445/645 *Intro to Database Systems* (Andy Pavlo); *Designing Data-Intensive Applications* chapters 2, 3, 7 (Martin Kleppmann); *High Performance MySQL* (Silvia Botros & Jeremy Tinley).

**Checkpoint:** only committed data survives crash + WAL replay. Speak when LSM beats B+Tree and why.

---

### N — APIs

- **REST:** resource-oriented design, standard HTTP status codes, structured errors, keyset / cursor pagination.
- **Reliability:** distributed idempotency keys, safe retries, deduplication tables, conditional requests (`ETag` / `If-Match`).
- **gRPC / Protocol Buffers:** `.proto` schema / IDL, code generation, unary vs bidirectional streaming RPCs, gRPC status-code mapping, field-number evolution / wire-format rules for backward / forward compatibility.
- **Webhooks:** HMAC-SHA256 signature verification and delivery retries with exponential backoff.
- **AuthN vs AuthZ:** enforce authorization on the server, never as a hidden UI element.

**Checkpoint:** two duplicate POSTs with the same idempotency key mutate state exactly once. An old client survives a newly added field. An unauthorized mutate dies on the server.

---

### R — Security

- **OWASP Top 10 on your API:** SQL injection (parameterized queries), XSS, CSRF, SSRF against cloud metadata endpoints, IDOR / broken object-level authorization.
- **Sessions and tokens:** stateful sessions vs stateless JWT failure modes (`alg=none`, no immediate revocation).
- **CORS policy:** server-side enforcement as a complement to W (what the server actually emits).
- **Secrets and hygiene:** rotation, least privilege, pinned dependencies.
- **STRIDE** threat modeling across API boundaries and on the capstone.

**Checkpoint:** two vulnerabilities exploited, then fixed with regression tests. Authorization is not a hidden button.

---

### Phase 3 binary checkpoint

- [ ] Kill the database during an active write and prove zero uncommitted data survived WAL replay.
- [ ] Write a query-optimization analysis proving a sequential scan was eliminated by an index (`EXPLAIN` output included).
- [ ] Build a contract test: two duplicate POSTs with the same idempotency key mutate state exactly once.

---

# Phase 4 — Many machines

**Pillars:** F G O S P (E LLD continues)  
**Focus:** Consensus, partitioning, scalability, high-level architecture, site reliability.

Design under load, pass machine-coding interviews, and deploy.

---

### F — Software architecture

- **Styles:** layered, hexagonal (ports and adapters), modular monolith. Microservices only when failure isolation and team / domain boundaries pay for the operational cost.
- **Domain-Driven Design (tactical):** entities, value objects, aggregates, repositories, bounded contexts.
- **Async integration:** event-driven choreography vs orchestrator workflows, CQRS, transactional outbox.
- **Architecture Decision Records (ADRs):** trade-offs, constraints, and rejected alternatives for every non-trivial decision.

**Checkpoint:** an ADR that rejects “two services sharing one database” with reasoned trade-offs.

---

### G — System design (HLD)

**4-step routine (45 minutes)**

1. Scope, constraints, and SLAs.
2. Back-of-the-envelope capacity: QPS, IOPS, read / write bandwidth, disk / storage projections.
3. High-level block diagram.
4. Deep dive: bottlenecks, data sharding, replication lag, failure cascades, observability.

**Building blocks:** L4 / L7 load balancers, consistent hashing + virtual nodes, cache-aside / write-through / write-behind + stampede control, SQL vs KV vs search vs blob, replication, sharding, unique IDs, rate limits, logs vs queues, CDN, WebSocket / SSE.

**System archetypes (timer set)**

| System | Focus |
|--------|-------|
| URL shortener | Hash collision, redirect latency, analytics |
| Distributed rate limiter | Token bucket, sliding window, Redis atomic ops |
| Social news feed | Push vs pull fan-out, cache warming |
| Distributed message queue | At-least-once, ordering, dead-letter |
| Global in-memory cache | Eviction, consistency, stampede |
| Chat / real-time collaboration | WebSocket management, presence, conflict resolution |
| Autocomplete / typeahead | Trie vs inverted index, latency budget |
| Web crawler | Politeness, dedup, distributed frontier |
| Notification system | Fan-out, delivery guarantees, throttling |
| Video / file sync (lite) | Chunking, dedup, CDN, resumable upload |
| Booking / matching (lite) | Seat lock, optimistic concurrency |
| Ledger (lite) | Double-entry, idempotency, audit trail |
| Metrics pipeline | Cardinality, aggregation, retention |
| Distributed unique ID generator | Snowflake, ULID, clock skew |

**Resources:** *System Design Interview – An Insider’s Guide* Vols. 1 & 2 (Alex Xu); `donnemartin/system-design-primer`; *DDIA*.

**Checkpoint:** uninterrupted 45-minute recording with capacity numbers, one deep dive, two failure modes.

---

### O — Distributed systems

- **Theorems:** CAP and PACELC.
- **Consistency spectrum:** linearizability → sequential consistency → eventual consistency → session guarantees.
- **Partitioning:** consistent hashing with virtual nodes to minimize re-sharding; range-based vs hash-based shards.
- **Replication:** single-leader, multi-leader, leaderless quorum ($R + W > N$), vector clocks, fencing tokens.
- **Raft:** leader election, term validation, log replication, commit rules for *this term only*, compaction / snapshotting.
- **Distributed transactions:** two-phase commit (2PC) limitations vs Saga (orchestration vs choreography).
- **Delivery semantics:** at-most-once, at-least-once, effectively-once / exactly-once via idempotent consumers + transactional outbox.
- **Messaging:** push-based broker-tracked queues (RabbitMQ — ack, routing, DLQ) vs pull-based append-only log partitions (Kafka — consumer groups, offsets, compaction, offset retention).

**Do:** 3-process quorum; vector-clock merge; Raft election + log; transactional outbox.

**Resources:** *Designing Data-Intensive Applications* (Martin Kleppmann); Ongaro & Ousterhout, *In Search of an Understandable Consensus Algorithm (Raft)*.

**Checkpoint:** an isolated partitioned leader cannot commit a previous-term entry without quorum. A retried `Put` does not double-apply.

---

### S — Cloud primitives

- **Topology:** regions, Availability Zones (AZs), blast-radius isolation, VPCs, public / private subnets, security groups, least-privilege IAM.
- **Compute:** VMs vs containers vs serverless functions.
- **Storage:** block vs object vs managed SQL / KV / search. Managed bus / queue.
- **Edge:** DNS, TLS termination at load balancer / CDN.
- **High availability:** multi-AZ failover and disaster-recovery validation. Restore a backup at least once. Cost is a requirement.

**Checkpoint:** multi-AZ sketch of your API; what dies with one AZ; which IAM role may assume which other role.

---

### P — Infra + SRE

**Containers and orchestration**

- Docker internals: Linux namespaces (PID, NET, MNT), `cgroups` (CPU / memory throttling), copy-on-write union filesystems / layers.
- Kubernetes: Pods, Deployments, Services, Ingress, liveness / readiness probes, Horizontal Pod Autoscaling (HPA), PDB, requests / limits.
- Deployment patterns: rolling updates, blue-green cutovers, canary releases.

**Reliability**

- SLI / SLO / error budget (example: 99.9% → 43.2 minutes downtime / 30 days).
- Observability pillars: structured logging; Prometheus counters, gauges, histograms (p50 / p95 / p99); OpenTelemetry + W3C Trace Context.
- Cascading-failure defenses: circuit breakers, exponential backoff with full jitter, bulkheads, dead-letter queues. Blameless postmortems.
- Execute the load / chaos hypotheses written in Q.

**Optional extension (not a locked pillar):** applied AI design — Retrieval-Augmented Generation (RAG), vector embeddings, vector databases (Pinecone, Qdrant), Approximate Nearest Neighbor (ANN) search via HNSW graphs.

**Do:** containerize and deploy locally; inject a staged failure and write a one-page postmortem; follow one request ID from API to database.

**Resources:** Google Site Reliability Engineering books (`sre.google/books`).

**Checkpoint:** user-visible SLO; service survives a killed pod; one request traced end-to-end by a single trace identifier.

---

### Phase 4 binary checkpoint

- [ ] Record an uninterrupted 45-minute system-design defense with capacity calculations and failover handling.
- [ ] Prove on a simulated 3-node cluster that an isolated partitioned leader cannot commit without quorum.
- [ ] Trace one request through network, service, and database layers using a single trace ID.

---

# Phase 5 — Proof of competence

**Pillar:** T  
**Focus:** Real systems, benchmarking, profiling, open-source collaboration.

Replace pedagogical portfolio projects with verifiable, production-grade artifacts.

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
A replicated key-value store using Raft from scratch: leader election, heartbeat timeouts, replicated append-only log, snapshotting, and client session / sequence numbers so retries do not double-apply.

**Option B — High-throughput telemetry aggregator**  
A Go / Java ingest engine processing 50,000+ simulated events per second using internal ring buffers, disk-backed WAL, memory compaction, and exported Prometheus histograms. CPU / memory flame graphs live in the repo.

**Option C — Disk-backed embedded LSM-tree engine**  
A persistent key-value store with memtables, immutable SSTables, Bloom filters, append-only WAL, and background multi-level compaction. Crash + WAL replay must be demonstrated.

### Engineering production standards

- Self-contained setup: `clone` and standard build / run — no hidden environment ritual.
- Deterministic tests: unit, integration, and chaos / failure-injection suites. Coverage is a signal, not a religion (target >85% as a useful bar).
- Performance profiling: CPU / memory flame graphs (`pprof` or JMH) and latency benchmark reports checked into the repo.
- Architectural documentation: ADRs covering requirements, non-goals, data model, design constraints, performance trade-offs, failure modes, and rollout.
- Automated CI/CD (GitHub Actions or equivalent) green on a clean clone.

### Strategic open-source contributions

Target mature repositories: CNCF-adjacent tools, databases, distributed runtimes, language libraries (Kubernetes ecosystem, Prometheus exporters, Go / Java ORMs, LangChain / LlamaIndex core).

**Contribution trajectory**

1. Author a deterministic bug-reproduction test case.
2. Clarify documentation and protocol invariants.
3. Resolve a reported functional bug.
4. Implement an optimization backed by benchmark data.

Review comments *are* the credential. Merged PRs into established codebases demonstrate code-review competence.

**Checkpoint:** clone-and-run README works on a fresh machine. 10-minute architectural walkthrough: schema, primary design trade-offs, hardest bug resolved, behavior under 10× traffic. One merged PR that changed runtime logic, tests, or performance in an external repository.

---

# Phase 6 — Pipeline + execution

**Pillar:** U  
**Focus:** Live technical execution, architecture defense, targeted referrals, structured storytelling.

This roadmap does not run a LeetCode queue. If an interviewer drops an isolated puzzle, treat it as a one-off — do not rebuild pillar C.

---

### Strategic referral sourcing

- Ditch cold career-portal spray. Target **3–5 internal referrals** per open role.
- Open-source networking: message maintainers and engineers whose PRs you have reviewed or interacted with.
- Targeted outreach on LinkedIn / X to Engineering Managers and Staff+ ICs. Short notes that cite *their* engineering writing — blog posts, a specific migration, a latency problem — not “I’m passionate about scale.”

---

### Live interview execution

**Stranger-code navigation.** Live review, debugging, and refactoring of an unfamiliar ~150-line module. Trace execution, identify bugs, write the missing unit tests.

**6-step live coding routine** (when a loop still asks for it)

1. Clarify inputs and edge cases.
2. State brute force.
3. Propose the optimal pattern with asymptotic bounds.
4. Dry-run a sample test case on paper.
5. Code clean, modular, production-level syntax.
6. Trace edge cases aloud.

**Low-level design (machine coding).** Phase-1 drills, timed 35–45 minutes, modular, domain-encapsulated, thread-safe, zero deadlocks.

**High-level design.** G routine, spoken and visual, 45 minutes, with numbers — capacity, storage engines, consensus, resilience.

---

### Behavioral delivery (STAR)

Prepare 6–8 authentic first-person stories covering:

1. A production outage or system failure and how you resolved it.
2. A technical disagreement with a peer and the compromise reached.
3. A cross-team blocker you unstuck.
4. A trade-off where you incurred or paid down technical debt.
5. Pushing back on a requirement to protect availability or performance.
6. Ownership of a decision that went wrong.
7. Teaching or raising the bar on a team.

Use quantitative metrics (latency, error rate, throughput). Emphasize explicit personal actions — “I investigated,” “I isolated,” “I designed.” No ambiguous group phrasing.

---

### Mock practice

Pramp, interviewing.io, or peer / human mocks. `yangshun/tech-interview-handbook` for loop *shape* only.

**Checkpoint:** timed LLD in under 45 minutes + 45-minute HLD mock + STAR stories that survive “what did *you* do?” Teaching note on hash-table resize **or** MVCC visibility **or** Raft commit safety. Then apply in batches.

---

### Phase 6 binary checkpoint

- [ ] Pass a mock LLD drill in under 45 minutes (modular, thread-safe, tested).
- [ ] Pass a 45-minute HLD mock with capacity numbers.
- [ ] Deliver a clear verbal explanation of MVCC visibility, hash-table collision handling, or Raft commit safety.
- [ ] Complete all STAR stories without ambiguous group phrasing.

---

# Appendices

## A1 — Pillar index

| # | Pillar                | Phase   | Inside |
|---|-----------------------|---------|--------|
| A | Language              | 1       | Syntax, types, collections, errors / I/O, stdlib, runtime (GC, threads, atomics) |
| B | Math + complexity     | 1       | Cost language for systems — not a problem set |
| C | DSA                   | **OUT** | Dropped. No LeetCode / NeetCode / Grind 75 / family calendars |
| D | Design patterns       | 1       | GoF + concurrency + resilience + enterprise |
| E | OOP + LLD             | 1, 4, 6 | SOLID, GRASP, DI, refactoring, timed drills |
| F | Software architecture | 4       | Layered, hexagonal, modular monolith, events, DDD, ADRs |
| G | System design (HLD)   | 4       | Building blocks and the 45-minute problem set |
| H | Runtime + memory      | 1       | Address space, allocators, GC / ownership, structures you implement |
| I | Computer architecture | 1       | Caches, stack frames, calling conventions, latency numbers, false sharing |
| J | Operating systems     | 2       | Processes, threads, VM, sync, cgroups, container isolation |
| K | Networking            | 2       | TCP, epoll / NIO, HTTP/1/2/3, DNS, proxies, WebSockets, SSE |
| L | Tooling               | 2       | perf / pprof, gdb, sanitizers, Git DAG internals, CI |
| M | Storage + databases   | 3       | B+Tree, LSM, WAL, MVCC, SQL planner, Redis, NoSQL |
| N | APIs                  | 3       | REST contracts, gRPC, idempotency, authn / authz |
| O | Distributed systems   | 4       | Consistency, replication, sharding, Raft, queues, delivery semantics |
| P | Infra + SRE           | 4       | Docker, K8s, SLOs, incidents, traces, canaries |
| Q | Testing strategy      | 1 → P   | Pyramid, doubles, contract, property, load / chaos |
| R | Security              | 3       | OWASP, sessions / JWT, CORS, secrets, STRIDE |
| S | Cloud primitives      | 4       | IAM, VPC, compute spectrum, managed stores / queues, multi-AZ HA |
| T | Engineering practice  | 5       | Capstone, design docs, review, merged OSS PR |
| U | Interview / hiring    | 6       | Referrals + LLD + HLD + behavioral STAR |
| V | Cryptography          | 2       | AEAD, hash vs MAC vs signature, PKI, TLS 1.3 |
| W | Web platform          | 2       | Browser pipeline, SOP / CORS, cookies, HTTP cache, event loop |

---

## A2 — Mastery bars

Before claiming readiness:

- [ ] Draw the invariant of any H / E artifact on paper before touching code
- [ ] Dynamic array, hash table, heap, and bounded buffer implemented from memory (H labs)
- [ ] One named refactoring + `gdb` / `jdb` backtrace in the repo history
- [ ] Explain: cache miss, page fault, `TIME_WAIT`, write skew, old-leader Raft commit attempt
- [ ] Distinguish: SOP vs CORS vs CSRF; TLS hostname verify; AEAD vs hash vs MAC vs signature
- [ ] `EXPLAIN` query-plan change you caused; WAL replay you caused and verified
- [ ] Idempotent POST contract test between two modules
- [ ] 45-minute system design with real capacity numbers
- [ ] Capstone clone-runs cleanly; one merged OSS PR; 6–8 STAR behavioral stories
- [ ] Teaching note on hash-table resize **or** MVCC visibility **or** Raft commit safety

---

## A3 — Resource map

| Area                  | Primary |
|-----------------------|---------|
| Language runtime      | *Effective Java* (Bloch) / *The Go Programming Language* (Donovan & Kernighan) / C++ Core Guidelines |
| Memory structures (H) | Implement from the H list; `krahets/hello-algo` and `jwasham/coding-interview-university` as *lab* references only |
| Craft + architecture  | *Clean Code* / *Clean Architecture* (Robert C. Martin, selected); Refactoring.Guru |
| Operating systems     | *Operating Systems: Three Easy Pieces (OSTEP)* (Arpaci-Dusseau) |
| Computer networking   | *Computer Networking: A Top-Down Approach* (Kurose & Ross) |
| Git + tooling         | *Pro Git* Chapter 10 (Chacon & Straub); MIT *The Missing Semester of Your CS Education* |
| Storage + databases   | *Database Internals* (Petrov); CMU 15-445/645 (Pavlo); *DDIA* ch. 2 / 3 / 7; *High Performance MySQL* (Botros & Tinley) |
| APIs                  | *gRPC: Up and Running* (Kasun Indrasiri) |
| Distributed systems   | *Designing Data-Intensive Applications* (Kleppmann); Ongaro Raft paper |
| System design (HLD)   | *System Design Interview* Vols. 1 & 2 (Alex Xu); `donnemartin/system-design-primer` |
| LLD drills            | `ashishps1/awesome-low-level-design` as a drill-prompt list |
| SRE                   | Google SRE books (`sre.google/books`) |
| Security + web        | OWASP Top 10; MDN Web Docs (SOP, CORS, cookies, HTTP caching) |
| Cryptography          | Boneh Crypto I (selected); Aumasson *Serious Cryptography* (selected) |
| Interview process     | Human mocks (Pramp, interviewing.io); `yangshun/tech-interview-handbook` for loop shape only |
| Quick reference       | `CyC2018/CS-Notes`; `huihut/interview` |

---

## A4 — Language-agnostic core reading list

| Domain                    | Primary text / resource |
|---------------------------|-------------------------|
| Operating systems         | *Operating Systems: Three Easy Pieces (OSTEP)* (Remzi & Andrea Arpaci-Dusseau) |
| Computer networking       | *Computer Networking: A Top-Down Approach* (James Kurose & Keith Ross) |
| Storage & databases       | *Database Internals* (Alex Petrov); CMU 15-445 *Intro to Database Systems* (Andy Pavlo) |
| Distributed systems       | *Designing Data-Intensive Applications (DDIA)* (Martin Kleppmann); *In Search of an Understandable Consensus Algorithm (Raft)* (Diego Ongaro) |
| System design (HLD)       | *System Design Interview – An Insider’s Guide (Vols. 1 & 2)* (Alex Xu); `donnemartin/system-design-primer` |
| Low-level design (LLD)    | `ashishps1/awesome-low-level-design` (drill prompts); *Refactoring.Guru* |
| Systems tooling & Git     | *Pro Git* (Chapter 10: Git Internals); MIT *The Missing Semester of Your CS Education* |
| Infrastructure & SRE      | Google Site Reliability Engineering books (`sre.google/books`) |
| Security & web            | OWASP Top 10; MDN Web Docs (SOP, CORS, cookies, HTTP caching) |

---

## A5 — Outside this roadmap

Explicitly excluded:

- Pillar **C** and every branded DSA syllabus (LeetCode, NeetCode, Grind 75, family calendars).
- Compilers, automata theory, a dedicated file-systems course.
- ML / AI as a primary job track. Graphics programming.
- RAG / HNSW / vector databases — optional extension under P, not a locked requirement.
