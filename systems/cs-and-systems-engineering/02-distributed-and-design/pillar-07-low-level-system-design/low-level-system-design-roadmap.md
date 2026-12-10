---
status: learning
tags: [systems, cs-and-systems-engineering, distributed-and-design]
updated: 2026-12
---

# 🏛️ PILLAR 7: LOW-LEVEL SYSTEM DESIGN (LLD / OOD & CLEAN ENGINEERING)
## *Granular 7-Day Mastery Roadmap, Daily Production Labs & System Design Crucible (Days 43–49)*

> **Navigation:** [⬅️ Previous: Pillar 6: High-Level System Design (HLD)](../pillar-06-high-level-system-design/high-level-system-design-roadmap.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📖 Master Specification](low-level-system-design-master-specification.md) | [Next: Pillar 8: Linux Systems Programming & Observability ➡️](../pillar-08-linux-systems-and-observability/linux-systems-observability-roadmap.md)

---

```
========================================================================================================================
                               PILLAR 7: 7-DAY LOW-LEVEL SYSTEM DESIGN TOPOLOGY
========================================================================================================================

  [ DAY 43: SOLID & CLEAN ARCHITECTURE ]    SRP / OCP / LSP Invariants ──► Hexagonal Ports & Adapters ──► ABI Stability
                                                   │
  [ DAY 44: CREATIONAL & STRUCTURAL GoF ]   Double-Checked Singletons ──► Abstract Factory ──► Decorators ──► Dynamic Proxy
                                                   │
  [ DAY 45: BEHAVIORAL GoF & STATE MACHINES] Zero-Alloc Strategy ──► Observer Event Streams ──► Command WAL ──► FSMs
                                                   │
  [ DAY 46: ADVANCED CONCURRENCY & LOCK-FREE] Producer-Consumer Bounded Queue ──► Worker Pools ──► ReaderWriterLock ──► CAS
                                                   │
  [ DAY 47: TACTICAL DDD & API SCHEMAS ]     Entities vs Value Objects ──► Domain Outbox ──► Keyset Seek ──► RFC 7807
                                                   │
  [ DAY 48: CANONICAL LLD I: CACHE & ELEVATOR] O(1) LRU/LFU Multi-Tier Cache ──► SCAN Scheduling Multi-Car Elevator
                                                   │
  [ DAY 49: CANONICAL LLD II & LLD CAPSTONE] Rate Limiting SDK ──► Concurrent Task Scheduler ──► Grand LLD Capstone
========================================================================================================================
```

---

## 🧭 CURRICULUM OVERVIEW & PEDAGOGICAL STANDARD

Low-Level System Design (LLD / OOD) governs the internal execution fabric of each binary. It defines how memory, threads, abstractions, domain boundaries, and interfaces interact within a single process space. A flawed HLD results in bottlenecks across the network; a flawed LLD results in CPU cache thrashing, deadlocks, memory leaks, unmaintainable spaghetti code, brittle ABI/API breakage, and catastrophic regressions under production load.

Every day in this 7-day curriculum adheres to our publication-grade standard:
1. **Theoretical Deep-Dive & Mathematical Invariants:** Formal invariant derivations (Barbara Liskov substitution theorem, Double-Checked Locking memory fences, Little's Law thread sizing, Keyset seek $O(\log N)$ vs Offset scan $O(N)$, Amdahl's Law speedup bounds).
2. **5W1H Systems Dimension:** What, Who, When, Where, Why, and How.
3. **Low-Level Architecture Diagrams & Class Blueprints:** Detailed ASCII UML class diagrams, memory layouts, finite state machines, and sequence traces.
4. **Hands-On Production Lab:** Zero-allocation, production code in modern C++20 (`clang++ -std=c++20 -O3 -Wall -Wextra`).
5. **Profiling Protocol:** Measuring CPU cycles, cache misses (`perf stat`), thread contention, and sanitizers (`TSan`, `ASan`).
6. **Senior / Principal Spoken Interview Drill:** Verbatim 20–30s verbal responses with architectural trade-off defense.

---

## 📅 DAY-BY-DAY CURRICULUM & PRODUCTION LAB SYLLABUS

