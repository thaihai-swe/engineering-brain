# **Lesson 24 — Buffer Pool Implementation**

**Phase 02 — Advanced Database Internals Engineering**

**Capstone project: MiniDB v0.4 — Database Memory Management & Page Replacement Engine**

In Lesson 23, we implemented a persistent B+ tree with binary page serialization, point searches, range scans, leaf splitting, internal-node splitting and structural validation.

However, MiniDB v0.3 has a significant architectural limitation: every B+ tree traversal reads pages through the file interface, and every page modification triggers synchronous persistence.

Production database engines avoid much of this overhead through a sophisticated memory management subsystem known as the **buffer pool**.

This lesson connects database memory architecture, operating system memory management, cache replacement algorithms, concurrency, storage I/O, transaction durability and execution plan performance.

Master curriculum progress

**Lesson 24 / 104**

Phase 02 — Advanced Database Internals

**4 / 12**

v0.1 — Database engine architecture

v0.2 — Persistent rows and slotted pages

v0.3 — Persistent B+ tree indexes

v0.4 — Buffer pool and page replacement

Current

v0.5 — Relational query execution

v0.6 — Query optimizer implementation

## **Lesson structure**

| Section | Topic                                             |
| ------- | ------------------------------------------------- |
| 1       | Buffer pool fundamentals                          |
| 2       | Hardware and operating system memory architecture |
| 3       | Mathematical foundations                          |
| 4       | Buffer pool internal architecture                 |
| 5       | Page lifecycle and buffer management              |
| 6       | Page replacement algorithms                       |
| 7       | Scan resistance and cache pollution               |
| 8       | Dirty pages, flushing and read-ahead              |
| 9       | Concurrency and recovery interactions             |
| 10      | SQL Server buffer manager internals               |
| 11      | PostgreSQL shared buffer internals                |
| 12      | MySQL InnoDB buffer pool internals                |
| 13      | Execution plan forensics and banking scenarios    |
| 14      | MiniDB v0.4 Python implementation                 |
| 15      | Practical laboratories and production engineering |
| 16      | Engineering decisions, references and next lesson |

# **1. Buffer pool fundamentals**

## **1.1 What is a buffer pool?**

A buffer pool is a database-managed memory region that holds copies of persistent database pages.

Instead of reading a page from storage every time a query accesses it, the database first checks whether that page is already resident in memory.

The buffer pool is responsible for deciding:

- Which pages should remain in memory.
- Which pages should be loaded from storage.
- Which pages can be evicted.
- When modified pages should be persisted.
- How concurrent operations safely share pages.
- How memory is allocated under competing workloads.

## **1.2 Why databases need their own cache**

An operating system already provides a filesystem page cache.

Why implement another cache inside the database?

Because the database understands information that the operating system generally does not.

| Capability                            | OS page cache                  | Database buffer pool |
| ------------------------------------- | ------------------------------ | -------------------- |
| Understand B+ tree pages              | No                             | Yes                  |
| Understand database page identities   | No                             | Yes                  |
| Track transactional page changes      | No                             | Yes                  |
| Pin pages during database operations  | Not at database semantic level | Yes                  |
| Coordinate with WAL                   | No                             | Yes                  |
| Apply database-specific scan policies | Limited                        | Yes                  |
| Understand index versus heap access   | No                             | Yes                  |
| Control checkpoint-related flushing   | No                             | Yes                  |
| Validate database page checksums      | No                             | Yes                  |

Database engines may use buffered I/O, direct I/O or combinations depending on the platform, engine and configuration.

A database buffer pool is not simply a duplicate of the OS cache. It is a database-aware page management system.

## **1.3 Buffer pool versus other database memory**

Do not confuse the buffer pool with every type of memory used by a database.

### **Database memory architecture**

Conceptual allocation only. Actual memory accounting and subsystem boundaries differ by engine.

| Memory subsystem    | Responsibility                      |
| ------------------- | ----------------------------------- |
| Buffer pool         | Persistent data and index pages     |
| Plan cache          | Compiled query execution plans      |
| Sort memory         | Sorting intermediate results        |
| Hash memory         | Hash joins and aggregations         |
| Log buffer          | Unflushed transaction log records   |
| Lock manager memory | Transaction lock structures         |
| Metadata cache      | Catalog and schema information      |
| Session memory      | Connection-specific execution state |

A query can experience a sort spill even when its table pages are fully cached.

Similarly, a query can have an excellent execution plan but still suffer from storage reads because the required pages are absent from the buffer pool.

# **2. Hardware and operating system memory architecture**

## **2.1 Memory hierarchy**

Modern database performance depends on multiple levels of caching.

Illustrative hardware latency orders of magnitude, not measured database page-access latency. Actual performance varies considerably.

A database buffer hit is not equivalent to a single DRAM access. It can involve hash-table lookup, synchronization, address translation, cache-line transfers and page interpretation.

Nevertheless, avoiding storage I/O is often a major performance advantage.

## **2.2 Virtual memory versus physical memory**

Applications generally operate using virtual addresses.

The CPU memory management unit translates virtual addresses into physical addresses using page tables.

\#chatgpt-mermaid-\_r_2jj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2jj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2jj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2jj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_2jj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2jj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2jj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2jj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2jj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2jj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2jj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2jj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2jj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2jj\_ p{margin:0;}#chatgpt-mermaid-\_r_2jj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jj\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jj\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2jj\_ .label text,#chatgpt-mermaid-\_r_2jj\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jj\_ .node rect,#chatgpt-mermaid-\_r_2jj\_ .node circle,#chatgpt-mermaid-\_r_2jj\_ .node ellipse,#chatgpt-mermaid-\_r_2jj\_ .node polygon,#chatgpt-mermaid-\_r_2jj\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_2jj\_ .rough-node .label text,#chatgpt-mermaid-\_r_2jj\_ .node .label text,#chatgpt-mermaid-\_r_2jj\_ .image-shape .label,#chatgpt-mermaid-\_r_2jj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2jj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2jj\_ .rough-node .label,#chatgpt-mermaid-\_r_2jj\_ .node .label,#chatgpt-mermaid-\_r_2jj\_ .image-shape .label,#chatgpt-mermaid-\_r_2jj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2jj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2jj\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2jj\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2jj\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_2jj\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_2jj\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2jj\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2jj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2jj\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_2jj\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_2jj\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jj\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2jj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2jj\_ .icon-shape,#chatgpt-mermaid-\_r_2jj\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2jj\_ .icon-shape p,#chatgpt-mermaid-\_r_2jj\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_2jj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2jj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2jj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2jj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2jj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_2jj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2jj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2jj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2jj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2jj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2jj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2jj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2jj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2jj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_2jj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2jj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2jj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2jj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2jj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2jj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2jj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2jj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2jj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2jj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2jj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2jj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_2jj\_ .node rect,#chatgpt-mermaid-\_r_2jj\_ .node circle,#chatgpt-mermaid-\_r_2jj\_ .node ellipse,#chatgpt-mermaid-\_r_2jj\_ .node polygon,#chatgpt-mermaid-\_r_2jj\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2jj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2jj\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2jj\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2jj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2jj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database virtual addressTranslation Lookaside BufferTranslation cached?Physical addressPage table walkCPU cache or DRAMYesNo

Important concepts:

| Concept          | Meaning                                                   |
| ---------------- | --------------------------------------------------------- |
| Virtual address  | Address visible to the process                            |
| Physical address | Address in physical memory                                |
| OS memory page   | Unit of virtual memory management                         |
| Page table       | Virtual-to-physical mapping                               |
| TLB              | Cache of address translations                             |
| Page fault       | Required virtual-memory mapping or content is unavailable |
| Huge page        | Larger OS memory mapping unit                             |

## **2.3 Database page versus operating system page**

These are different abstractions.

| Layer                  | Typical page size                         |
| ---------------------- | ----------------------------------------- |
| OS virtual memory      | 4 KiB on many systems; platform-dependent |
| SQL Server data page   | 8 KiB                                     |
| PostgreSQL data page   | 8 KiB by default                          |
| MySQL InnoDB data page | 16 KiB by default                         |
| MiniDB v0.3 index page | 4 KiB                                     |

A database page can span multiple operating system pages. This matters for alignment, memory mapping, TLB behavior and I/O implementation.

## **2.4 Double buffering**

When an engine uses buffered filesystem I/O, the same database content may exist in both its own buffer pool and the OS filesystem cache.

\#chatgpt-mermaid-\_r_2jk\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2jk\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2jk\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2jk\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_2jk\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jk\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2jk\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2jk\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2jk\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2jk\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2jk\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2jk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2jk\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2jk\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2jk\_ p{margin:0;}#chatgpt-mermaid-\_r_2jk\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jk\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jk\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jk\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2jk\_ .label text,#chatgpt-mermaid-\_r_2jk\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jk\_ .node rect,#chatgpt-mermaid-\_r_2jk\_ .node circle,#chatgpt-mermaid-\_r_2jk\_ .node ellipse,#chatgpt-mermaid-\_r_2jk\_ .node polygon,#chatgpt-mermaid-\_r_2jk\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_2jk\_ .rough-node .label text,#chatgpt-mermaid-\_r_2jk\_ .node .label text,#chatgpt-mermaid-\_r_2jk\_ .image-shape .label,#chatgpt-mermaid-\_r_2jk\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2jk\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2jk\_ .rough-node .label,#chatgpt-mermaid-\_r_2jk\_ .node .label,#chatgpt-mermaid-\_r_2jk\_ .image-shape .label,#chatgpt-mermaid-\_r_2jk\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2jk\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2jk\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2jk\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2jk\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_2jk\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_2jk\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2jk\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2jk\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2jk\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_2jk\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_2jk\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jk\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jk\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2jk\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jk\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2jk\_ .icon-shape,#chatgpt-mermaid-\_r_2jk\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2jk\_ .icon-shape p,#chatgpt-mermaid-\_r_2jk\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_2jk\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2jk\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2jk\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2jk\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2jk\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_2jk\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2jk\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2jk\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2jk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2jk\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2jk\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2jk\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2jk\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2jk\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_2jk\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2jk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2jk\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2jk\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2jk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2jk\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2jk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2jk\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2jk\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2jk\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2jk\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2jk\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_2jk\_ .node rect,#chatgpt-mermaid-\_r_2jk\_ .node circle,#chatgpt-mermaid-\_r_2jk\_ .node ellipse,#chatgpt-mermaid-\_r_2jk\_ .node polygon,#chatgpt-mermaid-\_r_2jk\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2jk\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2jk\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2jk\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2jk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2jk\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database buffer poolOS filesystem cacheStorage device

With suitable direct I/O:

\#chatgpt-mermaid-\_r_2jl\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2jl\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2jl\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2jl\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_2jl\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jl\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2jl\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2jl\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2jl\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2jl\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2jl\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2jl\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2jl\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2jl\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2jl\_ p{margin:0;}#chatgpt-mermaid-\_r_2jl\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jl\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jl\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jl\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2jl\_ .label text,#chatgpt-mermaid-\_r_2jl\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jl\_ .node rect,#chatgpt-mermaid-\_r_2jl\_ .node circle,#chatgpt-mermaid-\_r_2jl\_ .node ellipse,#chatgpt-mermaid-\_r_2jl\_ .node polygon,#chatgpt-mermaid-\_r_2jl\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_2jl\_ .rough-node .label text,#chatgpt-mermaid-\_r_2jl\_ .node .label text,#chatgpt-mermaid-\_r_2jl\_ .image-shape .label,#chatgpt-mermaid-\_r_2jl\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2jl\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2jl\_ .rough-node .label,#chatgpt-mermaid-\_r_2jl\_ .node .label,#chatgpt-mermaid-\_r_2jl\_ .image-shape .label,#chatgpt-mermaid-\_r_2jl\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2jl\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2jl\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2jl\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2jl\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_2jl\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_2jl\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2jl\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2jl\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2jl\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_2jl\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_2jl\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jl\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jl\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2jl\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2jl\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2jl\_ .icon-shape,#chatgpt-mermaid-\_r_2jl\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2jl\_ .icon-shape p,#chatgpt-mermaid-\_r_2jl\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_2jl\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2jl\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2jl\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2jl\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2jl\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_2jl\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2jl\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2jl\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2jl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2jl\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2jl\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2jl\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2jl\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2jl\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_2jl\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2jl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2jl\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2jl\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2jl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2jl\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2jl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2jl\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2jl\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2jl\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2jl\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2jl\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_2jl\_ .node rect,#chatgpt-mermaid-\_r_2jl\_ .node circle,#chatgpt-mermaid-\_r_2jl\_ .node ellipse,#chatgpt-mermaid-\_r_2jl\_ .node polygon,#chatgpt-mermaid-\_r_2jl\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2jl\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2jl\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2jl\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2jl\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2jl\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database buffer poolDirect I/O pathStorage device

Direct I/O can reduce duplicate caching but introduces alignment requirements and changes the responsibilities of the database engine.

PostgreSQL commonly benefits from both shared buffers and OS filesystem caching. SQL Server and InnoDB have different I/O architectures and platform-dependent options.

## **2.5 NUMA architecture**

NUMA stands for Non-Uniform Memory Access.

On a multi-socket server, a CPU may access its local memory more efficiently than memory attached to another socket.

Database memory management must consider remote-memory latency, allocation locality, scheduler placement, memory bandwidth and shared synchronization structures.

We will investigate hardware-aware optimization in greater detail in Lesson 31.

# **3. Mathematical foundations**

## **3.1 Buffer pool capacity**

Let:

- \\(M\\) = memory allocated to page frames in bytes.
- \\(P\\) = database page size.
- \\(D\\) = metadata overhead per frame.

An approximate frame capacity is:

\\[ B=\left\lfloor\frac{M}{P+D}\right\rfloor \\]

For a 64 GiB buffer pool and 8 KiB pages, ignoring metadata:

\\[ B=\frac{64\times2^{30}}{8192} =8,388,608 \\]

The pool can hold approximately 8.39 million pages.

## **Buffer pool capacity calculator**

Memory allocation

**64 GiB**

Database page size

4 KiB — MiniDB

8 KiB — SQL Server / PostgreSQL default

16 KiB — InnoDB default

32 KiB

Assumed metadata per frame

**128 bytes**

Estimated page frames

# **8,259,552**

Page payload capacity

## **63.02 GiB**

Metadata consumption

## **1008.2 MiB**

Simplified model excluding allocator overhead and other shared memory structures.

## **3.2 Cache hit ratio**

Let:

- \\(H\\) = cache hits.
- \\(M\\) = cache misses.
- \\(R\\) = total page requests.

\\[ R=H+M \\]

\\[ HitRatio=\frac{H}{H+M} \\]

\\[ MissRatio=1-HitRatio \\]

Suppose a workload performs 10 million page requests:

| Metric         | Value      |
| -------------- | ---------- |
| Total requests | 10,000,000 |
| Hits           | 9,900,000  |
| Misses         | 100,000    |
| Hit ratio      | 99%        |

A 99% hit ratio sounds excellent, but 100,000 misses can still represent a significant I/O workload.

## **3.3 Effective average page-access time**

A simplified model:

\\[ T\_{avg}=hT\_{hit}+(1-h)T\_{miss} \\]

Assume:

- Buffer hit: 1 µs.
- Buffer miss: 100 µs, including storage access.
- Hit ratio: 99%.

\\[ T\_{avg}=0.99(1)+0.01(100) \\]

\\[ T\_{avg}=1.99\ \mu s \\]

## **Cache performance simulator**

Buffer hit ratio

**99.00%**

Cache-hit latency

**1 µs**

Cache-miss latency

**100 µs**

Page requests per second

**100,000**

Mean page-access latency

# **1.99 µs**

Cache misses per second

# **1,000**

Misses are not necessarily physical device IOPS. OS caching, read-ahead, I/O coalescing and concurrent requests can change the relationship.

## **3.4 Why the final percentage points matter**

Assume one million page requests per second.

030,00060,00090,000120,00090%95%99%99.5%99.9%99.99%

Increasing the hit ratio from 99% to 99.9% reduces the miss count by 90%.

However, a high global hit ratio does not prove that every critical query is performing well.

## **3.5 Working set theory**

A working set is the collection of distinct pages actively referenced during a specified interval.

For a reference sequence:

```
A B C A D B E A C D
```

The distinct working set is:

```
{A, B, C, D, E}
```

Its size is five pages.

Define:

\\[ W(t,\Delta)= \left|\\{p_i:t-\Delta\<t_i\leq t\\}\right| \\]

Where:

- \\(t\\) is the current time.
- \\(\Delta\\) is the observation window.
- \\(p_i\\) represents referenced pages.

If the active working set is larger than the effective buffer capacity, replacement pressure increases.

## **3.6 Temporal and spatial locality**

| Locality  | Description                                           | Database example                           |
| --------- | ----------------------------------------------------- | ------------------------------------------ |
| Temporal  | Recently accessed data is likely to be accessed again | Repeated lookup of an active account       |
| Spatial   | Nearby data is likely to be accessed soon             | Sequential ledger range scan               |
| Frequency | Some data is accessed disproportionately often        | Popular products or high-activity accounts |

B+ tree root pages exhibit excellent temporal locality.

Large one-time table scans exhibit spatial locality but may have poor long-term temporal locality.

A good replacement algorithm must distinguish these patterns.

## **3.7 Reuse distance**

Reuse distance measures the number of distinct pages referenced between two consecutive references to the same page.

```
A B C B D A
```

Between the first and second access to A, the distinct pages are B, C and D.

