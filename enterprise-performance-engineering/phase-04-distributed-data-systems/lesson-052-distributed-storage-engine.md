# **Lesson 52 — Distributed Storage Engine Internals**

**Phase 04 — Distributed Data Systems & Architecture**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Dimension                | Scope                                                  |
| ------------------------ | ------------------------------------------------------ |
| Lesson                   | 52 of 104                                              |
| Phase                    | 04 — Lesson 8 of 14                                    |
| Previous lesson          | Distributed Query Optimizer                            |
| Implementation           | BankDDS v0.7 → v0.8                                    |
| Primary technologies     | LSM-tree, WAL, SSTable, MVCC, distributed storage      |
| Reference engines        | RocksDB, LevelDB, Pebble, Cassandra, TiKV, CockroachDB |
| Implementation languages | Python, C#                                             |
| Learning standard        | 16 sections                                            |
| Knowledge assessment     | None                                                   |

In Lesson 51, we examined how a distributed query optimizer determines **where and how to execute a query**. In this lesson, we move beneath the query execution layer to understand **where and how the underlying data is physically stored, retrieved, recovered and maintained**.

The central engineering challenge is not simply storing large amounts of data across machines. It is maintaining predictable performance, durability, consistency and recoverability while the system continuously receives writes, serves reads, moves partitions and experiences failures.

## **1. Distributed storage fundamentals**

### **1.1 The complete database architecture**

A storage engine is responsible for translating logical data operations into physical storage operations.

Its responsibilities commonly include record encoding, physical indexing, caching, version management, durable writes, recovery, space reclamation, integrity verification and background maintenance.

Distributed storage adds placement, replication, failure-domain awareness, remote access and partition migration.

### **1.2 Storage architecture models**

**Shared-nothing architecture**

Each node owns its compute, memory and storage resources. Data is partitioned and typically replicated between nodes.

**Shared-disk architecture**

Multiple compute nodes access common storage. Cache coherence and write coordination become important.

**Disaggregated compute and storage**

Compute and storage scale independently. A dedicated storage service manages persistent data, placement and recovery.

| Property        | Shared-nothing          | Shared-disk           | Disaggregated                          |
| --------------- | ----------------------- | --------------------- | -------------------------------------- |
| Compute scaling | Coupled to nodes        | Partially independent | Independent                            |
| Data locality   | Strong                  | Cache-dependent       | Network/cache-dependent                |
| Storage scaling | Often coupled           | Shared infrastructure | Independent                            |
| Rebalancing     | Physical data movement  | Often less movement   | Metadata or storage-service operations |
| Main challenge  | Skew and redistribution | Coordination          | Remote latency and caching             |

These categories can overlap. A disaggregated storage service may itself use a shared-nothing architecture internally.

### **1.3 Block, file and object storage**

| Interface      | Addressing                | Typical use                                   |
| -------------- | ------------------------- | --------------------------------------------- |
| Block storage  | Logical block address     | Database pages and WAL volumes                |
| File storage   | File path and byte offset | Shared files and database files               |
| Object storage | Object key                | Immutable SSTables, backups, analytical files |

Block storage supports random block access. File storage adds a filesystem abstraction. Object storage generally operates on complete objects and byte-range reads rather than arbitrary in-place page updates.

Immutable storage structures are particularly compatible with object storage because they avoid frequent modification of existing objects.

### **1.4 Storage control plane and data plane**

The control plane determines partition ownership, replica placement, capacity allocation, membership, migration and recovery policy.

The data plane performs actual reads, writes, replication, caching and compaction.

A control-plane decision that changes ownership must be coordinated with data-plane write authority. Updating routing metadata alone does not prevent an obsolete owner from accepting writes.

### **1.5 Durability, availability and consistency**

These properties are independent:

| Property       | Question answered                                         |
| -------------- | --------------------------------------------------------- |
| Durability     | Does an acknowledged write survive the specified failure? |
| Availability   | Can the system continue serving requests?                 |
| Consistency    | Which values and histories may readers observe?           |
| Integrity      | Can corruption or invalid state be detected?              |
| Recoverability | Can correct state be reconstructed after failure?         |

A replicated system may be highly available while returning stale data. A locally durable database may be unavailable after losing its host. A checksummed file may be intact while containing logically incorrect financial records.

Storage engineering must define each guarantee explicitly.

## **2. B-tree versus LSM-tree architecture**

### **2.1 Why storage engines use different data structures**

A database storage engine must balance competing objectives:

- Random point-read latency.
- Sequential range-scan throughput.
- Random write throughput.
- Storage utilization.
- Cache efficiency.
- Background maintenance overhead.
- Crash recovery time.

B-trees and Log-Structured Merge Trees (LSM-trees) address these objectives differently.

**B+tree**

**LSM-tree**

### **2.2 B-tree write path**

A conventional WAL-backed B-tree engine performs approximately the following operations:

```plaintext
Update request
    → Locate target page
    → Acquire required locks/latches
    → Generate transaction log record
    → Modify cached page
    → Make commit log durable
    → Eventually flush dirty page
```

Page modifications can be buffered and combined. Therefore, a B-tree does not necessarily perform one random physical write for every logical update.

Nevertheless, maintaining page-oriented structures can introduce random I/O, page splits, fragmentation and dirty-page management.

### **2.3 LSM-tree write path**

```plaintext
Update request
    → Append WAL record
    → Update MemTable
    → Acknowledge according to durability policy
    → Freeze full MemTable
    → Flush immutable sorted file
    → Compact sorted files in background
```

The LSM-tree converts many random logical writes into sequential file-writing operations.

However, the cost of maintaining sorted data is deferred rather than eliminated. Compaction must eventually merge, rewrite and reclaim old data.

### **2.4 Engineering comparison**

| Dimension                  | B-tree                               | LSM-tree                          |
| -------------------------- | ------------------------------------ | --------------------------------- |
| Mutable storage            | Pages                                | MemTable                          |
| Persistent structure       | Tree of pages                        | Immutable sorted runs             |
| Point reads                | Tree traversal                       | MemTable and candidate runs       |
| Range reads                | Ordered leaf traversal               | Merge across runs                 |
| Update strategy            | Page modification                    | Append and merge                  |
| Delete strategy            | Delete/ghost/version cleanup         | Tombstones                        |
| Background maintenance     | Checkpoint, vacuum, page maintenance | Flush and compaction              |
| Major write overhead       | Logging and page writes              | Logging and repeated compaction   |
| Read amplification         | Usually bounded by tree depth        | Depends on run count and filters  |
| Space amplification        | Fragmentation and old versions       | Overlapping runs and old versions |
| Object-storage suitability | Requires additional adaptation       | Immutable runs fit naturally      |

Neither structure is universally superior. The correct choice depends on workload shape, durability requirements, hardware and maintenance behavior.

### **2.5 Workload suitability**

| Workload                      | Commonly attractive design                |
| ----------------------------- | ----------------------------------------- |
| Account lookup by primary key | B-tree or cached LSM                      |
| High-volume event ingestion   | LSM-tree                                  |
| Frequent random updates       | Workload-dependent                        |
| Ordered account statements    | B-tree or optimized LSM range scans       |
| Time-series ingestion         | LSM or time-partitioned immutable storage |
| Large analytical scans        | Columnar immutable files                  |
| Mixed OLTP and analytics      | Hybrid architecture                       |

## **3. LSM-tree internal architecture**

### **3.1 Complete storage-engine structure**

This represents a conventional leveled LSM architecture. Individual engines differ in how they organize levels, runs, caches and metadata.

### **3.2 Write-ahead log**

The WAL records changes before the storage engine acknowledges a durable write.

For a simple key-value engine:

```plaintext
Sequence: 1042
Operation: PUT
Key: ACCOUNT-001
Value: 125000
Checksum: ...
```

The WAL protects writes that exist in memory but have not yet been flushed into immutable files.

It is not the same thing as:

| Log                 | Primary purpose                               |
| ------------------- | --------------------------------------------- |
| Storage WAL         | Local crash recovery                          |
| Raft log            | Distributed agreement and ordered replication |
| Transaction journal | Commit and rollback semantics                 |
| CDC log             | Downstream change consumption                 |
| Event store         | Authoritative domain-event history            |

Some engines integrate several of these roles, but the guarantees must still be distinguished.

### **3.3 MemTable**

A MemTable is a mutable in-memory structure holding recently written records.

Common implementations include skip lists, balanced trees, hash-based structures and specialized concurrent data structures.

A sorted MemTable supports efficient ordered flushing and range iteration.

When it reaches a configured threshold, an engine may freeze it and create a replacement:

```plaintext
MemTable A — frozen, waiting for flush
MemTable B — mutable, accepting new writes
```

If writes arrive faster than frozen MemTables can be flushed, memory pressure grows and the engine eventually needs backpressure.

### **3.4 Internal keys and sequence numbers**

An LSM engine may represent a logical key using an internal key containing:

```plaintext
User key | Sequence number | Record type
```

For example:

| User key  | Sequence | Type   | Value |
| --------- | -------- | ------ | ----- |
| Account-A | 105      | PUT    | 15000 |
| Account-A | 102      | PUT    | 12000 |
| Account-A | 97       | DELETE | —     |
| Account-A | 90       | PUT    | 10000 |

A latest-value lookup returns the newest applicable record.

A snapshot read at sequence 103 returns 12000.

A snapshot read at sequence 100 observes the deletion.

Production MVCC engines may use transaction timestamps and transaction status in addition to sequence numbers.

### **3.5 SSTable structure**

SSTable means Sorted String Table, although modern implementations can store arbitrary encoded keys and values.

A representative block-based format:

Common components include data blocks, restart points, prefix compression, block checksums, index blocks, filter blocks, properties and a footer.

The exact layout is engine-specific.

### **3.6 Sparse indexes and fence pointers**

A dense index contains an entry for every indexed record.

A sparse index contains entries for selected records or block boundaries.

Suppose an SSTable contains one million sorted records and each indexed block contains 128 records.

\\[ N\_{index}=\left\lceil\frac{1000000}{128}\right\rceil=7813 \\]

The sparse index needs approximately 7,813 entries instead of one million.

Point lookup:

```plaintext
Search sparse index
    → Identify candidate block
    → Read candidate block
    → Search records inside block
```

Fence pointers or separator keys describe the key range associated with a block or file.

### **3.7 Manifest**

The manifest describes the active storage state.

```json
{
  "sequence": 1042,
  "levels": {
    "0": ["000031.sst", "000032.sst"],
    "1": ["000020.sst", "000021.sst"]
  }
}
```

A manifest can record active files, sequence watermarks, level membership, key ranges and format metadata.

Production engines may maintain an append-only manifest of version edits rather than rewriting the complete catalog every time.

The critical invariant is:

> A published manifest must never reference an SSTable that has not been made durable.

## **4. Read paths, MVCC and caching**

### **4.1 Point lookup**

Consider `GET Account-A`.

A production lookup uses sequence visibility, file metadata, filters, indexes and caches to avoid unnecessary reads.

The first physical record found is not always the correct logical result. Search order and snapshot visibility must establish that the returned record is the newest visible version.

### **4.2 Bloom filters**

A Bloom filter is a probabilistic membership structure.

It can answer:

- Definitely absent.
- Possibly present.

It cannot prove that a key exists.

For a correctly constructed and queried filter, false positives are possible, but false negatives are not.

The storage engine can skip an SSTable when its filter proves that the requested key is absent.

Bloom filters are especially valuable for negative point lookups and workloads with many overlapping runs.

### **4.3 Bloom filter mathematical model**

For \\(n\\) inserted keys, \\(m\\) bits and \\(k\\) hash functions:

\\[ p\approx(1-e^{-kn/m})^k \\]

The approximately optimal number of hash functions is:

\\[ k\_{opt}=\frac mn\ln2 \\]

Required bits per key for a target false-positive probability:

\\[ \frac mn=-\frac{\ln p}{(\ln2)^2} \\]

### **Bloom filter sizing laboratory**

Number of keys

Bits per key

**10 bits**

Estimated false-positive rate

# **0.819%**

Filter memory

# **11.92 MiB**

Hash functions

# **7**

Expected false positives per 1M absent-key probes

# **8,194**

Idealized mathematical estimates; excludes filter metadata and implementation overhead.

### **4.4 Block cache and table cache**

| Cache                | Contents                                                |
| -------------------- | ------------------------------------------------------- |
| Block cache          | Recently accessed data and possibly index/filter blocks |
| Table cache          | Open table readers and associated metadata              |
| OS page cache        | Filesystem pages                                        |
| Remote storage cache | Locally retained remote data blocks                     |
| MemTable             | Unflushed mutable records, not merely a cache           |

A database may use direct I/O to reduce double caching, or buffered I/O to benefit from the operating system's page cache.

Cache configuration must be considered together with MemTable size, compaction buffers, query memory and concurrent workloads.

### **4.5 Range scans and merge iterators**

A range scan may need to merge multiple sorted sources.

```plaintext
MemTable: A@12, D@14
Run 3:    A@10, B@11, E@9
Run 2:    B@5, C@6, D@7
```

Latest-value result:

```plaintext
A@12, B@11, C@6, D@14, E@9
```

A production implementation commonly uses a heap-based merge iterator.

For \\(K\\) sorted sources and \\(M\\) records examined:

\\[ T=O(M\log K) \\]

The iterator can use approximately \\(O(K)\\) merge state, excluding block buffers, version handling and output buffering.

BankDDS v0.8 instead uses a fully materialized merge. This simplifies correctness verification but is not suitable for unbounded production scans.

### **4.6 Tombstones**

A delete operation cannot immediately remove older immutable records.

Instead, the engine writes a tombstone.

```plaintext
Older SSTable: Account-A = 100
Newer SSTable: Account-A = DELETE
```

The newer tombstone hides the older value.

Removing the tombstone while an older visible record still exists can resurrect deleted data.

