# **Lesson 38 — Advanced Production Maintenance**

**Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum**

Phase 03 — Database Reliability Engineering (DBRE)

Curriculum position

# **38 / 104**

Phase 03 position

# **6 / 12**

Capstone evolution

**BankDBRE v0.5 → v0.6**

Engineering level

**Senior / Principal Engineer**

Target platforms

SQL Server 2022/2025 · PostgreSQL 18 · MySQL 8.4 LTS / InnoDB · Python · Azure database platforms

Production database maintenance is not simply a collection of scheduled index rebuilds, statistics updates and cleanup commands.

It is an engineering discipline concerned with preserving database performance, physical integrity, recoverability and operational stability throughout the database lifecycle.

The central principle of this lesson is:

**Maintenance must improve long-term database health without violating short-term reliability, availability, durability or financial correctness requirements.**

# **1. Production maintenance fundamentals**

## **1.1 Why databases require maintenance**

Database state evolves continuously as transactions modify data.

Even when the logical schema remains unchanged, the physical database changes through:

- Page allocations, deallocations and splits.
- Accumulation of obsolete row versions.
- Changes in data distribution and statistics.
- Transaction log generation and retention.
- Index fragmentation and reduced page density.
- Growth of temporary storage and undo structures.
- Changes in workload patterns.
- Accumulation of physical and operational technical debt.

Maintenance debt is not a formal database-engine metric. It is a useful operational abstraction representing accumulated work required to maintain acceptable database health.

## **1.2 Maintenance categories**

| Category   | Objective                             | Examples                                 |
| ---------- | ------------------------------------- | ---------------------------------------- |
| Preventive | Avoid future degradation              | Autovacuum, statistics refresh           |
| Corrective | Resolve existing degradation          | Rebuild a demonstrably inefficient index |
| Predictive | Act before a forecast threshold       | Storage exhaustion prevention            |
| Adaptive   | Respond to workload changes           | Adjust vacuum capacity                   |
| Integrity  | Detect physical or logical corruption | DBCC CHECKDB                             |
| Lifecycle  | Manage data and storage growth        | Partition retirement                     |
| Emergency  | Prevent imminent service failure      | Transaction ID wraparound intervention   |

A mature DBRE platform uses all seven categories.

## **1.3 Maintenance is itself a workload**

A maintenance operation consumes resources that production transactions also require.

| Resource | Maintenance impact                 |
| -------- | ---------------------------------- |
| CPU      | Sorting, checksums, compression    |
| Memory   | Sort buffers, index construction   |
| Data I/O | Scanning and rewriting pages       |
| Log I/O  | Logging structural modifications   |
| Network  | Replication of maintenance changes |
| Locks    | Schema and metadata coordination   |
| Storage  | Temporary copies and retained logs |
| Workers  | Background task execution          |

An index rebuild can improve query performance tomorrow while causing a payment-processing incident today.

## **1.4 Maintenance windows versus maintenance budgets**

Traditional scheduling:

```plaintext
Every Sunday at 02:00:
    Rebuild all indexes
    Update all statistics
    Run integrity checks
```

Reliability-aware scheduling:

```plaintext
Continuously evaluate:
    Maintenance necessity
    Available CPU and I/O capacity
    Transaction latency
    Replication backlog
    Storage headroom
    Backup activity
    Locking risk
    Remaining maintenance window

Execute only when the operation is justified
and the required safety conditions are satisfied.
```

A maintenance window grants permission to perform work. It does not prove that sufficient capacity exists.

## **1.5 Cross-platform maintenance responsibilities**

| Responsibility             | SQL Server              | PostgreSQL                  | MySQL InnoDB                        |
| -------------------------- | ----------------------- | --------------------------- | ----------------------------------- |
| Index restructuring        | REBUILD / REORGANIZE    | REINDEX                     | ALTER TABLE / OPTIMIZE              |
| Obsolete row cleanup       | Ghost/version cleanup   | VACUUM                      | Purge                               |
| Statistics                 | UPDATE STATISTICS       | ANALYZE                     | ANALYZE TABLE                       |
| Automatic statistics       | Supported               | Autoanalyze                 | Persistent statistics recalculation |
| Transaction age protection | Version/log management  | XID freezing                | Undo and read-view management       |
| Physical integrity         | DBCC CHECKDB            | Checksums, amcheck          | Checksums, CHECK TABLE              |
| Online structural changes  | Online index operations | Concurrent index operations | Online DDL                          |

These mechanisms are analogous in purpose but not equivalent in implementation.

# **2. Mathematical foundations of maintenance engineering**

## **2.1 Page density and access amplification**

Let:

\\[ D=\frac{\text{occupied usable page bytes}} {\text{total usable page bytes}} \\]

For a fixed amount of live data \\(S\\), approximate page consumption is:

\\[ N=\left\lceil\frac{S}{P D}\right\rceil \\]

Where \\(P\\) is usable page capacity.

Suppose an index contains 80 GB of live payload.

0 GB45 GB90 GB135 GB180 GB50%60%70%80%90%100%

These are illustrative calculations excluding page headers, internal B-tree levels and other storage overhead.

Improving density from 60% to 90% reduces the required page capacity by approximately one-third.

\\[ 1-\frac{0.60}{0.90}=33.3\\% \\]

This can reduce buffer-pool pressure and logical reads even on storage where random I/O is relatively inexpensive.

## **2.2 Interactive page-density model**

Live data payload

### **80 GB**

Average page density

### **60%**

Required capacity

# **133.3 GB**

Unoccupied capacity

# **53.3 GB**

Page amplification

# **1.67×**

Capacity saved at 95% density

# **49.1 GB**

Free space inside a page is not necessarily waste. It may accommodate future inserts or row expansion without requiring immediate page splits.

The correct density depends on the workload.

## **2.3 B-tree fan-out and height**

Approximate internal-node fan-out:

\\[ F\approx\left\lfloor\frac{P-H}{K+C+O}\right\rfloor \\]

Where:

- \\(P\\): page size.
- \\(H\\): page header.
- \\(K\\): key size.
- \\(C\\): child pointer size.
- \\(O\\): per-entry overhead.

For a simplified tree containing \\(N_l\\) leaf pages:

\\[ Height\approx1+\lceil\log_F N_l\rceil \\]

Low leaf density increases the number of leaf pages. In sufficiently large indexes, this can also contribute to additional tree levels.

However, increasing density does not necessarily reduce tree height. It may primarily reduce leaf-page scans and memory consumption.

## **2.4 Maintenance write amplification**

Define maintenance write amplification as:

\\[ WA_m=\frac{\text{physical bytes written during maintenance}} {\text{live data bytes maintained}} \\]

Suppose a 200 GB index rebuild produces the following storage activity:

| Component         | Illustrative writes |
| ----------------- | ------------------- |
| New index pages   | 200 GB              |
| Transaction log   | 180 GB              |
| Temporary sorting | 120 GB              |
| Total             | 500 GB              |

\\[ WA_m=\frac{500}{200}=2.5 \\]

This is a simplified accounting model. Actual logging, sorting and write behavior depend on engine configuration, recovery model and operation type.

Replication introduces additional system-wide amplification because remote databases must receive and process relevant changes.

## **2.5 Cleanup debt**

Let:

\\[ g=\text{obsolete row-version generation rate} \\]

\\[ c=\text{effective cleanup rate} \\]

Then:

\\[ Debt(t)=\max(0,Debt_0+(g-c)t) \\]

If an application creates 50,000 obsolete row versions per second while cleanup removes only 30,000:

\\[ Debt(3600)=20000\times3600 \\]

The database accumulates 72 million additional obsolete versions in one hour.

0 million20 million40 million60 million80 million0102030405060

Increasing cleanup workers will not necessarily solve the problem if an old transaction prevents the versions from becoming eligible for removal.

## **2.6 Maintenance resource budgeting**

For each resource \\(r\\):

\\[ Budget_r=Capacity_r-ForecastWorkload_r-Reserve_r \\]

Example:

| Resource           | Capacity | Production forecast | Reserve  | Maintenance budget |
| ------------------ | -------- | ------------------- | -------- | ------------------ |
| CPU                | 100%     | 55%                 | 20%      | 25%                |
| Storage throughput | 800 MB/s | 400 MB/s            | 150 MB/s | 250 MB/s           |
| Log throughput     | 250 MB/s | 140 MB/s            | 40 MB/s  | 70 MB/s            |
| Replica apply      | 200 MB/s | 140 MB/s            | 30 MB/s  | 30 MB/s            |

In this example, replica apply capacity may be the limiting maintenance resource.

## **2.7 Replication impact model**

Building on Lesson 37:

\\[ B\_{\text{end}}= \max(0,B_0+(g_p+g_m-r)t) \\]

Where:

- \\(B_0\\): existing replication backlog.
- \\(g_p\\): production log generation.
- \\(g_m\\): additional maintenance log generation.
- \\(r\\): replica processing capacity.
- \\(t\\): maintenance duration.

### **Maintenance replication impact simulator**

Production log generation**120 MB/s**

Additional maintenance log generation**100 MB/s**

Replica apply capacity**180 MB/s**

Maintenance duration**30 min**

Additional backlog

# **72.0 GB**

Post-maintenance catch-up

# **20.0 min**

Deterministic illustrative model with constant rates and zero initial backlog. Not measured database performance.

## **2.8 Storage headroom**

A conservative admission rule is:

\\[ Free\_{\text{after}}= Free\_{\text{current}}- Scratch- RetainedLogs- ExpectedGrowth \\]

Permit maintenance only if:

\\[ Free\_{\text{after}}\geq MinimumReserve \\]

The calculation should be performed separately for data files, log files, temporary storage and backup destinations when they occupy different storage volumes.

## **2.9 Maintenance return on investment**

Suppose an index rebuild consumes 400 GB of I/O but subsequently saves 10 GB of query I/O per hour.

A simplified I/O break-even period is:

\\[ T\_{\text{break-even}}=\frac{400}{10}=40\text{ hours} \\]

If the workload changes again after six hours, the rebuild may never recover its cost.

Maintenance should be justified by expected operational benefit, not solely by a fragmentation percentage.

# **3. Physical storage architecture — Fragmentation, density and page splits**

## **3.1 Logical fragmentation versus internal fragmentation**

These are separate phenomena.

**Logical fragmentation**

Logical key order does not match physical page allocation order.

**Low page density**

Pages contain varying amounts of unused space, regardless of their physical order.

Logical fragmentation primarily affects the efficiency of ordered access and read-ahead.

Low density increases the number of pages required to store and access a given amount of data.

On modern SSD-backed databases, density can be more important than logical fragmentation for many workloads.

## **3.2 B-tree page split**

Suppose a leaf page can hold six keys.

```plaintext
Before insertion:

[10 | 20 | 30 | 40 | 50 | 60]

Insert key 35.
```

The existing page has insufficient space.

A real split can involve allocating a page, moving records, updating sibling links, modifying parent nodes, acquiring latches and generating transaction log records.

Actual split algorithms vary by engine and insertion pattern.

## **3.3 Fill factor**

Fill factor controls how much space is initially occupied during applicable index creation or rebuilding operations.

| Fill factor | Initial free space | Typical trade-off                           |
| ----------- | ------------------ | ------------------------------------------- |
| 100%        | Approximately 0%   | Compact index, less room for expansion      |
| 95%         | 5%                 | Small growth allowance                      |
| 90%         | 10%                | Moderate growth allowance                   |
| 80%         | 20%                | More free space, greater read amplification |
| 70%         | 30%                | Significant space and cache overhead        |

Fill factor is not a continuously enforced density target.

For SQL Server, a fill factor of 0 has the same leaf-page filling behavior as 100.

## **3.4 Sequential versus random insert workloads**

| Workload                       | Typical behavior                            |
| ------------------------------ | ------------------------------------------- |
| Increasing identity key        | Right-edge growth                           |
| Random UUID key                | Inserts distributed across leaf pages       |
| Expanding variable-length rows | Existing pages may require additional space |
| Repeated fixed-length updates  | May require little additional leaf space    |
| Historical append-only ledger  | Mostly sequential insertion                 |

Reducing fill factor across every index is rarely justified.

An append-oriented ledger index and a random-key customer lookup index may require different policies.

## **3.5 Fragmentation maintenance anti-patterns**

| Anti-pattern                       | Problem                                          |
| ---------------------------------- | ------------------------------------------------ |
| Rebuild every index weekly         | Unnecessary I/O and logging                      |
| Use fragmentation percentage alone | Ignores density and workload                     |
| Set fill factor to 70 globally     | Increases memory and storage demand              |
| Rebuild tiny indexes               | Negligible benefit                               |
| Shrink files after every rebuild   | Can recreate fragmentation                       |
| Ignore secondary replicas          | May create replay backlog                        |
| Assume online means lock-free      | Structural operations still require coordination |

# **4. SQL Server production maintenance internals**

## **4.1 Inspect physical index health**

```sql
SELECT
    OBJECT_SCHEMA_NAME(p.object_id) AS schema_name,
    OBJECT_NAME(p.object_id) AS table_name,
    i.name AS index_name,
    p.partition_number,
    p.index_type_desc,
    p.page_count,
    p.avg_fragmentation_in_percent,
    p.avg_page_space_used_in_percent,
    i.fill_factor
FROM sys.dm_db_index_physical_stats(
    DB_ID(),
    NULL,
    NULL,
    NULL,
    'SAMPLED'
) AS p
JOIN sys.indexes AS i
    ON i.object_id = p.object_id
   AND i.index_id = p.index_id
WHERE p.index_id > 0
  AND p.index_level = 0
  AND p.alloc_unit_type_desc = 'IN_ROW_DATA'
ORDER BY p.page_count DESC;
```

### **Inspection modes**

| Mode     | Characteristics                                          |
| -------- | -------------------------------------------------------- |
| LIMITED  | Lower inspection cost, fewer available metrics           |
| SAMPLED  | Approximate inspection for sufficiently large structures |
| DETAILED | More complete inspection, higher cost                    |

Even inspection can consume resources or acquire locks. Running expensive physical-statistics scans on readable secondaries can interfere with redo in some circumstances.

## **4.2 Correlate physical health with index usage**

```sql
SELECT
    OBJECT_NAME(i.object_id) AS table_name,
    i.name,
    s.user_seeks,
    s.user_scans,
    s.user_lookups,
    s.user_updates
FROM sys.indexes AS i
LEFT JOIN sys.dm_db_index_usage_stats AS s
    ON s.database_id = DB_ID()
   AND s.object_id = i.object_id
   AND s.index_id = i.index_id
WHERE i.index_id > 0;
```

Usage statistics are not lifetime measurements. They can reset or disappear after restart and other lifecycle events.

An index that is rarely scanned may receive little benefit from reducing logical fragmentation.

## **4.3 REORGANIZE versus REBUILD**

| Property            | REORGANIZE                                            | REBUILD                                             |
| ------------------- | ----------------------------------------------------- | --------------------------------------------------- |
| Primary mechanism   | Incremental leaf-level restructuring                  | Construct replacement index structure               |
| Resource profile    | Usually more incremental                              | Potentially intensive                               |
| Statistics refresh  | No automatic index-statistics refresh from reorganize | Rebuilt index statistics refreshed, with exceptions |
| Fill factor         | Existing configured target influences compaction      | Can explicitly specify                              |
| Availability        | Online operation, still uses locks                    | Online or offline depending on support              |
| Logging             | Logged work                                           | Depends on operation and recovery configuration     |
| Resumable framework | No                                                    | Supported rebuild configurations                    |

