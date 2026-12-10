---
status: learning
tags: [systems, cs-and-systems-engineering, distributed-and-design]
updated: 2026-12
---

# 🌐 PILLAR 5: DISTRIBUTED SYSTEMS, CONSENSUS & FAULT TOLERANCE
## *Granular 7-Day Mastery Roadmap, Daily Production Labs & Consensus Crucible (Days 29–35)*

> **Navigation:** [⬅️ Previous: Pillar 4: Database Storage Engines](../../01-core-systems/pillar-04-database-internals/database-internals-roadmap.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📖 Master Specification](distributed-systems-consensus-master-specification.md) | [Next: Pillar 6: High-Level System Design (HLD) ➡️](../pillar-06-high-level-system-design/high-level-system-design-roadmap.md)

---

```
========================================================================================================================
                               PILLAR 5: 7-DAY DISTRIBUTED CONSENSUS ARCHITECTURE
========================================================================================================================

  [ DAY 29: DISTRIBUTED FOUNDATIONS ]  CAP & PACELC ──► FLP Impossibility ──► Phi-Accrual Failure Detectors
                                             │
  [ DAY 30: LOGICAL TIME & ORDERING ]  Lamport Clocks ──► Vector Clocks ──► Google TrueTime & Spanner Commit-Wait
                                             │
  [ DAY 31: CONSENSUS I: RAFT ]        Leader Election ──► Log Replication ──► Joint Consensus Dynamic Membership
                                             │
  [ DAY 32: CONSENSUS II: PAXOS ]      Multi-Paxos Phase 1 Amortization ──► Leader Leases ──► EPaxos Dependency Graphs
                                             │
  [ DAY 33: DISTRIBUTED TRANSACTIONS ] 2PC Blocking Analysis ──► 3PC ──► Sagas (Orchestrated) ──► Outbox Pattern & CDC
                                             │
  [ DAY 34: CRDTS & COLLABORATION ]    Semilattices & Monotonicity ──► PN-Counter ──► OR-Set ──► RGA Text Buffers
                                             │
  [ DAY 35: BYZANTINE FAULT TOLERANCE] PBFT 3-Phase Quorums (3f+1) ──► HotStuff Linear Views ──► Capstone Multi-Region SMR
========================================================================================================================
```

---

## 🧭 CURRICULUM OVERVIEW & PEDAGOGICAL STANDARD

Distributed computing is the science of achieving coordinated, linearizable state across untrusted networks plagued by asynchronous packet delay, clock drift, process pauses, and arbitrary node crashes.

Every day in this 7-day curriculum adheres to our publication-grade standard:
1. **Theoretical Deep-Dive & Mathematical Invariants:** Concrete formulas (Chandra-Toueg failure detector bounds, $\Phi$-Accrual normal distribution $\Phi = -\log_{10}(P_{	ext{later}}(t - t_{	ext{last}}))$, Lamport clock partial orders, TrueTime uncertainty interval $\epsilon$ and Commit-Wait duration $t_{	ext{wait}} \ge 2\epsilon$, Raft quorum intersection $\lfloor N/2 
floor + 1$, PBFT $3f + 1$ bounds).
2. **5W1H Systems Dimension:** What, Who, When, Where, Why, and How.
3. **Distributed State Machine Topologies & Wire Blueprints:** ASCII sequence ladder diagrams, RPC packet bitfields, leader election state machines, and saga compensation flows.
4. **Hands-On Production Lab:** Zero-allocation, production code in modern C++20.
5. **Network & Fault Profiling Protocol:** Simulating network partitions, packet drops, and clock skew using Linux `tc netem`, `iptables`, and eBPF tracepoints.
6. **Senior / Principal Spoken Interview Drill:** Verbatim 20–30s verbal responses with architectural trade-off defense.

---

## 📅 DAY-BY-DAY CURRICULUM & PRODUCTION LAB SYLLABUS

### 📍 [DAY 29: Distributed Foundations: CAP, PACELC, FLP & Failure Detectors](day-029-distributed-foundations-cap-pacelc-flp-failure.md)
* **Pedagogical Objective:** Master distributed system models (Synchronous vs Asynchronous vs Partially Synchronous), formal proof of the CAP Theorem (Gilbert & Lynch 2002), PACELC Theorem (Daniel Abadi), FLP Impossibility Theorem (Fischer, Lynch, Paterson 1985: consensus is impossible in an asynchronous network with even a single unannounced crash failure), and the $\Phi$-Accrual Failure Detector (Hayashibara 2004).
* **5W1H Taxonomy Focus:**
  * *What:* Network partition semantics, FLP bivalent initial states, and continuous suspicion scales.
  * *Why:* Binary heartbeat timeouts (alive vs dead) trigger catastrophic false failovers under temporary GC pauses or network hiccups.
  * *How:* Accumulating heartbeat inter-arrival history into a sliding window normal distribution and computing continuous suspicion $\Phi$.