### **4.7 MVCC snapshot retention**

Suppose a reader holds snapshot sequence 100.

```plaintext
Account-A@120 = 300
Account-A@110 = 200
Account-A@90  = 100
```

The reader must continue to see the version at sequence 90.

Compaction cannot discard that version merely because a newer version exists.

A production garbage-collection boundary must consider active snapshots, transactions, replication lag, backup requirements and change-stream retention.

BankDDS v0.8 implements latest-value semantics and sequence ordering, not historical snapshot reads.

## **5. Flush, compaction and garbage collection**

### **5.1 Flush lifecycle**

\#chatgpt-mermaid-\_r_666\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_666\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_666\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_666\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_666\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_666\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_666\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_666\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_666\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_666\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_666\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_666\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_666\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_666\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_666\_ p{margin:0;}#chatgpt-mermaid-\_r_666\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_666\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_666\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_666\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_666\_ .label text,#chatgpt-mermaid-\_r_666\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_666\_ .node rect,#chatgpt-mermaid-\_r_666\_ .node circle,#chatgpt-mermaid-\_r_666\_ .node ellipse,#chatgpt-mermaid-\_r_666\_ .node polygon,#chatgpt-mermaid-\_r_666\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_666\_ .rough-node .label text,#chatgpt-mermaid-\_r_666\_ .node .label text,#chatgpt-mermaid-\_r_666\_ .image-shape .label,#chatgpt-mermaid-\_r_666\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_666\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_666\_ .rough-node .label,#chatgpt-mermaid-\_r_666\_ .node .label,#chatgpt-mermaid-\_r_666\_ .image-shape .label,#chatgpt-mermaid-\_r_666\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_666\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_666\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_666\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_666\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_666\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_666\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_666\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_666\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_666\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_666\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_666\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_666\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_666\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_666\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_666\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_666\_ .icon-shape,#chatgpt-mermaid-\_r_666\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_666\_ .icon-shape p,#chatgpt-mermaid-\_r_666\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_666\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_666\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_666\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_666\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_666\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_666\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_666\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_666\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_666\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_666\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_666\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_666\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_666\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_666\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_666\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_666\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_666\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_666\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_666\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_666\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_666\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_666\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_666\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_666\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_666\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_666\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_666\_ .node rect,#chatgpt-mermaid-\_r_666\_ .node circle,#chatgpt-mermaid-\_r_666\_ .node ellipse,#chatgpt-mermaid-\_r_666\_ .node polygon,#chatgpt-mermaid-\_r_666\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_666\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_666\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_666\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_666\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_666\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Mutable MemTableFreeze MemTableCreate sorted fileFlush and fsync filePublish file metadataMake manifest durableRetire covered WAL records

The WAL must remain recoverable until the newly published persistent state is durable.

### **5.2 Compaction**

Compaction merges immutable sorted files, resolves superseded versions and produces new immutable files.

### **5.3 Leveled compaction**

Leveled compaction organizes persistent files into levels whose target capacities grow geometrically.

For levels beyond L0, files typically have nonoverlapping key ranges within each level.

Advantages include predictable point-read behavior, fewer overlapping files and relatively controlled space amplification.

Disadvantages include repeated rewriting of overlapping data and potentially high write amplification.

### **5.4 Size-tiered compaction**

Size-tiered compaction merges similarly sized runs.

```plaintext
4 × 64 MB runs
    → 1 × 256 MB run

4 × 256 MB runs
    → 1 × 1 GB run
```

This can reduce repeated rewriting compared with aggressive leveling, but multiple overlapping runs may increase read and space amplification.

### **5.5 Universal and FIFO compaction**

Universal compaction, as used in RocksDB terminology, manages sorted runs using size, age and amplification policies. It is broadly related to tiered compaction.

FIFO compaction removes old files according to retention or size policies.

FIFO is appropriate only when deleting entire old files is semantically valid. It is not a general-purpose strategy for authoritative account balances or financial journals.

### **5.6 Compaction strategy comparison**

| Strategy    | Read amplification        | Write amplification   | Space overhead                  | Suitable workload                           |
| ----------- | ------------------------- | --------------------- | ------------------------------- | ------------------------------------------- |
| Leveled     | Generally lower           | Often higher          | Generally lower                 | Read-heavy mixed workloads                  |
| Size-tiered | Higher overlap            | Often lower           | Higher temporary overhead       | Write-heavy ingestion                       |
| Universal   | Policy-dependent          | Policy-dependent      | Can be substantial              | Large sequential workloads                  |
| FIFO        | Depends on retained files | Low merge overhead    | Retention-controlled            | Expiring logs and time-series               |
| Full merge  | Low after completion      | Potentially very high | Requires temporary output space | Educational engines, controlled maintenance |

### **5.7 Compaction scheduling**

A production scheduler considers:

- Level capacity and compaction scores.
- Overlapping key ranges.
- Pending compaction bytes.
- Available storage bandwidth.
- Foreground read and write latency.
- Free disk space.
- Snapshot retention.
- Concurrent compaction conflicts.

Compaction is part of the database's ongoing write workload, not an optional housekeeping activity.

### **5.8 Tombstone garbage collection**

In a single-node engine, tombstones may be discarded when no older version or active snapshot can require them.

In a distributed engine, additional constraints arise.

```plaintext
Replica A: DELETE key K
Replica B: DELETE key K
Replica C: Old value of K; offline
```

If A and B discard their tombstones before C receives the deletion, subsequent repair may reintroduce the old value unless the replication protocol prevents it.

Tombstone retention must therefore be designed together with repair, replica membership, recovery and version ordering.

## **6. Mathematical foundations and storage amplification**

### **6.1 LSM-tree level sizing**

Let:

- \\(M\\) = base persistent level capacity.
- \\(T\\) = level size ratio.
- \\(L\\) = number of persistent levels.

Then:

\\[ C_i=M T^{i-1} \\]

Total capacity:

\\[ C\_{total}=M\frac{T^L-1}{T-1} \\]

For a base level of 256 MiB and size ratio 10:

0 GiB700 GiB1.4K GiB2.1K GiB2.8K GiBL1L2L3L4L5

The number of levels grows logarithmically with data size, but the amount of data rewritten during compaction depends on overlap, update patterns and scheduling.

### **6.2 Write amplification**

Write amplification is the ratio of physical or engine-level bytes written to logical application bytes written.

\\[ WA=\frac{B\_{written}}{B\_{logical}} \\]

For example:

| Write component            | Bytes  |
| -------------------------- | ------ |
| Logical application writes | 100 GB |
| WAL writes                 | 110 GB |
| MemTable flushes           | 95 GB  |
| Compaction writes          | 650 GB |
| Total engine writes        | 855 GB |

\\[ WA=\frac{855}{100}=8.55 \\]

This is an illustrative engine-level calculation.

Filesystem journaling, replication, storage-device firmware and SSD garbage collection can introduce additional amplification.

### **6.3 Read amplification**

Read amplification can be measured using either physical I/O operations or bytes.

\\[ RA\_{bytes}=\frac{B\_{read}}{B\_{requested}} \\]

For a 100-byte record retrieved by reading a 16 KiB block:

\\[ RA\_{bytes}=\frac{16384}{100}=163.84 \\]

Caching may eliminate the physical storage read, while the engine still processes the corresponding block.

Therefore, engine-level bytes read and device-level bytes read should be measured separately.

### **6.4 Space amplification**

\\[ SA=\frac{B\_{physical}}{B\_{live}} \\]

If a database contains 500 GB of live data but occupies 800 GB:

\\[ SA=1.6 \\]

The additional 300 GB may contain obsolete versions, tombstones, temporary compaction files, metadata and fragmentation.

### **6.5 The amplification trade-off**

Conceptual trade-off: reducing one form of amplification may increase another.

Aggressive compaction can improve read performance and reclaim space while increasing background write traffic.

Deferred compaction may improve immediate write throughput but accumulate future maintenance work.

### **6.6 Compaction debt**

Let:

- \\(\lambda_c\\) = rate at which compaction work is generated.
- \\(\mu_c\\) = rate at which compaction work is completed.
- \\(D(t)\\) = pending compaction work.

For a constant-rate model:

\\[ D(t)=\max(0,D_0+(\lambda_c-\mu_c)t) \\]

Suppose the engine generates 180 MB/s of compaction work but processes only 120 MB/s.

After one hour:

\\[ D(3600)=60\times3600=216000MB \\]

The engine accumulates 216 GB of additional compaction debt.

### **6.7 Compaction capacity planning**

### **Storage write-capacity laboratory**

Logical ingestion

**100 MB/s**

Total write amplification

**8×**

Available write bandwidth

**1000 MB/s**

Required write bandwidth

# **800 MB/s**

Modeled utilization

# **80.0%**

Maximum sustainable logical rate

# **125.0 MB/s**

Unserved write work per hour

# **0.0 GB**

Remaining write-bandwidth headroom: 200 MB/s.Constant-rate model. Excludes read traffic, CPU, latency, replication and storage-device amplification.

### **6.8 Write stalls**

Write stalls occur when background maintenance cannot keep up with incoming writes.

\#chatgpt-mermaid-\_r_67a\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_67a\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_67a\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_67a\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_67a\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_67a\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_67a\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_67a\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_67a\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_67a\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_67a\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_67a\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_67a\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_67a\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_67a\_ p{margin:0;}#chatgpt-mermaid-\_r_67a\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_67a\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_67a\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_67a\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_67a\_ .label text,#chatgpt-mermaid-\_r_67a\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_67a\_ .node rect,#chatgpt-mermaid-\_r_67a\_ .node circle,#chatgpt-mermaid-\_r_67a\_ .node ellipse,#chatgpt-mermaid-\_r_67a\_ .node polygon,#chatgpt-mermaid-\_r_67a\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_67a\_ .rough-node .label text,#chatgpt-mermaid-\_r_67a\_ .node .label text,#chatgpt-mermaid-\_r_67a\_ .image-shape .label,#chatgpt-mermaid-\_r_67a\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_67a\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_67a\_ .rough-node .label,#chatgpt-mermaid-\_r_67a\_ .node .label,#chatgpt-mermaid-\_r_67a\_ .image-shape .label,#chatgpt-mermaid-\_r_67a\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_67a\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_67a\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_67a\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_67a\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_67a\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_67a\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_67a\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_67a\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_67a\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_67a\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_67a\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_67a\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_67a\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_67a\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_67a\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_67a\_ .icon-shape,#chatgpt-mermaid-\_r_67a\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_67a\_ .icon-shape p,#chatgpt-mermaid-\_r_67a\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_67a\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_67a\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_67a\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_67a\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_67a\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_67a\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_67a\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_67a\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_67a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_67a\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_67a\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_67a\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_67a\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_67a\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_67a\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_67a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_67a\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_67a\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_67a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_67a\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_67a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_67a\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_67a\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_67a\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_67a\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_67a\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_67a\_ .node rect,#chatgpt-mermaid-\_r_67a\_ .node circle,#chatgpt-mermaid-\_r_67a\_ .node ellipse,#chatgpt-mermaid-\_r_67a\_ .node polygon,#chatgpt-mermaid-\_r_67a\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_67a\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_67a\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_67a\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_67a\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_67a\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}High ingestion rateMemTables fillFlush creates SSTablesL0 file count increasesCompaction falls behindWrite slowdownWrite stall

A write stall protects the engine against unbounded memory usage and storage amplification.

It is often a symptom of insufficient maintenance capacity, not simply insufficient foreground write threads.

### **6.9 IOPS and throughput**

For a simplified fixed-size I/O workload:

\\[ Throughput=IOPS\times BlockSize \\]

For 50,000 IOPS at 16 KiB:

\\[ Throughput=781.25MiB/s \\]

Actual throughput depends on queue depth, access pattern, latency, device limits and concurrent workloads.

Little's Law connects outstanding I/O requests and latency:

\\[ Q=\lambda W \\]

At 50,000 IOPS with an average latency of 0.5 ms:

\\[ Q=50000\times0.0005=25 \\]

Approximately 25 concurrent outstanding requests are needed under these idealized assumptions.

### **6.10 Cache hit rate and expected latency**

For cache hit probability \\(h\\):

\\[ E[T]=hT\_{cache}+(1-h)T\_{storage} \\]

If cache latency is 0.05 ms and storage latency is 5 ms:

| Cache hit rate | Modeled mean latency |
| -------------- | -------------------- |
| 50%            | 2.525 ms             |
| 90%            | 0.545 ms             |
| 95%            | 0.2975 ms            |
| 99%            | 0.0995 ms            |
| 99.9%          | 0.05495 ms           |

This is a mean-latency model. Even a small cache-miss rate can dominate high-percentile latency.

## **7. Crash consistency and durable publication**

### **7.1 What does a successful write mean?**

A write may pass through several layers:

```plaintext
Application memory
    → Language runtime buffer
        → OS page cache
            → Device controller cache
                → Persistent media
```

A successful `write()` call does not necessarily establish durability.

A storage engine typically uses synchronization operations such as `fsync()` or equivalent platform APIs to request persistence.

The actual guarantee depends on the operating system, filesystem, storage device, virtualization layer and storage-service contract.

### **7.2 WAL record framing**

A recoverable WAL needs record boundaries and integrity checks.

A representative format:

The checksum detects many accidental payload corruptions. It does not provide cryptographic authenticity.

A production format may also protect the header, include record types and version identifiers, and support block fragmentation.

### **7.3 Incomplete records and torn writes**

Consider a WAL containing:

```plaintext
Record 1 — complete
Record 2 — complete
Record 3 — incomplete
```

Recovery may replay records 1 and 2, then discard the incomplete trailing record.

A checksum mismatch in a complete record should generally be treated as corruption rather than silently ignored.

There is an important distinction:

| Condition                         | Interpretation              |
| --------------------------------- | --------------------------- |
| Incomplete trailing header        | Possible interrupted append |
| Incomplete trailing payload       | Possible interrupted append |
| Complete record with bad checksum | Detected corruption         |
| Invalid sequence ordering         | Invalid recovery history    |
| Missing referenced SSTable        | Broken persistent state     |

A damaged length field can resemble an incomplete record. Robust production recovery needs stronger framing and validation than the educational implementation provides.

### **7.4 Atomic file replacement**

A common POSIX publication pattern is:

```python
with open(temporary_path, "wb") as f:
    f.write(payload)
    f.flush()
    os.fsync(f.fileno())

os.replace(temporary_path, final_path)
```

However, atomic replacement and durable replacement are different guarantees.

The directory entry may also need synchronization:

```python
fd = os.open(parent_directory, os.O_RDONLY | os.O_DIRECTORY)

try:
    os.fsync(fd)
finally:
    os.close(fd)
```

Newly created directories introduce additional parent-directory durability requirements.

### **7.5 Crash-safe flush ordering**

| Failure point                                     | Expected recovery                                   |
| ------------------------------------------------- | --------------------------------------------------- |
| Before new SSTable publication                    | Replay old WAL                                      |
| After SSTable publication, before manifest        | Ignore unreferenced SSTable; replay WAL             |
| After manifest publication, before WAL retirement | Load SSTable; skip already-covered WAL records      |
| After WAL retirement                              | Load published SSTable and replay subsequent writes |

This ordering is implemented in BankDDS v0.8, subject to its documented filesystem and single-writer assumptions.

### **7.6 Checkpointing and log truncation**

A checkpoint establishes a recoverable boundary between persistent state and subsequent log records.

A simplified recovery watermark:

```plaintext
Manifest sequence: 5000

WAL records:
4998 — already covered
4999 — already covered
5000 — already covered
5001 — replay
5002 — replay
```

Log truncation must account for all consumers that still require historical records.

In a production distributed database, those consumers may include replicas, backup processes, CDC pipelines and transaction recovery mechanisms.

### **7.7 Unknown write outcomes**

Suppose the WAL synchronization succeeds, but the process fails before returning a response.

The client cannot infer whether the write was applied.

```plaintext
Client sends write
    → WAL made durable
    → Process fails
    → Client receives timeout
```

After restart, the write may be present.

Financial systems must resolve unknown outcomes using stable operation identifiers, idempotency and authoritative transaction evidence.

A WAL checksum alone does not solve this problem.

## **8. Distributed durability and disaggregated storage**

### **8.1 Local durability versus replicated durability**

A locally synchronized WAL protects against a defined set of local failures.

It does not necessarily protect against:

- Complete disk loss.
- Host destruction.
- Availability-zone failure.
- Regional outage.
- Administrative deletion.
- Correlated software corruption.

Distributed durability requires appropriately independent copies or erasure-coded fragments.

### **8.2 Replicated storage**

A three-replica system can often tolerate one replica failure while maintaining a majority.

However, this requires a correct replication protocol, valid membership, durable acknowledgment semantics and safe leader election.

Three independent storage directories on one machine are not three independent durable replicas.

### **8.3 Replica capacity overhead**

For replication factor \\(r\\):

\\[ C\_{physical}=rC\_{logical} \\]

A 10 TB logical dataset with three full replicas requires 30 TB before local space amplification and metadata.

If each replica has space amplification of 1.4:

\\[ C\_{physical}=10\times3\times1.4=42TB \\]

Compaction and migration may require additional temporary capacity.

### **8.4 Erasure coding**

An erasure-coded storage system divides data into \\(k\\) data fragments and \\(m\\) parity fragments.

The nominal storage overhead is:

\\[ Overhead=\frac{k+m}{k} \\]

**Three-way replication**

Complete data copy

Complete data copy

Complete data copy

# **3.0×**

Nominal storage overhead

**6+3 erasure coding**

D1

D2

D3

D4

D5

D6

P1

P2

P3

# **1.5×**

Nominal storage overhead

A suitable 6+3 maximum-distance-separable code can reconstruct data from any six available fragments.

Erasure coding reduces storage overhead but introduces encoding, reconstruction and potentially more expensive small-write operations.

### **8.5 Replication versus erasure coding**

| Dimension             | Replication            | Erasure coding                 |
| --------------------- | ---------------------- | ------------------------------ |
| Small random writes   | Usually simpler        | May require parity updates     |
| Read recovery         | Read another copy      | Reconstruct missing fragments  |
| Storage overhead      | Higher                 | Lower                          |
| CPU overhead          | Usually lower          | Encoding and decoding          |
| Network during repair | Full-copy transfer     | Multiple-fragment reads        |
| Common suitability    | Hot transactional data | Large immutable or colder data |

### **8.6 Failure-domain awareness**

The placement system should distinguish disk, host, rack, zone and region failures.

If all replicas share a common power supply or storage controller, their failures are not independent.

A simplified independent-loss model for three replicas with individual loss probability \\(p\\) is:

\\[ P\_{all\ lost}=p^3 \\]

This is not a realistic production durability prediction unless independence and the relevant time window are justified.

Correlated failures, repair duration, latent corruption and operational mistakes can dominate real risk.

### **8.7 Distributed block storage**

Distributed block storage exposes a virtual block device while distributing its contents across storage nodes.

The database sees logical block addresses, while the storage service manages placement, replication, repair and physical media.

This can simplify database deployment but introduces additional network latency and failure modes beneath the database engine.

### **8.8 Object-storage-backed LSM engines**

Immutable SSTables can be uploaded to object storage.

\#chatgpt-mermaid-\_r_696\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_696\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_696\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_696\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_696\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_696\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_696\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_696\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_696\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_696\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_696\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_696\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_696\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_696\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_696\_ p{margin:0;}#chatgpt-mermaid-\_r_696\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_696\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_696\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_696\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_696\_ .label text,#chatgpt-mermaid-\_r_696\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_696\_ .node rect,#chatgpt-mermaid-\_r_696\_ .node circle,#chatgpt-mermaid-\_r_696\_ .node ellipse,#chatgpt-mermaid-\_r_696\_ .node polygon,#chatgpt-mermaid-\_r_696\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_696\_ .rough-node .label text,#chatgpt-mermaid-\_r_696\_ .node .label text,#chatgpt-mermaid-\_r_696\_ .image-shape .label,#chatgpt-mermaid-\_r_696\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_696\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_696\_ .rough-node .label,#chatgpt-mermaid-\_r_696\_ .node .label,#chatgpt-mermaid-\_r_696\_ .image-shape .label,#chatgpt-mermaid-\_r_696\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_696\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_696\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_696\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_696\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_696\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_696\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_696\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_696\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_696\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_696\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_696\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_696\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_696\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_696\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_696\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_696\_ .icon-shape,#chatgpt-mermaid-\_r_696\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_696\_ .icon-shape p,#chatgpt-mermaid-\_r_696\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_696\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_696\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_696\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_696\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_696\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_696\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_696\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_696\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_696\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_696\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_696\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_696\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_696\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_696\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_696\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_696\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_696\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_696\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_696\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_696\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_696\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_696\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_696\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_696\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_696\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_696\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_696\_ .node rect,#chatgpt-mermaid-\_r_696\_ .node circle,#chatgpt-mermaid-\_r_696\_ .node ellipse,#chatgpt-mermaid-\_r_696\_ .node polygon,#chatgpt-mermaid-\_r_696\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_696\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_696\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_696\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_696\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_696\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Compute nodeLocal MemTable and WALLocal block cacheFlush immutable SSTableRemote object storageDurable metadata service

A correct implementation needs a durable metadata publication protocol, immutable object identities, cache invalidation rules, safe garbage collection and a clear recovery contract.

Object storage does not automatically provide a transactional filesystem or a distributed database commit protocol.

### **8.9 Remote storage caching**

Suppose a remote block request has 8 ms latency and a local cache hit has 0.1 ms latency.

At 95% cache hit rate:

\\[ E[T]=0.95(0.1)+0.05(8)=0.495ms \\]

Cold starts, cache eviction and correlated misses can nevertheless cause severe tail-latency increases.

Disaggregated systems often depend on prefetching, read coalescing, local SSD caches and workload-aware cache admission.

### **8.10 Copy-on-write and incremental snapshots**

Copy-on-write allows new versions to reference unchanged existing storage.

```plaintext
Snapshot S1 → Files A, B, C
Snapshot S2 → Files A, B, D
Snapshot S3 → Files A, E, D
```

Unchanged immutable files can be shared between snapshots.

Garbage collection must retain any file referenced by an active snapshot, backup or reader.

A storage snapshot is not necessarily a transaction-consistent database backup unless the relevant log and metadata boundaries are included.

## **9. Cross-platform storage engine comparison**

### **9.1 SQL Server**

SQL Server's conventional rowstore uses 8 KiB pages, allocation structures, B-tree indexes, buffer management and write-ahead transaction logging.

```plaintext
Query executor
    → Access methods
        → Buffer pool
            → Data and index pages

Transaction manager
    → Transaction log
        → Durable log flush
```

Relevant diagnostic interfaces include:

```sql
SELECT
    DB_NAME(database_id) AS DatabaseName,
    file_id,
    num_of_reads,
    num_of_bytes_read,
    io_stall_read_ms,
    num_of_writes,
    num_of_bytes_written,
    io_stall_write_ms
FROM sys.dm_io_virtual_file_stats(NULL, NULL);
```

Use interval deltas rather than treating cumulative counters as instantaneous rates.

SQL Server also provides other storage structures, including columnstore and memory-optimized tables. It should not be characterized as exclusively a B-tree engine.

### **9.2 PostgreSQL**

PostgreSQL uses heap-based table storage, separate indexes, MVCC tuple versions, shared buffers and WAL.

Important maintenance mechanisms include vacuum, freezing, checkpointing and index maintenance.

```sql
SELECT
    relname,
    n_live_tup,
    n_dead_tup,
    last_autovacuum,
    last_autoanalyze
FROM pg_stat_user_tables
ORDER BY n_dead_tup DESC;
```

PostgreSQL vacuum and LSM compaction both address obsolete data, but their physical mechanisms are different.

### **9.3 MySQL InnoDB**

InnoDB uses clustered B-tree indexes, secondary indexes, redo logging, undo records, MVCC, buffer pools and background flushing.

The doublewrite mechanism helps protect against certain partial-page-write failures.

```sql
SHOW ENGINE INNODB STATUS;
```

Investigate dirty pages, redo generation, checkpoint pressure, purge activity, pending I/O and buffer-pool behavior.

### **9.4 LevelDB**

LevelDB is a foundational embedded LSM key-value engine.

Its architecture includes a log, MemTable, immutable MemTable, sorted table files, manifest, version management and leveled compaction.

It is a useful starting point for understanding LSM internals without the broader complexity of a modern distributed database.

### **9.5 RocksDB**

RocksDB extends the LSM design with extensive production-oriented capabilities.

Representative components include:

| Component          | Responsibility                                |
| ------------------ | --------------------------------------------- |
| Column families    | Separate logical key spaces and configuration |
| WAL                | Recovery of unflushed writes                  |
| MemTables          | Mutable write buffering                       |
| Block-based tables | Persistent indexed storage                    |
| Block cache        | Cached data and metadata                      |
| Bloom filters      | Negative lookup elimination                   |
| Compaction picker  | Background merge selection                    |
| Rate limiter       | Background I/O control                        |
| Snapshots          | Sequence-based read visibility                |
| Statistics         | Storage performance diagnostics               |

Representative properties and statistics to investigate include:

```plaintext
rocksdb.num-files-at-level0
rocksdb.estimate-pending-compaction-bytes
rocksdb.cur-size-all-mem-tables
rocksdb.estimate-live-data-size
rocksdb.total-sst-files-size
rocksdb.is-write-stopped
```

Availability and interpretation can vary with engine version and configuration.

### **9.6 Pebble**

Pebble is an LSM key-value engine implemented in Go and used by CockroachDB.

It provides concepts such as internal keys, sequence numbers, snapshots, sorted tables, block caches, compaction and range tombstones.

Its architecture is particularly relevant when investigating how an embedded storage engine interacts with a distributed transactional SQL layer.

### **9.7 Cassandra**

Cassandra uses a distributed partitioned architecture with commit logs, MemTables, SSTables, Bloom filters and compaction.

Important storage concerns include:

- Partition size.
- Tombstone accumulation.
- Compaction strategy.
- Replica repair.
- Read reconciliation.
- Commit-log retention.
- Disk utilization.

Representative operational commands:

```bash
nodetool tablestats
nodetool compactionstats
nodetool tpstats
```

Cassandra's distributed consistency behavior cannot be inferred solely from its local LSM structure.

### **9.8 HBase and Bigtable**

HBase and Bigtable use sorted key-oriented storage architectures.

HBase combines region-based partitioning, MemStores, WALs, HFiles, block caches and compaction, commonly over HDFS.

Bigtable provides a managed distributed wide-column storage service derived from related design principles. Its contemporary internal implementation is not fully exposed.

### **9.9 TiKV and TiDB**

TiKV combines a distributed transactional key-value layer, region-based partitioning, Raft replication and RocksDB-based storage components.

```plaintext
TiDB SQL
    → Distributed transaction and KV requests
        → TiKV Region
            → Raft agreement
                → Apply committed state
                    → Local storage engine
```

The Raft log and the storage engine's durability mechanisms serve related but distinct purposes.

Specific storage layouts, Raft-engine choices and column-family organization depend on the deployed TiKV version.

### **9.10 CockroachDB**

CockroachDB combines distributed SQL, range partitioning, replicated state machines, MVCC and Pebble.

A representative architecture:

```plaintext
SQL optimizer
    → Distributed SQL
        → Transaction coordinator
            → Range leaseholder
                → Raft replication
                    → MVCC key-value storage
                        → Pebble
```