Example:

```sql
ALTER INDEX IX_Accounts_CustomerId
ON dbo.Accounts
REORGANIZE;
```

Rebuild:

```sql
ALTER INDEX IX_Accounts_CustomerId
ON dbo.Accounts
REBUILD WITH (
    FILLFACTOR = 95,
    MAXDOP = 2
);
```

The historical 5% and 30% fragmentation thresholds are not universal engineering requirements.

## **4.4 Online index rebuild architecture**

\#chatgpt-mermaid-\_r_2qb\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2qb\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2qb\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2qb\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2qb\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qb\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2qb\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2qb\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2qb\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2qb\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2qb\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2qb\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qb\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qb\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2qb\_ p{margin:0;}#chatgpt-mermaid-\_r_2qb\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qb\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qb\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qb\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2qb\_ .label text,#chatgpt-mermaid-\_r_2qb\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qb\_ .node rect,#chatgpt-mermaid-\_r_2qb\_ .node circle,#chatgpt-mermaid-\_r_2qb\_ .node ellipse,#chatgpt-mermaid-\_r_2qb\_ .node polygon,#chatgpt-mermaid-\_r_2qb\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2qb\_ .rough-node .label text,#chatgpt-mermaid-\_r_2qb\_ .node .label text,#chatgpt-mermaid-\_r_2qb\_ .image-shape .label,#chatgpt-mermaid-\_r_2qb\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2qb\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2qb\_ .rough-node .label,#chatgpt-mermaid-\_r_2qb\_ .node .label,#chatgpt-mermaid-\_r_2qb\_ .image-shape .label,#chatgpt-mermaid-\_r_2qb\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2qb\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2qb\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qb\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qb\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2qb\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2qb\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2qb\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2qb\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2qb\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2qb\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2qb\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qb\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qb\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2qb\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qb\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2qb\_ .icon-shape,#chatgpt-mermaid-\_r_2qb\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2qb\_ .icon-shape p,#chatgpt-mermaid-\_r_2qb\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2qb\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2qb\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2qb\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2qb\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2qb\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2qb\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2qb\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2qb\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2qb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qb\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2qb\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2qb\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2qb\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qb\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2qb\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2qb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qb\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2qb\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2qb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qb\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2qb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qb\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2qb\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2qb\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2qb\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2qb\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2qb\_ .node rect,#chatgpt-mermaid-\_r_2qb\_ .node circle,#chatgpt-mermaid-\_r_2qb\_ .node ellipse,#chatgpt-mermaid-\_r_2qb\_ .node polygon,#chatgpt-mermaid-\_r_2qb\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2qb\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2qb\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2qb\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2qb\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qb\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Prepare replacementstructureScan existing index or tableBuild target indexCoordinate concurrentmodificationsFinal metadatasynchronizationPublish replacement indexRetire old structure

Online index operations allow supported concurrent data access during much of the operation.

They can still introduce:

- Additional logging.
- Temporary storage requirements.
- Concurrent-change maintenance overhead.
- Blocking at preparation or completion.
- Schema modification lock requirements.
- Increased row-version or other internal storage pressure.

Availability depends on SQL Server edition, version, index type and operation.

## **4.5 Low-priority locking**

```sql
ALTER INDEX IX_Accounts_CustomerId
ON dbo.Accounts
REBUILD WITH (
    ONLINE = ON (
        WAIT_AT_LOW_PRIORITY (
            MAX_DURATION = 5 MINUTES,
            ABORT_AFTER_WAIT = SELF
        )
    ),
    MAXDOP = 2
);
```

The low-priority wait mechanism can reduce disruption while the operation waits for certain required locks.

| ABORT_AFTER_WAIT | Behavior                                                       |
| ---------------- | -------------------------------------------------------------- |
| NONE             | Continue waiting under the applicable normal-priority behavior |
| SELF             | Abort the index operation                                      |
| BLOCKERS         | Terminate blocking user transactions, subject to permissions   |

For a critical banking system, `SELF` is generally a safer starting policy than terminating production blockers.

## **4.6 Resumable index operations**

```sql
ALTER INDEX IX_Accounts_CustomerId
ON dbo.Accounts
REBUILD WITH (
    ONLINE = ON,
    RESUMABLE = ON,
    MAX_DURATION = 30 MINUTES,
    MAXDOP = 2
);
```

Inspect:

```sql
SELECT
    OBJECT_NAME(object_id) AS table_name,
    name,
    state_desc,
    percent_complete,
    page_count,
    start_time,
    last_pause_time,
    total_execution_time
FROM sys.index_resumable_operations;
```

Control:

```sql
ALTER INDEX IX_Accounts_CustomerId
ON dbo.Accounts PAUSE;
```

```sql
ALTER INDEX IX_Accounts_CustomerId
ON dbo.Accounts
RESUME WITH (
    MAX_DURATION = 30 MINUTES,
    MAXDOP = 2
);
```

```sql
ALTER INDEX IX_Accounts_CustomerId
ON dbo.Accounts ABORT;
```

Pause and abort have different meanings. A paused operation retains work and may continue consuming storage until resumed or aborted.

## **4.7 Statistics maintenance**

Statistics support cardinality estimation and cost-based plan selection.

A physically healthy index can still have misleading statistics.

```sql
SELECT
    OBJECT_NAME(s.object_id) AS table_name,
    s.name AS statistics_name,
    p.last_updated,
    p.rows,
    p.rows_sampled,
    p.steps,
    p.modification_counter
FROM sys.stats AS s
CROSS APPLY sys.dm_db_stats_properties(
    s.object_id,
    s.stats_id
) AS p
ORDER BY p.modification_counter DESC;
```

Update selected statistics:

```sql
UPDATE STATISTICS dbo.Accounts
    IX_Accounts_CustomerId
WITH FULLSCAN;
```

Or use sampling:

```sql
UPDATE STATISTICS dbo.Accounts
WITH SAMPLE 20 PERCENT;
```

`FULLSCAN` can improve sampling accuracy but is not automatically optimal. It consumes more resources and does not eliminate all cardinality-estimation limitations.

## **4.8 Cardinality-estimation impact**

Consider a payment table where the number of pending payments changes from 1,000 to 500,000.

| Metric              | Old estimate | Actual  |
| ------------------- | ------------ | ------- |
| Pending payments    | 1,000        | 500,000 |
| Cardinality Q-error |              | 500×    |

The optimizer may select:

- Nested-loop joins where hash joins would be preferable.
- Insufficient memory grants.
- Excessive key lookups.
- Inappropriate serial plans.
- Inefficient join ordering.

Statistics maintenance is therefore query optimization maintenance, not merely metadata housekeeping.

## **4.9 DBCC CHECKDB architecture**

`DBCC CHECKDB` performs supported physical and logical database consistency checks.

Conceptually:

\#chatgpt-mermaid-\_r_2rp\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2rp\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2rp\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2rp\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2rp\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rp\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2rp\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2rp\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2rp\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2rp\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2rp\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2rp\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rp\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rp\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2rp\_ p{margin:0;}#chatgpt-mermaid-\_r_2rp\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rp\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rp\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rp\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2rp\_ .label text,#chatgpt-mermaid-\_r_2rp\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rp\_ .node rect,#chatgpt-mermaid-\_r_2rp\_ .node circle,#chatgpt-mermaid-\_r_2rp\_ .node ellipse,#chatgpt-mermaid-\_r_2rp\_ .node polygon,#chatgpt-mermaid-\_r_2rp\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2rp\_ .rough-node .label text,#chatgpt-mermaid-\_r_2rp\_ .node .label text,#chatgpt-mermaid-\_r_2rp\_ .image-shape .label,#chatgpt-mermaid-\_r_2rp\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2rp\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2rp\_ .rough-node .label,#chatgpt-mermaid-\_r_2rp\_ .node .label,#chatgpt-mermaid-\_r_2rp\_ .image-shape .label,#chatgpt-mermaid-\_r_2rp\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2rp\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2rp\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rp\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rp\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2rp\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2rp\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2rp\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2rp\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2rp\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2rp\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2rp\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rp\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rp\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2rp\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rp\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2rp\_ .icon-shape,#chatgpt-mermaid-\_r_2rp\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2rp\_ .icon-shape p,#chatgpt-mermaid-\_r_2rp\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2rp\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2rp\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2rp\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2rp\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2rp\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2rp\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2rp\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2rp\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2rp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rp\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2rp\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2rp\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2rp\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rp\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2rp\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2rp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rp\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2rp\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2rp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rp\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2rp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rp\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2rp\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2rp\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2rp\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2rp\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2rp\_ .node rect,#chatgpt-mermaid-\_r_2rp\_ .node circle,#chatgpt-mermaid-\_r_2rp\_ .node ellipse,#chatgpt-mermaid-\_r_2rp\_ .node polygon,#chatgpt-mermaid-\_r_2rp\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2rp\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2rp\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2rp\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2rp\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rp\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Consistent database viewAllocation checksPage and record checksIndex and table consistencyCatalog consistencyIntegrity report

Run a complete check:

```sql
DBCC CHECKDB (N'Banking')
WITH NO_INFOMSGS, ALL_ERRORMSGS;
```

A reduced physical check:

```sql
DBCC CHECKDB (N'Banking')
WITH PHYSICAL_ONLY, NO_INFOMSGS;
```

Estimate temporary space requirements:

```sql
DBCC CHECKDB (N'Banking')
WITH ESTIMATEONLY;
```

`PHYSICAL_ONLY` is not a substitute for every logical consistency check.

## **4.10 Integrity failure handling**

If CHECKDB reports corruption:

1. Preserve error details and affected page identifiers.
2. Investigate storage, operating-system and database errors.
3. Identify verified recovery options.
4. Assess affected business records.
5. Restore or recover using an approved procedure.
6. Re-run integrity and financial reconciliation checks.

`REPAIR_ALLOW_DATA_LOSS` is a last-resort repair option, not routine maintenance. It can remove data and leave business-level inconsistencies.

## **4.11 Transaction log maintenance**

The SQL Server transaction log is divided into virtual log files (VLFs).

Log truncation makes inactive log space eligible for reuse. It does not normally reduce the physical log-file size.

Inspect:

```sql
SELECT
    name,
    recovery_model_desc,
    log_reuse_wait_desc
FROM sys.databases;
```

```sql
SELECT *
FROM sys.dm_db_log_info(DB_ID());
```

```sql
SELECT *
FROM sys.dm_db_log_stats(DB_ID());
```

Common retention causes:

| Reason                   | Investigation                   |
| ------------------------ | ------------------------------- |
| LOG_BACKUP               | Required log backup             |
| ACTIVE_TRANSACTION       | Old or long-running transaction |
| AVAILABILITY_REPLICA     | Secondary replication progress  |
| REPLICATION              | Capture or replication progress |
| ACTIVE_BACKUP_OR_RESTORE | Backup or restore activity      |

## **4.12 File growth and shrinking**

A production log file should normally be pre-sized for expected peak workload, maintenance and retention requirements.

```sql
ALTER DATABASE Banking
MODIFY FILE (
    NAME = N'Banking_log',
    FILEGROWTH = 1024MB
);
```

The value is illustrative, not a universal recommendation.

Frequent small growth events can create unnecessary overhead and unfavorable VLF layouts. Very large growth events may also introduce latency and capacity risks.

Do not routinely shrink a log file that will need to grow again during the next workload cycle.

## **4.13 TempDB maintenance**

TempDB supports:

- Sort and hash spill processing.
- Temporary tables.
- Row-version storage where applicable.
- Internal worktables.
- Some maintenance and integrity-check activity.

Inspect usage:

```sql
USE tempdb;

SELECT
    SUM(user_object_reserved_page_count) * 8.0 / 1024
        AS user_mb,
    SUM(internal_object_reserved_page_count) * 8.0 / 1024
        AS internal_mb,
    SUM(version_store_reserved_page_count) * 8.0 / 1024
        AS version_store_mb,
    SUM(unallocated_extent_page_count) * 8.0 / 1024
        AS free_mb
FROM sys.dm_db_file_space_usage;
```

Use equal-sized data files and appropriate growth configuration where multiple files are justified.

Diagnose allocation contention before increasing the number of files.

Accelerated Database Recovery and newer engine capabilities can alter version-store placement and maintenance behavior, so verify the deployed version.

# **5. PostgreSQL MVCC cleanup and VACUUM internals**

## **5.1 PostgreSQL row versions**

An ordinary PostgreSQL update creates a new heap tuple version.

Conceptually:

```plaintext
Original tuple:
    account_id = 101
    balance = 1000
    xmin = 100
    xmax = 200

New tuple:
    account_id = 101
    balance = 900
    xmin = 200
    xmax = invalid
```

The old tuple may still be visible to a transaction whose snapshot precedes transaction 200.

The database cannot reclaim it merely because the update has committed.

## **5.2 Visibility horizon**

This is why a long-running read transaction can contribute to storage growth without modifying any rows.

## **5.3 HOT updates**

Heap-Only Tuple updates can avoid creating new entries in applicable indexes when the update satisfies HOT requirements, including sufficient space on the same heap page.

```plaintext
Index entry
     │
     ▼
Original heap tuple
     │
     ▼
Updated heap tuple on same page
```

HOT updates can reduce index maintenance and write amplification.

A suitable table fill factor can improve the probability of same-page updates.

```sql
ALTER TABLE accounts
SET (fillfactor = 85);
```

This does not immediately rewrite all existing pages.

## **5.4 VACUUM responsibilities**

Ordinary VACUUM performs several related functions:

| Function            | Purpose                                  |
| ------------------- | ---------------------------------------- |
| Dead-tuple cleanup  | Reclaim eligible obsolete tuple space    |
| Index cleanup       | Remove eligible dead index entries       |
| Free-space tracking | Identify reusable space                  |
| Visibility tracking | Improve visibility-related optimizations |
| Freezing            | Protect against transaction ID age risks |
| Tail truncation     | Potentially return empty trailing pages  |

VACUUM does not normally compact the entire table into a new physical file.

## **5.5 VACUUM execution architecture**

