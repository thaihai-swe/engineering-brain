---
status: learning
tags: [databases, database-internals, storage-engine, row-page-internals]
updated: 2026-12
---

# Lesson 22 — Advanced Database Internals Engineering

**Physical Row & Page Internals: Slotted Pages, Tuple Headers, Overflow Storage & Row Versions**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Field | Value |
| --- | --- |
| Current learning phase | Phase 02 — Advanced Database Internals Engineering |
| Lesson | Lesson 22 |
| Master curriculum progress | 21 / 104 lessons covered |
| Database platforms | SQL Server 2022 / 2025, PostgreSQL 18, MySQL 8.4 LTS (InnoDB) |
| Implementation languages | Python 3, C# / .NET, C and C++ source investigation |
| Phase capstone project | Build a mini relational database engine — Lessons 21–32 |

## Part I — Fundamental theory and terminology

### 1. From query pipelines to physical bytes on disk

In Lesson 21, we built **MiniDB v0.1**, a SQL frontend and pull-based iterator engine operating over Python dictionaries stored in memory. Every query ultimately crossed the storage boundary to fetch rows, yet the rows themselves had no physical representation: no byte offsets, no fixed-size pages, no checksums, no alignment rules, and no durability.

In production relational databases, **the physical layout of rows and pages determines the lower bound of I/O, CPU cache efficiency, buffer-pool density, lock/latch contention, and crash safety**. Execution plans cannot overcome a storage layout that wastes 40% of every 8 KiB page on alignment padding, dead tuples, or forwarding pointers.

#### 1.1 Phase 02 learning roadmap

| Lesson | Topic | Mini-engine component |
| --- | --- | --- |
| 21 | Database Engine Architecture | SQL frontend, logical planning, optimizer, executor |
| **22** | **Physical Row & Page Internals** | **Binary rows, slotted pages, overflow storage, checksums** |
| 23 | Advanced B-Tree Implementation | Persistent indexes, page splits, latching |
| 24 | Buffer Pool Implementation | Page cache, pinning, eviction, dirty-page flushing |
| 25 | Query Execution Engine Implementation | Advanced physical operators |
| 26 | Query Optimizer Implementation | Memo, transformation rules, join enumeration |
| 27 | Advanced Cardinality Estimation | Histograms and statistical models |
| 28 | Transaction Manager Internals | Transaction state and MVCC |
| 29 | Lock Manager & Latch Internals | Concurrent access control |
| 30 | WAL, Redo, Undo & Recovery | Logging and crash recovery |
| 31 | CPU & Hardware Optimization | Cache locality and vectorized processing |
| 32 | Build a Mini Relational Database Engine | Complete integration |

#### 1.2 Lesson 22 learning objectives

By the end of this lesson, you should be able to:

1. Decode the exact byte-level layout of a **slotted page** (header, line-pointer/slot array, free space, tuple payloads, special space) and explain why bidirectional growth enables stable Record IDs (`RID` / `ctid`).
2. Compute exact **row size**, **alignment padding**, **rows per page**, **usable page density**, and **overflow thresholds** across SQL Server 2022/2025, PostgreSQL 18, and MySQL 8.4 LTS (InnoDB).
3. Distinguish **out-of-place MVCC tuple storage** (PostgreSQL heap + HOT chains) from **in-place update with undo logs** (InnoDB clustered index + rollback pointers) and **row-versioning pointers** (SQL Server 14-byte version tag / ADR persistent version store).
4. Explain **overflow / off-page storage** (`ROW_OVERFLOW_DATA` / `LOB_DATA` in SQL Server, **TOAST** in PostgreSQL, **off-page LOB** in InnoDB `DYNAMIC` vs `COMPACT`).
5. Navigate the relevant PostgreSQL 18 and MySQL 8.4 LTS InnoDB source files for page headers, tuple headers, and record encoding.
6. Implement **MiniDB v0.2** — a disk-backed binary row serializer, 8 KiB slotted page manager with CRC32 checksums, in-page compaction, overflow page chains, and forwarding pointers.

### 2. Core physical storage terminology

| Term | Definition |
| --- | --- |
| **Page (Block)** | The atomic unit of disk I/O, buffer-pool caching, checksum verification, and physical latching (typically 8 KiB in SQL Server and PostgreSQL, 16 KiB in InnoDB). |
| **Extent / Segment** | Contiguous allocation group of pages used to amortize space-management metadata (e.g., 8 contiguous 8 KiB pages = 64 KiB extent in SQL Server; 64 contiguous 16 KiB pages = 1 MiB extent in InnoDB). |
| **Slotted Page** | A page layout where a **slot array** (line pointers / offset array) grows from one end while variable-length **tuple payloads** grow from the opposite end toward the middle free space. |
| **RID / CTID (Tuple Identifier)** | A physical address `(page_id, slot_id)` uniquely locating a tuple within a file. Indirection through `slot_id` allows the engine to move a tuple's bytes inside the page without breaking external index pointers. |
| **Tuple / Row Record** | The serialized binary representation of a single table row, consisting of a **tuple header**, optional **null bitmap**, fixed-length columns, and variable-length column metadata and payloads. |
| **Alignment Padding** | Unused zero bytes inserted between columns so that multi-byte CPU types (`int32`, `int64`, `double`) start on memory addresses divisible by their alignment boundary (4 or 8 bytes). |
| **In-Page Compaction (Defragmentation)** | Re-packing all live tuples tightly toward one end of the page to coalesce fragmented free holes into a single contiguous free region without changing any `slot_id`. |
| **Forwarding Pointer (Forwarded Record)** | A stub left in the original `(page_id, slot_id)` pointing to a new `(target_page_id, target_slot_id)` when a heap row grows too large to fit on its original page (SQL Server heaps). |
| **HOT (Heap-Only Tuple)** | A PostgreSQL optimization where an `UPDATE` writes the new row version on the **same page** without modifying any indexed column, avoiding new index entries and linking old-to-new versions via `t_ctid`. |
| **Overflow / TOAST / Off-Page LOB** | Mechanism for storing oversized variable-length attributes in separate pages while keeping a compact pointer inside the main row. |
| **Fillfactor** | Percentage of each page filled during initial load or index rebuild, leaving reserved free space (`100 - fillfactor`) for future row expansion or same-page HOT updates. |
| **Torn Page** | A partial write where a crash occurs mid-flush so that some 512-byte or 4 KiB OS/disk sectors reflect the new page image while others retain the old image. |

### 3. Why fixed-size pages exist

Relational storage engines do not read or write individual rows directly from disk. Operating systems, filesystems, NVMe SSDs, and RAID controllers operate on fixed-size blocks (512-byte logical sectors, 4 KiB physical pages/erase blocks).

Fixed-size database pages solve four foundational engineering problems simultaneously:

1. **Uniform buffer-pool frames:** Every frame in the buffer pool has the exact same size (`PAGE_SIZE`), eliminating external memory fragmentation in RAM.
2. **Direct byte-offset addressing:** Locating page $P$ inside a data file requires only a single multiplication: $\text{file\_offset} = P \times \text{PAGE\_SIZE}$.
3. **Bounded checksum and recovery granularity:** Each page carries a single **Log Sequence Number (LSN)** and a single **checksum**, enabling atomic torn-page detection and idempotent WAL redo (`page.lsn >= record.lsn`).
4. **Spatial locality and I/O amortization:** Reading one 8 KiB page pulls dozens to hundreds of neighboring rows into RAM in a single storage round-trip.

### 4. Row-oriented (NSM) versus columnar (DSM) and PAX layouts

Before examining byte layouts, classify the three classical page-organization models:

| Layout | Full Name | Storage Pattern | Best Workload | Production Examples |
| --- | --- | --- | --- | --- |
| **NSM** | N-ary Storage Model (row store) | All columns of a row stored contiguously inside a page | OLTP point lookups, inserts, updates | SQL Server heap/B-tree, PostgreSQL heap, InnoDB B-tree |
| **DSM** | Decomposition Storage Model (column store) | Each column stored in separate pages/segments | Analytical scans, aggregations, high compression | SQL Server Columnstore, ClickHouse, Parquet |
| **PAX** | Partition Attributes Across | Within a single page, rows are partitioned into column mini-pages | Hybrid OLTP/OLAP cache locality | DuckDB row groups, Arrow/Parquet row groups |

Lesson 22 focuses deeply on **NSM slotted-page row storage**, which underpins virtually all OLTP transactional tables in SQL Server, PostgreSQL, and MySQL InnoDB.

---

## Part II — Mathematical foundations, assumptions and calculations

### 5. Page capacity and row density model

Let $P$ be the page size in bytes (e.g., $8192$ bytes for SQL Server / PostgreSQL, $16384$ bytes for InnoDB), $H_{\text{page}}$ be the fixed page header size, $S_{\text{special}}$ be any reserved trailer/special space (e.g., B-tree sibling pointers in PostgreSQL; $0$ for heap pages), and $F \in (0, 1]$ be the target **fillfactor**.

The **usable page payload budget** $U$ is:

$$U = \lfloor (P - H_{\text{page}} - S_{\text{special}}) \times F \rfloor$$

Let a single row occupy $R_{\text{tuple}}$ bytes (including tuple header, null bitmap, alignment padding, fixed columns, and variable-length metadata + inline payload), and let $E_{\text{slot}}$ be the per-row slot-array entry size (2 bytes in SQL Server, 4 bytes in PostgreSQL, 0 dedicated slot bytes per row in InnoDB because InnoDB uses a sparse page directory of 2 bytes per 4–8 records plus 5-byte record headers).

The **maximum number of rows per page** $N_{\text{rows}}$ is:

$$N_{\text{rows}} = \left\lfloor \frac{U}{R_{\text{tuple}} + E_{\text{slot}}} \right\rfloor$$

The **effective storage utilization** $\eta$ (fraction of raw page bytes carrying user data $R_{\text{user}}$) is:

$$\eta = \frac{N_{\text{rows}} \times R_{\text{user}}}{P}$$

And the **total pages required** for $T$ rows is:

$$N_{\text{pages}} = \left\lceil \frac{T}{N_{\text{rows}}} \right\rceil$$

### 6. Exact tuple size and alignment math

#### 6.1 PostgreSQL alignment padding formula

In PostgreSQL, each attribute $i$ with alignment requirement $a_i \in \{1, 2, 4, 8\}$ (known as `typalign`: `'c'`, `'s'`, `'i'`, `'d'`) must start at an offset divisible by $a_i$. Given the current byte offset $o$ before column $i$:

$$o_{\text{aligned}} = \left\lceil \frac{o}{a_i} \right\rceil \times a_i = (o + a_i - 1) \ \& \ \sim(a_i - 1)$$

The wasted padding bytes before column $i$ are $\text{pad}_i = o_{\text{aligned}} - o$. Furthermore, the total tuple size in PostgreSQL is rounded up to `MAXALIGN` (8 bytes on 64-bit architectures):

$$R_{\text{pg}} = \left\lceil \frac{o_{\text{end}}}{8} \right\rceil \times 8$$

#### 6.2 Worked calculation: column ordering impact in PostgreSQL

Consider an 8-column `ledger_entries` table with a 24-byte `HeapTupleHeaderData` (no nulls, so no null bitmap):

| Column | Type | Size (bytes) | Alignment ($a_i$) |
| --- | --- | ---: | ---: |
| `is_reversed` | `boolean` | 1 | 1 |
| `entry_id` | `bigint` | 8 | 8 |
| `currency_code` | `smallint` | 2 | 2 |
| `account_id` | `bigint` | 8 | 8 |
| `status_flag` | `boolean` | 1 | 1 |
| `amount_cents` | `bigint` | 8 | 8 |
| `branch_id` | `integer` | 4 | 4 |
| `created_at` | `timestamptz` | 8 | 8 |

Sum of raw user data: $R_{\text{user}} = 1 + 8 + 2 + 8 + 1 + 8 + 4 + 8 = 40\text{ bytes}$.

**Poor ordering (alternating small and 8-byte columns):**

1. Header: bytes `0..23` (offset `24`).
2. `is_reversed` (1B, align 1): offset `24..24` → next `25`.
3. `entry_id` (8B, align 8): pad **7B** (`25..31`), data `32..39` → next `40`.
4. `currency_code` (2B, align 2): offset `40..41` → next `42`.
5. `account_id` (8B, align 8): pad **6B** (`42..47`), data `48..55` → next `56`.
6. `status_flag` (1B, align 1): offset `56..56` → next `57`.
7. `amount_cents` (8B, align 8): pad **7B** (`57..63`), data `64..71` → next `72`.
8. `branch_id` (4B, align 4): offset `72..75` → next `76`.
9. `created_at` (8B, align 8): pad **4B** (`76..79`), data `80..87` → next `88`.

Total tuple size: $R_{\text{poor}} = 88\text{ bytes}$ (**24 bytes wasted on padding alone!**).
With $P = 8192$, $H_{\text{page}} = 24$, $E_{\text{slot}} = 4$:

$$N_{\text{rows, poor}} = \left\lfloor \frac{8192 - 24}{88 + 4} \right\rfloor = \left\lfloor \frac{8168}{92} \right\rfloor = 88\text{ rows/page}$$