* **Failure Detector Architecture Blueprint:**
  ```
  Heartbeat Arrival Times: [ t1, t2, t3, ... tn ]
                                 │
                                 ▼
  [ Sliding Window Estimator ] ──► Computes Mean (µ) & Variance (σ²)
                                 │
  Current Elapsed Time: Δt = now - t_last
                                 │
                                 ▼
  Probability of late arrival: P_later(Δt) = 1 - Φ((Δt - µ) / σ)
  Suspicion Level: Φ = -log10( P_later(Δt) )
  ──► If Φ > 8 (1 in 100M chance of transient delay) ──► Trigger Failover!
  ```
* **Daily Production Lab:**
  - **Filename:** `day_29_accrual_failure_detector.cpp`
  - **Task:** Implement a zero-allocation, thread-safe $\Phi$-Accrual Failure Detector in C++20 with sliding window history, Gaussian error function calculation, dynamic suspicion thresholding, and packet loss resilience tests.
* **Network Profiling Drill:**
  - Inject 5% packet loss and 50ms jitter via `tc qdisc add dev lo root netem delay 50ms 20ms loss 5%`; verify detector prevents false positive node evictions while detecting true crashes within 500ms.
* **Senior Spoken Drill (20–30s):**
  > *"The FLP Impossibility theorem proves that no deterministic consensus protocol can guarantee both safety and liveness in an asynchronous network if even one node can crash. Real-world systems achieve consensus by adopting partial synchrony models or randomized timers. To distinguish between network lag and dead nodes without false failovers, we use the $\Phi$-Accrual Failure Detector, which computes a continuous suspicion level based on historical heartbeat distributions instead of rigid static timeouts."*

---

### 📍 [DAY 30: Logical Time, Vector Clocks, TrueTime & Spanner Commit-Wait](day-030-logical-time-vector-clocks-truetime-spanner.md)
* **Pedagogical Objective:** Master the breakdown of physical clocks in distributed systems (oscillator drift, NTP jitter $\pm 100	ext{ ms}$), Lamport Timestamps ($a 	o b \implies C(a) < C(b)$), Vector Clocks (detecting causal independence / concurrent siblings), Matrix Clocks, and Google TrueTime API with Spanner Commit-Wait linearizability.
* **5W1H Taxonomy Focus:**
  * *What:* Physical vs logical clocks, Vector Clock lattices, and TrueTime uncertainty intervals $[t_{	ext{earliest}}, t_{	ext{latest}}]$.
  * *Why:* NTP clock skew causes physical timestamps to move backward or drift across servers, making them useless for ordering distributed transactions without locks.
  * *How:* Google Spanner equips datacenters with GPS receivers and atomic clocks, bounding uncertainty to $\epsilon pprox 1	ext{–}7	ext{ ms}$, and enforces the Commit-Wait Rule: delay returning until $t_{	ext{wait}} > 2\epsilon$.
* **TrueTime Commit-Wait Sequence Blueprint:**
  ```
  Transaction T1 Commit Request:
  1. Pick Commit Timestamp: s = TT.now().latest
  2. Wait out the Uncertainty: Delay client response until TT.now().earliest > s (Wait Duration = 2ε)
  3. Release Locks & Respond to Client!
  ──► Guarantees that any subsequent Transaction T2 will observe TT.now().earliest > s!
  ──► Perfect External Consistency (Linearizability) across the Globe without cross-DC locks!
  ```
* **Daily Production Lab:**
  - **Filename:** `day_30_truetime_commit_wait_engine.cpp`
  - **Task:** Build a simulated TrueTime API in C++20 with bounded clock uncertainty $\epsilon$, transactional commit-wait barrier, and a multi-version read snapshot engine proving linearizable read consistency across simulated nodes.
* **Storage Profiling Drill:**
  - Measure transaction commit latency as clock uncertainty $\epsilon$ varies from $1	ext{ ms}$ to $10	ext{ ms}$; demonstrate $100\%$ linearizable read visibility without distributed read locks.
