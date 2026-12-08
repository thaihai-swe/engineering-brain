---
status: learning
tags: [systems, cs-and-systems-engineering, core-systems]
updated: 2026-12
---

> **Navigation:** [⬅️ Previous: Day 26: Transaction Durability & ARIES Recovery](day-026-transaction-durability-aries-recovery-wal-invariants-and-undo-redo.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📋 Pillar 4 Roadmap](roadmap.md) | [📖 Master Specification](master-specification.md) | [Next: Day 28: Distributed Storage & Capstone Crucible ➡️](day-028-distributed-storage-replication-quorums-vector-clocks-and-pillar-4-capstone-crucible.md)

---

# 🚀 DAY 27: CONCURRENCY CONTROL: 2PL, DEADLOCK DETECTION, MVCC & SNAPSHOT ISOLATION
## *Pessimistic Two-Phase Locking, Wait-For Graph Cycle Detection, Multi-Version Undo Chains, Snapshot Isolation, Write-Skew Invariant Violations, and Serializable Snapshot Isolation (SSI)*

```
========================================================================================================================
                      PILLAR 4: DATABASE INTERNALS & STORAGE ENGINES — DAY 27 CONCURRENCY CONTROL
========================================================================================================================

  [ PESSIMISTIC: TWO-PHASE LOCKING (2PL) ]          [ OPTIMISTIC: MULTI-VERSION CONCURRENCY CONTROL (MVCC) ]
  Growing Phase (Acquire) ──► Shrinking (Release)   "Readers NEVER block Writers; Writers NEVER block Readers"
            │                                                                  │
            ▼                                                                  ▼
  [ DEADLOCK DETECTION & PREVENTION ]               [ ROW VERSION CHAINS IN UNDO LOGS ]
  Wait-For Graph (WFG) Cycle Search (Tarjan/DFS)    Heap Tuple Header: [ xmin, xmax, roll_ptr ] ──► Undo Slot
  Timestamp Ordering: Wait-Die vs Wound-Wait                                   │
            │                                                                  ▼
            ▼                                       [ TRANSACTION SNAPSHOT READ VIEWS ]
  Strict 2PL (S2PL) & Rigorous 2PL (SS2PL)          ReadView: [ low_limit_id, up_limit_id, active_tx_list ]
  Hold Exclusive/Shared Locks until COMMIT/ABORT    Scans backward along undo chain for visible snapshot tuple
            │                                                                  │
            └───────────────────────────────┬──────────────────────────────────┘
                                            ▼
                    [ SNAPSHOT ISOLATION (SI) & WRITE SKEW ]
                    First-Committer-Wins detects direct Write-Write conflicts
                    Permits Write Skew ($A5B$) on disjoint writes with shared invariants!
                                            │
                                            ▼
              [ SERIALIZABLE SNAPSHOT ISOLATION (SSI - Cahill 2008) ]
              Tracks in-memory rw-antidependencies ($T_1 \xrightarrow{rw} T_2$)
              Identifies Dangerous Structures: $T_{\text{in}} \xrightarrow{rw} T_{\text{pivot}} \xrightarrow{rw} T_{\text{out}}$
              Proactively aborts $T_{\text{pivot}}$ with serialization_failure; Zero read locks!
========================================================================================================================
```

---

## 1. 🧭 THE 5W1H SYSTEMS DIMENSION: CONCURRENCY CONTROL & ISOLATION

| Dimension | Architectural Specification & Mechanical Sympathy Principle |
| :--- | :--- |
| **1. WHAT** | **The Concurrency Control & Isolation Subsystem:** The core database execution engine responsible for orchestrating concurrent transactional access to shared physical storage while guaranteeing correctness (Serializability or defined ANSI SQL / Snapshot Isolation levels). Spans two foundational paradigms: **Pessimistic Concurrency Control** via Two-Phase Locking (2PL, S2PL, SS2PL) paired with Wait-For Graph (WFG) deadlock cycle detection or Wait-Die/Wound-Wait prevention; and **Optimistic / Multi-Version Concurrency Control (MVCC)** maintaining historical tuple version chains in undo log segments or heap pages, evaluated through immutable transaction Read Views and extended to Serializable Snapshot Isolation (SSI) via $rw$-antidependency conflict graphs. |
| **2. WHO** | **Engines, Silicon Units & Data Structures:**<br>• **Lock Manager (Pessimistic):** Lock hash tables partitioned into striped buckets, linked lists of Lock Heads (`mode`, `granted_list`, `wait_list`), condition variables, and latch coupling.<br>• **MVCC Version Engine (Optimistic):** Row headers (`xmin`, `xmax`, `roll_ptr`), transaction status arrays (`ProcArray` in PostgreSQL, `trx_sys` in MySQL InnoDB), and undo tablespaces.<br>• **Deadlock & SSI Monitors:** Background cycle-detection threads running Tarjan's SCC or DFS, and lock-free `SIREAD` dependency graphs tracking pivot transactions.<br>• **Hardware Layer:** CPU cache coherency controllers (`MESI`/`MOESI`), atomic compare-and-swap (`std::atomic<uint64_t>::compare_exchange_strong`) on commit timestamps, and NUMA-aware lock hash striping. |
| **3. WHEN** | **Operational Latencies, Contention Thresholds & Cadence:**<br>• **In-Memory Lock Latch Acquisition:** 15–40 ns under zero contention; up to 10–50 $\mu\text{s}$ during cacheline bouncing and lock-wait queue serialization.<br>• **Deadlock Detection Thread:** Periodically invoked every 500 ms (PostgreSQL `deadlock_timeout` default 1000 ms; MySQL `innodb_deadlock_detect`).<br>• **Snapshot Read View Generation:** 100–300 ns to copy the active transaction ID array from global shared memory.<br>• **Undo Version Chain Traversal:** 5–15 ns per in-memory undo block hop; degrades to microsecond random disk reads if obsolete versions are purged to disk under long-running active transactions. |
| **4. WHERE** | **Execution Boundaries & Memory Topologies:**<br>• **Shared Memory (SGA / Buffer Pool):** Lock manager hash tables, active transaction array (`trx_sys`), and in-flight transaction state flags.<br>• **Heap Pages & Slotted Blocks:** PostgreSQL in-page tuple headers (`t_xmin`, `t_xmax`, `t_ctid`) with updates stored as new physical heap rows.<br>• **Undo Log Tablespaces:** MySQL InnoDB rollback segments storing reverse delta records pointed to by clustered index record `roll_ptr` (7-byte address).<br>• **Kernel Boundary:** POSIX mutexes (`pthread_mutex_t`), futex system calls (`futex(2)`), and eBPF tracepoints on lock acquisition wait times. |
| **5. WHY** | **The Fundamental Concurrency Trade-Off:**<br>• **The Locking Bottleneck:** Pure 2PL guarantees serializability by acquiring shared ($S$) locks on reads and exclusive ($X$) locks on writes. Under read-intensive OLTP workloads (90% reads, 10% writes), readers block writers and writers starve readers, collapsing throughput due to lock convoying and deadlocks.<br>• **The MVCC Breakthrough:** Multi-versioning decouples reads from writes: *"Readers never block Writers; Writers never block Readers."* Readers reconstruct an older committed snapshot from undo logs without taking shared locks.<br>• **The Snapshot Isolation Flaw:** Snapshot Isolation (SI) prevents dirty reads, non-repeatable reads, and phantoms, but admits **Write Skew ($A5B$)**, silently violating business invariants. SSI fixes this by aborting non-serializable interleavings without physical read locks. |
| **6. HOW** | **Algorithmic Protocols & Mathematical Invariants:**<br>• **Strict 2PL (S2PL):** Hold all $X$-locks until transaction commit or abort ($\forall l \in \text{Locks}_X(T): \text{Release}(l) \iff T \in \{\text{COMMITTED}, \text{ABORTED}\}$).<br>• **Wait-For Graph Cycle Detection:** Directed graph $\mathcal{G} = (V, E)$ where edge $T_1 \to T_2$ indicates $T_1$ waits for a lock held by $T_2$. Cycle detected via DFS $\implies$ abort victim with lowest undo volume.<br>• **MVCC Visibility Invariant:** Tuple version $V$ is visible to snapshot $S$ iff: $(V.xmin \text{ committed before } S) \land (V.xmax \text{ null } \lor V.xmax \text{ committed after } S) \land (V.xmin \notin S.active\_txids)$.<br>• **SSI Dangerous Structure Theorem (Cahill 2008):** A cycle in the Serialization Graph under SI requires two consecutive $rw$-antidependency edges: $T_{\text{in}} \xrightarrow{rw} T_{\text{pivot}} \xrightarrow{rw} T_{\text{out}}$. Aborting $T_{\text{pivot}}$ guarantees serializability. |

---

## 2. 🏛️ THEORETICAL DEEP-DIVE & HARDWARE/KERNEL MECHANICAL SYMPATHY

### 2.1 Concurrency Anomalies & ANSI SQL Formalization vs The Berenson Critique

In 1992, the ANSI/ISO SQL-92 standard formally specified four transaction isolation levels: **Read Uncommitted**, **Read Committed**, **Repeatable Read**, and **Serializable**. The standard defined these isolation tiers negatively, based on whether three specific operational phenomena were prohibited:

```
ANSI SQL-92 Phenomological Definitions:
  - P1 (Dirty Read): Transaction T1 modifies row X. T2 reads X before T1 commits.
                     T1 rolls back. T2 observed data that never logically existed.
  - P2 (Non-Repeatable / Fuzzy Read): T1 reads row X. T2 modifies or deletes X and commits.
                                      T1 re-reads X and observes the modified value or deletion.
  - P3 (Phantom Read): T1 reads all rows satisfying predicate P. T2 inserts or deletes rows
                       satisfying P and commits. T1 re-executes query with predicate P and observes
                       a different set of matching rows.
```

In 1995, Hal Berenson, Philip Bernstein, Jim Gray, Jim Melton, Elizabeth O'Neil, and Patrick O'Neil published their landmark critique: *"A Critique of ANSI SQL Isolation Levels"* (ACM SIGMOD 1995). They mathematically proved that the ANSI SQL definitions were ambiguous, excessively narrow, and fundamentally flawed. The standard's informal English definitions failed to distinguish between loose and strict interpretations of phenomena, failed to capture common anomalies such as **Lost Update**, and completely omitted **Snapshot Isolation (SI)**, which modern database engines (such as Oracle, PostgreSQL, and MySQL InnoDB) were actively implementing.