### 📍 [DAY 43: SOLID Principles in Production, Clean Architecture & Hexagonal Ports](day-043-solid-principles-clean-architecture-hexagonal.md)
* **Pedagogical Objective:** Master Robert C. Martin's SOLID principles in high-throughput enterprise systems, Barbara Liskov's formal substitution invariant ($\phi(x) \implies \phi(y)$), Clean Architecture & Hexagonal Ports and Adapters, Application Binary Interface (ABI) stability, and preventing the "God Object" anti-pattern.
* **5W1H Taxonomy Focus:**
  * *What:* SOLID invariants, Hexagonal primary/secondary ports, and domain aggregates.
  * *Why:* Naive monolithic code breaks under independent department requirements; tight coupling to DBs prevents hermetic unit testing.
  * *How:* Inverting dependencies through interface polymorphism, isolating business entities from infrastructure adapters.
* **Hexagonal Ports & Adapters Architecture Blueprint:**
  ```
  Incoming HTTP / gRPC ──► [ Primary Adapter: OrderController ]
                                         │ (Calls Primary Port)
                                         ▼
                  ┌──────────────────────────────────────────────┐
                  │ APPLICATION CORE: UseCases & Domain Logic    │
                  │ - PlaceOrderUseCase                          │
                  │ - Aggregate: Order (Invariants & Rules)      │
                  └──────────────────────────────────────────────┘
                                         │ (Calls Secondary Port)
                                         ▼
  [ Secondary Port: IOrderRepository ] ◄── [ Secondary Adapter: PostgresRepo ]
  ```
* **Daily Production Lab:**
  - **Filename:** `day_43_clean_architecture_hexagonal.cpp`
  - **Task:** Build a production Clean Architecture domain kernel in C++20 with decoupled primary/secondary ports, strict invariant validation, mock infrastructure adapters, and hermetic unit tests.
* **Senior Spoken Drill (20–30s):**
  > *"Clean architecture isolates pure business invariants from volatile infrastructure. By enforcing the Dependency Inversion Principle, high-level use cases depend strictly on abstract primary and secondary ports rather than concrete databases or protocols. This guarantees hermetic unit testability without spinning up infrastructure and ensures long-term ABI stability as third-party dependencies evolve."*

---

### 📍 [DAY 44: Creational & Structural GoF Patterns in High-Throughput Engines](day-044-creational-structural-gof-patterns-production.md)
* **Pedagogical Objective:** Master Gang of Four (GoF) creational and structural patterns with mechanical sympathy: Thread-safe lazy Singleton with double-checked locking and memory fences (`std::memory_order_acquire`/`release`), Abstract Factory & Builder with immutable validation, Decorator stream middleware pipelines, Adapter protocol bridging, and Dynamic/Circuit-Breaker Proxies.
* **5W1H Taxonomy Focus:**
  * *What:* Factory Method, Abstract Factory, Builder, Singleton, Decorator, Adapter, and Proxy.
  * *Why:* Naive pattern usage causes excessive heap allocations and virtual method ($vtable$) dispatch cache thrashing.
  * *How:* Employing static polymorphism (CRTP), memory alignment, and explicit store-release fences to guarantee thread-safe initialization.
* **Double-Checked Locking & Memory Fence Blueprint:**
  ```
  Thread 1: GetInstance()
    ├── 1st Check: instance == null (Lock-free read!)
    ├── Lock Mutex
    ├── 2nd Check: instance == null
    │     ├── Allocate Memory
    │     ├── Execute Constructor
    │     └── Atomic Store-Release (Enforces full memory fence!)
    └── Unlock Mutex
  ```
* **Daily Production Lab:**
  - **Filename:** `day_44_gof_structural_engine.cpp`
  - **Task:** Implement a zero-allocation, thread-safe Singleton registry with explicit memory order semantics, an immutable Builder, and a composable Decorator stream processing pipeline in C++20.
* **Senior Spoken Drill (20–30s):**
  > *"When applying GoF patterns in high-throughput engines, we must account for CPU cache locality and memory fences. For instance, double-checked locking singletons require explicit store-release memory barriers to prevent the CPU and compiler from reordering pointer publication before object construction. Similarly, decorators and builders must be designed to avoid heap churn through move semantics and contiguous buffer reuse."*

---