* **Senior Spoken Drill (20–30s):**
  > *"Physical clocks cannot be synchronized perfectly across servers due to relativistic drift and network jitter. Google Spanner solves this using TrueTime: by pairing atomic clocks with GPS receivers, clock uncertainty is strictly bounded to $\epsilon \le 7	ext{ ms}$. Under the Commit-Wait rule, a transaction waits out $2\epsilon$ before releasing its commit timestamp. This guarantees that any transaction started after $T_1$ receives a strictly greater timestamp, enabling linearizable multi-region reads without acquiring cross-datacenter read locks."*

---

### 📍 [DAY 31: Consensus Protocols I: Raft Leader Election & Log Replication](day-031-consensus-protocols-raft-leader-election-log.md)
* **Pedagogical Objective:** Master State Machine Replication (SMR), Raft Consensus Protocol (Ongaro & Ousterhout 2014): Server roles (Follower, Candidate, Leader), Randomized election timers ($150	ext{–}300	ext{ ms}$), `RequestVote` and `AppendEntries` RPCs, Log Replication Invariants (Election Safety, Leader Append-Only, Log Matching, Leader Completeness), Joint Consensus dynamic cluster membership changes ($	ext{Config}_{	ext{old,new}}$), and Log Compaction / Snapshotting.
* **5W1H Taxonomy Focus:**
  * *What:* Quorum intersections ($\lfloor N/2 
floor + 1$), term numbers, commit indexes, and log entries.
  * *Why:* Paxos was notoriously difficult to understand and implement correctly in production; Raft decomposes consensus into independent subproblems (leader election, log replication, safety).
  * *How:* Randomized timers prevent split votes; candidate must prove its log is at least as up-to-date as the majority to win an election.
* **Raft State Machine & Log Replication Blueprint:**
  ```
  Follower ──(Timeout)──► Candidate ──(Majority Votes)──► Leader
     ▲                         │                            │
     └──────(Higher Term)──────┴────────(Higher Term)───────┘

  LEADER LOG:   [ T1: x=1 ] [ T1: y=2 ] [ T2: z=3 (Committed) ]
  FOLLOWER 1:   [ T1: x=1 ] [ T1: y=2 ] [ T2: z=3 ] ──► MATCH!
  FOLLOWER 2:   [ T1: x=1 ] [ T1: y=2 ] ──────────► AppendEntries overwrites & syncs!
  ```
* **Daily Production Lab:**
  - **Filename:** `day_31_raft_consensus_engine.cpp`
  - **Task:** Implement a complete, multi-threaded 3-node/5-node Raft consensus engine in C++20 with randomized election timers, term promotion, log replication, commit index advancement, and split-brain partition recovery.
* **Network Profiling Drill:**
  - Simulate a network partition isolating the leader into a 2-node minority; assert that the 3-node majority elects a new leader and continues committing, while the minority stalls. Heal the partition and verify minority log reconciliation.
* **Senior Spoken Drill (20–30s):**
  > *"Raft ensures State Machine Replication safety through its Leader Completeness Property: a candidate can only win an election if its log is at least as up-to-date as a majority of nodes, measured by last term and log index. Because any committed entry resides on a majority of nodes, the new leader is guaranteed to contain all previously committed entries. Randomized election timers mitigate split-vote livelocks, delivering sub-second failover upon leader failure."*

---

### 📍 [DAY 32: Consensus Protocols II: Multi-Paxos, Synods & Leader Leases](day-032-consensus-protocols-multi-paxos-synods-leader.md)
* **Pedagogical Objective:** Master Classic Paxos (Leslie Lamport 1998): Phase 1 (Prepare / Promise) and Phase 2 (Accept / Accepted), Proposers, Acceptors, Learners, Quorum intersection proofs, Dueling proposers livelock, Multi-Paxos optimization: Electing a stable leader to collapse Phase 1 into a single initial handshake, amortizing all subsequent log commits to a single Phase 2 RTT (1-RTT writes!), Leader Leases: Granting time-bounded leader authority via local monotonic timers, enabling 0-RTT local reads from the leader without contacting acceptors! Read-Index optimization: Leader queries quorum for latest commit index before executing local read, EPaxos (Egalitarian Paxos): Leaderless consensus with dynamic dependency tracking.
* **5W1H Taxonomy Focus:**
  * *What:* Paxos instance slots, ballot numbers, leader leases, and Egalitarian Paxos dependency graphs.
  * *Why:* Classic Paxos requires 2 RTTs per write and suffers from dueling proposers; Multi-Paxos slashes write latency to 1 RTT and leader leases slash read latency to 0 RTT.
  * *How:* Granting a leader lease where acceptors promise not to elect another leader for duration $\Delta t$; the leader serves linearizable reads directly from memory as long as its local monotonic clock $< 	ext{lease\_expiry}$.
