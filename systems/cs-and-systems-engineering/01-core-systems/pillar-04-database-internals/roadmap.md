---
status: learning
tags: [systems, cs-and-systems-engineering, core-systems]
updated: 2026-12
---

# 🗄️ PILLAR 4: DATABASE INTERNALS, STORAGE ENGINES & CONCURRENCY CONTROL
## *Granular 7-Day Mastery Roadmap, Daily Production Labs & Storage Profiling Crucible (Days 22–28)*

> **Navigation:** [⬅️ Previous: Pillar 3: Networking & Web Protocols](../pillar-03-networking-and-web-protocols/roadmap.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📖 Master Specification](master-specification.md) | [Next: Pillar 5: Distributed Systems ➡️](../../02-distributed-and-design/pillar-05-distributed-systems-and-consensus/roadmap.md)

---

```
========================================================================================================================
                               PILLAR 4: 7-DAY STORAGE ENGINES & CONCURRENCY CONTROL TOPOLOGY
========================================================================================================================

  [ DAY 22: STORAGE & PAGE LAYOUTS ]   Disk Blocks ──► Slotted Page Architecture ──► NSM (Row) vs PAX (Columnar)
                                             │
  [ DAY 23: BUFFER POOL MANAGEMENT ]   Page Table Frames ──► 2Q / Clock-Sweep Eviction ──► Direct I/O (O_DIRECT) Bypass
                                             │
  [ DAY 24: B+ TREES & INDEXING ]      High-Fanout B+ Trees ──► Lehman-Yao B-link Trees ──► Concurrent Latch Crabbing
                                             │
  [ DAY 25: LSM-TREES & SSTABLES ]     MemTable SkipList ──► Append-Only WAL ──► SSTables & Bloom Filters ──► Compaction
                                             │
  [ DAY 26: ARIES CRASH RECOVERY ]     WAL Invariant (pageLSN <= flushedLSN) ──► Steal/No-Force ──► Analysis/Redo/Undo
                                             │
  [ DAY 27: CONCURRENCY & MVCC ]       Strict 2PL & Deadlock Graphs ──► MVCC Row Version Chains ──► Snapshot Isolation / SSI
                                             │
  [ DAY 28: DISTRIBUTED STORAGE ]      Consistent Hash Rings ──► Tunable Quorums (R+W>N) ──► Vector Clocks ──► Capstone
========================================================================================================================
```

---

## 🧭 CURRICULUM OVERVIEW & PEDAGOGICAL STANDARD

Data storage systems represent the foundation of persistent state. Designing high-throughput databases requires deep mechanical sympathy with non-volatile media physics (NVMe flash erase blocks vs random writes), in-memory page caching, concurrent latch contention, crash recovery guarantees (ARIES), multi-version concurrency control, and distributed replica quorums.

Every day in this 7-day curriculum adheres to our publication-grade standard:
1. **Theoretical Deep-Dive & Mathematical Invariants:** Concrete formulas (Slotted Page capacity, Bloom filter false positive probability $p pprox (1 - e^{-kn/m})^k$, B+ tree height $h \le \lceil \log_{\lceil M/2 
ceil} N 
ceil$, Write Amplification Factor $	ext{WAF} = rac{	ext{Bytes Written to Storage}}{	ext{Bytes Written by User}}$, WAL Flush Invariant $	ext{pageLSN} \le 	ext{flushedLSN}$, Quorum Invariant $R + W > N$).
2. **5W1H Systems Dimension:** What, Who, When, Where, Why, and How.
3. **Storage Wire Diagrams & Byte Layouts:** ASCII byte-level diagrams of Slotted Pages, record headers, B+ tree leaf nodes, SSTable index blocks, and WAL log records.
4. **Hands-On Production Lab:** Zero-allocation, production code in modern C++20.
5. **Storage & Kernel Profiling Protocol:** Measuring I/O performance using Linux `fio`, `iostat -xz 1`, `blktrace`, `hexdump`, and eBPF tracepoints.
6. **Senior / Principal Spoken Interview Drill:** Verbatim 20–30s verbal responses with architectural trade-off defense.

---

## 📅 DAY-BY-DAY CURRICULUM & PRODUCTION LAB SYLLABUS