```
┌──────────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                             FORMAL TAXONOMY OF CONCURRENCY ANOMALIES (BERENSON ET AL.)                           │
├────────────────────────────────┬─────────────────┬───────────────────────────────────────────────────────────────┤
│ Anomaly & Notation             │ ANSI SQL Level  │ Formal Transaction Schedule Execution Sequence                │
├────────────────────────────────┼─────────────────┼───────────────────────────────────────────────────────────────┤
│ **Dirty Write ($P0$)**         │ All levels must │ $w_1[x] \dots w_2[x] \dots (c_1 \text{ or } a_1)$             │
│                                │ prevent         │ Overwriting uncommitted data; breaks atomicity & rollback.   │
├────────────────────────────────┼─────────────────┼───────────────────────────────────────────────────────────────┤
│ **Dirty Read ($A1 / G1$)**     │ Read            │ $w_1[x] \dots r_2[x] \dots (a_1 \text{ and } c_2)$            │
│ (Broad interpretation)         │ Uncommitted     │ $T_2$ reads an in-flight value that is subsequently aborted.  │
├────────────────────────────────┼─────────────────┼───────────────────────────────────────────────────────────────┤
│ **Non-Repeatable Read ($A2 / G2a$)**│ Read       │ $r_1[x] \dots w_2[x] \dots c_2 \dots r_1[x] \dots c_1$        │
│ (Fuzzy Read)                   │ Committed       │ $T_1$ observes two different values for the same scalar key.  │
├────────────────────────────────┼─────────────────┼───────────────────────────────────────────────────────────────┤
│ **Phantom Read ($A3 / G2b$)**  │ Repeatable      │ $r_1[P] \dots w_2[y \in P] \dots c_2 \dots r_1[P] \dots c_1$   │
│                                │ Read            │ $T_1$ reads a predicate set; $T_2$ inserts row satisfying $P$.│
├────────────────────────────────┼─────────────────┼───────────────────────────────────────────────────────────────┤
│ **Lost Update ($P4$)**         │ Read Committed  │ $r_1[x] \dots r_2[x] \dots w_1[x] \dots c_1 \dots w_2[x] \dots c_2$│
│                                │                 │ Concurrent read-modify-writes; $T_2$ overwrites $T_1$'s work. │
├────────────────────────────────┼─────────────────┼───────────────────────────────────────────────────────────────┤
│ **Read Skew ($A5A$)**          │ Read Committed  │ $r_1[x] \dots w_2[x] \dots w_2[y] \dots c_2 \dots r_1[y] \dots c_1$│
│                                │                 │ Inconsistent read across rows maintaining a shared balance.   │
├────────────────────────────────┼─────────────────┼───────────────────────────────────────────────────────────────┤
│ **Write Skew ($A5B$)**         │ Snapshot        │ $r_1[x, y] \dots r_2[x, y] \dots w_1[x] \dots w_2[y] \dots (c_1 \land c_2)$│
│ (The Snapshot Isolation Flaw)  │ Isolation       │ Concurrent writes to disjoint keys break a global invariant!  │
└────────────────────────────────┴─────────────────┴───────────────────────────────────────────────────────────────┘
```

#### Detailed Anomaly Dissections

1. **Lost Update ($P4$):**
   Consider two bank tellers concurrently processing deposits on account $X$ with initial balance $\$100$:
   $$\mathcal{S}_{\text{LostUpdate}} = r_1[X=100] \to r_2[X=100] \to w_1[X=150] \to c_1 \to w_2[X=120] \to c_2$$
   Transaction $T_2$ writes without observing $T_1$'s committed write. The $\$50$ deposited by $T_1$ is silently destroyed. Under Strict 2PL or Snapshot Isolation with First-Committer-Wins, $T_2$'s write is either blocked or aborted.

2. **Read Skew ($A5A$):**
   Consider checking accounts $X$ and $Y$ with invariant $X + Y = \$1000$. Initially $X = 500, Y = 500$.
   $$\mathcal{S}_{\text{ReadSkew}} = r_1[X=500] \to w_2[X=400] \to w_2[Y=600] \to c_2 \to r_1[Y=600] \to c_1$$
   Transaction $T_1$ observes $X=500$ and $Y=600$, summing to $\$1100$. Money was magically synthesized from nothing because $T_1$'s reads spanned across $T_2$'s atomic update boundary.

3. **Write Skew ($A5B$):**
   The quintessential failure mode of standard Snapshot Isolation. Suppose a hospital policy requires that *at least one doctor must be on call*:
   $$\text{Constraint: } \text{OnCall}(\text{Alice}) \lor \text{OnCall}(\text{Bob}) = \text{TRUE}$$
   Initially, both Alice and Bob are on call ($\text{Alice} = 1, \text{Bob} = 1$).
   - Transaction 1 (Alice requests off): Reads $\text{Alice}=1, \text{Bob}=1$. Since count is 2, Alice sets $\text{Alice} = 0$.
   - Transaction 2 (Bob requests off): Concurrent snapshot reads $\text{Alice}=1, \text{Bob}=1$. Since count is 2, Bob sets $\text{Bob} = 0$.
   - Commit Phase: $T_1$ wrote to row $\text{Alice}$. $T_2$ wrote to row $\text{Bob}$. Since their write sets are completely disjoint ($\{ \text{Alice} \} \cap \{ \text{Bob} \} = \emptyset$), the first-committer-wins write-write conflict check succeeds! Both commit cleanly.
   - Result: $\text{Alice} = 0, \text{Bob} = 0$. Zero doctors are on call. A catastrophic system invariant violation occurred without a single lock conflict or dirty read!

---

### 2.2 Pessimistic Concurrency Control: Two-Phase Locking (2PL), Strict 2PL & Rigorous 2PL

Pessimistic concurrency control assumes conflicts are frequent and forces transactions to coordinate access through mutual exclusion locks managed by a database lock manager.

#### The Two-Phase Locking Theorem
A transaction is said to follow the **Two-Phase Locking (2PL)** protocol if all lock acquisitions precede all lock releases.
- **Phase 1: Growing Phase.** The transaction may acquire locks (Shared $S$, Exclusive $X$, Intent locks) but cannot release any lock.
- **Phase 2: Shrinking Phase.** The transaction may release locks, but once its first lock is released, it is permanently prohibited from acquiring any new lock.

```
       [ GROWING PHASE ]                                 [ SHRINKING PHASE ]
 Lock ┌                                 Peak Lock Point
 Count│                                       ▲
      │                                      ╱ ╲
      │                                     ╱   ╲
      │                       Acquires     ╱     ╲  Releases Locks
      │                       Locks       ╱       ╲ (Cannot acquire new locks!)
      │                                  ╱         ╲
      │                                 ╱           ╲
      └────────────────────────────────┴─────────────┴────────────────► Time
```

**Theorem (Eswaran, Gray, Lorie, Traiger 1976):** *Any schedule produced by a set of transactions following the Two-Phase Locking protocol is Conflict Serializable.*

*Proof Intuition:* Suppose there is a cycle in the Serialization Graph: $T_1 \to T_2 \to \dots \to T_n \to T_1$. An edge $T_1 \to T_2$ implies that $T_1$ held a lock on some item $X$, released it, and $T_2$ subsequently acquired a conflicting lock on $X$. Therefore, $T_1$'s release of $X$ occurred before $T_2$'s acquisition of $X$. Propagating this inequality around the cycle implies that $T_1$ released a lock before $T_1$ acquired its last lock, violating the fundamental growing-before-shrinking phase invariant of 2PL. Hence, no cycle can exist.

#### Strict 2PL (S2PL) vs Rigorous 2PL (SS2PL)
While basic 2PL guarantees serializability, it is vulnerable to **Cascading Aborts**:
- If $T_1$ releases an exclusive lock on $X$ during its shrinking phase, $T_2$ reads $X$, and $T_1$ subsequently executes `ROLLBACK`, then $T_2$ has read dirty data and must be forcibly rolled back. If $T_3$ read from $T_2$, $T_3$ must also abort, cascading through the system.

To eliminate cascading aborts, production database engines enforce stricter variants:

```
┌───────────────────────────┬──────────────────────────────────────────┬──────────────────────────────────────────┐
│ Variant                   │ Lock Invariants                          │ Guarantees & Trade-Offs                  │
├───────────────────────────┼──────────────────────────────────────────┼──────────────────────────────────────────┤
│ **Standard 2PL**          │ Release locks during shrinking phase.    │ Conflict Serializable. Vulnerable to     │
│                           │ No new locks acquired after release.     │ cascading aborts; non-recoverable.       │
├───────────────────────────┼──────────────────────────────────────────┼──────────────────────────────────────────┤
│ **Strict 2PL (S2PL)**     │ Exclusive ($X$) locks held until COMMIT  │ Prevents cascading aborts. Strict        │
│                           │ or ABORT. Shared ($S$) locks released    │ execution order. Permits early read      │
│                           │ during shrinking phase.                  │ lock release (reduces read contention).  │
├───────────────────────────┼──────────────────────────────────────────┼──────────────────────────────────────────┤
│ **Rigorous 2PL (SS2PL)**  │ ALL locks (both Shared $S$ and Exclusive │ Guarantees Strict Serializability. Commit│
│ (Strong Strict 2PL)       │ $X$) held until transaction termination! │ order matches serialization order.       │
│                           │ Shrinking phase is completely eliminated.│ Lowest concurrency; highest lock waits.  │
└───────────────────────────┴──────────────────────────────────────────┴──────────────────────────────────────────┘
```

#### Lock Manager Hardware & Kernel Mechanics
In modern multi-core engines, the Lock Manager is a high-contention memory bottleneck. It is typically structured as a globally partitioned hash table:

```
  Lock Hash Table:
  [ Bucket 0 ] ──► Lock Head [ Key: 0x4A1F ] ──► Granted List: [ Tx 101 (X) ]
                         │
                         └──► Wait List:    [ Tx 102 (X) ] ──► [ Tx 103 (S) ]
  [ Bucket 1 ] ──► Lock Head [ Key: 0x8B2C ] ──► Granted List: [ Tx 104 (S), Tx 105 (S) ]
  ...
  [ Bucket N ] (Striped with pthread_mutex_t or ticket spinlocks)
```

1. **Hash Bucket Striping:** The lock table is striped across $N$ independent cacheline-aligned buckets (e.g., $N=1024$) to prevent false sharing and reduce lock contention across CPU sockets.
2. **Latch Contention:** Thread $T_1$ hashing to Bucket $K$ acquires the bucket latch (`pthread_spin_lock` or atomic CAS). Under high write skew, thousands of threads access identical keys, causing severe CPU cacheline bouncing (`MESI` Invalid state transitions across core interconnects).

---

### 2.3 Deadlock Engineering: Wait-For Graphs vs Timestamp Ordering

Under 2PL, concurrent lock requests with mutual dependencies inevitably trigger deadlocks:
$$T_1 \text{ holds } X, \text{ requests } Y; \quad T_2 \text{ holds } Y, \text{ requests } X$$
Neither transaction can proceed; both sleep indefinitely on lock condition variables.

#### 1. Deadlock Detection via Wait-For Graph (WFG)
The database constructs an in-memory directed graph $\mathcal{G} = (V, E)$:
- $V$: Set of all active transactions.
- $E$: Directed edge $T_i \to T_j$ exists if $T_i$ is currently blocked waiting for a lock held in conflicting mode by $T_j$.

```
                              DEADLOCK CYCLE IN WAIT-FOR GRAPH
                              
                                      ┌───────────────┐
                                      │ Transaction 1 │
                                      └───────┬───────┘
                                       ▲      │
                       Holds Lock A    │      │ Waits for Lock B
                       Waits for Lock A│      │ Holds Lock B
                                       │      ▼
                                      ┌───────────────┐
                                      │ Transaction 2 │
                                      └───────────────┘
```