**Optimal ordering (descending alignment: 8B → 4B → 2B → 1B):**

1. Header: `0..23` (offset `24`).
2. Four 8-byte columns (`entry_id`, `account_id`, `amount_cents`, `created_at`): `24..55` (0B pad).
3. `branch_id` (4B): `56..59` (0B pad).
4. `currency_code` (2B): `60..61` (0B pad).
5. `is_reversed` (1B) + `status_flag` (1B): `62..63` (0B pad).

Total tuple size: $R_{\text{opt}} = 64\text{ bytes}$ (0 bytes padding, naturally 8-byte aligned!).

$$N_{\text{rows, opt}} = \left\lfloor \frac{8168}{64 + 4} \right\rfloor = \left\lfloor \frac{8168}{68} \right\rfloor = 120\text{ rows/page}$$

**Impact at 100,000,000 ledger rows:**

- Poor ordering: $\lceil 100{,}000{,}000 / 88 \rceil = 1{,}136{,}364$ pages = **8.67 GiB**.
- Optimal ordering: $\lceil 100{,}000{,}000 / 120 \rceil = 833{,}334$ pages = **6.36 GiB**.
- **26.7% smaller table, 26.7% fewer sequential-scan logical reads, and 36.4% more rows resident per GiB of buffer pool** — with zero application-code changes.

> [!NOTE]
> SQL Server automatically separates fixed-length and variable-length columns in its internal record format and does not enforce 8-byte C-struct alignment between fixed columns (columns are packed contiguously), so column-reordering padding savings are specific to alignment-sensitive engines such as PostgreSQL.

### 7. Fillfactor versus forwarding/split trade-off model

Consider a table receiving $W$ updates per second where a fraction $p_{\text{grow}}$ of updates increase row size by $\Delta R$ bytes.

- At $F = 1.00$ (100% full), free space per page is $0$ bytes, so every growing update triggers either a **forwarding pointer** (heap) or a **B-tree page split** (clustered index), adding at least 1 extra random page read on every future lookup and doubling write amplification.
- At $F < 1.00$, each page starts with $(1 - F)(P - H_{\text{page}})$ reserved bytes, absorbing up to:

$$K_{\text{absorb}} = \left\lfloor \frac{(1 - F)(P - H_{\text{page}})}{\Delta R + E_{\text{slot}}} \right\rfloor$$

in-page row expansions or PostgreSQL HOT versions before spilling to a new page, at the cost of increasing scan volume by a factor of $1 / F$ (e.g., $F = 0.80$ adds $25\%$ more pages to full scans).

---

## Part III — Internal architecture and sequence diagrams

### 8. Slotted page physical anatomy

A slotted page grows from **both ends inward**. The page header sits at byte `0`, immediately followed by the slot array (or in SQL Server, the slot array sits at the *end* of the page growing downward while tuples grow upward from byte `96`). Both orientations achieve the exact same invariant: **free space stays contiguous in the middle, and external pointers reference `(page_id, slot_id)` rather than raw byte offsets**.

```mermaid
flowchart TB
    subgraph Page["8 KiB Slotted Page (PostgreSQL / MiniDB orientation)"]
        direction TB
        H["Page Header (0..23 or 0..27)<br/>LSN, Checksum, Flags, pd_lower, pd_upper"]
        S["Slot Array / Line Pointers (growing downward -> pd_lower)<br/>Slot 0: (off=8120, len=72, LIVE)<br/>Slot 1: (off=8040, len=80, LIVE)<br/>Slot 2: (off=0, len=0, DEAD)"]
        F["Contiguous Free Space<br/>(pd_upper - pd_lower bytes)"]
        T["Tuple Payloads (growing upward <- pd_upper)<br/>[Tuple 1: 8040..8119] | [Tuple 0: 8120..8191]"]
        SP["Special Space (optional trailer, e.g. B-tree sibling links)"]
        H --> S --> F --> T --> SP
    end
```

Notice the key architectural inversion in SQL Server vs PostgreSQL:

| Feature | PostgreSQL 18 (`bufpage.h`) | SQL Server 2022/2025 | MySQL 8.4 InnoDB (`page0page.h`) |
| --- | --- | --- | --- |
| Page size | 8,192 B (compile-time 1–32 KiB) | 8,192 B (fixed) | 16,384 B (4–64 KiB configurable) |
| Header position & size | Top (`0..23`), 24 bytes | Top (`0..95`), 96 bytes | Top (`0..119`), File+Page+Infimum/Supremum |
| Slot / directory position | Top, after header (grows down) | Bottom (`8191` downward) | Bottom before 8B trailer (sparse directory) |
| Tuple growth direction | Bottom upward (`pd_upper` decreases) | Top downward (after 96B header) | Top downward (after Supremum record) |
| Record ordering on page | Unordered (heap) | Slot array ordered by clustering key | Singly-linked list in PK order (`next_record`) |

### 9. Record lookup, update, and forwarding sequence

The following sequence diagram traces what happens when a query fetches a row via an index `RID`, updates it so it outgrows its home page, and later fetches it again through a forwarding pointer (SQL Server heap / MiniDB v0.2):

```mermaid
sequenceDiagram
    autonumber
    participant Exec as Executor
    participant Heap as HeapTableFile
    participant FSM as Free Space Map
    participant P0 as Page 0 (Home Page)
    participant P1 as Page 1 (Overflow/Target Page)

    Exec->>Heap: update(RID=(0, 12), expanded_row)
    Heap->>P0: Read Page 0 & verify CRC32 checksum
    Heap->>P0: Try in-place or same-page compact update
    P0-->>Heap: Insufficient space (free < new_len)
    Heap->>FSM: Find page with free >= new_len + slot_size
    FSM-->>Heap: Return Page 1
    Heap->>P1: Insert expanded_row -> slot 4
    P1-->>Heap: New RID = (1, 4)
    Heap->>P0: Overwrite slot 12 with FORWARDED stub -> (1, 4)
    Heap-->>Exec: Update complete (logical RID stays (0, 12))

    Note over Exec,P1: Subsequent lookup by index RID (0, 12)
    Exec->>Heap: fetch(RID=(0, 12))
    Heap->>P0: Read slot 12
    P0-->>Heap: Flag=FORWARDED, target=(1, 4)
    Heap->>P1: Follow pointer -> Read slot 4
    P1-->>Heap: Full binary tuple
    Heap-->>Exec: Deserialized row (2 page reads instead of 1)
```

> [!IMPORTANT]
> In SQL Server heaps, a forwarding pointer is **never chained more than 1 hop**: if a forwarded record moves a second time, SQL Server updates the original forwarding stub on the home page to point directly to the final location. Even so, a single hop doubles random I/O per lookup.

### 10. PostgreSQL HOT update versus non-HOT update

```mermaid
flowchart LR
    subgraph HOT["HOT Update (same page, no indexed column changed)"]
        direction LR
        IDX1["Index Entry -> (Page 5, Slot 1)"] --> S1["Slot 1 (LP_NORMAL)<br/>xmin=100, xmax=105<br/>HEAP_HOT_UPDATED<br/>t_ctid=(5, 2)"]
        S1 -->|"in-page chain"| S2["Slot 2 (LP_NORMAL)<br/>xmin=105, xmax=0<br/>HEAP_ONLY_TUPLE"]
    end

    subgraph NonHOT["Non-HOT Update (different page OR indexed column changed)"]
        direction LR
        IDX2["Index Entry 1 -> (Page 5, Slot 1)<br/>Index Entry 2 -> (Page 9, Slot 3)"]
        P5["Page 5, Slot 1<br/>xmin=100, xmax=105<br/>t_ctid=(9, 3)"] -->|"cross-page"| P9["Page 9, Slot 3<br/>xmin=105, xmax=0"]
    end
```

When HOT succeeds, **zero secondary indexes are touched**, avoiding massive write amplification on tables with 5–10 indexes. When `Slot 1` becomes dead to all active snapshots, PostgreSQL's on-the-fly **HOT page pruning** redirects `Slot 1` (`LP_REDIRECT`) directly to `Slot 2` and reclaims `Slot 1`'s tuple bytes immediately without waiting for `VACUUM`.

---

## Part IV — Implementation internals and algorithms

### 11. Binary tuple encoding algorithm

A high-performance binary row format must satisfy four competing requirements:

1. **Fast column projection:** Accessing fixed-length column $k$ should be $O(1)$ without scanning preceding variable-length columns.
2. **Compact `NULL` representation:** `NULL` values should not require sentinel strings or extra bytes for variable-length columns.
3. **Self-describing variable-length boundaries:** Decoding variable-length column $j$ should not require scanning delimiters (`\0`).
4. **MVCC / versioning metadata:** Every row needs visibility and locking metadata (`xmin`/`xmax`, transaction ID, rollback pointer, or version tag).

#### 11.1 Standard fixed-first + offset-array layout (SQL Server & MiniDB)

```text
+-----------------------------------------------------------------------+
| Tuple Header (fixed size: 4B in SQL Server, 18B in MiniDB)            |
+-----------------------------------------------------------------------+
| Fixed-Length Column Data (packed at known compile-time offsets)       |
+-----------------------------------------------------------------------+
| Null Bitmap (ceil(col_count / 8) bytes; 1 bit per column)             |
+-----------------------------------------------------------------------+
| Var-Col Count (2B) | Var-Col End-Offset Array (2B * var_count)        |
+-----------------------------------------------------------------------+
| Variable-Length Data Payload (UTF-8 bytes or external overflow ptr)   |
+-----------------------------------------------------------------------+
```

**Why store *end offsets* instead of *lengths*?**
With an end-offset array `E[0..m-1]`, accessing variable-length column `j` is $O(1)$:
- `start = (j == 0) ? var_payload_base : (E[j - 1] & 0x7FFF)`
- `end = E[j] & 0x7FFF`
- `is_external = (E[j] & 0x8000) != 0`
- `length = end - start`

If you stored lengths instead of end offsets, reaching column `j` would require summing `length[0] + ... + length[j-1]` in $O(j)$ time.

### 12. Slotted-page allocation, deletion, and compaction algorithms

#### 12.1 Insertion with fillfactor enforcement

```text
ALGORITHM InsertTuple(page, payload, fillfactor):
  1. usable_budget = floor((PAGE_SIZE - PAGE_HEADER_SIZE) * fillfactor / 100)
  2. slot_id = find first slot with flags in {UNUSED, DEAD}; else NONE
  3. needed = len(payload) + (0 if slot_id != NONE else SLOT_SIZE)
  4. used_now = (PAGE_SIZE - page.upper) + (page.lower - PAGE_HEADER_SIZE)
  5. IF page.contiguous_free < needed OR (used_now + needed > usable_budget AND page.slot_count > 0):
       IF page.reclaimable_free() >= needed:
         CompactPage(page)
         recompute used_now
  6. IF (used_now + needed > usable_budget AND page.slot_count > 0) OR page.contiguous_free < needed:
       RETURN NONE  // Caller consults FSM or allocates a new page
  7. page.upper -= len(payload)
  8. copy payload into page.buf[page.upper .. page.upper + len(payload)]
  9. IF slot_id == NONE:
       slot_id = page.slot_count
       page.slot_count += 1
       page.lower += SLOT_SIZE
 10. write slot[slot_id] = (offset=page.upper, length=len(payload), flags=LIVE)
 11. increment page.lsn, recompute checksum
 12. RETURN slot_id
```

#### 12.2 In-page compaction (defragmentation)

Because tuples are deleted or shrink over time, fragmented "Swiss cheese" holes accumulate between `upper` and `PAGE_SIZE`. Compaction:

1. Copies all `LIVE` and `FORWARDED` tuple payloads out (or sorts them by descending offset for in-place sliding).
2. Resets `new_upper = PAGE_SIZE`.
3. Writes each live/forwarded payload contiguously downward from `new_upper`, updating `slot[sid].offset = new_upper` while **never modifying `sid`**.
4. Marks `DEAD` slots as `UNUSED` (reusable by future inserts) while keeping `slot_count` stable (or trimming trailing `UNUSED` slots).
5. Sets `page.upper = new_upper`, increments LSN, and updates the checksum.

**Complexity:** $O(k + B_{\text{live}})$ where $k$ is `slot_count` and $B_{\text{live}} \le 8192$ bytes — bounded to a few microseconds in L1 CPU cache.

### 13. Overflow and TOAST storage mechanisms

When an attribute (e.g., a 64 KiB JSON payload or 10 MiB document) exceeds the inline threshold, the engine moves it off-page:

| Engine | Inline Limit / Trigger | Compression? | Off-Page Structure | Pointer Size in Main Row |
| --- | --- | --- | --- | --- |
| **SQL Server** | Row > 8,060 B (`ROW_OVERFLOW_DATA`) or `VARCHAR(MAX)` / `VARBINARY(MAX)` (`LOB_DATA`) | Only with explicit `ROW`/`PAGE` compression or `COMPRESS()` | 8 KiB IAM-tracked overflow/LOB B-tree pages | 24-byte pointer (`ROW_OVERFLOW_DATA`) or 16-byte root pointer (`LOB_DATA`) |
| **PostgreSQL 18 (TOAST)** | Tuple > `TOAST_TUPLE_THRESHOLD` (~2,000 B, `1/4` page) | Yes (`pglz` or `lz4`), tried before moving off-page for `EXTENDED` columns | Separate TOAST heap table + B-tree index on `(chunk_id, chunk_seq)` with ~2,000 B chunks | 18-byte `varatt_external` pointer (`va_rawsize`, `va_extinfo`, `va_valueid`, `va_toastrelid`) |
| **MySQL 8.4 InnoDB (`DYNAMIC`)** | Row > ~8,126 B (half a 16 KiB page so $\ge 2$ rows fit per B-tree leaf) | Optional (`ROW_FORMAT=COMPRESSED` or transparent page compression) | Linked list of 16 KiB external LOB pages (`FIL_PAGE_TYPE_ZLOB_*` / `BLOB`) | 20-byte external pointer (`space_id`, `page_no`, `offset`, `length`) — **0 prefix bytes** inline (vs 768 B prefix in `COMPACT`) |

> [!TIP]
> PostgreSQL's TOAST supports four per-column storage strategies (`ALTER TABLE ... ALTER COLUMN ... SET STORAGE ...`):
> - **`PLAIN`**: Never compress, never move out-of-line (fixed-width types).
> - **`EXTENDED`** (default for `text`, `jsonb`, `bytea`): Try compression first; if still too large, move out-of-line.
> - **`EXTERNAL`**: Never compress, move out-of-line directly (faster `SUBSTRING()` slicing on huge uncompressed blobs!).
> - **`MAIN`**: Compress, avoid moving out-of-line unless strictly necessary to fit the page.

### 14. Page checksums and torn-page protection

Storage subsystems can experience **silent bit rot** (corrupted sectors on disk/SAN) or **torn writes** (power loss halfway through flushing an 8 KiB or 16 KiB database page across multiple 512 B / 4 KiB hardware sectors).

| Mechanism | How It Works | What It Protects Against | Performance Overhead |
| --- | --- | --- | --- |
| **Page Checksum** (SQL Server `CHECKSUM`, PostgreSQL `data_checksums`, InnoDB `crc32`) | Hash/CRC computed over the entire page (with checksum field zeroed) on write; verified on read | Both torn pages AND silent storage corruption | ~1–2% CPU (hardware-accelerated CRC32C on x86/ARM) |
| **PostgreSQL `full_page_writes = on`** | Writes the **entire 8 KiB page image** to WAL on the first modification after a checkpoint | Recovers torn pages during crash recovery before applying redo deltas | Higher WAL volume right after checkpoints |
| **InnoDB Doublewrite Buffer** | Writes dirty pages sequentially to a dedicated doublewrite area on disk *before* flushing them to their final `.ibd` positions | Recovers torn pages during crash recovery without bloating redo logs with full-page images | Extra sequential write (~5–10% write overhead; parallelized in MySQL 8.0/8.4) |
| **SQL Server `TORN_PAGE_DETECTION`** | Legacy: saves 2 bits from each 512 B sector in the page header | Torn pages only (replaced by `CHECKSUM` since SQL Server 2005) | Negligible, but obsolete — always use `CHECKSUM` |

---

## Part V — Cross-platform comparison and trade-offs

### 15. Deep comparison: SQL Server 2022/2025 vs PostgreSQL 18 vs MySQL 8.4 InnoDB

| Dimension | SQL Server 2022 / 2025 | PostgreSQL 18 | MySQL 8.4 LTS (InnoDB) |
| --- | --- | --- | --- |
| **Default Page Size** | 8 KiB (fixed) | 8 KiB (compile-time) | 16 KiB (configurable 4–64 KiB) |
| **Default Table Organization** | Heap (unless `CLUSTERED` index created, which is default for `PRIMARY KEY`) | Always Heap (unordered); `CLUSTER` is a one-time sort | Always Clustered B-tree (`PRIMARY KEY` or hidden 6-byte `DB_ROW_ID`) |
| **Page Header Size** | 96 bytes | 24 bytes (`PageHeaderData`) | 38B `FIL` header + 56B `PAGE` header + 26B Infimum/Supremum + 8B `FIL` trailer |
| **Tuple Header Size** | 4 bytes (`TagA`, `TagB`, fixed-end offset) + optional 14B MVCC version tag | 23 bytes + 1B alignment = **24 bytes** (`HeapTupleHeaderData`) | 5 bytes record header + 6B `DB_TRX_ID` + 7B `DB_ROLL_PTR` (+ 6B `DB_ROW_ID` if no PK) |
| **Null Representation** | Always present in data rows (`ceil(cols/8)` bytes) | Present only if `HEAP_HASNULL` bit set (`ceil(cols/8)` bytes) | Present only for **nullable** columns (`ceil(nullable_cols/8)` bytes) |
| **MVCC Strategy** | Tempdb version store (or in-database PVS with **ADR**) + 14B row pointer | Out-of-place new tuple version in heap (`xmin`, `xmax`, `t_ctid`) | In-place update in clustered page; previous version copied to **Undo Log** |
| **Secondary Index Pointer** | Clustering key (or 8B RID on heaps) | Physical 6-byte `ctid` `(block, offset)` | Primary Key value (logical, so page splits never update secondary indexes) |
| **Row Expansion Overflow** | Forwarding pointer (heap) or B-tree split (clustered) | New tuple on same page (HOT) or another page via FSM | B-tree page split (or off-page LOB spillover) |
| **Max Inline Row Size** | 8,060 bytes (before `ROW_OVERFLOW_DATA`) | ~8,160 bytes (TOAST triggers at ~2,000 B) | ~8,126 bytes on 16 KiB page (must fit $\ge 2$ rows per leaf) |
| **Free Space Tracking** | PFS (Page Free Space) page every 8,088 pages (1 byte/page) | Separate `_fsm` fork (3-level tree, 1 byte/page in 32-byte increments) | Extent descriptors (`XDES`) + per-page `PAGE_FREE` linked list |
| **Built-in Compression** | `ROW` (variable-width int/char) and `PAGE` (prefix + dictionary) | TOAST attribute compression (`pglz`, `lz4`) | `ROW_FORMAT=COMPRESSED` (zlib) or OS punch-hole transparent compression |
| **Torn-Page Defense** | `PAGE_VERIFY CHECKSUM` + WAL | `data_checksums` + `full_page_writes = on` | `innodb_checksum_algorithm = crc32` + Doublewrite Buffer |

### 16. Architectural trade-offs in practice

1. **PostgreSQL's 24-byte tuple header vs InnoDB's 18-byte clustered overhead:**
   - For narrow tables (e.g., two 4-byte integers = 8 bytes of user data), PostgreSQL's 24-byte header + 4-byte line pointer means **78% of the page is metadata** ($28 / 36$).
   - Conversely, PostgreSQL's out-of-place MVCC makes `ROLLBACK` instantaneous ($O(1)$, just mark the transaction aborted in `pg_xact`), whereas InnoDB must walk the undo log to revert in-place modifications on rollback.
2. **Logical PK pointers (InnoDB / SQL Server clustered) vs Physical `ctid` pointers (PostgreSQL):**
   - In PostgreSQL, secondary indexes point directly to physical `(block, offset)`, giving single-hop index-to-heap lookups, **but** any non-HOT update must insert new entries into **every** secondary index on the table (write amplification).
   - In InnoDB and SQL Server clustered tables, secondary indexes store the clustering key: moving a row during a page split requires **zero** secondary index updates, **but** every non-covering secondary index lookup requires a second B-tree traversal (Key Lookup / Bookmark Lookup).

---

## Part VI — Source-code investigation

### 17. PostgreSQL 18 source-code navigation

Clone or browse the `REL_18_STABLE` branch of `https://github.com/postgres/postgres`.

| File Path | Key Structs / Functions | Responsibility |
| --- | --- | --- |
| `src/include/storage/bufpage.h` | `PageHeaderData`, `PageGetFreeSpace()`, `PageGetItem()` | 24-byte page header, `pd_lower`, `pd_upper`, `pd_special`, `pd_checksum` |
| `src/include/storage/itemid.h` | `ItemIdData` | 4-byte line pointer (15-bit offset, 2-bit flags `LP_UNUSED/NORMAL/REDIRECT/DEAD`, 15-bit length) |
| `src/backend/storage/page/bufpage.c` | `PageInit()`, `PageAddItemExtended()`, `PageRepairFragmentation()` | Page initialization, slot allocation, and in-page compaction |
| `src/include/access/htup_details.h` | `HeapTupleHeaderData`, `HeapTupleFields`, `HEAP_HASNULL`, `HEAP_HOT_UPDATED` | 23-byte tuple header, `t_xmin`, `t_xmax`, `t_ctid`, `t_infomask`, `t_hoff` |
| `src/backend/access/common/heaptuple.c` | `heap_compute_data_size()`, `heap_fill_tuple()`, `heap_deform_tuple()` | Alignment padding (`att_align_nominal`), binary packing, and unpacking |
| `src/backend/access/heap/heapam.c` | `heap_insert()`, `heap_update()`, `heap_delete()` | Heap DML, HOT eligibility checks, and `t_ctid` chaining |
| `src/backend/access/heap/pruneheap.c` | `heap_page_prune_and_freeze()` | On-the-fly HOT chain pruning and dead tuple reclamation |
| `src/backend/access/heap/heaptoast.c` | `heap_toast_insert_or_update()` | Compressing and chunking attributes > `TOAST_TUPLE_THRESHOLD` |
| `src/include/storage/checksum_impl.h` | `pg_checksum_page()` | FNV-1a vectorized page checksum computation |

#### 17.1 Annotated PostgreSQL `PageHeaderData` (`bufpage.h`)

```c
/* Condensed from PostgreSQL src/include/storage/bufpage.h */
typedef struct PageHeaderData
{
    PageXLogRecPtr pd_lsn;      /* 8 bytes: LSN of last WAL record modifying page */
    uint16         pd_checksum; /* 2 bytes: checksum (0 if disabled) */
    uint16         pd_flags;    /* 2 bytes: PD_HAS_FREE_LINES, PD_PAGE_FULL, PD_ALL_VISIBLE */
    LocationIndex  pd_lower;    /* 2 bytes: offset to start of free space (end of line pointers) */
    LocationIndex  pd_upper;    /* 2 bytes: offset to end of free space (start of tuples) */
    LocationIndex  pd_special;  /* 2 bytes: offset to start of special space (8192 on heap) */
    uint16         pd_pagesize_version; /* 2 bytes: page size + layout version (4) */
    TransactionId  pd_prune_xid; /* 4 bytes: oldest prunable xmax on page */
    ItemIdData     pd_linp[FLEXIBLE_ARRAY_MEMBER]; /* 4 bytes each */
} PageHeaderData;               /* Fixed header = 24 bytes */
```

#### 17.2 Annotated PostgreSQL `HeapTupleHeaderData` (`htup_details.h`)

```c
/* Condensed from PostgreSQL src/include/access/htup_details.h */
struct HeapTupleHeaderData
{
    union {
        HeapTupleFields t_heap;  /* 12 bytes: t_xmin (4), t_xmax (4), t_cid/t_xvac (4) */
        DatumTupleFields t_datum;
    } t_choice;

    ItemPointerData t_ctid;      /* 6 bytes: current TID of this or newer tuple version */
    uint16          t_infomask2; /* 2 bytes: natts (11 bits) + HOT/keys-updated flags */
    uint16          t_infomask;  /* 2 bytes: HASNULL, HASVARWIDTH, HASEXTERNAL, XMIN_COMMITTED... */
    uint8           t_hoff;      /* 1 byte:  offset to user data (always MAXALIGN'd >= 24) */
    bits8           t_bits[FLEXIBLE_ARRAY_MEMBER]; /* Optional NULL bitmap */
};                               /* Fixed portion = 23 bytes, padded to 24 bytes */
```

### 18. MySQL 8.4 LTS (InnoDB) source-code navigation

Clone or browse the `8.4` branch of `https://github.com/mysql/mysql-server`.

| File Path | Key Symbols | Responsibility |
| --- | --- | --- |
| `storage/innobase/include/fil0fil.h` | `FIL_PAGE_OFFSET`, `FIL_PAGE_LSN`, `FIL_PAGE_SPACE_OR_CHKSUM` | 38-byte File Header and 8-byte File Trailer common to every InnoDB page |
| `storage/innobase/include/page0page.h` | `PAGE_N_DIR_SLOTS`, `PAGE_HEAP_TOP`, `PAGE_FREE`, `PAGE_GARBAGE` | 56-byte Index Page Header, sparse page directory, and free-list pointers |
| `storage/innobase/include/rem0rec.h` | `REC_N_NEW_EXTRA_BYTES` (5), `rec_get_next_offs()`, `rec_get_deleted_flag()` | Compact/Dynamic record 5-byte header, negative-offset variable-length list, and null bitmap |
| `storage/innobase/page/page0cur.cc` | `page_cur_tuple_insert()`, `page_cur_delete_rec()` | Inserting/deleting records in sorted linked-list order and maintaining directory slots |
| `storage/innobase/page/page0page.cc` | `page_reorganize()` | Rebuilding a fragmented InnoDB page to reclaim `PAGE_GARBAGE` |
| `storage/innobase/lob/lob0lob.cc` | `lob::insert()`, `lob::read()` | External off-page LOB storage (`DYNAMIC` 20-byte pointer, partial JSON updates) |
| `storage/innobase/buf/buf0dblwr.cc` | `dblwr::write()` | Doublewrite buffer torn-page protection |