### 📍 [DAY 45: Behavioral GoF Patterns, State Machines & Command WAL](day-045-behavioral-gof-patterns-state-machines-command.md)
* **Pedagogical Objective:** Master behavioral patterns and deterministic state transitions: Strategy pattern with zero-allocation dispatch, Observer pattern with reactive event dispatchers, Command pattern with Write-Ahead Log (WAL) undo/redo execution, explicit Finite State Machines (State Pattern) with atomic state transitions, and Chain of Responsibility interceptor middleware pipelines.
* **5W1H Taxonomy Focus:**
  * *What:* Strategy, Observer, Command, State, and Chain of Responsibility patterns.
  * *Why:* Complex business lifecycles (e.g. order state, trading orders) devolve into buggy nested switch statements without formal state machines.
  * *How:* Encapsulating state transitions into polymorphic state objects or table-driven transition matrices; encapsulating mutations into reversible command logs.
* **Finite State Machine & Command WAL Blueprint:**
  ```
  [ Client Request ] ──► [ Command Envelope ] ──► [ Append to WAL on Disk ]
                                                          │
                                                          ▼
  [ State Machine ] : [ PENDING ] ──(Authorize)──► [ AUTHORIZED ]
                             │                            │
                      (Cancel)                     (Capture)
                             ▼                            ▼
                       [ CANCELLED ]                [ SETTLED ]
  ```
* **Daily Production Lab:**
  - **Filename:** `day_45_state_machine_command_wal.cpp`
  - **Task:** Build a high-performance Finite State Machine and Command WAL execution engine in C++20 supporting atomic state transitions, undo/redo rollbacks, and recovery replay.
* **Senior Spoken Drill (20–30s):**
  > *"We avoid sprawling procedural if-else trees by formalizing business lifecycles with the State Pattern and Command logging. Encapsulating domain operations into Command objects enables transactional durability via Write-Ahead Logging and deterministic replay. Meanwhile, explicit state machines enforce state transition invariants at compile-time and runtime, eliminating invalid lifecycle progressions like settling a cancelled order."*

---

### 📍 [DAY 46: Advanced Concurrency Patterns & Lock-Free Thread Safety](day-046-advanced-concurrency-patterns-lock-free-thread.md)
* **Pedagogical Objective:** Master concurrent runtime programming beyond global mutexes: Producer-Consumer bounded ring buffers with condition variable backpressure, Worker Pools with work-stealing scheduling, Active Object actor model decoupling invocation from execution, ReaderWriterLockSlim / `std::shared_mutex` writer-preference mechanics, False Sharing elimination via 64-byte cache line padding (`alignas(64)`), and Lock-Free Compare-And-Swap (CAS) data structures.
* **5W1H Taxonomy Focus:**
  * *What:* Bounded ring buffers, work-stealing pools, reader-writer locks, atomic CAS primitives.
  * *Why:* Mutex lock contention destroys multi-core scalability; unbounded queues cause fatal OOM crashes under downstream stalls.
  * *How:* Bounding queues to force backpressure; using thread-local storage and cache-line padding to eliminate MESI cache-line invalidation storms.
* **Cache-Line Alignment & Ring Buffer Blueprint:**
  ```
  64-Byte Cache Line 1: [ Head Pointer (Atomic uint64_t) ] ── [ 56 Bytes Padding ]
  64-Byte Cache Line 2: [ Tail Pointer (Atomic uint64_t) ] ── [ 56 Bytes Padding ]
  (Zero false sharing! Head and tail can be updated concurrently without core invalidation!)
  ```
* **Daily Production Lab:**
  - **Filename:** `day_46_concurrency_lock_free_ring.cpp`
  - **Task:** Implement a high-throughput Single-Producer Single-Consumer (SPSC) / Multi-Producer Multi-Consumer (MPMC) lock-free bounded ring buffer in C++20 with cache-line padding and backpressure verification.
* **Senior Spoken Drill (20–30s):**
  > *"High-concurrency systems must eliminate lock contention and false sharing. We use bounded queues to provide explicit backpressure, preventing memory exhaustion during downstream latency spikes. To maximize throughput across cores, we apply 64-byte cache line padding between atomic head and tail pointers, preventing MESI invalidation storms, and use writer-preference read-write locks to prevent reader starvation."*

---

