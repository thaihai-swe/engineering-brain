# FAANG Software Engineering Roadmap — Final

**Edition:** systems, craft, design, production.  
**Out of this edition:** pillar **C** (DSA / LeetCode / NeetCode / family calendars).  
**Language:** one of **Go, Java, or C++**. C only for labs that need it.  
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

Structures you implement under **H** (dynamic array, hash table, heap, lists, bounded buffer) are memory/runtime labs, not a puzzle syllabus.

---

## How to use a pillar

1. Placement check — can you draw it, name the invariant, and implement the artifact from memory? If yes, skip to the checkpoint.
2. Draw / trace before code — last decision, invariant, counterexample on paper.
3. Build the named artifact from memory — no tab-complete tour of a tutorial repo.
4. Use it in a small system — the artifact should serve a later pillar or the capstone.
5. Checkpoint — spoken + written + running. Fail means stay.

## Suggested order

A Language → B Math + complexity → Q Testing → H Runtime + memory → I Architecture → E OOP/LLD → D Patterns → J OS → L Tooling → K Networking → V Crypto → W Web platform → M Storage/DB → N APIs → R Security → F Architecture → G System design → O Distributed → S Cloud → P Infra/SRE → T Capstone + OSS → U Interview + referrals.

---

## End-to-end map

| Stage   | Pillars     | What it produces                                              |
|---------|-------------|---------------------------------------------------------------|
| Phase 1 | A B H I E D Q | Language, math, memory, architecture, OOP/LLD, patterns, testing |
| Phase 2 | J K L V W   | OS, networking, tooling, crypto essentials, web platform      |
| Phase 3 | M N R       | Storage engines, databases, API contracts, application security |
| Phase 4 | F G O S P   | Architecture, HLD, distributed systems, cloud, infra/SRE      |
| Phase 5 | T           | Capstone + open-source credentials                            |
| Phase 6 | U           | Interview execution, referrals, behavioral                    |

Pillar **C** is omitted on purpose.

---

# Phase 1 — Runtime, memory, primitives, craft
**A B H I E D Q**

### A — Language

Syntax, types, values vs references/pointers, equality vs identity. Collections and their contracts. Errors, I/O, resource lifetime. Stdlib (I/O, time, containers, concurrency entry). A clean clone must run.

**Runtime (your language only)**

- Java: object header, TLAB, mark-sweep + generational (G1/ZGC idea), virtual vs platform threads, JMM happens-before
- Go: work-stealing scheduler, growable goroutine stacks, channels as happens-before, GC coloring cartoon
- C++: RAII, lifetime, move, UB, `std::atomic` memory model

**Resources:** *Effective Java* **or** *The Go Programming Language* **or** C++ Core Guidelines.

**Checkpoint:** idiomatic repo + tests + wrapper. Contrast your lightweight concurrency with an OS thread.

### B — Math + complexity

Big-O, Big-Ω, Big-Θ as a way to talk about systems costs. Recurrences for divide-and-conquer and geometric growth. Graphs as mathematics. Induction and loop invariants. Hashing / Bloom expectation. Stack-frame space vs heap space.

This is cost language for H / I / M / O — not a problem-set track.

**Checkpoint:** costs spoken without “hash is always O(1).”

### H — Runtime + memory

Address space: text, data, heap, stack, mmap.  
Layout: two’s complement, IEEE-754, endianness, alignment, padding, object/array headers.  
Allocators: bump, free-list, geometric growth, fragmentation.  
GC or ownership.  
Contiguous arrays vs pointer-chasing lists.

**Implement (labs, not puzzles):** dynamic array; singly/doubly/circular lists with sentinels; stack; circular-buffer queue; deque; hash table (your hash, load-factor resize, chaining + open-addressing sketch); BST + what AVL/red-black rotation is for; binary heap (sift-up/down, heapify).

**Checkpoint:** hash table + heap + dynamic array from memory. Draw a list-walk cache miss.

### I — Computer architecture

Stack frames. L1/L2/L3, ~64B lines, spatial vs temporal locality, pointer chasing, MESI, false sharing. Latency numbers (register / L1 / LLC / DRAM / SSD / RTT).