Therefore:

\\[ ReuseDistance(A)=3 \\]

For an ideal fully associative LRU cache with capacity \\(C\\), a repeated reference hits when its reuse distance is less than \\(C\\).

Reuse-distance distributions can be used to estimate miss-ratio curves.

0%10%20%30%40%48163264128256

This curve is illustrative, not measured. Its shape depends on the actual reference trace.

The engineering goal is to find the capacity region where additional memory produces meaningful workload improvement.

## **3.8 B+ tree access cost with caching**

Recall Lesson 23's four-level B+ tree.

Cached page

Uncached page

Let the hit probability at each level be \\(h_i\\).

The expected number of misses per lookup is:

\\[ E[M]=\sum\_{i=1}^{L}(1-h_i) \\]

For four levels:

| Level            | Hit probability |
| ---------------- | --------------- |
| Root             | 100%            |
| Internal level 1 | 99.99%          |
| Internal level 2 | 99%             |
| Leaf             | 90%             |

\\[ E[M]=0+0.0001+0.01+0.1 \\]

\\[ E[M]=0.1101 \\]

Although the index has four levels, the expected miss count is only approximately 0.11 per lookup.

This explains why tree height alone is insufficient for estimating physical I/O.

# **4. Buffer pool internal architecture**

## **4.1 Core components**

A buffer pool is composed of several cooperating data structures.

| Component                 | Responsibility                               |
| ------------------------- | -------------------------------------------- |
| Page table                | Map persistent page identity to memory frame |
| Frame array               | Store database page bytes                    |
| Buffer descriptors        | Track frame metadata                         |
| Free-frame list           | Identify unused frames                       |
| Replacement policy        | Select eviction candidates                   |
| Dirty-page tracking       | Identify modified pages                      |
| I/O manager               | Read and write persistent pages              |
| Synchronization subsystem | Coordinate concurrent operations             |
| Background workers        | Prefetch, clean and flush pages              |

## **4.2 Page identity versus frame identity**

This distinction is fundamental.

A page is a persistent storage object.

A frame is a reusable memory location.

```
Page identity:  (database, file, page number)
Frame identity: memory slot number
```

For example:

```
Frame 7 contains Accounts page 100.
```

After eviction:

```
Frame 7 contains LedgerEntries page 900.
```

Frame 7 remains the same memory location, but its page identity changes.

A buffer manager must prevent a thread from continuing to use frame 7 under the assumption that it still contains page 100.

## **4.3 Buffer descriptor**

A conceptual buffer descriptor might contain:

```
struct BufferDescriptor
{
    PageId page_id;
    uint32_t frame_id;

    uint32_t pin_count;
    uint32_t usage_count;

    bool valid;
    bool dirty;
    bool io_in_progress;

    uint64_t page_lsn;
    uint64_t last_access;

    Latch content_latch;
    Mutex metadata_lock;
};
```

This is an educational structure, not the actual binary definition used by SQL Server, PostgreSQL or InnoDB.

| Field            | Purpose                                  |
| ---------------- | ---------------------------------------- |
| `page_id`        | Identifies the persistent page           |
| `frame_id`       | Identifies its memory location           |
| `pin_count`      | Prevents eviction while in use           |
| `usage_count`    | Supports replacement decisions           |
| `valid`          | Indicates usable page content            |
| `dirty`          | Indicates unpersisted changes            |
| `io_in_progress` | Coordinates ongoing I/O                  |
| `page_lsn`       | Associates changes with recovery logging |
| `content_latch`  | Protects page bytes                      |
| `metadata_lock`  | Protects descriptor state                |

## **4.4 Why the page table is normally hash-based**

The buffer manager must quickly answer:

> Is persistent page X already resident in memory?

A hash table provides expected constant-time lookup under suitable conditions.

\\[ T\_{lookup}=O(1) \\]

A linear search across eight million frames would be prohibitively expensive.

Production engines also need to manage hash-bucket contention, synchronization, concurrent insertion and page eviction.

## **4.5 Buffer manager API**

A common educational abstraction is:

```
class BufferManager:    def fetch_page(self, page_id):        ...    def unpin_page(self, page_id, dirty=False):        ...    def allocate_page(self):        ...    def flush_page(self, page_id):        ...    def flush_all(self):        ...
```

The critical contract is that a successfully fetched page remains resident until the caller releases its pin.

# **5. Page lifecycle and buffer management**

## **5.1 Page lifecycle state machine**

\#chatgpt-mermaid-\_r_2l2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2l2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2l2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2l2\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_2l2\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2l2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2l2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2l2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2l2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2l2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2l2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2l2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2l2\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2l2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2l2\_ p{margin:0;}#chatgpt-mermaid-\_r_2l2\_ defs [id$="-barbEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2l2\_ g.stateGroup text{fill:rgb(31, 78, 148);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2l2\_ g.stateGroup text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2l2\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2l2\_ g.stateGroup rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_2l2\_ g.stateGroup line{stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_2l2\_ .transition{stroke:rgb(175, 175, 175);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_2l2\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_2l2\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_2l2\_ .state-note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_2l2\_ .state-note text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2l2\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_2l2\_ .edgeLabel .label rect{fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_2l2\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2l2\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2l2\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2l2\_ .edgeLabel .label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2l2\_ .label div .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2l2\_ .stateLabel text{fill:rgb(237, 237, 237);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_2l2\_ .node circle.state-start{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2l2\_ .node .fork-join{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2l2\_ .node circle.state-end{fill:rgb(31, 78, 148);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_2l2\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_2l2\_ .node rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_2l2\_ .node polygon{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_2l2\_ [id$="-barbEnd"]{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2l2\_ .statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_2l2\_ .cluster-label,#chatgpt-mermaid-\_r_2l2\_ .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2l2\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2l2\_ .statediagram-state .divider{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_2l2\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2l2\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_2l2\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_2l2\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_2l2\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2l2\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_2l2\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_2l2\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_2l2\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_2l2\_ .statediagram-note text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2l2\_ .statediagram-note .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2l2\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_2l2\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_2l2\_ [id$="-dependencyEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_2l2\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2l2\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:url(#chatgpt-mermaid-\_r_2l2\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_2l2\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2l2\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_2l2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2l2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2l2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2l2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2l2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2l2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2l2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2l2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2l2\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_2l2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2l2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2l2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2l2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2l2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2l2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2l2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2l2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}FreeLoadingCleanPinnedCleanUnpinnedDirtyPinnedDirtyUnpinnedFlushingAllocate frameRead completeRelease final pinFetchModifyRelease final pinFetchWritebackWrite succeedsWrite failsEvict

A production implementation needs additional states and synchronization for concurrent I/O, page invalidation and modification during writeback.

## **5.2 Cache hit**

Suppose page 42 is already in frame 1.

```
fetch_page(42)
    1. Find page 42 in page table.
    2. Locate frame 1.
    3. Increment pin count.
    4. Update replacement metadata.
    5. Return protected access to the page.
```

No database-file read is required.

## **5.3 Cache miss**

Suppose page 99 is absent.

```
fetch_page(99)
    1. Search page table.
    2. Find an available frame.
    3. If necessary, select an eviction victim.
    4. Flush victim if dirty.
    5. Read page 99 from storage.
    6. Install page 99 into the frame.
    7. Register page 99 in the page table.
    8. Pin the frame.
    9. Return protected access.
```

## **5.4 Interactive page lifecycle**

### **Buffer frame lifecycle**

FetchModifyUnpinFlushEvict

Page 42 is resident and pinned. It cannot be evicted.

## **5.5 Pinning versus locking versus latching**

| Mechanism        | Protects against                           | Typical scope             |
| ---------------- | ------------------------------------------ | ------------------------- |
| Pin              | Frame eviction or reassignment             | Page residency            |
| Latch            | Concurrent physical modification           | In-memory page contents   |
| Transaction lock | Conflicting logical operations             | Transactional data        |
| I/O state        | Reading incomplete or unstable I/O results | Page loading or writeback |

A pin does not prevent another thread from modifying a page.

A latch does not automatically provide transaction isolation.

A transaction lock does not necessarily keep the corresponding physical page resident.

These mechanisms solve different problems.

## **5.6 All frames pinned**

Suppose a buffer pool contains four frames.

| Frame | Page | Pin count |
| ----- | ---- | --------- |
| F0    | 10   | 1         |
| F1    | 20   | 2         |
| F2    | 30   | 1         |
| F3    | 40   | 3         |

A request arrives for page 50.

There is no legal eviction victim.

Possible engine responses include waiting for a frame, applying backpressure, expanding the pool where permitted, or returning a resource-exhaustion error.

Evicting a pinned frame is never a valid solution.

# **6. Page replacement algorithms**

Replacement algorithms determine which resident page should be removed when a new page must be loaded.

The ideal algorithm would evict the page whose next use is furthest in the future.

Real databases cannot know the future, so they approximate useful behavior using reference history.

## **6.1 OPT — Belady's optimal algorithm**

OPT evicts the page that will be referenced furthest in the future.

For a three-frame cache:

```
Reference sequence:

A B C D A B E A B C D E
```

When D arrives, the algorithm can inspect future references and determine which resident page is least urgently needed.

OPT is useful as a theoretical benchmark, but it cannot generally be implemented for arbitrary online database workloads.

## **6.2 FIFO — First In, First Out**

FIFO evicts the page that has been resident longest.

```
Oldest                     Newest

[A] → [B] → [C]
```

When D arrives:

```
[B] → [C] → [D]
```

Even if A was accessed repeatedly, it can still be evicted.

### **Implementation**

```
from collections import dequequeue = deque()queue.append(page_id)victim = queue.popleft()
```

A real implementation must skip pinned frames and maintain consistency when pages are removed.

| Advantage             | Disadvantage                    |
| --------------------- | ------------------------------- |
| Simple implementation | Ignores access frequency        |
| Low metadata overhead | Ignores recent reuse            |
| Predictable ordering  | Can evict frequently used pages |

### **Belady's anomaly**

For some reference sequences, increasing FIFO cache capacity can increase the number of misses.

A classic sequence is:

```
1 2 3 4 1 2 5 1 2 3 4 5
```

FIFO produces nine misses with three frames and ten misses with four frames.

This violates the intuitive assumption that more memory always improves every replacement algorithm.

## **6.3 LRU — Least Recently Used**

LRU evicts the page that has not been accessed for the longest time.

Most recently usedLeast recently used

A hash table combined with a doubly linked list supports expected constant-time lookup and recency updates.

Python provides a convenient approximation:

```
from collections import OrderedDictcache = OrderedDict()def access(key, value):    cache[key] = value    cache.move_to_end(key)def evict():    return cache.popitem(last=False)
```

### **LRU limitations**

Exact LRU requires modifying shared recency metadata on every access.

At high concurrency, this can create contention.

LRU is also vulnerable to large one-time scans.

## **6.4 LRU-K**

LRU-K considers the history of the last \\(K\\) references to a page.

Define backward K-distance:

\\[ B_K(p,t)=t-t\_{p,K} \\]

Where \\(t\_{p,K}\\) is the time of the Kth most recent access to page \\(p\\).

For LRU-2:

| Page | Previous access | Latest access | Backward 2-distance at t=100 |
| ---- | --------------- | ------------- | ---------------------------- |
| A    | 90              | 99            | 10                           |
| B    | 50              | 98            | 50                           |
| C    | None            | 100           | Infinity                     |

Page C has only one recorded reference.

Under a common LRU-K policy, pages with fewer than K references receive eviction priority over pages with established reuse.

This protects frequently reused pages from one-time scan pages.

LRU-K requires more history metadata than ordinary LRU. Real variants also differ in history retention and treatment of correlated references.

## **6.5 CLOCK — Second-chance replacement**

CLOCK approximates LRU without maintaining an exact recency list.

Frames are arranged in a logical ring.

Each frame contains a reference bit or usage counter.

When replacement is required:

1. Inspect the frame at the clock hand.
2. Skip it if pinned.
3. If its reference bit is set, clear the bit and advance.
4. Otherwise, select it for eviction.

### **Interactive CLOCK replacement**

Start at frame 0. Its reference bit is set.

&#x20;ResetNext step&#x20;

CLOCK is attractive because a normal access may only need to update a small reference field instead of moving an entry through a global linked list.

A counter-based CLOCK variant provides multiple second chances.

## **6.6 2Q — Two-queue replacement**

2Q distinguishes pages accessed once from pages demonstrating repeated reuse.

A full 2Q design commonly uses:

| Queue | Responsibility                                |
| ----- | --------------------------------------------- |
| A1in  | Recently admitted pages                       |
| A1out | Nonresident history of recently evicted pages |
| Am    | Frequently reused resident pages              |

\#chatgpt-mermaid-\_r_2m5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2m5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2m5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2m5\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_2m5\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2m5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2m5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2m5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2m5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2m5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2m5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2m5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2m5\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2m5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2m5\_ p{margin:0;}#chatgpt-mermaid-\_r_2m5\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2m5\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2m5\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2m5\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2m5\_ .label text,#chatgpt-mermaid-\_r_2m5\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2m5\_ .node rect,#chatgpt-mermaid-\_r_2m5\_ .node circle,#chatgpt-mermaid-\_r_2m5\_ .node ellipse,#chatgpt-mermaid-\_r_2m5\_ .node polygon,#chatgpt-mermaid-\_r_2m5\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_2m5\_ .rough-node .label text,#chatgpt-mermaid-\_r_2m5\_ .node .label text,#chatgpt-mermaid-\_r_2m5\_ .image-shape .label,#chatgpt-mermaid-\_r_2m5\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2m5\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2m5\_ .rough-node .label,#chatgpt-mermaid-\_r_2m5\_ .node .label,#chatgpt-mermaid-\_r_2m5\_ .image-shape .label,#chatgpt-mermaid-\_r_2m5\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2m5\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2m5\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2m5\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2m5\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_2m5\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_2m5\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2m5\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2m5\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2m5\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_2m5\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_2m5\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2m5\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2m5\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2m5\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2m5\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2m5\_ .icon-shape,#chatgpt-mermaid-\_r_2m5\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2m5\_ .icon-shape p,#chatgpt-mermaid-\_r_2m5\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_2m5\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2m5\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2m5\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2m5\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2m5\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_2m5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2m5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2m5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2m5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2m5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2m5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2m5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2m5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2m5\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_2m5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2m5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2m5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2m5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2m5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2m5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2m5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2m5\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2m5\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2m5\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2m5\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2m5\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_2m5\_ .node rect,#chatgpt-mermaid-\_r_2m5\_ .node circle,#chatgpt-mermaid-\_r_2m5\_ .node ellipse,#chatgpt-mermaid-\_r_2m5\_ .node polygon,#chatgpt-mermaid-\_r_2m5\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2m5\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2m5\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2m5\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2m5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2m5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}New pageA1in FIFOA1out ghost historyAm LRUEvictionReferenced again

The ghost queue stores page identifiers rather than complete page contents.

This allows the cache to recognize a repeated reference even after the original page has been evicted.

2Q can provide better scan resistance than ordinary LRU.

## **6.7 ARC — Adaptive Replacement Cache**

ARC dynamically balances recency and frequency.

It maintains four lists:

| List | Contains                           |
| ---- | ---------------------------------- |
| T1   | Recently accessed resident pages   |
| T2   | Frequently accessed resident pages |
| B1   | Ghost history of T1 evictions      |
| B2   | Ghost history of T2 evictions      |

ARC maintains an adaptive target \\(p\\) for the recency portion of the resident cache.

On a B1 ghost hit, a representative update is:

\\[ p=\min(C,p+\max(1,|B2|/|B1|)) \\]

On a B2 ghost hit:

\\[ p=\max(0,p-\max(1,|B1|/|B2|)) \\]

The algorithm adjusts to changes in workload rather than requiring a permanently fixed recency-frequency balance.

ARC is not simply two independent LRU caches. Its ghost-history feedback and replacement rules are essential.

## **6.8 Algorithm comparison**

| Algorithm | Recency          | Frequency         | Scan resistance   | Metadata cost         |
| --------- | ---------------- | ----------------- | ----------------- | --------------------- |
| FIFO      | No               | No                | Poor              | Low                   |
| LRU       | Yes              | Indirect          | Poor              | Low–medium            |
| LRU-K     | Yes              | Historical reuse  | Good              | Medium                |
| CLOCK     | Approximate      | Variant-dependent | Limited           | Low                   |
| 2Q        | Yes              | Repeated access   | Good              | Medium                |
| ARC       | Adaptive         | Adaptive          | Good              | Medium–high           |
| OPT       | Future knowledge | Future knowledge  | Optimal for trace | Not online-realizable |

No replacement algorithm is universally best for all workloads.

## **6.9 Interactive replacement algorithm laboratory**

The following simulator compares FIFO, LRU, CLOCK, resident-history LRU-2 and theoretical OPT on the same reference sequence.

## **Page replacement simulator**

Reference sequence

Available frames

**3**

Algorithm

FIFO

LRU

CLOCK

LRU-2

OPT

References processed

**12 / 12**

1

2

3

4

1

2

5

1

2

3

4

5

Hit

Miss

Current resident pages

F0

## **3**

F1

## **4**

F2

## **5**

Hits so far

# **2**

Misses so far

# **10**

**Complete sequence comparison**

FIFO

9 misses

LRU

10 misses

CLOCK

9 misses

LRU-2

10 misses

OPT

7 misses