#### 18.1 InnoDB `COMPACT`/`DYNAMIC` record layout (negative-offset design)

Unlike SQL Server and PostgreSQL, InnoDB places variable-length field lengths and the NULL bitmap **at negative offsets before the record origin pointer**, so the record pointer sits directly at the start of the first column value:

```text
  <--- negative offsets (read backward) --- | --- positive offsets (read forward) --->
+---------------------+-------------+-------+----------+-----------+--------------+-----+
| Var-Col Lengths     | Null Bitmap | 5B    | PK Cols  | DB_TRX_ID | DB_ROLL_PTR  | Non-PK
| (reverse order, 1-2B| (nullable   | Extra |          | (6 bytes) | (7 bytes)    | Cols
|  per non-null var)  |  cols only) | Hdr   |          |           |              |
+---------------------+-------------+-------+----------+-----------+--------------+-----+
                                            ^
                                     Record Pointer
```

**Why this matters:** When InnoDB compares a search key against records during B-tree binary search inside a page, the record pointer already points straight to the Primary Key bytes — zero header-skipping arithmetic is required during key comparison.

---

## Part VII — Build-from-scratch implementation (MiniDB v0.2)

### 19. MiniDB v0.2 architecture — physical storage layer

In Lesson 21, **MiniDB v0.1** stored rows as Python `dict` objects inside a `list`. In **MiniDB v0.2**, we replace in-memory lists with a genuine **disk-backed 8 KiB slotted-page storage engine** implementing:

- **Binary row serialization** (`RowSerializer`): 18-byte MVCC tuple header, fixed-length columns, null bitmap, variable-length end-offset array with external-overflow flag bit.
- **8 KiB slotted pages** (`SlottedPage`): 28-byte 4-byte-aligned page header, LSN, CRC32 page checksum verification on every read, 5-byte slot entries, bidirectional growth, fillfactor enforcement, and in-page compaction.
- **Multi-page overflow chains** (`HeapTableFile._write_overflow_chain` / `_read_overflow_chain`): automatic spillover of attributes larger than 2,000 bytes across linked 8 KiB overflow pages.
- **Forwarding pointers**: when an `UPDATE` expands a row beyond its home page's capacity, the tuple relocates to a page with space and leaves a 6-byte forwarding stub so the original `RecordId(page_id, slot_id)` remains stable.
- **In-memory Free Space Map (FSM)** and **storage telemetry** (`StorageMetrics`).

```mermaid
flowchart TD
    APP["Table API (insert / fetch / update / delete / scan)"] --> SER["RowSerializer<br/>(18B Header + Fixed + Null Bitmap + Var Offsets)"]
    APP --> FSM["Free Space Map (page_id -> free_bytes)"]
    SER -->|"<= 2,000 B inline"| SP["SlottedPage (8 KiB)<br/>Header + Slots + Free Space + Tuples + CRC32"]
    SER -->|"> 2,000 B overflow"| OVF["Overflow Page Chain (8 KiB linked pages)"]
    SP --> FILE["Disk File (orders.heap)<br/>offset = page_id * 8192"]
    OVF --> FILE
```

### 20. Complete MiniDB v0.2 implementation (`minidb_storage.py`)

Save the following module as `minidb_storage.py` and run it directly with Python 3.10+. Every line below has been executed and verified locally.