**Do:** row-major vs column-major timing; blocked walk or tiny cache simulator.

**Checkpoint:** a drawing that predicts a miss and a false-share.

### Q — Testing strategy

Pyramid: unit, integration, **contract**, e2e.  
TDD as a short loop. Doubles: fake, stub, mock, spy. DI for clock, time, IO, neighbors. Property tests where the invariant is stable.  
**Load, soak, chaos** as experiments you will rerun under P: define the hypothesis and the metric here; execute them on the capstone.

**Checkpoint:** deleting a branch fails a test. One contract test between two modules. CI green on a clean clone.

### E — OOP + low-level design

SOLID with one violation each. GRASP (expert, controller, cohesion, coupling). DI. UML enough to interview: class, sequence, state.

**Refactoring catalog (named):** extract method/class, replace conditional with polymorphism, introduce parameter object, move method, replace temp with query, decompose god class. Practice on a tangled 80-line service.

**Machine-coding drills:** in-memory KV + TTL + eviction; local rate limiter; multi-level parking lot; concurrent seat booking; elevator; logger with pluggable sinks. Thread-safety: minimize the critical section; no deadlock.

**Checkpoint:** one drill in ~35 minutes: types, invariant, thread-safety, full/empty/conflict tests. One refactoring applied with tests still green.

### D — Design patterns

**GoF:** Factory Method, Builder, Adapter, Decorator, Proxy, Strategy, Observer, State, Command (Singleton only as a counterexample).  
**Concurrency:** pool, producer-consumer, future.  
**Resilience:** retry + full jitter, timeout, circuit breaker, bulkhead, DLQ.  
**Enterprise:** Repository, Unit of Work, DTO, outbox, saga, BFF/gateway.

**Checkpoint:** Decorator + State + breaker, each with “do not use when.”

---

# Phase 2 — Machine and wire
**J K L V W**

### J — Operating systems

Process vs thread: VAS, PCB, TCB, context-switch cost.  
VM: page tables, TLB, faults, replacement.  
Sync: mutex, condvar, semaphore, spinlock, CAS.  
Races, starvation, four Coffman deadlock conditions.  
cgroups + namespaces.

**Do:** mini-shell (fork/exec/wait); bounded buffer with predicate loops; label `/proc/self/maps`.

**Resource:** OSTEP.

**Checkpoint:** narrate `ls`; name deadlock by Coffman; no lost wakeup.

### L — Tooling

Linux: `/proc`, fds, stdin/stdout/stderr, pipes, redirection.  
Diagnostics: `htop`, `vmstat`, `iostat`, `ss`, `lsof`, `strace`.  
**Debuggers:** `gdb` (C/Go) or `jdb`/`jcmd` (Java); breakpoints, backtrace, watch.  
Profiles: `perf` / pprof / JFR, flame graphs. Sanitizers: ASan, TSan, UBSan.  
Git internals: blob, tree, commit, tag; detached HEAD; rebase -i; cherry-pick; `reflog`. CI.

**Resources:** Pro Git ch. 10; Missing Semester.

**Checkpoint:** gdb/jdb backtrace on a crash you caused; before/after number in a lab note; lost commit recovered via reflog.

### K — Networking

TCP 3-way handshake, 4-way close, TIME_WAIT. Flow control vs congestion control.  
DNS life cycle. HTTP/1.1 HOL vs HTTP/2 streams vs HTTP/3/QUIC.  
WebSocket vs long-poll. Framing; epoll / Java NIO (level vs edge). Proxies, LB idle timeouts.  
TLS as the layer above TCP — constructions live in V.

**Do:** framed TCP echo; tiny HTTP/1.1 file server.

**Resource:** Kurose/Ross selected.

**Checkpoint:** 1000 framed messages intact; TIME_WAIT explained.

### V — Cryptography essentials