\#chatgpt-mermaid-\_r_2tf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2tf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2tf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2tf\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2tf\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2tf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2tf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2tf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2tf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2tf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2tf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2tf\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2tf\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2tf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2tf\_ p{margin:0;}#chatgpt-mermaid-\_r_2tf\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2tf\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2tf\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2tf\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2tf\_ .label text,#chatgpt-mermaid-\_r_2tf\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2tf\_ .node rect,#chatgpt-mermaid-\_r_2tf\_ .node circle,#chatgpt-mermaid-\_r_2tf\_ .node ellipse,#chatgpt-mermaid-\_r_2tf\_ .node polygon,#chatgpt-mermaid-\_r_2tf\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2tf\_ .rough-node .label text,#chatgpt-mermaid-\_r_2tf\_ .node .label text,#chatgpt-mermaid-\_r_2tf\_ .image-shape .label,#chatgpt-mermaid-\_r_2tf\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2tf\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2tf\_ .rough-node .label,#chatgpt-mermaid-\_r_2tf\_ .node .label,#chatgpt-mermaid-\_r_2tf\_ .image-shape .label,#chatgpt-mermaid-\_r_2tf\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2tf\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2tf\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2tf\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2tf\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2tf\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2tf\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2tf\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2tf\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2tf\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2tf\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2tf\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2tf\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2tf\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2tf\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2tf\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2tf\_ .icon-shape,#chatgpt-mermaid-\_r_2tf\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2tf\_ .icon-shape p,#chatgpt-mermaid-\_r_2tf\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2tf\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2tf\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2tf\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2tf\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2tf\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2tf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2tf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2tf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2tf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2tf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2tf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2tf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2tf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2tf\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2tf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2tf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2tf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2tf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2tf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2tf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2tf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2tf\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2tf\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2tf\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2tf\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2tf\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2tf\_ .node rect,#chatgpt-mermaid-\_r_2tf\_ .node circle,#chatgpt-mermaid-\_r_2tf\_ .node ellipse,#chatgpt-mermaid-\_r_2tf\_ .node polygon,#chatgpt-mermaid-\_r_2tf\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2tf\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2tf\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2tf\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2tf\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2tf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Establish cleanup horizonsScan relevant heap pagesPrune eligible tuple versionsCollect dead tuple identifiersClean relevant indexesReclaim heap spaceUpdate visibility andfree-space metadataUpdate relation metadata

This is a conceptual workflow. PostgreSQL versions can optimize or skip phases and repeat cleanup cycles according to memory, visibility and index-cleanup requirements.

## **5.6 Visibility map**

PostgreSQL maintains visibility information associated with heap pages.

Two important states are:

- All-visible: tuples on the page satisfy the relevant visibility condition.
- All-frozen: tuples on the page satisfy the stronger freezing condition.

The visibility map helps index-only scans avoid unnecessary heap visibility checks.

Poor vacuum coverage can therefore increase heap fetches even when an appropriate covering index exists.

## **5.7 Free space map**

The free space map helps PostgreSQL locate pages with available space.

It reduces the need to scan arbitrary heap pages when inserting tuples.

The visibility map and free space map solve different problems:

| Structure      | Question answered                                   |
| -------------- | --------------------------------------------------- |
| Visibility map | Can certain visibility or freezing work be avoided? |
| Free space map | Where is reusable space available?                  |

## **5.8 Autovacuum architecture**

\#chatgpt-mermaid-\_r_2tg\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2tg\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2tg\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2tg\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2tg\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2tg\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2tg\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2tg\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2tg\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2tg\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2tg\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2tg\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2tg\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2tg\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2tg\_ p{margin:0;}#chatgpt-mermaid-\_r_2tg\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2tg\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2tg\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2tg\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2tg\_ .label text,#chatgpt-mermaid-\_r_2tg\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2tg\_ .node rect,#chatgpt-mermaid-\_r_2tg\_ .node circle,#chatgpt-mermaid-\_r_2tg\_ .node ellipse,#chatgpt-mermaid-\_r_2tg\_ .node polygon,#chatgpt-mermaid-\_r_2tg\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2tg\_ .rough-node .label text,#chatgpt-mermaid-\_r_2tg\_ .node .label text,#chatgpt-mermaid-\_r_2tg\_ .image-shape .label,#chatgpt-mermaid-\_r_2tg\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2tg\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2tg\_ .rough-node .label,#chatgpt-mermaid-\_r_2tg\_ .node .label,#chatgpt-mermaid-\_r_2tg\_ .image-shape .label,#chatgpt-mermaid-\_r_2tg\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2tg\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2tg\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2tg\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2tg\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2tg\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2tg\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2tg\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2tg\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2tg\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2tg\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2tg\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2tg\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2tg\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2tg\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2tg\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2tg\_ .icon-shape,#chatgpt-mermaid-\_r_2tg\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2tg\_ .icon-shape p,#chatgpt-mermaid-\_r_2tg\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2tg\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2tg\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2tg\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2tg\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2tg\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2tg\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2tg\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2tg\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2tg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2tg\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2tg\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2tg\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2tg\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2tg\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2tg\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2tg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2tg\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2tg\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2tg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2tg\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2tg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2tg\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2tg\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2tg\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2tg\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2tg\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2tg\_ .node rect,#chatgpt-mermaid-\_r_2tg\_ .node circle,#chatgpt-mermaid-\_r_2tg\_ .node ellipse,#chatgpt-mermaid-\_r_2tg\_ .node polygon,#chatgpt-mermaid-\_r_2tg\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2tg\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2tg\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2tg\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2tg\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2tg\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Autovacuum launcherSelect databases and eligiblerelationsAutovacuum workerAutovacuum workerVACUUM or ANALYZEVACUUM or ANALYZEUpdate maintenancestatistics

Autovacuum uses statistics, relation settings and transaction age to determine maintenance eligibility.

A commonly used simplified update/delete vacuum threshold is:

\\[ Threshold=BaseThreshold+ScaleFactor\times EstimatedRows \\]

Modern PostgreSQL versions also have additional triggering and limiting mechanisms, including insert-related thresholds and version-specific maximum thresholds.

## **5.9 Large-table threshold problem**

Suppose:

```plaintext
Estimated rows: 100,000,000
Base threshold: 50
Scale factor:   0.20
```

Then:

\\[ Threshold=50+0.20\times100000000 \\]

Approximately 20 million modifications may be required under this simplified trigger.

For a heavily updated financial table, this may allow too much maintenance debt.

### **Autovacuum threshold calculator**

Estimated table rows**100 million**

Scale factor**20%**

Base threshold: 50 tuples

# **20,000,050**

Simplified modification threshold before additional version-specific limits and trigger rules.

## **5.10 Per-table autovacuum configuration**

```sql
ALTER TABLE payment_transactions
SET (
    autovacuum_vacuum_scale_factor = 0.01,
    autovacuum_vacuum_threshold = 1000,
    autovacuum_analyze_scale_factor = 0.005,
    autovacuum_analyze_threshold = 1000
);
```

These are illustrative starting values.

Determine appropriate settings from modification rate, table size, cleanup capacity, transaction duration and storage headroom.

## **5.11 Monitor table maintenance**

```sql
SELECT
    schemaname,
    relname,
    n_live_tup,
    n_dead_tup,
    n_mod_since_analyze,
    n_tup_upd,
    n_tup_hot_upd,
    last_vacuum,
    last_autovacuum,
    last_analyze,
    last_autoanalyze
FROM pg_stat_user_tables
ORDER BY n_dead_tup DESC;
```

The tuple counts are estimates.

A high dead-tuple count does not independently establish exact reclaimable bytes or physical bloat.

## **5.12 Monitor VACUUM progress**

```sql
SELECT
    pid,
    datname,
    relid::regclass AS relation_name,
    phase,
    heap_blks_total,
    heap_blks_scanned,
    heap_blks_vacuumed
FROM pg_stat_progress_vacuum;
```

The available progress columns depend on PostgreSQL version.

## **5.13 VACUUM cost throttling**

PostgreSQL can accumulate estimated costs associated with page access and periodically delay maintenance.

A simplified model:

\\[ WorkRate\approx \frac{CostLimit}{WorkTime+CostDelay} \\]

Representative parameters:

```ini
autovacuum_vacuum_cost_limit = 2000
autovacuum_vacuum_cost_delay = 2ms
```

The cost units are not direct MB/s limits.

Increasing the cost limit or reducing the delay may improve cleanup throughput but increase foreground workload interference.

# **6. PostgreSQL transaction ID wraparound, bloat and structural maintenance**

## **6.1 Transaction ID wraparound**

PostgreSQL uses finite-width transaction identifiers with modular ordering.

Ordinary transaction IDs are 32-bit values. The comparison model requires protection against ambiguity as old transaction IDs age.

Without appropriate freezing, sufficiently old tuples could eventually become unsafe to interpret under ordinary transaction-ID visibility rules.

PostgreSQL includes anti-wraparound maintenance and protective mechanisms to prevent this condition.

## **6.2 Freezing**

Freezing marks eligible old tuple versions so that their visibility no longer depends on ordinary aging transaction-ID comparisons.

Conceptually:

```plaintext
Before freezing:
    xmin = old transaction ID

After freezing:
    tuple carries frozen visibility semantics
```

Modern PostgreSQL can represent freezing using tuple metadata rather than simply replacing every original `xmin` value.

## **6.3 Transaction age monitoring**

```sql
SELECT
    datname,
    age(datfrozenxid) AS xid_age
FROM pg_database
ORDER BY xid_age DESC;
```

Relation-level monitoring:

```sql
SELECT
    n.nspname,
    c.relname,
    age(c.relfrozenxid) AS xid_age,
    mxid_age(c.relminmxid) AS multixact_age
FROM pg_class AS c
JOIN pg_namespace AS n
    ON n.oid = c.relnamespace
WHERE c.relkind IN ('r', 'm', 't')
ORDER BY xid_age DESC;
```

MultiXact age requires separate attention.

## **6.4 Time-to-threshold forecasting**

Let:

\\[ A=\text{current transaction ID age} \\]

\\[ H=\text{chosen operational age threshold} \\]

\\[ g=\text{transaction ID consumption rate} \\]

Then:

\\[ T=\frac{H-A}{g} \\]

Example:

| Parameter             | Value       |
| --------------------- | ----------- |
| Current age           | 160 million |
| Operational threshold | 200 million |
| XID consumption       | 2,000/s     |
| Remaining age budget  | 40 million  |

\\[ T=\frac{40000000}{2000}=20000s \\]

Approximately 5 hours and 33 minutes.

This is a forecast to a chosen threshold, not the exact time until database shutdown or transaction ID exhaustion.

The XID allocation rate must be measured; it is not necessarily identical to application TPS.

## **6.5 Anti-wraparound maintenance**

Anti-wraparound vacuum is reliability-critical maintenance.

Do not treat it as an optional index optimization that can be postponed indefinitely because CPU utilization is high.

A production policy needs two classes:

| Class                        | Policy                                                   |
| ---------------------------- | -------------------------------------------------------- |
| Discretionary maintenance    | Defer when safety budgets are exceeded                   |
| Mandatory safety maintenance | Escalate and protect capacity before critical thresholds |

If mandatory cleanup cannot keep up, reducing application workload may be necessary.

## **6.6 Identify long-running transactions**

```sql
SELECT
    pid,
    usename,
    application_name,
    state,
    xact_start,
    now() - xact_start AS transaction_age,
    backend_xmin,
    wait_event_type,
    wait_event
FROM pg_stat_activity
WHERE xact_start IS NOT NULL
ORDER BY xact_start;
```

Also inspect:

```sql
SELECT
    slot_name,
    active,
    xmin,
    catalog_xmin,
    restart_lsn
FROM pg_replication_slots;
```

```sql
SELECT *
FROM pg_prepared_xacts;
```

Cleanup horizons can be affected by active transactions, prepared transactions, logical decoding and replication feedback.

Killing an arbitrary old transaction without understanding its business purpose is not a safe maintenance policy.

## **6.7 Table bloat versus index bloat**

| Type                | Description                                            |
| ------------------- | ------------------------------------------------------ |
| Heap bloat          | Excessive heap allocation relative to useful live data |
| Index bloat         | Excessive index allocation relative to useful entries  |
| Reusable free space | Available capacity that may benefit future writes      |
| Dead tuples         | Obsolete versions not yet fully cleaned                |

These concepts overlap but are not interchangeable.

Inspect relation sizes:

```sql
SELECT
    relname,
    pg_size_pretty(pg_relation_size(relid)) AS heap_size,
    pg_size_pretty(pg_indexes_size(relid)) AS index_size,
    pg_size_pretty(pg_total_relation_size(relid)) AS total_size
FROM pg_stat_user_tables
ORDER BY pg_total_relation_size(relid) DESC;
```

The optional `pgstattuple` extension provides additional physical-space diagnostics.

## **6.8 VACUUM versus VACUUM FULL**

| Property                                     | VACUUM              | VACUUM FULL                  |
| -------------------------------------------- | ------------------- | ---------------------------- |
| Reclaim reusable internal space              | Yes                 | Yes                          |
| Rewrite complete relation                    | No                  | Yes                          |
| Return substantial internal free space to OS | Generally no        | Yes                          |
| Concurrent ordinary access                   | Generally supported | Blocked by exclusive locking |
| Additional storage requirement               | Usually smaller     | Potentially substantial      |

```sql
VACUUM (ANALYZE) accounts;
```

A disruptive rewrite:

```sql
VACUUM FULL accounts;
```

Do not schedule `VACUUM FULL` as routine maintenance on large, continuously accessed banking tables.

## **6.9 REINDEX CONCURRENTLY**

```sql
REINDEX INDEX CONCURRENTLY
    idx_accounts_customer_id;
```

Conceptually:

\#chatgpt-mermaid-\_r_2vp\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2vp\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2vp\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2vp\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2vp\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vp\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2vp\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2vp\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2vp\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2vp\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2vp\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2vp\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vp\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vp\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2vp\_ p{margin:0;}#chatgpt-mermaid-\_r_2vp\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vp\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vp\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vp\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2vp\_ .label text,#chatgpt-mermaid-\_r_2vp\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vp\_ .node rect,#chatgpt-mermaid-\_r_2vp\_ .node circle,#chatgpt-mermaid-\_r_2vp\_ .node ellipse,#chatgpt-mermaid-\_r_2vp\_ .node polygon,#chatgpt-mermaid-\_r_2vp\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2vp\_ .rough-node .label text,#chatgpt-mermaid-\_r_2vp\_ .node .label text,#chatgpt-mermaid-\_r_2vp\_ .image-shape .label,#chatgpt-mermaid-\_r_2vp\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2vp\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2vp\_ .rough-node .label,#chatgpt-mermaid-\_r_2vp\_ .node .label,#chatgpt-mermaid-\_r_2vp\_ .image-shape .label,#chatgpt-mermaid-\_r_2vp\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2vp\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2vp\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vp\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vp\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2vp\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2vp\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2vp\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2vp\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2vp\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2vp\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2vp\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vp\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vp\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2vp\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vp\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2vp\_ .icon-shape,#chatgpt-mermaid-\_r_2vp\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2vp\_ .icon-shape p,#chatgpt-mermaid-\_r_2vp\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2vp\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2vp\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2vp\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2vp\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2vp\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2vp\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2vp\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2vp\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2vp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vp\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2vp\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2vp\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2vp\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vp\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2vp\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2vp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vp\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2vp\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2vp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vp\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2vp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vp\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2vp\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2vp\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2vp\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2vp\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2vp\_ .node rect,#chatgpt-mermaid-\_r_2vp\_ .node circle,#chatgpt-mermaid-\_r_2vp\_ .node ellipse,#chatgpt-mermaid-\_r_2vp\_ .node polygon,#chatgpt-mermaid-\_r_2vp\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2vp\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2vp\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2vp\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2vp\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vp\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Create replacement indexBuild from heapValidate concurrent changesWait for relevant transactionboundariesSwitch index metadataRetire old index

Concurrent rebuilding requires additional work, multiple phases and sufficient disk capacity.

It can wait for old transactions and leave invalid index artifacts if interrupted or unsuccessful.

Inspect:

```sql
SELECT
    indexrelid::regclass AS index_name,
    indisvalid,
    indisready,
    indislive
FROM pg_index
WHERE NOT indisvalid
   OR NOT indisready;
```