A background thread awakens periodically (e.g., every 500ms) and runs **Tarjan's Strongly Connected Components algorithm** or a Depth-First Search (DFS) with three-color node marking:
- **WHITE:** Unvisited vertex.
- **GRAY:** Currently in the DFS recursion stack.
- **BLACK:** Visited vertex whose subtree is fully explored.
- *Cycle Condition:* If DFS encounters an edge pointing to a **GRAY** vertex, a directed cycle exists!

**Victim Selection Heuristics:**
Once a cycle is identified, the engine selects a transaction to abort based on:
1. **Minimum Undo Log Volume:** Transaction that has generated the least WAL bytes (cheapest to roll back).
2. **Transaction Age / Priority:** Younger transactions are aborted in favor of older transactions that have already consumed substantial CPU/IO resources.
3. **Lock Count:** Transaction holding the fewest locks.

#### 2. Deadlock Prevention: Wait-Die vs Wound-Wait
Instead of waiting for deadlocks to form and detecting them retroactively, engines can enforce strict timestamp-based ordering protocols when a lock request blocks:
Each transaction $T_i$ is assigned a unique, monotonically increasing logical timestamp $TS(T_i)$ at birth. If $TS(T_1) < TS(T_2)$, $T_1$ is older and has higher priority.

```
┌──────────────────────────────────────┬──────────────────────────────────────┐
│ WAIT-DIE PROTOCOL (Non-Preemptive)   │ WOUND-WAIT PROTOCOL (Preemptive)     │
├──────────────────────────────────────┼──────────────────────────────────────┤
│ • Old requests lock held by Young:   │ • Old requests lock held by Young:   │
│   $TS(T_{\text{old}}) < TS(T_{\text{young}}) \implies$ **WAIT** │   $TS(T_{\text{old}}) < TS(T_{\text{young}}) \implies$ **WOUND** │
│   (Older transaction is allowed to wait)│   (Old transaction wounds/aborts young)│
│ • Young requests lock held by Old:   │ • Young requests lock held by Old:   │
│   $TS(T_{\text{young}}) > TS(T_{\text{old}}) \implies$ **DIE**  │   $TS(T_{\text{young}}) > TS(T_{\text{old}}) \implies$ **WAIT**  │
│   (Younger transaction aborts immediately)│   (Younger transaction is allowed to wait)│
└──────────────────────────────────────┴──────────────────────────────────────┘
```

**Mathematical Invariant:** In Wait-Die, edges in the Wait-For Graph can only point from older to younger transactions ($TS(T_{\text{waiter}}) < TS(T_{\text{holder}})$). In Wound-Wait, edges can only point from younger to older transactions ($TS(T_{\text{waiter}}) > TS(T_{\text{holder}})$). Because edges strictly follow a monotonic timestamp ordering, **cycles are mathematically impossible!**

*Comparison:* Wound-Wait is significantly more efficient in practice because an older transaction immediately pre-empts younger blockers without waiting, reducing latency for long-running transactions. Furthermore, aborted transactions retain their original timestamp upon restart, guaranteeing freedom from starvation.

---

### 2.4 Multi-Version Concurrency Control (MVCC) Internals

Multi-Version Concurrency Control completely reimagines transactional isolation by treating updates as version creation rather than destructive in-place modification.

#### The Golden Rule: "Readers Never Block Writers; Writers Never Block Readers"
Under MVCC:
- **Writers** modify rows by appending a new version to the storage engine (or appending a delta record to an undo log) and acquiring an exclusive lock *only* on write-write conflicts.
- **Readers** do not acquire shared locks. Instead, they inspect the database at a specific logical snapshot, scanning version chains backwards to find the latest version committed prior to their snapshot creation.

#### Row Version Anatomy: In-Place Heap vs Rollback Undo Segments
Databases implement MVCC physical storage through two primary architectures:

```
  ARCHITECTURE A: POSTGRESQL (APPEND-ONLY HEAP ROWS)
  Table Heap Page:
  ┌────────────────────────────────────────────────────────────────────────┐
  │ Tuple V1: [xmin=100, xmax=200, ctid=(Page0,Slot2), Data: "Alice $100"] │
  ├────────────────────────────────────────────────────────────────────────┤
  │ Tuple V2: [xmin=200, xmax=0,   ctid=(Page0,Slot2), Data: "Alice $150"] │
  └────────────────────────────────────────────────────────────────────────┘
  *Every update writes a complete new physical tuple into the heap table.*
  *Requires aggressive VACUUMing to purge superseded tuples.*

  ARCHITECTURE B: MYSQL INNODB / ORACLE (CLUSTERED INDEX + UNDO LOG)
  Clustered Index Leaf Page (Latest Version In-Place):
  ┌────────────────────────────────────────────────────────────────────────┐
  │ Primary Key: 42 | TrxID: 200 | RollPtr: UndoSlot_B | Data: "Alice $150"│
  └────────────────────────────────────────────────┬───────────────────────┘
                                                   │
  Undo Log Segment:                                ▼
  ┌────────────────────────────────────────────────────────────────────────┐
  │ UndoSlot_B: [TrxID: 100, RollPtr: UndoSlot_A, Delta: "Val = $100"]     │
  └────────────────────────────────────────────────┬───────────────────────┘
                                                   │
                                                   ▼
  ┌────────────────────────────────────────────────────────────────────────┐
  │ UndoSlot_A: [TrxID: 50,  RollPtr: NULL,       Delta: "Val = $50"]      │
  └────────────────────────────────────────────────────────────────────────┘
  *Updates overwrite clustered index in-place; old versions saved to Undo Log.*
```

#### Tuple Version Header Fields:
Every physical tuple version (or index record) carries three mandatory metadata attributes:
1. `xmin` (or `DB_TRX_ID`): 64-bit Transaction ID of the transaction that created (inserted) this version.
2. `xmax` (or `deleted_by_txid`): 64-bit Transaction ID of the transaction that deleted or replaced this version. (0 or null if currently active).
3. `roll_ptr` (or `t_ctid`): 64-bit pointer linking backward to the prior version in the undo log (or forward to the next version in PostgreSQL heap).

#### Read Views & The Visibility Invariant
When Transaction $T_{\text{reader}}$ executes a query under Read Committed, or when it begins under Repeatable Read / Snapshot Isolation, the storage engine captures an instantaneous **Read View**:

$$\text{ReadView} = \{\text{low\_limit\_id}, \ \text{up\_limit\_id}, \ \text{active\_txids}\}$$

Where:
- $\text{low\_limit\_id}$ (Oldest active transaction ID): Any transaction with $TxID < \text{low\_limit\_id}$ committed before this snapshot was created. All its row modifications are **visible**.
- $\text{up\_limit\_id}$ (Highest assigned transaction ID $+ 1$): Any transaction with $TxID \ge \text{up\_limit\_id}$ was created after this snapshot. All its row modifications are **invisible**.
- $\text{active\_txids}$ (Set of active transaction IDs at snapshot creation): Transactions in-flight when the snapshot was instantiated. Even if they commit later, their updates remain **invisible** to this snapshot!

```
                       MVCC TRANSACTION VISIBILITY TIMELINE
                       
   Transactions committed            Active Transactions          Transactions created
   before Snapshot created          at Snapshot creation          after Snapshot created
 ◄───────────────────────────┼─────────────────────────────┼───────────────────────────►
      Committed & Visible    │   IN-FLIGHT: INVISIBLE      │         INVISIBLE
                             │                             │
                      low_limit_id                  up_limit_id
                      (Snapshot Min)                (Snapshot Max)
```

**Visibility Evaluation Algorithm:**
For a given tuple version $V$, the reader determines visibility by evaluating:
1. Is $V.xmin == T_{\text{reader}}.txid$?
   - **YES:** The tuple was created by the reading transaction itself $\implies$ **VISIBLE** (unless $V.xmax == T_{\text{reader}}.txid$).
2. Is $V.xmin \ge \text{up\_limit\_id}$?
   - **YES:** Created in the future $\implies$ **INVISIBLE**. Follow `roll_ptr` backward.
3. Is $V.xmin < \text{low\_limit\_id}$?
   - **YES:** Committed before snapshot $\implies$ Proceed to Step 5 (check deletion).
4. Is $V.xmin \in \text{active\_txids}$?
   - **YES:** In-flight when snapshot was taken $\implies$ **INVISIBLE**. Follow `roll_ptr` backward.
   - **NO:** Committed prior to snapshot $\implies$ Proceed to Step 5.
5. Check Tuple Deletion Status ($V.xmax$):
   - If $V.xmax == 0$ (or null): Row was never deleted $\implies$ **VISIBLE**!
   - If $V.xmax == T_{\text{reader}}.txid$: Row was deleted by current transaction $\implies$ **INVISIBLE**.
   - If $V.xmax \ge \text{up\_limit\_id}$ or $V.xmax \in \text{active\_txids}$: Deleting transaction is invisible; deletion has not logically occurred $\implies$ **VISIBLE**!
   - If $V.xmax < \text{low\_limit\_id}$ or ($V.xmax \notin \text{active\_txids}$ and committed before snapshot): Row was deleted before snapshot $\implies$ **INVISIBLE**.

---

### 2.5 Snapshot Isolation (SI) vs Serializable Snapshot Isolation (SSI)

Snapshot Isolation provides exceptional performance by eliminating lock stalls on reads while preventing Dirty Reads, Non-Repeatable Reads, and Phantoms. 

#### First-Committer-Wins (Write-Write Conflict Resolution)
Under Snapshot Isolation, when two transactions attempt to write to the same row:
$$T_1: w_1[X], \quad T_2: w_2[X]$$
The engine forces a write lock on $X$. The first transaction to acquire the lock proceeds. When $T_2$ attempts to write $X$, it blocks. If $T_1$ commits, $T_2$'s write is rejected with a serialization error:
$$\text{ERROR: could not serialize access due to concurrent update (First-Committer-Wins)}$$

#### The Theoretical Vulnerability: Write Skew
Despite First-Committer-Wins, Snapshot Isolation does NOT guarantee conflict serializability because transactions can update **disjoint rows** while evaluating a **shared constraint**.

Recall our Hospital On-Call invariant:
$$\mathcal{S}_{\text{WriteSkew}} = r_1[\text{Alice}=1, \text{Bob}=1] \to r_2[\text{Alice}=1, \text{Bob}=1] \to w_1[\text{Alice}=0] \to c_1 \to w_2[\text{Bob}=0] \to c_2$$

Let us analyze the Serialization Graph ($SG$) for this schedule:
- $T_1$ read row $\text{Bob}$, and $T_2$ wrote row $\text{Bob}$. Since $T_1$ did not see $T_2$'s write, $T_1$ must logically precede $T_2$ ($T_1 \to T_2$).
- Concurrently, $T_2$ read row $\text{Alice}$, and $T_1$ wrote row $\text{Alice}$. Since $T_2$ did not see $T_1$'s write, $T_2$ must logically precede $T_1$ ($T_2 \to T_1$).
- We have a directed cycle: $T_1 \to T_2 \to T_1$!
The execution is provably **non-serializable**!