### 📍 [DAY 22: Storage Hierarchy, Slotted Pages & Row vs Columnar Layouts](day-022-storage-hierarchy-slotted-pages-and-row-vs-columnar-layouts.md)
* **Pedagogical Objective:** Master disk storage hierarchies (NVMe flash 4KB pages, 2MB erase blocks), Slotted Page architecture (slot pointer array, free space gap, tuple payload), N-ary Storage Model (NSM row store) vs Decomposition Storage Model (DSM) and Partition Attributes Across (PAX columnar hybrid), record headers (null bitmaps, field offsets), and 8-byte word alignment.
* **5W1H Taxonomy Focus:**
  * *What:* Slotted page layouts, tuple line pointers (`offset`, `length`), and columnar page chunks.
  * *Why:* Naive fixed-size records cause severe internal fragmentation; non-compacted variable-length records cause external fragmentation and disk sprawl.
  * *How:* Slotted pages grow slot pointers downward from the top and record data upward from the bottom, meeting at the dynamic free space gap.
* **Storage Architecture Blueprint:**
  ```
  +─────────────────────────────────────────────────────────────────────────────+
  |                                SLOTTED PAGE (4096 BYTES)                    |
  | [ Page Header: LSN (8B), FreePtr (2B), SlotCount (2B), Flags (4B) ]          |
  | ┌──────────────┬──────────────┬──────────────┬────────────────────────────┐ │
  | │ Slot 0 (4B)  │ Slot 1 (4B)  │ Slot 2 (4B)  │ ... Slots Grow Downward ──►│ │
  | └──────────────┴──────────────┴──────────────┴────────────────────────────┘ │
  |                                                                             |
  |                           FREE SPACE GAP                                    |
  |                                                                             |
  | ┌────────────────────────────────────────────┬────────────────────────────┐ │
  | │◄── Data Records Grow Upward From Bottom    │ Tuple 1 (Record Header...) │ │
  | ├────────────────────────────────────────────┴────────────────────────────┤ │
  | │ Tuple 0: [Null Bitmap (2B), Offsets (4B), Col1 (8B), Col2 (VarChar)...]  │ │
  +─┴─────────────────────────────────────────────────────────────────────────┴─+
  ```
* **Daily Production Lab:**
  - **Filename:** `day_22_slotted_page_engine.cpp`
  - **Task:** Implement a zero-allocation, 4096-byte Slotted Disk Page serializer in C++20 with variable-length record insertion, tombstone deletion, in-place defragmentation compaction, and a PAX columnar block layout.
* **Storage Profiling Drill:**
  - `hexdump -C data_page.bin` (verifying slot offsets, record headers, and padding alignment).
  - Calculate internal fragmentation and storage density across 10,000 inserted records.
* **Senior Spoken Drill (20–30s):**
  > *"Database engines structure disk blocks as Slotted Pages to handle variable-length attributes without external fragmentation. Slot pointers at the page header grow downward while tuple records grow upward from the end of the block, meeting in the middle. For OLTP point lookups, row-oriented NSM maximizes spatial locality by fetching entire rows in a single 4KB read; for OLAP aggregations, columnar PAX stores attributes contiguously to enable SIMD vectorization and 90% compression."*

---

### 📍 [DAY 23: Buffer Pool Management: 2Q, LRU-K, Clock-Sweep & Direct I/O](day-023-buffer-pool-management-2q-lru-k-clock-sweep-and-direct-io.md)
* **Pedagogical Objective:** Master database buffer pool architecture (Frame table, Page table hash map, Free list), why naive LRU fails catastrophically under sequential table scans (cache pollution), Clock-Sweep (Second-Chance) eviction, LRU-K backward distance estimation, 2Q (Two-Queue) scan-resistant replacement, dirty page writeback daemons, and Direct I/O (`O_DIRECT`) kernel page cache bypass.
* **5W1H Taxonomy Focus:**
  * *What:* Buffer pool frames, page latching (`pin_count`), dirty bits, and page eviction algorithms.
  * *Why:* Relying on the OS page cache causes double-buffering memory waste and unpredictable write stalls when the kernel flusher daemon triggers.
  * *How:* Bypassing the kernel cache via `O_DIRECT`, pinning pages in memory during query execution, and using 2Q to evict one-hit sequential scan pages immediately.
* **Buffer Pool Architecture Blueprint:**
  ```
  User Query ──► Page Table Lookup (PageID -> FrameID)
                      │
        ┌─────────────┴─────────────┐
        ▼                           ▼
  [ CACHE HIT ]               [ CACHE MISS ]
  Pin Page Frame              Acquire Frame from Free List (or Evict via 2Q / Clock)
  Acquire Read/Write Latch    Read from Disk via O_DIRECT ──► Load Frame ──► Pin Frame
  Return Frame Pointer        Return Frame Pointer
  ```