The SQL optimizer's distribution decisions from Lesson 51 ultimately generate storage access patterns that affect cache locality, compaction and remote requests.

### **9.11 FoundationDB**

FoundationDB provides a distributed transactional ordered key-value interface.

Its architecture separates transaction processing, log services and storage servers. Storage-engine choices are version- and configuration-dependent.

It is particularly useful for studying transaction-log-driven distributed storage rather than assuming every distributed database is organized as a collection of independent LSM replicas.

### **9.12 Ceph**

Ceph provides distributed object storage through RADOS and supports block and file interfaces.

Its architecture includes placement, replication or erasure coding, recovery, rebalancing and failure-domain-aware distribution.

Ceph's BlueStore uses raw block devices for object data and RocksDB for important metadata structures.

### **9.13 Azure Storage and Amazon S3**

Azure Storage provides managed storage services with block, file and object-oriented interfaces.

Amazon S3 provides managed object storage with object-level operations and documented consistency guarantees.

These services can support immutable database files, backups, checkpoints and analytical storage. Their public interfaces do not expose a general distributed relational transaction engine.

### **9.14 Amazon Aurora**

Aurora is a prominent example of disaggregated database compute and distributed storage.

Its published architecture describes sending redo information to a distributed storage service rather than requiring the database compute layer to manage conventional page flushing in the same way as a standalone database.

This is different from simply placing an ordinary database data directory on an object-storage bucket.

### **9.15 Consolidated comparison**

| Technology          | Primary storage architecture     | Important maintenance                   |
| ------------------- | -------------------------------- | --------------------------------------- |
| SQL Server rowstore | Page-oriented B-tree/heap        | Checkpoints, page and index maintenance |
| PostgreSQL          | Heap, indexes, WAL               | Vacuum, freezing, checkpoints           |
| MySQL InnoDB        | Clustered B-tree                 | Flushing, purge, checkpoints            |
| LevelDB             | Embedded LSM                     | Flush and compaction                    |
| RocksDB             | Configurable embedded LSM        | Flush, compaction, cache management     |
| Pebble              | Embedded LSM                     | Compaction and version management       |
| Cassandra           | Distributed LSM-style storage    | Compaction, repair, tombstone handling  |
| HBase               | Distributed sorted files         | MemStore flush, HFile compaction        |
| Bigtable            | Managed sorted key-value storage | Managed storage maintenance             |
| TiKV                | Replicated transactional KV      | Raft recovery and storage compaction    |
| CockroachDB         | Distributed MVCC KV over Pebble  | Range management and compaction         |
| FoundationDB        | Distributed transactional KV     | Log and storage-server maintenance      |
| Ceph                | Distributed object storage       | Repair, recovery, rebalancing           |
| Azure Storage       | Managed storage infrastructure   | Service-managed placement and repair    |
| Amazon S3           | Managed object storage           | Lifecycle and object management         |
| Aurora              | Disaggregated database storage   | Distributed storage recovery            |

These comparisons describe architectural principles. Exact current versions, implementation paths and service-specific guarantees were not live-verified or tested during this lesson.

## **10. Source-code investigation**

### **10.1 Representative source-code map**

| Repository | Investigation entry point                      |
| ---------- | ---------------------------------------------- |
| LevelDB    | `db/db_impl.cc`                                |
| LevelDB    | `db/version_set.cc`                            |
| LevelDB    | `db/log_reader.cc`                             |
| LevelDB    | `table/table_builder.cc`                       |
| RocksDB    | `db/db_impl/`                                  |
| RocksDB    | `db/compaction/`                               |
| RocksDB    | `db/memtable.cc`                               |
| RocksDB    | `table/block_based/`                           |
| RocksDB    | `cache/`                                       |
| Pebble     | `internal/` and `sstable/`                     |
| Pebble     | `compaction.go`                                |
| PostgreSQL | `src/backend/storage/buffer/`                  |
| PostgreSQL | `src/backend/access/transam/`                  |
| PostgreSQL | `src/backend/access/heap/`                     |
| MySQL      | `storage/innobase/btr/`                        |
| MySQL      | `storage/innobase/log/`                        |
| MySQL      | `storage/innobase/buf/`                        |
| TiKV       | `components/raftstore/`                        |
| TiKV       | `components/engine_rocks/`                     |
| Cassandra  | `src/java/org/apache/cassandra/db/compaction/` |

These are representative source investigation targets, not verified paths from a checked-out release.

### **10.2 Investigating an LSM write**

Trace a write through the following responsibilities:

```plaintext
Public Put API
    → Write batch
        → Writer coordination
            → WAL append
                → WAL synchronization policy
                    → MemTable insertion
                        → Flush scheduling
```

Important questions include how sequence numbers are assigned, how concurrent writers are grouped, how errors propagate and when a write becomes visible.

### **10.3 Investigating a point read**

```plaintext
Public Get API
    → Read options and snapshot
        → MemTable lookup
            → Immutable MemTable lookup
                → Version/file selection
                    → Bloom filter
                        → Index block
                            → Block cache
                                → Data block
```

The goal is to connect API-level behavior to actual storage operations.

### **10.4 Investigating compaction**

```plaintext
Compaction scheduler
    → Compaction picker
        → Input file selection
            → Merge iterators
                → Version and tombstone processing
                    → Output table builder
                        → Manifest/version edit
                            → Obsolete file retirement
```

Pay particular attention to the lifetime of old file references. A file cannot be safely deleted while a reader still depends on it.

### **10.5 Investigating recovery**

A storage engine's startup path should establish:

1. Which manifest is authoritative.
2. Which persistent files are required.
3. Which WAL records remain uncovered.
4. Which records are valid.
5. Which sequence numbers are safe to allocate next.
6. Which orphaned files can eventually be reclaimed.

### **10.6 Investigation actually performed**

For the BankDDS implementation, I accessed the actual v0.7 archive, extracted its 28 files and executed its original regression suite.

The inherited `sharding.py` and `distributed_query.py` implementations were inspected in full to establish the actual partition-routing and relational-query interfaces.

No upstream LevelDB, RocksDB, Pebble or database-engine repository was checked out or compiled. The preceding source map is an investigation guide rather than evidence of a completed upstream source audit.

## **11. Build from scratch — BankDDS v0.8**

### **11.1 Actual implementation deliverable**

**BankDDS v0.8 — Persistent LSM Storage Engine**

Download complete BankDDS v0.8 package

Extended from the actual BankDDS v0.7 archive

Complete regression suite

# **108 / 108**

Actual regression duration

# **0.570 s**

Inherited tests passed

# **96**

New storage tests passed

# **12**

All 28 inherited files preserved byte-for-byte

Actual partition-map and query-engine integration

32-file archive integrity verified

### **11.2 Implementation scope**

| Capability                            | Status          |
| ------------------------------------- | --------------- |
| Persistent local WAL                  | Implemented     |
| CRC32 record checksums                | Implemented     |
| WAL replay                            | Implemented     |
| Incomplete trailing record handling   | Implemented     |
| Sequence numbers                      | Implemented     |
| Mutable MemTable                      | Implemented     |
| Immutable sorted files                | Implemented     |
| Sparse lookup indexes                 | Implemented     |
| Point lookup                          | Implemented     |
| Range scan                            | Implemented     |
| Tombstones                            | Implemented     |
| Manual flush                          | Implemented     |
| Full compaction                       | Implemented     |
| Durable manifest publication          | Implemented     |
| Covered-WAL retirement                | Implemented     |
| Partition-aware persistent storage    | Implemented     |
| Query table materialization           | Implemented     |
| Serialized-byte accounting            | Implemented     |
| Bloom filters                         | Proposed        |
| Background flush and compaction       | Proposed        |
| Multi-level compaction                | Proposed        |
| Historical MVCC snapshots             | Proposed        |
| Bounded-memory merge iterators        | Proposed        |
| Actual replicated durability          | Not implemented |
| Online persistent partition migration | Not implemented |

### **11.3 Package structure**

```plaintext
bankdds_v08/
├── All 28 inherited v0.7 files
├── storage.py
├── test_storage.py
├── README-v08.md
└── regression-v08.txt
```

The new storage module does not modify the inherited simulator, consistency, Raft, replication, transaction, sharding or distributed-query modules.

### **11.4 Implementation architecture**

This is a persistent partition-storage laboratory, not a networked storage cluster.

### **11.5 Actual WAL encoding implementation**

```python
import json
import struct
import zlib

def encode(x):
    return json.dumps(
        x,
        sort_keys=True,
        separators=(',', ':'),
        allow_nan=False
    ).encode()

def frame(x):
    b = encode(x)

    return struct.pack(
        '>II',
        len(b),
        zlib.crc32(b)
    ) + b
```

Every record contains an eight-byte header followed by the encoded payload.

The record body is:

```python
[sequence, key, value]
```

A `None` value represents a tombstone.

### **11.6 Actual WAL decoder**

The decoder validates record lengths and checksums.

```python
n, c = struct.unpack_from('>II', data, pos)

if not 0 < n <= 16 * 1024 * 1024:
    raise Corruption('length')

if pos + 8 + n > len(data):
    if tail:
        break

    raise Corruption('body')

b = data[pos + 8:pos + 8 + n]

if zlib.crc32(b) != c:
    raise Corruption('checksum')
```

Incomplete trailing records are tolerated during WAL recovery. SSTable parsing does not allow incomplete tails.

A maximum decoded record size of 16 MiB limits accepted record lengths. The current writer does not independently enforce that same bound before writing, which remains a validation issue for oversized records.

### **11.7 Actual write implementation**

```python
def put(self, key, value):
    self.guard()

    if type(key) is not str or not key:
        raise ValueError('key')

    if value is not None and type(value) is not int:
        raise ValueError('integer value')

    b = frame([self.seq + 1, key, value])

    self.failed = True

    with self.wal.open('ab') as f:
        f.write(b)
        f.flush()
        os.fsync(f.fileno())

    self.seq += 1
    self.mem[key] = (self.seq, value)

    self.metrics['wal_bytes'] += len(b)

    self.metrics['logical_bytes'] += len(
        encode([key, value])
    )

    self.failed = False
```

The important ordering is:

```plaintext
Encode record
    → Append WAL
        → Synchronize WAL
            → Publish in MemTable
                → Return
```

If a mutation raises an exception after the fail-stop flag is set, the instance rejects subsequent guarded operations until it is reopened.

The implementation assumes one sequential writer and no concurrent handles operating on the same directory.

### **11.8 Actual MemTable**

The MemTable is a Python dictionary:

```python
self.mem = {}
```

Its entries have the form:

```python
{
    "account-A": (101, 15000),
    "account-B": (102, None),
    "account-C": (103, 22000)
}
```

The dictionary retains the latest in-memory version of each key.

Unlike a production skip-list MemTable, it is not intrinsically ordered. The engine sorts its contents when producing an SSTable.

### **11.9 Actual SSTable format**

An SSTable consists of sorted framed records.

```plaintext
[Length][CRC][Sequence, A, Value]
[Length][CRC][Sequence, B, Value]
[Length][CRC][Sequence, C, Value]
...
```

File names are derived from a SHA-256 digest of the serialized contents.

```python
name = (
    'run-'
    + hashlib.sha256(b).hexdigest()
    + '.sst'
)
```

This provides deterministic content-derived names.

The current loader validates record CRCs and sorted-key uniqueness but does not independently compare the complete file's SHA-256 digest against its name.

### **11.10 Actual sparse index**

```python
def load(self, name):
    data = (self.path / name).read_bytes()

    rs, _ = records(data)

    keys = [r[1][1] for r in rs]

    if keys != sorted(set(keys)):
        raise Corruption('run order')

    return name, [
        (keys[i], rs[i][0])
        for i in range(0, len(keys), 16)
    ]
```

The sparse index stores one key and byte offset for every 16 records.

For 50 records, index entries are created for record positions 0, 16, 32 and 48.

The index is rebuilt when the SSTable is opened. This requires reading the entire file at startup and is not equivalent to a persisted production block index.

### **11.11 Actual point lookup**

The engine first checks the MemTable.

If the key is absent, it searches active runs in reverse publication order.

```python
if key in self.mem:
    return self.mem[key][1]

for name, index in reversed(self.runs):
    i = bisect_right(
        [k for k, _ in index],
        key
    ) - 1

    if i < 0:
        continue

    with (self.path / name).open('rb') as f:
        f.seek(index[i][1])

        # Examine up to 16 framed records.
```

Each candidate run requires at most 16 record examinations after the sparse-index search.

The implementation currently reconstructs the list of index keys for each lookup, so the total lookup cost is not purely logarithmic in index size.

A tombstone returns `None` immediately and hides older values.

### **11.12 Actual range scan**

```python
def scan(self, start=None, end=None):
    return [
        (k, v)
        for k, (_, v) in sorted(
            self.merged().items()
        )
        if v is not None
        and (start is None or k >= start)
        and (end is None or k < end)
    ]
```

Range semantics are half-open:

\\[ [start,end) \\]

The engine merges all active runs and the MemTable, then sorts the resulting latest-value map.

It does not yet perform efficient range pruning or streaming k-way merges.

### **11.13 Actual durable publication**

```python
def publish(p, data):
    tmp = p.with_suffix(p.suffix + '.tmp')

    with tmp.open('wb') as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())

    os.replace(tmp, p)

    syncdir(p.parent)
```

Directory synchronization:

```python
def syncdir(p):
    fd = os.open(
        p,
        os.O_RDONLY | os.O_DIRECTORY
    )

    try:
        os.fsync(fd)
    finally:
        os.close(fd)
```

This implementation targets POSIX systems.

It assumes the storage directory and relevant parent directories are themselves durably established. It does not claim to validate persistence through sudden power loss.

### **11.14 Actual flush and compaction publication**

The `_install()` method performs the following sequence:

```python
publish(self.path / name, b)

names = (
    [name]
    if replace
    else self.meta['runs'] + [name]
)

meta = {
    'seq': self.seq,
    'runs': names
}

publish(self.manifest, frame(meta))

self.meta = meta

self.runs = [
    self.load(n)
    for n in names
]

publish(self.wal, b'')

self.mem.clear()
```

A flush appends a new active run.

Full compaction replaces the active run list with one merged run.

The manifest is published before the WAL is retired.

### **11.15 Actual compaction**

```python
def compact(self):
    rows = self.merged()

    self._install(
        {
            k: r
            for k, r in rows.items()
            if r[1] is not None
        },
        True
    )
```

Because the compaction covers all active runs and the MemTable, obsolete versions and tombstones can be removed from the newly active run under the engine's latest-value-only semantics.

Obsolete physical files are deliberately retained.

Consequently:

- Active read amplification can improve.
- Active logical state becomes smaller.
- Physical disk usage is not necessarily reclaimed.

This distinction is important. The implementation does not yet contain a safe obsolete-file garbage collector.

### **11.16 Actual recovery**

At startup, the engine loads the manifest and reconstructs active SSTable indexes.

It then reads the WAL.

```python
for _, (seq, key, value) in rs:
    if seq <= last:
        raise Corruption('wal order')

    last = seq

    if seq > self.meta['seq']:
        if seq != self.seq + 1:
            raise Corruption('wal gap')

        self.mem[key] = (seq, value)

        self.seq = seq
```

Records already covered by the manifest are skipped.

Uncovered records must form a contiguous sequence after the manifest watermark.

An incomplete trailing record is removed by republishing the valid WAL prefix.

### **11.17 Partition-aware persistent storage**

The new `PartitionStorage` adapter directly reuses the inherited `PartitionMap`.

Each shard receives its own LSM directory.

```python
self.stores = {
    s: LSM(
        p / hashlib.sha256(
            s.encode()
        ).hexdigest()
    )
    for s in mapping.shards
}
```

The adapter persists a placement identity containing:

```plaintext
Placement epoch
Shard membership
Bucket count
Bucket ownership map
```

Reopening the storage with a different placement identity is rejected.

### **11.18 Actual routed writes**

```python
def put(self, route, value):
    self.check()

    self.mapping.validate(route)

    self.stores[route.shard].put(
        route.key,
        value
    )
```

The inherited route validation checks that the key, owner and epoch match the current partition map.

A changed epoch invalidates the adapter.

This is a conservative placement guard, not a distributed fencing protocol. It does not prevent independent processes from using obsolete metadata unless an external authority enforces that constraint.

### **11.19 Actual query-engine integration**

```python
def table(self):
    self.check()

    rows = []

    for s, store in self.stores.items():
        for k, v in store.scan():
            if self.mapping.route(k).shard != s:
                raise StaleRoute('physical owner')

            rows.append({
                'key': k,
                'value': v
            })

    return Table(
        self.mapping,
        ('key', 'value'),
        'key',
        rows
    )
```

This materializes persistent storage into the actual inherited v0.7 `Table` representation.

The existing distributed query engine can then perform pruning, joins and aggregation over that table.

The integration does not yet push relational predicates directly into SSTable scans or establish a common distributed snapshot.

### **11.20 Complexity analysis**

| Operation                  | Educational implementation                             |
| -------------------------- | ------------------------------------------------------ |
| MemTable update            | Expected \\(O(1)\\), excluding serialization and fsync |
| Flush                      | \\(O(M\log M)\\) sorting plus sequential output        |
| SSTable index construction | \\(O(N)\\) full-file parsing                           |
| Point lookup               | Index search plus up to 16 records per candidate run   |
| Range scan                 | Full active-data merge and sort                        |
| Full compaction            | Full active-data read, merge, sort and rewrite         |
| Recovery                   | Active SSTable reads plus WAL replay                   |
| Partition routing          | Inherited hash-bucket routing                          |

The implementation deliberately favors inspectable correctness over production efficiency.

### **11.21 Actual storage amplification experiment**

I executed a controlled local workload using the new engine:

```plaintext
Logical writes:      100
Distinct keys:       20
Flush frequency:     Every 20 writes
Final compaction:    One full compaction
Final live records:  20
```

Actual recorded counters:

### **BankDDS v0.8 — Serialized-byte accounting**

0 B650 B1.3K B2K B2.6K BLogical writesWAL writesSSTable writesMerge reads

WAL + SSTable bytes written

# **4,255 B**

Measured accounting ratio

# **5.07×**

Logical serialized input

# **840 B**

Final live keys

# **20**

Actual counters from the Python implementation. These are not physical disk measurements.

The accounting ratio is:

\\[ WA\_{accounted}=\frac{1932+2323}{840}\approx5.0655 \\]

The counters exclude manifest writes, directory operations, filesystem metadata, recovery reads, sparse-index construction reads and storage-device amplification.

This experiment demonstrates the mechanism of amplification, not the performance of a production LSM engine.

### **11.22 Implementation files**

| File               | Purpose                                     |
| ------------------ | ------------------------------------------- |
| bankdds_v08.zip    | Complete implementation package             |
| storage.py         | Persistent LSM engine and partition adapter |
| test_storage.py    | New storage regression tests                |
| README-v08.md      | Assumptions and limitations                 |
| regression-v08.txt | Actual regression execution evidence        |

Run the package using Python 3.10 or later on a compatible POSIX system:

```bash
unzip bankdds_v08.zip -d bankdds_v08
cd bankdds_v08
python3 -m unittest -v
```

No third-party Python dependencies are required.

## **12. Storage performance engineering and observability**

### **12.1 The storage performance investigation stack**

```plaintext
Application latency
    → Transaction commit latency
        → Replication acknowledgment latency
            → WAL synchronization latency
                → MemTable pressure
                    → Flush backlog
                        → Compaction debt
                            → Filesystem and device latency
```

A slow database write may originate at any layer.

Increasing application concurrency can make performance worse when the underlying storage engine is already saturated.

### **12.2 Essential storage metrics**

| Metric                     | Diagnostic purpose              |
| -------------------------- | ------------------------------- |
| Logical write bytes/s      | Application write workload      |
| WAL bytes/s                | Logging overhead                |
| WAL sync latency           | Local durability bottleneck     |
| MemTable bytes             | Mutable storage pressure        |
| Immutable MemTable count   | Flush backlog                   |
| SSTable count per level    | Read and compaction pressure    |
| Pending compaction bytes   | Maintenance debt                |
| Compaction read bytes/s    | Background read demand          |
| Compaction write bytes/s   | Background write demand         |
| Block cache hit ratio      | Cache effectiveness             |
| Bloom filter useful count  | Avoided lookup work             |
| Tombstone density          | Obsolete record pressure        |
| Write stall duration       | Foreground throttling           |
| Live versus physical bytes | Space amplification             |
| Disk free bytes            | Capacity risk                   |
| Corruption errors          | Integrity failures              |
| Recovery duration          | Restart performance             |
| Replica durable lag        | Distributed durability exposure |

### **12.3 Illustrative storage dashboard**

### **LSM storage health**

Synthetic telemetry

Write amplification

# **9.2×**

Pending compaction

# **84 GB**

Block cache hit rate

# **96.4%**

WAL sync p99

# **4.8 ms**

**Compaction backlog**

0 GB25 GB50 GB75 GB100 GB09:0009:1509:3009:4510:0010:1510:30

**SSTable count by level**

085170255340L0L1L2L3L4

Rising backlog and L0 accumulation warrant investigation before foreground write stalls become severe.

### **12.4 Prometheus instrumentation**

Proposed metric names for a future BankDDS storage service:

```plaintext
dds_storage_logical_write_bytes_total
dds_storage_wal_write_bytes_total
dds_storage_sstable_write_bytes_total
dds_storage_compaction_read_bytes_total
dds_storage_compaction_write_bytes_total
dds_storage_pending_compaction_bytes
dds_storage_wal_sync_duration_seconds
dds_storage_write_stall_seconds_total
dds_storage_cache_hits_total
dds_storage_cache_misses_total
dds_storage_corruption_total
```

These are proposed production instrumentation definitions. BankDDS v0.8 currently exposes only local in-memory accounting counters.

### **12.5 PromQL — engine-level write amplification**

```promql
(
  sum(rate(dds_storage_wal_write_bytes_total[5m]))
  +
  sum(rate(dds_storage_sstable_write_bytes_total[5m]))
)
/
sum(rate(dds_storage_logical_write_bytes_total[5m]))
```

The numerator must not count compaction writes twice if they are already included in the SSTable write counter.

The ratio is undefined when no logical writes occur during the observation window.

### **12.6 PromQL — WAL synchronization latency**

```promql
histogram_quantile(
  0.99,
  sum by (le, shard) (
    rate(
      dds_storage_wal_sync_duration_seconds_bucket[5m]
    )
  )
)
```

High WAL sync latency can directly affect transaction acknowledgment latency.

### **12.7 PromQL — compaction backlog growth**

```promql
deriv(
  dds_storage_pending_compaction_bytes[30m]
)
```

A sustained positive slope indicates that pending work is accumulating.

Backlog size alone is insufficient: the expected recovery time and available bandwidth must also be considered.

### **12.8 PromQL — cache hit ratio**

```promql
sum(rate(dds_storage_cache_hits_total[5m]))
/
(
  sum(rate(dds_storage_cache_hits_total[5m]))
  +
  sum(rate(dds_storage_cache_misses_total[5m]))
)
```

Separate data-block, index-block and filter-block metrics where possible.

### **12.9 Operating-system diagnostics**

Representative Linux diagnostic commands:

```bash
iostat -xz 1
vmstat 1
pidstat -d 1
df -h
du -sh /path/to/database
```

| Evidence                   | Investigation                             |
| -------------------------- | ----------------------------------------- |
| High device latency        | Storage saturation or contention          |
| Increasing queue depth     | I/O demand exceeds service capacity       |
| High write bandwidth       | WAL, flush or compaction activity         |
| Increasing process RSS     | MemTable, cache or merge memory           |
| Low free space             | Compaction and recovery risk              |
| High CPU with moderate I/O | Compression, checksum or merge processing |

These commands were not executed against a native database workload in this lesson.

### **12.10 C# durable WAL example**

A minimal C# illustration of the durable append boundary:

```csharp
using System.Buffers.Binary;
using System.Text.Json;

public sealed class DurableJournal : IDisposable
{
    private readonly FileStream _stream;
    private readonly object _gate = new();
    private bool _failed;

    public DurableJournal(string path)
    {
        _stream = new FileStream(
            path,
            FileMode.Append,
            FileAccess.Write,
            FileShare.Read
        );
    }

    public void Append<T>(T record)
    {
        byte[] payload =
            JsonSerializer.SerializeToUtf8Bytes(record);

        if (payload.Length == 0 ||
            payload.Length > 16 * 1024 * 1024)
        {
            throw new ArgumentOutOfRangeException(
                nameof(record));
        }

        Span<byte> header = stackalloc byte[4];

        BinaryPrimitives.WriteInt32BigEndian(
            header,
            payload.Length
        );

        lock (_gate)
        {
            if (_failed)
                throw new InvalidOperationException(
                    "Journal requires recovery.");

            _failed = true;

            _stream.Write(header);
            _stream.Write(payload);
            _stream.Flush(flushToDisk: true);

            _failed = false;
        }
    }

    public void Dispose() => _stream.Dispose();
}
```

This example illustrates serialized writes, explicit durable flushing and fail-stop behavior.

It is not a complete WAL: it lacks checksums, recovery parsing, sequence validation, parent-directory durability and unknown-outcome reconciliation. Its format is not compatible with the Python implementation.

The C# example was not compiled or executed.

### **12.11 Group commit**

BankDDS currently synchronizes the WAL for every write.

Production engines can batch multiple records into one synchronization operation.

Suppose a WAL synchronization takes 0.8 ms.

For a strictly serial, one-sync-per-write workload:

\\[ Throughput\approx\frac{1}{0.0008}=1250 \\]

Approximately 1,250 writes per second before other costs.

With 32 writes per synchronization:

\\[ Throughput\approx\frac{32}{0.0008}=40000 \\]

This idealized model demonstrates the potential of group commit.

Real group commit introduces batch-formation latency, serialization costs, scheduling and additional correctness requirements.

### **12.12 Storage recovery time**

A simplified recovery model:

\\[ T\_{recovery}= T\_{metadata} +T\_{index\ loading} +T\_{WAL\ replay} +T\_{validation} \\]

For example:

| Recovery component    | Illustrative time |
| --------------------- | ----------------- |
| Manifest loading      | 0.2 s             |
| SSTable index loading | 12 s              |
| WAL replay            | 18 s              |
| Integrity validation  | 5 s               |
| Total                 | 35.2 s            |

The BankDDS implementation rebuilds sparse indexes by reading complete SSTables. As the dataset grows, startup cost will grow significantly.

Persisted indexes and lazy table opening are important future optimizations.

## **13. Practical implementation laboratories**

All laboratories below use the actual v0.8 interfaces. The regression suite exercised equivalent scenarios; the larger example snippets are provided for further local experimentation.

### **13.1 Laboratory A — Persistent key-value storage**

```python
from storage import LSM

db = LSM("./lab-storage")

db.put("account-A", 10000)
db.put("account-B", 20000)

print(db.get("account-A"))
print(db.scan())
```

Expected values:

```plaintext
10000
[('account-A', 10000), ('account-B', 20000)]
```

The WAL contains both writes, while the MemTable contains their current values.

### **13.2 Laboratory B — WAL recovery**

```python
db = LSM("./lab-storage")

assert db.get("account-A") == 10000
assert db.get("account-B") == 20000
```

Use only one active writer per directory. The example assumes the previous instance is no longer in use.

The reopened engine reconstructs unflushed state from the WAL.