#### Serializable Snapshot Isolation (SSI - Cahill, Röhm, Fekete 2008)
Michael Cahill, Uwe Röhm, and Alan Fekete solved this decades-old open problem by discovering how to achieve full Serializability on top of MVCC without acquiring blocking read locks.

```
                      SSI DANGEROUS STRUCTURE DETECTION
                      
                         T0 (Transaction creating initial state)
                                     │
                                     ▼
                        T1 (Doctor Alice reads Bob)
                                     │
                                     │ rw-antidependency ($T_1 \xrightarrow{rw} T_2$)
                                     ▼
                       [ T2 (PIVOT: Doctor Bob writes Bob) ]
                                     │
                                     │ rw-antidependency ($T_2 \xrightarrow{rw} T_3$)
                                     ▼
                        T3 (Doctor Bob reads Alice)
                         
    SSI Engine identifies T2 as a PIVOT with incoming and outgoing rw edges!
    Aborts T2 with serialization_failure; hospital invariant preserved!
```

#### Definition of $rw$-Antidependency:
A directed edge $T_1 \xrightarrow{rw} T_2$ (called an **antidependency** or *rw-conflict*) exists if $T_1$ reads a version of row $X$, and a concurrent transaction $T_2$ creates a newer version of $X$. Notice that this is NOT a traditional write-read dependency (where $T_1$ writes and $T_2$ reads). It indicates that $T_1$ read an older version than the one $T_2$ produced.

#### The Cahill Dangerous Structure Theorem:
**Theorem (Cahill 2008):** *Every non-serializable cycle in a Snapshot Isolation serialization graph contains at least two consecutive $rw$-antidependency edges:*
$$T_{\text{in}} \xrightarrow{rw} T_{\text{pivot}} \xrightarrow{rw} T_{\text{out}}$$
*Where $T_{\text{pivot}}$ is a concurrent transaction having BOTH an incoming and an outgoing $rw$-antidependency edge.*

#### SSI Implementation Mechanics:
1. **SIREAD Lock Tracking:** When transaction $T$ reads a tuple (or index range), the engine creates a lightweight, in-memory `SIREAD` lock object. Crucially, **`SIREAD` locks never block any writer!** They are purely observational tracking markers.
2. **Conflict Edge Recording:** When transaction $T_{\text{writer}}$ writes to a tuple $X$, it checks for `SIREAD` locks on $X$. For every reader $T_{\text{reader}}$, it registers an edge: $T_{\text{reader}} \xrightarrow{rw} T_{\text{writer}}$.
3. **Pivot Abort:** When a transaction has both an `inConflict` flag and an `outConflict` flag set (becoming a pivot), the SSI engine proactively aborts the transaction (or the outgoing transaction upon commit) with:
   $$\text{SQLSTATE 40001: serialization\_failure}$$
SSI guarantees true Serializability while maintaining 90–95% of standard Snapshot Isolation's raw read throughput!

---

### 2.6 Garbage Collection & Space Reclamation

Because MVCC never overwrites historical tuples in place, every update and delete produces an obsolete tuple version ("dead tuple" or "undo log record"). Left unmanaged, storage consumption explodes, cache hit rates plummet, and version chain traversal degrades into catastrophic sequential scanning.

#### The Global Oldest Active Transaction Boundary
A row version $V$ is deemed **dead / obsolete** and safe for physical destruction if and only if:
$$V.xmax \ne 0 \quad \land \quad V.xmax < \min_{T \in \text{AllActiveTx}}(\text{Snapshot } T.low\_limit\_id)$$
If no active transaction in the entire database has a Read View that could possibly observe version $V$, no future transaction will ever be able to read $V$. It can be permanently unlinked and its memory/disk space recycled.

```
                           GARBAGE COLLECTION BOUNDARY
                           
  Versions older than Oldest Active TxID          Versions needed by Active Snapshots
 ◄───────────────────────────────────────────────┼───────────────────────────────────►
      SAFE TO VACUUM & RECLAIM DISK SPACE        │      MUST BE PRESERVED IN MEMORY
                                                 │
                                     Oldest Active TxID
                                     (Global Vacuum Cutoff)
```

#### PostgreSQL VACUUM vs MySQL InnoDB Purge
- **PostgreSQL Heap VACUUM:** Scans heap pages, unlinks dead tuple line pointers in slotted page headers, defragments page free space, and updates the Free Space Map (`FSM`). PostgreSQL 8.3+ introduced **Heap-Only Tuples (HOT)**: if an update does not modify indexed columns and the new version fits on the same page, index pointers are untouched and dead versions are pruned cheaply during normal page access.
- **MySQL InnoDB Undo Log Purge:** InnoDB clustered index records contain the latest version. Old versions are appended to undo tablespace segments. Background **Purge Threads** traverse the History List, free undo log extents whose transactions are older than the global read view, and truncate undo segments.

---

## 3. 📊 VISUAL ARCHITECTURE TOPOLOGIES & BYTE LAYOUTS

### 3.1 Concurrency Anomalies vs Isolation Levels Matrix

```
┌──────────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                               ISOLATION LEVEL vs CONCURRENCY PHENOMENA VISUAL MATRIX                             │
├────────────────────────┬────────────┬──────────────┬────────────┬────────────┬────────────┬──────────────────────┤
│ Isolation Level        │ Dirty Read │ Non-Rep Read │ Phantom    │ Lost Update│ Write Skew │ Primary Mechanism    │
│                        │ ($G1$)     │ ($G2a$)      │ ($G2b$)    │ ($P4$)     │ ($A5B$)    │                      │
├────────────────────────┼────────────┼──────────────┼────────────┼────────────┼────────────┼──────────────────────┤
│ **Read Uncommitted**   │ ❌ Allowed │ ❌ Allowed   │ ❌ Allowed │ ❌ Allowed │ ❌ Allowed │ No Read Locks taken  │
├────────────────────────┼────────────┼──────────────┼────────────┼────────────┼────────────┼──────────────────────┤
│ **Read Committed**     │ ✅ Prevent │ ❌ Allowed   │ ❌ Allowed │ ❌ Allowed │ ❌ Allowed │ Short-term S-Locks or│
│                        │            │              │            │            │            │ MVCC Statement View  │
├────────────────────────┼────────────┼──────────────┼────────────┼────────────┼────────────┼──────────────────────┤
│ **Repeatable Read**    │ ✅ Prevent │ ✅ Prevent   │ ❌ Allowed*│ ✅ Prevent │ ❌ Allowed │ Long-term S-Locks or │
│ (ANSI SQL Standard)    │            │              │            │            │            │ MVCC Tx Read View    │
├────────────────────────┼────────────┼──────────────┼────────────┼────────────┼────────────┼──────────────────────┤
│ **Snapshot Isolation** │ ✅ Prevent │ ✅ Prevent   │ ✅ Prevent │ ✅ Prevent │ ❌ Allowed │ MVCC Tx Snapshot +   │
│ (PostgreSQL / InnoDB)  │            │              │            │            │            │ First-Committer-Wins │
├────────────────────────┼────────────┼──────────────┼────────────┼────────────┼────────────┼──────────────────────┤
│ **Serializable**       │ ✅ Prevent │ ✅ Prevent   │ ✅ Prevent │ ✅ Prevent │ ✅ Prevent │ Strict 2PL or        │
│                        │            │              │            │            │            │ SSI Conflict Graphs  │
└────────────────────────┴────────────┴──────────────┴────────────┴────────────┴────────────┴──────────────────────┘
*Note: In MySQL InnoDB, Repeatable Read utilizes MVCC snapshots to eliminate phantom reads for standard SELECTs,
but locking reads (SELECT FOR UPDATE) can still experience phantom insertions unless Next-Key Locks are used.
```

---

### 3.2 Lock Manager Hash Striping & Deadlock Cycle Topology

```
 LOCK MANAGER HASH TABLE (1024 STRIPED BUCKETS WITH MUTEX STRIPING)
 ================================================================================================================
  Bucket [ 0x01A4 ] ──► Latch (Ticket Spinlock)
    │
    ▼
  Lock Head: ResourceID = "Table_Orders:Row_42"
    ├── Mode: EXCLUSIVE (X)
    ├── Granted List: ──► [ Tx 101 | Mode: X | Granted: TRUE  ]
    └── Wait List:    ──► [ Tx 102 | Mode: X | Granted: FALSE ] ──► [ Tx 103 | Mode: S | Granted: FALSE ]

  Bucket [ 0x07F2 ] ──► Latch (Ticket Spinlock)
    │
    ▼
  Lock Head: ResourceID = "Table_Inventory:Row_89"
    ├── Mode: EXCLUSIVE (X)
    ├── Granted List: ──► [ Tx 102 | Mode: X | Granted: TRUE  ]
    └── Wait List:    ──► [ Tx 101 | Mode: X | Granted: FALSE ]

 ================================================================================================================
  WAIT-FOR GRAPH (WFG) DIRECTED CYCLE DETECTED BY BACKGROUND THREAD:
  
              Tx 101 (Holds Row_42) ──────────► Waits for Row_89 ──────────► Tx 102 (Holds Row_89)
                 ▲                                                              │
                 │                                                              │
                 └──────────────────────── Waits for Row_42 ────────────────────┘
                                        (DIRECTED CYCLE!)
  VICTIM SELECTION:
    • Tx 101: Undo Volume = 420 KB,  Age = 120 ms
    • Tx 102: Undo Volume = 12 KB,   Age = 15 ms  <=== SELECTED AS VICTIM (Least Undo Overhead)
  ACTION: Abort Tx 102 ──► Rollback via Undo Log ──► Release Row_89 ──► Grant Row_89 to Tx 101!
```

---

### 3.3 MVCC Row Version Chain in Clustered Index & Undo Log

```
 CLUSTERED INDEX LEAF PAGE (PAGE ID: 1048) — LATEST TUPLE VERSION IN-PLACE
 ┌─────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
 │ Key: 1001 | TrxID: 350 | RollPtr: 0x007A:0040 | Col1: "Acme Corp" | Col2: "$95,000" (Active Version)     │
 └──────────────────────────────────────────┬──────────────────────────────────────────────────────────────────┘
                                            │ roll_ptr (7-Byte File/Offset Address)
                                            ▼
 UNDO TABLESPACE SEGMENT: EXTENT 42, PAGE 7A (PAGE LSN: 98402)
 ┌─────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
 │ UNDO RECORD SLOT 0x0040:                                                                                    │
 │ [ Type: UPDATE | TrxID: 300 | RollPtr: 0x007A:0010 | UpdatedCols: Col2 | OldVal: "$80,000" ]               │
 └──────────────────────────────────────────┬──────────────────────────────────────────────────────────────────┘
                                            │ roll_ptr
                                            ▼
 ┌─────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
 │ UNDO RECORD SLOT 0x0010:                                                                                    │
 │ [ Type: UPDATE | TrxID: 210 | RollPtr: 0x006B:00F0 | UpdatedCols: Col2 | OldVal: "$50,000" ]               │
 └──────────────────────────────────────────┬──────────────────────────────────────────────────────────────────┘
                                            │ roll_ptr
                                            ▼
 ┌─────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
 │ UNDO RECORD SLOT 0x00F0 (INSERT TUPLE BASE):                                                                │
 │ [ Type: INSERT | TrxID: 100 | RollPtr: NULL         | InsertedRow: Key=1001, Col1="Acme", Col2="$25,000" ] │
 └─────────────────────────────────────────────────────────────────────────────────────────────────────────────┘
  • Reader with Snapshot TxID=250 evaluates chain:
      1. Inspects Leaf Page: TrxID 350 >= Snapshot -> INVISIBLE. Follow roll_ptr to Slot 0x0040.
      2. Inspects Slot 0x0040: TrxID 300 >= Snapshot -> INVISIBLE. Follow roll_ptr to Slot 0x0010.
      3. Inspects Slot 0x0010: TrxID 210 < Snapshot -> VISIBLE! Reconstructs and returns "$50,000".
```