### 📍 [DAY 47: Tactical DDD, Domain Events & Production API Schemas](day-047-tactical-ddd-domain-events-production-api-schemas.md)
* **Pedagogical Objective:** Master Tactical Domain-Driven Design and mission-critical API schema engineering: Entities vs Value Objects vs Aggregate Roots, Domain Event dispatching with the Transactional Outbox pattern, Richardson Maturity Model (Levels 0–3), Distributed Idempotency Keys (IETF draft specification: state machines `PENDING` $	o$ `COMPLETED`), Keyset Pagination seeking $O(\log N)$ vs Offset scan cliff $O(N)$, and RFC 7807 Problem Details error representations.
* **5W1H Taxonomy Focus:**
  * *What:* Aggregates, Value Objects, Domain Events, Idempotency-Keys, Keyset pagination, RFC 7807.
  * *Why:* Primitive obsession leads to invalid domain states; offset pagination causes database I/O death on deep pages; non-idempotent APIs cause double-billing.
  * *How:* Enforcing invariants inside Aggregate Roots; using cursor-based keyset queries seek directly via B-Tree indexes; storing atomic idempotency tokens in distributed caches.
* **Idempotency Key & Keyset Pagination Blueprint:**
  ```
  KEYSET PAGINATION:
  Query: SELECT * FROM orders WHERE (created_at, id) < ('2026-11-07', 9871) ORDER BY created_at DESC, id DESC LIMIT 20;
  Complexity: O(log N) index seek directly to cursor! Stable across concurrent inserts!
  ```
* **Daily Production Lab:**
  - **Filename:** `day_47_ddd_aggregate_outbox.cpp`
  - **Task:** Build a complete Tactical DDD Aggregate Root in C++20 with Value Objects, an in-memory transactional outbox for Domain Events, an Idempotency Key cache engine, and a Keyset query generator.
* **Senior Spoken Drill (20–30s):**
  > *"Tactical DDD ensures that business rules are strictly encapsulated within Aggregate Roots, using immutable Value Objects to eliminate primitive obsession. For external contracts, we enforce RFC 7807 problem details for structured error handling, distributed idempotency keys to guarantee at-most-once execution across network retries, and keyset pagination to maintain $O(\log N)$ index seek performance without hitting offset pagination latency cliffs."*

---

### 📍 [DAY 48: Canonical LLD I: In-Memory Multi-Tier Cache & Elevator Dispatcher](day-048-canonical-lld-memory-cache-elevator-dispatcher.md)
* **Pedagogical Objective:** Master the architectural design and production implementation of two Tier-1 Big Tech canonical LLD problems:
  1. **Thread-Safe In-Memory Multi-Tier Cache:** $O(1)$ lookup and update, pluggable eviction policies (LRU via Doubly-Linked List + Hash Map, LFU via Frequency Buckets), passive/active TTL expiration, and lock striping.
  2. **Elevator Control & Dispatching System:** Multi-car elevator dispatching algorithm, SCAN / LOOK disk-scheduling elevator algorithms, State Pattern for car states (`Idle`, `MovingUp`, `MovingDown`, `DoorsOpen`), and concurrent request dispatching.
* **5W1H Taxonomy Focus:**
  * *What:* LRU/LFU cache nodes, frequency lists, elevator state machines, SCAN scheduling.
  * *Why:* Classic LLD interview problems test data structure selection, thread-safety, modular design patterns, and edge case handling under pressure.
  * *How:* Combining Hash Maps with Doubly-Linked Lists for $O(1)$ eviction; implementing LOOK elevator algorithms with priority queues partitioned by direction.
* **LRU Cache & Elevator SCAN Blueprint:**
  ```
  LRU CACHE TOPOLOGY:
  HashMap: Key ──► LinkedListNode { Key, Value, Prev, Next }
  DoublyLinkedList: [ HEAD: Most Recently Used ] <───► [ TAIL: Least Recently Used (Evict!) ]
  ```
* **Daily Production Lab:**
  - **Filename:** `day_48_lru_cache_elevator_system.cpp`
  - **Task:** Implement both a production-grade Thread-Safe LRU/LFU Cache and a Multi-Car Elevator Dispatcher with LOOK scheduling in modern C++20 with concurrent stress verification.
* **Senior Spoken Drill (20–30s):**
  > *"Designing a thread-safe LRU cache requires an $O(1)$ hash map combined with a doubly-linked list. To maximize concurrent throughput, we use lock striping across hash buckets or an upgradeable read-write lock, upgrading to an exclusive write lock only when moving nodes or evicting. For multi-car elevator systems, we decouple request dispatching from car control, using the LOOK algorithm with direction-partitioned heaps to optimize transit time and eliminate starvation."*

---