* **Daily Production Lab:**
  - **Filename:** `day_23_buffer_pool_manager.cpp`
  - **Task:** Build a high-concurrency, thread-safe Buffer Pool Manager in C++20 with 2Q scan-resistant eviction ($A1_{in}, A1_{out}, Am$), atomic `pin_count`, dirty page tracking, and simulated direct disk block persistence.
* **Storage Profiling Drill:**
  - Benchmark buffer pool hit ratio under 80/20 Zipfian point reads vs a full 1 GB sequential table scan; verify 2Q protects frequently accessed hot pages.
* **Senior Spoken Drill (20–30s):**
  > *"Databases manage their own memory via a Buffer Pool using Direct I/O (`O_DIRECT`) to prevent double buffering in the OS page cache and to maintain strict write ordering for durability. To avoid cache pollution where a single sequential scan evicts the entire working set, enterprise engines use scan-resistant eviction policies like 2Q or Clock-Sweep, staging newly read pages in a FIFO probe queue before promoting them to the active hot cache."*

---

### 📍 [DAY 24: B+ Trees & Indexing: Node Layout, B-Link Trees & Concurrent Latch Crabbing](day-024-b-plus-trees-node-layout-b-link-trees-and-concurrent-latch-crabbing.md)
* **Pedagogical Objective:** Master B+ Tree search and update invariants (fanout $B$, height $O(\log_B N)$, node occupancy bounds $\lceil M/2 
ceil \le k \le M$), cache-conscious node binary search, node split and merge mechanics, Lehman-Yao B-link tree architecture (high-key attribute, right-sibling horizontal pointer enabling concurrent lock-free reads while write splits propagate upwards), and concurrent latch crabbing protocols.
* **5W1H Taxonomy Focus:**
  * *What:* B+ tree interior vs leaf nodes, Lehman-Yao B-link trees, and latch crabbing (coupling).
  * *Why:* Standard B+ tree root latches create massive concurrency bottlenecks under multi-core writer workloads.
  * *How:* B-link trees add a right-sibling pointer and high-key to each node, allowing readers to traverse horizontally without holding parent latches during splits.
* **B-Link Tree Node Split Blueprint:**
  ```
  Before Split:
  [ Node A: HighKey = 100, Next = C ] ──► [ Node C ]

  After Split (Key 50 added):
  [ Node A: HighKey = 50, Next = B ] ──► [ Node B: HighKey = 100, Next = C ] ──► [ Node C ]
  (Readers looking for Key 75 in Node A follow Next pointer to Node B without deadlock!)
  ```
* **Daily Production Lab:**
  - **Filename:** `day_24_b_plus_tree_concurrent.cpp`
  - **Task:** Implement a high-fanout, cache-aligned B+ Tree in C++20 with Lehman-Yao B-link concurrency pointers, concurrent latch crabbing, and multi-threaded insert/search stress tests.
* **Storage Profiling Drill:**
  - `perf stat -e L1-dcache-load-misses,cycles,instructions ./day_24_bench`
  - Measure search and insert throughput under 1, 4, 8, and 16 concurrent worker threads.
* **Senior Spoken Drill (20–30s):**
  > *"B+ Trees optimize for disk block transfers by maximizing fanout, keeping tree height to 3 or 4 levels for billions of rows. Under heavy write concurrency, standard latch crabbing causes root-level contention. We mitigate this using Lehman-Yao B-link Trees: by augmenting each node with a right-sibling pointer and a high-key boundary, readers can safely detect concurrent splits and navigate horizontally without acquiring locks on parent nodes."*

---

### 📍 [DAY 25: LSM-Trees, MemTable, SSTables, Bloom Filters & Compaction Strategies](day-025-lsm-trees-memtable-sstables-bloom-filters-and-compaction-strategies.md)
* **Pedagogical Objective:** Master Log-Structured Merge-Tree architecture, transforming random writes into sequential disk I/O, MemTable concurrent SkipList, Write-Ahead Log (WAL), immutable Sorted String Tables (SSTables: data blocks, index block, filter block), Bloom Filter mathematics ($m = -rac{n \ln p}{(\ln 2)^2}$, $k = rac{m}{n} \ln 2$), double-hashing Bloom filters (Kirsch-Mitzenmacher optimization), Compaction strategies: Size-Tiered (STCS) vs Leveled Compaction (LCS), write amplification factor (WAF), read amplification, and space amplification.
* **5W1H Taxonomy Focus:**
  * *What:* The LSM-Tree storage hierarchy (RAM MemTable $	o$ L0 $	o$ L1 $\dots$ LN SSTables), Bloom filters, and compaction engines.
  * *Why:* Random in-place updates destroy write throughput on flash storage; LSM-trees append data sequentially to maximize write IOPS.
  * *How:* Writes append to a WAL and insert into an in-memory SkipList; when full, the MemTable flushes to an immutable L0 SSTable, and background threads perform multi-way merge compaction.