* **Multi-Paxos Phase 1 Amortization Blueprint:**
  ```
  CLASSIC PAXOS (Every Instance):
  Proposer ──(Prepare n)──────► Acceptors (RTT 1)
  Proposer ◄──(Promise n, v)──── Acceptors
  Proposer ──(Accept n, v)─────► Acceptors (RTT 2)
  Proposer ◄──(Accepted)──────── Acceptors

  MULTI-PAXOS (Stable Leader):
  Phase 1 Executed ONCE at Leader Startup!
  Instance 1: Leader ──(Accept n, 1, v1)──► Acceptors (1 RTT Write!)
  Instance 2: Leader ──(Accept n, 2, v2)──► Acceptors (1 RTT Write!)
  Read Query: Served LOCALLY in 0 RTT via Leader Lease!
  ```
* **Daily Production Lab:**
  - **Filename:** `day_32_multi_paxos_engine.cpp`
  - **Task:** Build a Multi-Paxos cluster engine in C++20 with Phase 1 amortization, Phase 2 slot replication, monotonic clock leader lease management, and Read-Index verification.
* **Network Profiling Drill:**
  - Benchmark write throughput comparing Classic Paxos (2 RTT) vs Multi-Paxos (1 RTT); measure 0-RTT read latency under active leader lease.
* **Senior Spoken Drill (20–30s):**
  > *"While Classic Paxos requires two full round-trips for every decision, Multi-Paxos amortizes Phase 1 across the lifetime of a stable leader, reducing consensus writes to a single round-trip (Phase 2). To achieve zero-round-trip linearizable reads, we use Leader Leases: acceptors grant the leader exclusive authority for a time window bounded by monotonic clocks, allowing the leader to serve reads directly from RAM without network round-trips."*

---

### 📍 [DAY 33: Distributed Transactions: 2PC, 3PC, Sagas & Outbox CDC](day-033-distributed-transactions-2pc-3pc-sagas-outbox-cdc.md)
* **Pedagogical Objective:** Master atomic commitment protocols across heterogeneous storage systems, Two-Phase Commit (2PC): Prepare phase, Commit phase, The 2PC Blocking Problem (coordinator crash leaving participants holding locks indefinitely), Three-Phase Commit (3PC): Pre-Commit phase and why it fails under network partitions, The Saga Pattern for microservices: Compensating transactions ($C_1, \dots, C_n$), Orchestration vs Choreography, The Dual-Write Problem, and the Transactional Outbox Pattern with Debezium Change Data Capture (CDC).
* **5W1H Taxonomy Focus:**
  * *What:* 2PC protocol states, Saga compensating state machines, and outbox event tables.
  * *Why:* Synchronous 2PC holds distributed locks, causing severe throughput collapse and cascading outages in microservices.
  * *How:* Sagas decompose distributed transactions into local ACID transactions paired with compensating actions; the Outbox pattern guarantees at-least-once event publication via database WAL tailing.
* **Transactional Outbox & Saga Orchestration Blueprint:**
  ```
  CLIENT REQUEST ──► [ Saga Orchestrator ]
                            │
        ┌───────────────────┼───────────────────┐
        ▼ (Step 1)          ▼ (Step 2)          ▼ (Step 3)
  [ Order Service ]   [ Payment Service ]   [ Inventory Service ]
  Local DB Txn:       Local DB Txn:         Local DB Txn:
  - Insert Order      - Charge Card         - Reserve Stock (FAILS!)
  - Insert Outbox     - Insert Outbox                  │
        │                   │                          ▼
  Debezium CDC        Debezium CDC          [ SAGA COMPENSATION! ]
  Tails WAL           Tails WAL             - Refund Payment ($C_2$)
  Emits to Kafka      Emits to Kafka        - Cancel Order ($C_1$)
  ```
* **Daily Production Lab:**
  - **Filename:** `day_33_distributed_transaction_orchestrator.cpp`
  - **Task:** Build a Saga Orchestrator in C++20 with forward state machine execution, compensating rollback handlers on simulated participant failure, and a Transactional Outbox CDC event publisher.