Try the default trace with three and four FIFO frames to observe Belady's anomaly. The LRU-2 simulation retains history only for resident pages; it is not a complete production LRU-K implementation.

# **7. Scan resistance and cache pollution**

## **7.1 The banking workload problem**

Imagine a banking database with two competing workloads.

**OLTP workload:** frequent access to account balances, customer records and payment indexes.

**Analytical workload:** an end-of-day reconciliation job scans hundreds of gigabytes of historical ledger records.

The OLTP working set may fit comfortably in memory before the reconciliation job begins.

However, an ordinary LRU cache may admit every scanned page and evict the frequently reused transactional pages.

### **Sequential flooding**

Before reconciliation

H

H

H

H

H

H

H

H

H

H

During reconciliation

H

H

H

H

H

S

S

S

S

S

After a large scan

S

S

S

S

S

S

S

S

S

S

Hot OLTP pages

Scan pages

The reconciliation job may finish successfully while degrading payment-processing latency.

This is a workload interference problem, not necessarily a bad execution plan.

## **7.2 Cache admission versus cache eviction**

These are separate decisions.

| Decision  | Question                                                                |
| --------- | ----------------------------------------------------------------------- |
| Admission | Should this newly accessed page enter the main cache?                   |
| Promotion | Has this page demonstrated enough reuse to receive stronger protection? |
| Eviction  | Which resident page should be removed?                                  |

A sophisticated cache does not need to treat every newly read page as equally valuable.

## **7.3 Scan-resistant strategies**

Common approaches include:

- Small reusable scan rings.
- Probationary cache regions.
- Delayed promotion of newly read pages.
- Frequency-aware admission.
- Ghost history of evicted pages.
- Workload-specific cache partitions.
- Direct or specialized bulk I/O paths.

PostgreSQL uses specialized buffer access strategies for certain bulk operations.

InnoDB uses midpoint insertion into its LRU organization and delayed promotion mechanisms.

SQL Server uses its own buffer management, read-ahead and memory-pressure mechanisms rather than exposing a simple textbook replacement-policy switch.

## **7.4 Quantifying cache pollution**

Assume:

| Parameter               | Value   |
| ----------------------- | ------- |
| Buffer pool             | 64 GiB  |
| Active OLTP working set | 48 GiB  |
| Historical scan         | 500 GiB |
| Page size               | 8 KiB   |

The scan references approximately:

\\[ \frac{500\times2^{30}}{8192} =65,536,000\text{ pages} \\]

The buffer pool holds approximately:

\\[ 8,388,608\text{ pages} \\]

The scan volume is 7.8125 times the entire buffer pool capacity.

With an uninterrupted one-time scan and ordinary LRU admission, previously resident OLTP pages can all be displaced.

A scan strategy that cycles through a small subset of frames can dramatically reduce this interference.

## **7.5 Enterprise workload isolation**

Possible architectural solutions include:

| Solution                     | Benefit                      | Trade-off                                |
| ---------------------------- | ---------------------------- | ---------------------------------------- |
| Read replica for reporting   | Separates read working sets  | Replication lag and additional cost      |
| Separate analytical platform | Strong workload isolation    | CDC and data consistency complexity      |
| Smaller reporting batches    | Limits resource bursts       | Longer total job duration                |
| Covering reporting indexes   | Reduces accessed pages       | Additional write overhead                |
| Scan-resistant caching       | Protects hot pages           | Policy complexity                        |
| Resource governance          | Controls competing resources | Requires careful workload classification |

For financial reconciliation, moving work to a replica or analytical system requires explicit consistency and cutoff guarantees.

A faster query that reconciles incomplete transaction data is not a successful optimization.

# **8. Dirty pages, flushing and read-ahead**

## **8.1 Clean versus dirty pages**

A clean page has no unpersisted changes relative to its backing page image.

A dirty page contains modifications that have not yet been successfully written back.

```
Read page from storage
        ↓
     Clean page
        ↓
    Modify page
        ↓
     Dirty page
        ↓
   Successful flush
        ↓
     Clean page
```

A dirty page is not necessarily an uncommitted page.

A committed transaction may have dirty data pages in memory, while its transaction log records are already durable.

## **8.2 Write-through versus write-back**

| Property              | Write-through       | Write-back            |
| --------------------- | ------------------- | --------------------- |
| Data-page persistence | During modification | Deferred              |
| Write coalescing      | Limited             | Significant potential |
| Foreground latency    | Often higher        | Often lower           |
| Dirty-page tracking   | Less important      | Essential             |
| Recovery coordination | Still required      | Essential             |

MiniDB v0.3 writes and synchronizes index pages immediately.

MiniDB v0.4 will defer page writes through a buffer pool.

This enables multiple modifications to the same page to be combined into a smaller number of storage writes.

## **8.3 Write coalescing mathematics**

Suppose one hot index page is modified 10,000 times.

With immediate page persistence:

\\[ Writes=10,000 \\]

If the page is flushed once after every 100 modifications:

\\[ Writes\approx100 \\]

For 8 KiB pages:

| Strategy                      | Data-page bytes written |
| ----------------------------- | ----------------------- |
| Immediate persistence         | 78.125 MiB              |
| Flush every 100 modifications | 0.78125 MiB             |

This simplified example excludes transaction logs, device write amplification, metadata and repeated modifications during flushing.

## **8.4 Dirty-page accumulation**

Let:

- \\(D(t)\\) = dirty-page count.
- \\(\lambda_d\\) = rate at which clean pages become dirty.
- \\(\mu_f\\) = rate at which dirty pages become clean through successful flushing.

A simplified fluid model is:

\\[ \frac{dD}{dt}=\lambda_d-\mu_f \\]

If the dirty-page creation rate exceeds the effective cleaning rate, the dirty backlog grows.

### **Dirty-page pressure calculator**

Newly dirtied pages/sec

**12,000**

Pages cleaned/sec

**8,000**

Total buffer frames

**1,000,000**

Net dirty-page accumulation

# **+4,000 pages/sec**

Starting with a clean pool, approximately **187.5 seconds** to reach 75% dirty occupancy under the simplified constant-rate model.

Actual engines adjust flushing dynamically, and repeated modifications to already-dirty pages do not increase the dirty-page count.

## **8.5 Background flushing**

Without background flushing, a cache miss may require a dirty victim to be written before the requested page can be loaded.

\#chatgpt-mermaid-\_r_2ma\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2ma\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ma\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ma\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_2ma\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2ma\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2ma\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2ma\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2ma\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2ma\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2ma\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2ma\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2ma\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2ma\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2ma\_ p{margin:0;}#chatgpt-mermaid-\_r_2ma\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2ma\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2ma\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2ma\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2ma\_ .label text,#chatgpt-mermaid-\_r_2ma\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2ma\_ .node rect,#chatgpt-mermaid-\_r_2ma\_ .node circle,#chatgpt-mermaid-\_r_2ma\_ .node ellipse,#chatgpt-mermaid-\_r_2ma\_ .node polygon,#chatgpt-mermaid-\_r_2ma\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_2ma\_ .rough-node .label text,#chatgpt-mermaid-\_r_2ma\_ .node .label text,#chatgpt-mermaid-\_r_2ma\_ .image-shape .label,#chatgpt-mermaid-\_r_2ma\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2ma\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2ma\_ .rough-node .label,#chatgpt-mermaid-\_r_2ma\_ .node .label,#chatgpt-mermaid-\_r_2ma\_ .image-shape .label,#chatgpt-mermaid-\_r_2ma\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2ma\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2ma\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2ma\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2ma\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_2ma\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_2ma\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2ma\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2ma\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2ma\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_2ma\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_2ma\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2ma\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2ma\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2ma\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2ma\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2ma\_ .icon-shape,#chatgpt-mermaid-\_r_2ma\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2ma\_ .icon-shape p,#chatgpt-mermaid-\_r_2ma\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_2ma\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2ma\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2ma\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2ma\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2ma\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_2ma\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2ma\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2ma\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2ma\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ma\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2ma\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2ma\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2ma\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ma\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_2ma\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2ma\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ma\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2ma\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2ma\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ma\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2ma\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ma\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2ma\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2ma\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2ma\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2ma\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_2ma\_ .node rect,#chatgpt-mermaid-\_r_2ma\_ .node circle,#chatgpt-mermaid-\_r_2ma\_ .node ellipse,#chatgpt-mermaid-\_r_2ma\_ .node polygon,#chatgpt-mermaid-\_r_2ma\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2ma\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2ma\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2ma\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2ma\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2ma\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Cache missSelect victimVictim dirty?Flush victimRead requested pageResume queryYesNo

This places writeback directly on the query's critical path.

Background flushing attempts to maintain a supply of clean replacement candidates.

\#chatgpt-mermaid-\_r_2mb\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2mb\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2mb\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2mb\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_2mb\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mb\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2mb\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2mb\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2mb\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2mb\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2mb\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2mb\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2mb\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2mb\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2mb\_ p{margin:0;}#chatgpt-mermaid-\_r_2mb\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mb\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mb\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mb\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2mb\_ .label text,#chatgpt-mermaid-\_r_2mb\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mb\_ .node rect,#chatgpt-mermaid-\_r_2mb\_ .node circle,#chatgpt-mermaid-\_r_2mb\_ .node ellipse,#chatgpt-mermaid-\_r_2mb\_ .node polygon,#chatgpt-mermaid-\_r_2mb\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_2mb\_ .rough-node .label text,#chatgpt-mermaid-\_r_2mb\_ .node .label text,#chatgpt-mermaid-\_r_2mb\_ .image-shape .label,#chatgpt-mermaid-\_r_2mb\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2mb\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2mb\_ .rough-node .label,#chatgpt-mermaid-\_r_2mb\_ .node .label,#chatgpt-mermaid-\_r_2mb\_ .image-shape .label,#chatgpt-mermaid-\_r_2mb\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2mb\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2mb\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2mb\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2mb\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_2mb\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_2mb\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2mb\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2mb\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2mb\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_2mb\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_2mb\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mb\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mb\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2mb\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mb\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2mb\_ .icon-shape,#chatgpt-mermaid-\_r_2mb\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2mb\_ .icon-shape p,#chatgpt-mermaid-\_r_2mb\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_2mb\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2mb\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2mb\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2mb\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2mb\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_2mb\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2mb\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2mb\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2mb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mb\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2mb\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2mb\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2mb\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mb\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_2mb\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2mb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mb\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2mb\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2mb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mb\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2mb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mb\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2mb\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2mb\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2mb\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2mb\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_2mb\_ .node rect,#chatgpt-mermaid-\_r_2mb\_ .node circle,#chatgpt-mermaid-\_r_2mb\_ .node ellipse,#chatgpt-mermaid-\_r_2mb\_ .node polygon,#chatgpt-mermaid-\_r_2mb\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2mb\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2mb\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2mb\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2mb\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2mb\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Background workerFind dirty candidatesPersist eligible pagesClean reusable framesForeground cache missRead requested page

Background flushing improves latency predictability when appropriately controlled.

Excessive flushing can waste I/O bandwidth by writing pages that will soon be modified again.

## **8.6 Checkpoint versus eviction flushing**

| Operation           | Primary purpose                                 |
| ------------------- | ----------------------------------------------- |
| Eviction flush      | Make a frame reusable                           |
| Background cleaning | Maintain clean-page availability                |
| Checkpoint          | Advance recovery-related persistence boundaries |
| Shutdown flush      | Persist remaining required modifications        |

These operations can overlap but are not interchangeable.

Checkpoint semantics differ substantially between SQL Server, PostgreSQL and InnoDB.

A checkpoint does not necessarily mean that every page in the buffer pool is clean.

## **8.7 Read-ahead and prefetching**

Read-ahead anticipates future page requests and loads pages before the execution engine needs them.

**Without read-ahead**

**With pipelined read-ahead**

Prefetching can improve throughput by exploiting spatial locality and storage queue depth.

However, inaccurate prefetching wastes memory, consumes bandwidth and may increase cache pollution.

## **8.8 I/O concurrency and Little's Law**

For a stable I/O subsystem:

\\[ L=\lambda W \\]

Where:

- \\(L\\) = average outstanding requests.
- \\(\lambda\\) = completion throughput.
- \\(W\\) = average request latency.

Assume:

\\[ \lambda=100,000\ IOPS \\]

\\[ W=200\ \mu s=0.0002s \\]

Then:

\\[ L=100,000\times0.0002=20 \\]

Approximately 20 concurrent outstanding operations are needed on average to sustain that throughput at the stated latency.

This is a relationship between measured steady-state quantities, not a guarantee that configuring queue depth 20 will produce 100,000 IOPS.

# **9. Concurrency and recovery interactions**

## **9.1 Concurrent page fetch**

Suppose two workers simultaneously request the same uncached page.

Without coordination:

```
Worker A: Page 42 absent → Read page 42
Worker B: Page 42 absent → Read page 42
```

The engine may perform duplicate I/O or create conflicting resident copies.

A coordinated buffer manager uses an in-flight page state.

DiskBuffer ManagerWorker BWorker ADiskBuffer ManagerWorker BWorker A#chatgpt-mermaid-\_r_2mg\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2mg\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2mg\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2mg\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_2mg\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mg\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2mg\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2mg\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2mg\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2mg\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2mg\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2mg\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2mg\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2mg\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2mg\_ p{margin:0;}#chatgpt-mermaid-\_r_2mg\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_2mg\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mg\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mg\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_2mg\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2mg\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_2mg\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_2mg\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_2mg\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_2mg\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2mg\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_2mg\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_2mg\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_2mg\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_2mg\_ .labelText,#chatgpt-mermaid-\_r_2mg\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_2mg\_ .loopText,#chatgpt-mermaid-\_r_2mg\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_2mg\_ .sectionTitle,#chatgpt-mermaid-\_r_2mg\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_2mg\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_2mg\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_2mg\_ .noteText,#chatgpt-mermaid-\_r_2mg\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_2mg\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_2mg\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_2mg\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_2mg\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_2mg\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_2mg\_ .actor-man circle,#chatgpt-mermaid-\_r_2mg\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_2mg\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_2mg\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_2mg\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2mg\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2mg\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2mg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mg\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2mg\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2mg\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2mg\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mg\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_2mg\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2mg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mg\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2mg\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2mg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mg\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2mg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mg\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Fetch page 42Reserve frame and mark loadingRead page 42Fetch page 42Wait for existing I/OPage dataMark validPinned pagePinned page

This is sometimes described as single-flight I/O coordination.

## **9.2 Eviction race**

Consider:

```
Worker A finds page 42 in frame 7.
Worker B evicts page 42.
Worker B installs page 99 in frame 7.
Worker A accesses frame 7.
```

Worker A could now interpret page 99 as page 42.

The buffer manager must coordinate page-table lookup and pin acquisition so that eviction cannot occur between those operations.

## **9.3 Dirty-page writeback race**

Suppose a background worker begins writing page 42.

Another worker modifies page 42 while the write is in progress.

If the background worker unconditionally marks the frame clean when its write completes, it may incorrectly discard knowledge of the newer modification.

One possible solution uses a generation counter.

```
Start flush:
    Snapshot generation = 10

Concurrent modification:
    Current generation = 11

Flush completes:
    10 != 11

Result:
    Page remains dirty
```

Production implementations can instead use content latches, writeback states, stable page images or related protocols.

## **9.4 Write-ahead logging requirement**

The most important durability rule is:

**The log records required to recover a page modification must be durable before the corresponding modified data page is written to persistent storage.**

For a page with page LSN \\(L_p\\):

\\[ DurableLogLSN\geq L_p \\]

before that page image is persisted, subject to the engine's recovery protocol.

\#chatgpt-mermaid-\_r_2mp\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2mp\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2mp\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2mp\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_2mp\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mp\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2mp\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2mp\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2mp\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2mp\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2mp\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2mp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2mp\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2mp\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2mp\_ p{margin:0;}#chatgpt-mermaid-\_r_2mp\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mp\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mp\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mp\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2mp\_ .label text,#chatgpt-mermaid-\_r_2mp\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mp\_ .node rect,#chatgpt-mermaid-\_r_2mp\_ .node circle,#chatgpt-mermaid-\_r_2mp\_ .node ellipse,#chatgpt-mermaid-\_r_2mp\_ .node polygon,#chatgpt-mermaid-\_r_2mp\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_2mp\_ .rough-node .label text,#chatgpt-mermaid-\_r_2mp\_ .node .label text,#chatgpt-mermaid-\_r_2mp\_ .image-shape .label,#chatgpt-mermaid-\_r_2mp\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2mp\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2mp\_ .rough-node .label,#chatgpt-mermaid-\_r_2mp\_ .node .label,#chatgpt-mermaid-\_r_2mp\_ .image-shape .label,#chatgpt-mermaid-\_r_2mp\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2mp\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2mp\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2mp\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2mp\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_2mp\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_2mp\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2mp\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2mp\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2mp\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_2mp\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_2mp\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mp\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mp\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2mp\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mp\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2mp\_ .icon-shape,#chatgpt-mermaid-\_r_2mp\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2mp\_ .icon-shape p,#chatgpt-mermaid-\_r_2mp\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_2mp\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2mp\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2mp\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2mp\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2mp\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_2mp\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2mp\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2mp\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2mp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mp\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2mp\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2mp\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2mp\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mp\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_2mp\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2mp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mp\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2mp\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2mp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mp\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2mp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mp\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2mp\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2mp\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2mp\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2mp\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_2mp\_ .node rect,#chatgpt-mermaid-\_r_2mp\_ .node circle,#chatgpt-mermaid-\_r_2mp\_ .node ellipse,#chatgpt-mermaid-\_r_2mp\_ .node polygon,#chatgpt-mermaid-\_r_2mp\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2mp\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2mp\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2mp\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2mp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2mp\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Modify page in memoryGenerate recovery log recordAssign page LSNPage becomes dirtyFlush requestedRequired WAL durable?Flush WAL firstWrite data pageNoYes