Investigate before dropping any index artifact.

## **6.10 ANALYZE and statistics targets**

```sql
ANALYZE payment_transactions;
```

For a skewed column:

```sql
ALTER TABLE payment_transactions
ALTER COLUMN status
SET STATISTICS 1000;

ANALYZE payment_transactions;
```

Extended statistics:

```sql
CREATE STATISTICS payment_region_currency_stats
    (dependencies, ndistinct, mcv)
ON region_code, currency_code
FROM payment_transactions;

ANALYZE payment_transactions;
```

Statistics maintenance should address the actual estimation problem.

Increasing every column's statistics target can unnecessarily increase analysis cost and catalog storage.

# **7. MySQL InnoDB maintenance internals**

## **7.1 InnoDB MVCC and undo records**

Unlike PostgreSQL's ordinary heap-version architecture, InnoDB commonly reconstructs older row versions using undo information associated with the current clustered-index record.

An old consistent read may traverse undo history to reconstruct the row version visible to its read view.

## **7.2 Purge subsystem**

InnoDB purge removes obsolete history and performs eligible cleanup when the relevant old versions are no longer required.

Responsibilities include:

- Processing obsolete update undo history.
- Removing eligible delete-marked records.
- Reclaiming reusable undo-related storage.
- Supporting cleanup of obsolete secondary-index entries.

The purge subsystem cannot remove history that is still required by an active read view.

## **7.3 History list length**

```sql
SHOW ENGINE INNODB STATUS\G
```

Or:

```sql
SELECT
    NAME,
    COUNT,
    STATUS
FROM information_schema.INNODB_METRICS
WHERE NAME = 'trx_rseg_history_len';
```

History list length is not an exact count of obsolete rows or bytes. It represents an internal history measure associated with undo logs.

Use it as a trend and correlate it with undo storage, workload and active transactions.

## **7.4 Purge backlog scenarios**

| Condition                   | Expected effect                    |
| --------------------------- | ---------------------------------- |
| High update throughput      | Increased undo generation          |
| Old read view               | Cleanup horizon may stop advancing |
| Insufficient purge capacity | Eligible history accumulates       |
| Slow storage                | Purge processing may become slower |
| Long reporting transaction  | Can retain substantial history     |

0200K400K600K800K0102030405060

This illustrates a history-retention problem followed by cleanup after the blocking condition is removed. The values are not measured InnoDB telemetry.

## **7.5 Purge configuration**

Relevant settings include:

```ini
innodb_purge_threads = 4
innodb_purge_batch_size = 300
```

Other controls include purge-lag-related throttling and undo tablespace management.

Increasing purge threads cannot solve a read-view retention problem by itself.

## **7.6 Find old InnoDB transactions**

```sql
SELECT
    trx_id,
    trx_state,
    trx_started,
    TIMESTAMPDIFF(
        SECOND,
        trx_started,
        NOW()
    ) AS age_seconds,
    trx_mysql_thread_id,
    trx_rows_locked,
    trx_rows_modified,
    trx_query
FROM information_schema.INNODB_TRX
ORDER BY trx_started;
```

A transaction with zero modified rows can still be responsible for retaining old undo history.

## **7.7 Change buffering**

InnoDB change buffering can defer certain secondary-index modifications when the relevant pages are not in the buffer pool.

Conceptually:

\#chatgpt-mermaid-\_r_311\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_311\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_311\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_311\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_311\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_311\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_311\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_311\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_311\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_311\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_311\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_311\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_311\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_311\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_311\_ p{margin:0;}#chatgpt-mermaid-\_r_311\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_311\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_311\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_311\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_311\_ .label text,#chatgpt-mermaid-\_r_311\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_311\_ .node rect,#chatgpt-mermaid-\_r_311\_ .node circle,#chatgpt-mermaid-\_r_311\_ .node ellipse,#chatgpt-mermaid-\_r_311\_ .node polygon,#chatgpt-mermaid-\_r_311\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_311\_ .rough-node .label text,#chatgpt-mermaid-\_r_311\_ .node .label text,#chatgpt-mermaid-\_r_311\_ .image-shape .label,#chatgpt-mermaid-\_r_311\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_311\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_311\_ .rough-node .label,#chatgpt-mermaid-\_r_311\_ .node .label,#chatgpt-mermaid-\_r_311\_ .image-shape .label,#chatgpt-mermaid-\_r_311\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_311\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_311\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_311\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_311\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_311\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_311\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_311\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_311\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_311\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_311\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_311\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_311\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_311\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_311\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_311\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_311\_ .icon-shape,#chatgpt-mermaid-\_r_311\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_311\_ .icon-shape p,#chatgpt-mermaid-\_r_311\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_311\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_311\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_311\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_311\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_311\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_311\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_311\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_311\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_311\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_311\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_311\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_311\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_311\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_311\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_311\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_311\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_311\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_311\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_311\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_311\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_311\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_311\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_311\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_311\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_311\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_311\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_311\_ .node rect,#chatgpt-mermaid-\_r_311\_ .node circle,#chatgpt-mermaid-\_r_311\_ .node ellipse,#chatgpt-mermaid-\_r_311\_ .node polygon,#chatgpt-mermaid-\_r_311\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_311\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_311\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_311\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_311\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_311\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Eligible secondary-indexchangeTarget page cached?Modify pageBuffer eligible changeLater mergeYesNo

This can reduce random I/O under applicable workloads, but introduces deferred merge work.

It does not apply uniformly to every index type or modification.

MySQL 8.4 defaults and support differ from older versions; change buffering is disabled by default in 8.4. Do not assume an older configuration remains optimal.

## **7.8 Persistent optimizer statistics**

InnoDB maintains persistent statistics used by the optimizer.

Relevant configuration includes:

```ini
innodb_stats_persistent = ON
innodb_stats_auto_recalc = ON
innodb_stats_persistent_sample_pages = 20
```

Inspect:

```sql
SELECT *
FROM mysql.innodb_table_stats
WHERE database_name = 'banking';
```

```sql
SELECT *
FROM mysql.innodb_index_stats
WHERE database_name = 'banking'
  AND table_name = 'accounts';
```

The sampling mechanism can produce estimation errors for skewed or correlated data.

## **7.9 ANALYZE TABLE**

```sql
ANALYZE TABLE accounts;
```

For a skewed nonindexed predicate column:

```sql
ANALYZE TABLE payment_transactions
UPDATE HISTOGRAM ON status
WITH 128 BUCKETS;
```

Histograms can improve selectivity estimates for applicable predicates.

They do not replace all index statistics or solve every correlation problem.

## **7.10 OPTIMIZE TABLE**

```sql
OPTIMIZE TABLE accounts;
```

For ordinary InnoDB tables, this commonly maps to table rebuilding and analysis behavior.

Potential effects include:

- Reorganized physical storage.
- Rebuilt indexes.
- Reclaimed file-per-table space where applicable.
- Additional temporary storage.
- Metadata locking.
- Binary log and replica-side maintenance work.

Do not interpret `OPTIMIZE TABLE` as a lightweight equivalent of PostgreSQL ordinary VACUUM.

## **7.11 Online DDL algorithms**

| Algorithm | General behavior                                                                |
| --------- | ------------------------------------------------------------------------------- |
| INSTANT   | Supported metadata-only or non-rewriting changes                                |
| INPLACE   | Avoids the server's traditional copy algorithm, but may rebuild data internally |
| COPY      | Constructs a replacement table through copying                                  |

Example:

```sql
ALTER TABLE accounts
ADD COLUMN risk_class SMALLINT NULL,
ALGORITHM=INSTANT;
```

Example index creation:

```sql
ALTER TABLE accounts
ADD INDEX ix_accounts_customer_id (customer_id),
ALGORITHM=INPLACE,
LOCK=NONE;
```

Support depends on the exact operation, table structure and MySQL version.

Explicit algorithm and lock requirements help prevent unexpected fallback to a more disruptive operation.

## **7.12 Online DDL is not lock-free**

Even an online operation may need metadata locks at critical stages.

## **7.13 Metadata-lock diagnostics**

```sql
SELECT
    OBJECT_TYPE,
    OBJECT_SCHEMA,
    OBJECT_NAME,
    LOCK_TYPE,
    LOCK_DURATION,
    LOCK_STATUS,
    OWNER_THREAD_ID
FROM performance_schema.metadata_locks
WHERE OBJECT_SCHEMA = 'banking';
```

Where available:

```sql
SELECT *
FROM sys.schema_table_lock_waits;
```

A long-running transaction can hold metadata locks that prevent a DDL operation from acquiring its required exclusive metadata lock.

A queued DDL request can also contribute to subsequent workload blocking.

# **8. Cross-engine maintenance architecture comparison**

## **8.1 MVCC cleanup mechanisms**

**SQL Server**

Row-version cleanup and ghost-record cleanup are distinct mechanisms.

**PostgreSQL**

VACUUM and pruning reclaim eligible obsolete heap versions.

**MySQL InnoDB**

Purge processes eligible obsolete undo history and records.

## **8.2 Maintenance operation matrix**

| Operation                         | SQL Server                    | PostgreSQL                      | MySQL                           |
| --------------------------------- | ----------------------------- | ------------------------------- | ------------------------------- |
| Incremental index defragmentation | REORGANIZE                    | No direct equivalent            | No direct equivalent            |
| Index rebuild                     | REBUILD                       | REINDEX                         | ALTER TABLE                     |
| Resumable index rebuild           | Supported cases               | No equivalent general framework | No equivalent general framework |
| Concurrent index construction     | ONLINE                        | CONCURRENTLY                    | Supported online DDL            |
| Routine MVCC cleanup              | Internal background tasks     | VACUUM                          | Purge                           |
| Full table rewrite                | Applicable rebuild operations | VACUUM FULL                     | OPTIMIZE / ALTER                |
| Statistics refresh                | UPDATE STATISTICS             | ANALYZE                         | ANALYZE TABLE                   |
| Whole-database integrity suite    | CHECKDB                       | Multiple tools                  | Multiple tools                  |

## **8.3 Physical versus logical replication impact**

Maintenance does not propagate identically across replication technologies.

| Replication technology               | Maintenance impact                                                   |
| ------------------------------------ | -------------------------------------------------------------------- |
| SQL Server AG                        | Relevant physical log records transmitted and redone                 |
| PostgreSQL physical                  | Relevant WAL records streamed and replayed                           |
| PostgreSQL logical                   | Ordinary physical cleanup is not reproduced as logical row changes   |
| MySQL binlog replication             | Logged DDL or administrative statements may execute on replicas      |
| SQL Server transactional replication | Ordinary physical index maintenance is not reproduced as row changes |

A MySQL table rebuild can create a large replica-side workload without producing a binary log payload proportional to every rewritten data page.

Consequently, a universal byte-based replication model cannot accurately represent every maintenance operation.

# **9. Observability and source-code investigation**

## **9.1 Unified maintenance observability**

\#chatgpt-mermaid-\_r_32j\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_32j\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_32j\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_32j\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_32j\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_32j\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_32j\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_32j\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_32j\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_32j\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_32j\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_32j\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_32j\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_32j\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_32j\_ p{margin:0;}#chatgpt-mermaid-\_r_32j\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_32j\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_32j\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_32j\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_32j\_ .label text,#chatgpt-mermaid-\_r_32j\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_32j\_ .node rect,#chatgpt-mermaid-\_r_32j\_ .node circle,#chatgpt-mermaid-\_r_32j\_ .node ellipse,#chatgpt-mermaid-\_r_32j\_ .node polygon,#chatgpt-mermaid-\_r_32j\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_32j\_ .rough-node .label text,#chatgpt-mermaid-\_r_32j\_ .node .label text,#chatgpt-mermaid-\_r_32j\_ .image-shape .label,#chatgpt-mermaid-\_r_32j\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_32j\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_32j\_ .rough-node .label,#chatgpt-mermaid-\_r_32j\_ .node .label,#chatgpt-mermaid-\_r_32j\_ .image-shape .label,#chatgpt-mermaid-\_r_32j\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_32j\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_32j\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_32j\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_32j\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_32j\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_32j\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_32j\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_32j\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_32j\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_32j\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_32j\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_32j\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_32j\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_32j\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_32j\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_32j\_ .icon-shape,#chatgpt-mermaid-\_r_32j\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_32j\_ .icon-shape p,#chatgpt-mermaid-\_r_32j\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_32j\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_32j\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_32j\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_32j\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_32j\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_32j\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_32j\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_32j\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_32j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_32j\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_32j\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_32j\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_32j\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_32j\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_32j\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_32j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_32j\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_32j\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_32j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_32j\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_32j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_32j\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_32j\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_32j\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_32j\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_32j\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_32j\_ .node rect,#chatgpt-mermaid-\_r_32j\_ .node circle,#chatgpt-mermaid-\_r_32j\_ .node ellipse,#chatgpt-mermaid-\_r_32j\_ .node polygon,#chatgpt-mermaid-\_r_32j\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_32j\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_32j\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_32j\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_32j\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_32j\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database engine metricsMaintenance telemetryApplication latency and SLOsStorage and replicationmetricsMaintenance debtassessmentResource forecastingPolicy decisionApproved operationRuntime monitoringPost-maintenanceverification

## **9.2 Proposed BankDBRE metrics**

| Metric                                  | Meaning                                   |
| --------------------------------------- | ----------------------------------------- |
| `maintenance_job_duration_seconds`      | Operation duration                        |
| `maintenance_job_state`                 | Pending, running, paused or complete      |
| `maintenance_cpu_pct`                   | Estimated or measured maintenance CPU     |
| `maintenance_io_bytes_total`            | Attributed I/O                            |
| `maintenance_log_bytes_total`           | Attributed log generation                 |
| `maintenance_blocked_seconds`           | Time waiting for required locks           |
| `maintenance_deferred_total`            | Policy-based deferrals                    |
| `maintenance_debt_age_seconds`          | Age of unresolved maintenance requirement |
| `maintenance_replication_backlog_bytes` | Replication pressure                      |
| `maintenance_integrity_failures_total`  | Integrity-check failures                  |

These are proposed normalized metrics, not built-in metrics common to all three engines.

## **9.3 SQL Server wait correlation**

```sql
SELECT
    wait_type,
    waiting_tasks_count,
    wait_time_ms
FROM sys.dm_os_wait_stats
WHERE wait_type IN (
    'WRITELOG',
    'PAGEIOLATCH_SH',
    'PAGEIOLATCH_EX',
    'PAGELATCH_EX',
    'RESOURCE_SEMAPHORE',
    'LCK_M_SCH_M',
    'HADR_SYNC_COMMIT'
);
```

Measure interval deltas and correlate them with active maintenance requests.

```sql
SELECT
    session_id,
    command,
    status,
    percent_complete,
    wait_type,
    blocking_session_id,
    cpu_time,
    total_elapsed_time,
    reads,
    writes
FROM sys.dm_exec_requests
WHERE database_id = DB_ID();
```

Not every command reports meaningful `percent_complete`.

## **9.4 PostgreSQL maintenance progress views**

| View                            | Responsibility                                   |
| ------------------------------- | ------------------------------------------------ |
| `pg_stat_progress_vacuum`       | VACUUM                                           |
| `pg_stat_progress_create_index` | Index creation and applicable rebuild operations |
| `pg_stat_progress_analyze`      | ANALYZE                                          |
| `pg_stat_progress_cluster`      | CLUSTER and VACUUM FULL                          |
| `pg_stat_activity`              | Active sessions and waits                        |
| `pg_stat_io`                    | Engine I/O statistics                            |