Threat model: confidentiality, integrity, authenticity. CSPRNG. AEAD (AES-GCM). Hash preimage/collision. Password hashing ≠ general hash (argon2/bcrypt + salt). MAC vs hash vs signature.  
**Pubkey / PKI:** DH or ECC as “agreement,” signatures as “non-repudiation,” cert chain, CSR, hostname verification, revocation as an idea.  
TLS 1.3: what is encrypted, what is authenticated, what SNI leaks.  
Footguns: roll-your-own, ECB, unauthenticated ciphertext, JWT `alg=none`, missing hostname verify.

**Checkpoint:** 90-second AEAD vs hash vs MAC vs signature vs TLS; hostname verify named.

### W — Web platform

URL → DNS → TCP/TLS → HTTP as the browser issues it. Process model. DOM / CSSOM / render tree / layout / paint / composite.  
Cookies vs Web Storage vs IndexedDB; `HttpOnly`, `Secure`, `SameSite`.  
SOP. CORS as a **browser** rule, not a server fence. XSS, CSRF, open redirect.  
HTTP cache: `Cache-Control`, ETag, Vary. JS event loop: macro vs micro tasks.

**Checkpoint:** SOP vs CORS vs CSRF in three non-colliding sentences.

---

# Phase 3 — Data, contracts, security
**M N R**

### M — Storage + databases

**Engines:** B+Tree (fan-out, linked leaves) vs LSM (WAL, memtable, SSTable, compaction, Bloom, tombstones).  
**Relational:** 1NF–BCNF vs deliberate denormalization; clustered / secondary / covering / partial; leftmost prefix; `EXPLAIN (ANALYZE, BUFFERS)`; hash vs nested-loop vs merge join; autoincrement vs UUIDv4 fragmentation vs UUIDv7/ULID.  
**Transactions:** ACID + WAL recovery; RU/RC/RR/Serializable; dirty / non-repeatable / phantom / write skew; MVCC; `SELECT FOR UPDATE`; OCC.  
**NoSQL:** Redis command loop, Strings/Hashes/ZSets, eviction; Cassandra partition vs clustering key; Mongo embed vs reference.

**Do:** crash + replay; produce each anomaly; prove an index with `EXPLAIN`; Redis limiter.

**Resources:** Petrov; CMU 15-445; DDIA ch. 2, 3, 7; *High Performance MySQL* selected.

**Checkpoint:** only committed data after crash; when LSM beats B+Tree spoken.

### N — APIs

REST resource contracts, status codes, structured errors. Keyset pagination. Idempotency keys, safe retries, dedup. ETag / If-Match.  
gRPC: `.proto`, unary vs streaming, status mapping, protobuf field-number evolution. HMAC-signed webhooks. AuthN vs AuthZ.

**Checkpoint:** two POSTs + one key → one entity; old client survives a new field; unauthorized mutate dies on the server.

### R — Security

OWASP Top 10 on *your* API. Injection, XSS, CSRF, SSRF, IDOR. Sessions vs JWT failure modes.  
CORS policy as a complement to W (what the server actually emits). Secrets, rotation, least privilege. Cloud metadata SSRF. Pinned deps. STRIDE on the capstone.

**Checkpoint:** two exploited-then-fixed vulns with tests. Authz is not a hidden button.

---

# Phase 4 — Many machines
**F G O S P** (E LLD continues)

### F — Software architecture

Layered, hexagonal / ports-adapters, modular monolith. Microservices only when failure isolation and team boundaries pay. Events: choreography vs orchestration. CQRS / event sourcing when earned. DDD tactical (entity, VO, aggregate, repository) + bounded context. ADRs.

**Checkpoint:** ADR that rejects “two services, one database.”

### G — System design

**Routine:** scope + SLAs → capacity (QPS, bandwidth, disk) → diagram → bottleneck + failure + observability.

**Blocks:** L4/L7 LB, consistent hashing + virtual nodes, cache aside/through/behind + stampede, SQL vs KV vs search vs blob, replication, sharding, unique IDs, rate limits, logs vs queues, CDN, WS/SSE.

**Timer set:** URL shortener; distributed rate limiter; news feed (push vs pull); message queue; global cache; chat; autocomplete; crawler; notifications; video / file-sync lite; booking / matching lite; ledger lite; metrics pipeline.