* **LSM-Tree Hierarchy & Compaction Blueprint:**
  ```
  Write Request ──► [ Write-Ahead Log (WAL) ] (Sequential Disk Append)
                └──► [ MemTable (SkipList in RAM) ]
                            │ (Flushes when full)
                            ▼
  [ L0 SSTables ]   (Overlapping Key Ranges: High Read Amplification!)
         │
         ▼ (Background Multi-Way Merge Compaction)
  [ L1 SSTables ]   [ SSTable 1 (A-D) ] ──► [ SSTable 2 (E-H) ] ──► [ SSTable 3 (I-L) ]
  [ L2 SSTables ]   (Partitioned, Non-Overlapping Key Ranges: 1 Seek per Level!)
  ```
* **Daily Production Lab:**
  - **Filename:** `day_25_lsm_storage_engine.cpp`
  - **Task:** Build a functional LSM-Tree storage engine in C++20 with concurrent SkipList MemTable, append-only WAL, SSTable block builder with prefix truncation, double-hashing Bloom filters, and a 2-way Leveled Compaction worker.
* **Storage Profiling Drill:**
  - Measure point read latency with vs without Bloom filter; calculate empirical Write Amplification Factor ($	ext{WAF}$).
* **Senior Spoken Drill (20–30s):**
  > *"LSM-Trees trade read latency and background I/O for exceptional write throughput by buffering writes in an in-memory MemTable and appending to an immutable SSTable on disk. Point read amplification across multiple levels is neutralized by Bloom filters, which eliminate 99% of unnecessary SSTable disk seeks. Under high sustained ingest, compaction debt must be managed carefully to avoid write stalls when background merge threads cannot keep pace with incoming throughput."*

---

### 📍 [DAY 26: Transaction Durability, ARIES Recovery, WAL Invariants & Undo/Redo](day-026-transaction-durability-aries-recovery-wal-invariants-and-undo-redo.md)
* **Pedagogical Objective:** Master transaction durability, Write-Ahead Logging (WAL) invariant: $	ext{pageLSN} \le 	ext{flushedLSN}$, Steal vs No-Steal and Force vs No-Force buffer pool policies (why Steal + No-Force is optimal for performance), Log record anatomy (LSN, prevLSN, transID, type, pageID, undo/redo payload), Compensation Log Records (CLRs) with `undoNextLSN` preventing cascading recovery aborts, Fuzzy Checkpointing, ARIES 3-Phase Crash Recovery: 1) Analysis Phase (rebuilding Dirty Page Table & Active Transaction Table), 2) Redo Phase (Repeating history from smallest `recLSN`), 3) Undo Phase (rolling back uncommitted active transactions).
* **5W1H Taxonomy Focus:**
  * *What:* The ARIES recovery algorithm, Log Sequence Numbers (LSN), and CLRs.
  * *Why:* Crash recovery must be fully idempotent; crashing repeatedly during recovery must never corrupt persistent state or duplicate operations.
  * *How:* By repeating history during the Redo phase (restoring database state to the exact millisecond of the crash) before undoing uncommitted transactions using CLRs.
* **ARIES 3-Phase Recovery Blueprint:**
  ```
  LOG TIMELINE:
  ───[ Smallest recLSN ]────────[ Checkpoint ]────────────────[ CRASH! ]───►
             │                         │                            │
             │   ◄── 1. ANALYSIS ──────┘ (Finds active txns & DPT)  │
             │                                                      │
             └────── 2. REDO ("Repeat History" forward) ───────────►│
                                                                    │
             ◄────── 3. UNDO (Roll back uncommitted txns with CLRs) ┘
  ```
* **Daily Production Lab:**
  - **Filename:** `day_26_aries_recovery_engine.cpp`
  - **Task:** Build a complete ARIES crash recovery engine in C++20 implementing the WAL invariant, dirty page table tracking, fuzzy checkpoints, and the 3-phase Analysis $	o$ Redo $	o$ Undo recovery pipeline.