* **Profiling Drill:**
  - Simulate participant failure on Step 3 of a 5-step Saga; assert 100% execution of compensating transactions ($C_2, C_1$) and zero orphaned distributed state.
* **Senior Spoken Drill (20–30s):**
  > *"Two-Phase Commit provides atomic commitment across databases but is a synchronous blocking protocol: if the coordinator crashes after participants vote Yes, resources remain locked indefinitely. In modern microservice architectures, we replace 2PC with the Saga pattern: each service executes a local ACID transaction and emits domain events via the Transactional Outbox pattern tailed by CDC. If a downstream step fails, the orchestrator triggers compensating transactions backward to restore eventual consistency."*

---

### 📍 [DAY 34: Conflict-Free Replicated Data Types (CRDTs) & Collaborative Text](day-034-conflict-free-replicated-data-types-crdts.md)
* **Pedagogical Objective:** Master Strong Eventual Consistency (SEC) without central consensus, Conflict-Free Replicated Data Types (CRDTs / Shapiro et al. 2011), Mathematical foundations: Bounded semilattices, partial orders, join/least upper bound ($\sqcup$), Monotonicity, Commutativity, Associativity, Idempotency ($x \sqcup x = x$), State-Based (CvRDT) vs Operation-Based (CmRDT), PN-Counter, OR-Set (Observed-Remove Set), and Sequence/Text CRDTs: Replicated Growable Array (RGA), Logoot, Yjs/Automerge fractional indexing algorithms for real-time collaborative editing.
* **5W1H Taxonomy Focus:**
  * *What:* Bounded semilattices, join-irreducible elements, unique element tags, and fractional positions.
  * *Why:* Consensus protocols (Raft/Paxos) require quorums and network connectivity, preventing offline edits and low-latency peer-to-peer collaboration.
  * *How:* Designing data structures whose concurrent update operations commute and converge deterministically when merged, guaranteeing zero merge conflicts.
* **CRDT Semilattice & Text RGA Blueprint:**
  ```
  CvRDT MERGE INVARIANT: S_merged = S_A ⊔ S_B
  - Associative: (A ⊔ B) ⊔ C = A ⊔ (B ⊔ C)
  - Commutative: A ⊔ B = B ⊔ A
  - Idempotent:  A ⊔ A = A

  RGA COLLABORATIVE TEXT BUFFER:
  Node [ID: (1, NodeA), Val: 'H'] ──► Node [ID: (2, NodeA), Val: 'i']
                                             ▲
                                             │ Concurrent Insertions!
  Peer B inserts '!' at ID: (3, NodeB)       │
  Peer C inserts '?' at ID: (3, NodeC) ──────┘
  Deterministic Tie-Breaking: (3, NodeC) > (3, NodeB) ──► Converges to "Hi?!" on ALL peers!
  ```
* **Daily Production Lab:**
  - **Filename:** `day_34_crdt_engine.cpp`
  - **Task:** Implement a C++20 CRDT library containing a PN-Counter, an Observed-Remove Set (OR-Set), and an RGA collaborative text buffer with deterministic tie-breaking and out-of-order peer synchronization.
* **Profiling Drill:**
  - Execute 50,000 concurrent insertions and deletions across 3 simulated offline peers; merge peer states in random orders and assert 100% bitwise string equality across all peers.
* **Senior Spoken Drill (20–30s):**
  > *"CRDTs achieve Strong Eventual Consistency without central consensus or locks. In state-based CRDTs, states form a bounded join-semilattice where the merge function is mathematically associative, commutative, and idempotent. For collaborative rich-text editing, Sequence CRDTs like RGA assign unique monotonically increasing timestamps and client IDs to every character, ensuring that out-of-order peer syncs deterministically converge to the identical document on all devices."*

---

### 📍 [DAY 35: Byzantine Fault Tolerance, PBFT & Pillar 5 Capstone Crucible](day-035-byzantine-fault-tolerance-pbft-pillar-5-capstone.md)
* **Pedagogical Objective:** Master Crash Fault Tolerance (CFT: $N \ge 2f + 1$) vs Byzantine Fault Tolerance (BFT: $N \ge 3f + 1$), Malicious actors, message tampering, equivocation, Practical Byzantine Fault Tolerance (PBFT / Castro & Liskov 1999): View changes, 3-Phase protocol: Pre-Prepare, Prepare ($2f+1$ votes), Commit ($2f+1$ votes), Cryptographic digests and digital signatures, Modern BFT evolution: Tendermint BFT, HotStuff (linear view change $O(N)$ communication complexity, threshold signatures), and execute the Pillar 5 Capstone Crucible.
* **5W1H Taxonomy Focus:**
  * *What:* Byzantine failures, $3f+1$ quorum bounds, digital signature verifications, and view change state machines.
  * *Why:* CFT protocols (Raft/Paxos) trust all participants; a single compromised node emitting conflicting messages can split the entire cluster.
  * *How:* Requiring two overlapping $2f+1$ voting rounds (Prepare and Commit) across $3f+1$ nodes ensures that even if $f$ nodes are malicious and lie, the honest nodes will always agree on the exact sequence of state machine transitions.