**Resources:** Alex Xu Vol. 1–2; `donnemartin/system-design-primer`; DDIA.

**Checkpoint:** 45-minute recording with numbers, one deep dive, two failures.

### O — Distributed systems

CAP + PACELC. Consistent hashing + virtual nodes. Single-leader, multi-leader, quorum `R+W>N`. Range vs hash shards. 2PC vs saga. Vector clocks, fencing tokens. Linearizability vs sequential vs eventual vs session guarantees.  
Raft: election, log, commit of *this term*, snapshot.  
At-most / at-least / effectively-once (idempotent consumer + outbox).  
RabbitMQ (push, ack, routing) vs Kafka (pull, partitions, consumer groups, offsets).

**Do:** 3-process quorum; vector clocks; Raft election + log; outbox.

**Resources:** DDIA; Ongaro Raft paper.

**Checkpoint:** old leader cannot commit a previous-term entry alone; retried Put does not double-apply.

### S — Cloud primitives

Regions, AZs, blast radius. IAM least privilege. VPC, subnets, security groups. VM vs container vs function. Managed SQL/KV, object store, managed bus. DNS, TLS termination, CDN. Restore a backup once. Cost as a requirement.

**Checkpoint:** multi-AZ sketch of your API; what dies with one AZ; who may assume which role.

### P — Infra + SRE

Docker: namespaces, cgroups, CoW layers.  
K8s: Pod, Deployment, Service, Ingress, probes, HPA, PDB, requests/limits.  
Rolling / blue-green / canary.  
SLI / SLO / error budget (99.9% → 43.2 min / 30 days).  
Logs, Prometheus counters/gauges/histograms (p50/p95/p99), OpenTelemetry + W3C trace context.  
Breaker, full-jitter backoff, bulkhead, DLQ. Blameless postmortem.  
Execute the load/chaos hypotheses written in Q.

RAG / embeddings / HNSW is an **optional extension**, not a locked pillar.

**Do:** containerize + local deploy; staged failure + one-page postmortem; request id API → DB.

**Resources:** Google SRE books.

**Checkpoint:** user-visible SLO; Service survives a killed pod; one request followed by id.

---

# Phase 5 — Proof
**T**

### Capstone — pick one

**A. Consensus KV** — Raft election, log, heartbeats, snapshot; client session/seq so retries do not double-apply.  
**B. Telemetry aggregator** — high ingest, ring buffer, WAL, compaction, exported histograms; profile in-repo.  
**C. Embedded LSM** — memtable, WAL, SSTables, Bloom, compaction; crash + replay.

**Bar:** tests, profile/benchmark, CI, architecture doc (requirements, non-goals, model, failures, rollout). Coverage is a signal, not a religion.

### Open source

CNCF-adjacent, databases, language libraries. Path: failing reproduction test → honest docs → bugfix → then performance. Review comments are the credential.

**Checkpoint:** clone-and-run README; 10-minute demo (schema, hardest bug, 10× traffic); PR that changed behavior.

---

# Phase 6 — Pipeline + execution
**U**

This edition does not run a LeetCode queue. If a loop still drops an isolated puzzle, treat it as a one-off — do not rebuild pillar C.

**Referrals:** 3–5 internal names per opening; people who saw your code; notes that cite *their* engineering writing.

**Live work:** read and patch a 150-line stranger function; walk a lab from H or E out loud.

**LLD:** Phase-1 drills, timed and thread-safe.  
**HLD:** G routine, spoken.  
**Behavioral:** 6–8 STAR stories — outage, disagreement, blocker, debt, failure, saying no, ownership, teaching. Numbers. “I.”

**Checkpoint:** timed LLD + 45-minute design + STAR that survives “what did *you* do?” Teaching note on hash resize **or** MVCC visibility **or** Raft commit. Then apply in batches.

---

## Pillar index