Example:

```sql
SELECT *
FROM pg_stat_progress_create_index;
```

## **9.5 MySQL maintenance diagnostics**

```sql
SELECT
    THREAD_ID,
    EVENT_NAME,
    WORK_COMPLETED,
    WORK_ESTIMATED
FROM performance_schema.events_stages_current;
```

Stage instrumentation must be available and enabled.

Other useful sources include:

```sql
SHOW ENGINE INNODB STATUS\G
```

```sql
SELECT *
FROM performance_schema.events_statements_current;
```

```sql
SELECT *
FROM performance_schema.metadata_locks
WHERE LOCK_STATUS = 'PENDING';
```

## **9.6 PostgreSQL source-code investigation map**

| Source path                                 | Engineering responsibility             |
| ------------------------------------------- | -------------------------------------- |
| `src/backend/postmaster/autovacuum.c`       | Autovacuum scheduling and worker logic |
| `src/backend/commands/vacuum.c`             | VACUUM coordination                    |
| `src/backend/access/heap/vacuumlazy.c`      | Heap vacuum implementation             |
| `src/backend/access/heap/pruneheap.c`       | Heap pruning                           |
| `src/backend/access/heap/visibilitymap.c`   | Visibility map                         |
| `src/backend/storage/freespace/freespace.c` | Free space map                         |
| `src/backend/access/nbtree/nbtpage.c`       | B-tree page management                 |
| `src/backend/access/nbtree/nbtinsert.c`     | B-tree insertion and splits            |
| `src/backend/commands/analyze.c`            | Statistics collection                  |
| `src/backend/commands/indexcmds.c`          | Index operations                       |

Recommended investigation:

```plaintext
Autovacuum relation selection
    → Cleanup horizon calculation
    → Heap scanning and pruning
    → Dead tuple tracking
    → Index cleanup
    → Visibility map updates
    → Freezing and relation age updates
```

## **9.7 MySQL source-code investigation map**

| Source path                                 | Responsibility             |
| ------------------------------------------- | -------------------------- |
| `storage/innobase/trx/trx0purge.cc`         | Purge subsystem            |
| `storage/innobase/trx/trx0undo.cc`          | Undo management            |
| `storage/innobase/row/row0purge.cc`         | Row-level purge            |
| `storage/innobase/row/row0vers.cc`          | Row-version reconstruction |
| `storage/innobase/btr/btr0btr.cc`           | B-tree management          |
| `storage/innobase/ibuf/ibuf0ibuf.cc`        | Change buffering           |
| `storage/innobase/dict/dict0stats.cc`       | InnoDB statistics          |
| `storage/innobase/handler/handler0alter.cc` | InnoDB ALTER operations    |
| `sql/mdl.cc`                                | Metadata locking           |

Trace purge eligibility separately from purge execution capacity.

The distinction explains why adding workers may have no effect when an old read view prevents cleanup.

## **9.8 SQL Server investigation boundary**

SQL Server's storage engine is proprietary.

Use documented behavior, execution plans, DMVs, Extended Events, performance counters and controlled experiments.

The PostgreSQL and MySQL source paths above are investigation starting points. I have not checked out and inspected the version-specific source trees during this lesson.

# **10. Maintenance failure scenarios**

## **10.1 Maintenance-induced service outage**

Consider a payment system with:

```plaintext
Storage capacity:             600 MB/s
Normal production demand:     420 MB/s
Index rebuild demand:         350 MB/s
Combined demand:              770 MB/s
```

The storage system cannot sustain the combined demand.

Queueing increases, transaction latency rises, connection pools saturate and application requests begin timing out.

The database may remain technically available while violating its service-level objectives.

## **10.2 Failure propagation**

\#chatgpt-mermaid-\_r_33v\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_33v\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_33v\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_33v\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_33v\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_33v\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_33v\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_33v\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_33v\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_33v\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_33v\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_33v\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_33v\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_33v\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_33v\_ p{margin:0;}#chatgpt-mermaid-\_r_33v\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_33v\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_33v\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_33v\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_33v\_ .label text,#chatgpt-mermaid-\_r_33v\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_33v\_ .node rect,#chatgpt-mermaid-\_r_33v\_ .node circle,#chatgpt-mermaid-\_r_33v\_ .node ellipse,#chatgpt-mermaid-\_r_33v\_ .node polygon,#chatgpt-mermaid-\_r_33v\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_33v\_ .rough-node .label text,#chatgpt-mermaid-\_r_33v\_ .node .label text,#chatgpt-mermaid-\_r_33v\_ .image-shape .label,#chatgpt-mermaid-\_r_33v\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_33v\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_33v\_ .rough-node .label,#chatgpt-mermaid-\_r_33v\_ .node .label,#chatgpt-mermaid-\_r_33v\_ .image-shape .label,#chatgpt-mermaid-\_r_33v\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_33v\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_33v\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_33v\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_33v\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_33v\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_33v\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_33v\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_33v\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_33v\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_33v\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_33v\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_33v\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_33v\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_33v\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_33v\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_33v\_ .icon-shape,#chatgpt-mermaid-\_r_33v\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_33v\_ .icon-shape p,#chatgpt-mermaid-\_r_33v\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_33v\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_33v\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_33v\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_33v\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_33v\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_33v\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_33v\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_33v\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_33v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_33v\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_33v\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_33v\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_33v\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_33v\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_33v\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_33v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_33v\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_33v\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_33v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_33v\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_33v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_33v\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_33v\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_33v\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_33v\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_33v\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_33v\_ .node rect,#chatgpt-mermaid-\_r_33v\_ .node circle,#chatgpt-mermaid-\_r_33v\_ .node ellipse,#chatgpt-mermaid-\_r_33v\_ .node polygon,#chatgpt-mermaid-\_r_33v\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_33v\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_33v\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_33v\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_33v\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_33v\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Uncontrolled maintenanceStorage saturationTransaction latencyincreasesConnection pool exhaustionApplication timeoutsClient retriesAmbiguous paymentoutcomes

Retries can amplify the original maintenance-induced overload.

## **10.3 Log storage exhaustion**

An index rebuild generates substantial log activity while a regional replica is disconnected.

Required log history cannot be released.

The primary log volume grows until available capacity becomes critically low.

The correct policy considers retention risk before starting maintenance, not only when the log volume becomes full.

## **10.4 Cleanup starvation**

```plaintext
High workload
    → Maintenance repeatedly deferred
    → More obsolete versions
    → More pages and undo history
    → Higher query cost
    → Less spare maintenance capacity
    → Further maintenance deferral
```

This is a positive feedback loop.

A maintenance scheduler must account for debt age and mandatory cleanup deadlines, rather than indefinitely prioritizing current foreground workload.

## **10.5 Cancellation is not immediate recovery**

| Operation                             | Cancellation consideration                                       |
| ------------------------------------- | ---------------------------------------------------------------- |
| SQL Server nonresumable rebuild       | Rollback can consume substantial time and resources              |
| SQL Server resumable rebuild          | Pause may preserve work and allocated space                      |
| PostgreSQL ordinary VACUUM            | Previously completed cleanup may remain; work may need repeating |
| PostgreSQL concurrent index operation | Invalid index artifacts may require investigation                |
| MySQL online DDL                      | Rollback or cleanup may continue after cancellation request      |

A cancellation request is not evidence that the operation has stopped.

## **10.6 Statistics-induced plan regression**

Refreshing statistics can trigger plan changes.

A new plan may be better for the average parameter value but worse for a high-value banking workload.

Post-maintenance verification must therefore include:

| Layer              | Evidence                                 |
| ------------------ | ---------------------------------------- |
| SQL Server         | Query Store plan and runtime changes     |
| PostgreSQL         | Execution plans and statement statistics |
| MySQL              | EXPLAIN ANALYZE and statement metrics    |
| Application        | Latency, errors and throughput           |
| Financial controls | Transaction completeness and invariants  |

# **11. Workload-aware maintenance optimization**

## **11.1 Maintenance admission architecture**

## **11.2 Maintenance candidate ranking**

One possible prioritization heuristic:

\\[ Priority= \frac{Benefit\times Urgency\times Confidence} {Cost\times Risk} \\]

This is an illustrative policy score, not an established universal database formula.

Mandatory safety operations should have separate escalation rules rather than competing solely through a discretionary benefit score.

## **11.3 Admission conditions**

| Condition                  | Illustrative threshold |
| -------------------------- | ---------------------- |
| Telemetry age              | ≤ 30 seconds           |
| Forecast combined CPU      | ≤ 75%                  |
| Forecast combined I/O      | ≤ 400 MB/s             |
| Current P99 latency        | ≤ 50 ms                |
| Forecast free storage      | ≥ 10 GB                |
| Forecast replica backlog   | ≤ 5 GB                 |
| Maintenance window reserve | ≥ 60 seconds           |
| Backup activity            | No conflicting backup  |
| Database health            | Verified acceptable    |

These thresholds are chosen for the educational implementation, not calibrated production recommendations.

## **11.4 Workload forecasting**

A production scheduler should combine:

- Historical workload by hour and day.
- Seasonal financial processing peaks.
- Current application traffic.
- Upcoming settlement and reporting windows.
- Resource consumption from previous maintenance executions.
- Prediction uncertainty and reserve capacity.

An exponentially weighted moving average is one possible short-term estimator:

\\[ \hat{x}\_{t+1}=\alpha x_t+(1-\alpha)\hat{x}\_t \\]

Higher \\(\alpha\\) responds faster to recent changes but is more sensitive to transient spikes.

For maintenance admission, a conservative upper forecast is usually more useful than a simple average.

## **11.5 Runtime feedback**

A robust controller continuously reevaluates safety conditions.

\#chatgpt-mermaid-\_r_344\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_344\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_344\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_344\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_344\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_344\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_344\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_344\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_344\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_344\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_344\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_344\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_344\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_344\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_344\_ p{margin:0;}#chatgpt-mermaid-\_r_344\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_344\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_344\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_344\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_344\_ .label text,#chatgpt-mermaid-\_r_344\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_344\_ .node rect,#chatgpt-mermaid-\_r_344\_ .node circle,#chatgpt-mermaid-\_r_344\_ .node ellipse,#chatgpt-mermaid-\_r_344\_ .node polygon,#chatgpt-mermaid-\_r_344\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_344\_ .rough-node .label text,#chatgpt-mermaid-\_r_344\_ .node .label text,#chatgpt-mermaid-\_r_344\_ .image-shape .label,#chatgpt-mermaid-\_r_344\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_344\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_344\_ .rough-node .label,#chatgpt-mermaid-\_r_344\_ .node .label,#chatgpt-mermaid-\_r_344\_ .image-shape .label,#chatgpt-mermaid-\_r_344\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_344\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_344\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_344\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_344\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_344\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_344\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_344\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_344\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_344\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_344\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_344\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_344\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_344\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_344\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_344\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_344\_ .icon-shape,#chatgpt-mermaid-\_r_344\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_344\_ .icon-shape p,#chatgpt-mermaid-\_r_344\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_344\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_344\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_344\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_344\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_344\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_344\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_344\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_344\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_344\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_344\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_344\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_344\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_344\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_344\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_344\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_344\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_344\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_344\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_344\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_344\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_344\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_344\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_344\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_344\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_344\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_344\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_344\_ .node rect,#chatgpt-mermaid-\_r_344\_ .node circle,#chatgpt-mermaid-\_r_344\_ .node ellipse,#chatgpt-mermaid-\_r_344\_ .node polygon,#chatgpt-mermaid-\_r_344\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_344\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_344\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_344\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_344\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_344\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Admit jobExecute bounded workCollect telemetryWithin budget?Request pause or stopVerify engine stateReassess before resumingYesNo

Production implementations should include hysteresis, cooldown periods, retry limits and distributed ownership.

Otherwise, the scheduler may repeatedly pause and resume jobs around a threshold.

## **11.6 Backup coordination**

Maintenance and backup can compete for storage, CPU and network resources.

However, a backup running does not universally prohibit maintenance.

The policy depends on:

| Consideration       | Question                                             |
| ------------------- | ---------------------------------------------------- |
| Resource contention | Can both workloads fit within capacity?              |
| Recovery coverage   | Is a verified recovery path available?               |
| Log retention       | Will concurrent operations retain excessive history? |
| Snapshot storage    | Could copy-on-write growth exhaust capacity?         |
| Recovery objectives | Will maintenance compromise RPO or RTO?              |

The educational BankDBRE implementation conservatively blocks discretionary jobs whenever a backup is active.

# **12. Build from scratch — BankDBRE v0.5 → v0.6**

## **12.1 Implementation result**

The actual BankDBRE v0.5 archive from Lesson 37 was available. I extracted its eight Python source files and extended the project with a maintenance admission policy and execution-state controller.

**Download BankDBRE v0.6 — Complete Python project**

Inherited HA, backup, DR and replication modules, new maintenance module, tests and execution results.

&#x20;46 of 46 automated tests passed

Individual files:

maintenance.py · test_maintenance.py · Actual test results

## **12.2 Project structure**

```plaintext
bankdbre_v06/
├── ha_model.py
├── test_ha_model.py
├── backup.py
├── test_backup.py
├── dr.py
├── test_dr.py
├── replication.py
├── test_replication.py
├── maintenance.py
├── test_maintenance.py
└── test-results.txt
```

No third-party Python dependencies are required.

## **12.3 New architecture**

\#chatgpt-mermaid-\_r_349\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_349\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_349\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_349\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_349\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_349\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_349\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_349\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_349\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_349\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_349\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_349\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_349\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_349\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_349\_ p{margin:0;}#chatgpt-mermaid-\_r_349\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_349\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_349\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_349\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_349\_ .label text,#chatgpt-mermaid-\_r_349\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_349\_ .node rect,#chatgpt-mermaid-\_r_349\_ .node circle,#chatgpt-mermaid-\_r_349\_ .node ellipse,#chatgpt-mermaid-\_r_349\_ .node polygon,#chatgpt-mermaid-\_r_349\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_349\_ .rough-node .label text,#chatgpt-mermaid-\_r_349\_ .node .label text,#chatgpt-mermaid-\_r_349\_ .image-shape .label,#chatgpt-mermaid-\_r_349\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_349\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_349\_ .rough-node .label,#chatgpt-mermaid-\_r_349\_ .node .label,#chatgpt-mermaid-\_r_349\_ .image-shape .label,#chatgpt-mermaid-\_r_349\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_349\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_349\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_349\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_349\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_349\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_349\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_349\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_349\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_349\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_349\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_349\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_349\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_349\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_349\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_349\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_349\_ .icon-shape,#chatgpt-mermaid-\_r_349\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_349\_ .icon-shape p,#chatgpt-mermaid-\_r_349\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_349\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_349\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_349\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_349\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_349\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_349\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_349\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_349\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_349\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_349\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_349\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_349\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_349\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_349\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_349\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_349\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_349\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_349\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_349\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_349\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_349\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_349\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_349\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_349\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_349\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_349\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_349\_ .node rect,#chatgpt-mermaid-\_r_349\_ .node circle,#chatgpt-mermaid-\_r_349\_ .node ellipse,#chatgpt-mermaid-\_r_349\_ .node polygon,#chatgpt-mermaid-\_r_349\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_349\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_349\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_349\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_349\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_349\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Maintenance jobspecificationAdmission policyDatabase telemetry sampleExisting replica eligibilityAll safety gates pass?Defer and record reasonsRunning stateRuntime telemetryBudget violation?Pause or stop requestedVerified engine outcomePaused or stoppedNoYesNoYes