```python
"""MiniDB v0.2 — Binary Row Serialization, Slotted Page Storage, Overflow & Heap File.

Verified reference implementation for Lesson 22: Physical Row & Page Internals.
"""

from __future__ import annotations

import os
import struct
import tempfile
import zlib
from dataclasses import dataclass
from enum import IntEnum
from typing import Any, Iterator, Optional

# ---------------------------------------------------------------------------
# 1. Constants and Physical Page Format
# ---------------------------------------------------------------------------

PAGE_SIZE = 8192  # 8 KiB standard page (SQL Server / PostgreSQL default)
# 28 bytes (4-byte aligned): magic, type, flags, lsn, lower, upper, slot_count, reserved, checksum
PAGE_HEADER_FORMAT = "<IHHQHHHHI"
PAGE_HEADER_SIZE = struct.calcsize(PAGE_HEADER_FORMAT)
assert PAGE_HEADER_SIZE == 28

SLOT_FORMAT = "<HHB"  # offset (uint16), length (uint16), flags (uint8) -> 5 bytes
SLOT_SIZE = struct.calcsize(SLOT_FORMAT)
assert SLOT_SIZE == 5

PAGE_MAGIC = 0x4D444232  # 'MDB2'
OVERFLOW_THRESHOLD = 2000  # Spill variable-length values > 2,000 bytes off-page
OVERFLOW_HEADER_FORMAT = "<IIHH"  # next_page_id, total_len, chunk_len, flags -> 12 bytes
OVERFLOW_HEADER_SIZE = struct.calcsize(OVERFLOW_HEADER_FORMAT)
assert OVERFLOW_HEADER_SIZE == 12
OVERFLOW_PAYLOAD_CAPACITY = PAGE_SIZE - PAGE_HEADER_SIZE - OVERFLOW_HEADER_SIZE


class PageType(IntEnum):
    HEAP_DATA = 1
    OVERFLOW = 2
    FREE_SPACE_MAP = 3


class SlotFlags(IntEnum):
    UNUSED = 0x00
    LIVE = 0x01
    DEAD = 0x02
    FORWARDED = 0x04  # Payload holds a 6-byte forwarding RID (page_id: uint32, slot_id: uint16)


class ColumnType(IntEnum):
    INT32 = 1
    INT64 = 2
    FLOAT64 = 3
    BOOL = 4
    VARCHAR = 5
    DECIMAL_SCALED = 6  # Fixed-point int64 scaled by 10^4 (4 decimal places)


# ---------------------------------------------------------------------------
# 2. Schema and Record ID (RID / CTID)
# ---------------------------------------------------------------------------

@dataclass(frozen=True)
class ColumnDef:
    name: str
    col_type: ColumnType
    nullable: bool = True

    @property
    def is_fixed(self) -> bool:
        return self.col_type != ColumnType.VARCHAR

    @property
    def fixed_size(self) -> int:
        if self.col_type == ColumnType.INT32:
            return 4
        if self.col_type in (ColumnType.INT64, ColumnType.FLOAT64, ColumnType.DECIMAL_SCALED):
            return 8
        if self.col_type == ColumnType.BOOL:
            return 1
        raise ValueError(f"Column {self.name} is variable-length")


@dataclass(frozen=True)
class TableSchema:
    table_name: str
    columns: tuple[ColumnDef, ...]

    @property
    def fixed_columns(self) -> list[tuple[int, ColumnDef]]:
        return [(i, c) for i, c in enumerate(self.columns) if c.is_fixed]

    @property
    def var_columns(self) -> list[tuple[int, ColumnDef]]:
        return [(i, c) for i, c in enumerate(self.columns) if not c.is_fixed]

    @property
    def null_bitmap_bytes(self) -> int:
        return (len(self.columns) + 7) // 8


@dataclass(frozen=True)
class RecordId:
    page_id: int
    slot_id: int

    def pack(self) -> bytes:
        return struct.pack("<IH", self.page_id, self.slot_id)

    @classmethod
    def unpack(cls, data: bytes) -> "RecordId":
        page_id, slot_id = struct.unpack("<IH", data[:6])
        return cls(page_id=page_id, slot_id=slot_id)


# ---------------------------------------------------------------------------
# 3. Binary Row Serializer (Tuple Header + Fixed + Null Bitmap + Var Offsets)
# ---------------------------------------------------------------------------

TUPLE_HEADER_FORMAT = "<IIHHHI"  # xmin, xmax, infomask, fixed_data_end, col_count, reserved -> 18B
TUPLE_HEADER_SIZE = struct.calcsize(TUPLE_HEADER_FORMAT)
assert TUPLE_HEADER_SIZE == 18

INFO_HAS_NULLS = 0x0001
INFO_HAS_VARLEN = 0x0002
INFO_HAS_OVERFLOW = 0x0004
VAR_EXTERNAL_BIT = 0x8000
VAR_OFFSET_MASK = 0x7FFF


@dataclass
class TupleHeader:
    xmin: int = 1
    xmax: int = 0
    infomask: int = 0
    fixed_data_end: int = TUPLE_HEADER_SIZE
    col_count: int = 0
    reserved: int = 0


class RowSerializer:
    """Encodes and decodes Python dictionaries into compact binary tuples."""

    def __init__(self, schema: TableSchema) -> None:
        self.schema = schema

    def serialize(
        self,
        row: dict[str, Any],
        xmin: int = 1,
        xmax: int = 0,
        overflow_writer: Optional[Any] = None,
    ) -> bytes:
        col_count = len(self.schema.columns)
        null_bitmap = bytearray(self.schema.null_bitmap_bytes)
        has_nulls = False
        has_overflow = False

        fixed_buf = bytearray()
        for col_idx, col in self.schema.fixed_columns:
            val = row.get(col.name)
            if val is None:
                if not col.nullable:
                    raise ValueError(f"Column {col.name} is NOT NULL")
                null_bitmap[col_idx // 8] |= 1 << (col_idx % 8)
                has_nulls = True
                fixed_buf.extend(b"\x00" * col.fixed_size)
            elif col.col_type == ColumnType.INT32:
                fixed_buf.extend(struct.pack("<i", int(val)))
            elif col.col_type in (ColumnType.INT64, ColumnType.DECIMAL_SCALED):
                fixed_buf.extend(struct.pack("<q", int(val)))
            elif col.col_type == ColumnType.FLOAT64:
                fixed_buf.extend(struct.pack("<d", float(val)))
            elif col.col_type == ColumnType.BOOL:
                fixed_buf.extend(struct.pack("<?", bool(val)))

        fixed_data_end = TUPLE_HEADER_SIZE + len(fixed_buf)

        var_cols = self.schema.var_columns
        var_section = bytearray()
        infomask = INFO_HAS_NULLS if has_nulls else 0

        if var_cols:
            infomask |= INFO_HAS_VARLEN
            var_payload = bytearray()
            var_end_offsets: list[int] = []
            var_payload_base = (
                fixed_data_end
                + self.schema.null_bitmap_bytes
                + 2
                + 2 * len(var_cols)
            )
            current_offset = var_payload_base
            for col_idx, col in var_cols:
                val = row.get(col.name)
                if val is None:
                    if not col.nullable:
                        raise ValueError(f"Column {col.name} is NOT NULL")
                    null_bitmap[col_idx // 8] |= 1 << (col_idx % 8)
                    infomask |= INFO_HAS_NULLS
                    var_end_offsets.append(current_offset)
                else:
                    encoded = str(val).encode("utf-8")
                    if len(encoded) > OVERFLOW_THRESHOLD and overflow_writer is not None:
                        first_ovf_page = overflow_writer(encoded)
                        ptr = struct.pack("<II", first_ovf_page, len(encoded))
                        var_payload.extend(ptr)
                        current_offset += len(ptr)
                        var_end_offsets.append(current_offset | VAR_EXTERNAL_BIT)
                        has_overflow = True
                    else:
                        var_payload.extend(encoded)
                        current_offset += len(encoded)
                        var_end_offsets.append(current_offset)

            if has_overflow:
                infomask |= INFO_HAS_OVERFLOW

            var_section.extend(struct.pack("<H", len(var_cols)))
            for off in var_end_offsets:
                var_section.extend(struct.pack("<H", off))
            var_section.extend(var_payload)

        header = struct.pack(
            TUPLE_HEADER_FORMAT, xmin, xmax, infomask, fixed_data_end, col_count, 0
        )
        return bytes(header + fixed_buf + null_bitmap + var_section)

    def deserialize(
        self,
        data: bytes,
        overflow_reader: Optional[Any] = None,
    ) -> tuple[TupleHeader, dict[str, Any]]:
        xmin, xmax, infomask, fixed_data_end, col_count, reserved = struct.unpack_from(
            TUPLE_HEADER_FORMAT, data, 0
        )
        hdr = TupleHeader(xmin, xmax, infomask, fixed_data_end, col_count, reserved)
        null_bitmap = data[fixed_data_end : fixed_data_end + self.schema.null_bitmap_bytes]

        def is_null(idx: int) -> bool:
            return bool(null_bitmap[idx // 8] & (1 << (idx % 8)))

        result: dict[str, Any] = {}
        cursor = TUPLE_HEADER_SIZE
        for col_idx, col in self.schema.fixed_columns:
            if is_null(col_idx):
                result[col.name] = None
            elif col.col_type == ColumnType.INT32:
                result[col.name] = struct.unpack_from("<i", data, cursor)[0]
            elif col.col_type in (ColumnType.INT64, ColumnType.DECIMAL_SCALED):
                result[col.name] = struct.unpack_from("<q", data, cursor)[0]
            elif col.col_type == ColumnType.FLOAT64:
                result[col.name] = struct.unpack_from("<d", data, cursor)[0]
            elif col.col_type == ColumnType.BOOL:
                result[col.name] = struct.unpack_from("<?", data, cursor)[0]
            cursor += col.fixed_size

        var_cols = self.schema.var_columns
        if var_cols and (infomask & INFO_HAS_VARLEN):
            var_meta_pos = fixed_data_end + self.schema.null_bitmap_bytes
            var_count = struct.unpack_from("<H", data, var_meta_pos)[0]
            end_offsets = [
                struct.unpack_from("<H", data, var_meta_pos + 2 + 2 * i)[0]
                for i in range(var_count)
            ]
            prev_offset = var_meta_pos + 2 + 2 * var_count
            for i, (col_idx, col) in enumerate(var_cols):
                raw_end = end_offsets[i]
                is_external = bool(raw_end & VAR_EXTERNAL_BIT)
                end_off = raw_end & VAR_OFFSET_MASK
                if is_null(col_idx):
                    result[col.name] = None
                elif is_external:
                    if overflow_reader is None:
                        raise RuntimeError("Overflow reader required for external attribute")
                    first_page_id, total_len = struct.unpack_from("<II", data, prev_offset)
                    result[col.name] = overflow_reader(first_page_id, total_len).decode("utf-8")
                else:
                    result[col.name] = data[prev_offset:end_off].decode("utf-8")
                prev_offset = end_off

        return hdr, result


# ---------------------------------------------------------------------------
# 4. Slotted Page (8 KiB Fixed-Size Page with CRC32 Checksum & Compaction)
# ---------------------------------------------------------------------------

class SlottedPage:
    """8 KiB slotted page with bidirectional growth, CRC32 checksum, and compaction."""

    def __init__(
        self,
        page_id: int,
        raw: Optional[bytearray] = None,
        page_type: PageType = PageType.HEAP_DATA,
    ) -> None:
        self.page_id = page_id
        if raw is None:
            self.buf = bytearray(PAGE_SIZE)
            self.page_type = page_type
            self.flags = 0
            self.lsn = 0
            self.lower = PAGE_HEADER_SIZE
            self.upper = PAGE_SIZE
            self.slot_count = 0
            self.checksum = 0
            self._write_header()
        else:
            if len(raw) != PAGE_SIZE:
                raise ValueError(f"Expected {PAGE_SIZE}-byte page, got {len(raw)}")
            self.buf = bytearray(raw)
            self._read_header()

    def _write_header(self) -> None:
        struct.pack_into(
            PAGE_HEADER_FORMAT,
            self.buf,
            0,
            PAGE_MAGIC,
            int(self.page_type),
            self.flags,
            self.lsn,
            self.lower,
            self.upper,
            self.slot_count,
            0,  # reserved padding for 4-byte alignment
            0,  # placeholder for checksum
        )
        self.checksum = zlib.crc32(self.buf) & 0xFFFFFFFF
        struct.pack_into("<I", self.buf, PAGE_HEADER_SIZE - 4, self.checksum)

    def _read_header(self) -> None:
        (
            magic,
            page_type,
            flags,
            lsn,
            lower,
            upper,
            slot_count,
            _reserved,
            stored_checksum,
        ) = struct.unpack_from(PAGE_HEADER_FORMAT, self.buf, 0)
        if magic != PAGE_MAGIC:
            raise ValueError(f"Corrupt page {self.page_id}: bad magic {magic:#x}")
        check_copy = bytearray(self.buf)
        struct.pack_into("<I", check_copy, PAGE_HEADER_SIZE - 4, 0)
        computed = zlib.crc32(check_copy) & 0xFFFFFFFF
        if computed != stored_checksum:
            raise ValueError(
                f"Checksum mismatch on page {self.page_id}: "
                f"stored={stored_checksum:#x}, computed={computed:#x}"
            )
        self.page_type = PageType(page_type)
        self.flags = flags
        self.lsn = lsn
        self.lower = lower
        self.upper = upper
        self.slot_count = slot_count
        self.checksum = stored_checksum

    @property
    def contiguous_free_space(self) -> int:
        return self.upper - self.lower

    def _slot_pos(self, slot_id: int) -> int:
        return PAGE_HEADER_SIZE + slot_id * SLOT_SIZE

    def get_slot(self, slot_id: int) -> tuple[int, int, SlotFlags]:
        if slot_id < 0 or slot_id >= self.slot_count:
            raise IndexError(f"Slot {slot_id} out of range (slot_count={self.slot_count})")
        offset, length, flags = struct.unpack_from(SLOT_FORMAT, self.buf, self._slot_pos(slot_id))
        return offset, length, SlotFlags(flags)

    def _set_slot(self, slot_id: int, offset: int, length: int, flags: SlotFlags) -> None:
        struct.pack_into(SLOT_FORMAT, self.buf, self._slot_pos(slot_id), offset, length, int(flags))

    def total_reclaimable_free_space(self) -> int:
        dead_bytes = sum(
            self.get_slot(sid)[1]
            for sid in range(self.slot_count)
            if self.get_slot(sid)[2] == SlotFlags.DEAD
        )
        return self.contiguous_free_space + dead_bytes

    def insert_tuple(self, payload: bytes, fillfactor: int = 100) -> Optional[int]:
        usable_budget = int((PAGE_SIZE - PAGE_HEADER_SIZE) * (fillfactor / 100.0))
        used_now = (PAGE_SIZE - self.upper) + (self.lower - PAGE_HEADER_SIZE)

        reusable_slot: Optional[int] = None
        for sid in range(self.slot_count):
            if self.get_slot(sid)[2] in (SlotFlags.UNUSED, SlotFlags.DEAD):
                reusable_slot = sid
                break

        extra_slot_bytes = 0 if reusable_slot is not None else SLOT_SIZE
        needed = len(payload) + extra_slot_bytes

        if self.contiguous_free_space < needed or (
            used_now + needed > usable_budget and self.slot_count > 0
        ):
            if self.total_reclaimable_free_space() >= needed:
                self.compact()
                used_now = (PAGE_SIZE - self.upper) + (self.lower - PAGE_HEADER_SIZE)

        if used_now + needed > usable_budget and self.slot_count > 0:
            return None
        if self.contiguous_free_space < needed:
            return None

        self.upper -= len(payload)
        self.buf[self.upper : self.upper + len(payload)] = payload

        if reusable_slot is not None:
            slot_id = reusable_slot
            self._set_slot(slot_id, self.upper, len(payload), SlotFlags.LIVE)
        else:
            slot_id = self.slot_count
            self._set_slot(slot_id, self.upper, len(payload), SlotFlags.LIVE)
            self.slot_count += 1
            self.lower += SLOT_SIZE

        self.lsn += 1
        self._write_header()
        return slot_id

    def read_tuple(self, slot_id: int) -> tuple[SlotFlags, bytes]:
        offset, length, flags = self.get_slot(slot_id)
        if flags in (SlotFlags.UNUSED, SlotFlags.DEAD):
            return flags, b""
        return flags, bytes(self.buf[offset : offset + length])

    def delete_tuple(self, slot_id: int) -> bool:
        offset, length, flags = self.get_slot(slot_id)
        if flags != SlotFlags.LIVE:
            return False
        self._set_slot(slot_id, offset, length, SlotFlags.DEAD)
        self.lsn += 1
        self._write_header()
        return True

    def update_in_place_or_mark_forwarded(self, slot_id: int, new_payload: bytes) -> bool:
        offset, old_len, flags = self.get_slot(slot_id)
        if flags != SlotFlags.LIVE:
            raise ValueError(f"Cannot update non-live slot {slot_id}")

        if len(new_payload) <= old_len:
            self.buf[offset : offset + len(new_payload)] = new_payload
            self._set_slot(slot_id, offset, len(new_payload), SlotFlags.LIVE)
            self.lsn += 1
            self._write_header()
            return True

        if self.contiguous_free_space >= len(new_payload):
            self.upper -= len(new_payload)
            self.buf[self.upper : self.upper + len(new_payload)] = new_payload
            self._set_slot(slot_id, self.upper, len(new_payload), SlotFlags.LIVE)
            self.lsn += 1
            self._write_header()
            return True

        self._set_slot(slot_id, offset, old_len, SlotFlags.DEAD)
        if self.total_reclaimable_free_space() >= len(new_payload):
            self.compact()
            self.upper -= len(new_payload)
            self.buf[self.upper : self.upper + len(new_payload)] = new_payload
            self._set_slot(slot_id, self.upper, len(new_payload), SlotFlags.LIVE)
            self.lsn += 1
            self._write_header()
            return True

        self._set_slot(slot_id, offset, old_len, SlotFlags.LIVE)
        return False

    def set_forwarded(self, slot_id: int, target_rid: RecordId) -> None:
        offset, old_len, _ = self.get_slot(slot_id)
        ptr = target_rid.pack()
        if old_len >= len(ptr):
            self.buf[offset : offset + len(ptr)] = ptr
            self._set_slot(slot_id, offset, len(ptr), SlotFlags.FORWARDED)
        else:
            if self.contiguous_free_space < len(ptr):
                self.compact()
            self.upper -= len(ptr)
            self.buf[self.upper : self.upper + len(ptr)] = ptr
            self._set_slot(slot_id, self.upper, len(ptr), SlotFlags.FORWARDED)
        self.lsn += 1
        self._write_header()

    def compact(self) -> int:
        live_items: list[tuple[int, bytes, SlotFlags]] = []
        for sid in range(self.slot_count):
            offset, length, flags = self.get_slot(sid)
            if flags in (SlotFlags.LIVE, SlotFlags.FORWARDED):
                live_items.append((sid, bytes(self.buf[offset : offset + length]), flags))
            elif flags == SlotFlags.DEAD:
                self._set_slot(sid, 0, 0, SlotFlags.UNUSED)

        old_free = self.contiguous_free_space
        new_upper = PAGE_SIZE
        self.buf[self.lower : PAGE_SIZE] = b"\x00" * (PAGE_SIZE - self.lower)
        for sid, payload, flags in live_items:
            new_upper -= len(payload)
            self.buf[new_upper : new_upper + len(payload)] = payload
            self._set_slot(sid, new_upper, len(payload), flags)

        self.upper = new_upper
        self.lsn += 1
        self._write_header()
        return self.contiguous_free_space - old_free

    def to_bytes(self) -> bytes:
        self._write_header()
        return bytes(self.buf)


# ---------------------------------------------------------------------------
# 5. Persistent Heap Table File with Overflow Pages & Free Space Map (FSM)
# ---------------------------------------------------------------------------

@dataclass
class StorageMetrics:
    pages_read: int = 0
    pages_written: int = 0
    forwarding_hops: int = 0
    overflow_pages_allocated: int = 0
    overflow_pages_read: int = 0


class HeapTableFile:
    """Disk-backed heap file supporting slotted pages, overflow chains, and FSM."""

    def __init__(self, path: str, schema: TableSchema, fillfactor: int = 100) -> None:
        self.path = path
        self.schema = schema
        self.fillfactor = fillfactor
        self.serializer = RowSerializer(schema)
        self.metrics = StorageMetrics()
        self.fsm: dict[int, int] = {}
        self.num_pages = 0

        if not os.path.exists(path):
            with open(path, "wb"):
                pass
        else:
            file_size = os.path.getsize(path)
            if file_size % PAGE_SIZE != 0:
                raise ValueError(f"Heap file size {file_size} is not a multiple of {PAGE_SIZE}")
            self.num_pages = file_size // PAGE_SIZE
            for pid in range(self.num_pages):
                page = self._read_page(pid)
                if page.page_type == PageType.HEAP_DATA:
                    self.fsm[pid] = page.contiguous_free_space

    def _read_page(self, page_id: int) -> SlottedPage:
        with open(self.path, "rb") as f:
            f.seek(page_id * PAGE_SIZE)
            raw = f.read(PAGE_SIZE)
        self.metrics.pages_read += 1
        return SlottedPage(page_id=page_id, raw=bytearray(raw))

    def _write_page(self, page: SlottedPage) -> None:
        with open(self.path, "r+b") as f:
            f.seek(page.page_id * PAGE_SIZE)
            f.write(page.to_bytes())
        self.metrics.pages_written += 1
        if page.page_type == PageType.HEAP_DATA:
            self.fsm[page.page_id] = page.contiguous_free_space

    def _allocate_page(self, page_type: PageType) -> SlottedPage:
        page_id = self.num_pages
        self.num_pages += 1
        page = SlottedPage(page_id=page_id, page_type=page_type)
        self._write_page(page)
        return page

    def _write_overflow_chain(self, data: bytes) -> int:
        chunks = [
            data[i : i + OVERFLOW_PAYLOAD_CAPACITY]
            for i in range(0, len(data), OVERFLOW_PAYLOAD_CAPACITY)
        ]
        next_pid = 0xFFFFFFFF
        first_pid = 0xFFFFFFFF
        for chunk in reversed(chunks):
            page = self._allocate_page(PageType.OVERFLOW)
            self.metrics.overflow_pages_allocated += 1
            struct.pack_into(
                OVERFLOW_HEADER_FORMAT, page.buf, PAGE_HEADER_SIZE, next_pid, len(data), len(chunk), 0
            )
            start = PAGE_HEADER_SIZE + OVERFLOW_HEADER_SIZE
            page.buf[start : start + len(chunk)] = chunk
            page.lower = start + len(chunk)
            page.lsn += 1
            self._write_page(page)
            next_pid = page.page_id
            first_pid = page.page_id
        return first_pid

    def _read_overflow_chain(self, first_page_id: int, total_len: int) -> bytes:
        out = bytearray()
        pid = first_page_id
        while pid != 0xFFFFFFFF:
            page = self._read_page(pid)
            self.metrics.overflow_pages_read += 1
            next_pid, _, chunk_len, _ = struct.unpack_from(
                OVERFLOW_HEADER_FORMAT, page.buf, PAGE_HEADER_SIZE
            )
            start = PAGE_HEADER_SIZE + OVERFLOW_HEADER_SIZE
            out.extend(page.buf[start : start + chunk_len])
            pid = next_pid
        if len(out) != total_len:
            raise ValueError(f"Overflow length mismatch: expected {total_len}, got {len(out)}")
        return bytes(out)

    def insert(self, row: dict[str, Any], xmin: int = 1) -> RecordId:
        payload = self.serializer.serialize(
            row, xmin=xmin, overflow_writer=self._write_overflow_chain
        )
        needed = len(payload) + SLOT_SIZE
        for pid, free_bytes in self.fsm.items():
            if free_bytes >= needed:
                page = self._read_page(pid)
                slot_id = page.insert_tuple(payload, fillfactor=self.fillfactor)
                if slot_id is not None:
                    self._write_page(page)
                    return RecordId(page_id=pid, slot_id=slot_id)

        page = self._allocate_page(PageType.HEAP_DATA)
        slot_id = page.insert_tuple(payload, fillfactor=self.fillfactor)
        if slot_id is None:
            raise ValueError(f"Tuple of {len(payload)} bytes exceeds single-page capacity")
        self._write_page(page)
        return RecordId(page_id=page.page_id, slot_id=slot_id)

    def fetch(self, rid: RecordId) -> Optional[dict[str, Any]]:
        page = self._read_page(rid.page_id)
        flags, raw = page.read_tuple(rid.slot_id)
        if flags in (SlotFlags.UNUSED, SlotFlags.DEAD):
            return None
        if flags == SlotFlags.FORWARDED:
            self.metrics.forwarding_hops += 1
            return self.fetch(RecordId.unpack(raw))
        _, row = self.serializer.deserialize(raw, overflow_reader=self._read_overflow_chain)
        return row

    def update(self, rid: RecordId, new_row: dict[str, Any], xmin: int = 2) -> RecordId:
        new_payload = self.serializer.serialize(
            new_row, xmin=xmin, overflow_writer=self._write_overflow_chain
        )
        page = self._read_page(rid.page_id)
        if page.update_in_place_or_mark_forwarded(rid.slot_id, new_payload):
            self._write_page(page)
            return rid

        new_rid = self.insert(new_row, xmin=xmin)
        page.set_forwarded(rid.slot_id, new_rid)
        self._write_page(page)
        return rid

    def delete(self, rid: RecordId) -> bool:
        page = self._read_page(rid.page_id)
        flags, raw = page.read_tuple(rid.slot_id)
        if flags == SlotFlags.FORWARDED:
            self.delete(RecordId.unpack(raw))
            page._set_slot(rid.slot_id, 0, 0, SlotFlags.DEAD)
            self._write_page(page)
            return True
        ok = page.delete_tuple(rid.slot_id)
        if ok:
            self._write_page(page)
        return ok

    def scan(self) -> Iterator[tuple[RecordId, dict[str, Any]]]:
        for pid in range(self.num_pages):
            page = self._read_page(pid)
            if page.page_type != PageType.HEAP_DATA:
                continue
            for sid in range(page.slot_count):
                flags, raw = page.read_tuple(sid)
                if flags == SlotFlags.LIVE:
                    _, row = self.serializer.deserialize(
                        raw, overflow_reader=self._read_overflow_chain
                    )
                    yield RecordId(pid, sid), row
```