| # | Pillar | Home | What is inside |
|---|---|---|---|
| A | Language | Phase 1 | Syntax, types, collections, errors/I/O, stdlib, runtime |
| B | Math + complexity | Phase 1 | Cost language for systems — not a problem set |
| C | DSA | **OUT** | Dropped. No LeetCode / NeetCode / family calendar |
| D | Design patterns | Phase 1 | GoF + concurrency + resilience + enterprise |
| E | OOP + LLD | 1, 4, 6 | SOLID, GRASP, DI, refactoring, timed drills |
| F | Software architecture | Phase 4 | Layered, hexagonal, modular monolith, events, DDD, ADRs |
| G | System design | Phase 4 | Building blocks and the 45-minute problem set |
| H | Runtime + memory | Phase 1 | Address space, allocators, GC, structures you implement |
| I | Computer architecture | Phase 1 | Caches, stack frames, latency numbers |
| J | Operating systems | Phase 2 | Processes, threads, VM, sync, cgroups |
| K | Networking | Phase 2 | TCP, epoll/NIO, HTTP, TLS layering, DNS, proxies |
| L | Tooling | Phase 2 | perf, gdb, sanitizers, Git internals, CI |
| M | Storage + databases | Phase 3 | B+Tree, LSM, WAL, MVCC, SQL planner, Redis |
| N | APIs | Phase 3 | REST contracts, gRPC, idempotency, authn/authz |
| O | Distributed systems | Phase 4 | Consistency, replication, sharding, Raft, queues |
| P | Infra + SRE | Phase 4 | K8s, SLOs, incidents, traces, canaries |
| Q | Testing strategy | 1 then P | Pyramid, doubles, contract, property, load/chaos |
| R | Security | Phase 3 | OWASP, sessions/JWT, CORS, secrets, STRIDE |
| S | Cloud primitives | Phase 4 | IAM, VPC, compute, managed stores/queues, multi-AZ |
| T | Engineering practice | Phase 5 | Capstone, design docs, review, OSS PR |
| U | Interview / hiring | Phase 6 | Referrals + LLD + HLD + behavioral |
| V | Cryptography | Phase 2 | AEAD, hash vs MAC vs signature, PKI, TLS 1.3 |
| W | Web platform | Phase 2 | Browser path, SOP/CORS, cookies, cache, render, event loop |

---

## Mastery bars

- [ ] Draw the invariant of an H/E artifact on paper before code
- [ ] Dynamic array, hash table, heap, bounded buffer from memory (H labs)
- [ ] One named refactoring + gdb/jdb backtrace in the repo history
- [ ] Explain cache miss, page fault, TIME_WAIT, write skew, old-leader Raft commit
- [ ] Distinguish SOP, CORS, CSRF, TLS hostname verify, AEAD vs hash vs signature
- [ ] `EXPLAIN` change you caused; WAL replay you caused
- [ ] Idempotent POST; contract test between two modules
- [ ] 45-minute design with numbers
- [ ] Capstone clone-runs; one behavioral PR; 6–8 STAR stories

---

## Resource map

| Area | Primary |
|---|---|
| Language | *Effective Java* / *The Go Programming Language* / C++ Core Guidelines |
| Structures (H labs) | Implement from the H list; Refactoring.Guru for named refactors |
| Craft + architecture | *Clean Code* / *Clean Architecture* selected |
| OS | OSTEP |
| Networks | Kurose/Ross |
| Git | Pro Git ch. 10; Missing Semester |
| Storage | Petrov; CMU 15-445; DDIA 2/3/7; *High Performance MySQL* selected |
| APIs | *gRPC: Up and Running* |
| Distributed + HLD | DDIA; Alex Xu Vol. 1–2; `donnemartin/system-design-primer` |
| LLD drills | `ashishps1/awesome-low-level-design` as a drill list |
| SRE | sre.google/books |
| Interview process | Human mocks. Handbooks for loop shape only |
| Crypto | Boneh Crypto I selected; Aumasson selected |
| Web | MDN SOP / CORS / cookies / cache |

## Outside this lock

Pillar C and every branded DSA syllabus (LeetCode, NeetCode, Grind 75, family calendars). Compilers, automata, a file-systems course, ML as a job, graphics. RAG / HNSW stays optional under P.

Working rule: draw first, implement from memory, speak the invariant, keep the test that would fail if you deleted the branch. Then move.