* **Storage Profiling Drill:**
  - Simulate sudden process crash midway through 10,000 active transactions; execute recovery and assert 100% data integrity and zero committed data loss.
* **Senior Spoken Drill (20–30s):**
  > *"Modern databases achieve high write throughput by pairing a Steal/No-Force buffer pool policy with Write-Ahead Logging. The core invariant is that dirty page changes can never be flushed to disk until the corresponding log record's LSN is synced. Under ARIES recovery, we first execute an Analysis pass from the last checkpoint to identify dirty pages and active transactions, repeat history during the Redo pass to restore exact crash-state, and roll back uncommitted transactions using Compensation Log Records to guarantee recovery idempotency."*

---

### 📍 [DAY 27: Concurrency Control, 2PL, Deadlock Detection, MVCC & Snapshot Isolation](day-027-concurrency-control-2pl-deadlock-detection-mvcc-and-snapshot-isolation.md)
* **Pedagogical Objective:** Master transaction isolation & ANSI SQL levels (Read Uncommitted, Read Committed, Repeatable Read, Serializable), Concurrency anomalies: Dirty Read, Non-Repeatable Read, Phantom Read, Lost Update, Write Skew, Two-Phase Locking (2PL: Growing phase, Shrinking phase), Strict 2PL (S2PL) vs Rigorous 2PL, Deadlock handling: Wait-For Graph cycle detection (Tarjan/DFS) vs Deadlock prevention (Wait-Die vs Wound-Wait timestamp ordering), Multi-Version Concurrency Control (MVCC): row version chains (roll pointer, `xmin`/`xmax`, `txid`), Read Views / Active Transaction Snapshots ("Readers never block Writers; Writers never block Readers"), Snapshot Isolation (SI) vs Serializable Snapshot Isolation (SSI: tracking $rw$-antidependency cycles).
* **5W1H Taxonomy Focus:**
  * *What:* Lock manager hash tables, Wait-For graphs, MVCC row version headers, and SSI trackers.
  * *Why:* Pessimistic locking (2PL) starves readers on contentious workloads; naive MVCC suffers from write skew under Snapshot Isolation.
  * *How:* MVCC maintains version chains in undo logs; Serializable Snapshot Isolation (SSI) tracks $rw$-antidependencies (dangerous structures) to abort conflicting transactions before serializability is violated.
* **MVCC Version Chain Blueprint:**
  ```
  Primary Table:
  [ Row Key: 101 ] ──► Current Version: [ TxID: 300, RollPtr ──► Undo Log Slot A ]
                                                                        │
  Undo Log Segment:                                                     ▼
  [ Slot A ] ──► Version 2: [ TxID: 200, Val: "Beta", RollPtr ──► Undo Log Slot B ]
                                                                        │
  [ Slot B ] ──► Version 1: [ TxID: 100, Val: "Alpha", RollPtr: NULL ] ◄┘
  (Transaction with Snapshot TxID=250 reads Version 2; Transaction with Snapshot TxID=150 reads Version 1)
  ```
* **Daily Production Lab:**
  - **Filename:** `day_27_mvcc_transaction_manager.cpp`
  - **Task:** Build an in-memory MVCC Transaction Manager in C++20 with row version chains, snapshot read view evaluator, first-committer-wins write-write conflict resolution, vacuum garbage collection of obsolete versions, and SI write-skew anomaly demonstration.
* **Storage Profiling Drill:**
  - Measure transaction throughput and abort rates under high write contention; benchmark 2PL lock waiting vs MVCC snapshot reads.
* **Senior Spoken Drill (20–30s):**
  > *"Two-Phase Locking guarantees serializability by holding locks until transaction commit, but severely throttles read concurrency. Modern systems adopt Multi-Version Concurrency Control (MVCC) where readers inspect an immutable snapshot of committed row versions without acquiring shared locks. While Snapshot Isolation prevents dirty and non-repeatable reads, it is vulnerable to Write Skew anomalies. We achieve true Serializability without lock stalls using Serializable Snapshot Isolation (SSI), which detects cycles of $rw$-antidependencies in the dynamic serialization graph."*

---