### 21. Verified automated tests (8 correctness checks)

All 8 tests below were executed locally against the code above:

| # | Test Case | Verified Invariant | Status |
| --- | --- | --- | --- |
| 1 | Binary round-trip with `NULL`s and `DECIMAL_SCALED` | Exact lossless encode/decode of fixed + var columns + null bitmap | Passed |
| 2 | 10,500-byte attribute spillover | Allocates 2 linked 8 KiB overflow pages; reassembles exact UTF-8 string | Passed |
| 3 | Single-bit disk corruption injection | CRC32 header verification raises `ValueError("Checksum mismatch ...")` | Passed |
| 4 | Row expansion on 100%-full page (`fillfactor=100`) | Relocates row, writes 6B forwarding stub, `forwarding_hops` increments by 1 | Passed |
| 5 | Same expansion with `fillfactor=70` | Absorbed on same page; `forwarding_hops == 0` | Passed |
| 6 | Delete + automatic in-page compaction | Reclaims 3,000-byte dead hole and reuses `slot_id == 0` | Passed |
| 7 | Sequential scan after update + delete | Skips `DEAD` and `FORWARDED` stubs; exact live row count (179) | Passed |
| 8 | Persistence across reopen | Reopening `HeapTableFile` rebuilds FSM and reads committed rows cleanly | Passed |

---

## Part VIII — Performance analysis and resource modeling

### 22. Modeling I/O and buffer-pool impact of row width

Because every page read pulls $P$ bytes from storage into the buffer pool regardless of how many rows you need, **row width directly scales three critical hardware bottlenecks**:

1. **Sequential scan I/O throughput:** If storage sustains $B_{\text{seq}}$ MiB/s, scanning $T$ rows takes:

$$t_{\text{scan}} = \frac{N_{\text{pages}} \times P}{B_{\text{seq}}}$$

Reducing average row size by 30% (via alignment ordering, narrowing `BIGINT`→`INT`, or `ROW` compression) reduces scan time by 30% **linearly**.

2. **Buffer-pool working-set coverage:** With $M_{\text{BP}}$ bytes of buffer pool, the maximum number of hot rows resident in RAM without eviction is:

$$T_{\text{hot}} = \left\lfloor \frac{M_{\text{BP}}}{P} \right\rfloor \times N_{\text{rows}}$$

If dead tuples or 40% page fragmentation halve $N_{\text{rows}}$, your effective buffer pool shrinks by 50% — pushing a previously RAM-resident workload onto disk IOPS.

3. **Forwarding-pointer amplification:** If a fraction $f_{\text{fwd}}$ of lookups hit a forwarded record, the expected physical/logical reads per lookup rises from $1$ to:

$$E[\text{reads per lookup}] = 1 + f_{\text{fwd}}$$

On random I/O workloads where disk latency dominates, even $f_{\text{fwd}} = 0.25$ adds 25% latency to every point read.

### 23. Local MiniDB v0.2 observed fillfactor comparison

From executing Tests 4 and 5 locally on 180 `orders` rows (`fillfactor=100` vs `fillfactor=70`) followed by a 1,500-byte expansion of row 0:

| Configuration | Heap Pages | Live Tuples | Forwarded Stubs | Forwarding Hops on Fetch | Avg Free Bytes/Page |
| --- | ---: | ---: | ---: | ---: | ---: |
| `fillfactor=100` (measured locally) | 2 | 179 (after 1 delete) | 1 | 1 | 1,713.0 |
| `fillfactor=70` (measured locally) | 2 | 180 | 0 | 0 | 1,715.5 |

At `fillfactor=100`, Page 0 had zero headroom for the 1,500-byte expansion and immediately created a forwarding pointer; at `fillfactor=70`, the reserved headroom absorbed the expansion in-place with zero forwarding hops.

---

## Part IX — Observability, profiling and diagnostics

### 24. SQL Server 2022 / 2025 page and row diagnostics

#### 24.1 Detect fragmentation, page density, and forwarded records

```sql
SELECT
    OBJECT_NAME(ps.object_id) AS table_name,
    ps.index_type_desc,
    ps.alloc_unit_type_desc,
    ps.page_count,
    ps.avg_page_space_used_in_percent,
    ps.avg_fragmentation_in_percent,
    ps.forwarded_record_count,
    ps.min_record_size_in_bytes,
    ps.max_record_size_in_bytes,
    ps.avg_record_size_in_bytes
FROM sys.dm_db_index_physical_stats(
    DB_ID(), OBJECT_ID('dbo.orders'), NULL, NULL, 'DETAILED'
) AS ps;
```

> [!WARNING]
> `'DETAILED'` mode scans every page of the index/heap and can saturate I/O on multi-terabyte tables. Use `'SAMPLED'` for large production tables or run `'DETAILED'` against a restored copy / readable secondary.

#### 24.2 Inspect raw page bytes and slot arrays (`DBCC PAGE`)

```sql
-- Find allocated page IDs for a table (SQL Server 2012+ replacement for DBCC IND)
SELECT allocated_page_file_id, allocated_page_page_id, page_type_desc, page_free_space_percent
FROM sys.dm_db_database_page_allocations(DB_ID(), OBJECT_ID('dbo.orders'), NULL, NULL, 'DETAILED')
WHERE is_allocated = 1;

-- Dump Page Header, Slot Array, and Decoded Records (requires sysadmin; test/lab only)
DBCC TRACEON(3604);
DBCC PAGE('LabDB', 1, 512, 3); -- Style 3: header + decoded columns per slot
```

### 25. PostgreSQL 18 page, tuple, and HOT diagnostics

#### 25.1 Inspect page headers and line pointers (`pageinspect` extension)

```sql
CREATE EXTENSION IF NOT EXISTS pageinspect;

-- 1. Inspect 24-byte page header of block 0
SELECT lsn, checksum, flags, lower, upper, special, pagesize, prune_xid
FROM page_header(get_raw_page('orders', 0));

-- 2. Inspect line pointers (lp), tuple headers, xmin/xmax, t_ctid, and infomask flags
SELECT lp, lp_off, lp_flags, lp_len, t_xmin, t_xmax, t_ctid, t_hoff,
       to_hex(t_infomask) AS infomask, to_hex(t_infomask2) AS infomask2
FROM heap_page_items(get_raw_page('orders', 0))
LIMIT 20;
```

#### 25.2 Measure dead-tuple bloat and HOT update ratio

```sql
CREATE EXTENSION IF NOT EXISTS pgstattuple;

-- Exact live vs dead byte breakdown (scans full table; use pgstattuple_approx for large tables)
SELECT table_len, tuple_count, tuple_percent, dead_tuple_count, dead_tuple_percent, free_percent
FROM pgstattuple('orders');

-- Check HOT update efficiency from cumulative stats
SELECT relname, n_tup_upd, n_tup_hot_upd,
       ROUND(100.0 * n_tup_hot_upd / NULLIF(n_tup_upd, 0), 2) AS hot_pct
FROM pg_stat_user_tables
WHERE relname = 'orders';
```

### 26. MySQL 8.4 LTS (InnoDB) page and row-format diagnostics

```sql
-- 1. Check row format, average row length, and data_free (fragmented extents)
SELECT table_name, engine, row_format, table_rows, avg_row_length,
       data_length, index_length, data_free
FROM information_schema.tables
WHERE table_schema = DATABASE() AND table_name = 'orders';

-- 2. Inspect InnoDB buffer pool pages for a table
SELECT space, page_number, page_type, number_records, data_size, compressed_size
FROM information_schema.innodb_buffer_page
WHERE table_name LIKE '%orders%'
LIMIT 20;
```

For offline binary inspection of `.ibd` tablespace metadata (column order, row format, version), MySQL 8.4 ships with the native `ibd2sdi` CLI utility (`ibd2sdi /var/lib/mysql/appdb/orders.ibd`).

---

## Part X — Failure scenarios and recovery behavior

### 27. Physical storage failure catalog