---

### 3.4 Read View Visibility Evaluation Flowchart

```
                            START: Evaluate Tuple Version (xmin, xmax)
                                               │
                                               ▼
                                   ┌───────────────────────┐
                                   │ Is xmin == MyTxID?    │
                                   └───────────┬───────────┘
                                       YES ┌───┴───┐ NO
                                           │       │
                                           │       ▼
                                           │   ┌───────────────────────────┐
                                           │   │ Is xmin >= up_limit_id?   │──► YES ──► [ INVISIBLE ]
                                           │   └───────────┬───────────────┘
                                           │               │ NO
                                           │               ▼
                                           │   ┌───────────────────────────┐
                                           │   │ Is xmin < low_limit_id?   │──► YES ──► Proceed to Check xmax
                                           │   └───────────┬───────────────┘
                                           │               │ NO
                                           │               ▼
                                           │   ┌───────────────────────────┐
                                           │   │ Is xmin in active_txids?  │──► YES ──► [ INVISIBLE ]
                                           │   └───────────┬───────────────┘
                                           │               │ NO (Committed before snapshot)
                                           │               ▼
                                           └──────► CHECK TUPLE DELETION (xmax)
                                                           │
                                                           ▼
                                           ┌───────────────────────────────┐
                                           │ Is xmax == 0 (Un-deleted)?    │──► YES ──► [ VISIBLE! ]
                                           └───────────────┬───────────────┘
                                                           │ NO
                                                           ▼
                                           ┌───────────────────────────────┐
                                           │ Is xmax >= up_limit_id        │
                                           │ OR xmax in active_txids?      │──► YES ──► [ VISIBLE! ]
                                           └───────────────┬───────────────┘   (Deletion not yet committed)
                                                           │ NO
                                                           ▼
                                           [ INVISIBLE: Deleted by prior committed Tx ]
```

---

## 4. 🔬 5-DIMENSION SYSTEMS ANALYSIS: CONCURRENCY ARCHITECTURES

```
┌─────────────────┬──────────────────────────────┬──────────────────────────────┬──────────────────────────────┐
│ Dimension       │ Strict 2PL (Pessimistic)     │ Snapshot Isolation (MVCC)    │ Serializable Snapshot (SSI)  │
├─────────────────┼──────────────────────────────┼──────────────────────────────┼──────────────────────────────┤
│ **1. Throughput**│ Severely throttled under read│ Exceptional on read-heavy    │ Near MVCC throughput (90–95% │
│                 │ heavy workloads; readers lock│ workloads (readers never     │ of SI); zero physical read   │
│                 │ writers and vice versa.      │ block writers; zero S-locks).│ locks; scales horizontally.  │
├─────────────────┼──────────────────────────────┼──────────────────────────────┼──────────────────────────────┤
│ **2. Latency**  │ High tail latency ($p99$) due│ Deterministic microsecond    │ Low latency; occasional abort│
│                 │ to lock wait queues and      │ reads; reconstructs snapshot │ penalty on pivot committer   │
│                 │ deadlock detection stalls.   │ directly from memory/undo.   │ under heavy write contention.│
├─────────────────┼──────────────────────────────┼──────────────────────────────┼──────────────────────────────┤
│ **3. Fault**    │ High deadlock frequency;     │ Zero deadlocks for readers;  │ Zero reader deadlocks;       │
│ **Tolerance**   │ requires automatic retry of  │ writes resolve via first-    │ aborts pivot transaction with│
│                 │ aborted victim transactions. │ committer-wins row locking.  │ serializability_failure error│
├─────────────────┼──────────────────────────────┼──────────────────────────────┼──────────────────────────────┤
│ **4. Hardware** │ Massive CPU cacheline bounce │ High locality; atomic CAS on │ Lightweight atomic updates on│
│ **Sympathy**    │ on shared lock hash buckets; │ transaction commit counters; │ SIREAD lock bitsets; NUMA-   │
│                 │ NUMA interconnect thrashing. │ NUMA-friendly Read Views.    │ friendly graph tracking.     │
├─────────────────┼──────────────────────────────┼──────────────────────────────┼──────────────────────────────┤
│ **5. Space &**  │ Minimal memory overhead;     │ Requires undo tablespace or  │ In-memory SIREAD lock hash   │
│ **Scalability** │ locks freed at commit; zero  │ table bloat; long-running    │ table; memory bounded by     │
│                 │ version chain accumulation.  │ queries cause version bloat. │ active transaction count.    │
└─────────────────┴──────────────────────────────┴──────────────────────────────┴──────────────────────────────┘
```

---

## 5. 💻 HANDS-ON PRODUCTION LAB: `day_27_mvcc_transaction_manager.cpp`

The following production C++20 program implements an in-memory Multi-Version Concurrency Control (MVCC) Storage Engine featuring:
1. **Monotonic Transaction Manager** managing active transactions and capturing instantaneous `ReadView` snapshots.
2. **Reverse Version Chains** linked via `roll_ptr` with `xmin` (created) and `xmax` (deleted/superseded).
3. **First-Committer-Wins Write-Write Conflict Detection**.
4. **Vacuum Garbage Collector** reclaiming obsolete row versions older than the oldest active snapshot.
5. **Hospital On-Call Write Skew Demonstration** under Snapshot Isolation.
6. **Serializable Snapshot Isolation (SSI) Conflict Engine** detecting dangerous structures ($T_{\text{in}} \xrightarrow{rw} T_{\text{pivot}} \xrightarrow{rw} T_{\text{out}}$) and proactively aborting the pivot to preserve serializability!