### 📍 [DAY 49: Canonical LLD II & LLD Capstone Crucible: Rate Limiter & Task Scheduler](day-049-canonical-lld-rate-limiter-task-scheduler-lld.md)
* **Pedagogical Objective:** Master two advanced canonical LLD systems and execute the Grand LLD Capstone Crucible:
  1. **High-Performance Rate Limiter Library:** Low-latency in-process SDK supporting Token Bucket, Leaky Bucket, and Sliding Window Counter with atomic CAS tokens and thread-safe tenant isolation.
  2. **Concurrent Distributed/Local Task Scheduler:** High-throughput priority task scheduler supporting delayed execution, periodic recurring jobs, worker thread stealing, and graceful cancellation.
  3. **Grand LLD Capstone Crucible:** Full-scope Staff/Principal LLD mock interview synthesis under 45-minute pressure conditions.
* **5W1H Taxonomy Focus:**
  * *What:* Token bucket refill math, min-heap delay queues, worker thread pools, capstone mock interview.
  * *Why:* Demonstrates mastery of concurrency, timing, thread pools, and architectural patterns.
  * *How:* Using monotonic clock timers (`std::chrono::steady_clock`), lock-free priority queues, and atomic token depletion.
* **Task Scheduler Priority & Delay Queue Blueprint:**
  ```
  Producer ──► Enqueue(Task, ExecuteAt: T + 500ms) ──► [ Thread-Safe Min-Heap Delay Queue ]
                                                                     │
                                                                     ▼ (Condition Variable Sleep Until Next Task)
  [ Worker Threads (Stealing) ] ◄── Dequeue Due Tasks ◄──────────────┘
  ```
* **Daily Production Lab:**
  - **Filename:** `day_49_lld_capstone_crucible.cpp`
  - **Task:** Implement a production Rate Limiter SDK and a Multi-Worker Priority Task Scheduler in C++20, followed by the Grand LLD Capstone Crucible verification harness.
* **Senior Spoken Drill (20–30s):**
  > *"In-process rate limiters must minimize lock contention on critical paths. We implement token buckets using atomic timestamp updates and mathematical refills at read time rather than background ticker threads, eliminating timer overhead. For task schedulers, we employ a thread-safe min-heap delay queue paired with worker thread stealing: workers sleep on condition variables timed to the earliest task deadline, guaranteeing exact execution with zero CPU spinning."*

---

## ⚖️ SENIOR & STAFF CANDIDATE EVALUATION RUBRIC (PILLAR 7)

```
┌──────────────────────────────┬─────────────────────────────────────────────────────────┬─────────────────────────────────────────────────────────┐
│ EVALUATION DIMENSION         │ SENIOR SYSTEMS ENGINEER (L5)                            │ STAFF / PRINCIPAL SYSTEMS ARCHITECT (L6/L7+)            │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 1. SOLID & Architecture      │ Understands SRP and OCP. Writes basic interfaces.       │ Enforces LSP formal invariants; designs Hexagonal       │
│                              │ Uses standard dependency injection.                     │ Ports & Adapters; guarantees long-term ABI stability.   │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 2. Design Patterns           │ Implements GoF patterns procedurally.                   │ Accounts for memory barriers, store-release fences,     │
│                              │ Uses singleton and factory patterns.                    │ cache locality, and zero-allocation static dispatch.    │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 3. Concurrency & Safety      │ Protects shared state with basic mutex locks.           │ Eliminates false sharing via 64B cache line padding;    │
│                              │ Understands multithreading concepts.                    │ applies lock-free CAS and bounded ring backpressure.    │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 4. Tactical DDD & APIs       │ Uses an ORM with standard CRUD endpoints.               │ Encapsulates invariants in Aggregates; designs keyset   │
│                              │ Uses offset pagination and ad-hoc error formats.        │ pagination ($O(\log N)$ seek) and RFC 7807 Problem APIs. │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 5. Canonical LLD Mastery     │ Solves LRU cache or elevator with basic locks.          │ Designs lock-striped multi-tier caches with LFU/TTL;    │
│                              │ Code works but has edge case vulnerabilities.           │ implements SCAN/LOOK dispatch and atomic rate limiters. │
└──────────────────────────────┴─────────────────────────────────────────────────────────┴─────────────────────────────────────────────────────────┘
```

---

> **Navigation:** [⬅️ Previous: Pillar 6: High-Level System Design (HLD)](../pillar-06-high-level-system-design/high-level-system-design-roadmap.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📖 Master Specification](low-level-system-design-master-specification.md) | [Next: Pillar 8: Linux Systems Programming & Observability ➡️](../pillar-08-linux-systems-and-observability/linux-systems-observability-roadmap.md)