| Failure Scenario | Root Mechanism | Symptoms / Telemetry | Recovery / Remediation |
| --- | --- | --- | --- |
| **Torn Page / Silent Bit Rot** | Power loss mid-write without battery-backed cache, or failing SSD/SAN sector | SQL Server **Error 824** (I/O checksum error); PostgreSQL `invalid page in block N`; InnoDB `Database page corruption on disk` | Restore from verified backup + PITR (or SQL Server single-page restore / PostgreSQL `full_page_writes` / InnoDB doublewrite recovery for crash-only tears) |
| **Heap Forwarding Storm** | SQL Server heap with variable-length columns updated from `NULL` to large strings | `forwarded_record_count` climbing; logical reads jump 2× on scans and lookups | Add a proper `CLUSTERED` index (preferred) or run `ALTER TABLE ... REBUILD` |
| **PostgreSQL HOT Exhaustion & Table Bloat** | `fillfactor=100` on update-heavy table OR long-running idle transaction blocking `VACUUM` horizon | `hot_pct` drops near 0%; table grows 3×–10×; `n_dead_tup` spikes | Lower `fillfactor` (70–85%), terminate idle-in-transaction sessions, tune autovacuum, reclaim with `pg_repack` |
| **InnoDB `Row size too large (> 8126)`** | Too many `VARCHAR` columns or `ROW_FORMAT=COMPACT` (768 B inline prefix per LOB) exceeding half a 16 KiB page | `ERROR 1118 (42000): Row size too large (> 8126)` on `INSERT`/`UPDATE` | Switch to `ROW_FORMAT=DYNAMIC` (20 B external pointer), normalize wide tables, or increase `innodb_page_size` (requires re-init) |
| **TOAST Bloat / OID Contention** | High-churn updates on large `jsonb`/`text` columns creating millions of TOAST chunks | `pg_total_relation_size` dwarfs `pg_relation_size`; slow TOAST chunk OID allocation | Split immutable blobs into separate table; avoid rewriting unchanged large columns on every update |

---

## Part XI — Optimization engineering and anti-patterns

### 28. High-leverage physical layout optimizations

1. **Order columns by descending alignment in PostgreSQL (`8B -> 4B -> 2B -> 1B -> variable`):** Eliminates internal padding bytes at zero runtime cost.
2. **Tune `fillfactor` for update-heavy tables:**
   - Append-only tables (logs, immutable ledgers): **`fillfactor = 100`** (maximize scan and buffer-pool density).
   - High-update tables (account balances, session state, order status): **`fillfactor = 70–85`** to keep PostgreSQL HOT updates on the same page and prevent SQL Server/InnoDB mid-page splits.
3. **Separate cold wide LOB/JSON payloads from hot transactional rows (vertical partitioning):** Keeping a 15 KiB JSON payload out of a 120-byte `orders` table prevents page density from collapsing and stops `SELECT *` queries from thrashing the buffer pool with overflow reads.
4. **Use SQL Server `ROW` / `PAGE` compression on large OLTP/warehouse tables:** `ROW` compression stores fixed-width `INT`/`BIGINT`/`DECIMAL` in minimal variable-length bytes (e.g., `BIGINT` value `42` takes 1 byte instead of 8), frequently cutting table size and logical reads by 30–60% for a small CPU cost.
5. **Avoid random UUIDv4 as a clustered primary key (SQL Server & InnoDB):** Random inserts land in the middle of full B-tree leaf pages, triggering constant 50/50 page splits (leaving pages ~69% full) and heavy WAL/redo amplification. Prefer monotonic `BIGINT IDENTITY`, `NEWSEQUENTIALID()`, or **UUIDv7** (time-ordered).

### 29. Physical row & page anti-patterns

| Anti-Pattern | Why It Hurts at the Byte Level | Engineering Fix |
| --- | --- | --- |
| `CHAR(200)` instead of `VARCHAR(200)` | Pads every short string with trailing spaces on disk and in RAM, slashing `N_rows` per page | Use `VARCHAR` / `TEXT` |
| `SELECT *` on tables with TOAST / LOB columns | Forces engine to chase external overflow pointers and decompress megabytes of unused blobs | Project only required columns |
| Leaving high-churn OLTP tables as SQL Server Heaps | Creates forwarded records and cannot reclaim empty pages easily without `TABLOCK` or rebuild | Define a narrow, monotonic `CLUSTERED` index |
| Disabling page checksums or `full_page_writes` for benchmark speed | Turns silent storage faults or power losses into undetectable data corruption | Keep `CHECKSUM` / `data_checksums` / doublewrite **ON** in production |
| Updating an indexed `updated_at` column on every row touch in PostgreSQL | Breaks HOT eligibility on every single update, forcing writes into *every* index | Index `updated_at` only if queried, or decouple hot counters into a separate table |

---

## Part XII — Enterprise banking and financial scenarios

### 30. Case study 1 — Last-page `PAGELATCH_EX` contention on an append-only ledger

**Scenario:** A core banking double-entry `ledger_entries` table in SQL Server 2022 uses `BIGINT IDENTITY` as its `CLUSTERED PRIMARY KEY` and processes 18,000 inserts/second across 64 concurrent payment workers.

**Physical root cause:** Because every new row has a monotonically increasing key, all 64 worker threads compete for an **exclusive physical page latch (`PAGELATCH_EX`)** on the single right-most leaf page of the B-tree to advance the page's free-space pointer and append slot entries. Even with sub-millisecond NVMe storage and 100% buffer-pool cache hit ratio, throughput plateaus due to in-memory page-latch serialization.

**Engineering mitigations:**

1. **SQL Server `OPTIMIZE_FOR_SEQUENTIAL_KEY = ON`:** Uses a flow-control scheduler to limit concurrent threads queueing on the last page, reducing convoy stalls without changing the schema.
2. **Hash-bucketed composite clustering key `(hash_bucket TINYINT, entry_id BIGINT)`** (e.g., `hash_bucket = entry_id % 16` or `@@SPID % 16`): Spreads concurrent appends across 16 distinct leaf pages simultaneously, reducing `PAGELATCH_EX` contention by ~16× while keeping sequential page fill near 100%.

### 31. Case study 2 — Hot settlement account updates exhausting PostgreSQL HOT chains

**Scenario:** A PostgreSQL 18 `account_balances` table (`fillfactor = 100`, 6 secondary indexes including `updated_at`) receives 4,000 balance updates/second on 200 hot omnibus settlement accounts.

**Physical root cause:** Two compounding page-level failures occur:
1. Indexing `updated_at` guarantees that **0% of updates qualify for HOT** — every balance change inserts new entries into all 6 secondary indexes.
2. Even after dropping the `updated_at` index, `fillfactor = 100` leaves zero free bytes on the home page, forcing new tuple versions onto other pages and still breaking HOT.

**Engineering fix:**
1. Drop or decouple the index on `updated_at`.
2. Rebuild with `ALTER TABLE account_balances SET (fillfactor = 70);` followed by `pg_repack` so each 8 KiB page retains ~2.4 KiB of headroom for same-page HOT versions and on-the-fly `heap_page_prune_and_freeze()`.
3. For ultra-hot omnibus accounts (> 1,000 updates/sec on a single row), shard the balance into $K$ sub-buckets (`account_id, bucket_id`) summed at read time to eliminate row-lock and page-latch bottlenecks altogether.

### 32. Case study 3 — Exact currency encoding density (`DECIMAL` vs scaled `BIGINT`)

Financial systems must **never** store monetary amounts in binary floating-point (`FLOAT` / `DOUBLE`) because base-2 fractions cannot represent `$0.10` exactly. At the physical row level, exact decimal representations differ significantly across engines:

| Engine | Type for 19-digit, 4-decimal amount (`±999,999,999,999,999.9999`) | Physical Storage Size | Alignment / Notes |
| --- | --- | ---: | --- |
| **SQL Server** | `DECIMAL(19,4)` | **9 bytes** (fixed; 5 bytes for precision 1–9) | Variable-width under `ROW` compression |
| **PostgreSQL 18** | `NUMERIC(19,4)` | **~11–13 bytes** (variable `varlena` + base-10000 digits) | 4-byte aligned; slower arithmetic than `int64` |
| **MySQL 8.4 InnoDB** | `DECIMAL(19,4)` | **9 bytes** (packed binary, 4 bytes per 9 digits) | Exact fixed-width |
| **Cross-Engine Alternative** | `BIGINT` minor units (e.g., scaled by $10^4$) | **8 bytes** (fixed) | Native CPU 64-bit integer ALU; requires explicit scale contract in schema/domain layer |

On a 500-million-row ledger table in PostgreSQL, storing `amount_scaled BIGINT` (8 bytes, native CPU arithmetic) instead of `NUMERIC(19,4)` (~12 bytes + 1–4B `varlena` header) saves ~2.5–3.5 GiB of table + index storage and measurably reduces CPU deserialization overhead — provided every consumer enforces the currency scale invariant.

---

## Part XIII — Reproducible practical laboratories

> [!NOTE]
> Per the curriculum Laboratory Standard, **MiniDB v0.2** experiments below were executed locally and report exact observed values. Commercial database SQL labs (PostgreSQL 18 / SQL Server / MySQL 8.4) provide complete runnable scripts and clearly label expected outcomes as **modeled / expected** until you execute them in your local container lab.

### 33. Laboratory 01 — Measure fillfactor and forwarding pointers in MiniDB v0.2

- **Objective:** Quantify how `fillfactor=100` vs `fillfactor=70` impacts page allocation and forwarding-pointer hops during variable-length row expansion.
- **Prerequisites:** Python 3.10+ and `minidb_storage.py` from Part VII.
- **Configuration:** 8 KiB pages (`PAGE_SIZE = 8192`), CRC32 checksums enabled, 180 `orders` rows initially inserted with 5-byte `notes`, followed by expanding `order_id = 0` to a 1,500-byte `notes` payload.
- **Executable code:** Run `python3 minidb_storage.py` (Tests 4 & 5 in Part VII, or invoke `HeapTableFile` with `fillfactor=100` and `fillfactor=70`).
- **Baseline evidence (measured locally, `fillfactor=100`):** `heap_pages = 2`, `forwarded_stubs = 1`, `forwarding_hops = 1` on `fetch(rids[0])`.
- **Candidate optimization (`fillfactor=70`):** Reserve 30% free space per page on insert.
- **Candidate evidence (measured locally, `fillfactor=70`):** `heap_pages = 2`, `forwarded_stubs = 0`, `forwarding_hops = 0` on `fetch(rids[0])`.
- **Correctness & validation:** Assert `heap.fetch(rid) == expanded` for both runs and verify sequential `scan()` returns exact live row count without double-counting forwarded stubs.
- **Cleanup:** `tempfile.TemporaryDirectory()` removes temporary `.heap` files automatically.

### 34. Laboratory 02 — PostgreSQL 18 column alignment padding & HOT update lab

- **Objective:** Verify exact byte savings from descending-alignment column ordering and observe HOT chains directly inside 8 KiB pages with `pageinspect`.
- **Prerequisites:** Local PostgreSQL 18 container (`docker run --name pg18-lab -e POSTGRES_PASSWORD=lab -p 5432:5432 -d postgres:18`) with `pageinspect` and `pgstattuple`.
- **Reproducible setup & baseline:**

```sql
CREATE EXTENSION IF NOT EXISTS pageinspect;
CREATE EXTENSION IF NOT EXISTS pgstattuple;

-- Baseline: poor alignment ordering (expected ~88B tuple + 4B lp = 92B/row)
CREATE TABLE ledger_poor (
    is_reversed   boolean     NOT NULL,
    entry_id      bigint      NOT NULL,
    currency_code smallint    NOT NULL,
    account_id    bigint      NOT NULL,
    status_flag   boolean     NOT NULL,
    amount_cents  bigint      NOT NULL,
    branch_id     integer     NOT NULL,
    created_at    timestamptz NOT NULL
);

-- Candidate: descending alignment ordering (expected ~64B tuple + 4B lp = 68B/row)
CREATE TABLE ledger_opt (
    entry_id      bigint      NOT NULL,
    account_id    bigint      NOT NULL,
    amount_cents  bigint      NOT NULL,
    created_at    timestamptz NOT NULL,
    branch_id     integer     NOT NULL,
    currency_code smallint    NOT NULL,
    is_reversed   boolean     NOT NULL,
    status_flag   boolean     NOT NULL
);

INSERT INTO ledger_poor
SELECT false, g, 840, g % 10000, true, g * 100, (g % 50)::int, now()
FROM generate_series(1, 500000) AS g;

INSERT INTO ledger_opt
SELECT entry_id, account_id, amount_cents, created_at, branch_id, currency_code, is_reversed, status_flag
FROM ledger_poor;

-- Investigation: compare physical sizes and raw tuple lengths on page 0
SELECT 'ledger_poor' AS tbl, pg_relation_size('ledger_poor') AS bytes,
       (SELECT avg(lp_len) FROM heap_page_items(get_raw_page('ledger_poor', 0))) AS avg_tuple_bytes
UNION ALL
SELECT 'ledger_opt', pg_relation_size('ledger_opt'),
       (SELECT avg(lp_len) FROM heap_page_items(get_raw_page('ledger_opt', 0)));
```

- **Expected observations (modeled from Part II math; execute locally to measure):**
  - `ledger_poor`: `avg_tuple_bytes = 88`, ~5,682 pages (~44.4 MiB).
  - `ledger_opt`: `avg_tuple_bytes = 64`, ~4,167 pages (~32.6 MiB) — **~26.7% physical size reduction**.
- **Correctness validation:** `SELECT count(*), sum(amount_cents) FROM ledger_poor` must equal `ledger_opt`.
- **Cleanup:** `DROP TABLE ledger_poor, ledger_opt;`

### 35. Laboratory 03 — SQL Server heap forwarded records versus clustered table

- **Objective:** Reproduce heap forwarded records when expanding `VARCHAR` columns and measure the logical-read reduction after adding a clustered index.
- **Prerequisites:** SQL Server 2022/2025 container or local instance.
- **Reproducible setup:**