```cpp
/**
 * day_27_mvcc_transaction_manager.cpp
 *
 * Production C++20 In-Memory Multi-Version Concurrency Control (MVCC) Engine
 * Featuring Snapshot Read Views, First-Committer-Wins Conflict Resolution,
 * Vacuum Garbage Collection, and Serializable Snapshot Isolation (SSI).
 *
 * Compilation:
 *   clang++ -std=c++20 -O3 -pthread day_27_mvcc_transaction_manager.cpp -o mvcc_engine
 * Execution:
 *   ./mvcc_engine
 */

#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <optional>
#include <atomic>
#include <algorithm>
#include <iomanip>
#include <cassert>

using TxID = uint64_t;
constexpr TxID INVALID_TXID = 0;

// ============================================================================
// 1. DATA STRUCTURES: TUPLE VERSIONS & READ VIEWS
// ============================================================================

struct TupleVersion {
    std::string value;
    TxID xmin;                       // Transaction that created this version
    TxID xmax;                       // Transaction that deleted/superseded this version (0 = active)
    std::shared_ptr<TupleVersion> roll_ptr; // Pointer to previous version in chain

    TupleVersion(std::string val, TxID created_by)
        : value(std::move(val)), xmin(created_by), xmax(INVALID_TXID), roll_ptr(nullptr) {}
};

/**
 * Transaction Snapshot ReadView:
 * Captures the instantaneous state of active transactions in the database.
 */
struct ReadView {
    TxID creator_txid;
    TxID low_limit_id;                  // All TxID < low_limit_id are committed & visible
    TxID up_limit_id;                   // All TxID >= up_limit_id are uncommitted & invisible
    std::unordered_set<TxID> active_txids; // Active in-flight transactions at snapshot time

    bool IsVisible(TxID xmin, TxID xmax) const {
        // Rule 1: Created by current transaction itself
        if (xmin == creator_txid) {
            // Visible unless deleted by current transaction
            return (xmax != creator_txid);
        }

        // Rule 2: Created after snapshot was taken
        if (xmin >= up_limit_id) {
            return false;
        }

        // Rule 3: Was active when snapshot was taken
        if (active_txids.find(xmin) != active_txids.end()) {
            return false;
        }

        // Rule 4: Check deletion status
        if (xmax == INVALID_TXID) {
            return true; // Not deleted
        }

        // If deleted by current transaction, invisible
        if (xmax == creator_txid) {
            return false;
        }

        // If deleted after snapshot was taken, deletion is invisible -> tuple is VISIBLE!
        if (xmax >= up_limit_id) {
            return true;
        }

        // If deleting transaction was active when snapshot was taken, deletion is invisible
        if (active_txids.find(xmax) != active_txids.end()) {
            return true;
        }

        // Otherwise, row was deleted and committed before snapshot -> INVISIBLE
        return false;
    }
};

enum class TxStatus {
    ACTIVE,
    COMMITTED,
    ABORTED
};

struct TransactionContext {
    TxID txid;
    TxStatus status;
    ReadView read_view;
    std::unordered_set<std::string> write_set;
    std::unordered_set<std::string> read_set; // Required for SSI antidependency tracking

    TransactionContext(TxID id, ReadView rv)
        : txid(id), status(TxStatus::ACTIVE), read_view(std::move(rv)) {}
};

// ============================================================================
// 2. SSI CONFLICT TRACKER (Cahill 2008 Dangerous Structure Engine)
// ============================================================================

class SSIConflictTracker {
private:
    std::mutex mtx_;
    // In-memory SIREAD locks: Key -> Set of TxIDs that read this key
    std::unordered_map<std::string, std::unordered_set<TxID>> siread_locks_;
    
    // Antidependency edges: Reader -> Set of Writers (Reader -rw-> Writer)
    std::unordered_map<TxID, std::unordered_set<TxID>> out_antidependencies_;
    std::unordered_map<TxID, std::unordered_set<TxID>> in_antidependencies_;
    std::unordered_set<TxID> committed_txids_;

public:
    void RecordRead(TxID txid, const std::string& key) {
        std::lock_guard<std::mutex> lock(mtx_);
        siread_locks_[key].insert(txid);
    }

    void RecordWrite(TxID writer_txid, const std::string& key) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto it = siread_locks_.find(key);
        if (it != siread_locks_.end()) {
            for (TxID reader_txid : it->second) {
                if (reader_txid != writer_txid) {
                    // Reader read a version prior to Writer's write: Reader -rw-> Writer
                    out_antidependencies_[reader_txid].insert(writer_txid);
                    in_antidependencies_[writer_txid].insert(reader_txid);
                }
            }
        }
    }

    /**
     * Cahill Dangerous Structure Check:
     * Does this transaction act as a pivot (T_in -rw-> T_pivot -rw-> T_out)
     * where T_out has committed?
     */
    bool IsDangerousPivot(TxID txid) {
        std::lock_guard<std::mutex> lock(mtx_);
        bool has_in = !in_antidependencies_[txid].empty();
        bool has_out_committed = false;
        auto it = out_antidependencies_.find(txid);
        if (it != out_antidependencies_.end()) {
            for (TxID out_id : it->second) {
                if (committed_txids_.count(out_id)) {
                    has_out_committed = true;
                    break;
                }
            }
        }
        return (has_in && has_out_committed);
    }

    void RecordCommit(TxID txid) {
        std::lock_guard<std::mutex> lock(mtx_);
        committed_txids_.insert(txid);
    }

    void ClearTransaction(TxID txid) {
        std::lock_guard<std::mutex> lock(mtx_);
        for (auto& [key, readers] : siread_locks_) {
            readers.erase(txid);
        }
        out_antidependencies_.erase(txid);
        in_antidependencies_.erase(txid);
    }
};

// ============================================================================
// 3. MVCC STORAGE ENGINE & TRANSACTION MANAGER
// ============================================================================

class MVCCStorageEngine {
private:
    std::atomic<TxID> next_txid_{1};
    std::shared_mutex table_latch_;
    
    // Primary storage table: Key -> Pointer to newest TupleVersion in version chain
    std::unordered_map<std::string, std::shared_ptr<TupleVersion>> table_;
    
    // Global transaction registry
    std::mutex txn_registry_latch_;
    std::unordered_map<TxID, std::shared_ptr<TransactionContext>> transactions_;
    std::unordered_set<TxID> active_txids_;

    SSIConflictTracker ssi_tracker_;

public:
    MVCCStorageEngine() = default;

    // Begin a new transaction and capture instantaneous ReadView
    std::shared_ptr<TransactionContext> BeginTransaction() {
        std::lock_guard<std::mutex> lock(txn_registry_latch_);
        TxID txid = next_txid_.fetch_add(1);

        ReadView rv;
        rv.creator_txid = txid;
        rv.up_limit_id = txid; // Everything >= current txid is invisible
        
        if (active_txids_.empty()) {
            rv.low_limit_id = txid;
        } else {
            rv.low_limit_id = *std::min_element(active_txids_.begin(), active_txids_.end());
        }
        rv.active_txids = active_txids_;

        active_txids_.insert(txid);
        auto ctx = std::make_shared<TransactionContext>(txid, rv);
        transactions_[txid] = ctx;
        return ctx;
    }

    // MVCC Read: Scans backwards along version chain using ReadView
    std::optional<std::string> Read(const std::shared_ptr<TransactionContext>& ctx, 
                                    const std::string& key, 
                                    bool enable_ssi = false) {
        std::shared_lock<std::shared_mutex> lock(table_latch_);
        
        if (enable_ssi) {
            ssi_tracker_.RecordRead(ctx->txid, key);
            ctx->read_set.insert(key);
        }

        auto it = table_.find(key);
        if (it == table_.end()) {
            return std::nullopt;
        }

        std::shared_ptr<TupleVersion> curr = it->second;
        while (curr != nullptr) {
            if (ctx->read_view.IsVisible(curr->xmin, curr->xmax)) {
                return curr->value;
            }
            curr = curr->roll_ptr; // Traverse backward through undo chain
        }

        return std::nullopt; // No visible version found
    }

    // MVCC Write: Appends new version and enforces First-Committer-Wins
    bool Write(const std::shared_ptr<TransactionContext>& ctx, 
               const std::string& key, 
               const std::string& value, 
               bool enable_ssi = false) {
        std::unique_lock<std::shared_mutex> lock(table_latch_);

        auto it = table_.find(key);
        if (it != table_.end() && it->second != nullptr) {
            std::shared_ptr<TupleVersion> latest = it->second;

            // First-Committer-Wins Check:
            // If the latest version was modified by another transaction that committed
            // AFTER our snapshot was taken, or is currently uncommitted by another tx, abort!
            if (latest->xmin != ctx->txid) {
                if (latest->xmin >= ctx->read_view.up_limit_id || 
                    ctx->read_view.active_txids.count(latest->xmin)) {
                    // Concurrent update conflict detected!
                    return false;
                }
            }

            // Mark old version as superseded by current transaction
            latest->xmax = ctx->txid;

            // Create new version and prepend to version chain
            auto new_version = std::make_shared<TupleVersion>(value, ctx->txid);
            new_version->roll_ptr = latest;
            it->second = new_version;
        } else {
            // New record insertion
            auto new_version = std::make_shared<TupleVersion>(value, ctx->txid);
            table_[key] = new_version;
        }

        ctx->write_set.insert(key);

        if (enable_ssi) {
            ssi_tracker_.RecordWrite(ctx->txid, key);
        }

        return true;
    }

    // Commit Transaction with optional SSI Dangerous Structure Check
    bool Commit(const std::shared_ptr<TransactionContext>& ctx, bool enable_ssi = false) {
        std::lock_guard<std::mutex> reg_lock(txn_registry_latch_);

        if (enable_ssi && ssi_tracker_.IsDangerousPivot(ctx->txid)) {
            // Dangerous structure detected: T_in -rw-> T_pivot -rw-> T_out
            // Abort current transaction to guarantee Serializability!
            ctx->status = TxStatus::ABORTED;
            active_txids_.erase(ctx->txid);
            RollbackWrites(ctx);
            ssi_tracker_.ClearTransaction(ctx->txid);
            return false;
        }

        ctx->status = TxStatus::COMMITTED;
        active_txids_.erase(ctx->txid);
        if (enable_ssi) {
            ssi_tracker_.RecordCommit(ctx->txid);
            ssi_tracker_.ClearTransaction(ctx->txid);
        }
        return true;
    }

    // Abort Transaction: Roll back active modifications
    void Abort(const std::shared_ptr<TransactionContext>& ctx) {
        std::lock_guard<std::mutex> reg_lock(txn_registry_latch_);
        ctx->status = TxStatus::ABORTED;
        active_txids_.erase(ctx->txid);
        RollbackWrites(ctx);
        ssi_tracker_.ClearTransaction(ctx->txid);
    }

    // Vacuum Engine: Purges obsolete row versions older than the oldest active snapshot
    size_t Vacuum() {
        std::unique_lock<std::shared_mutex> lock(table_latch_);
        std::lock_guard<std::mutex> reg_lock(txn_registry_latch_);

        TxID oldest_active_txid = next_txid_.load();
        if (!active_txids_.empty()) {
            oldest_active_txid = *std::min_element(active_txids_.begin(), active_txids_.end());
        }

        size_t reclaimed_count = 0;

        for (auto& [key, head] : table_) {
            std::shared_ptr<TupleVersion> curr = head;
            std::shared_ptr<TupleVersion> prev = nullptr;

            while (curr != nullptr) {
                // If this version is dead (superseded/deleted) and its deleter is older
                // than all active transactions, it will NEVER be seen again!
                if (curr->xmax != INVALID_TXID && curr->xmax < oldest_active_txid) {
                    // Truncate the version chain here! Everything behind this is obsolete.
                    curr->roll_ptr = nullptr;
                    reclaimed_count++;
                    break;
                }
                prev = curr;
                curr = curr->roll_ptr;
            }
        }

        return reclaimed_count;
    }

    void PrintVersionChain(const std::string& key) {
        std::shared_lock<std::shared_mutex> lock(table_latch_);
        std::cout << " Version Chain for Key [" << key << "]:\n";
        auto it = table_.find(key);
        if (it == table_.end()) {
            std::cout << "    [Key Not Found]\n";
            return;
        }

        std::shared_ptr<TupleVersion> curr = it->second;
        while (curr != nullptr) {
            std::cout << "    ├── [Val: " << std::setw(10) << curr->value 
                      << " | xmin: " << curr->xmin 
                      << " | xmax: " << (curr->xmax == 0 ? "NULL" : std::to_string(curr->xmax))
                      << "]\n";
            curr = curr->roll_ptr;
        }
    }

private:
    void RollbackWrites(const std::shared_ptr<TransactionContext>& ctx) {
        std::unique_lock<std::shared_mutex> lock(table_latch_);
        for (const auto& key : ctx->write_set) {
            auto it = table_.find(key);
            if (it != table_.end() && it->second != nullptr) {
                if (it->second->xmin == ctx->txid) {
                    // Unlink our aborted version
                    auto old_prev = it->second->roll_ptr;
                    it->second = old_prev;
                    if (old_prev != nullptr && old_prev->xmax == ctx->txid) {
                        old_prev->xmax = INVALID_TXID;
                    }
                }
            }
        }
    }
};

// ============================================================================
// 4. VERIFICATION HARNESS & ANOMALY DEMONSTRATION
// ============================================================================

int main() {
    std::cout << "================================================================================\n";
    std::cout << "          DAY 27: PRODUCTION MVCC & SERIALIZABLE SNAPSHOT ISOLATION LAB         \n";
    std::cout << "================================================================================\n\n";

    MVCCStorageEngine engine;

    // ------------------------------------------------------------------------
    // SCENARIO 1: Basic Snapshot Isolation & Non-Blocking Readers
    // ------------------------------------------------------------------------
    std::cout << ">>> SCENARIO 1: Non-Blocking Reads Under Concurrent Writes\n";
    {
        // Tx0: Seed Initial Data
        auto tx0 = engine.BeginTransaction();
        engine.Write(tx0, "account:alice", "1000");
        engine.Write(tx0, "account:bob", "500");
        engine.Commit(tx0);
        std::cout << "[Tx0 committed: Alice=$1000, Bob=$500]\n";

        // Tx1: Long-running Reader captures snapshot
        auto tx1 = engine.BeginTransaction();
        std::cout << "[Tx1 began with Snapshot: Read Alice = $" 
                  << *engine.Read(tx1, "account:alice") << "]\n";

        // Tx2: Concurrent Writer modifies Alice and commits
        auto tx2 = engine.BeginTransaction();
        engine.Write(tx2, "account:alice", "1500");
        engine.Commit(tx2);
        std::cout << "[Tx2 committed: Updated Alice to $1500]\n";

        // Tx1 re-reads Alice: MUST read $1000 (Repeatable Read / Snapshot Invariant!)
        auto val_tx1 = engine.Read(tx1, "account:alice");
        std::cout << "[Tx1 re-reads Alice: $" << *val_tx1 << " (Snapshot preserved!)]\n";
        assert(*val_tx1 == "1000");

        // Tx3: New reader sees Tx2's committed write
        auto tx3 = engine.BeginTransaction();
        std::cout << "[Tx3 began after Tx2: Read Alice = $" 
                  << *engine.Read(tx3, "account:alice") << "]\n";
        assert(*engine.Read(tx3, "account:alice") == "1500");

        engine.Commit(tx1);
        engine.Commit(tx3);
    }
    std::cout << "Scenario 1 PASSED: Readers never block writers; snapshots immutable.\n\n";

    // ------------------------------------------------------------------------
    // SCENARIO 2: First-Committer-Wins Write-Write Conflict Detection
    // ------------------------------------------------------------------------
    std::cout << ">>> SCENARIO 2: First-Committer-Wins (Write-Write Conflict Resolution)\n";
    {
        auto txA = engine.BeginTransaction();
        auto txB = engine.BeginTransaction();

        // Both read initial state
        std::cout << "[TxA reads Bob: $" << *engine.Read(txA, "account:bob") << "]\n";
        std::cout << "[TxB reads Bob: $" << *engine.Read(txB, "account:bob") << "]\n";

        // TxA writes Bob
        bool writeA = engine.Write(txA, "account:bob", "600");
        assert(writeA == true);
        engine.Commit(txA);
        std::cout << "[TxA updated Bob to $600 and COMMITTED]\n";

        // TxB attempts to write Bob based on stale snapshot: MUST FAIL!
        bool writeB = engine.Write(txB, "account:bob", "700");
        std::cout << "[TxB attempts to write Bob: " 
                  << (writeB ? "SUCCESS" : "REJECTED (First-Committer-Wins)") << "]\n";
        assert(writeB == false);
        engine.Abort(txB);
    }
    std::cout << "Scenario 2 PASSED: Concurrent update aborted cleanly.\n\n";

    // ------------------------------------------------------------------------
    // SCENARIO 3: Hospital On-Call Write Skew Anomaly Under Pure Snapshot Isolation
    // ------------------------------------------------------------------------
    std::cout << ">>> SCENARIO 3: Hospital On-Call Write Skew Anomaly Under Standard SI\n";
    {
        // Initial State: Both Doctor Alice and Doctor Bob are on call
        auto tx_init = engine.BeginTransaction();
        engine.Write(tx_init, "doctor:alice:on_call", "TRUE");
        engine.Write(tx_init, "doctor:bob:on_call", "TRUE");
        engine.Commit(tx_init);
        std::cout << "[Invariant Initialized: Alice=TRUE, Bob=TRUE (2 on call)]\n";

        // Tx1: Alice requests off-call
        auto tx_alice = engine.BeginTransaction();
        // Tx2: Bob requests off-call concurrently
        auto tx_bob = engine.BeginTransaction();

        // Both evaluate invariant: "At least one doctor must remain on call"
        std::string a_alice = *engine.Read(tx_alice, "doctor:alice:on_call");
        std::string a_bob   = *engine.Read(tx_alice, "doctor:bob:on_call");
        int count_alice = (a_alice == "TRUE") + (a_bob == "TRUE");

        std::string b_alice = *engine.Read(tx_bob, "doctor:alice:on_call");
        std::string b_bob   = *engine.Read(tx_bob, "doctor:bob:on_call");
        int count_bob = (b_alice == "TRUE") + (b_bob == "TRUE");

        std::cout << "[Tx Alice observes " << count_alice << " on call -> Allowed to go off-call]\n";
        std::cout << "[Tx Bob observes "   << count_bob   << " on call -> Allowed to go off-call]\n";

        // Alice updates her row; Bob updates his row (DISJOINT WRITES!)
        bool w1 = engine.Write(tx_alice, "doctor:alice:on_call", "FALSE");
        bool w2 = engine.Write(tx_bob,   "doctor:bob:on_call",   "FALSE");
        assert(w1 && w2);

        // Both commit successfully because write-sets do not collide!
        assert(engine.Commit(tx_alice) == true);
        assert(engine.Commit(tx_bob) == true);
        std::cout << "[Both Tx Alice and Tx Bob COMMITTED under standard SI]\n";

        // Verify Final Invariant State:
        auto tx_check = engine.BeginTransaction();
        std::string final_a = *engine.Read(tx_check, "doctor:alice:on_call");
        std::string final_b = *engine.Read(tx_check, "doctor:bob:on_call");
        std::cout << "[FINAL STATE: Alice=" << final_a << ", Bob=" << final_b << "]\n";
        std::cout << "CRITICAL ALERT: ZERO DOCTORS ON CALL! Write Skew Violated Global Invariant!\n";
        assert(final_a == "FALSE" && final_b == "FALSE");
        engine.Commit(tx_check);
    }
    std::cout << "Scenario 3 Complete: Write Skew successfully reproduced.\n\n";

    // ------------------------------------------------------------------------
    // SCENARIO 4: Serializable Snapshot Isolation (SSI) Eliminates Write Skew!
    // ------------------------------------------------------------------------
    std::cout << ">>> SCENARIO 4: SSI Dangerous Structure Detection Eliminates Write Skew!\n";
    {
        // Reset doctors
        auto tx_init = engine.BeginTransaction();
        engine.Write(tx_init, "doctor:alice:on_call", "TRUE");
        engine.Write(tx_init, "doctor:bob:on_call", "TRUE");
        engine.Commit(tx_init);

        // Run with enable_ssi = true
        auto tx_alice = engine.BeginTransaction();
        auto tx_bob   = engine.BeginTransaction();

        // Reads record SIREAD locks and rw-antidependencies
        std::string a_alice = *engine.Read(tx_alice, "doctor:alice:on_call", true);
        std::string a_bob   = *engine.Read(tx_alice, "doctor:bob:on_call", true);

        std::string b_alice = *engine.Read(tx_bob, "doctor:alice:on_call", true);
        std::string b_bob   = *engine.Read(tx_bob, "doctor:bob:on_call", true);

        // Writes record rw-conflicts against readers
        engine.Write(tx_alice, "doctor:alice:on_call", "FALSE", true);
        engine.Write(tx_bob,   "doctor:bob:on_call",   "FALSE", true);

        // Alice commits first
        bool commit_alice = engine.Commit(tx_alice, true);
        std::cout << "[Tx Alice Commit: " << (commit_alice ? "COMMITTED" : "ABORTED") << "]\n";
        assert(commit_alice == true);

        // Bob attempts to commit: SSI detects dangerous structure (T_Alice -rw-> T_Bob -rw-> T_Alice)
        // Bob is identified as a dangerous pivot and aborted!
        bool commit_bob = engine.Commit(tx_bob, true);
        std::cout << "[Tx Bob Commit: " 
                  << (commit_bob ? "COMMITTED" : "ABORTED (SSI SERIALIZATION FAILURE)") << "]\n";
        assert(commit_bob == false);

        // Verify Invariant is PRESERVED!
        auto tx_check = engine.BeginTransaction();
        std::string final_a = *engine.Read(tx_check, "doctor:alice:on_call");
        std::string final_b = *engine.Read(tx_check, "doctor:bob:on_call");
        std::cout << "[FINAL STATE UNDER SSI: Alice=" << final_a << ", Bob=" << final_b << "]\n";
        std::cout << "SUCCESS: At least one doctor remains on call! Invariant Preserved!\n";
        assert(final_a == "FALSE" && final_b == "TRUE");
        engine.Commit(tx_check);
    }
    std::cout << "Scenario 4 PASSED: SSI prevented non-serializable write skew.\n\n";

    // ------------------------------------------------------------------------
    // SCENARIO 5: Vacuum Garbage Collection of Obsolete Version Chains
    // ------------------------------------------------------------------------
    std::cout << ">>> SCENARIO 5: Vacuum Garbage Collection\n";
    {
        engine.PrintVersionChain("account:alice");

        // Run multiple rapid updates
        for (int i = 0; i < 5; ++i) {
            auto tx = engine.BeginTransaction();
            engine.Write(tx, "account:alice", std::to_string(2000 + i * 100));
            engine.Commit(tx);
        }

        std::cout << "\nVersion Chain BEFORE Vacuum:\n";
        engine.PrintVersionChain("account:alice");

        // Run Vacuum with no active transactions blocking
        size_t reclaimed = engine.Vacuum();
        std::cout << "\n[Vacuum Process Executed: Reclaimed " << reclaimed << " dead versions]\n";

        std::cout << "Version Chain AFTER Vacuum:\n";
        engine.PrintVersionChain("account:alice");
    }
    std::cout << "Scenario 5 PASSED: Obsolete versions purged successfully.\n\n";

    std::cout << "================================================================================\n";
    std::cout << "         ALL CONCURRENCY CONTROL & ISOLATION TESTS EXECUTED PERFECTLY!          \n";
    std::cout << "================================================================================\n";

    return 0;
}
```