### **13.3 Laboratory C — SSTable flush**

```python
db.flush()

print(db.meta)
print(db.wal.stat().st_size)
```

Expected behavior:

```plaintext
Manifest references an immutable SSTable.
WAL size becomes zero.
MemTable becomes empty.
```

Reopen the engine and verify that the values remain accessible.

### **13.4 Laboratory D — Sparse-index lookup**

```python
from storage import LSM

db = LSM("./lab-sparse")

for i in range(100):
    db.put(f"K{i:04d}", i)

db.flush()

print(db.runs[0][1])

assert db.get("K0064") == 64
assert db.get("K0099") == 99
assert db.get("K9999") is None
```

The sparse index contains entries at positions 0, 16, 32, 48, 64, 80 and 96.

The lookup selects the nearest preceding index entry and examines candidate records.

### **13.5 Laboratory E — Tombstone behavior**

```python
db = LSM("./lab-delete")

db.put("A", 100)
db.flush()

db.delete("A")
db.flush()

assert db.get("A") is None

db = LSM("./lab-delete")

assert db.get("A") is None
```

The older immutable value remains physically present but is hidden by the newer tombstone.

### **13.6 Laboratory F — Full compaction**

```python
db = LSM("./lab-compact")

db.put("A", 100)
db.put("B", 200)
db.flush()

db.put("A", 150)
db.delete("B")
db.put("C", 300)
db.flush()

before = db.scan()

db.compact()

after = db.scan()

assert before == after

print(after)
print(db.meta)
```

Expected result:

```python
[('A', 150), ('C', 300)]
```

Compaction preserves the latest logical state.

Old physical files remain on disk in this educational version.

### **13.7 Laboratory G — Range scans**

```python
db = LSM("./lab-range")

for i in range(100):
    db.put(f"K{i:03d}", i)

db.flush()

result = db.scan(
    start="K020",
    end="K030"
)

assert len(result) == 10
```

The end boundary is exclusive.

The current implementation reads and merges all active data before applying the range boundary.

### **13.8 Laboratory H — Incomplete WAL tail**

Use an isolated laboratory directory.

```python
db = LSM("./lab-tail")

db.put("A", 100)

with db.wal.open("ab") as f:
    f.write(b"abc")

recovered = LSM("./lab-tail")

assert recovered.get("A") == 100
```

The incomplete trailing header is discarded.

This tests synthetic incomplete-record recovery rather than an actual interrupted operating-system write.

### **13.9 Laboratory I — Corruption detection**

```python
from storage import LSM, Corruption

db = LSM("./lab-corruption")

db.put("A", 100)

payload = bytearray(
    db.wal.read_bytes()
)

payload[-1] ^= 1

db.wal.write_bytes(payload)

try:
    LSM("./lab-corruption")
except Corruption:
    print("Corruption detected")
```

The modified payload no longer matches its stored checksum.

Do not perform this experiment against authoritative data.

### **13.10 Laboratory J — Manifest watermark recovery**

This experiment models the state after manifest publication but before WAL retirement.

```python
db = LSM("./lab-watermark")

db.put("A", 100)

old_wal = db.wal.read_bytes()

db.flush()

db.wal.write_bytes(old_wal)

recovered = LSM("./lab-watermark")

assert recovered.get("A") == 100

recovered.put("A", 200)
```

The already-covered WAL record is skipped.

The next write receives a new sequence number.

### **13.11 Laboratory K — Independent reference-model verification**

The actual regression suite uses a deterministic randomized workload:

```python
rng = random.Random(52)

reference = {}

for i in range(200):
    key = str(rng.randrange(20))

    value = (
        rng.randrange(100)
        if i % 4
        else None
    )

    db.put(key, value)

    if value is None:
        reference.pop(key, None)
    else:
        reference[key] = value

    if i % 13 == 0:
        db.flush()

    if i % 31 == 0:
        db.compact()

    if i % 17 == 0:
        db = LSM(db.path)

    assert db.scan() == sorted(
        reference.items()
    )
```

The test compares the storage engine with an independent Python dictionary after every operation.

It exercises repeated updates, deletions, flushes, compactions and reopening.

This is stronger evidence than testing only one successful write and one successful read, although it is not exhaustive formal verification.

### **13.12 Laboratory L — Partitioned persistent storage**

```python
from sharding import PartitionMap
from storage import PartitionStorage

mapping = PartitionMap(
    ['A', 'B', 'C'],
    buckets=64
)

storage = PartitionStorage(
    "./bank-partitions",
    mapping
)

storage.put(
    mapping.route("ACCOUNT-001"),
    10000
)

storage.put(
    mapping.route("ACCOUNT-002"),
    20000
)

assert storage.get(
    mapping.route("ACCOUNT-001")
) == 10000
```

The actual inherited partition map determines which persistent directory receives each record.

### **13.13 Laboratory M — Distributed query integration**

```python
from distributed_query import Engine, Scan

table = storage.table()

query = Scan(
    table,
    columns=('key', 'value')
)

engine = Engine(mapping)

result = engine.aggregate(
    query,
    group='key',
    amount='value'
)

print(result)
```

Expected result:

```python
{
    'ACCOUNT-001': 10000,
    'ACCOUNT-002': 20000
}
```

The existing distributed query engine operates over materialized persistent records.

### **13.14 Actual regression results**

# **108 tests passed**

96 inherited + 12 new

test_replay

WAL recovery after reopening

PASS

test_tail

Incomplete trailing header recovery

PASS

test_crc

WAL payload corruption detection

PASS

test_flush

Persistent sorted files and sparse lookups

PASS

test_delete

Tombstone hides older versions after restart

PASS

test_compact

Full compaction preserves live records

PASS

test_range

Half-open range and newest-version semantics

PASS

test_old_wal

Manifest watermark skips covered records

PASS

test_reference

200-operation deterministic reference comparison

PASS

test_partition_query

Persistent partition routing and inherited aggregation

PASS

test_epoch

Actual inherited migration invalidates stale storage

PASS

test_sst_crc

SSTable payload corruption detection

PASS

Actual original baseline:

```plaintext
----------------------------------------------------------------------
Ran 96 tests in 0.359s

OK
```

Actual extended regression suite:

```plaintext
----------------------------------------------------------------------
Ran 108 tests in 0.570s

OK
```

### **13.15 Extended laboratory roadmap**

| Lab   | Experiment                                    | Status   |
| ----- | --------------------------------------------- | -------- |
| 01–12 | Storage regression cases                      | Executed |
| 13    | Serialized write amplification experiment     | Executed |
| 14    | Incomplete WAL payload recovery               | Proposed |
| 15    | Corrupted WAL header and length               | Proposed |
| 16    | Fault injection at every publication boundary | Proposed |
| 17    | Actual process termination during WAL append  | Proposed |
| 18    | Concurrent writer rejection                   | Proposed |
| 19    | Persisted sparse index                        | Proposed |
| 20    | Bloom filter false-positive measurement       | Proposed |
| 21    | Streaming merge iterator                      | Proposed |
| 22    | Snapshot-aware version retention              | Proposed |
| 23    | Leveled versus tiered compaction benchmark    | Proposed |
| 24    | RocksDB `db_bench` workload                   | Proposed |
| 25    | Cassandra compaction and repair               | Proposed |
| 26    | PostgreSQL vacuum versus LSM maintenance      | Proposed |
| 27    | SQL Server checkpoint I/O investigation       | Proposed |
| 28    | InnoDB redo and dirty-page pressure           | Proposed |
| 29    | Remote object-storage caching                 | Proposed |
| 30    | Persistent partition migration                | Proposed |
| 31    | Consensus-backed storage apply                | Proposed |
| 32    | Backup and independent restore validation     | Proposed |
| 33    | End-of-day financial storage capacity         | Proposed |

## **14. Enterprise banking storage architecture**

### **14.1 Banking data classification**

A banking platform contains workloads with fundamentally different storage requirements.

| Data domain          | Primary requirement                       | Candidate storage design                        |
| -------------------- | ----------------------------------------- | ----------------------------------------------- |
| Account balances     | Transactional correctness and low latency | Transactional relational or distributed SQL     |
| Ledger entries       | Durable, auditable journal                | Transactional append-oriented storage           |
| Payment events       | High-volume ordered ingestion             | Log or LSM-oriented platform                    |
| Fraud features       | Fast key-based retrieval                  | Distributed KV and cache                        |
| Customer master data | Consistency and governed access           | Relational or distributed transactional storage |
| Regulatory archives  | Retention and immutability                | Governed object storage                         |
| Analytical history   | Large scans and aggregation               | Columnar analytical storage                     |

Storage architecture should follow domain semantics rather than standardizing every workload on one engine.

### **14.2 Reference architecture**

This is a proposed production architecture. BankDDS v0.8 implements only a small local storage component of it.

### **14.3 Ledger durability versus balance durability**

Suppose an account has a balance of SGD 1,000 and a payment reduces it by SGD 100.

Persisting:

```plaintext
Account-A = 900
```

is not sufficient to establish a correct financial transaction history.

The authoritative record must identify the payment, journal entries, currency, transaction outcome and applicable accounting scope.

A durable balance is a durable value. It is not automatically a durable ledger.

### **14.4 Atomic posting**

A transfer requires at least two accounting effects:

```plaintext
Debit account A:  -100
Credit account B: +100
```

If the first write is synchronized and the process fails before the second, a storage engine offering only individual `put()` operations can expose a partial transfer.

The correct solution requires an atomic transaction protocol, not merely faster WAL synchronization.

BankDDS v0.8 does not integrate its persistent LSM writes with the inherited SQLite-backed two-phase commit coordinator. Its account-key examples are storage demonstrations, not a replacement for the inherited financial transaction implementation.

### **14.5 Storage capacity case study**

Consider an illustrative payment platform:

| Parameter                   | Value     |
| --------------------------- | --------- |
| Average payment rate        | 5,000/s   |
| Logical storage per payment | 800 bytes |
| Replication factor          | 3         |
| Local space amplification   | 1.4×      |
| Retention                   | 30 days   |

Logical ingestion:

\\[ 5000\times800=4MB/s \\]

Daily logical volume:

\\[ 4\times86400=345.6GB \\]

Thirty-day logical volume:

\\[ 345.6\times30=10.368TB \\]

Replicated storage requirement:

\\[ 10.368\times3\times1.4=43.5456TB \\]

With a policy of keeping utilization below 75%:

\\[ ProvisionedCapacity=\frac{43.5456}{0.75} =58.0608TB \\]

### **Modeled banking storage capacity**

0 TB20 TB40 TB60 TB80 TBLogicalReplicatedAmplifiedProvisioned

Decimal units. Assumes no compression or retention expiry during the modeled period. Backup and additional migration capacity are excluded.

### **14.6 End-of-day compaction pressure**

Suppose normal logical ingestion is 80 MB/s and an end-of-day process adds 40 MB/s.

With total engine write amplification of 7:

\\[ B\_{normal}=80\times7=560MB/s \\]

\\[ B\_{EOD}=120\times7=840MB/s \\]

If available write bandwidth is 700 MB/s, the end-of-day workload creates a modeled shortfall of 140 MB/s.

Over two hours:

\\[ 140\times7200=1008GB \\]

Approximately 1 TB of unserved write work could accumulate if the engine did not throttle or change its execution behavior.

A banking maintenance policy should consider both foreground demand and compaction recovery capacity before admitting large batch workloads.

### **14.7 Financial data retention**

Tombstone garbage collection, storage compaction and regulatory retention are different concerns.

Compaction may remove obsolete physical representations of a record without changing its current logical value.

Regulatory retention may require preserving historical transactions, audit evidence and original journal entries.

An authoritative financial event must not disappear merely because a storage-engine compaction policy treats a newer value as sufficient.

### **14.8 Backup and recovery**

A financial storage backup should preserve:

| Evidence                         | Purpose                              |
| -------------------------------- | ------------------------------------ |
| Consistent snapshot boundary     | Establish the recovered point        |
| Active file inventory            | Identify required persistent data    |
| WAL or transaction-log coverage  | Recover subsequent committed changes |
| Checksums and integrity evidence | Detect corruption                    |
| Payment identifiers              | Establish completeness               |
| Journal-entry identities         | Verify financial posting             |
| Currency and amount              | Verify accounting correctness        |
| Settlement evidence              | Compare external obligations         |

A successful filesystem restore is only the beginning of financial recovery validation.

### **14.9 Persistent partition migration**

A production migration might follow this sequence:

\#chatgpt-mermaid-\_r_6mh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6mh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6mh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6mh\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6mh\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6mh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6mh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6mh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6mh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6mh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6mh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6mh\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6mh\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6mh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6mh\_ p{margin:0;}#chatgpt-mermaid-\_r_6mh\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6mh\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6mh\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6mh\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6mh\_ .label text,#chatgpt-mermaid-\_r_6mh\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6mh\_ .node rect,#chatgpt-mermaid-\_r_6mh\_ .node circle,#chatgpt-mermaid-\_r_6mh\_ .node ellipse,#chatgpt-mermaid-\_r_6mh\_ .node polygon,#chatgpt-mermaid-\_r_6mh\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6mh\_ .rough-node .label text,#chatgpt-mermaid-\_r_6mh\_ .node .label text,#chatgpt-mermaid-\_r_6mh\_ .image-shape .label,#chatgpt-mermaid-\_r_6mh\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6mh\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6mh\_ .rough-node .label,#chatgpt-mermaid-\_r_6mh\_ .node .label,#chatgpt-mermaid-\_r_6mh\_ .image-shape .label,#chatgpt-mermaid-\_r_6mh\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6mh\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6mh\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6mh\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6mh\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6mh\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6mh\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6mh\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6mh\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6mh\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6mh\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6mh\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6mh\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6mh\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6mh\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6mh\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6mh\_ .icon-shape,#chatgpt-mermaid-\_r_6mh\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6mh\_ .icon-shape p,#chatgpt-mermaid-\_r_6mh\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6mh\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6mh\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6mh\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6mh\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6mh\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6mh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6mh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6mh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6mh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6mh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6mh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6mh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mh\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6mh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6mh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6mh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6mh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6mh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mh\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6mh\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6mh\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6mh\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6mh\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6mh\_ .node rect,#chatgpt-mermaid-\_r_6mh\_ .node circle,#chatgpt-mermaid-\_r_6mh\_ .node ellipse,#chatgpt-mermaid-\_r_6mh\_ .node polygon,#chatgpt-mermaid-\_r_6mh\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6mh\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6mh\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6mh\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6mh\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6mh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Allocate target storageCapture consistent sourcesnapshotCopy immutable files orlogical recordsReplay subsequent changesVerify target integrityFence old write authorityApply final committedboundaryPublish new ownershipepochEnable target writesReconcile and retire oldstorage