The exact ordering of in-memory changes and log construction is engine-specific. The essential invariant concerns persistence ordering.

## **9.5 STEAL and FORCE policies**

| Policy   | Meaning                                                                     |
| -------- | --------------------------------------------------------------------------- |
| STEAL    | An uncommitted transaction's modified page may be written to storage        |
| NO-STEAL | Uncommitted modifications are prevented from reaching persistent data pages |
| FORCE    | Relevant data pages are persisted as part of commit                         |
| NO-FORCE | Commit does not require all modified data pages to be persisted             |

**STEAL + FORCE**May require undo; less need for redo of committed page updates.

**STEAL + NO-FORCE**Flexible memory management; conventional recovery may require both undo and redo.

**NO-STEAL + FORCE**Restrictive memory and commit behavior.

**NO-STEAL + NO-FORCE**Avoids persistent uncommitted page changes but requires recovery of committed changes.

These are conceptual recovery-policy categories. PostgreSQL's MVCC and recovery architecture, for example, does not map to conventional ARIES undo processing in a simplistic one-to-one manner.

We will implement transaction management in Lesson 28 and recovery in Lesson 30.

MiniDB v0.4 will not yet claim transactional crash safety.

# **10. SQL Server buffer manager internals**

## **10.1 Architecture**

SQL Server's buffer manager operates within a broader SQLOS memory management architecture.

\#chatgpt-mermaid-\_r_2mq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2mq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2mq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2mq\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_2mq\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2mq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2mq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2mq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2mq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2mq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2mq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2mq\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2mq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2mq\_ p{margin:0;}#chatgpt-mermaid-\_r_2mq\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mq\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mq\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mq\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2mq\_ .label text,#chatgpt-mermaid-\_r_2mq\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mq\_ .node rect,#chatgpt-mermaid-\_r_2mq\_ .node circle,#chatgpt-mermaid-\_r_2mq\_ .node ellipse,#chatgpt-mermaid-\_r_2mq\_ .node polygon,#chatgpt-mermaid-\_r_2mq\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_2mq\_ .rough-node .label text,#chatgpt-mermaid-\_r_2mq\_ .node .label text,#chatgpt-mermaid-\_r_2mq\_ .image-shape .label,#chatgpt-mermaid-\_r_2mq\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2mq\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2mq\_ .rough-node .label,#chatgpt-mermaid-\_r_2mq\_ .node .label,#chatgpt-mermaid-\_r_2mq\_ .image-shape .label,#chatgpt-mermaid-\_r_2mq\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2mq\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2mq\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2mq\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2mq\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_2mq\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_2mq\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2mq\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2mq\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2mq\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_2mq\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_2mq\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mq\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mq\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2mq\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2mq\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2mq\_ .icon-shape,#chatgpt-mermaid-\_r_2mq\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2mq\_ .icon-shape p,#chatgpt-mermaid-\_r_2mq\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_2mq\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2mq\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2mq\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2mq\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2mq\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_2mq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2mq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2mq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2mq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2mq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2mq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2mq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mq\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_2mq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2mq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2mq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2mq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2mq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mq\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2mq\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2mq\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2mq\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2mq\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_2mq\_ .node rect,#chatgpt-mermaid-\_r_2mq\_ .node circle,#chatgpt-mermaid-\_r_2mq\_ .node ellipse,#chatgpt-mermaid-\_r_2mq\_ .node polygon,#chatgpt-mermaid-\_r_2mq\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2mq\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2mq\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2mq\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2mq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2mq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL Server Query ProcessorStorage EngineBuffer ManagerData and Index Page CacheRead-aheadLazy WriterCheckpoint ProcessingDatabase Data FilesLog ManagerTransaction Log FilesSQLOS Memory ManagementRecovery coordination

SQL Server's core implementation is proprietary. The architecture here is based on documented behavior and diagnostic interfaces rather than an asserted reconstruction of its private source code.

## **10.2 SQL Server page types**

The buffer pool can contain several kinds of database pages.

| Page type    | Purpose                                    |
| ------------ | ------------------------------------------ |
| Data page    | Table records                              |
| Index page   | B+ tree navigation and entries             |
| IAM          | Allocation-unit extent mapping             |
| PFS          | Page allocation and free-space information |
| GAM          | Extent allocation information              |
| SGAM         | Shared extent allocation information       |
| LOB pages    | Large-value storage                        |
| System pages | Database metadata and internal structures  |

SQL Server ordinary rowstore pages are 8 KiB.

## **10.3 Inspecting cached database pages**

Use `sys.dm_os_buffer_descriptors`.

```
SELECT
    DB_NAME(database_id) AS database_name,
    COUNT_BIG(*) AS cached_pages,
    COUNT_BIG(*) * 8.0 / 1024 AS cached_mb,
    SUM(
        CONVERT(BIGINT, is_modified)
    ) AS dirty_pages
FROM sys.dm_os_buffer_descriptors
GROUP BY database_id
ORDER BY cached_pages DESC;
```

Illustrative result:

| Database    | Cached pages | Cached MiB | Dirty pages |
| ----------- | ------------ | ---------- | ----------- |
| CoreBanking | 4,000,000    | 31,250     | 180,000     |
| Payments    | 1,200,000    | 9,375      | 45,000      |
| Reporting   | 800,000      | 6,250      | 2,000       |
| tempdb      | 400,000      | 3,125      | 20,000      |

These numbers are hypothetical.

The DMV provides a view of resident database pages, not a complete accounting of SQL Server process memory.

Scanning it on a large server can itself be expensive.

## **10.4 Inspect cached pages by object**

Run this in the target database:

```
SELECT
    OBJECT_SCHEMA_NAME(p.object_id) AS schema_name,
    OBJECT_NAME(p.object_id) AS object_name,
    i.name AS index_name,
    COUNT_BIG(*) AS cached_pages,
    COUNT_BIG(*) * 8.0 / 1024 AS cached_mb,
    SUM(
        CONVERT(BIGINT, b.is_modified)
    ) AS dirty_pages
FROM sys.dm_os_buffer_descriptors AS b
JOIN sys.allocation_units AS au
    ON b.allocation_unit_id =
       au.allocation_unit_id
JOIN sys.partitions AS p
    ON (
        au.type IN (1, 3)
        AND au.container_id = p.hobt_id
    )
    OR (
        au.type = 2
        AND au.container_id = p.partition_id
    )
JOIN sys.indexes AS i
    ON p.object_id = i.object_id
    AND p.index_id = i.index_id
WHERE b.database_id = DB_ID()
GROUP BY
    p.object_id,
    i.name
ORDER BY cached_pages DESC;
```

This maps eligible allocation units to table and index objects. It is not intended to classify every internal allocation type.

## **10.5 Lazy writer**

The lazy writer helps maintain reusable buffers under memory pressure.

Conceptually, it:

- Identifies replacement candidates.
- Writes eligible dirty pages when necessary.
- Makes reusable memory available.
- Responds to buffer availability and memory pressure.

SQL Server's behavior is more sophisticated than a single global FIFO or exact LRU queue.

## **10.6 Checkpoint processing**

SQL Server supports different checkpoint mechanisms, including automatic, indirect, manual and internal checkpoints.

Their behavior affects recovery time, writeback activity and storage utilization.

```
SELECT
    name,
    recovery_model_desc,
    target_recovery_time_in_seconds
FROM sys.databases;
```

A manual checkpoint in a development database:

```
CHECKPOINT;
```

A checkpoint is not a command to empty the buffer pool.

Cached clean pages can remain resident after checkpoint processing.

## **10.7 Read-ahead**

SQL Server can anticipate data and index pages needed by scans and other access patterns.

Use:

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT
    AccountId,
    SUM(Amount)
FROM dbo.LedgerEntries
GROUP BY AccountId;

SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

Illustrative output:

```
Table 'LedgerEntries'.

Scan count 1,
logical reads 120000,
physical reads 120,
read-ahead reads 118000.
```

| Counter           | Interpretation                                               |
| ----------------- | ------------------------------------------------------------ |
| Logical reads     | Page accesses through the data cache                         |
| Physical reads    | Pages read from disk through ordinary demand-read accounting |
| Read-ahead reads  | Pages placed into cache through read-ahead                   |
| LOB logical reads | Logical accesses to large-object storage                     |

Do not interpret physical reads alone as total storage activity while ignoring read-ahead.

Logical reads can include repeated access to the same page.

## **10.8 PAGEIOLATCH versus PAGELATCH**

This is one of the most important distinctions in SQL Server performance engineering.

**PAGEIOLATCH**

Waiting for page I/O-related synchronization.

**PAGELATCH**

Waiting for synchronization on an in-memory page.

| Wait type            | Typical investigation                             |
| -------------------- | ------------------------------------------------- |
| `PAGEIOLATCH_SH`     | Read I/O latency, excessive reads, cache pressure |
| `PAGEIOLATCH_EX`     | Exclusive page I/O-related latch waits            |
| `PAGELATCH_SH`       | Shared in-memory page contention                  |
| `PAGELATCH_EX`       | Exclusive in-memory page contention               |
| `WRITELOG`           | Transaction log flush latency                     |
| `RESOURCE_SEMAPHORE` | Query execution memory-grant pressure             |

Adding faster storage may help some PAGEIOLATCH problems.

It will not directly solve a hot in-memory B+ tree leaf causing PAGELATCH contention.

## **10.9 Page Life Expectancy**

Page Life Expectancy, or PLE, is a buffer residency indicator expressed in seconds.

It should not be treated as an exact measured lifetime for every cached page.

```
SELECT
    object_name,
    counter_name,
    instance_name,
    cntr_value
FROM sys.dm_os_performance_counters
WHERE counter_name = 'Page life expectancy';
```

0 s5K s10K s15K s20K s09:0009:1509:3009:4510:0010:1510:3010:4511:00

A sudden PLE collapse may indicate increased cache turnover.

Investigate it alongside workload changes, physical reads, memory availability, NUMA-node behavior and query latency.

The traditional fixed 300-second PLE threshold is not an appropriate universal target for modern servers.

## **10.10 Buffer manager performance counters**

```
SELECT
    object_name,
    counter_name,
    instance_name,
    cntr_value,
    cntr_type
FROM sys.dm_os_performance_counters
WHERE object_name LIKE '%Buffer Manager%'
  AND counter_name IN
  (
      'Buffer cache hit ratio',
      'Buffer cache hit ratio base',
      'Page life expectancy',
      'Page reads/sec',
      'Page writes/sec',
      'Lazy writes/sec',
      'Checkpoint pages/sec',
      'Free list stalls/sec',
      'Readahead pages/sec'
  );
```

Many rate counters require two samples and elapsed-time calculations when read directly through the DMV.

For a cumulative event counter:

\\[ Rate=\frac{Counter_2-Counter_1}{t_2-t_1} \\]

Ratio counters require their corresponding base counters and appropriate counter-type interpretation.

## **10.11 SQL Server memory configuration**

```
EXEC sys.sp_configure
    'show advanced options', 1;

RECONFIGURE;

EXEC sys.sp_configure
    'max server memory (MB)';

EXEC sys.sp_configure
    'min server memory (MB)';
```

`max server memory` controls memory managed by SQL Server's relevant memory-management subsystem. It is not a strict upper bound on every allocation made by the SQL Server process.

Reserve memory for:

- The operating system.
- Other processes.
- SQL Server allocations outside the configured limit.
- Backup and monitoring activity.
- High-availability infrastructure.
- Unexpected workload variation.

## **10.12 Inspect memory clerks**

```
SELECT
    type,
    SUM(pages_kb) / 1024.0 AS allocated_mb,
    SUM(virtual_memory_committed_kb)
        / 1024.0 AS virtual_committed_mb
FROM sys.dm_os_memory_clerks
GROUP BY type
ORDER BY allocated_mb DESC;
```

This helps distinguish data-page caching from other memory consumers.

Do not blindly sum different memory-accounting columns and assume they are nonoverlapping.

# **11. PostgreSQL shared buffer internals**

## **11.1 PostgreSQL memory architecture**

PostgreSQL uses a process-oriented architecture with shared memory and backend-local memory.

\#chatgpt-mermaid-\_r_2oh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2oh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2oh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2oh\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_2oh\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2oh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2oh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2oh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2oh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2oh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2oh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2oh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2oh\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2oh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2oh\_ p{margin:0;}#chatgpt-mermaid-\_r_2oh\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2oh\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2oh\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2oh\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2oh\_ .label text,#chatgpt-mermaid-\_r_2oh\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2oh\_ .node rect,#chatgpt-mermaid-\_r_2oh\_ .node circle,#chatgpt-mermaid-\_r_2oh\_ .node ellipse,#chatgpt-mermaid-\_r_2oh\_ .node polygon,#chatgpt-mermaid-\_r_2oh\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_2oh\_ .rough-node .label text,#chatgpt-mermaid-\_r_2oh\_ .node .label text,#chatgpt-mermaid-\_r_2oh\_ .image-shape .label,#chatgpt-mermaid-\_r_2oh\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2oh\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2oh\_ .rough-node .label,#chatgpt-mermaid-\_r_2oh\_ .node .label,#chatgpt-mermaid-\_r_2oh\_ .image-shape .label,#chatgpt-mermaid-\_r_2oh\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2oh\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2oh\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2oh\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2oh\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_2oh\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_2oh\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2oh\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2oh\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2oh\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_2oh\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_2oh\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2oh\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2oh\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2oh\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2oh\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2oh\_ .icon-shape,#chatgpt-mermaid-\_r_2oh\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2oh\_ .icon-shape p,#chatgpt-mermaid-\_r_2oh\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_2oh\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2oh\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2oh\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2oh\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2oh\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_2oh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2oh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2oh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2oh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2oh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2oh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2oh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2oh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2oh\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_2oh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2oh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2oh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2oh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2oh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2oh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2oh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2oh\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2oh\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2oh\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2oh\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2oh\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_2oh\_ .node rect,#chatgpt-mermaid-\_r_2oh\_ .node circle,#chatgpt-mermaid-\_r_2oh\_ .node ellipse,#chatgpt-mermaid-\_r_2oh\_ .node polygon,#chatgpt-mermaid-\_r_2oh\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2oh\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2oh\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2oh\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2oh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2oh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Backend Process 1Shared BuffersBackend Process 2Backend Process 3OS Filesystem CacheRelation FilesBackground WriterCheckpointerWAL WriterWAL FilesBackend-local work_memBackend-local work_mem

The shared buffer pool contains pages used by multiple PostgreSQL processes.

PostgreSQL commonly uses the operating system filesystem cache in addition to `shared_buffers`.

## **11.2 Buffer tag**

A PostgreSQL shared buffer must identify its relation storage location, fork and block number.

Conceptually:

```
struct BufferTag
{
    RelFileLocator locator;
    ForkNumber fork;
    BlockNumber block;
};
```

Relevant relation forks include:

| Fork | Purpose                                    |
| ---- | ------------------------------------------ |
| Main | Table or index contents                    |
| FSM  | Free Space Map                             |
| VM   | Visibility Map                             |
| Init | Initialization fork for unlogged relations |

A block number alone is not globally unique.

## **11.3 Buffer descriptor**

PostgreSQL buffer descriptors maintain information such as:

- Buffer tag.
- Reference count.
- Usage count.
- Validity and dirty flags.
- I/O state.
- Content synchronization state.

The implementation combines shared state with backend-local tracking to manage pins efficiently.

## **11.4 CLOCK-sweep replacement**

PostgreSQL uses a CLOCK-sweep-style replacement strategy.

Conceptually:

```
Loop:
    Select next candidate.

    If candidate is pinned:
        Skip.

    If usage_count > 0:
        Decrement usage_count.
        Continue.

    Otherwise:
        Candidate can be selected.
```

The ordinary usage count is bounded rather than increasing without limit.

This prevents historically popular pages from becoming permanently unevictable solely because they were referenced many times.

## **11.5 Buffer access strategies**

PostgreSQL uses specialized access strategies for certain bulk operations.

Examples include bulk reads, bulk writes and VACUUM-related access.

A bulk-read strategy can reuse a limited ring of shared buffers rather than continually displacing the ordinary shared-buffer working set.

The ring is not necessarily a permanently reserved, isolated physical partition. It is an access strategy that tracks and attempts to reuse selected shared buffers.

Exact ring sizes and implementation details are version-dependent.

## **11.6 PostgreSQL memory configuration**

```
SHOW shared_buffers;

SHOW effective_cache_size;

SHOW work_mem;

SHOW maintenance_work_mem;

SHOW huge_pages;
```

| Parameter              | Meaning                                         |
| ---------------------- | ----------------------------------------------- |
| `shared_buffers`       | PostgreSQL shared page-cache allocation         |
| `effective_cache_size` | Planner estimate of available caching           |
| `work_mem`             | Base memory limit for eligible query operations |
| `maintenance_work_mem` | Memory allowance for maintenance operations     |
| `huge_pages`           | Huge-page usage policy                          |

A particularly important distinction:

`effective_cache_size`**&#x20;does not allocate memory.**

It informs planner costing assumptions about available cache capacity.