The module is a deterministic policy model. It does not connect to a database or issue maintenance SQL automatically.

## **12.4 Telemetry model**

Actual implementation:

```python
from dataclasses import dataclass


@dataclass(frozen=True)
class Sample:
    age_s: float
    cpu_pct: float
    io_mb_s: float
    p99_ms: float
    free_mb: float
    backlog_mb: float
    generation_mb_s: float
    apply_mb_s: float
    window_s: float
    backup_active: bool = False
    healthy: bool = True
```

The sample represents an externally collected snapshot of database and workload health.

| Field             | Interpretation                        |
| ----------------- | ------------------------------------- |
| `age_s`           | Age of telemetry                      |
| `cpu_pct`         | Baseline CPU consumption              |
| `io_mb_s`         | Baseline I/O demand                   |
| `p99_ms`          | Observed application latency          |
| `free_mb`         | Available modeled storage             |
| `backlog_mb`      | Current replication backlog           |
| `generation_mb_s` | Baseline log generation               |
| `apply_mb_s`      | Effective replica processing capacity |
| `window_s`        | Remaining permitted execution time    |
| `backup_active`   | Backup coordination gate              |
| `healthy`         | Externally asserted health condition  |

The baseline resource values should exclude the proposed incremental maintenance demand.

## **12.5 Maintenance job specification**

```python
@dataclass(frozen=True)
class Job:
    name: str
    seconds: float
    cpu_pct: float
    io_mb_s: float
    scratch_mb: float
    log_mb_s: float
    justified: bool = True
    resumable: bool = False
```

Example:

```python
job = Job(
    name="accounts_index_rebuild",
    seconds=100,
    cpu_pct=20,
    io_mb_s=100,
    scratch_mb=1000,
    log_mb_s=10,
    justified=True,
    resumable=True
)
```

This specifies estimated incremental resource consumption.

It does not prove that a corresponding real SQL operation supports resumption.

## **12.6 Policy configuration**

```python
@dataclass(frozen=True)
class Policy:
    max_age_s: float = 30
    max_cpu_pct: float = 75
    max_io_mb_s: float = 400
    max_p99_ms: float = 50
    min_free_mb: float = 10000
    max_backlog_mb: float = 5000
    reserve_s: float = 60
```

The policy separates configuration from job-specific estimates and current telemetry.

## **12.7 Forecast calculations**

The actual implementation conservatively estimates peak replication backlog:

```python
peak_backlog = (
    s.backlog_mb
    + max(
        0,
        s.generation_mb_s
        + j.log_mb_s
        - s.apply_mb_s
    ) * j.seconds
)
```

It does not credit potential backlog reduction when deciding whether the peak is acceptable.

Storage calculation:

```python
free_after = (
    s.free_mb
    - j.scratch_mb
    - (
        s.generation_mb_s
        + j.log_mb_s
    ) * j.seconds
)
```

This assumes all newly generated log bytes remain retained during the operation.

It is intentionally conservative and does not credit log truncation.

## **12.8 Policy evaluation**

The policy returns all detected admission failures rather than stopping at the first failure.

Representative actual logic:

```python
reasons = []

for bad, reason in [
    (not j.justified, "not justified"),
    (not s.healthy, "unhealthy"),
    (s.age_s > self.max_age_s, "stale telemetry"),
    (s.backup_active, "backup active"),

    (
        s.cpu_pct + j.cpu_pct > self.max_cpu_pct,
        "CPU budget"
    ),
    (
        s.io_mb_s + j.io_mb_s > self.max_io_mb_s,
        "IO budget"
    ),
    (
        s.p99_ms > self.max_p99_ms,
        "latency budget"
    ),
    (
        free_after < self.min_free_mb,
        "storage reserve"
    ),
    (
        peak_backlog > self.max_backlog_mb,
        "replication budget"
    ),
    (
        j.seconds + self.reserve_s > s.window_s,
        "window budget"
    )
]:
    if bad:
        reasons.append(reason)

return tuple(reasons)
```

The complete file also checks numeric inputs for negative and non-finite values and validates selected job parameters.

## **12.9 Interactive maintenance admission simulator**

The following calculator mirrors the principal resource gates using a subset of the model's inputs.

### **BankDBRE maintenance policy simulator**

Fixed job duration: 100 seconds · Scratch space: 1,000 MB · Combined log generation: 30 MB/s · Window: 1,000 seconds

Baseline CPU**30%**

Maintenance CPU**20%**

Baseline I/O**100 MB/s**

Maintenance I/O**100 MB/s**

Current P99 latency**10 ms**

Free storage**100,000 MB**

Current replica backlog**100 MB**

Replica apply capacity**50 MB/s**

Backup active

Telemetry fresh

Database healthy

Projected CPU

# **50%**

Projected I/O

# **200 MB/s**

Peak replica backlog

# **100 MB**

Remaining free space

# **96,000 MB**

## **ADMIT MAINTENANCE**

All modeled admission conditions are satisfied.Reset simulation

## **12.10 Execution-state machine**

The important distinction is between requesting an operation to stop and confirming that it has actually stopped.

## **12.11 Runtime policy reevaluation**

Actual controller logic:

```python
def observe(self, s, remaining):
    from dataclasses import replace

    if (
        self.state != "RUNNING"
        or not isfinite(remaining)
        or not 0 < remaining <= self.job.seconds
    ):
        raise ValueError("state or remaining")

    reasons = self.policy.evaluate(
        s,
        replace(self.job, seconds=remaining)
    )

    if reasons:
        self.state = (
            "PAUSE_REQUESTED"
            if self.job.resumable
            else "STOP_REQUESTED"
        )

        self.audit.append(
            (self.state, reasons)
        )

    return reasons
```

The remaining-duration estimate allows the runtime forecast to account for work that has already been completed.

## **12.12 Verified stopping**

```python
def confirm_stop(self, verified):
    if (
        not verified
        or self.state not in (
            "PAUSE_REQUESTED",
            "STOP_REQUESTED"
        )
    ):
        raise ValueError("stop not verified")

    self.state = (
        "PAUSED"
        if self.state == "PAUSE_REQUESTED"
        else "STOPPED"
    )

    self.audit.append((self.state, ()))
```

The `verified` argument is a trusted external assertion.

A production implementation would require an actual database adapter to establish whether the operation has paused, completed, rolled back or failed.

## **12.13 Integration with Lesson 37**

The actual inherited `Replica` class provides history and applied-position eligibility.

```python
from replication import Replica, Transaction
from maintenance import Sample, Job, Policy, Controller
from dataclasses import replace

replica = Replica("banking-history")

replica.receive(
    "banking-history",
    Transaction(
        1,
        "P1001",
        (("account:A", 900),)
    )
)

replica.flush(1)

sample = Sample(
    age_s=1,
    cpu_pct=30,
    io_mb_s=100,
    p99_ms=10,
    free_mb=100000,
    backlog_mb=100,
    generation_mb_s=20,
    apply_mb_s=50,
    window_s=1000
)

job = Job(
    "index",
    100,
    20,
    100,
    1000,
    10,
    resumable=True
)

controller = Controller(Policy(), job)

print(
    controller.start(
        replace(
            sample,
            healthy=replica.eligible(
                "banking-history", 1
            )
        )
    )
)
```

Expected:

```plaintext
('unhealthy',)
```

The replica has flushed the transaction but has not applied it.

```python
replica.apply(1)

print(
    controller.start(
        replace(
            sample,
            healthy=replica.eligible(
                "banking-history", 1
            )
        )
    )
)
```

Expected:

```plaintext
()
```

The empty tuple means no modeled admission failures.

This behavior was verified by an executed integration test.

## **12.14 Actual automated test results**

Total tests

# **46**

Passed

# **46**

Failed

# **0**

HA**8/8**

Backup and restore**8/8**

Disaster recovery**10/10**

Replication**10/10**

Maintenance**10/10**

Actual local execution duration: 0.100 seconds.

New test coverage:

| Test                       | Verified behavior                       | Result |
| -------------------------- | --------------------------------------- | ------ |
| `test_admit`               | Healthy job admitted                    | Pass   |
| `test_cpu_io`              | CPU and I/O violations reported         | Pass   |
| `test_stale_backup`        | Stale telemetry and backup gates        | Pass   |
| `test_storage`             | Storage reserve protected               | Pass   |
| `test_replication`         | Forecast replication pressure           | Pass   |
| `test_window`              | Remaining window protected              | Pass   |
| `test_invalid`             | Non-finite input rejected               | Pass   |
| `test_pause_resume`        | Verified pause and subsequent admission | Pass   |
| `test_stop`                | Nonresumable operation stop lifecycle   | Pass   |
| `test_replica_health_gate` | Inherited replica integration           | Pass   |

Actual execution output:

```plaintext
----------------------------------------------------------------------
Ran 46 tests in 0.100s

OK
```

The ZIP archive also passed its compressed-data integrity check.

## **12.15 Execute locally**

```bash
unzip bankdbre_v06.zip -d bankdbre_v06

cd bankdbre_v06

python3 -m unittest discover -v
```

Execute only the maintenance tests:

```bash
python3 -m unittest test_maintenance -v
```

## **12.16 Implementation scope and technical debt**

| Capability                                | Status          |
| ----------------------------------------- | --------------- |
| Actual previous package reused            | Implemented     |
| Resource-budget admission                 | Implemented     |
| Storage forecast                          | Implemented     |
| Replication backlog forecast              | Implemented     |
| Backup coordination gate                  | Implemented     |
| Stale telemetry gate                      | Implemented     |
| Runtime reevaluation                      | Implemented     |
| Pause and stop state transitions          | Implemented     |
| Replica health integration                | Tested          |
| Real database adapters                    | Not implemented |
| Actual workload forecasting               | Not implemented |
| Distributed scheduling and leases         | Not implemented |
| Persistent audit storage                  | Not implemented |
| Mandatory-maintenance escalation          | Not implemented |
| Engine-specific cancellation verification | Not implemented |
| Concurrent job resource reservation       | Not implemented |

Additional limitations:

The controller uses a single-job, single-process model with trusted inputs. It does not validate every possible input datatype or authenticate telemetry.

Resuming a paused job conservatively reevaluates the original job specification, rather than persisting an engine-reported remaining-work estimate.

The storage model combines scratch and log consumption into one budget. Production systems require separate volume-level accounting.

There is no hysteresis or cooldown mechanism, and no automatic distinction between discretionary maintenance and urgent anti-wraparound work.

These are deliberate educational scope choices. The package is not a production maintenance executor.

# **13. Enterprise banking maintenance scenarios**

## **13.1 Reference architecture**

\#chatgpt-mermaid-\_r_36n\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_36n\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_36n\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_36n\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_36n\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_36n\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_36n\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_36n\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_36n\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_36n\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_36n\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_36n\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_36n\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_36n\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_36n\_ p{margin:0;}#chatgpt-mermaid-\_r_36n\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_36n\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_36n\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_36n\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_36n\_ .label text,#chatgpt-mermaid-\_r_36n\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_36n\_ .node rect,#chatgpt-mermaid-\_r_36n\_ .node circle,#chatgpt-mermaid-\_r_36n\_ .node ellipse,#chatgpt-mermaid-\_r_36n\_ .node polygon,#chatgpt-mermaid-\_r_36n\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_36n\_ .rough-node .label text,#chatgpt-mermaid-\_r_36n\_ .node .label text,#chatgpt-mermaid-\_r_36n\_ .image-shape .label,#chatgpt-mermaid-\_r_36n\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_36n\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_36n\_ .rough-node .label,#chatgpt-mermaid-\_r_36n\_ .node .label,#chatgpt-mermaid-\_r_36n\_ .image-shape .label,#chatgpt-mermaid-\_r_36n\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_36n\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_36n\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_36n\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_36n\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_36n\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_36n\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_36n\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_36n\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_36n\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_36n\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_36n\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_36n\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_36n\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_36n\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_36n\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_36n\_ .icon-shape,#chatgpt-mermaid-\_r_36n\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_36n\_ .icon-shape p,#chatgpt-mermaid-\_r_36n\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_36n\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_36n\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_36n\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_36n\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_36n\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_36n\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_36n\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_36n\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_36n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_36n\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_36n\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_36n\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_36n\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_36n\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_36n\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_36n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_36n\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_36n\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_36n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_36n\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_36n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_36n\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_36n\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_36n\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_36n\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_36n\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_36n\_ .node rect,#chatgpt-mermaid-\_r_36n\_ .node circle,#chatgpt-mermaid-\_r_36n\_ .node ellipse,#chatgpt-mermaid-\_r_36n\_ .node polygon,#chatgpt-mermaid-\_r_36n\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_36n\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_36n\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_36n\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_36n\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_36n\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Core banking applicationsAuthoritative databaseLocal HA replicaRegional DR replicaIndependent backupplatformDBRE maintenance controllerWorkload forecastDatabase healthReplication healthBackup coordinationMaintenance policyApproved engine-specificexecutorAudit and validation

## **13.2 Scenario A — End-of-day settlement conflict**

A bank schedules a large index rebuild at midnight.

However, end-of-day settlement processing has overrun its expected completion time.

| Metric         | Normal window | Actual   |
| -------------- | ------------- | -------- |
| CPU            | 30%           | 70%      |
| Storage I/O    | 150 MB/s      | 450 MB/s |
| Log generation | 40 MB/s       | 180 MB/s |
| P99 latency    | 12 ms         | 45 ms    |

The scheduled maintenance window exists, but the available resource budget does not.

The correct action is to defer discretionary maintenance or select a smaller safe operation.

## **13.3 Scenario B — Reporting causes PostgreSQL bloat**

A reporting application opens a repeatable-read transaction and keeps it active for six hours.

During that period:

```plaintext
Update rate: 10,000 rows/s
Duration:    21,600 seconds
```

Potential obsolete version generation:

\\[ 10000\times21600=216000000 \\]

216 million versions may be generated, although actual retention and reclaimability depend on workload and MVCC behavior.

The root cause is not necessarily insufficient autovacuum workers.

Potential architectural improvements include shorter reporting transactions, controlled snapshots, dedicated reporting systems and explicit freshness policies.

## **13.4 Scenario C — InnoDB history accumulation**

A customer analytics job uses a long-lived consistent read against the primary.

InnoDB history list length increases continuously.

Increasing purge threads does not resolve the problem because the read view still requires the old history.

DBRE should identify the retaining transaction and coordinate a safe business-approved resolution.

## **13.5 Scenario D — Index rebuild overloads regional DR**

Assume:

| Parameter                         | Value      |
| --------------------------------- | ---------- |
| Production log generation         | 120 MB/s   |
| Additional rebuild log generation | 100 MB/s   |
| Regional replica capacity         | 180 MB/s   |
| Maintenance duration              | 30 minutes |

Additional backlog:

\\[ (120+100-180)\times1800=72000\text{ MB} \\]