BankDDS v0.8 does not execute this workflow.

It detects placement changes and rejects the obsolete storage adapter. Implementing durable migration is future work.

## **15. Production readiness and engineering decisions**

### **15.1 Storage architecture decision matrix**

| Observed condition         | Preferred engineering investigation      |
| -------------------------- | ---------------------------------------- |
| High random-write workload | LSM architecture, group commit           |
| Read-heavy point lookups   | B-tree or optimized LSM filters/cache    |
| Excessive L0 files         | Flush and compaction balance             |
| High write amplification   | Compaction strategy and overlap          |
| High read amplification    | Bloom filters, indexes, run count        |
| High space amplification   | Version retention and garbage collection |
| Frequent WAL stalls        | Storage latency and group commit         |
| Excessive restart time     | WAL size and index reconstruction        |
| Large immutable datasets   | Object-storage-backed architecture       |
| Expensive replica capacity | Evaluate erasure coding                  |
| Cross-zone latency         | Placement and acknowledgment policy      |
| Persistent partition skew  | Rebalancing and partition design         |
| Financial inconsistency    | Transaction semantics and reconciliation |

### **15.2 Runbook — compaction backlog**

\#chatgpt-mermaid-\_r_6mi\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6mi\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6mi\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6mi\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6mi\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6mi\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6mi\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6mi\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6mi\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6mi\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6mi\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6mi\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6mi\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6mi\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6mi\_ p{margin:0;}#chatgpt-mermaid-\_r_6mi\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6mi\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6mi\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6mi\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6mi\_ .label text,#chatgpt-mermaid-\_r_6mi\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6mi\_ .node rect,#chatgpt-mermaid-\_r_6mi\_ .node circle,#chatgpt-mermaid-\_r_6mi\_ .node ellipse,#chatgpt-mermaid-\_r_6mi\_ .node polygon,#chatgpt-mermaid-\_r_6mi\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6mi\_ .rough-node .label text,#chatgpt-mermaid-\_r_6mi\_ .node .label text,#chatgpt-mermaid-\_r_6mi\_ .image-shape .label,#chatgpt-mermaid-\_r_6mi\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6mi\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6mi\_ .rough-node .label,#chatgpt-mermaid-\_r_6mi\_ .node .label,#chatgpt-mermaid-\_r_6mi\_ .image-shape .label,#chatgpt-mermaid-\_r_6mi\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6mi\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6mi\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6mi\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6mi\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6mi\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6mi\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6mi\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6mi\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6mi\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6mi\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6mi\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6mi\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6mi\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6mi\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6mi\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6mi\_ .icon-shape,#chatgpt-mermaid-\_r_6mi\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6mi\_ .icon-shape p,#chatgpt-mermaid-\_r_6mi\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6mi\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6mi\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6mi\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6mi\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6mi\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6mi\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6mi\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6mi\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6mi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mi\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6mi\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6mi\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6mi\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mi\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6mi\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6mi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mi\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6mi\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6mi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mi\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6mi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mi\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6mi\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6mi\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6mi\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6mi\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6mi\_ .node rect,#chatgpt-mermaid-\_r_6mi\_ .node circle,#chatgpt-mermaid-\_r_6mi\_ .node ellipse,#chatgpt-mermaid-\_r_6mi\_ .node polygon,#chatgpt-mermaid-\_r_6mi\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6mi\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6mi\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6mi\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6mi\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6mi\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Compaction backlogincreasingMeasure ingestion andcompaction ratesInspect L0 and immutableMemTablesInspect CPU, storage andfree spaceDominant constraintThrottle or isolate competingI/OInvestigate compression andmerge costRestore safe capacityheadroomInspect snapshots andobsolete versionsVerify backlog declinesValidate foreground latencyand correctnessBandwidthCPUSpaceRetention

Avoid immediately forcing a full compaction. Doing so may consume additional storage bandwidth and temporary space while worsening the original incident.

### **15.3 Runbook — storage write stalls**

| Step | Action                                             |
| ---- | -------------------------------------------------- |
| 1    | Identify the affected storage partitions           |
| 2    | Inspect WAL synchronization latency                |
| 3    | Inspect mutable and immutable MemTable counts      |
| 4    | Inspect L0 file count and pending compaction       |
| 5    | Determine CPU, I/O or capacity bottleneck          |
| 6    | Throttle noncritical ingestion and batch workloads |
| 7    | Preserve transaction durability guarantees         |
| 8    | Verify compaction recovery                         |
| 9    | Gradually restore normal admission rates           |
| 10   | Reconcile unknown transaction outcomes             |

Disabling durable WAL synchronization during a financial storage incident changes the durability contract and should not be treated as an ordinary performance adjustment.

### **15.4 Runbook — detected corruption**

When storage corruption is detected, prevent unsafe writes and preserve the affected files, logs and metadata for investigation.

Establish whether the problem affects one replica, multiple replicas or a shared software/storage component. Recover from independently verified replicas or backups using the appropriate authority and transaction boundaries.

Validate recovered financial records before restoring service.

Silently ignoring corrupted records can convert a detectable integrity failure into undetected financial data loss.

### **15.5 Runbook — insufficient compaction space**

A compaction operation may need to retain its input files until its output files are durable and published.

For example:

```plaintext
Active input files:      500 GB
Estimated output files:  400 GB
Available free space:    200 GB
```

The operation cannot safely assume that reclaiming the old files will provide the space required to create the new files.

Investigate capacity expansion, smaller compaction ranges, workload throttling and safe retirement of independently verified obsolete files.

Never manually delete active SSTables merely to release disk space.

### **15.6 Architecture decision records**

The following proposed ADRs extend the Lesson 51 decision register.

| ADR         | Decision                                                     |
| ----------- | ------------------------------------------------------------ |
| ADR-DDS-051 | Separate local storage durability from distributed consensus |
| ADR-DDS-052 | Use checksummed WAL records for local recovery               |
| ADR-DDS-053 | Synchronize WAL before publishing mutable state              |
| ADR-DDS-054 | Use immutable sorted files for persistent records            |
| ADR-DDS-055 | Publish manifest before retiring covered WAL                 |
| ADR-DDS-056 | Preserve latest-value semantics using sequence numbers       |
| ADR-DDS-057 | Use tombstones to suppress older immutable values            |
| ADR-DDS-058 | Reject obsolete persistent partition placement               |
| ADR-DDS-059 | Separate serialized-byte accounting from physical I/O        |
| ADR-DDS-060 | Require transaction-aware storage before financial posting   |

#### **ADR-DDS-055 — Durable manifest publication**

**Context:** The engine must transition from WAL-backed mutable state to immutable persistent state without losing acknowledged records.

**Decision:** Synchronize the new SSTable, publish and synchronize the manifest, and only then retire covered WAL records.

**Alternatives:** Retire WAL before publishing the manifest; rely exclusively on directory scanning; use an append-only manifest with version edits.

**Consequences:** The educational engine has an explicit recovery watermark and can safely skip already-covered WAL records under its stated assumptions.

**Limitations:** Complete power-loss behavior, filesystem fault injection, manifest corruption recovery and concurrent publication have not been validated.

#### **ADR-DDS-058 — Persistent partition placement**

**Context:** The inherited BankDDS partition map can change ownership, but the new persistent engine does not yet implement crash-safe partition migration.

**Decision:** Bind persistent storage to the current placement identity and reject incompatible placement on reopening or epoch changes during use.

**Consequences:** The engine avoids automatically serving records under a known obsolete placement.

**Trade-off:** Ownership changes require a future migration mechanism. This design is deliberately conservative and does not provide distributed write fencing.

### **15.7 Risk register**

| Risk ID     | Risk                             | Severity | Required control                   |
| ----------- | -------------------------------- | -------- | ---------------------------------- |
| DDS-R052-01 | Acknowledged write lost          | Critical | Durable WAL and failure testing    |
| DDS-R052-02 | Manifest references missing file | Critical | Ordered durable publication        |
| DDS-R052-03 | Corrupted WAL silently accepted  | Critical | Strong framing and validation      |
| DDS-R052-04 | Deleted data resurrected         | Critical | Safe tombstone retention           |
| DDS-R052-05 | Concurrent writers corrupt state | Critical | Exclusive storage ownership        |
| DDS-R052-06 | Obsolete owner accepts writes    | Critical | Distributed fencing                |
| DDS-R052-07 | Partial financial transfer       | Critical | Atomic transaction integration     |
| DDS-R052-08 | Compaction exhausts disk         | High     | Capacity admission                 |
| DDS-R052-09 | Compaction debt causes stalls    | High     | Backpressure and scheduling        |
| DDS-R052-10 | Recovery exceeds RTO             | High     | Bounded recovery workload          |
| DDS-R052-11 | Obsolete files accumulate        | High     | Reference-aware garbage collection |
| DDS-R052-12 | Snapshot loses required versions | Critical | MVCC-aware retention               |
| DDS-R052-13 | Correlated replica failure       | Critical | Failure-domain-aware placement     |
| DDS-R052-14 | Corrupt backup restored          | Critical | Independent integrity verification |
| DDS-R052-15 | Financial retention violated     | Critical | Governed archival policy           |

### **15.8 Technical debt register**

Continuing the Lesson 51 technical debt numbering:

| ID        | Outstanding capability                       | Priority |
| --------- | -------------------------------------------- | -------- |
| DDS-TD124 | Exclusive process-level storage lock         | Critical |
| DDS-TD125 | Comprehensive WAL header integrity           | Critical |
| DDS-TD126 | Consistent writer and reader size validation | Critical |
| DDS-TD127 | Strict manifest and record schema validation | Critical |
| DDS-TD128 | SSTable content-digest verification          | High     |
| DDS-TD129 | Durable parent-directory initialization      | High     |
| DDS-TD130 | Actual crash-boundary fault injection        | Critical |
| DDS-TD131 | Manifest recovery and redundancy             | Critical |
| DDS-TD132 | Persisted sparse/block indexes               | High     |
| DDS-TD133 | Bloom filter implementation                  | High     |
| DDS-TD134 | Block and table caches                       | High     |
| DDS-TD135 | Streaming merge iterators                    | High     |
| DDS-TD136 | Bounded-memory range scans                   | High     |
| DDS-TD137 | Automatic MemTable rotation                  | High     |
| DDS-TD138 | Background flush scheduling                  | High     |
| DDS-TD139 | Multi-level compaction                       | High     |
| DDS-TD140 | Compaction admission and backpressure        | Critical |
| DDS-TD141 | Safe obsolete-file garbage collection        | High     |
| DDS-TD142 | Historical MVCC snapshot reads               | Critical |
| DDS-TD143 | Snapshot-aware tombstone retention           | Critical |
| DDS-TD144 | Atomic multi-key write batches               | Critical |
| DDS-TD145 | Transaction coordinator integration          | Critical |
| DDS-TD146 | Consensus-backed durable state application   | Critical |
| DDS-TD147 | Crash-safe persistent partition migration    | Critical |
| DDS-TD148 | Distributed write fencing                    | Critical |
| DDS-TD149 | Storage-native query predicate pushdown      | High     |
| DDS-TD150 | Persistent storage backup and restore        | Critical |
| DDS-TD151 | Remote storage adapters and caching          | Medium   |
| DDS-TD152 | Production telemetry and I/O accounting      | High     |
| DDS-TD153 | Native storage-engine benchmarks             | High     |

These additions do not resolve the outstanding technical debt from previous BankDDS versions.

### **15.9 Production readiness checklist**

### **Storage production readiness**

0/20

Exclusive storage writer ownership

Validate WAL framing and checksums

Verify acknowledged-write recovery

Test interrupted manifest publication

Validate persistent file integrity

Test actual process and power-loss scenarios

Enforce bounded memory usage

Implement background flush and compaction

Maintain safe free-space headroom

Implement obsolete-file garbage collection

Protect historical snapshots

Prevent tombstone resurrection

Implement atomic multi-key transactions

Enforce distributed write authority

Verify replicated durability

Test persistent partition migration

Validate backup and restore

Monitor storage amplification

Monitor compaction debt and write stalls

Verify independent financial reconciliation

Copy checklist

## **16. References, summary and next milestone**

### **16.1 Foundational research**

| Research paper                                                                                   | Contribution                          |
| ------------------------------------------------------------------------------------------------ | ------------------------------------- |
| The Log-Structured Merge-Tree (LSM-Tree), 1996                                                   | Foundational LSM architecture         |
| Space/Time Trade-offs in Hash Coding with Allowable Errors, 1970                                 | Bloom filters                         |
| The Design and Implementation of a Log-Structured File System, 1992                              | Log-structured storage                |
| Bigtable: A Distributed Storage System for Structured Data, 2006                                 | Distributed sorted storage            |
| Dynamo: Amazon's Highly Available Key-value Store, 2007                                          | Distributed placement and replication |
| The Design and Implementation of Modern Column-Oriented Database Systems, 2013                   | Analytical storage architecture       |
| WiscKey: Separating Keys from Values in SSD-conscious Storage, 2016                              | Reducing LSM write amplification      |
| Monkey: Optimal Navigable Key-Value Store, 2017                                                  | LSM filter and read-cost optimization |
| Amazon Aurora: Design Considerations for High Throughput Cloud-Native Relational Databases, 2017 | Disaggregated relational storage      |
| Dostoevsky: Better Space-Time Trade-Offs for LSM-Tree Based Key-Value Stores, 2018               | Flexible compaction trade-offs        |