Similarly, `work_mem` is not a single global per-server allocation. Multiple operations and parallel workers can consume memory independently.

## **11.7 Inspect shared buffers**

In a suitable development environment:

```
CREATE EXTENSION IF NOT EXISTS pg_buffercache;
```

```
SELECT
    usagecount,
    isdirty,
    COUNT(*) AS buffers
FROM pg_buffercache
WHERE relfilenode IS NOT NULL
GROUP BY usagecount, isdirty
ORDER BY usagecount, isdirty;
```

Inspect cached relations in the current database:

```
SELECT
    n.nspname AS schema_name,
    c.relname,
    COUNT(*) AS cached_buffers,
    pg_size_pretty(
        COUNT(*) *
        current_setting('block_size')::BIGINT
    ) AS cached_size,
    COUNT(*) FILTER (
        WHERE b.isdirty
    ) AS dirty_buffers
FROM pg_buffercache AS b
JOIN pg_class AS c
    ON pg_relation_filenode(c.oid) =
       b.relfilenode
JOIN pg_namespace AS n
    ON n.oid = c.relnamespace
JOIN pg_database AS d
    ON d.datname = current_database()
WHERE b.reldatabase = d.oid
  AND b.reltablespace =
      CASE
          WHEN c.reltablespace = 0
          THEN d.dattablespace
          ELSE c.reltablespace
      END
GROUP BY n.nspname, c.relname
ORDER BY cached_buffers DESC;
```

The extension provides diagnostic snapshots. Concurrent changes mean it should not be treated as a transactionally consistent inventory of every buffer.

## **11.8 Database cache statistics**

```
SELECT
    datname,
    blks_read,
    blks_hit,
    ROUND(
        100.0 * blks_hit /
        NULLIF(blks_hit + blks_read, 0),
        2
    ) AS shared_buffer_hit_pct
FROM pg_stat_database
WHERE datname IS NOT NULL;
```

`blks_read` counts blocks read through PostgreSQL's relevant statistics accounting.

A shared-buffer miss can still be satisfied by the OS filesystem cache.

Therefore:

\\[ SharedBufferMisses \neq PhysicalDeviceReads \\]

## **11.9 Relation-level I/O statistics**

```
SELECT
    schemaname,
    relname,
    heap_blks_read,
    heap_blks_hit,
    idx_blks_read,
    idx_blks_hit
FROM pg_statio_user_tables
ORDER BY
    heap_blks_read + idx_blks_read DESC;
```

For individual indexes:

```
SELECT
    schemaname,
    relname,
    indexrelname,
    idx_blks_read,
    idx_blks_hit
FROM pg_statio_user_indexes
ORDER BY idx_blks_read DESC;
```

Use interval differences rather than relying only on lifetime totals.

## **11.10 PostgreSQL I/O observability**

Modern PostgreSQL versions provide `pg_stat_io`.

Start with:

```
SELECT *
FROM pg_stat_io
ORDER BY backend_type, object, context;
```

Relevant dimensions can include:

- Backend type.
- I/O object.
- I/O context.
- Read and write operations.
- Hits and evictions.
- Buffer reuse.
- I/O timing.
- Synchronization activity.

The available columns differ across PostgreSQL releases, so inspect the actual view definition for the installed version.

## **11.11 Background writer versus checkpointer**

| Process           | Primary responsibility                      |
| ----------------- | ------------------------------------------- |
| Background writer | Clean selected dirty shared buffers         |
| Checkpointer      | Perform checkpoint-related persistence work |
| WAL writer        | Write WAL buffers according to its policies |
| Backend process   | Execute queries and perform required I/O    |
| Autovacuum worker | Vacuum and analyze relations                |

A backend can still need to write a dirty buffer itself when acquiring a reusable frame.

Background cleaning is intended to reduce that foreground burden.

## **11.12 PostgreSQL execution plan correlation**

```
EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    TIMING OFF
)
SELECT
    account_id,
    SUM(amount)
FROM ledger_entries
WHERE posting_time >=
      TIMESTAMP '2026-01-01'
GROUP BY account_id;
```

Illustrative output:

```
HashAggregate
  Buffers: shared hit=12000 read=80000
  -> Seq Scan on ledger_entries
       Buffers: shared hit=12000 read=80000
```

Do not add the parent and child buffer counts indiscriminately. PostgreSQL plan-node buffer accounting includes descendant activity.

Important categories:

| Category            | Meaning                                                 |
| ------------------- | ------------------------------------------------------- |
| `shared hit`        | Required block already in shared buffers                |
| `shared read`       | Block loaded into shared buffers                        |
| `shared dirtied`    | Previously clean shared block dirtied                   |
| `shared written`    | Shared block written by the backend                     |
| `local`             | Backend-local buffers, such as temporary relation pages |
| `temp read/written` | Temporary-file I/O for execution operations             |

Temporary-file I/O from a spilled sort is different from ordinary shared-buffer reads.

# **12. MySQL InnoDB buffer pool internals**

## **12.1 Architecture**

InnoDB uses a database-managed buffer pool for table and index pages.

\#chatgpt-mermaid-\_r_2qc\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2qc\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2qc\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2qc\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_2qc\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2qc\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2qc\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2qc\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2qc\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2qc\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2qc\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2qc\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2qc\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2qc\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2qc\_ p{margin:0;}#chatgpt-mermaid-\_r_2qc\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2qc\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2qc\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2qc\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2qc\_ .label text,#chatgpt-mermaid-\_r_2qc\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2qc\_ .node rect,#chatgpt-mermaid-\_r_2qc\_ .node circle,#chatgpt-mermaid-\_r_2qc\_ .node ellipse,#chatgpt-mermaid-\_r_2qc\_ .node polygon,#chatgpt-mermaid-\_r_2qc\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_2qc\_ .rough-node .label text,#chatgpt-mermaid-\_r_2qc\_ .node .label text,#chatgpt-mermaid-\_r_2qc\_ .image-shape .label,#chatgpt-mermaid-\_r_2qc\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2qc\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2qc\_ .rough-node .label,#chatgpt-mermaid-\_r_2qc\_ .node .label,#chatgpt-mermaid-\_r_2qc\_ .image-shape .label,#chatgpt-mermaid-\_r_2qc\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2qc\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2qc\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2qc\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2qc\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_2qc\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_2qc\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2qc\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2qc\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2qc\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_2qc\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_2qc\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2qc\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2qc\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2qc\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2qc\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2qc\_ .icon-shape,#chatgpt-mermaid-\_r_2qc\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_2qc\_ .icon-shape p,#chatgpt-mermaid-\_r_2qc\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_2qc\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2qc\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_2qc\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2qc\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2qc\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_2qc\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2qc\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2qc\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2qc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qc\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2qc\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2qc\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2qc\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qc\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_2qc\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2qc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qc\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2qc\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2qc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qc\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2qc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qc\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2qc\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2qc\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2qc\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2qc\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_2qc\_ .node rect,#chatgpt-mermaid-\_r_2qc\_ .node circle,#chatgpt-mermaid-\_r_2qc\_ .node ellipse,#chatgpt-mermaid-\_r_2qc\_ .node polygon,#chatgpt-mermaid-\_r_2qc\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2qc\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2qc\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2qc\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2qc\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2qc\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}MySQL SQL LayerInnoDB Storage EngineBuffer PoolPage Hash TableFree ListLRU ListFlush ListData and Index FramesTablespace FilesPage Cleaner ThreadsRedo Log SubsystemRedo Log FilesRecovery ordering

The free list, LRU list and flush list serve different purposes.

## **12.2 Buffer pool lists**

| Structure        | Responsibility                    |
| ---------------- | --------------------------------- |
| Page hash        | Locate resident pages             |
| Free list        | Identify available blocks         |
| LRU list         | Track replacement ordering        |
| Flush list       | Track dirty pages for persistence |
| Page descriptors | Track page identity and state     |

A dirty page may participate in both replacement-related and dirty-page-related structures.

The flush list is not simply another independent cache.

## **12.3 Midpoint insertion LRU**

InnoDB divides its LRU organization into young and old regions.

Newly read pages enter near the head of the old region rather than automatically receiving maximum recency protection.

Frequently reused pages can be promoted toward the young region.

Pages used only by a one-time scan are more likely to age out through the old region.

## **12.4 Old-block promotion controls**

```
SHOW VARIABLES LIKE 'innodb_old_blocks_pct';

SHOW VARIABLES LIKE 'innodb_old_blocks_time';
```

| Variable                 | Responsibility                                      |
| ------------------------ | --------------------------------------------------- |
| `innodb_old_blocks_pct`  | Approximate proportion of the old LRU region        |
| `innodb_old_blocks_time` | Time-related protection against premature promotion |

Common documented defaults are approximately 37% for the old region and 1,000 milliseconds for the old-block time setting. Verify the actual server configuration.

These parameters help prevent immediately repeated references during a scan from making all scanned pages appear valuable to the long-term cache.

## **12.5 Buffer pool size and instances**

```
SHOW VARIABLES LIKE 'innodb_buffer_pool_size';

SHOW VARIABLES LIKE 'innodb_buffer_pool_instances';

SHOW VARIABLES LIKE 'innodb_page_size';
```

Depending on version and configuration, InnoDB can organize a large buffer pool into multiple instances.

This can reduce contention on certain shared buffer-pool structures.

The instance configuration, sizing rules and defaults are version-dependent.

## **12.6 Global buffer pool statistics**

```
SHOW GLOBAL STATUS
WHERE Variable_name IN
(
    'Innodb_buffer_pool_read_requests',
    'Innodb_buffer_pool_reads',
    'Innodb_buffer_pool_pages_total',
    'Innodb_buffer_pool_pages_data',
    'Innodb_buffer_pool_pages_dirty',
    'Innodb_buffer_pool_pages_free',
    'Innodb_buffer_pool_wait_free',
    'Innodb_buffer_pool_pages_flushed',
    'Innodb_buffer_pool_read_ahead',
    'Innodb_buffer_pool_read_ahead_evicted'
);
```

An interval hit-ratio estimate is:

\\[ HitRatio\approx 1-\frac{\Delta Reads} {\Delta ReadRequests} \\]

Where:

- `Reads` represents logical read requests that could not be satisfied from the InnoDB buffer pool.
- `ReadRequests` represents logical read requests.

Use compatible samples and handle counter resets.

## **12.7 Inspect buffer pool instances**

```
SELECT *
FROM INFORMATION_SCHEMA.INNODB_BUFFER_POOL_STATS;
```

Useful fields can include:

- Pool size.
- Free buffers.
- Database pages.
- Modified database pages.
- Pending reads.
- Pending flush activity.
- Page read and write counters.
- Young and non-young page activity.

Use the installed MySQL version's schema for exact column names.

## **12.8 Dirty-page flushing**

InnoDB coordinates page cleaning with redo-log capacity, checkpoint progress, dirty-page thresholds and I/O capacity.

Inspect:

```
SHOW VARIABLES
WHERE Variable_name IN
(
    'innodb_io_capacity',
    'innodb_io_capacity_max',
    'innodb_max_dirty_pages_pct',
    'innodb_max_dirty_pages_pct_lwm',
    'innodb_adaptive_flushing',
    'innodb_redo_log_capacity'
);
```

`innodb_io_capacity` is an engine tuning input, not a hard measurement of the storage device's maximum IOPS.

Increasing it without considering actual device capacity and competing workloads can increase I/O interference.

## **12.9 Checkpoint age**

Conceptually:

\\[ CheckpointAge= CurrentLSN-CheckpointLSN \\]

A growing checkpoint age indicates an increasing distance between generated redo and the checkpoint position.

When redo capacity becomes constrained, InnoDB may need to increase flushing activity and potentially throttle foreground work.

This explains why an apparently memory-resident write workload can still experience storage-related stalls.

## **12.10 Buffer pool warm-up**

InnoDB supports buffer pool dump and load mechanisms.

```
SHOW VARIABLES LIKE
    'innodb_buffer_pool_dump_at_shutdown';

SHOW VARIABLES LIKE
    'innodb_buffer_pool_load_at_startup';
```

These mechanisms retain information about selected cached page identities and reload pages from persistent storage.

They do not persist an arbitrary RAM image containing uncommitted database state.

This is useful after planned restarts, particularly for systems with large working sets.

## **12.11 MySQL execution plan correlation**

```
EXPLAIN ANALYZE
SELECT
    AccountId,
    SUM(Amount)
FROM LedgerEntries
WHERE AccountId BETWEEN 1000 AND 2000
GROUP BY AccountId;
```

MySQL's execution plan output does not provide the same per-node shared-buffer accounting as PostgreSQL's `EXPLAIN (ANALYZE, BUFFERS)`.

Correlate execution plans with:

- Performance Schema statement statistics.
- InnoDB buffer pool counter deltas.
- File I/O statistics.
- Wait events.
- Operating system storage metrics.

Global buffer pool deltas can include concurrent sessions, so isolated experiments are preferable when attributing activity to a specific query.

# **13. Execution plan forensics and enterprise banking scenarios**

## **13.1 Cross-engine comparison**

| Characteristic               | SQL Server                                    | PostgreSQL                         | InnoDB                              |
| ---------------------------- | --------------------------------------------- | ---------------------------------- | ----------------------------------- |
| Main page cache              | Buffer pool                                   | Shared buffers                     | Buffer pool                         |
| Default page size            | 8 KiB                                         | 8 KiB                              | 16 KiB                              |
| Replacement approach         | Engine-specific aging and pressure management | CLOCK-sweep style                  | Modified LRU                        |
| Scan resistance              | Engine-specific                               | Bulk access strategies             | Old/young LRU regions               |
| Dirty-page management        | Lazy writer and checkpoints                   | Background writer and checkpointer | Page cleaners and adaptive flushing |
| OS cache relationship        | Platform-dependent I/O architecture           | Commonly significant               | Configurable I/O architecture       |
| Cache inspection             | Buffer descriptor DMV                         | pg_buffercache                     | InnoDB statistics                   |
| Plan-related page accounting | STATISTICS IO                                 | EXPLAIN BUFFERS                    | Correlated engine statistics        |

## **13.2 Cold cache versus warm cache**

A query can have the same execution plan but significantly different elapsed time.

0 ms1.5K ms3K ms4.5K msCold cachePartially warmWarm cache

Assume the query performs 100,000 logical page accesses.

| Metric                | Cold execution | Warm execution |
| --------------------- | -------------- | -------------- |
| Logical page accesses | 100,000        | 100,000        |
| Pages loaded          | 80,000         | 500            |
| Elapsed time          | 4,200 ms       | 180 ms         |

The example is hypothetical.

The warm execution is faster because fewer required pages need to be loaded, not because the logical query algorithm necessarily improved.

A robust optimization should reduce unnecessary logical work where possible, rather than relying entirely on cache residency.

## **13.3 Noncovering index lookup amplification**

Recall the B+ tree model from Lesson 23.

Assume 100,000 lookups, each requiring four clustered-tree page accesses.

\\[ LogicalPageVisits=400,000 \\]

At a 99% hit ratio:

\\[ ExpectedMisses=4,000 \\]

At a 90% hit ratio:

\\[ ExpectedMisses=40,000 \\]

Even if all pages are cached, 400,000 page visits still consume CPU and synchronization resources.

A covering index can reduce both the logical work and the risk of physical reads.

## **13.4 Scenario A — Payment authorization latency spike**

A bank observes a sudden increase in payment authorization latency.

Illustrative monitoring data:

0 ms150 ms300 ms450 ms600 ms09:0009:1509:3009:4510:0010:1510:3010:45

The investigation reveals:

| Signal               | Normal   | During incident |
| -------------------- | -------- | --------------- |
| Buffer hit ratio     | 99.95%   | 97.5%           |
| Page requests/sec    | 200,000  | 200,000         |
| Estimated misses/sec | 100      | 5,000           |
| Payment p99 latency  | 20 ms    | 480 ms          |
| Reporting scan       | Inactive | Active          |

The cache miss count increases by a factor of 50 despite the hit ratio remaining above 97%.

### **Investigation sequence**

Possible mitigations include reporting workload isolation, narrower reporting access paths, workload scheduling and appropriate memory sizing.

## **13.5 Scenario B — Dirty-page storm during settlement**

A settlement process performs millions of updates over a short period.

```
Transaction updates
        ↓
Dirty data and index pages
        ↓
Increasing checkpoint pressure
        ↓
High background write activity
        ↓
Storage queue growth
        ↓
Foreground read and log latency
```

The system may have an excellent buffer hit ratio while still experiencing poor performance.

Investigate:

| Signal                       | Possible explanation                        |
| ---------------------------- | ------------------------------------------- |
| Dirty-page count increasing  | Cleaning cannot keep pace                   |
| Foreground buffer stalls     | Insufficient reusable frames                |
| Checkpoint age increasing    | Persistence progress lagging                |
| Log flush latency increasing | Shared storage contention or log bottleneck |
| Read latency increasing      | Background writes competing with reads      |
| CPU utilization moderate     | Workload may be I/O-bound                   |

The solution is not automatically a larger buffer pool. More memory can absorb a temporary burst, but it cannot indefinitely compensate for an insufficient sustained persistence rate.

## **13.6 Scenario C — Hot-account contention**

A high-volume merchant account receives thousands of concurrent balance updates.

The account's data and index pages remain resident.

The buffer hit ratio approaches 100%.

Nevertheless, latency rises because many workers contend for the same logical account and physical pages.

Possible causes include:

- Transaction row locks.
- Key-range locks.
- Page-content latches.
- Last-page insertion contention.
- Serialization requirements imposed by financial invariants.