* **PBFT 3-Phase Consensus Blueprint:**
  ```
  CLIENT ──(Request)──► PRIMARY (Leader)
                           │
  [ PRE-PREPARE ]          ├──(m, v, n, d)──► Replicas (0..3)
                           │
  [ PREPARE ]              Replicas broadcast Prepare(v, n, d, i) to ALL peers
                           Wait for 2f + 1 valid Prepare votes ──► Node is PREPARED!
                           │
  [ COMMIT ]               Replicas broadcast Commit(v, n, d, i) to ALL peers
                           Wait for 2f + 1 valid Commit votes ──► Node is COMMITTED!
                           │
  REPLICAS ──(Reply)──────► CLIENT (Client accepts result after f + 1 identical replies!)
  ```
* **Pillar 5 Capstone Crucible & Mock Interview:**
  * **System Design Problem:** *"Design a Globally Distributed Linearizable Transactional Storage Engine spanning 5 Cloud Regions achieving 100,000 commits/sec with Multi-Raft consensus partitions, Google TrueTime commit-wait ordering, non-blocking Read-Index queries, and cross-region disaster recovery."*
  * **Verbatim Spoken Defense:** Synthesizing all of Pillar 5 under 45-minute Principal Distributed Systems Architect interview conditions.

---

## ⚖️ SENIOR & STAFF CANDIDATE EVALUATION RUBRIC (PILLAR 5)

```
┌──────────────────────────────┬─────────────────────────────────────────────────────────┬─────────────────────────────────────────────────────────┐
│ EVALUATION DIMENSION         │ SENIOR SYSTEMS ENGINEER (L5)                            │ STAFF / PRINCIPAL SYSTEMS ARCHITECT (L6/L7+)            │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 1. Distributed Foundations   │ Knows CAP theorem trade-offs.                           │ Formalizes PACELC latency trade-offs; proves FLP        │
│                              │ Uses basic heartbeat timeouts for health checks.        │ impossibility; implements Phi-accrual failure detectors.│
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 2. Time & Ordering           │ Understands clock drift and NTP limitations.            │ Explains Google TrueTime uncertainty intervals (ε);     │
│                              │ Uses Lamport timestamps for causal debugging.           │ proves Spanner commit-wait linearizability math.        │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 3. Consensus Protocols       │ Explains Raft leader election and log replication.      │ Proves Raft Leader Completeness; implements Multi-Paxos │
│                              │ Understands majority quorums (N/2 + 1).                 │ Phase 1 amortization, Leader Leases, and Read-Index.    │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 4. Distributed Transactions  │ Knows 2PC coordinates multi-database commits.           │ Identifies 2PC blocking vulnerability; designs Saga     │
│                              │ Avoids distributed transactions when possible.          │ orchestrations paired with Outbox pattern and CDC.      │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 5. Eventual Consistency      │ Uses optimistic locking and conflict resolution.        │ Proves CRDT semilattice monotonicity and idempotency;   │
│                              │ Understands eventual consistency concepts.              │ designs RGA text buffers for collaborative editing.     │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 6. Byzantine Fault Tolerance │ Understands that blockchain uses BFT consensus.         │ Proves 3f + 1 quorum bounds; traces PBFT Pre-Prepare,   │
│                              │ Differentiates crash vs Byzantine failure models.       │ Prepare, and Commit phases vs HotStuff linear pipelining│
└──────────────────────────────┴─────────────────────────────────────────────────────────┴─────────────────────────────────────────────────────────┘
```

---

> **Navigation:** [⬅️ Previous: Pillar 4: Database Storage Engines](../../01-core-systems/pillar-04-database-internals/database-internals-roadmap.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📖 Master Specification](distributed-systems-consensus-master-specification.md) | [Next: Pillar 6: High-Level System Design (HLD) ➡️](../pillar-06-high-level-system-design/high-level-system-design-roadmap.md)