### 📍 [DAY 28: Distributed Storage, Replication Quorums, Vector Clocks & Capstone Crucible](day-028-distributed-storage-replication-quorums-vector-clocks-and-pillar-4-capstone-crucible.md)
* **Pedagogical Objective:** Master distributed storage fundamentals, Hash ring partitioning (Consistent Hashing with virtual nodes), Data replication: Synchronous vs Asynchronous replication, Tunable Quorums (Dynamo style: $N$ replicas, $R$ read quorum, $W$ write quorum; Strong consistency condition: $R + W > N$), Read Repair & Sloppy Quorums with Hinted Handoff, Causality tracking via Vector Clocks and Version Vectors, Merkle Trees for anti-entropy replica synchronization, and execute the Pillar 4 Capstone Crucible.
* **5W1H Taxonomy Focus:**
  * *What:* Dynamo-style tunable quorums, Vector Clocks, Merkle anti-entropy trees, and storage engine synthesis.
  * *Why:* Single-node storage is constrained by physical disk capacity and vulnerable to node crashes; distributed clusters must preserve consistency across network partitions.
  * *How:* Consistent hashing evenly spreads partitions; $R + W > N$ quorums ensure the read set overlaps the write set by at least one node containing the latest version.
* **Distributed Quorum & Consistent Hashing Blueprint:**
  ```
                   CONSISTENT HASH RING (2^32 - 1)
                               Node A (V-nodes)
                                /                                 Node D (V-nodes)      Node B (V-nodes)
                                \            /
                               Node C (V-nodes)

  Quorum Invariant: N = 3 Replicas, W = 2, R = 2  ──► R + W = 4 > 3 (STRONG OVERLAP!)
  Write: Acknowledged by Node A & Node B (W=2)
  Read:  Fetches from Node B & Node C (R=2) ──► Node B returns newest Version Vector!
  ```
* **Pillar 4 Capstone Crucible & Mock Interview:**
  * **System Design Problem:** *"Design an Ultra-High-Throughput Distributed Multi-Model Storage Engine achieving 1,000,000 writes/sec with LSM-Tree storage tier, MVCC snapshot isolation, ARIES durability guarantees, and cross-AZ Raft replication."*
  * **Verbatim Spoken Defense:** Synthesizing all of Pillar 4 under 45-minute Principal Database Architect interview conditions.

---

## ⚖️ SENIOR & STAFF CANDIDATE EVALUATION RUBRIC (PILLAR 4)

```
┌──────────────────────────────┬─────────────────────────────────────────────────────────┬─────────────────────────────────────────────────────────┐
│ EVALUATION DIMENSION         │ SENIOR SYSTEMS ENGINEER (L5)                            │ STAFF / PRINCIPAL SYSTEMS ARCHITECT (L6/L7+)            │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 1. Disk Formats & Layouts    │ Knows slotted pages avoid fixed-size padding waste.     │ Explains row-oriented NSM vs columnar PAX mechanics;   │
│                              │ Understands basic page headers and record null bitmaps. │ calculates flash erase block write amplification (WAF). │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 2. Buffer Management         │ Understands why database buffers cache disk pages.      │ Diagnoses sequential scan cache pollution; implements   │
│                              │ Uses basic LRU eviction.                                │ 2Q and Clock-Sweep with Direct I/O (O_DIRECT) bypass.   │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 3. Storage Indexing          │ Explains B+ tree search and range scan efficiency.      │ Designs Lehman-Yao B-link trees for lock-free reader    │
│                              │ Knows LSM-trees are optimized for fast writes.          │ concurrency; calculates Bloom filter bits per key.      │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 4. Durability & Recovery     │ Understands Write-Ahead Logging (WAL) and fsync.        │ Proves ARIES 3-phase recovery invariants (pageLSN <=    │
│                              │ Knows committed transactions survive crashes.           │ flushedLSN); prevents cascading aborts via CLRs.       │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 5. Concurrency & Isolation   │ Differentiates Read Committed and Serializable.         │ Traces MVCC row version chains; explains SSI rw-anti-   │
│                              │ Uses 2PL and avoids basic deadlocks.                    │ dependency cycle detection and SI write-skew anomalies. │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 6. Distributed Storage       │ Understands sharding keys and primary-replica setups.   │ Proves Dynamo quorum overlap math (R + W > N); resolves │
│                              │ Uses read-replicas for read scaling.                    │ concurrent conflicts via Vector Clocks & Merkle trees.  │
└──────────────────────────────┴─────────────────────────────────────────────────────────┴─────────────────────────────────────────────────────────┘
```

---

> **Navigation:** [⬅️ Previous: Pillar 3: Networking & Web Protocols](../pillar-03-networking-and-web-protocols/roadmap.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📖 Master Specification](master-specification.md) | [Next: Pillar 5: Distributed Systems ➡️](../../02-distributed-and-design/pillar-05-distributed-systems-and-consensus/roadmap.md)