The correct engineering approach must distinguish memory residency from concurrency scalability.

A cache hit does not mean contention-free access.

## **13.7 Scenario D — Capacity planning for a banking database**

Suppose the estimated working sets are:

| Workload                    | Active page footprint |
| --------------------------- | --------------------- |
| Account and customer access | 12 GiB                |
| Payment processing          | 18 GiB                |
| Ledger indexes              | 24 GiB                |
| Settlement operations       | 16 GiB                |
| Overlap between workloads   | −10 GiB               |
| Combined active working set | 60 GiB                |

An approximate starting target with 20% additional capacity:

\\[ 60\times1.2=72\ GiB \\]

This is an illustrative sizing estimate, not a production configuration recommendation.

It excludes query execution memory, connection memory, operating system requirements, metadata and additional peak-workload headroom.

The final allocation should be validated using representative workload traces and measured miss-ratio curves.

# **14. MiniDB v0.4 — Implementing a persistent buffer pool in Python**

We will now extend MiniDB v0.3 into a database engine that caches persistent pages, tracks pins, supports write-back caching and implements configurable page replacement.

## **14.1 Implementation objectives**

| Capability                   | v0.3 | v0.4     |
| ---------------------------- | ---- | -------- |
| Persistent heap storage      | Yes  | Retained |
| Persistent B+ tree           | Yes  | Retained |
| Binary page checksums        | Yes  | Retained |
| Database-managed page cache  | No   | Added    |
| Page-table mapping           | No   | Added    |
| Pin and unpin                | No   | Added    |
| Dirty-page tracking          | No   | Added    |
| FIFO replacement             | No   | Added    |
| LRU replacement              | No   | Added    |
| CLOCK replacement            | No   | Added    |
| LRU-K replacement            | No   | Added    |
| Background flushing          | No   | Added    |
| Prefetching                  | No   | Basic    |
| Buffer statistics            | No   | Added    |
| Transactional crash recovery | No   | Deferred |

## **14.2 Architecture**

The implementation uses a generic multi-file page cache and a concrete adapter for the Lesson 23 `IndexStore` interface.

The heap can be integrated through the same page-cache abstraction once its disk-manager interface is adapted. We will not assume unverified details of the Lesson 22 heap implementation.

## **14.3 Project structure**

```
minidb/
├── row_codec.py
├── slotted_page.py
├── disk_manager.py
├── heap_table.py
├── btree_node.py
├── index_store.py
├── bplus_tree.py
├── indexed_table.py
│
├── page_file.py
├── buffer_pool.py
├── buffered_index_store.py
├── background_flusher.py
├── benchmark_buffer_pool.py
│
└── tests/
    ├── test_storage.py
    ├── test_bplus_tree.py
    └── test_buffer_pool.py
```

## **14.4 Design decisions and limitations**

For this educational version:

- Pages remain 4,096 bytes.
- The buffer pool supports multiple registered files.
- A global reentrant mutex protects frame metadata.
- Each frame has a separate content mutex.
- Page I/O is synchronous.
- Replacement policies are configurable.
- The background flusher writes eligible unpinned pages.
- The prefetch interface performs synchronous speculative reads.
- No concurrent structural B+ tree modification is supported.
- WAL, transactional atomicity and crash recovery remain deferred.

The coarse-grained synchronization intentionally favors correctness and readability over production scalability.

## **14.5 Implement the page-file abstraction**

Create `page_file.py`.

```
import osimport threadingfrom pathlib import PathPAGE_SIZE = 4096class PageFile:    def __init__(self, filename):        self.path = Path(filename)        self.path.touch(exist_ok=True)        self._file = open(            self.path,            "r+b",            buffering=0        )        self._lock = threading.RLock()        if self.path.stat().st_size % PAGE_SIZE:            self._file.close()            raise ValueError(                "File contains an incomplete page"            )    @property    def page_count(self):        with self._lock:
```

### **Important distinction**

`write_page()` transfers bytes to the operating system through the file interface.

`sync()` requests persistence through `fsync()`.

They are deliberately separate operations so that multiple page writes can be grouped before synchronization.

Neither operation alone provides multi-page transactional atomicity.

## **14.6 Implement frame descriptors**

Create `buffer_pool.py`.

Begin with the core data structures.

```
from dataclasses import dataclass, fieldfrom collections import dequefrom contextlib import contextmanagerfrom typing import NamedTupleimport threadingfrom page_file import PAGE_SIZE, PageFileclass BufferPoolFull(Exception):    passclass PageKey(NamedTuple):    file_id: str    page_id: int@dataclassclass Frame:    frame_id: int    key: PageKey | None = None    data: bytearray = field(        default_factory=lambda: bytearray(PAGE_SIZE)    )    pin_count: int = 0    dirty: bool = False    usage_count: int = 0
```

A `PageKey` combines file identity and page number.

This prevents a collision between:

```
PageKey("accounts", 42)PageKey("ledger", 42)
```

Although both pages have the same numerical page ID, they belong to different persistent files.

## **14.7 Implement buffer pool statistics**

Add:

```
@dataclassclass BufferStats:    requests: int = 0    hits: int = 0    misses: int = 0    file_reads: int = 0    file_writes: int = 0    evictions: int = 0    dirty_evictions: int = 0    flushes: int = 0    prefetch_requests: int = 0    prefetch_loads: int = 0    prefetch_hits: int = 0    allocation_failures: int = 0    @property    def hit_ratio(self):        if self.requests == 0:            return 0.0        return self.hits / self.requests
```

These counters distinguish demand requests from speculative prefetching.

`file_reads` and `file_writes` represent calls to our file abstraction, not verified physical device IOPS.

## **14.8 Implement the buffer pool constructor**

```
class BufferPool:    def __init__(        self,        capacity,        policy="CLOCK",        lru_k=2    ):        if capacity <= 0:            raise ValueError(                "Capacity must be positive"            )        policy = policy.upper()        if policy not in {            "FIFO",            "LRU",            "CLOCK",            "LRU-K"        }:            raise ValueError(                "Unsupported replacement policy"            )        if lru_k <= 0:            raise ValueError(                "K must be positive"            )        self.capacity = capacity        self.policy = policy        self.lru_k = lru_k
```

The file registry gives the buffer pool a way to resolve a persistent page identity to the correct backing file.

Do not access a registered file's page contents independently while it is managed by the cache. Doing so could create inconsistent cached and persistent copies.

## **14.9 Implement replacement metadata**

```
    def _touch(self, frame):        self.timestamp += 1        frame.last_access = self.timestamp        frame.usage_count = min(            frame.usage_count + 1,            5        )        frame.history.append(            self.timestamp        )        while len(frame.history) > self.lru_k:            frame.history.popleft()
```

This records:

- Latest access time for LRU.
- Bounded usage count for CLOCK.
- Recent reference history for LRU-K.

Our LRU-K version retains only resident-page history. A more advanced implementation could maintain a bounded nonresident history table.

## **14.10 Implement victim selection**

```
    def _choose_victim(self):        candidates = [            frame            for frame in self.frames            if (                frame.key is not None                and frame.pin_count == 0            )        ]        if not candidates:            self.stats.allocation_failures += 1            raise BufferPoolFull(                "All resident frames are pinned"            )        if self.policy == "FIFO":            return min(                candidates,                key=lambda f: f.loaded_at            )        if self.policy == "LRU":            return min(                candidates,                key=lambda f: f.last_access            )        if self.policy == "LRU-K":            def rank(frame):
```

### **Complexity**

| Policy | This implementation             | Possible optimized implementation |
| ------ | ------------------------------- | --------------------------------- |
| FIFO   | O(B) candidate search           | Queue-based                       |
| LRU    | O(B) candidate search           | Hash map and linked list          |
| CLOCK  | Bounded sweep with capped usage | Incremental CLOCK hand            |
| LRU-K  | O(B) candidate search           | Priority structures               |

Here \\(B\\) is the number of frames.

Our implementation prioritizes transparent algorithms. A production buffer pool with millions of frames should not repeatedly construct a complete candidate list.

## **14.11 Implement dirty-page flushing**

```
    def _flush_frame(self, frame):        if frame.key is None:            return False        if not frame.dirty:            return False        if frame.pin_count != 0:            raise RuntimeError(                "Cannot flush a pinned frame"            )        page_file = self.files[            frame.key.file_id        ]        page_file.write_page(            frame.key.page_id,            bytes(frame.data)        )        self.stats.file_writes += 1        frame.dirty = False        self.stats.flushes += 1        return True
```

Because the global pool mutex is held by callers of this method and pinned frames are excluded, the educational implementation prevents concurrent page modifications during writeback.

The dirty flag is cleared after the page-file write succeeds.

At this point the bytes may still reside in the operating system cache. Explicit synchronization is handled separately.

A production database would also coordinate page LSNs with the WAL subsystem.

## **14.12 Implement frame acquisition and eviction**

```
    def _acquire_frame(self):        if self.free_frames:            frame_id = self.free_frames.popleft()            return self.frames[frame_id]        victim = self._choose_victim()        if victim.dirty:            self._flush_frame(victim)            self.stats.dirty_evictions += 1        del self.page_table[victim.key]        self.stats.evictions += 1        victim.key = None        victim.pin_count = 0        victim.dirty = False        victim.usage_count = 0        victim.loaded_at = 0        victim.last_access = 0        victim.history.clear()        return victim
```

The old page-table entry is removed only after any required writeback succeeds.

If the write fails, the old page remains mapped and dirty.

## **14.13 Implement page fetch**

```
    def _fetch(        self,        key,        prefetch=False    ):        with self._lock:            self._ensure_open()            if key.file_id not in self.files:                raise KeyError(key.file_id)            if prefetch:                self.stats.prefetch_requests += 1            else:                self.stats.requests += 1            frame_id = self.page_table.get(key)            if frame_id is not None:                frame = self.frames[frame_id]                if prefetch:                    self.stats.prefetch_hits += 1                else:                    self.stats.hits += 1                    frame.pin_count += 1
```

### **Fetch invariants**

After a successful demand fetch:

\\[ PinCount\geq1 \\]

The page-table entry must map to exactly one valid resident frame.

The frame must contain the requested page's bytes.

The global mutex remains held throughout file reading in this implementation. This avoids duplicate loading races but serializes unrelated page requests.

A production engine would normally reserve the frame, mark it as loading, release appropriate metadata locks and coordinate waiters through an I/O completion mechanism.

## **14.14 Implement unpinning**

```
    def _unpin(        self,        frame,        dirty=False    ):        with self._lock:            if frame.pin_count <= 0:                raise RuntimeError(                    "Pin count underflow"                )            if dirty:                frame.dirty = True            frame.pin_count -= 1
```

Unpinning does not automatically evict the page.

It simply allows replacement once the final pin has been released.

## **14.15 Implement a safe page guard**

A page guard is preferable to requiring every caller to manually balance fetch and unpin operations.

```
    @contextmanager    def page(        self,        key,        write=False    ):        frame = self._fetch(key)        try:            with frame.latch:                if write:                    view = memoryview(                        frame.data                    )                else:                    view = memoryview(                        frame.data                    ).toreadonly()                try:                    yield view                finally:                    view.release()        finally:            self._unpin(
```

Usage:

```
with pool.page(    PageKey("accounts", 10)) as data:    record_bytes = bytes(data)
```

Writable access:

```
with pool.page(    PageKey("accounts", 10),    write=True) as data:    data[100:104] = b"ABCD"
```

The context manager ensures that exceptions do not normally leak pins.

Writable guards conservatively mark the page dirty even if no bytes were changed.

A caller must not retain the returned view or a derived view beyond the guard's lifetime.

## **14.16 Implement allocation**

```
    def allocate_page(self, file_id):        with self._lock:            self._ensure_open()            page_id = self.files[                file_id            ].allocate_page()            return PageKey(                file_id,                page_id            )
```

This implementation immediately extends the backing file with a zero-filled page.

Allocation does not yet use a persistent free-page map.

Page reuse and recovery-safe allocation are future improvements.

## **14.17 Implement prefetching**

```
    def prefetch(        self,        key,        allow_eviction=False    ):        with self._lock:            self._ensure_open()            if (                key not in self.page_table                and not self.free_frames                and not allow_eviction            ):                return False            self._fetch(                key,                prefetch=True            )            return True
```

By default, speculative prefetching does not evict a resident page.

This conservative policy limits cache pollution but also restricts prefetch opportunities when the pool is full.

The implementation is synchronous. An asynchronous read-ahead worker would require an I/O request queue and explicit in-flight page states.

## **14.18 Implement flushing and synchronization**

```
    def flush_page(        self,        key,        sync=False    ):        with self._lock:            self._ensure_open()            frame_id = self.page_table.get(key)            if frame_id is None:                return False            frame = self.frames[frame_id]            if frame.pin_count > 0:                return False            changed = self._flush_frame(frame)            if sync:                self.files[                    key.file_id                ].sync()            return changed    def flush_some(        self,        limit=16,        sync=False    ):
```

The `flush_all()` method does not silently ignore dirty pinned pages.

This avoids falsely reporting a complete flush when some dirty pages could not be persisted.

## **14.19 Implement diagnostics and shutdown**

```
    def snapshot(self):        with self._lock:            self._ensure_open()            return {                "capacity": self.capacity,                "resident": len(                    self.page_table                ),                "free": len(                    self.free_frames                ),                "pinned_frames": sum(                    f.pin_count > 0                    for f in self.frames                ),                "dirty_frames": sum(                    f.dirty                    for f in self.frames                ),                "requests": self.stats.requests,                "hits": self.stats.hits,                "misses": self.stats.misses,                "hit_ratio": self.stats.hit_ratio,                "file_reads": self.stats.file_reads,
```

The buffer pool owns its registered `PageFile` objects and closes them during shutdown.

The integrity checker verifies frame-management invariants, not database page checksums or B+ tree structure. Those checks remain the responsibility of the corresponding page codecs and index implementation.

## **14.20 Implement background flushing**

Create `background_flusher.py`.

```
import threadingclass BackgroundFlusher:    def __init__(        self,        pool,        interval=0.25,        batch_size=32,        dirty_threshold=0.25    ):        if interval <= 0:            raise ValueError("Invalid interval")        if batch_size <= 0:            raise ValueError("Invalid batch size")        if not 0 <= dirty_threshold <= 1:            raise ValueError("Invalid threshold")        self.pool = pool        self.interval = interval        self.batch_size = batch_size        self.dirty_threshold = dirty_threshold        self.stop_event = threading.Event()        self.thread = None        self.error = None
```

This worker periodically checks the dirty-page ratio.

If the threshold is exceeded, it flushes a limited batch.

Unlike a production adaptive flusher, it does not consider redo generation rate, checkpoint age, storage latency or dirty-page age.

It must be stopped before closing the buffer pool.

## **14.21 Integrate the Lesson 23 persistent B+ tree**

The existing `BPlusTree` class expects a store with:

```
store.root_idstore.max_keysstore.read(page_id)store.write(node)store.allocate(node)store.set_root(page_id)store.page_count
```

We can preserve this interface while replacing direct file access with buffered access.

Create `buffered_index_store.py`.

```
import structimport zlibfrom btree_node import (    BTreeNode,    CorruptIndexError,    MAX_PHYSICAL_KEYS)from index_store import (    SUPER_MAGIC,    FORMAT_VERSION,    SUPER_HEADER,    SUPER_CHECKSUM_OFFSET)from buffer_pool import PageKeyfrom page_file import PAGE_SIZE
```

Implement the adapter:

```
class BufferedIndexStore:    def __init__(        self,        pool,        file_id,        max_keys=128    ):        if not 3 <= max_keys <= MAX_PHYSICAL_KEYS:            raise ValueError(                "Invalid node capacity"            )        self.pool = pool        self.file_id = file_id        self.max_keys = max_keys        self.root_id = 0        self.read_count = 0        self.write_count = 0        if self.page_count == 0:            self.pool.allocate_page(                self.file_id            )            root = self.allocate(                BTreeNode(                    page_id=0,                    is_leaf=True
```

Implement superblock persistence:

```
    def _save_superblock(self):        raw = bytearray(PAGE_SIZE)        SUPER_HEADER.pack_into(            raw,            0,            SUPER_MAGIC,            FORMAT_VERSION,            self.root_id,            self.max_keys,            0        )        checksum = zlib.crc32(raw)        struct.pack_into(            "<I",            raw,            SUPER_CHECKSUM_OFFSET,            checksum        )        self._write_raw(0, raw)        self.write_count += 1    def _load_superblock(        self,        expected_max_keys    ):        raw = self._read_raw(0)        self.read_count += 1
```

Implement node operations:

```
    def read(self, page_id):        if not 1 <= page_id < self.page_count:            raise CorruptIndexError(                "Invalid node page"            )        raw = self._read_raw(page_id)        self.read_count += 1        node = BTreeNode.from_bytes(raw)        if node.page_id != page_id:            raise CorruptIndexError(                "Page identity mismatch"            )        if len(node.keys) > self.max_keys:            raise CorruptIndexError(                "Node exceeds capacity"            )        return node    def write(self, node):        if not 1 <= node.page_id < self.page_count:            raise ValueError(                "Unallocated node page"            )        if len(node.keys) > self.max_keys:            raise ValueError(                "Node exceeds capacity"            )
```

The existing Lesson 23 B+ tree algorithm does not need to change for ordinary single-threaded operation.

### **Why this abstraction matters**

Before:

```
node = disk_store.read(page_id)
```

After:

```
node = buffered_store.read(page_id)
```

The query-facing tree interface remains stable.

The storage access mechanism changes underneath it.

This is an example of separating database algorithms from page persistence and caching policies.

## **14.22 Run MiniDB v0.4**

```
from pathlib import Pathfrom tempfile import TemporaryDirectoryfrom page_file import PageFilefrom buffer_pool import BufferPoolfrom buffered_index_store import (    BufferedIndexStore)from bplus_tree import BPlusTreewith TemporaryDirectory() as directory:    filename = (        Path(directory) / "accounts.idx"    )    with BufferPool(        capacity=64,        policy="CLOCK"    ) as pool:        pool.register_file(            "accounts",            PageFile(filename)        )        store = BufferedIndexStore(            pool,            "accounts",            max_keys=128        )
```

Expected behavior:

- The B+ tree remains structurally valid.
- Repeated searches produce buffer hits.
- Index contents survive a clean shutdown and reopen.
- Changing the replacement policy does not change the persistent index format.

The implementation and expected results are supplied as educational code; they have not been executed in this response.

## **14.23 Important durability limitation**

MiniDB v0.4 introduces write-back caching but still lacks WAL.

Consider a root split:

```
1. Allocate new right leaf.
2. Modify original leaf.
3. Allocate new root.
4. Update superblock.
5. Flush some dirty pages.
6. Unexpected process or system failure.
```

The persistent file may contain only a subset of these changes.

The resulting tree may be inconsistent even if every individually persisted page has a valid checksum.

**Page checksums detect certain corruption. They do not guarantee atomic multi-page updates.**

MiniDB v0.4 is suitable for educational experiments, not real financial transaction storage.

## **14.24 Automated implementation tests**

Create `tests/test_buffer_pool.py`.

```
import pytestfrom page_file import PageFilefrom buffer_pool import (    BufferPool,    BufferPoolFull,    PageKey)def create_pool(    tmp_path,    capacity=3,    policy="CLOCK",    pages=10):    page_file = PageFile(        tmp_path / "test.db"    )    for _ in range(pages):        page_file.allocate_page()    pool = BufferPool(        capacity=capacity,        policy=policy    )    pool.register_file(        "test",        page_file    )    return pool
```

### **Test cache hits**

```
def test_cache_hit(tmp_path):    with create_pool(tmp_path) as pool:        key = PageKey("test", 1)        with pool.page(key):            pass        with pool.page(key):            pass        assert pool.stats.requests == 2        assert pool.stats.hits == 1        assert pool.stats.misses == 1        assert pool.stats.file_reads == 1        assert pool.validate()
```

### **Test pin protection**

```
def test_pinned_page_not_evicted(tmp_path):    with create_pool(        tmp_path,        capacity=1    ) as pool:        with pool.page(            PageKey("test", 1)        ):            with pytest.raises(BufferPoolFull):                with pool.page(                    PageKey("test", 2)                ):                    pass        with pool.page(            PageKey("test", 2)        ):            pass        assert pool.validate()
```

### **Test dirty-page eviction**

```
def test_dirty_eviction(tmp_path):    with create_pool(        tmp_path,        capacity=1    ) as pool:        with pool.page(            PageKey("test", 1),            write=True        ) as data:            data[0:4] = b"TEST"        with pool.page(            PageKey("test", 2)        ):            pass        assert pool.stats.dirty_evictions == 1        with pool.page(            PageKey("test", 1)        ) as data:            assert bytes(data[0:4]) == b"TEST"
```

### **Test write coalescing**

```
def test_write_coalescing(tmp_path):    with create_pool(tmp_path) as pool:        key = PageKey("test", 1)        for i in range(100):            with pool.page(                key,                write=True            ) as data:                data[0] = i        assert pool.stats.file_writes == 0        pool.flush_all()        assert pool.stats.file_writes == 1
```

### **Test exception-safe unpinning**

```
def test_exception_releases_pin(tmp_path):    with create_pool(tmp_path) as pool:        with pytest.raises(ValueError):            with pool.page(                PageKey("test", 1)            ):                raise ValueError("Test error")        assert (            pool.snapshot()["pinned_frames"]            == 0        )
```

### **Test clean-shutdown persistence**

```
def test_persistence(tmp_path):    filename = tmp_path / "test.db"    with create_pool(tmp_path) as pool:        with pool.page(            PageKey("test", 1),            write=True        ) as data:            data[0:5] = b"HELLO"    with BufferPool(3) as pool:        pool.register_file(            "test",            PageFile(filename)        )        with pool.page(            PageKey("test", 1)        ) as data:            assert bytes(data[0:5]) == b"HELLO"
```

### **Test all replacement policies**

```
@pytest.mark.parametrize(    "policy",    [        "FIFO",        "LRU",        "CLOCK",        "LRU-K"    ])def test_replacement_policy(    tmp_path,    policy):    with create_pool(        tmp_path,        capacity=3,        policy=policy    ) as pool:        for page_id in [            1, 2, 3, 4, 1, 5, 2, 6        ]:            with pool.page(                PageKey("test", page_id)            ):                pass            assert pool.validate()        assert pool.snapshot()["resident"] <= 3
```

### **Test concurrent access**

```
from concurrent.futures import (    ThreadPoolExecutor)def test_concurrent_page_updates(tmp_path):    with create_pool(tmp_path) as pool:        key = PageKey("test", 1)        def increment():            for _ in range(100):                with pool.page(                    key,                    write=True                ) as data:                    value = int.from_bytes(                        data[0:8],                        "little"                    )                    data[0:8] = (                        value + 1                    ).to_bytes(                        8,                        "little"                    )        with ThreadPoolExecutor(            max_workers=4        ) as executor:
```

This tests serialized page-content modifications through the page guard. It does not establish that concurrent B+ tree insertion is safe.

### **Test buffered B+ tree persistence**

```
from buffered_index_store import (    BufferedIndexStore)from bplus_tree import BPlusTreedef test_buffered_btree(tmp_path):    filename = tmp_path / "tree.idx"    with BufferPool(        capacity=8    ) as pool:        pool.register_file(            "index",            PageFile(filename)        )        store = BufferedIndexStore(            pool,            "index",            max_keys=4        )        tree = BPlusTree(store)        for key in range(100):            tree.insert(key, (1, key))        assert tree.validate()["entries"] == 100        assert pool.validate()
```

Run the tests:

```
python -m pip install pytest

python -m pytest -v
```

These tests are provided for implementation verification in your development environment. They are not a knowledge assessment.

# **15. Practical laboratories and production engineering**

## **Lab 01 — Compare replacement algorithms**

Create `benchmark_buffer_pool.py`.

```
import randomfrom pathlib import Pathfrom tempfile import TemporaryDirectoryfrom page_file import PageFilefrom buffer_pool import (    BufferPool,    PageKey)def run_trace(    filename,    trace,    capacity,    policy,    total_pages):    page_file = PageFile(filename)    for _ in range(total_pages):        page_file.allocate_page()    with BufferPool(        capacity=capacity,        policy=policy    ) as pool:        pool.register_file(            "benchmark",            page_file        )
```

Generate three workloads.

```
rng = random.Random(42)TOTAL_PAGES = 10000REQUESTS = 100000# Uniform random accessuniform_trace = [    rng.randrange(TOTAL_PAGES)    for _ in range(REQUESTS)]# Hot/cold workload:# 90% of accesses target 100 hot pages.hot_cold_trace = [    rng.randrange(100)    if rng.random() < 0.9    else rng.randrange(100, TOTAL_PAGES)    for _ in range(REQUESTS)]# Mixed OLTP and reporting scansmixed_trace = []for _ in range(20):    mixed_trace.extend(        rng.randrange(100)        for _ in range(5000)    )
```

Run each policy against identical traces.

```
with TemporaryDirectory() as directory:    base = Path(directory)    workloads = {        "uniform": uniform_trace,        "hot_cold": hot_cold_trace,        "mixed": mixed_trace    }    for name, trace in workloads.items():        for policy in [            "FIFO",            "LRU",            "CLOCK",            "LRU-K"        ]:            stats = run_trace(                filename=base / (                    f"{name}_{policy}.db"                ),                trace=trace,                capacity=256,                policy=policy,                total_pages=TOTAL_PAGES            )            print(                name,                policy,
```

### **Expected workload characteristics**

| Workload                   | Expected observation                                       |
| -------------------------- | ---------------------------------------------------------- |
| Uniform random             | Limited benefit from recency when accesses are independent |
| Hot/cold                   | Reuse-aware policies can retain popular pages              |
| Sequential scan            | High compulsory misses                                     |
| Mixed workload             | Ordinary LRU may suffer scan pollution                     |
| Repeated small working set | High hit ratio after initial warm-up                       |

For uniform independent access across 10,000 pages with 256 resident frames, the approximate steady-state hit probability of a nonanticipating cache is:

\\[ h\approx\frac{256}{10000} =2.56\\% \\]

The hot/cold workload has a very different reference distribution, despite using the same total database size.

## **Lab 02 — Build a cache miss-ratio curve**

Reuse the previous benchmark with several capacities.

```
capacities = [    32,    64,    128,    256,    512,    1024,    2048]
```

Record:

```
capacity
policy
requests
hits
misses
hit_ratio
file_reads
evictions
elapsed_time
```

An illustrative result might resemble:

LRUCLOCKLRU-K

0%25%50%75%100%326412825651210242048

These values are synthetic examples, not benchmark results.

The objective is to discover the point of diminishing returns for the actual workload.

A capacity increase from 64 to 128 frames might be far more valuable than an increase from 1,024 to 2,048 frames.

## **Lab 03 — B+ tree cold and warm lookup performance**

Extend the buffered index benchmark.

```
import randomimport timefrom buffer_pool import BufferStatsrng = random.Random(42)keys = [    rng.randrange(10000)    for _ in range(10000)]def benchmark_searches(    tree,    pool,    keys):    # Run only while other workers are inactive.    pool.stats = BufferStats()    started = time.perf_counter()    for key in keys:        tree.search(key)    elapsed = (        time.perf_counter() - started    )    return {        "elapsed_seconds": elapsed,
```

Compare:

```
first = benchmark_searches(    tree,    pool,    keys)second = benchmark_searches(    tree,    pool,    keys)print("First pass:", first)print("Second pass:", second)
```

For a genuinely cold MiniDB buffer pool, reopen the persisted index using a new pool before the first pass.

This clears the application-managed cache but does not necessarily clear the operating system filesystem cache.

Measure both logical page requests and file-interface reads.

## **Lab 04 — Write-back versus immediate persistence**

Use one page and modify it repeatedly.

```
from buffer_pool import PageKeykey = PageKey("test", 0)for i in range(10000):    with pool.page(        key,        write=True    ) as data:        data[0:8] = i.to_bytes(            8,            "little"        )pool.flush_all()print(pool.snapshot())
```

Compare against:

```
for i in range(10000):    with pool.page(        key,        write=True    ) as data:        data[0:8] = i.to_bytes(            8,            "little"        )    pool.flush_page(        key,        sync=True    )
```

The theoretical page-write count for the first experiment is one, assuming no other flushing or eviction occurs.

The second performs 10,000 page writes and synchronization requests.

Immediate page persistence

# **10,000 page writes**

Deferred write-back

# **1 page write**

Idealized repeated modification of one resident page. Transaction durability requirements are deliberately excluded.

This experiment demonstrates why production database engines separate transaction-log persistence from data-page writeback.

## **Lab 05 — SQL Server cold and warm cache investigation**

Use an isolated development instance.

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT
    AccountId,
    SUM(Amount)
FROM dbo.LedgerEntries
GROUP BY AccountId;
```

Execute the query again and compare:

| Metric                | First execution | Second execution |
| --------------------- | --------------- | ---------------- |
| Logical reads         | Measure         | Measure          |
| Physical reads        | Measure         | Measure          |
| Read-ahead reads      | Measure         | Measure          |
| CPU time              | Measure         | Measure          |
| Elapsed time          | Measure         | Measure          |
| Actual execution plan | Inspect         | Inspect          |

For controlled experiments, SQL Server provides:

```
CHECKPOINT;

DBCC DROPCLEANBUFFERS;
```

**Do not execute this cache-clearing experiment on a production or shared database server.** It can disrupt unrelated workloads.

`DBCC DROPCLEANBUFFERS` removes eligible clean buffers. It does not guarantee that storage-controller or operating system caches are cold.

Also, do not confuse it with:

```
DBCC FREEPROCCACHE;
```

The latter affects cached execution plans rather than serving as the ordinary data-buffer clearing mechanism.

## **Lab 06 — SQL Server file I/O latency**

```
SELECT
    DB_NAME(v.database_id) AS database_name,

    mf.name AS file_name,

    v.num_of_reads,

    v.num_of_writes,

    v.io_stall_read_ms,

    v.io_stall_write_ms,

    CAST(
        1.0 * v.io_stall_read_ms /
        NULLIF(v.num_of_reads, 0)
        AS DECIMAL(18, 2)
    ) AS avg_read_ms,

    CAST(
        1.0 * v.io_stall_write_ms /
        NULLIF(v.num_of_writes, 0)
        AS DECIMAL(18, 2)
    ) AS avg_write_ms

FROM sys.dm_io_virtual_file_stats(
    NULL,
    NULL
) AS v

JOIN sys.master_files AS mf

    ON v.database_id = mf.database_id

    AND v.file_id = mf.file_id;
```

The displayed averages are cumulative.

For an incident interval, capture two samples:

\\[ AverageReadLatency= \frac{\Delta ReadStallMilliseconds} {\Delta ReadOperations} \\]

Correlate the result with PAGEIOLATCH waits and the number of pages accessed by the relevant execution plans.

High PAGEIOLATCH waits can result from excessive I/O demand, high I/O latency or both.

## **Lab 07 — PostgreSQL buffer residency and prewarming**

Create a laboratory relation.

```
CREATE TABLE buffer_lab
(
    id BIGINT PRIMARY KEY,
    customer_id BIGINT NOT NULL,
    payload TEXT
);
```

```
INSERT INTO buffer_lab
SELECT
    i,
    i % 10000,
    repeat('X', 200)
FROM generate_series(
    1,
    1000000
) AS i;
```

Create an index:

```
CREATE INDEX ix_buffer_lab_customer
ON buffer_lab(customer_id);

ANALYZE buffer_lab;
```

Execute:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT *
FROM buffer_lab
WHERE customer_id = 500;
```

Repeat the query.

Inspect differences in shared hits, shared reads and elapsed time.

### **Prewarming**

```
CREATE EXTENSION IF NOT EXISTS pg_prewarm;
```

```
SELECT pg_prewarm(
    'ix_buffer_lab_customer',
    'buffer'
);
```

`pg_prewarm` can load relation blocks using supported prewarming modes.

Prewarming a relation larger than available cache capacity may displace other useful pages.

It should be applied to a known working set, not indiscriminately to every relation.

## **Lab 08 — PostgreSQL scan interference**

Open two database sessions.

**Session A — transactional lookup**

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT *
FROM buffer_lab
WHERE id = 500;
```

**Session B — analytical scan**

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT
    customer_id,
    COUNT(*)
FROM buffer_lab
GROUP BY customer_id;
```

Repeat Session A while Session B executes.

Observe:

- Transactional lookup latency.
- Shared-buffer residency.
- OS cache behavior.
- Storage throughput.
- CPU competition.
- Bulk-access strategy activity where observable.

PostgreSQL's bulk-read strategies may limit shared-buffer pollution. They cannot eliminate all CPU, memory-bandwidth and storage interference.

## **Lab 09 — MySQL buffer pool workload profiling**

Capture the initial counters:

```
SHOW GLOBAL STATUS
WHERE Variable_name IN
(
    'Innodb_buffer_pool_reads',
    'Innodb_buffer_pool_read_requests',
    'Innodb_buffer_pool_pages_dirty',
    'Innodb_buffer_pool_wait_free'
);
```

Execute a representative workload:

```
SELECT
    AccountId,
    SUM(Amount)
FROM LedgerEntries
GROUP BY AccountId;
```

Capture the counters again.

Suppose the measured interval produces:

| Counter           | Delta     |
| ----------------- | --------- |
| Read requests     | 1,000,000 |
| Buffer pool reads | 25,000    |
| Wait-free events  | 50        |

The estimated hit ratio is:

\\[ 1-\frac{25000}{1000000} =97.5\\% \\]

Investigate the wait-free events alongside dirty-page counts and flushing activity.

Global counter differences should be interpreted cautiously when other sessions are active.

## **Lab 10 — Enterprise banking mixed-workload simulation**

Model a production-style workload with:

| Workload               | Request distribution |
| ---------------------- | -------------------- |
| Payment authorization  | 50%                  |
| Account balance lookup | 25%                  |
| Customer queries       | 10%                  |
| Ledger insertion       | 10%                  |
| Reconciliation scans   | 5%                   |

The request distribution alone is not sufficient to estimate resource consumption.

A reconciliation query representing 5% of requests may consume 80% of total page accesses.

Instrument the workload by class.

```
from collections import defaultdictworkload_metrics = defaultdict(    lambda: {        "requests": 0,        "hits": 0,        "misses": 0    })
```

For a sequential benchmark, attribute buffer-counter differences to the current workload.

For concurrent execution, use per-operation instrumentation rather than subtracting shared global counters.

### **Example resource distribution**

Request share

Page-access share

0%20%40%60%80%PaymentsBalancesCustomersLedger writesReconciliation