---

## 6. 🧪 STORAGE & KERNEL PROFILING PROTOCOL

### 6.1 Lock Wait Time & Contention Profiling via eBPF / bpftrace

To diagnose lock manager latency under high concurrency, systems engineers trace lock acquisition durations directly in kernel space or user space using `bpftrace`.

#### eBPF Script: Tracing Database Lock Wait Histograms (`db_lock_latency.bt`)
```bash
#!/usr/bin/env bpftrace
/**
 * db_lock_latency.bt
 * Traces lock acquisition latency in microseconds and generates a power-of-2 histogram.
 */

usdt:/usr/bin/postgres:lock__start
{
    @start[tid] = nsecs;
}

usdt:/usr/bin/postgres:lock__end
/@start[tid]/
{
    $duration_us = (nsecs - @start[tid]) / 1000;
    @lock_latency_us = hist($duration_us);
    delete(@start[tid]);
}

interval:s:10
{
    print(@lock_latency_us);
}
```

**Interpreting Results:**
- If the histogram shows a bimodal distribution with a second peak exceeding $10,000\ \mu\text{s}$ ($10\text{ ms}$), lock convoying and thread context switching (`futex` sleeps) are degrading throughput.

---

### 6.2 Monitoring Version Chain Depth & Vacuum Starvation in PostgreSQL

Long-running read transactions pin the database snapshot horizon (`xmin`), preventing `VACUUM` from reclaiming dead tuples and causing devastating table bloat:

```sql
-- 1. Identify Long-Running Transactions Blocking Vacuum (Pinning Oldest XID)
SELECT 
    pid, 
    usename, 
    application_name, 
    client_addr, 
    backend_xmin, 
    age(backend_xmin) AS xmin_age,
    now() - xact_start AS transaction_duration,
    query
FROM pg_stat_activity
WHERE backend_xmin IS NOT NULL
ORDER BY age(backend_xmin) DESC
LIMIT 5;

-- 2. Inspect Dead Tuple Ratio and Bloat on Contentious Tables
SELECT 
    relname AS table_name, 
    n_live_tup AS live_tuples, 
    n_dead_tup AS dead_tuples,
    ROUND(100.0 * n_dead_tup / NULLIF(n_live_tup + n_dead_tup, 0), 2) AS dead_tuple_percent,
    last_vacuum, 
    last_autovacuum
FROM pg_stat_user_tables
ORDER BY n_dead_tup DESC
LIMIT 10;
```

---

### 6.3 Diagnosing Deadlocks in MySQL InnoDB

When deadlocks occur under InnoDB, the storage engine records the full transaction history, lock modes, and dependency graph of the last cycle:

```sql
-- Display Detailed InnoDB Engine Status (Includes Deadlock Graph & Locks Held)
SHOW ENGINE INNODB STATUS\G

-- Output Section of Interest:
------------------------
LATEST DETECTED DEADLOCK
------------------------
2026-11-07 14:22:01 0x7f8a12345700
*** (1) TRANSACTION:
TRANSACTION 4829104, ACTIVE 0 sec starting index read
mysql tables in use 1, locked 1
LOCK WAIT 2 lock struct(s), heap size 1136, 1 row lock(s)
MySQL thread id 42, OS thread handle 140231, query id 98124 localhost root updating
UPDATE accounts SET balance = balance - 100 WHERE id = 101

*** (1) WAITING FOR THIS LOCK TO BE GRANTED:
RECORD LOCKS space id 42 page no 3 n bits 72 index PRIMARY of table `bank`.`accounts` 
trx id 4829104 lock_mode X locks rec but not gap waiting

*** (2) TRANSACTION:
TRANSACTION 4829105, ACTIVE 0 sec inserting
MySQL thread id 43, OS thread handle 140232, query id 98125 localhost root updating
UPDATE accounts SET balance = balance + 100 WHERE id = 202

*** (2) HOLDS THE LOCK(S):
RECORD LOCKS space id 42 page no 3 n bits 72 index PRIMARY of table `bank`.`accounts` 
trx id 4829105 lock_mode X locks rec but not gap

*** WE ROLL BACK TRANSACTION (1)
```