72 GB.

Post-maintenance catch-up:

\\[ \frac{72000}{180-120}=1200s \\]

20 minutes.

This may violate the regional freshness objective. Whether it affects RPO depends on how much of the backlog is not yet durable remotely, rather than merely unapplied.

## **13.6 Scenario E — Integrity check finds corruption**

The bank must not automatically run a destructive repair command.

The recovery workflow should connect:

```plaintext
Integrity failure
    → Incident declaration
    → Preserve evidence
    → Identify affected financial records
    → Select verified recovery source
    → Restore and validate
    → Reconcile acknowledged operations
    → Approve return to service
```

This integrates maintenance with BankDBRE's previous backup and disaster recovery capabilities.

## **13.7 Scenario F — Statistics refresh causes payment latency regression**

A statistics update changes the plan for a high-frequency payment lookup.

| Metric             | Before  | After  |
| ------------------ | ------- | ------ |
| P99 latency        | 15 ms   | 180 ms |
| Logical reads      | 30      | 12,000 |
| Payment throughput | 2,000/s | 700/s  |

These are illustrative incident values.

The response should identify the plan change, evaluate estimation errors and apply an approved mitigation.

Maintenance success cannot be defined solely as successful completion of the SQL command.

# **14. Controlled engineering laboratories**

The database laboratories below are designed for disposable environments. The Python implementation tests were executed; these live-engine experiments were not.

## **Lab 01 — SQL Server page density and fragmentation**

Create a randomly keyed table:

```sql
CREATE TABLE dbo.L38_RandomKeys (
    id UNIQUEIDENTIFIER NOT NULL
        DEFAULT NEWID(),
    payload CHAR(200) NOT NULL,
    CONSTRAINT PK_L38_RandomKeys
        PRIMARY KEY CLUSTERED (id)
);
```

Populate:

```sql
INSERT INTO dbo.L38_RandomKeys (payload)
SELECT TOP (100000)
    REPLICATE('X', 200)
FROM sys.all_objects AS a
CROSS JOIN sys.all_objects AS b;
```

Inspect:

```sql
SELECT
    page_count,
    avg_fragmentation_in_percent,
    avg_page_space_used_in_percent
FROM sys.dm_db_index_physical_stats(
    DB_ID(),
    OBJECT_ID('dbo.L38_RandomKeys'),
    1,
    NULL,
    'DETAILED'
)
WHERE index_level = 0;
```

Rebuild with different fill factors and repeat the insertion workload.

Record page count, logical reads, log generation and insertion latency.

## **Lab 02 — SQL Server rebuild versus reorganize**

```sql
ALTER INDEX PK_L38_RandomKeys
ON dbo.L38_RandomKeys
REORGANIZE;
```

Compare with:

```sql
ALTER INDEX PK_L38_RandomKeys
ON dbo.L38_RandomKeys
REBUILD WITH (
    FILLFACTOR = 90,
    MAXDOP = 2
);
```

For a fair comparison, restore equivalent starting states before each experiment.

Measure:

| Metric                 | Unit             |
| ---------------------- | ---------------- |
| Duration               | Seconds          |
| CPU                    | CPU milliseconds |
| Data I/O               | MB               |
| Log generation         | MB               |
| Final density          | Percent          |
| Foreground P99 latency | Milliseconds     |

## **Lab 03 — SQL Server statistics skew**

```sql
CREATE TABLE dbo.L38_Payments (
    id BIGINT IDENTITY PRIMARY KEY,
    status VARCHAR(20) NOT NULL,
    amount BIGINT NOT NULL
);

CREATE INDEX IX_L38_Payments_Status
ON dbo.L38_Payments(status);
```

Load a skewed distribution of completed and pending payments.

Capture execution plans before and after changing the distribution and refreshing statistics.

```sql
UPDATE STATISTICS dbo.L38_Payments
WITH FULLSCAN;
```

Compare estimated rows, actual rows, access methods and logical reads.

## **Lab 04 — SQL Server resumable maintenance**

On a supported edition and index type, start a sufficiently large resumable index rebuild.

Inspect `sys.index_resumable_operations`, pause the operation and verify the reported state before resuming.

Measure the retained storage while paused.

Do not assume the pause has completed merely because the pause command was submitted.

## **Lab 05 — SQL Server integrity-check cost**

In a disposable database:

```sql
DBCC CHECKDB WITH ESTIMATEONLY;
```

```sql
DBCC CHECKDB
WITH PHYSICAL_ONLY, NO_INFOMSGS;
```

```sql
DBCC CHECKDB
WITH NO_INFOMSGS;
```

Compare duration, temporary-space demand and storage activity.

Do not deliberately corrupt production database files.

## **Lab 06 — PostgreSQL dead tuple generation**

```sql
CREATE TABLE l38_accounts (
    account_id BIGINT PRIMARY KEY,
    balance BIGINT NOT NULL,
    padding TEXT
);

INSERT INTO l38_accounts
SELECT
    n,
    100000,
    repeat('x', 200)
FROM generate_series(1, 100000) AS n;
```

Generate updates:

```sql
UPDATE l38_accounts
SET balance = balance + 1;
```

Inspect:

```sql
SELECT
    n_live_tup,
    n_dead_tup,
    n_tup_upd,
    n_tup_hot_upd
FROM pg_stat_user_tables
WHERE relname = 'l38_accounts';
```

Run:

```sql
VACUUM (VERBOSE, ANALYZE) l38_accounts;
```

Observe tuple statistics and physical relation size.

## **Lab 07 — PostgreSQL long-running snapshot**

Session A:

```sql
BEGIN ISOLATION LEVEL REPEATABLE READ;

SELECT COUNT(*)
FROM l38_accounts;
```

Session B:

```sql
UPDATE l38_accounts
SET balance = balance + 1;

VACUUM VERBOSE l38_accounts;
```

Session A retains its snapshot.

After observing cleanup behavior:

```sql
COMMIT;
```

Then repeat VACUUM in Session B.

Compare cleanup eligibility before and after releasing the old snapshot.

## **Lab 08 — PostgreSQL visibility map and index-only scans**

```sql
CREATE INDEX l38_balance_idx
ON l38_accounts(balance)
INCLUDE (account_id);
```

```sql
EXPLAIN (ANALYZE, BUFFERS)
SELECT account_id, balance
FROM l38_accounts
WHERE balance = 100001;
```

Run VACUUM and repeat.

Inspect `Heap Fetches` if an index-only scan is selected.

The optimizer is not guaranteed to choose an index-only scan for this particular distribution.

## **Lab 09 — PostgreSQL concurrent reindex**

```sql
REINDEX INDEX CONCURRENTLY
    l38_balance_idx;
```

From another session:

```sql
SELECT *
FROM pg_stat_progress_create_index;
```

Observe progress, lock waits, storage growth and concurrent query behavior.

## **Lab 10 — PostgreSQL freezing diagnostics**

```sql
SELECT
    relname,
    age(relfrozenxid)
FROM pg_class
WHERE relname = 'l38_accounts';
```

```sql
VACUUM (FREEZE, VERBOSE) l38_accounts;
```

Inspect age and visibility-related behavior.

This demonstrates freezing without attempting to approach actual wraparound danger.

## **Lab 11 — MySQL undo retention**

Create:

```sql
CREATE TABLE l38_accounts (
    account_id BIGINT PRIMARY KEY,
    balance BIGINT NOT NULL
) ENGINE=InnoDB;

INSERT INTO l38_accounts
VALUES (1, 100000), (2, 100000);
```

Session A:

```sql
SET TRANSACTION ISOLATION LEVEL REPEATABLE READ;

START TRANSACTION WITH CONSISTENT SNAPSHOT;

SELECT * FROM l38_accounts;
```

Session B repeatedly performs and commits bounded updates.

Monitor:

```sql
SHOW ENGINE INNODB STATUS\G
```

Release Session A's transaction and observe purge progress.

## **Lab 12 — MySQL persistent statistics**

```sql
ANALYZE TABLE l38_accounts;
```

Inspect:

```sql
SELECT *
FROM mysql.innodb_index_stats
WHERE table_name = 'l38_accounts';
```

Use a larger skewed dataset to compare estimates before and after statistics maintenance.

## **Lab 13 — MySQL online DDL and metadata locking**

Session A:

```sql
START TRANSACTION;

SELECT *
FROM l38_accounts;
```

Session B:

```sql
SET SESSION lock_wait_timeout = 5;

ALTER TABLE l38_accounts
ADD COLUMN risk_class SMALLINT NULL,
ALGORITHM=INSTANT;
```

Inspect metadata locks from another session.

Release Session A and repeat as appropriate.

Even a metadata-only change can require metadata-lock coordination.

## **Lab 14 — MySQL OPTIMIZE TABLE**

On a disposable file-per-table InnoDB table:

1. Populate a sufficiently large dataset.
2. Delete a substantial fraction of rows.
3. Allow eligible purge processing.
4. Measure physical allocation.
5. Run `OPTIMIZE TABLE`.
6. Measure allocation, duration, blocking and temporary storage.

Do not assume that every tablespace configuration returns reclaimed space to the operating system.

## **Lab 15 — BankDBRE maintenance admission**

```python
from maintenance import Sample, Job, Policy

sample = Sample(
    1, 30, 100, 10,
    100000, 100, 20, 50, 1000
)

job = Job(
    "index_rebuild",
    100, 20, 100, 1000, 10
)

print(Policy().evaluate(sample, job))
```

Expected:

```plaintext
()
```

Now increase baseline CPU:

```python
from dataclasses import replace

print(
    Policy().evaluate(
        replace(sample, cpu_pct=70),
        job
    )
)
```

Expected:

```plaintext
('CPU budget',)
```

The corresponding admission behavior was tested in the actual regression suite.

## **Lab 16 — Runtime safety violation**

```python
from maintenance import Controller

job = replace(job, resumable=True)

controller = Controller(Policy(), job)

controller.start(sample)

controller.observe(
    replace(sample, p99_ms=100),
    remaining=50
)

print(controller.state)
```

Expected:

```plaintext
PAUSE_REQUESTED
```

Then:

```python
controller.confirm_stop(True)

print(controller.state)
```

Expected:

```plaintext
PAUSED
```

In a real adapter, `True` must come from verified engine state rather than an unconditional assertion.

## **Lab 17 — Maintenance-to-replication integration**

```bash
python3 -m unittest \
  test_maintenance.MaintenanceTests.test_replica_health_gate \
  -v
```

This integration test passed during the actual 46-test execution.

## **Lab 18 — Regression benchmark design**

For each maintenance experiment, record three periods.

Required evidence:

| Measurement                    | Purpose                           |
| ------------------------------ | --------------------------------- |
| Baseline throughput            | Establish normal service behavior |
| Baseline latency               | Establish SLO reference           |
| Maintenance resource usage     | Quantify cost                     |
| During-maintenance latency     | Quantify disruption               |
| Post-maintenance query cost    | Quantify benefit                  |
| Replication recovery duration  | Quantify downstream impact        |
| Integrity and financial checks | Establish correctness             |

This methodology will become particularly important in Lesson 39.

# **15. Production readiness, runbooks and architecture decisions**

## **15.1 Maintenance decision matrix**

| Condition                                | Preferred investigation or action            |
| ---------------------------------------- | -------------------------------------------- |
| High fragmentation, low usage            | Usually defer until benefit is established   |
| Low page density, heavy scans            | Evaluate restructuring                       |
| Frequent random page splits              | Evaluate key design and fill factor          |
| Stale cardinality estimates              | Targeted statistics maintenance              |
| PostgreSQL dead tuples growing           | Inspect cleanup horizon and vacuum capacity  |
| PostgreSQL XID age approaching threshold | Escalate mandatory freezing work             |
| MySQL history list growing               | Inspect old read views and purge             |
| Replica backlog excessive                | Defer discretionary log-intensive work       |
| Integrity failure                        | Incident and recovery procedure              |
| Storage headroom insufficient            | Resolve capacity before rewrite              |
| DDL waiting for metadata lock            | Investigate blockers and apply bounded waits |

## **15.2 Production runbook — Discretionary maintenance**

1. **Identify necessity.** Collect physical, logical and workload evidence.
2. **Classify urgency.** Distinguish optimization from mandatory safety maintenance.
3. **Estimate resource demand.** Include CPU, I/O, log generation, temporary storage and duration.
4. **Verify recovery readiness.** Confirm appropriate backups and recovery options.
5. **Check replication.** Evaluate transport, durable and applied progress.
6. **Admit operation.** Require fresh telemetry and sufficient resource budgets.
7. **Monitor execution.** Compare actual resource use with forecasts.
8. **Pause or stop safely.** Verify the actual engine state.
9. **Validate outcome.** Check integrity, application latency and business correctness.
10. **Record evidence.** Update maintenance history and future estimates.

## **15.3 Production runbook — PostgreSQL cleanup emergency**

| Step | Action                                             |
| ---- | -------------------------------------------------- |
| 1    | Measure database and relation XID/MultiXact ages   |
| 2    | Estimate time to operational thresholds            |
| 3    | Identify long transactions and retention horizons  |
| 4    | Verify autovacuum progress and worker availability |
| 5    | Investigate storage and cleanup throughput         |
| 6    | Protect mandatory vacuum capacity                  |
| 7    | Coordinate workload reduction if required          |
| 8    | Verify freezing progress and age reduction         |
| 9    | Correct scheduling and capacity root causes        |

Do not disable anti-wraparound protection to improve short-term performance.

## **15.4 Production runbook — Maintenance-induced latency incident**

\#chatgpt-mermaid-\_r_3cv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3cv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3cv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3cv\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3cv\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3cv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3cv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3cv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3cv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3cv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3cv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3cv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3cv\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3cv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3cv\_ p{margin:0;}#chatgpt-mermaid-\_r_3cv\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3cv\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3cv\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3cv\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3cv\_ .label text,#chatgpt-mermaid-\_r_3cv\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3cv\_ .node rect,#chatgpt-mermaid-\_r_3cv\_ .node circle,#chatgpt-mermaid-\_r_3cv\_ .node ellipse,#chatgpt-mermaid-\_r_3cv\_ .node polygon,#chatgpt-mermaid-\_r_3cv\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3cv\_ .rough-node .label text,#chatgpt-mermaid-\_r_3cv\_ .node .label text,#chatgpt-mermaid-\_r_3cv\_ .image-shape .label,#chatgpt-mermaid-\_r_3cv\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3cv\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3cv\_ .rough-node .label,#chatgpt-mermaid-\_r_3cv\_ .node .label,#chatgpt-mermaid-\_r_3cv\_ .image-shape .label,#chatgpt-mermaid-\_r_3cv\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3cv\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3cv\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3cv\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3cv\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3cv\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3cv\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3cv\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3cv\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3cv\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3cv\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3cv\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3cv\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3cv\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3cv\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3cv\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3cv\_ .icon-shape,#chatgpt-mermaid-\_r_3cv\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3cv\_ .icon-shape p,#chatgpt-mermaid-\_r_3cv\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3cv\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3cv\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3cv\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3cv\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3cv\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3cv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3cv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3cv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3cv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3cv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3cv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3cv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3cv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3cv\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3cv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3cv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3cv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3cv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3cv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3cv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3cv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3cv\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3cv\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3cv\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3cv\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3cv\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3cv\_ .node rect,#chatgpt-mermaid-\_r_3cv\_ .node circle,#chatgpt-mermaid-\_r_3cv\_ .node ellipse,#chatgpt-mermaid-\_r_3cv\_ .node polygon,#chatgpt-mermaid-\_r_3cv\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3cv\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3cv\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3cv\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3cv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3cv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application latency exceedsSLOCorrelate active maintenanceMaintenance contributing?Continue general incidentdiagnosisSafe pause supported?Request pauseAssess cancellation androllback costVerify actual stateMonitor workload recoveryCheck replication andstorageValidate financial operationsRecord incident and revisepolicyNoYesYesNo