This is a hypothetical workload model.

It demonstrates why query counts alone are insufficient for capacity planning.

## **15.11 Production troubleshooting decision tree**

## **15.12 Cross-engine diagnostic matrix**

| Problem                 | SQL Server                    | PostgreSQL                             | MySQL InnoDB                             |
| ----------------------- | ----------------------------- | -------------------------------------- | ---------------------------------------- |
| Cache occupancy         | Buffer descriptors            | pg_buffercache                         | Buffer pool statistics                   |
| Cache hit ratio         | Buffer manager counters       | pg_stat_database                       | InnoDB status counters                   |
| Relation cache activity | Allocation-unit mapping       | pg_statio views                        | Engine and Performance Schema statistics |
| Query page access       | STATISTICS IO                 | EXPLAIN BUFFERS                        | Correlated counters                      |
| Memory pressure         | PLE, free-list stalls         | Evictions, reuse, OS memory            | Wait-free events                         |
| Dirty-page pressure     | Modified buffers, lazy writes | pg_stat_io and checkpointer statistics | Dirty pages and flush statistics         |
| I/O latency             | File stats, PAGEIOLATCH       | I/O timing and wait events             | Performance Schema file I/O              |
| In-memory contention    | PAGELATCH                     | Buffer-related wait events             | InnoDB synchronization waits             |
| Execution memory        | Memory grants                 | work_mem and spills                    | Execution buffers and temporary tables   |

## **15.13 Common buffer pool anti-patterns**

| Anti-pattern                                   | Consequence                           | Preferred approach                       |
| ---------------------------------------------- | ------------------------------------- | ---------------------------------------- |
| Allocate nearly all RAM to the buffer pool     | OS or execution-memory pressure       | Reserve measured headroom                |
| Optimize only global hit ratio                 | Critical-query problems remain hidden | Measure per-workload latency and reads   |
| Assume logical reads are disk reads            | Incorrect I/O diagnosis               | Separate logical and physical activity   |
| Assume cache hits are free                     | CPU and latch overhead ignored        | Reduce access amplification              |
| Flush every modified page                      | Excessive write amplification         | Coordinated write-back and WAL           |
| Never flush until eviction                     | Foreground latency spikes             | Background cleaning                      |
| Evict pinned frames                            | Incorrect page access or corruption   | Enforce pin invariants                   |
| Use exact LRU everywhere                       | Potential metadata contention         | Evaluate CLOCK or scalable alternatives  |
| Admit every scan page as hot                   | Cache pollution                       | Scan-resistant policies                  |
| Clear production caches for benchmarking       | Workload disruption                   | Use isolated environments                |
| Treat effective_cache_size as allocated RAM    | Incorrect PostgreSQL sizing           | Understand planner semantics             |
| Treat max server memory as total process limit | Incorrect SQL Server sizing           | Account for other allocations            |
| Increase memory to solve lock contention       | Unnecessary cost                      | Diagnose logical and physical contention |
| Treat checksums as transaction recovery        | Persistent structural inconsistency   | Implement WAL and recovery               |

## **15.14 Production readiness checklist**

### **Buffer pool production readiness**

0/16

Measure working-set size by workload class

Establish cold-cache and warm-cache baselines

Measure logical reads separately from storage activity

Collect interval-based cache statistics

Identify scan-induced cache pollution

Inspect dirty-page accumulation and flushing rates

Correlate checkpoint activity with transaction latency

Monitor storage latency and queue depth

Reserve memory for execution operators and the OS

Investigate NUMA-local memory behavior where applicable

Distinguish page latches from transaction locks

Validate read-ahead effectiveness

Benchmark representative mixed workloads

Verify restart and cache warm-up behavior

Validate transaction-log and data-page persistence ordering

Test failure handling and recovery procedures

&#x20;Copy checklist

# **16. Engineering decisions, references and lesson conclusion**

## **16.1 Replacement policy decision matrix**

| Workload                             | Suitable starting policy            | Reason                                  |
| ------------------------------------ | ----------------------------------- | --------------------------------------- |
| Small educational database           | CLOCK                               | Simple bounded metadata                 |
| Small single-threaded cache          | LRU                                 | Straightforward recency behavior        |
| High-concurrency page cache          | CLOCK variants                      | Lower recency-list maintenance overhead |
| Repeated OLTP access                 | LRU-K                               | Recognizes repeated references          |
| Mixed OLTP and large scans           | 2Q, ARC or scan-specific strategies | Protects established working sets       |
| Rapidly changing access distribution | Adaptive policies                   | Adjusts recency-frequency balance       |
| Offline trace analysis               | OPT                                 | Theoretical lower bound on misses       |

These are starting points for custom engine design. SQL Server, PostgreSQL and InnoDB do not generally expose a configuration switch for selecting any arbitrary textbook replacement algorithm.

## **16.2 Architecture Decision Record**

### **ADR-DB-024 — Introduce a database-managed buffer pool**

| Attribute                  | Decision                                                                |
| -------------------------- | ----------------------------------------------------------------------- |
| Status                     | Accepted for educational MiniDB v0.4 design                             |
| Context                    | MiniDB v0.3 repeatedly reads index pages and synchronizes modifications |
| Decision                   | Introduce a generic page cache with write-back behavior                 |
| Default replacement policy | CLOCK                                                                   |
| Alternative policies       | FIFO, LRU, resident-history LRU-K                                       |
| Page identity              | File identifier plus page number                                        |
| Synchronization            | Global metadata mutex and per-frame content mutex                       |
| Persistence                | Explicit flush and synchronization                                      |
| Recovery                   | Deferred to WAL and recovery lesson                                     |

### **Positive consequences**

The design reduces repeated file reads, supports write coalescing, provides a reusable storage abstraction and introduces instrumentation for memory-management experiments.

### **Negative consequences**

It increases implementation complexity, introduces dirty-page management requirements and creates new failure modes involving pins, eviction, writeback and persistence ordering.

The current coarse-grained synchronization also limits concurrency scalability.

### **Future improvements**

## **16.3 Official SQL Server references**

| Topic                | Reference                                                                                                                                                                                   |
| -------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Memory architecture  | [Memory management architecture guide](https://learn.microsoft.com/en-us/sql/relational-databases/memory-management-architecture-guide?utm_source=chatgpt.com)                              |
| Page architecture    | [Pages and extents architecture guide](https://learn.microsoft.com/en-us/sql/relational-databases/pages-and-extents-architecture-guide?utm_source=chatgpt.com)                              |
| Buffer inspection    | [sys.dm_os_buffer_descriptors](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-buffer-descriptors-transact-sql?utm_source=chatgpt.com) |
| Buffer counters      | [SQL Server Buffer Manager object](https://learn.microsoft.com/en-us/sql/relational-databases/performance-monitor/sql-server-buffer-manager-object?utm_source=chatgpt.com)                  |
| Memory configuration | [Server memory configuration options](https://learn.microsoft.com/en-us/sql/database-engine/configure-windows/server-memory-server-configuration-options?utm_source=chatgpt.com)            |
| Checkpoints          | [Database checkpoints](https://learn.microsoft.com/en-us/sql/relational-databases/logs/database-checkpoints-sql-server?utm_source=chatgpt.com)                                              |
| Query I/O            | [SET STATISTICS IO](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-statistics-io-transact-sql?utm_source=chatgpt.com)                                                           |
| File latency         | [sys.dm_io_virtual_file_stats](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-io-virtual-file-stats-transact-sql?utm_source=chatgpt.com) |

SQL Server's private storage-engine source code is unavailable for direct investigation. Use documented interfaces and controlled behavioral experiments.

## **16.4 Official PostgreSQL references**

| Topic                | Reference                                                                                                       |
| -------------------- | --------------------------------------------------------------------------------------------------------------- |
| Memory configuration | [Resource consumption](https://www.postgresql.org/docs/18/runtime-config-resource.html?utm_source=chatgpt.com)  |
| Monitoring           | [Monitoring database activity](https://www.postgresql.org/docs/18/monitoring-stats.html?utm_source=chatgpt.com) |
| Buffer inspection    | [pg_buffercache](https://www.postgresql.org/docs/18/pgbuffercache.html?utm_source=chatgpt.com)                  |
| Cache prewarming     | [pg_prewarm](https://www.postgresql.org/docs/18/pgprewarm.html?utm_source=chatgpt.com)                          |
| Execution plans      | [Using EXPLAIN](https://www.postgresql.org/docs/18/using-explain.html?utm_source=chatgpt.com)                   |
| WAL                  | [Write-ahead logging](https://www.postgresql.org/docs/18/wal-intro.html?utm_source=chatgpt.com)                 |

### **PostgreSQL source-code investigation**

Repository: [postgres/postgres](https://github.com/postgres/postgres?utm_source=chatgpt.com)

```
src/backend/storage/buffer/
├── README
├── bufmgr.c
├── freelist.c
├── buf_table.c
└── localbuf.c

src/backend/postmaster/
├── bgwriter.c
└── checkpointer.c

src/include/storage/
├── bufmgr.h
└── buf_internals.h
```

Recommended investigation sequence:

| Source file       | Study objective                      |
| ----------------- | ------------------------------------ |
| `README`          | Buffer management design             |
| `bufmgr.c`        | Page fetching, pinning and writeback |
| `freelist.c`      | Replacement and access strategies    |
| `buf_table.c`     | Shared-buffer mapping                |
| `buf_internals.h` | Descriptor state and synchronization |
| `localbuf.c`      | Backend-local buffer management      |
| `bgwriter.c`      | Background cleaning                  |
| `checkpointer.c`  | Checkpoint processing                |

Use the source branch corresponding to your installed PostgreSQL release because implementation details evolve.

## **16.5 Official MySQL InnoDB references**

| Topic                     | Reference                                                                                                                                          |
| ------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------- |
| Buffer pool architecture  | [InnoDB buffer pool](https://dev.mysql.com/doc/refman/8.4/en/innodb-buffer-pool.html?utm_source=chatgpt.com)                                       |
| Buffer pool configuration | [Configuring the InnoDB buffer pool](https://dev.mysql.com/doc/refman/8.4/en/innodb-buffer-pool-configuration.html?utm_source=chatgpt.com)         |
| Scan resistance           | [Making the buffer pool scan resistant](https://dev.mysql.com/doc/refman/8.4/en/innodb-performance-midpoint_insertion.html?utm_source=chatgpt.com) |
| Flushing                  | [Configuring buffer pool flushing](https://dev.mysql.com/doc/refman/8.4/en/innodb-buffer-pool-flushing.html?utm_source=chatgpt.com)                |
| Read-ahead                | [Configuring InnoDB read-ahead](https://dev.mysql.com/doc/refman/8.4/en/innodb-performance-read_ahead.html?utm_source=chatgpt.com)                 |
| Warm-up                   | [Saving and restoring buffer pool state](https://dev.mysql.com/doc/refman/8.4/en/innodb-preload-buffer-pool.html?utm_source=chatgpt.com)           |

### **InnoDB source-code investigation**

Repository: [mysql/mysql-server](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)

```
storage/innobase/buf/
├── buf0buf.cc
├── buf0lru.cc
├── buf0flu.cc
├── buf0rea.cc
└── buf0dump.cc

storage/innobase/include/
├── buf0buf.h
├── buf0lru.h
└── buf0flu.h
```

| Source file   | Study objective                 |
| ------------- | ------------------------------- |
| `buf0buf.cc`  | Core buffer pool operations     |
| `buf0lru.cc`  | LRU replacement and free blocks |
| `buf0flu.cc`  | Dirty-page flushing             |
| `buf0rea.cc`  | Page reads and read-ahead       |
| `buf0dump.cc` | Buffer pool dump and load       |
| `buf0buf.h`   | Buffer pool structures          |

The documentation links and source paths are provided for further study. Their current contents have not been independently revalidated in this lesson.

## **16.6 Foundational research papers**

| Research                                                                                                  | Contribution                                      |
| --------------------------------------------------------------------------------------------------------- | ------------------------------------------------- |
| Belady — *A Study of Replacement Algorithms for a Virtual-Storage Computer* (1966)                        | Optimal replacement and cache algorithm analysis  |
| Mattson et al. — *Evaluation Techniques for Storage Hierarchies* (1970)                                   | Stack algorithms and storage hierarchy evaluation |
| O'Neil, O'Neil and Weikum — *The LRU-K Page Replacement Algorithm for Database Disk Buffering* (1993)     | Historical reuse-aware replacement                |
| Johnson and Shasha — *2Q: A Low Overhead High Performance Buffer Management Replacement Algorithm* (1994) | Low-overhead scan-resistant replacement           |
| Megiddo and Modha — *ARC: A Self-Tuning, Low Overhead Replacement Cache* (2003)                           | Adaptive recency-frequency balancing              |
| Mohan et al. — *ARIES* (1992)                                                                             | WAL-based recovery and persistence coordination   |
| Graefe — *Modern B-Tree Techniques* (2011)                                                                | B-tree engineering and storage interactions       |

## **16.7 Complete buffer pool mental model**

The most important principles from Lesson 24 are:

1. A buffer pool manages persistent page residency, not merely arbitrary cached objects.
2. A page identity is different from a reusable memory frame.
3. Pins protect residency; latches protect physical contents; locks protect transactional correctness.
4. Cache replacement determines how memory is shared among competing access patterns.
5. A high cache hit ratio does not guarantee low latency or efficient execution.
6. Large scans can interfere with transactional working sets.
7. Write-back caching reduces data-page write amplification but requires recovery coordination.
8. Background flushing helps keep dirty-page persistence off foreground query critical paths.
9. Logical reads, file-interface reads and physical device reads are different measurements.
10. Database performance must be evaluated across the execution engine, buffer pool, operating system and storage hardware.

## **16.8 MiniDB v0.4 implementation status**

| Subsystem                             | Status in lesson design                    |
| ------------------------------------- | ------------------------------------------ |
| Generic multi-file page cache         | Implemented                                |
| Fixed-size frames                     | Implemented                                |
| Page-table mapping                    | Implemented                                |
| Pin and unpin                         | Implemented                                |
| Page guards                           | Implemented                                |
| FIFO                                  | Implemented                                |
| LRU                                   | Implemented                                |
| CLOCK                                 | Implemented                                |
| LRU-K                                 | Simplified resident-history implementation |
| Dirty-page eviction                   | Implemented                                |
| Write-back caching                    | Implemented                                |
| Background flushing                   | Basic implementation                       |
| Prefetching                           | Synchronous implementation                 |
| B+ tree integration                   | Implemented through adapter                |
| Heap buffer integration               | Deferred adapter                           |
| 2Q and ARC                            | Theory covered                             |
| Asynchronous I/O                      | Deferred                                   |
| Concurrent B+ tree structural updates | Deferred                                   |
| WAL and crash recovery                | Deferred                                   |

The Python implementation is educational and has not been executed or independently tested in this response. The benchmark charts are illustrative, not measured results. In particular, clean-shutdown persistence should not be confused with transactional crash safety.

# **Master roadmap progress**

## **Phase 02 — Advanced Database Internals Engineering**

Phase 02 lesson position

**4 / 12 — 33.3%**

Lesson 21 — Database Engine Source Code & Architecture

Lesson 22 — Physical Row & Page Internals

Lesson 23 — Advanced B-Tree Implementation

Lesson 24 — Buffer Pool Implementation

Current

Lesson 25 — Query Execution Engine Implementation

Next

Lesson 26 — Query Optimizer Implementation

Lesson 27 — Advanced Cardinality Estimation

Lesson 28 — Transaction Manager & MVCC Internals

Lesson 29 — Lock Manager & Latch Internals

Lesson 30 — WAL, Redo, Undo & Recovery Implementation

Lesson 31 — Database CPU & Hardware Optimization

Lesson 32 — Build a Mini Relational Database Engine

# **Next lesson**

## **Lesson 25 — Query Execution Engine Implementation**

**MiniDB v0.5 — Relational Operators, Iterator Execution & Vectorized Processing**

We have now covered three fundamental storage-engine layers: persistent pages, B+ tree indexes and buffer management.

The next step is to implement the execution engine that consumes these storage structures.

### **Planned coverage**

| Module                   | Topics                                                       |
| ------------------------ | ------------------------------------------------------------ |
| Execution architecture   | Volcano model, iterators, pull and push execution            |
| Physical operators       | Table Scan, Index Scan, Filter, Project                      |
| Join implementation      | Nested Loop, Hash Join, Merge Join                           |
| Aggregation              | Hash Aggregate, Stream Aggregate                             |
| Sorting                  | In-memory sort, external merge sort                          |
| Materialization          | Spool, temporary results and blocking operators              |
| Pipelines                | Pipeline breakers, streaming and backpressure                |
| Vectorized execution     | Batch processing, selection vectors, columnar batches        |
| Memory management        | Operator memory budgets, spilling and buffer integration     |
| Parallel execution       | Workers, exchange operators and partitioning                 |
| SQL Server internals     | Row mode, batch mode and physical operators                  |
| PostgreSQL internals     | Executor nodes, tuple slots and expression evaluation        |
| MySQL internals          | Iterator executor and storage-engine interfaces              |
| Mathematical foundations | Operator complexity, cardinality and I/O cost                |
| Python implementation    | MiniDB v0.5 relational execution engine                      |
| Enterprise banking       | Ledger aggregation, reconciliation joins and payment queries |
| Practical laboratories   | Operator benchmarking and execution-plan correlation         |

Start Lesson 25 — Query Execution Engine Implementation&#x20;