---

## 7. 🎙️ SENIOR / PRINCIPAL SPOKEN INTERVIEW DRILL

### The Question:
*"How does MVCC enable lock-free reads while maintaining Snapshot Isolation, what is Write Skew, and how does Serializable Snapshot Isolation (SSI) eliminate it without acquiring read locks?"*

### Verbatim 20–30s Executive Spoken Response:
> *"Modern database engines achieve lock-free reads under Multi-Version Concurrency Control (MVCC) by decoupling readers from writers. Every row update appends a new version with creation and deletion transaction IDs (`xmin`/`xmax`), linked via undo rollback pointers. When a transaction begins, it captures an immutable Read View snapshot of active transactions. Readers scan version chains backwards to reconstruct the latest version committed prior to snapshot creation, allowing readers to never block writers and writers to never block readers.*
> 
> *While Snapshot Isolation eliminates dirty reads, fuzzy reads, and phantoms using First-Committer-Wins write locking, it remains vulnerable to **Write Skew**. Write Skew occurs when concurrent transactions evaluate a shared invariant, but write to completely disjoint rows—such as two on-call doctors simultaneously taking leave. Because their write sets do not overlap, both commit cleanly, violating the global invariant.*
> 
> *Serializable Snapshot Isolation (SSI) eliminates Write Skew without read locks by tracking in-memory **$rw$-antidependencies**—edges drawn when a transaction reads a version that is concurrently overwritten by another transaction. By the Cahill theorem, every non-serializable cycle requires two consecutive antidependencies with a central pivot transaction ($T_{\text{in}} \xrightarrow{rw} T_{\text{pivot}} \xrightarrow{rw} T_{\text{out}}$). SSI flags this dangerous structure and proactively aborts the pivot transaction with a serialization failure, guaranteeing true Serializability at 95% of raw MVCC throughput."*

---

## 8. ⚠️ REAL-WORLD FAILURE MODES, EDGE CASES & ANTI-PATTERNS

### 1. The 2-Hour Analytics Query vs Table Bloat Apocalypse
* **Anti-Pattern:** A data scientist runs a 2-hour analytical query (`SELECT COUNT(*), AVG(val) FROM transactions WHERE ...`) directly against the primary OLTP database under Repeatable Read.
* **Failure Cascade:** The query's Read View captures an old `low_limit_id`. PostgreSQL's `VACUUM` daemon cannot prune any dead tuple whose deletion is newer than that `low_limit_id`. As high-throughput OLTP writes continue, hundreds of gigabytes of dead tuples accumulate in the table heap. Disk space is exhausted, B+ tree leaf pages split excessively, and sequential table scans degrade by $100\times$.
* **Architectural Mitigation:**
  1. Configure `idle_in_transaction_session_timeout = 60000` (1 minute).
  2. Configure `old_snapshot_threshold` to forcibly abort queries attempting to read undo logs older than a configured limit.
  3. Route heavy OLAP reporting queries to read-replicas with logical replication.

---

### 2. The PostgreSQL 32-Bit Transaction ID Wraparound Panic
* **Anti-Pattern:** In PostgreSQL, transaction IDs (`xid`) are 32-bit unsigned integers ($2^{32} \approx 4.29 \text{ billion}$). PostgreSQL uses modular comparison: if $XID_2 - XID_1 < 2^{31}$, $XID_2$ is considered newer.
* **Failure Cascade:** If a database runs for months without vacuuming, and the transaction counter advances past $2^{31}$ ($2.1$ billion transactions) without "freezing" old tuples, older committed tuples are suddenly interpreted as being in the far future, becoming **completely invisible**! To prevent silent data corruption, PostgreSQL initiates an emergency safety shutdown and refuses to accept any write commands, entering read-only panic mode.
* **Architectural Mitigation:**
  1. Autovacuum must be aggressively tuned: lower `autovacuum_freeze_max_age` (e.g., 200 million).
  2. Implement monitoring alerts when `SELECT max(age(datfrozenxid)) FROM pg_database` exceeds 1 billion transactions.
  3. PostgreSQL 64-bit transaction ID architectures (`xid8` in newer internal modules) resolve wraparound limits.

---

### 3. Lock Escalation Storms (Row Locks to Table Locks)
* **Anti-Pattern:** In systems with limited lock manager memory (such as Microsoft SQL Server or older systems), executing a batch update across 50,000 rows exhausts the engine's lock manager heap.
* **Failure Cascade:** The engine triggers **Lock Escalation**, converting 50,000 granular row-level Exclusive ($X$) locks into a single monolithic Table-level Exclusive ($X$) lock. Thousands of concurrent micro-transactions attempting to read or write any row in that table are instantly blocked, causing catastrophic connection pool exhaustion and cascading gateway timeouts (`HTTP 504`).
* **Architectural Mitigation:**
  1. Chunk massive updates into small deterministic batches (e.g., `LIMIT 500` per batch with sleep intervals).
  2. Prefer database engines like PostgreSQL and MySQL InnoDB that do not escalate row locks into table locks (storing row locks in row headers or clustered index records).

---

### 4. Financial Ledger Double-Spend Under Naive Snapshot Isolation
* **Anti-Pattern:** A fintech payment system relies on PostgreSQL's default `READ COMMITTED` or `REPEATABLE READ` to transfer funds:
  ```python
  # BUGGY CODE: Vulnerable to Write Skew / Lost Update!
  balance = db.query("SELECT balance FROM accounts WHERE user_id = 42")
  if balance >= transfer_amount:
      db.execute("UPDATE accounts SET balance = balance - :amt WHERE user_id = 42")
  ```
* **Failure Cascade:** Two concurrent API requests arrive simultaneously. Both read `balance = $100`. Both transfer $\$80$. Under Snapshot Isolation without explicit row-locking, the updates execute sequentially, reducing balance to $\$20$ and then $-\$60$, or overwriting each other, permitting an illegal double-spend overdraft.
* **Architectural Mitigation:**
  1. Explicitly acquire pessimistic row locks: `SELECT balance FROM accounts WHERE user_id = 42 FOR UPDATE`.
  2. Use atomic database-level arithmetic: `UPDATE accounts SET balance = balance - 80 WHERE user_id = 42 AND balance >= 80`.
  3. Enforce true Serializability via Serializable Snapshot Isolation (`SET TRANSACTION ISOLATION LEVEL SERIALIZABLE`).

---

## 9. 📋 SYSTEMS ARCHITECT VERIFICATION CHECKLIST

```
┌──────────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                SYSTEMS ARCHITECT CONCURRENCY & ISOLATION CHECKLIST                               │
├────┬───────────────────────────────────────────┬──────────────────────────────────────────────────────────────────┤
│ #  │ Verification Item                         │ Architectural Target / Production Invariant                      │
├────┼───────────────────────────────────────────┼──────────────────────────────────────────────────────────────────┤
│ 1  │ **Isolation Level Alignment**             │ Explicitly configure isolation level per use-case:               │
│    │                                           │ • Read Committed: General web OLTP read queries.                 │
│    │                                           │ • Snapshot Isolation / RR: Reporting and reconciliation queries. │
│    │                                           │ • Serializable (SSI): Financial ledger and on-call rotations.    │
├────┼───────────────────────────────────────────┼──────────────────────────────────────────────────────────────────┤
│ 2  │ **Explicit Locking on Invariants**        │ If using Snapshot Isolation, guard multi-row constraints with    │
│    │                                           │ explicit `SELECT ... FOR UPDATE` or mutex table rows.            │
├────┼───────────────────────────────────────────┼──────────────────────────────────────────────────────────────────┤
│ 3  │ **Deadlock Timeout Tuning**               │ Configure `deadlock_timeout` between 200 ms and 1000 ms. Prevent │
│    │                                           │ prolonged thread stalls while avoiding excessive cycle checks.   │
├────┼───────────────────────────────────────────┼──────────────────────────────────────────────────────────────────┤
│ 4  │ **Deterministic Lock Acquisition Order**   │ Enforce global ordering when acquiring multiple locks:           │
│    │                                           │ Always lock accounts in ascending primary key order (`id_A < id_B`).│
├────┼───────────────────────────────────────────┼──────────────────────────────────────────────────────────────────┤
│ 5  │ **Autovacuum Aggressiveness**             │ Lower `autovacuum_vacuum_scale_factor` to 0.05 (5%) and increase │
│    │                                           │ `maintenance_work_mem` to 1 GB on write-heavy OLTP databases.    │
├────┼───────────────────────────────────────────┼──────────────────────────────────────────────────────────────────┤
│ 6  │ **Long-Running Transaction Bounds**       │ Enforce `statement_timeout` (e.g. 30s) and `idle_in_transaction` │
│    │                                           │ timeouts (e.g. 60s) to prevent undo log / heap bloat cascades.   │
├────┼───────────────────────────────────────────┼──────────────────────────────────────────────────────────────────┤
│ 7  │ **Retry Loop Implementation**             │ Client connection pools must wrap transactions in retry loops to │
│    │                                           │ handle transient `40001 serialization_failure` and deadlocks.    │
├────┼───────────────────────────────────────────┼──────────────────────────────────────────────────────────────────┤
│ 8  │ **Undo Tablespace Capacity Planning**     │ Size MySQL InnoDB undo tablespaces to hold at least $4\times$    │
│    │                                           │ peak hourly write volume to absorb purge thread lag.             │
├────┼───────────────────────────────────────────┼──────────────────────────────────────────────────────────────────┤
│ 9  │ **Lock Manager Hash Sizing**              │ Ensure lock hash table stripe count $\ge 1024$ to eliminate      │
│    │                                           │ CPU cacheline bouncing (`MESI`) across multi-socket NUMA nodes.  │
├────┼───────────────────────────────────────────┼──────────────────────────────────────────────────────────────────┤
│ 10 │ **Wraparound Monitoring**                 │ Set Prometheus alerts on `pg_database.datfrozenxid` age at       │
│    │                                           │ $1.0 \times 10^9$ transactions (50% before wraparound emergency).│
└────┴───────────────────────────────────────────┴──────────────────────────────────────────────────────────────────┘
```

---

> **Navigation:** [⬅️ Previous: Day 26: Transaction Durability & ARIES Recovery](day-026-transaction-durability-aries-recovery-wal-invariants-and-undo-redo.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📋 Pillar 4 Roadmap](roadmap.md) | [📖 Master Specification](master-specification.md) | [Next: Day 28: Distributed Storage & Capstone Crucible ➡️](day-028-distributed-storage-replication-quorums-vector-clocks-and-pillar-4-capstone-crucible.md)