```sql
CREATE TABLE dbo.orders_heap (
    order_id BIGINT NOT NULL,
    status   VARCHAR(20) NOT NULL,
    notes    VARCHAR(2000) NULL
);

-- Insert 10,000 narrow rows (fills pages tightly)
WITH n AS (
    SELECT TOP (10000) ROW_NUMBER() OVER (ORDER BY (SELECT NULL)) AS id
    FROM sys.all_objects a CROSS JOIN sys.all_objects b
)
INSERT INTO dbo.orders_heap (order_id, status, notes)
SELECT id, 'NEW', NULL FROM n;

-- Expand every 4th row to trigger forwarding pointers
UPDATE dbo.orders_heap
SET notes = REPLICATE('X', 1200)
WHERE order_id % 4 = 0;

-- Baseline evidence: inspect forwarded_record_count and scan logical reads
SELECT page_count, forwarded_record_count, avg_page_space_used_in_percent
FROM sys.dm_db_index_physical_stats(DB_ID(), OBJECT_ID('dbo.orders_heap'), 0, NULL, 'DETAILED');

SET STATISTICS IO ON;
SELECT COUNT(*) FROM dbo.orders_heap WHERE notes IS NOT NULL;
SET STATISTICS IO OFF;

-- Candidate optimization: convert heap to clustered table (or rebuild)
CREATE CLUSTERED INDEX CX_orders_heap ON dbo.orders_heap (order_id);

-- Candidate evidence: verify forwarded_record_count = 0 and compare logical reads
SELECT page_count, forwarded_record_count, avg_page_space_used_in_percent
FROM sys.dm_db_index_physical_stats(DB_ID(), OBJECT_ID('dbo.orders_heap'), 1, NULL, 'DETAILED');
```

- **Expected observations (modeled):** `forwarded_record_count` rises into the thousands after the `UPDATE`, inflating scan logical reads well above `page_count`. After `CREATE CLUSTERED INDEX`, `forwarded_record_count` drops to `0` and logical reads equal leaf `page_count`.
- **Cleanup:** `DROP TABLE dbo.orders_heap;`

---

## Part XIV — Production readiness, deployment and rollback

### 36. Physical storage production readiness checklist

- [ ] **Page checksums enabled everywhere:** SQL Server `PAGE_VERIFY = CHECKSUM`, PostgreSQL initialized with `--data-checksums` (or `pg_checksums --enable` offline), MySQL `innodb_checksum_algorithm = crc32`.
- [ ] **Torn-page protection active:** PostgreSQL `full_page_writes = on`; InnoDB `innodb_doublewrite = ON`.
- [ ] **Row format standardized:** MySQL InnoDB tables use `ROW_FORMAT = DYNAMIC` (not legacy `COMPACT` or `REDUNDANT`).
- [ ] **No unmonitored OLTP heaps in SQL Server:** Every transactional table has a narrow, monotonic `CLUSTERED` index (or explicit justification + `forwarded_record_count` alert).
- [ ] **Fillfactor policy documented:** Append-only tables at `100`; high-update tables tuned to `70–85` with `hot_pct` (PostgreSQL) or page-split rate (SQL Server/InnoDB) monitored.
- [ ] **Automated corruption alerting:** Alert immediately on SQL Server Error 823/824/825, PostgreSQL `checksum_failures > 0` in `pg_stat_database`, and InnoDB page corruption log events.

### 37. Safe online deployment & rollback of physical layout changes

Changing `fillfactor`, reordering columns, or rebuilding fragmented tables alters physical pages on disk and can trigger heavy WAL/redo spikes and table locks if executed carelessly:

| Operation | Safe Online Procedure | Rollback Plan |
| --- | --- | --- |
| **Lower PostgreSQL `fillfactor`** | `ALTER TABLE t SET (fillfactor = 80);` (metadata-only, instant) → gradually applies to new pages, or rewrite online via `pg_repack` during low traffic | `ALTER TABLE t RESET (fillfactor);` (instant metadata revert) |
| **SQL Server `REBUILD` / Compression** | `ALTER INDEX ALL ON dbo.t REBUILD WITH (ONLINE = ON, MAXDOP = 4, RESUMABLE = ON);` (Enterprise/Azure SQL) | Pause/abort resumable rebuild (`ALTER INDEX ... ABORT`), or revert `DATA_COMPRESSION = NONE` |
| **MySQL `ROW_FORMAT=DYNAMIC`** | `ALTER TABLE t ROW_FORMAT=DYNAMIC, ALGORITHM=INPLACE, LOCK=NONE;` (verify `ALGORITHM=INPLACE` first in staging) | Rebuild back to prior format only if compatibility bug found (rare) |
| **Column reordering in PostgreSQL** | Apply on new tables at design time, or during a planned expand-contract / logical-replication migration (never `ALTER TABLE` rewrite under peak lock contention) | Cut traffic back to original table before dropping it |

---

## Part XV — Engineering decision matrices and ADRs

### 38. Physical storage & row-format decision matrix

| Workload Profile | Recommended Organization | Fillfactor | Compression / LOB Strategy |
| --- | --- | ---: | --- |
| **Append-only immutable ledger / audit log** | Clustered monotonic PK (SQL Server/InnoDB) or Heap + BRIN/B-tree (PG) | `100` | `ROW`/`PAGE` compression (SQL Server); `lz4` TOAST (PG) |
| **High-update OLTP state (balances, sessions)** | Clustered PK or PG Heap with non-indexed hot columns | `70–80` | Keep rows narrow (< 256 B); separate JSON/blobs vertically |
| **Wide document / JSON payload table** | Separate `payloads` table joined by PK | `100` | PostgreSQL `EXTERNAL`/`EXTENDED` (`lz4`); InnoDB `DYNAMIC` |
| **High-concurrency monotonic insert table** | Hash-bucketed clustered PK or `OPTIMIZE_FOR_SEQUENTIAL_KEY` | `100` | Avoid `UUIDv4` clustering keys; prefer `BIGINT` or `UUIDv7` |

### 39. ADR-022: Standard physical row layout & page-integrity policy

- **Status:** Accepted (Phase 02 Reference Architecture)
- **Context:** Uncontrolled row widths, misaligned PostgreSQL schemas, default `fillfactor=100` on hot-update tables, and disabled checksums cause preventable I/O bloat, HOT-chain collapse, and silent corruption.
- **Decision:**
  1. Mandate hardware-accelerated page checksums and torn-page protection on all production databases.
  2. Enforce descending alignment ordering (`8B -> 4B -> 2B -> 1B -> varlen`) in PostgreSQL DDL reviews for tables projected to exceed 10M rows.
  3. Set `fillfactor = 75–85` on update-heavy OLTP tables and `100` on append-only ledgers.
  4. Require vertical separation for variable-length columns averaging > 1 KiB when the parent table exceeds 10M rows.
- **Consequences:** Slightly stricter DDL review discipline and 15–25% higher initial disk allocation on tuned hot-update tables, traded for sustained HOT update rates (> 85%), lower tail latency, and immediate hardware-fault detection.

### 40. Essential physical-internals formulas

| Formula | Meaning |
| --- | --- |
| $U = \lfloor (P - H_{\text{page}} - S_{\text{special}}) \times F \rfloor$ | Usable page byte budget at fillfactor $F$ |
| $N_{\text{rows}} = \lfloor U / (R_{\text{tuple}} + E_{\text{slot}}) \rfloor$ | Maximum rows per page |
| $N_{\text{pages}} = \lceil T / N_{\text{rows}} \rceil$ | Total pages required for $T$ rows |
| $\eta = (N_{\text{rows}} \times R_{\text{user}}) / P$ | Effective user-data storage utilization |
| $o_{\text{aligned}} = \lceil o / a_i \rceil \times a_i$ | Next aligned byte offset for alignment $a_i$ |
| $E[\text{reads}] = 1 + f_{\text{fwd}}$ | Expected page reads per lookup with forwarding fraction $f_{\text{fwd}}$ |

---

## Part XVI — Summary, reusable reference and official documentation

### 41. Official documentation and source-code references

#### SQL Server 2022 / 2025

| Resource | Reference |
| --- | --- |
| Pages and Extents Architecture Guide | [Microsoft Learn — Pages and Extents](https://learn.microsoft.com/en-us/sql/relational-databases/pages-and-extents-architecture-guide) |
| Row-Overflow & LOB Data | [Microsoft Learn — Row-Overflow Data Exceeding 8 KB](https://learn.microsoft.com/en-us/sql/relational-databases/pages-and-extents-architecture-guide#large-row-support) |
| Physical Index/Heap Diagnostics | [sys.dm_db_index_physical_stats](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-db-index-physical-stats-transact-sql) |
| Data Compression (`ROW` / `PAGE`) | [Microsoft Learn — Data Compression](https://learn.microsoft.com/en-us/sql/relational-databases/data-compression/data-compression) |

#### PostgreSQL 18

| Resource | Reference |
| --- | --- |
| Database Page Layout | [PostgreSQL 18 Docs — Database Page Layout](https://www.postgresql.org/docs/18/storage-page-layout.html) |
| TOAST Storage | [PostgreSQL 18 Docs — TOAST](https://www.postgresql.org/docs/18/storage-toast.html) |
| Heap-Only Tuples (HOT) | [PostgreSQL 18 Docs — HOT](https://www.postgresql.org/docs/18/storage-hot.html) |
| `pageinspect` Extension | [PostgreSQL 18 Docs — pageinspect](https://www.postgresql.org/docs/18/pageinspect.html) |
| Page Header Source (`bufpage.h`) | [bufpage.h (REL_18_STABLE)](https://github.com/postgres/postgres/blob/REL_18_STABLE/src/include/storage/bufpage.h) |
| Tuple Header Source (`htup_details.h`) | [htup_details.h (REL_18_STABLE)](https://github.com/postgres/postgres/blob/REL_18_STABLE/src/include/access/htup_details.h) |

#### MySQL 8.4 LTS (InnoDB)

| Resource | Reference |
| --- | --- |
| InnoDB Row Formats (`DYNAMIC` / `COMPACT`) | [MySQL 8.4 Docs — InnoDB Row Formats](https://dev.mysql.com/doc/refman/8.4/en/innodb-row-format.html) |
| InnoDB Doublewrite Buffer | [MySQL 8.4 Docs — Doublewrite Buffer](https://dev.mysql.com/doc/refman/8.4/en/innodb-doublewrite-buffer.html) |
| Page Header Source (`page0page.h`) | [page0page.h (MySQL 8.4)](https://github.com/mysql/mysql-server/blob/8.4/storage/innobase/include/page0page.h) |
| Record Format Source (`rem0rec.h`) | [rem0rec.h (MySQL 8.4)](https://github.com/mysql/mysql-server/blob/8.4/storage/innobase/include/rem0rec.h) |

### 42. MiniDB implementation progress

#### MiniDB v0.2 — Physical Row & Slotted-Page Storage Engine

| Component | Version | Status |
| --- | --- | --- |
| SQL Lexer, Parser, AST, Binder, Logical/Physical Executor | v0.1 (Lesson 21) | Implemented |
| Binary Row Serializer (`TupleHeader`, null bitmap, fixed/var offsets) | v0.2 (Lesson 22) | Implemented & verified |
| 8 KiB Slotted Page with CRC32 checksum & in-page compaction | v0.2 (Lesson 22) | Implemented & verified |
| Multi-page Overflow Chain for attributes > 2,000 bytes | v0.2 (Lesson 22) | Implemented & verified |
| Forwarding Pointers & Fillfactor Enforcement | v0.2 (Lesson 22) | Implemented & verified |
| Persistent `HeapTableFile` + in-memory Free Space Map | v0.2 (Lesson 22) | Implemented & verified |
| Automated Storage Correctness Suite | v0.2 (Lesson 22) | 8 tests, all passing |

Next implementation milestone: **Persistent B-Tree Indexes, Page Splits, and Latch Coupling** (Lesson 23).

### 43. Lesson 22 — Final engineering summary

Every relational query eventually reduces to reading and writing fixed-size byte pages:

1. **Slotted pages** decouple logical `(page_id, slot_id)` addresses from physical byte offsets, enabling in-page compaction without invalidating external indexes.
2. **Tuple binary layout** (headers, alignment padding, null bitmaps, end-offset arrays) directly dictates rows per page, scan I/O, and buffer-pool efficiency.
3. **Update mechanics diverge sharply by engine:** PostgreSQL writes out-of-place heap versions (relying on HOT and `VACUUM`), InnoDB updates in-place with undo logs and logical PK secondary pointers, and SQL Server uses in-place clustered B-trees or heap forwarding pointers plus version-store tags.
4. **Overflow/TOAST storage** keeps main pages dense when attributes exceed ~2 KiB–8 KiB, while **checksums + full-page writes / doublewrite buffers** defend against torn pages and silent disk corruption.

With physical rows and slotted pages implemented in **MiniDB v0.2**, we are ready to build **persistent B-Tree indexes** on top of these exact 8 KiB pages in Lesson 23.