### **16.2 Official documentation and repositories**

| Technology    | Reference                                                                                                                                                                      |
| ------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| LevelDB       | [Source repository](https://github.com/google/leveldb?utm_source=chatgpt.com)                                                                                                  |
| RocksDB       | [Official wiki](https://github.com/facebook/rocksdb/wiki?utm_source=chatgpt.com)                                                                                               |
| RocksDB       | [Compaction documentation](https://github.com/facebook/rocksdb/wiki/Compaction?utm_source=chatgpt.com)                                                                         |
| Pebble        | [Source repository](https://github.com/cockroachdb/pebble?utm_source=chatgpt.com)                                                                                              |
| SQL Server    | [Transaction log architecture](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-log-architecture-and-management-guide?utm_source=chatgpt.com) |
| PostgreSQL    | [Physical storage](https://www.postgresql.org/docs/current/storage.html?utm_source=chatgpt.com)                                                                                |
| PostgreSQL    | [WAL reliability](https://www.postgresql.org/docs/current/wal-reliability.html?utm_source=chatgpt.com)                                                                         |
| MySQL         | [InnoDB storage engine](https://dev.mysql.com/doc/refman/8.4/en/innodb-storage-engine.html?utm_source=chatgpt.com)                                                             |
| Cassandra     | [Official documentation](https://cassandra.apache.org/doc/latest/?utm_source=chatgpt.com)                                                                                      |
| HBase         | [Reference guide](https://hbase.apache.org/book.html?utm_source=chatgpt.com)                                                                                                   |
| Bigtable      | [Storage overview](https://cloud.google.com/bigtable/docs/overview?utm_source=chatgpt.com)                                                                                     |
| TiKV          | [Official documentation](https://tikv.org/docs/?utm_source=chatgpt.com)                                                                                                        |
| CockroachDB   | [Storage layer](https://www.cockroachlabs.com/docs/stable/architecture/storage-layer?utm_source=chatgpt.com)                                                                   |
| FoundationDB  | [Official documentation](https://apple.github.io/foundationdb/?utm_source=chatgpt.com)                                                                                         |
| Ceph          | [Architecture](https://docs.ceph.com/en/latest/architecture/?utm_source=chatgpt.com)                                                                                           |
| Azure Storage | [Storage documentation](https://learn.microsoft.com/en-us/azure/storage/?utm_source=chatgpt.com)                                                                               |
| Amazon S3     | [Official documentation](https://docs.aws.amazon.com/s3/?utm_source=chatgpt.com)                                                                                               |
| Amazon Aurora | [Official documentation](https://docs.aws.amazon.com/AmazonRDS/latest/AuroraUserGuide/?utm_source=chatgpt.com)                                                                 |

These are reference entry points. Their current contents and version-specific details were not live-verified during this lesson.

### **16.3 Actual implementation verification**

| Verification                                 | Result                |
| -------------------------------------------- | --------------------- |
| Actual BankDDS v0.7 archive accessed         | Successful            |
| Inherited partition and query code inspected | Yes                   |
| Original regression suite                    | 96 passed             |
| Original regression duration                 | 0.359 seconds         |
| Inherited files preserved                    | 28 of 28              |
| New implementation module                    | `storage.py`          |
| New regression tests                         | 12 passed             |
| Complete regression suite                    | 108 passed            |
| Complete regression duration                 | 0.570 seconds         |
| Independent randomized reference test        | 200 operations passed |
| WAL and SSTable corruption tests             | Passed                |
| Persistent partition integration             | Passed                |
| Inherited query integration                  | Passed                |
| Serialized amplification experiment          | Executed              |
| Final ZIP archive                            | 32 files              |
| ZIP integrity                                | Verified              |

### **16.4 Implementation limitations and decisions**

The principal design decision was to implement a small persistent LSM engine with real filesystem operations, while preserving the existing BankDDS modules unchanged.

The following limitations must remain explicit:

- **Concurrency:** One sequential writer per directory is assumed. No process-level exclusive lock is implemented.
- **Durability:** Actual `fsync`, atomic replacement and directory synchronization are used, but sudden power-loss durability was not tested. Parent-directory initialization durability is incomplete.
- **Recovery:** Reopening and synthetic damaged-file scenarios were tested. Actual process termination at every publication boundary was not tested.
- **Integrity:** CRC32 protects payloads, but not all header fields. A damaged length can resemble an incomplete WAL tail. Comprehensive schema validation and file-digest verification remain incomplete.
- **Compaction:** Only manual full compaction is implemented. Obsolete files are retained rather than physically garbage-collected.
- **Performance:** Range scans and compaction materialize complete active datasets. Sparse indexes are rebuilt from files at startup.
- **MVCC:** Sequence numbers support latest-value ordering, not historical snapshot reads.
- **Distribution:** Shard directories reside on one local filesystem. No network replication, distributed snapshots or consensus-backed durability is provided.
- **Financial correctness:** Persistent writes are not integrated with the inherited transaction coordinator. Atomic financial posting is not guaranteed by the new storage module.
- **Query integration:** Persistent records are materialized into inherited query tables rather than accessed through storage-native query operators.
- **Validation scope:** No native database, cloud, Docker, Kubernetes or upstream storage-engine benchmark was executed. C# examples were not compiled.

All 108 regression tests passed, but that evidence does not establish production readiness.

### **16.5 Essential engineering principles**

| Principle                                          | Engineering implication                                     |
| -------------------------------------------------- | ----------------------------------------------------------- |
| WAL before acknowledgment                          | Define and enforce the durability boundary                  |
| Immutable sorted files                             | Convert random logical writes into sorted persistent runs   |
| Compaction is deferred write work                  | Budget maintenance bandwidth continuously                   |
| Amplification has several layers                   | Distinguish engine, filesystem, replica and device costs    |
| Filters do not prove membership                    | Verify candidate records exactly                            |
| Tombstones carry correctness information           | Retain them until obsolete values cannot reappear           |
| Atomic replacement is not enough                   | Synchronize files and metadata appropriately                |
| Recovery requires authoritative metadata           | Never infer active state solely from arbitrary files        |
| Local durability is not distributed durability     | Replication and failure domains require separate guarantees |
| Storage correctness is not transaction correctness | Financial posting needs atomicity and reconciliation        |

### **16.6 BankDDS implementation evolution**

0306090120v0.1v0.2v0.3v0.4v0.5v0.6v0.7v0.8

| Version | Implemented capability                      |
| ------- | ------------------------------------------- |
| v0.1    | Deterministic distributed communication     |
| v0.2    | Consistency models and history checking     |
| v0.3    | Educational Raft consensus                  |
| v0.4    | Committed-state replication                 |
| v0.5    | Persistent transaction coordination         |
| v0.6    | Partition placement and controlled movement |
| v0.7    | Distributed query planning and execution    |
| v0.8    | Persistent LSM storage                      |
| v0.9    | Distributed indexing — next                 |

### **16.7 Master curriculum progress**

# **50%**

52 covered · 52 remaining

Phase 01 — Database Performance Engineering

20/20

Phase 02 — Advanced Database Internals Engineering

12/12

Phase 03 — Database Reliability Engineering

12/12

Phase 04 — Distributed Data Systems & Architecture

8/14

Phase 05 — Application & System Performance Engineering

0/16

Phase 06 — Cloud Data Platform Engineering

0/10

Phase 07 — Financial & Banking Data Engineering

0/12

Phase 08 — Advanced Performance Engineering Masterclass

0/8

Curriculum coverage, not independently assessed mastery.

### **16.8 Phase 04 roadmap**

| Lesson | Topic                                | BankDDS | Status   |
| ------ | ------------------------------------ | ------- | -------- |
| 45     | Distributed Systems Fundamentals     | v0.1    | Complete |
| 46     | Distributed Consistency Models       | v0.2    | Complete |
| 47     | Consensus Algorithms                 | v0.3    | Complete |
| 48     | Distributed Replication Architecture | v0.4    | Complete |
| 49     | Distributed Transactions             | v0.5    | Complete |
| 50     | Advanced Partitioning & Sharding     | v0.6    | Complete |
| 51     | Distributed Query Optimizer          | v0.7    | Complete |
| 52     | Distributed Storage Engine Internals | v0.8    | Complete |
| 53     | Distributed Indexing Architecture    | v0.9    | Next     |
| 54     | Event Sourcing & CQRS                | v0.10   | Pending  |
| 55     | Change Data Capture Engineering      | v0.11   | Pending  |
| 56     | Distributed Caching Architecture     | v0.12   | Pending  |
| 57     | Distributed Messaging Architecture   | v0.13   | Pending  |
| 58     | Distributed Data Platform Capstone   | v1.0    | Pending  |

# **Next lesson — Lesson 53: Distributed Indexing Architecture**

Lesson 52 established persistent partition storage. Lesson 53 will investigate how a distributed database efficiently finds records when the query predicate does not contain the primary distribution key.

The central problem is maintaining index correctness when indexed records, primary storage and secondary indexes may reside on different machines.

## **Complete Lesson 53 prompt**

Start Lesson 53 — Distributed Indexing Architecture.

Continue Phase 04 — Distributed Data Systems & Architecture of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Include distributed index architecture, primary indexes, secondary indexes, clustered and nonclustered indexes, local secondary indexes, global secondary indexes, partition-aligned indexes, independently partitioned indexes, distributed unique indexes, covering indexes, composite indexes, functional indexes, partial indexes, inverted indexes, bitmap indexes, distributed full-text indexes, vector index fundamentals, sparse indexes, Bloom filters, zone maps, min/max indexes, fence pointers and learned index fundamentals.

Include B-tree and LSM-based indexing, index key encoding, composite key ordering, prefix compression, key separators, index block structures, primary-key references, physical versus logical row locators, index-only scans, index back lookups, batched remote lookups, index intersection, index union, partition pruning, global routing, scatter-gather queries, index fan-out, distributed range scans and distributed index merge iterators.

Include index maintenance, synchronous versus asynchronous index updates, transactional index maintenance, index consistency, global uniqueness enforcement, conditional writes, compare-and-swap, distributed transaction coordination, stale index entries, dangling index references, missing index entries, index validation, index repair, index reconciliation, index backfill, online index creation, snapshot-plus-CDC index construction, index publication, index schema evolution, index deletion, partition migration, ownership epochs, index garbage collection, tombstone propagation and snapshot-aware index visibility.

Include mathematical models for B-tree depth, index selectivity, index fan-out, lookup amplification, index storage overhead, index write amplification, remote lookup latency, batched request cost, Bloom filter sizing, index backfill throughput, maintenance backlog, distributed uniqueness contention and index availability.

Compare SQL Server, PostgreSQL, MySQL InnoDB, Citus, Vitess, CockroachDB, TiDB, TiKV, Cassandra, DynamoDB, Azure Cosmos DB, MongoDB, Elasticsearch, OpenSearch and representative distributed analytical indexing architectures. Distinguish native partition-aligned indexes, globally maintained indexes and external search projections.

Include source-code investigation of representative open-source index implementations, including physical key encoding, index maintenance, distributed lookup routing and query optimizer integration. Distinguish verified implementation behavior, documented behavior and conceptual architecture.

Implement BankDDS v0.8 to v0.9 using the actual previous package. Inspect and preserve all inherited modules and regression tests. Build an educational persistent secondary-index subsystem integrated with the actual v0.8 LSM storage engine, v0.6 partition map and v0.7 distributed query engine.

Implement local and global secondary-index representations, deterministic composite key encoding, exact equality lookup, range or prefix lookup where supported, primary-record verification, index maintenance, stale-entry detection, missing-entry detection, independent index validation, index rebuilding, index lookup accounting and placement-epoch validation.

Introduce explicit index consistency and uniqueness contracts. Where atomic cross-store index maintenance is unsupported, implement a recoverable or rebuildable index projection and clearly distinguish its guarantees from transactional global indexes. Do not claim distributed atomicity, linearizable global uniqueness or snapshot-consistent index visibility unless actually implemented and validated.

Include meaningful executable regression tests for index creation, insert, update, delete, duplicate indexed values, composite keys, local and global lookup, restart recovery, stale entries, missing entries, index rebuilding, primary-record verification, partition routing, obsolete placement rejection and query integration. Execute the complete inherited and new regression suite.

Include mathematical models, internal architecture diagrams, message-sequence diagrams, Python and C# examples, actual implementation measurements, enterprise banking scenarios, index observability, controlled laboratories, production runbooks, engineering decision matrices, architecture decision records, risk register and technical debt.

Build upon Lessons 14, 23, 26, 27 and 45–52 without unnecessary repetition. Follow our established 16-section learning standard. No knowledge assessment. Maximum 5,000 lines.

Start Lesson 53&#x20;

## **Lesson 52 deliverables**

**BankDDS v0.8 — Complete package**

32 files, including all inherited modules and the persistent LSM storage engine

**Persistent storage engine implementation**

WAL, MemTable, SSTables, sparse indexes, compaction, recovery and partition integration

**Storage regression tests**

12 new executable tests, including randomized reference-model verification

**Implementation documentation**

Execution instructions, durability assumptions and known limitations

**Complete regression evidence**

108 tests passed in 0.570 seconds — actual execution

**Lesson 52 completed. We have reached the halfway point of the 104-lesson master curriculum. BankDDS v0.8 is ready as the educational implementation baseline for Lesson 53 — Distributed Indexing Architecture.**