## **15.5 ADR-DBRE-009 — Workload-aware maintenance**

| Field          | Decision                                                                     |
| -------------- | ---------------------------------------------------------------------------- |
| Status         | Proposed                                                                     |
| Context        | Fixed schedules cannot guarantee resource availability                       |
| Decision       | Admit discretionary maintenance using fresh telemetry and resource forecasts |
| Safety gates   | CPU, I/O, latency, storage, replication and backup coordination              |
| Mandatory work | Separate urgency and escalation policy                                       |
| Benefit        | Reduced maintenance-induced disruption                                       |
| Trade-off      | Additional monitoring and scheduling complexity                              |

## **15.6 ADR-DBRE-010 — Engine-specific maintenance adapters**

| Field              | Decision                                                  |
| ------------------ | --------------------------------------------------------- |
| Status             | Proposed                                                  |
| Context            | Maintenance semantics differ across database engines      |
| Decision           | Normalize policy, not SQL commands                        |
| SQL Server adapter | Rebuild, reorganize, statistics, CHECKDB                  |
| PostgreSQL adapter | VACUUM, ANALYZE, REINDEX                                  |
| MySQL adapter      | ANALYZE, OPTIMIZE, supported online DDL                   |
| Requirement        | Discover operation capabilities before execution          |
| Safety             | Explicit locking, cancellation and verification semantics |

## **15.7 ADR-DBRE-011 — Maintenance lifecycle verification**

| Field      | Decision                                                     |
| ---------- | ------------------------------------------------------------ |
| Status     | Proposed                                                     |
| Context    | Command submission does not establish successful completion  |
| Decision   | Separate requested and verified execution states             |
| Audit      | Record admission, start, pause, stop and completion evidence |
| Resume     | Require renewed admission evaluation                         |
| Validation | Verify performance, integrity and replication                |
| Limitation | Requires persistent orchestration and trusted adapters       |

## **15.8 Production readiness checklist**

**Production maintenance readiness**

0/25 verified

**Maintenance policy**

Necessity-based maintenance decisions

Discretionary and mandatory work classified

Resource budgets calibrated

Maintenance debt deadlines defined

Fresh telemetry required

**Engine-specific controls**

SQL Server index density and usage monitored

SQL Server integrity checks scheduled

PostgreSQL XID and MultiXact age monitored

PostgreSQL vacuum capacity validated

MySQL undo history and purge monitored

**Operational safety**

Online operation capabilities verified

Lock wait budgets configured

Pause and cancellation procedures tested

Temporary storage reserved

Replication impact forecasted

**Recovery and assurance**

Backup coordination implemented

Verified recovery path available

Post-maintenance integrity validated

Financial reconciliation available

Query regression monitoring enabled

**Automation governance**

Distributed job ownership defined

Persistent audit trail implemented

Mandatory maintenance escalation tested

Forecast errors measured

Production runbooks approved

Operational readiness checklist, not a knowledge assessment.

# **16. Official references and engineering summary**

## **16.1 SQL Server references**

| Official reference                                                                                                                                                             | Subject                         |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------- |
| [Reorganize and rebuild indexes](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/reorganize-and-rebuild-indexes?utm_source=chatgpt.com)                     | Density and fragmentation       |
| [Specify fill factor](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/specify-fill-factor-for-an-index?utm_source=chatgpt.com)                              | Page space management           |
| [ALTER INDEX](https://learn.microsoft.com/en-us/sql/t-sql/statements/alter-index-transact-sql?utm_source=chatgpt.com)                                                          | Online and resumable operations |
| [Statistics](https://learn.microsoft.com/en-us/sql/relational-databases/statistics/statistics?utm_source=chatgpt.com)                                                          | Cardinality estimation          |
| [UPDATE STATISTICS](https://learn.microsoft.com/en-us/sql/t-sql/statements/update-statistics-transact-sql?utm_source=chatgpt.com)                                              | Statistics maintenance          |
| [DBCC CHECKDB](https://learn.microsoft.com/en-us/sql/t-sql/database-console-commands/dbcc-checkdb-transact-sql?utm_source=chatgpt.com)                                         | Database integrity              |
| [Transaction log architecture](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-log-architecture-and-management-guide?utm_source=chatgpt.com) | Log and VLF management          |
| [TempDB database](https://learn.microsoft.com/en-us/sql/relational-databases/databases/tempdb-database?utm_source=chatgpt.com)                                                 | Temporary storage               |

## **16.2 PostgreSQL references**

| Official reference                                                                                           | Subject                |
| ------------------------------------------------------------------------------------------------------------ | ---------------------- |
| [Routine vacuuming](https://www.postgresql.org/docs/18/routine-vacuuming.html?utm_source=chatgpt.com)        | Cleanup and freezing   |
| [VACUUM](https://www.postgresql.org/docs/18/sql-vacuum.html?utm_source=chatgpt.com)                          | Vacuum operations      |
| [Vacuum configuration](https://www.postgresql.org/docs/18/runtime-config-vacuum.html?utm_source=chatgpt.com) | Autovacuum tuning      |
| [Heap-only tuples](https://www.postgresql.org/docs/18/storage-hot.html?utm_source=chatgpt.com)               | HOT updates            |
| [Visibility map](https://www.postgresql.org/docs/18/storage-vm.html?utm_source=chatgpt.com)                  | Visibility metadata    |
| [Free space map](https://www.postgresql.org/docs/18/storage-fsm.html?utm_source=chatgpt.com)                 | Reusable space         |
| [REINDEX](https://www.postgresql.org/docs/18/sql-reindex.html?utm_source=chatgpt.com)                        | Index rebuilding       |
| [ANALYZE](https://www.postgresql.org/docs/18/sql-analyze.html?utm_source=chatgpt.com)                        | Statistics             |
| [Progress reporting](https://www.postgresql.org/docs/18/progress-reporting.html?utm_source=chatgpt.com)      | Maintenance monitoring |
| [PostgreSQL source](https://github.com/postgres/postgres?utm_source=chatgpt.com)                             | Engine implementation  |

## **16.3 MySQL references**

| Official reference                                                                                                           | Subject                    |
| ---------------------------------------------------------------------------------------------------------------------------- | -------------------------- |
| [InnoDB purge configuration](https://dev.mysql.com/doc/refman/8.4/en/innodb-purge-configuration.html?utm_source=chatgpt.com) | Purge capacity             |
| [InnoDB multiversioning](https://dev.mysql.com/doc/refman/8.4/en/innodb-multi-versioning.html?utm_source=chatgpt.com)        | Undo and read views        |
| [Change buffer](https://dev.mysql.com/doc/refman/8.4/en/innodb-change-buffer.html?utm_source=chatgpt.com)                    | Deferred index maintenance |
| [Persistent statistics](https://dev.mysql.com/doc/refman/8.4/en/innodb-persistent-stats.html?utm_source=chatgpt.com)         | Optimizer statistics       |
| [ANALYZE TABLE](https://dev.mysql.com/doc/refman/8.4/en/analyze-table.html?utm_source=chatgpt.com)                           | Statistics refresh         |
| [OPTIMIZE TABLE](https://dev.mysql.com/doc/refman/8.4/en/optimize-table.html?utm_source=chatgpt.com)                         | Table optimization         |
| [Online DDL](https://dev.mysql.com/doc/refman/8.4/en/innodb-online-ddl.html?utm_source=chatgpt.com)                          | Structural changes         |
| [Metadata locking](https://dev.mysql.com/doc/refman/8.4/en/metadata-locking.html?utm_source=chatgpt.com)                     | DDL coordination           |
| [MySQL source](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)                                                 | Engine implementation      |

## **16.4 Essential mathematical formulas**

| Concept                         | Formula                               |
| ------------------------------- | ------------------------------------- |
| Page density                    | \\(D=Occupied/Usable\\)               |
| Required page count             | \\(\lceil S/(PD)\rceil\\)             |
| Page amplification              | \\(1/D\\)                             |
| B-tree fan-out                  | \\(\lfloor(P-H)/(K+C+O)\rfloor\\)     |
| Maintenance write amplification | \\(PhysicalWrites/LiveBytes\\)        |
| Cleanup debt                    | \\(\max(0,D_0+(g-c)t)\\)              |
| Resource budget                 | \\(Capacity-Workload-Reserve\\)       |
| Replication backlog             | \\(\max(0,B_0+(g_p+g_m-r)t)\\)        |
| Replica catch-up                | \\(B/(r-g_p)\\)                       |
| Storage headroom                | \\(Free-Scratch-Logs-Growth\\)        |
| Simplified autovacuum threshold | \\(Base+ScaleFactor\times Rows\\)     |
| XID threshold forecast          | \\((H-A)/g\\)                         |
| Maintenance break-even          | \\(MaintenanceCost/BenefitRate\\)     |
| EWMA forecast                   | \\(\alpha x_t+(1-\alpha)\hat{x}\_t\\) |

## **16.5 Critical engineering conclusions**

| Concept              | What to retain                                      |
| -------------------- | --------------------------------------------------- |
| Fragmentation        | Logical page order is not page density              |
| Fill factor          | Free space can reduce future write costs            |
| Index rebuild        | Must be justified by measurable benefit             |
| Statistics           | Directly influence cardinality estimation           |
| Online operations    | Concurrent access does not mean lock-free           |
| Resumable operations | Require storage and lifecycle management            |
| Integrity checks     | Detect corruption, not all business inconsistencies |
| VACUUM               | Reclaims eligible obsolete tuple space              |
| Freezing             | Mandatory transaction-age protection                |
| InnoDB purge         | Removes eligible obsolete undo history              |
| Long transactions    | Can prevent cleanup regardless of worker count      |
| Maintenance budgets  | Protect production resource capacity                |
| Replication          | Maintenance can create downstream pressure          |
| Cancellation         | Requested and verified states must remain separate  |
| Automation           | Must combine policy, execution and validation       |

## **16.6 Verification and limitations**

| Area                                     | Verification status        |
| ---------------------------------------- | -------------------------- |
| Actual BankDBRE v0.5 archive available   | Confirmed                  |
| Eight inherited Python files extracted   | Completed                  |
| Maintenance module created               | Completed                  |
| New automated tests                      | 10 passed                  |
| Inherited regression tests               | 36 passed                  |
| Total actual execution                   | 46 passed in 0.100 seconds |
| ZIP integrity verification               | Passed                     |
| Live SQL Server laboratories             | Not executed               |
| Live PostgreSQL laboratories             | Not executed               |
| Live MySQL laboratories                  | Not executed               |
| Real maintenance throughput benchmark    | Not performed              |
| Version-specific source checkout         | Not performed              |
| Official documentation live revalidation | Not performed              |

The numerical workload examples, interactive calculators and performance charts are illustrative models. The Python regression results and archive verification are actual execution results.

I selected a conservative, deterministic maintenance admission model rather than implementing a networked production scheduler. Its default thresholds, single-volume storage accounting and backup exclusion policy are educational design decisions that require calibration or replacement before production use.

# **Learning progress**

Master curriculum coverage

# **38 / 104 lessons**

# **36.5%**

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

6/12

04 — Distributed Data Systems & Architecture

0/14

05 — Application & System Performance Engineering

0/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

Phase 03 is 50% covered · 66 lessons remaining. Coverage does not establish mastery or completion of every laboratory.

## **BankDBRE capstone progression**

| Version  | Lesson | Capability                 | Status              |
| -------- | ------ | -------------------------- | ------------------- |
| v0.1     | 33     | Reliability fundamentals   | Covered             |
| v0.2     | 34     | High availability          | 8 tests             |
| v0.3     | 35     | Backup and restore         | 16 tests            |
| v0.4     | 36     | Disaster recovery          | 26 tests            |
| v0.5     | 37     | Replication                | 36 tests            |
| **v0.6** | **38** | **Production maintenance** | **46 tests passed** |
| v0.7     | 39     | Capacity planning          | Next                |
| v0.8     | 40     | Observability              | Pending             |
| v0.9     | 41     | Incident response          | Pending             |
| v0.10    | 42     | Chaos engineering          | Pending             |
| v0.11    | 43     | Zero-downtime migration    | Pending             |
| v1.0     | 44     | Enterprise DBRE capstone   | Pending             |

015304560v0.2v0.3v0.4v0.5v0.6

# **Next lesson — Lesson 39**

## **Database Capacity Planning**

Lesson 39 will extend our maintenance resource budgets into a comprehensive database capacity engineering framework.

| Area        | Upcoming coverage                                                      |
| ----------- | ---------------------------------------------------------------------- |
| Mathematics | Little's Law, queueing theory, Amdahl's Law, Universal Scalability Law |
| CPU         | Saturation, scheduling, throughput ceilings                            |
| Memory      | Working sets, buffer pools, cache efficiency                           |
| Storage     | IOPS, throughput, latency, growth and retention                        |
| Connections | Pool sizing and concurrency limits                                     |
| Replication | Transport and replay capacity                                          |
| Forecasting | Trends, seasonality, uncertainty and exhaustion prediction             |
| Cloud       | Azure database service limits and scaling economics                    |
| Capstone    | BankDBRE v0.6 → v0.7                                                   |

### **Reusable lesson prompt**

Start Lesson 39 — Database Capacity Planning. Continue Phase 03 Database Reliability Engineering with SQL Server, PostgreSQL and MySQL InnoDB database capacity engineering, workload characterization, arrival rates, throughput, concurrency, latency distributions, service demand, utilization, saturation, Little's Law, M/M/1 and M/G/1 queueing models, Amdahl's Law, Universal Scalability Law, CPU capacity, scheduler pressure, NUMA, memory working sets, buffer pool sizing, cache hit ratios, memory grants, temporary storage, IOPS, throughput, storage latency, bandwidth-delay product, transaction log capacity, WAL and undo retention, connection pool sizing, maximum concurrency, replication transport and apply capacity, backup and restore capacity, maintenance resource budgets, database growth forecasting, linear regression, exponential smoothing, seasonality, percentile forecasting, prediction intervals, time-to-exhaustion, capacity headroom, N+1 and regional failover capacity, load testing, stress testing, saturation curves, benchmark methodology, vertical versus horizontal scaling, partitioning, read scaling, Azure SQL Database, Azure SQL Managed Instance, Azure PostgreSQL and MySQL service capacity limits, cloud scaling economics, enterprise banking workload modeling, peak settlement and end-of-day processing, capacity dashboards, production runbooks, source-code investigation, controlled laboratories, architecture decision records and BankDBRE v0.6 to v0.7 implementation based on the actual previous package. Follow our established 16-section learning standard. Distinguish actual measurements from illustrative examples and execute available implementation tests. No knowledge assessment.

&#x20;Copy promptStart Lesson 39&#x20;
