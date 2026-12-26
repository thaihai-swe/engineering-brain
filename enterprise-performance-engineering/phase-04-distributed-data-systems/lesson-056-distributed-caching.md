# **Lesson 56 — Distributed Caching Architecture**

**Phase 04 — Distributed Data Systems & Architecture**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Learning dimension       | Scope                                                            |
| ------------------------ | ---------------------------------------------------------------- |
| Lesson                   | 56 of 104                                                        |
| Phase                    | 12 of 14 lessons                                                 |
| Previous lesson          | Change Data Capture Engineering                                  |
| Implementation           | BankDDS v0.11 → v0.12                                            |
| Primary technologies     | Redis, Valkey, SQL Server, PostgreSQL, MySQL, C#, Python         |
| Cloud platform           | Azure Managed Redis                                              |
| Application architecture | ASP.NET Core, HybridCache, distributed microservices             |
| Banking focus            | Cache consistency, financial correctness, operational resilience |
| Learning standard        | 16 sections, no knowledge assessment                             |

The central engineering principle of this lesson is:

**A cache is an optimization of data access, not an independent source of financial truth.**

We will build upon the buffer pool engineering in Lesson 24, replication in Lesson 37, distributed consistency in Lesson 46, partitioning in Lesson 50, event sourcing in Lesson 54 and CDC in Lesson 55.

## **1. Fundamental theory of caching**

### **1.1 What is a cache?**

A cache stores a reusable representation of data or computation results in a location that is generally faster or cheaper to access than the original source.

\#chatgpt-mermaid-\_r_ai3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ai3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ai3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ai3\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ai3\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ai3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ai3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ai3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ai3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ai3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ai3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ai3\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ai3\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ai3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ai3\_ p{margin:0;}#chatgpt-mermaid-\_r_ai3\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ai3\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ai3\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ai3\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ai3\_ .label text,#chatgpt-mermaid-\_r_ai3\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ai3\_ .node rect,#chatgpt-mermaid-\_r_ai3\_ .node circle,#chatgpt-mermaid-\_r_ai3\_ .node ellipse,#chatgpt-mermaid-\_r_ai3\_ .node polygon,#chatgpt-mermaid-\_r_ai3\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ai3\_ .rough-node .label text,#chatgpt-mermaid-\_r_ai3\_ .node .label text,#chatgpt-mermaid-\_r_ai3\_ .image-shape .label,#chatgpt-mermaid-\_r_ai3\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ai3\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ai3\_ .rough-node .label,#chatgpt-mermaid-\_r_ai3\_ .node .label,#chatgpt-mermaid-\_r_ai3\_ .image-shape .label,#chatgpt-mermaid-\_r_ai3\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ai3\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ai3\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ai3\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ai3\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ai3\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ai3\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ai3\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ai3\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ai3\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_ai3\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ai3\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ai3\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ai3\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ai3\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ai3\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ai3\_ .icon-shape,#chatgpt-mermaid-\_r_ai3\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ai3\_ .icon-shape p,#chatgpt-mermaid-\_r_ai3\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_ai3\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ai3\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ai3\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ai3\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ai3\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ai3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ai3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ai3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ai3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ai3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ai3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ai3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ai3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ai3\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ai3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ai3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ai3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ai3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ai3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ai3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ai3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ai3\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ai3\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ai3\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ai3\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ai3\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ai3\_ .node rect,#chatgpt-mermaid-\_r_ai3\_ .node circle,#chatgpt-mermaid-\_r_ai3\_ .node ellipse,#chatgpt-mermaid-\_r_ai3\_ .node polygon,#chatgpt-mermaid-\_r_ai3\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ai3\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ai3\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ai3\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ai3\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ai3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ApplicationCache lookupReturn cached valueAuthoritative databasePopulate cacheHitMiss

Caching trades additional storage, consistency complexity and operational overhead for reduced latency and backend workload.

A cache may contain database records, serialized objects, query results, authentication metadata, computed aggregates, HTTP responses or application configuration.

### **1.2 The memory and caching hierarchy**

Upper layers: generally lower latencyLower layers: generally greater capacity

| Layer                             | Illustrative access latency |
| --------------------------------- | --------------------------- |
| CPU L1 cache                      | 1 ns                        |
| CPU L3 cache                      | 10–40 ns                    |
| Main memory                       | 60–150 ns                   |
| In-process application cache      | 0.1–10 µs                   |
| Distributed Redis cache           | 0.2–2 ms                    |
| Indexed relational database query | 1–20 ms                     |
| Complex analytical query          | 100 ms to minutes           |

These are illustrative orders of magnitude, not measured service guarantees. Serialization, contention, network distance and workload characteristics can substantially change the results.

### **1.3 Temporal and spatial locality**

**Temporal locality** means recently accessed data is likely to be accessed again.

Examples include customer profiles, frequently accessed account summaries and payment status polling.

**Spatial locality** means data related to recently accessed data is likely to be accessed soon.

Examples include adjacent database pages, transactions belonging to the same customer and products within the same category.

CPU caches and database buffer pools exploit both forms. Application-level distributed caches predominantly exploit temporal locality and semantic relationships.

### **1.4 Working sets**

The working set is the collection of data actively accessed during a specified time window.

\\[ W(t,\Delta)=\\{k\mid k\text{ accessed during }(t-\Delta,t]\\} \\]

A database containing 100 million customer records may have only 500,000 actively accessed records during a typical hour.

Caching the active working set can be substantially more economical than caching the entire database.

### **1.5 Cache terminology**

| Term             | Meaning                                                        |
| ---------------- | -------------------------------------------------------------- |
| Hit              | Requested entry is available and eligible for use              |
| Miss             | Requested entry is absent or unusable                          |
| Admission        | Decision to insert an entry                                    |
| Eviction         | Removal due to capacity or policy                              |
| Expiration       | Removal or rejection after a time boundary                     |
| Invalidation     | Making an entry unusable following a change                    |
| Refresh          | Replacing an entry with a newer representation                 |
| Negative caching | Caching the absence of a record                                |
| Tombstone        | Metadata representing deletion or a minimum acceptable version |
| Cache warming    | Populating frequently needed entries before demand             |
| Cache coherence  | Coordination of cached copies and authoritative changes        |

Expiration, eviction and invalidation are different operations. An entry can be invalidated long before its TTL expires.

### **1.6 Caching versus related architectures**

| Architecture                  | Primary purpose                        | Authoritative?                  |
| ----------------------------- | -------------------------------------- | ------------------------------- |
| Application cache             | Reduce access cost                     | Normally no                     |
| Database buffer pool          | Accelerate storage-engine access       | Part of authoritative engine    |
| Database replica              | Availability and read scaling          | Depends on replication contract |
| Materialized view             | Persist computed query results         | Derived                         |
| CQRS read model               | Query-oriented business representation | Usually derived                 |
| Event store                   | Persist authoritative domain events    | Potentially yes                 |
| Persistent key-value database | Store application state                | Potentially yes                 |
| CDC target                    | Replicate committed changes            | Usually derived                 |

Redis can be deployed as a primary data store, but that is a different architectural decision from using Redis as a disposable cache.

### **1.7 Cache consistency contracts**

| Contract             | Description                                                                     |
| -------------------- | ------------------------------------------------------------------------------- |
| Best effort          | Cached data may be stale                                                        |
| Eventual convergence | Cached state eventually reflects authoritative changes under stated assumptions |
| Bounded staleness    | Data age or version lag is constrained by an enforced bound                     |
| Read-your-writes     | A session can observe its own completed writes                                  |
| Monotonic reads      | A session does not move backward in observed versions                           |
| Linearizability      | Reads and writes behave consistently with real-time operation ordering          |

A TTL does not independently establish bounded source staleness. A stale replica can repeatedly populate the cache with old data and reset the TTL.

Likewise, CDC-driven invalidation does not independently establish linearizability because a committed source mutation may not yet have reached the invalidation consumer.

## **2. Mathematical foundations of distributed caching**

### **2.1 Cache hit ratio**

Let \\(H\\) be cache hits and \\(M\\) be cache misses.

\\[ h=\frac{H}{H+M} \\]

The miss ratio is:

\\[ m=1-h \\]

For 9.5 million hits and 500,000 misses, the hit ratio is 95%.

However, hit ratio alone is not sufficient to determine cache effectiveness. A cache might achieve a high hit ratio by storing inexpensive records while expensive database queries continue missing.

### **2.2 Average access time**

For sequential cache lookup followed by database fallback:

\\[ E[L]=L_c+(1-h)L_d \\]

Where:

- \\(L_c\\): cache lookup latency.
- \\(L_d\\): additional database access latency.
- \\(h\\): cache hit ratio.

Assume cache lookup takes 0.5 ms and database access takes 12 ms.

### **Interactive cache effectiveness model**

Cache hit ratio

**95%**

0%

50%

100%

Incoming requests per second

**50,000**

Average access latency

# **1.10 ms**

Database requests/s

# **2,500**

Database load reduction

# **95%**

Cache hits/s

# **47,500**

Cache-served trafficDatabase fallback traffic

Illustrative model excluding cache fills, retries, writes and queueing.

### **2.3 Multilevel caching**

For L1 and L2 caches:

\\[ E[L]=L_1+(1-h_1) [L_2+(1-h_2)L_d] \\]

Assume:

| Parameter                | Value    |
| ------------------------ | -------- |
| L1 latency               | 0.005 ms |
| L1 hit ratio             | 80%      |
| L2 latency               | 0.5 ms   |
| Conditional L2 hit ratio | 90%      |
| Database latency         | 12 ms    |

\\[ E[L]=0.005+0.2(0.5+0.1\times12) =0.345ms \\]

The combined hit ratio is:

\\[ h\_{combined}=1-(1-h_1)(1-h_2)=98\\% \\]

Only 2% of requests reach the database under these assumptions.

### **2.4 Byte hit ratio**

Object hit ratio treats every object equally. Byte hit ratio measures how much data is served from cache.

\\[ h\_{bytes}= \frac{\sum BytesServedFromCache} {\sum BytesRequested} \\]

A CDN or large-object cache may prioritize byte hit ratio, while a database-result cache may prioritize avoided computation cost.

### **2.5 Cost-weighted hit ratio**

A more useful database optimization metric is:

\\[ h\_{cost}= \frac{\sum\_{i\in hits}C_i} {\sum\_{i\in requests}C_i} \\]

Where \\(C_i\\) represents the estimated backend cost of request \\(i\\).

Avoiding one 500 ms analytical query can be more valuable than avoiding hundreds of inexpensive indexed lookups.

### **2.6 Cache capacity estimation**

\\[ Memory=N(S_k+S_v+S_m)F \\]

Where:

- \\(N\\): cached entry count.
- \\(S_k\\): average key size.
- \\(S_v\\): average serialized value size.
- \\(S_m\\): metadata overhead.
- \\(F\\): fragmentation and safety factor.

For five million entries:

| Component | Bytes per entry |
| --------- | --------------- |
| Key       | 64              |
| Value     | 512             |
| Metadata  | 128             |
| Total     | 704             |

With a 1.3 safety factor:

\\[ 5,000,000\times704\times1.3 =4.576GB \\]

With two complete copies, approximately 9.152 GB is required before additional replication buffers, process overhead and persistence-related memory requirements.

### **2.7 Zipf distributions**

Real-world workloads rarely access all keys uniformly.

A Zipf distribution models popularity as:

\\[ P(k)=\frac{k^{-s}}{\sum\_{i=1}^{N}i^{-s}} \\]

Larger values of \\(s\\) indicate greater popularity concentration.

Illustrative relative popularity proportional to 1/k, normalized to the most popular key.

Popularity concentration makes caching highly effective but can also overload the cache node owning the most popular key.

### **2.8 Hot-key throughput ceiling**

If a single key receives fraction \\(f\\) of all requests and its owner can process \\(\mu\\) requests/s:

\\[ \lambda\_{max}\leq\frac{\mu}{f} \\]

For a node capable of 100,000 requests/s and one key receiving 40% of traffic:

\\[ \lambda\_{max}\leq250,000 \\]

Adding more unrelated shards does not necessarily improve this ceiling.

### **2.9 TTL and probability of stale data**

Assume source changes follow a Poisson process with rate \\(\lambda_w\\).

The probability that at least one change occurs within age \\(t\\) is:

\\[ P(Change)=1-e^{-\lambda_wt} \\]

For one source update per minute:

| Cache age   | Probability of at least one source change |
| ----------- | ----------------------------------------- |
| 5 seconds   | 8.0%                                      |
| 15 seconds  | 22.1%                                     |
| 30 seconds  | 39.3%                                     |
| 60 seconds  | 63.2%                                     |
| 300 seconds | 99.3%                                     |

This models the probability of a source mutation, not necessarily a different final value.

If cache entry ages are uniformly distributed between zero and TTL \\(T\\), the average probability becomes:

\\[ P\_{avg}=1-\frac{1-e^{-\lambda_wT}}{\lambda_wT} \\]

This illustrates why long TTLs are inappropriate for frequently changing financial state unless stronger invalidation and read contracts exist.

### **2.10 Stampede amplification**

If a hot key receives \\(\lambda_k\\) requests/s and backend loading takes \\(L\\) seconds:

\\[ ConcurrentLoads\approx\lambda_kL \\]

At 20,000 requests/s and 100 ms backend latency:

\\[ 20,000\times0.1=2,000 \\]

A single expired key can generate approximately 2,000 overlapping backend loads before the first load finishes.

Single-flight loading attempts to reduce these overlapping loads to one per coordination domain.

### **2.11 Cache outage amplification**

For a cache with hit ratio \\(h\\), the ratio of complete-outage backend traffic to normal backend traffic is approximately:

\\[ A=\frac{1}{1-h} \\]

0×30×60×90×120×80%90%95%98%99%

A 99% hit ratio can make the authoritative database dependent on the cache for normal operational capacity.

### **2.12 Cache warm-up**

If 10 million entries need to be loaded and safe backend loading capacity is 5,000 entries/s:

\\[ T\_{warmup}\geq\frac{10,000,000}{5000} =2000s \\]

Approximately 33 minutes and 20 seconds.

Demand-driven warm-up, popularity-aware preloading and controlled rate limits can reduce the time required to restore useful hit ratios.

## **3. Caching patterns and internal architecture**

### **3.1 Cache-aside**

The application explicitly controls cache reads and fills.

DatabaseCacheApplicationDatabaseCacheApplication#chatgpt-mermaid-\_r_ala\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ala\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ala\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ala\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ala\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ala\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ala\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ala\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ala\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ala\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ala\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ala\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ala\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ala\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ala\_ p{margin:0;}#chatgpt-mermaid-\_r_ala\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_ala\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ala\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ala\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ala\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ala\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_ala\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ala\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ala\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ala\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ala\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ala\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ala\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ala\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_ala\_ .labelText,#chatgpt-mermaid-\_r_ala\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ala\_ .loopText,#chatgpt-mermaid-\_r_ala\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ala\_ .sectionTitle,#chatgpt-mermaid-\_r_ala\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ala\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_ala\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ala\_ .noteText,#chatgpt-mermaid-\_r_ala\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_ala\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_ala\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_ala\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_ala\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_ala\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_ala\_ .actor-man circle,#chatgpt-mermaid-\_r_ala\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_ala\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ala\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ala\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ala\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ala\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ala\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ala\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ala\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ala\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ala\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ala\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ala\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ala\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ala\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ala\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ala\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ala\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ala\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ala\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}GET customer:1001MissRead customerCustomer and versionConditional cache fillReturn customer

Cache-aside is common because the database remains authoritative and the application controls caching policy.

Its principal difficulty is coordinating concurrent source writes and cache fills.

### **3.2 Read-through caching**

The cache abstraction invokes a loader automatically on a miss.

\#chatgpt-mermaid-\_r_alh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_alh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_alh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_alh\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_alh\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_alh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_alh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_alh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_alh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_alh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_alh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_alh\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_alh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_alh\_ p{margin:0;}#chatgpt-mermaid-\_r_alh\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alh\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alh\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alh\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_alh\_ .label text,#chatgpt-mermaid-\_r_alh\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alh\_ .node rect,#chatgpt-mermaid-\_r_alh\_ .node circle,#chatgpt-mermaid-\_r_alh\_ .node ellipse,#chatgpt-mermaid-\_r_alh\_ .node polygon,#chatgpt-mermaid-\_r_alh\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_alh\_ .rough-node .label text,#chatgpt-mermaid-\_r_alh\_ .node .label text,#chatgpt-mermaid-\_r_alh\_ .image-shape .label,#chatgpt-mermaid-\_r_alh\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_alh\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_alh\_ .rough-node .label,#chatgpt-mermaid-\_r_alh\_ .node .label,#chatgpt-mermaid-\_r_alh\_ .image-shape .label,#chatgpt-mermaid-\_r_alh\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_alh\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_alh\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_alh\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_alh\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_alh\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_alh\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_alh\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_alh\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_alh\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_alh\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_alh\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alh\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alh\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_alh\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alh\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_alh\_ .icon-shape,#chatgpt-mermaid-\_r_alh\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_alh\_ .icon-shape p,#chatgpt-mermaid-\_r_alh\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_alh\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_alh\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_alh\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_alh\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_alh\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_alh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_alh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_alh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_alh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_alh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_alh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_alh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_alh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_alh\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_alh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_alh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_alh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_alh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_alh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_alh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_alh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_alh\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_alh\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_alh\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_alh\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_alh\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_alh\_ .node rect,#chatgpt-mermaid-\_r_alh\_ .node circle,#chatgpt-mermaid-\_r_alh\_ .node ellipse,#chatgpt-mermaid-\_r_alh\_ .node polygon,#chatgpt-mermaid-\_r_alh\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_alh\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_alh\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_alh\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_alh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_alh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ApplicationCache abstractionEntry availableReturnLoaderDatabaseYesNo

Read-through can centralize loading, admission and request coalescing.

It does not inherently solve stale-fill races.

### **3.3 Write-through caching**

A write-through abstraction synchronously updates persistent storage and the cache according to a defined protocol.

\#chatgpt-mermaid-\_r_alo\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_alo\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_alo\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_alo\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_alo\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alo\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_alo\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_alo\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_alo\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_alo\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_alo\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_alo\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_alo\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_alo\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_alo\_ p{margin:0;}#chatgpt-mermaid-\_r_alo\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alo\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alo\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alo\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_alo\_ .label text,#chatgpt-mermaid-\_r_alo\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alo\_ .node rect,#chatgpt-mermaid-\_r_alo\_ .node circle,#chatgpt-mermaid-\_r_alo\_ .node ellipse,#chatgpt-mermaid-\_r_alo\_ .node polygon,#chatgpt-mermaid-\_r_alo\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_alo\_ .rough-node .label text,#chatgpt-mermaid-\_r_alo\_ .node .label text,#chatgpt-mermaid-\_r_alo\_ .image-shape .label,#chatgpt-mermaid-\_r_alo\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_alo\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_alo\_ .rough-node .label,#chatgpt-mermaid-\_r_alo\_ .node .label,#chatgpt-mermaid-\_r_alo\_ .image-shape .label,#chatgpt-mermaid-\_r_alo\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_alo\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_alo\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_alo\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_alo\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_alo\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_alo\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_alo\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_alo\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_alo\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_alo\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_alo\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alo\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alo\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_alo\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alo\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_alo\_ .icon-shape,#chatgpt-mermaid-\_r_alo\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_alo\_ .icon-shape p,#chatgpt-mermaid-\_r_alo\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_alo\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_alo\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_alo\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_alo\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_alo\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_alo\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_alo\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_alo\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_alo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_alo\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_alo\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_alo\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_alo\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_alo\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_alo\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_alo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_alo\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_alo\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_alo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_alo\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_alo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_alo\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_alo\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_alo\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_alo\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_alo\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_alo\_ .node rect,#chatgpt-mermaid-\_r_alo\_ .node circle,#chatgpt-mermaid-\_r_alo\_ .node ellipse,#chatgpt-mermaid-\_r_alo\_ .node polygon,#chatgpt-mermaid-\_r_alo\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_alo\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_alo\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_alo\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_alo\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_alo\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Write requestWrite-through serviceDatabase commitCache updateResponse

If the database commits but the cache update fails, the application must distinguish successful authoritative persistence from failed cache maintenance.

Two sequential successful operations do not constitute a distributed atomic transaction.

### **3.4 Write-behind caching**

The cache accepts a write and asynchronously persists it.

\#chatgpt-mermaid-\_r_alv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_alv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_alv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_alv\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_alv\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_alv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_alv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_alv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_alv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_alv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_alv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_alv\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_alv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_alv\_ p{margin:0;}#chatgpt-mermaid-\_r_alv\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alv\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alv\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alv\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_alv\_ .label text,#chatgpt-mermaid-\_r_alv\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alv\_ .node rect,#chatgpt-mermaid-\_r_alv\_ .node circle,#chatgpt-mermaid-\_r_alv\_ .node ellipse,#chatgpt-mermaid-\_r_alv\_ .node polygon,#chatgpt-mermaid-\_r_alv\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_alv\_ .rough-node .label text,#chatgpt-mermaid-\_r_alv\_ .node .label text,#chatgpt-mermaid-\_r_alv\_ .image-shape .label,#chatgpt-mermaid-\_r_alv\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_alv\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_alv\_ .rough-node .label,#chatgpt-mermaid-\_r_alv\_ .node .label,#chatgpt-mermaid-\_r_alv\_ .image-shape .label,#chatgpt-mermaid-\_r_alv\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_alv\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_alv\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_alv\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_alv\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_alv\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_alv\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_alv\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_alv\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_alv\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_alv\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_alv\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alv\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alv\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_alv\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_alv\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_alv\_ .icon-shape,#chatgpt-mermaid-\_r_alv\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_alv\_ .icon-shape p,#chatgpt-mermaid-\_r_alv\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_alv\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_alv\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_alv\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_alv\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_alv\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_alv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_alv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_alv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_alv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_alv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_alv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_alv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_alv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_alv\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_alv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_alv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_alv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_alv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_alv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_alv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_alv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_alv\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_alv\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_alv\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_alv\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_alv\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_alv\_ .node rect,#chatgpt-mermaid-\_r_alv\_ .node circle,#chatgpt-mermaid-\_r_alv\_ .node ellipse,#chatgpt-mermaid-\_r_alv\_ .node polygon,#chatgpt-mermaid-\_r_alv\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_alv\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_alv\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_alv\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_alv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_alv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ApplicationCache or write bufferResponseAsynchronous persistenceDatabase

Write-behind can reduce synchronous write latency and consolidate repeated writes.

However, acknowledging a financial posting before authoritative durability creates unacceptable risks unless the write buffer itself satisfies the required durable transaction contract.

### **3.5 Write-around**

Writes bypass the cache and update the authoritative database.

The corresponding cache entry is invalidated or allowed to expire according to policy.

This avoids filling the cache with records that may never be read.

### **3.6 Refresh-ahead**

Frequently accessed entries are refreshed before expiration.

\#chatgpt-mermaid-\_r_am6\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_am6\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_am6\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_am6\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_am6\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_am6\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_am6\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_am6\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_am6\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_am6\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_am6\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_am6\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_am6\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_am6\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_am6\_ p{margin:0;}#chatgpt-mermaid-\_r_am6\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_am6\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_am6\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_am6\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_am6\_ .label text,#chatgpt-mermaid-\_r_am6\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_am6\_ .node rect,#chatgpt-mermaid-\_r_am6\_ .node circle,#chatgpt-mermaid-\_r_am6\_ .node ellipse,#chatgpt-mermaid-\_r_am6\_ .node polygon,#chatgpt-mermaid-\_r_am6\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_am6\_ .rough-node .label text,#chatgpt-mermaid-\_r_am6\_ .node .label text,#chatgpt-mermaid-\_r_am6\_ .image-shape .label,#chatgpt-mermaid-\_r_am6\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_am6\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_am6\_ .rough-node .label,#chatgpt-mermaid-\_r_am6\_ .node .label,#chatgpt-mermaid-\_r_am6\_ .image-shape .label,#chatgpt-mermaid-\_r_am6\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_am6\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_am6\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_am6\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_am6\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_am6\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_am6\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_am6\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_am6\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_am6\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_am6\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_am6\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_am6\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_am6\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_am6\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_am6\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_am6\_ .icon-shape,#chatgpt-mermaid-\_r_am6\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_am6\_ .icon-shape p,#chatgpt-mermaid-\_r_am6\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_am6\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_am6\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_am6\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_am6\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_am6\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_am6\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_am6\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_am6\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_am6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_am6\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_am6\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_am6\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_am6\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_am6\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_am6\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_am6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_am6\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_am6\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_am6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_am6\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_am6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_am6\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_am6\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_am6\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_am6\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_am6\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_am6\_ .node rect,#chatgpt-mermaid-\_r_am6\_ .node circle,#chatgpt-mermaid-\_r_am6\_ .node ellipse,#chatgpt-mermaid-\_r_am6\_ .node polygon,#chatgpt-mermaid-\_r_am6\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_am6\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_am6\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_am6\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_am6\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_am6\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Read cached entryNear expirationReturn entryReturn eligible entrySchedule background refreshRead authoritative sourceConditional versionedreplacementNoYesYes

Refresh-ahead can reduce latency spikes but increases background workload.

### **3.7 Pattern comparison**

| Pattern                 | Read latency | Write complexity | Main risk                 |
| ----------------------- | ------------ | ---------------- | ------------------------- |
| Cache-aside             | Low on hits  | Moderate         | Stale fills               |
| Read-through            | Low on hits  | Moderate         | Loader bottlenecks        |
| Write-through           | Low on hits  | High             | Partial dual writes       |
| Write-behind            | Low          | Very high        | Lost acknowledged writes  |
| Write-around            | Variable     | Low–moderate     | Cold reads after writes   |
| Refresh-ahead           | Predictable  | Moderate         | Excessive refresh traffic |
| CDC-driven invalidation | Low          | Asynchronous     | Invalidation lag          |

For banking systems, cache-aside combined with durable CDC or transactional-outbox invalidation is often a suitable starting architecture for derived read workloads.

### **3.8 L1/L2 hybrid caching**

\#chatgpt-mermaid-\_r_amd\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_amd\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_amd\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_amd\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_amd\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amd\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_amd\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_amd\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_amd\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_amd\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_amd\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_amd\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_amd\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_amd\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_amd\_ p{margin:0;}#chatgpt-mermaid-\_r_amd\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amd\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amd\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amd\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_amd\_ .label text,#chatgpt-mermaid-\_r_amd\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amd\_ .node rect,#chatgpt-mermaid-\_r_amd\_ .node circle,#chatgpt-mermaid-\_r_amd\_ .node ellipse,#chatgpt-mermaid-\_r_amd\_ .node polygon,#chatgpt-mermaid-\_r_amd\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_amd\_ .rough-node .label text,#chatgpt-mermaid-\_r_amd\_ .node .label text,#chatgpt-mermaid-\_r_amd\_ .image-shape .label,#chatgpt-mermaid-\_r_amd\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_amd\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_amd\_ .rough-node .label,#chatgpt-mermaid-\_r_amd\_ .node .label,#chatgpt-mermaid-\_r_amd\_ .image-shape .label,#chatgpt-mermaid-\_r_amd\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_amd\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_amd\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_amd\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_amd\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_amd\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_amd\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_amd\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_amd\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_amd\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_amd\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_amd\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amd\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amd\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_amd\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amd\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_amd\_ .icon-shape,#chatgpt-mermaid-\_r_amd\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_amd\_ .icon-shape p,#chatgpt-mermaid-\_r_amd\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_amd\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_amd\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_amd\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_amd\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_amd\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_amd\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_amd\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_amd\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_amd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_amd\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_amd\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_amd\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_amd\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_amd\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_amd\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_amd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_amd\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_amd\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_amd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_amd\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_amd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_amd\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_amd\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_amd\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_amd\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_amd\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_amd\_ .node rect,#chatgpt-mermaid-\_r_amd\_ .node circle,#chatgpt-mermaid-\_r_amd\_ .node ellipse,#chatgpt-mermaid-\_r_amd\_ .node polygon,#chatgpt-mermaid-\_r_amd\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_amd\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_amd\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_amd\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_amd\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_amd\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application instance AL1 memory cache AApplication instance BL1 memory cache BShared L2 distributed cacheAuthoritative databaseCDC or outboxInvalidation consumer

L1 reduces network calls. L2 shares cached data across application instances.

The difficult part is invalidating all relevant L1 copies. Updating L2 alone does not invalidate process-local data.

### **3.9 Expiration policies**

| Policy              | Behavior                                    |
| ------------------- | ------------------------------------------- |
| Absolute expiration | Expires at a fixed time after insertion     |
| Sliding expiration  | Access extends the expiration window        |
| Combined expiration | Sliding expiration with an absolute maximum |
| Per-entry TTL       | Different freshness policies by data class  |
| Negative TTL        | Shorter lifetime for cached absence         |
| Refresh-ahead       | Refresh before expiration                   |

Sliding expiration without an absolute maximum can retain a frequently accessed stale entry indefinitely.

## **4. Cache admission, eviction and memory engineering**

### **4.1 Admission versus eviction**

Admission determines whether a new entry deserves cache capacity.

Eviction determines which existing entry must be removed when capacity is exhausted.

A cache that admits every scanned record may evict its entire useful working set during a one-time reporting query.

### **4.2 FIFO**

First-In, First-Out evicts the oldest inserted entry regardless of access frequency.

It is simple but does not exploit temporal locality effectively.

### **4.3 LRU**

Least Recently Used evicts the entry that has not been accessed for the longest time.

A conventional implementation combines a hash table with a doubly linked list.

\#chatgpt-mermaid-\_r_amk\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_amk\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_amk\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_amk\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_amk\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amk\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_amk\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_amk\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_amk\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_amk\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_amk\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_amk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_amk\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_amk\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_amk\_ p{margin:0;}#chatgpt-mermaid-\_r_amk\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amk\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amk\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amk\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_amk\_ .label text,#chatgpt-mermaid-\_r_amk\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amk\_ .node rect,#chatgpt-mermaid-\_r_amk\_ .node circle,#chatgpt-mermaid-\_r_amk\_ .node ellipse,#chatgpt-mermaid-\_r_amk\_ .node polygon,#chatgpt-mermaid-\_r_amk\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_amk\_ .rough-node .label text,#chatgpt-mermaid-\_r_amk\_ .node .label text,#chatgpt-mermaid-\_r_amk\_ .image-shape .label,#chatgpt-mermaid-\_r_amk\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_amk\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_amk\_ .rough-node .label,#chatgpt-mermaid-\_r_amk\_ .node .label,#chatgpt-mermaid-\_r_amk\_ .image-shape .label,#chatgpt-mermaid-\_r_amk\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_amk\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_amk\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_amk\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_amk\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_amk\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_amk\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_amk\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_amk\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_amk\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_amk\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_amk\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amk\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amk\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_amk\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amk\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_amk\_ .icon-shape,#chatgpt-mermaid-\_r_amk\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_amk\_ .icon-shape p,#chatgpt-mermaid-\_r_amk\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_amk\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_amk\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_amk\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_amk\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_amk\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_amk\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_amk\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_amk\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_amk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_amk\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_amk\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_amk\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_amk\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_amk\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_amk\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_amk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_amk\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_amk\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_amk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_amk\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_amk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_amk\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_amk\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_amk\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_amk\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_amk\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_amk\_ .node rect,#chatgpt-mermaid-\_r_amk\_ .node circle,#chatgpt-mermaid-\_r_amk\_ .node ellipse,#chatgpt-mermaid-\_r_amk\_ .node polygon,#chatgpt-mermaid-\_r_amk\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_amk\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_amk\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_amk\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_amk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_amk\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Hash tableKey CKey AKey BMRULRU eviction end

Expected lookup, promotion and eviction costs are \\(O(1)\\) with suitable hash-table and linked-list implementations.

### **4.4 Interactive LRU simulation**

### **LRU cache — capacity 3**

ABCDE

# **—**

MRU

# **—**

Middle

# **—**

LRU

Select a key to access

Hits: **0**

Misses: **0**

Reset

### **4.5 LFU**

Least Frequently Used tracks access frequency.

It protects popular objects against occasional scans, but historical popularity can become stale.

Practical LFU implementations often decay frequency counters over time.

### **4.6 CLOCK**

CLOCK approximates LRU using reference bits and a circular scan.

When the eviction pointer encounters a referenced entry, it clears the reference bit and advances. An unreferenced entry becomes a candidate for eviction.

This reduces the cost of maintaining exact global access order.

### **4.7 ARC**

Adaptive Replacement Cache maintains recency and frequency-oriented lists, including ghost metadata for recently evicted entries.

It adapts the balance between recency and frequency based on workload behavior.

### **4.8 TinyLFU and W-TinyLFU**

TinyLFU uses an approximate frequency estimator to decide whether an incoming entry is more valuable than an eviction candidate.

W-TinyLFU adds a small recency window to accommodate newly popular entries.

\#chatgpt-mermaid-\_r_an4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_an4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_an4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_an4\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_an4\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_an4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_an4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_an4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_an4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_an4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_an4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_an4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_an4\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_an4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_an4\_ p{margin:0;}#chatgpt-mermaid-\_r_an4\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_an4\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_an4\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_an4\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_an4\_ .label text,#chatgpt-mermaid-\_r_an4\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_an4\_ .node rect,#chatgpt-mermaid-\_r_an4\_ .node circle,#chatgpt-mermaid-\_r_an4\_ .node ellipse,#chatgpt-mermaid-\_r_an4\_ .node polygon,#chatgpt-mermaid-\_r_an4\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_an4\_ .rough-node .label text,#chatgpt-mermaid-\_r_an4\_ .node .label text,#chatgpt-mermaid-\_r_an4\_ .image-shape .label,#chatgpt-mermaid-\_r_an4\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_an4\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_an4\_ .rough-node .label,#chatgpt-mermaid-\_r_an4\_ .node .label,#chatgpt-mermaid-\_r_an4\_ .image-shape .label,#chatgpt-mermaid-\_r_an4\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_an4\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_an4\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_an4\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_an4\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_an4\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_an4\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_an4\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_an4\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_an4\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_an4\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_an4\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_an4\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_an4\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_an4\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_an4\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_an4\_ .icon-shape,#chatgpt-mermaid-\_r_an4\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_an4\_ .icon-shape p,#chatgpt-mermaid-\_r_an4\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_an4\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_an4\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_an4\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_an4\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_an4\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_an4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_an4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_an4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_an4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_an4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_an4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_an4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_an4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_an4\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_an4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_an4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_an4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_an4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_an4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_an4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_an4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_an4\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_an4\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_an4\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_an4\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_an4\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_an4\_ .node rect,#chatgpt-mermaid-\_r_an4\_ .node circle,#chatgpt-mermaid-\_r_an4\_ .node ellipse,#chatgpt-mermaid-\_r_an4\_ .node polygon,#chatgpt-mermaid-\_r_an4\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_an4\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_an4\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_an4\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_an4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_an4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incoming entryWindow LRUFrequency comparisonFrequency sketchMain cacheDiscard candidateProbationProtectedAdmitReject

A Count-Min Sketch estimates frequency using multiple hashed counter arrays.

\\[ \hat f(k)=\min_j C_j[h_j(k)] \\]

Hash collisions can overestimate frequency. Counter aging helps the policy adapt to workload changes.

### **4.9 Policy comparison**

| Algorithm | Recency            | Frequency   | Scan resistance | Complexity |
| --------- | ------------------ | ----------- | --------------- | ---------- |
| FIFO      | Limited            | No          | Low             | Low        |
| LRU       | Strong             | Indirect    | Low             | Low        |
| LFU       | Limited            | Strong      | High            | Moderate   |
| CLOCK     | Approximate        | Limited     | Moderate        | Low        |
| ARC       | Adaptive           | Adaptive    | High            | High       |
| TinyLFU   | Admission-oriented | Approximate | High            | Moderate   |
| W-TinyLFU | Strong             | Approximate | High            | High       |

BankDDS v0.12 uses exact per-node LRU with entry-count capacity.

### **4.10 Memory fragmentation**

A cache process can consume substantially more memory than the serialized payload size.

Sources of overhead include object headers, dictionary entries, allocator size classes, expiration metadata, replication buffers and fragmentation.

For Redis:

```redis
INFO memory
MEMORY STATS
MEMORY USAGE customer:1001
```

Resident memory and logical allocated memory measure different things.

### **4.11 Serialization and compression**

| Format           | Strength                       | Trade-off              |
| ---------------- | ------------------------------ | ---------------------- |
| JSON             | Interoperability and debugging | Larger payloads        |
| MessagePack      | Compact binary representation  | Schema coordination    |
| Protocol Buffers | Typed schema evolution         | Generated contracts    |
| Custom binary    | Specialized performance        | Maintenance complexity |

Compression is beneficial when reduced network and storage costs exceed CPU and latency costs.

Small values often gain little from compression.

### **4.12 Big keys versus hot keys**

A big key consumes excessive memory or transfer time.

A hot key receives excessive request volume.

One key can be both big and hot, creating network, memory and CPU pressure simultaneously.

Avoid storing unbounded transaction histories or entire customer portfolios in one frequently retrieved cache object.

## **5. Distributed cache topology and Redis internals**

### **5.1 Distributed cache architecture**

\#chatgpt-mermaid-\_r_anf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_anf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_anf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_anf\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_anf\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_anf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_anf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_anf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_anf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_anf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_anf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_anf\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_anf\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_anf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_anf\_ p{margin:0;}#chatgpt-mermaid-\_r_anf\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_anf\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_anf\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_anf\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_anf\_ .label text,#chatgpt-mermaid-\_r_anf\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_anf\_ .node rect,#chatgpt-mermaid-\_r_anf\_ .node circle,#chatgpt-mermaid-\_r_anf\_ .node ellipse,#chatgpt-mermaid-\_r_anf\_ .node polygon,#chatgpt-mermaid-\_r_anf\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_anf\_ .rough-node .label text,#chatgpt-mermaid-\_r_anf\_ .node .label text,#chatgpt-mermaid-\_r_anf\_ .image-shape .label,#chatgpt-mermaid-\_r_anf\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_anf\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_anf\_ .rough-node .label,#chatgpt-mermaid-\_r_anf\_ .node .label,#chatgpt-mermaid-\_r_anf\_ .image-shape .label,#chatgpt-mermaid-\_r_anf\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_anf\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_anf\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_anf\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_anf\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_anf\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_anf\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_anf\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_anf\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_anf\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_anf\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_anf\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_anf\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_anf\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_anf\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_anf\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_anf\_ .icon-shape,#chatgpt-mermaid-\_r_anf\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_anf\_ .icon-shape p,#chatgpt-mermaid-\_r_anf\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_anf\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_anf\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_anf\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_anf\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_anf\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_anf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_anf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_anf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_anf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_anf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_anf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_anf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anf\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_anf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_anf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_anf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_anf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_anf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_anf\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_anf\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_anf\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_anf\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_anf\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_anf\_ .node rect,#chatgpt-mermaid-\_r_anf\_ .node circle,#chatgpt-mermaid-\_r_anf\_ .node ellipse,#chatgpt-mermaid-\_r_anf\_ .node polygon,#chatgpt-mermaid-\_r_anf\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_anf\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_anf\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_anf\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_anf\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_anf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application clientsPartition-aware routingShard AShard BShard CReplica AReplica BReplica CTopology and failover control

A distributed cache may partition data, replicate it, or combine both techniques.

Partitioning increases aggregate capacity. Replication improves availability but consumes additional memory and network bandwidth.

### **5.2 Placement algorithms**

| Algorithm          | Characteristic                                       |
| ------------------ | ---------------------------------------------------- |
| Modulo hashing     | Simple, substantial movement when node count changes |
| Consistent hashing | Limits movement under membership changes             |
| Rendezvous hashing | Deterministic highest-score placement                |
| Virtual nodes      | Improved distribution and weighting                  |
| Fixed hash slots   | Explicit placement and migration units               |
| Directory routing  | Flexible placement with metadata dependency          |

BankDDS reuses its actual inherited `PartitionMap`, which assigns fixed buckets to shards using rendezvous placement.

### **5.3 Redis architecture**

Redis provides an in-memory data structure server with persistence, replication and clustering capabilities.

\#chatgpt-mermaid-\_r_ann\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ann\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ann\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ann\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ann\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ann\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ann\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ann\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ann\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ann\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ann\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ann\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ann\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ann\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ann\_ p{margin:0;}#chatgpt-mermaid-\_r_ann\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ann\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ann\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ann\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ann\_ .label text,#chatgpt-mermaid-\_r_ann\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ann\_ .node rect,#chatgpt-mermaid-\_r_ann\_ .node circle,#chatgpt-mermaid-\_r_ann\_ .node ellipse,#chatgpt-mermaid-\_r_ann\_ .node polygon,#chatgpt-mermaid-\_r_ann\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ann\_ .rough-node .label text,#chatgpt-mermaid-\_r_ann\_ .node .label text,#chatgpt-mermaid-\_r_ann\_ .image-shape .label,#chatgpt-mermaid-\_r_ann\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ann\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ann\_ .rough-node .label,#chatgpt-mermaid-\_r_ann\_ .node .label,#chatgpt-mermaid-\_r_ann\_ .image-shape .label,#chatgpt-mermaid-\_r_ann\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ann\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ann\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ann\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ann\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ann\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ann\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ann\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ann\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ann\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_ann\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ann\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ann\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ann\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ann\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ann\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ann\_ .icon-shape,#chatgpt-mermaid-\_r_ann\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ann\_ .icon-shape p,#chatgpt-mermaid-\_r_ann\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_ann\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ann\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ann\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ann\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ann\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ann\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ann\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ann\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ann\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ann\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ann\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ann\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ann\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ann\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ann\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ann\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ann\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ann\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ann\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ann\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ann\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ann\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ann\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ann\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ann\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ann\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ann\_ .node rect,#chatgpt-mermaid-\_r_ann\_ .node circle,#chatgpt-mermaid-\_r_ann\_ .node ellipse,#chatgpt-mermaid-\_r_ann\_ .node polygon,#chatgpt-mermaid-\_r_ann\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ann\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ann\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ann\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ann\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ann\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Client connectionsNetwork I/ORESP parsingCommand executionKeyspace dictionaryRedis data structuresExpiration and evictionReplication streamPersistence subsystemRDB / AOF

Redis traditionally serializes most command execution through its main execution thread. Network I/O threading and background processing vary by version and configuration.

It is inaccurate to describe every Redis operation as entirely single-threaded.

### **5.4 Redis data structures**

| Type        | Representative banking use             |
| ----------- | -------------------------------------- |
| String      | Customer profile or payment status     |
| Hash        | Structured session metadata            |
| List        | Bounded recent activity                |
| Set         | Membership and deduplication           |
| Sorted set  | Ranked fraud signals or scheduled work |
| Bitmap      | Compact flags                          |
| HyperLogLog | Approximate distinct customer counts   |
| Stream      | Append-oriented event transport        |

Redis Streams are not automatically equivalent to Kafka, a durable financial event store or an authoritative ledger.

### **5.5 RESP protocol**

A Redis GET command can be represented in RESP as:

```plaintext
*2\r\n
$3\r\n
GET\r\n
$13\r\n
customer:1001\r\n
```

The protocol supports structured responses, binary-safe values and different data types.

### **5.6 Pipelining**

Without pipelining:

```plaintext
Send GET A → Wait
Send GET B → Wait
Send GET C → Wait
```

With pipelining:

```plaintext
Send GET A
Send GET B
Send GET C
Receive responses
```

Pipelining reduces round-trip overhead. It does not establish transactional atomicity.

For 100 operations and a 0.5 ms network round trip, sequential communication alone may cost approximately 50 ms.

Pipelining can substantially reduce that component, subject to server processing and network limits.

### **5.7 Transactions**

```redis
MULTI
SET customer:1001 "new-profile"
EXPIRE customer:1001 60
EXEC
```

Redis executes the queued commands without interleaving other clients' commands during execution.

Redis transactions do not provide general relational-style rollback for runtime command errors.

Optimistic concurrency can use:

```redis
WATCH account:1001:version
GET account:1001:version
MULTI
SET account:1001:version 42
EXEC
```

A watched-key modification can cause `EXEC` to abort.

### **5.8 Lua scripts and functions**

Scripts can atomically execute conditional logic on the Redis server.

For example, version comparison and cache replacement can occur within one script.

Scripts should remain short and bounded because long-running command execution can interfere with other workloads.

### **5.9 Redis expiration**

```redis
SET customer:1001 '{"name":"Example"}' EX 60
TTL customer:1001
PTTL customer:1001
PERSIST customer:1001
```

Redis uses passive expiration during access and active expiration processing.

Expiration is not a durable business scheduling mechanism. Applications should not depend on receiving an exact expiration notification at a particular instant.

### **5.10 Redis eviction policies**

| Policy            | Behavior                                                      |
| ----------------- | ------------------------------------------------------------- |
| `noeviction`      | Reject operations requiring additional memory when applicable |
| `allkeys-lru`     | Approximate LRU across eligible keys                          |
| `allkeys-lfu`     | Approximate LFU across eligible keys                          |
| `allkeys-random`  | Random eviction                                               |
| `volatile-lru`    | Approximate LRU among expiring keys                           |
| `volatile-lfu`    | Approximate LFU among expiring keys                           |
| `volatile-random` | Random eviction among expiring keys                           |
| `volatile-ttl`    | Prefer expiring keys with shorter remaining TTL               |

Representative configuration:

```ini
maxmemory 4gb
maxmemory-policy allkeys-lfu
```

A production memory budget must reserve headroom beyond the configured eviction threshold.

### **5.11 Persistence: RDB and AOF**

| Mechanism            | Description                                            |
| -------------------- | ------------------------------------------------------ |
| RDB                  | Point-in-time dataset snapshots                        |
| AOF                  | Append-oriented write persistence                      |
| AOF rewrite          | Reconstructs a more compact persistence representation |
| Combined persistence | Uses both mechanisms where configured                  |

Representative configuration:

```ini
appendonly yes
appendfsync everysec
```

Persistence can improve cache restart behavior but does not automatically establish zero data loss, replicated durability or financial transaction correctness.

### **5.12 Redis replication**

Redis commonly uses asynchronous primary-replica replication.

Important components include replication offsets, replication IDs, backlog buffers, partial synchronization and full synchronization.

\#chatgpt-mermaid-\_r_aou\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_aou\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_aou\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_aou\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_aou\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aou\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_aou\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_aou\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_aou\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_aou\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_aou\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_aou\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aou\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aou\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_aou\_ p{margin:0;}#chatgpt-mermaid-\_r_aou\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aou\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aou\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aou\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_aou\_ .label text,#chatgpt-mermaid-\_r_aou\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aou\_ .node rect,#chatgpt-mermaid-\_r_aou\_ .node circle,#chatgpt-mermaid-\_r_aou\_ .node ellipse,#chatgpt-mermaid-\_r_aou\_ .node polygon,#chatgpt-mermaid-\_r_aou\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_aou\_ .rough-node .label text,#chatgpt-mermaid-\_r_aou\_ .node .label text,#chatgpt-mermaid-\_r_aou\_ .image-shape .label,#chatgpt-mermaid-\_r_aou\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_aou\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_aou\_ .rough-node .label,#chatgpt-mermaid-\_r_aou\_ .node .label,#chatgpt-mermaid-\_r_aou\_ .image-shape .label,#chatgpt-mermaid-\_r_aou\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_aou\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_aou\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aou\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aou\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_aou\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_aou\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_aou\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_aou\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_aou\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_aou\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_aou\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aou\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aou\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_aou\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aou\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_aou\_ .icon-shape,#chatgpt-mermaid-\_r_aou\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_aou\_ .icon-shape p,#chatgpt-mermaid-\_r_aou\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_aou\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_aou\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_aou\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_aou\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_aou\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_aou\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_aou\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_aou\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_aou\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aou\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_aou\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_aou\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_aou\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aou\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_aou\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_aou\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aou\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_aou\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_aou\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aou\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_aou\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aou\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_aou\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_aou\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_aou\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_aou\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_aou\_ .node rect,#chatgpt-mermaid-\_r_aou\_ .node circle,#chatgpt-mermaid-\_r_aou\_ .node ellipse,#chatgpt-mermaid-\_r_aou\_ .node polygon,#chatgpt-mermaid-\_r_aou\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_aou\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_aou\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_aou\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_aou\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aou\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}PrimaryReplication backlogReplica 1Replica 2

A replica can lag behind the primary. Reading from replicas can therefore introduce stale values.

### **5.13 Redis Sentinel**

Sentinel provides monitoring, failover coordination and primary discovery for non-clustered Redis deployments.

It does not independently transform asynchronous Redis replication into consensus-backed linearizable storage.

### **5.14 Redis Cluster hash slots**

Redis Cluster divides the keyspace into 16,384 hash slots.

\\[ slot=CRC16(key)\bmod16384 \\]

Hash tags allow related keys to share a slot:

```plaintext
account:{1001}:value
account:{1001}:version
account:{1001}:generation
```

All three keys use the hash tag `1001`.

This is important for multi-key operations that require same-slot placement.

### **5.15 MOVED and ASK redirection**

| Response | Meaning                                     |
| -------- | ------------------------------------------- |
| `MOVED`  | Slot ownership is assigned elsewhere        |
| `ASK`    | Temporary redirection during slot migration |

Cluster-aware clients must handle topology refresh and migration redirection correctly.

### **5.16 WAIT and durability limitations**

```redis
SET payment:1001 "COMPLETED"
WAIT 1 1000
```

`WAIT` requests acknowledgement from replicas for preceding writes on the connection.

It can improve replication safety but does not independently guarantee that an acknowledged write will survive every failover scenario.

A replica acknowledgement is also not automatically equivalent to durable disk persistence.

## **6. Cache consistency, invalidation races and concurrency**

### **6.1 The dual-write problem**

Consider an application that updates both SQL Server and Redis.

CacheDatabaseApplicationCacheDatabaseApplication#chatgpt-mermaid-\_r_apd\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_apd\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_apd\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_apd\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_apd\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_apd\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_apd\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_apd\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_apd\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_apd\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_apd\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_apd\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_apd\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_apd\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_apd\_ p{margin:0;}#chatgpt-mermaid-\_r_apd\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_apd\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apd\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apd\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_apd\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_apd\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_apd\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_apd\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_apd\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_apd\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_apd\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_apd\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_apd\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_apd\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_apd\_ .labelText,#chatgpt-mermaid-\_r_apd\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_apd\_ .loopText,#chatgpt-mermaid-\_r_apd\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_apd\_ .sectionTitle,#chatgpt-mermaid-\_r_apd\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_apd\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_apd\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_apd\_ .noteText,#chatgpt-mermaid-\_r_apd\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_apd\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_apd\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_apd\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_apd\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_apd\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_apd\_ .actor-man circle,#chatgpt-mermaid-\_r_apd\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_apd\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_apd\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_apd\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_apd\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_apd\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_apd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apd\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_apd\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_apd\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_apd\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apd\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_apd\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_apd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apd\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_apd\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_apd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apd\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_apd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apd\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Old balance remains cachedUpdate balanceCommit successfulCache update fails

The authoritative database contains the new state while the cache retains the previous state.

Retrying the cache update may help, but it must account for intervening newer writes.

### **6.2 The stale-fill race**

This is one of the most important distributed caching failure modes.

Deleting the cache entry after a database write does not prevent an earlier reader from repopulating it with obsolete data.

### **6.3 Version-aware caching**

A cache entry should carry more than its value.

```json
{
  "history": "core-banking-history-17",
  "version": 1042,
  "value": {
    "balanceMinor": 75000
  },
  "expiresAt": "application-defined-time"
}
```

An incoming fill should be accepted only if its version is compatible with the relevant source history and freshness barrier.

\\[ Accept(Fill)\Rightarrow V\_{fill}\geq V\_{minimum} \\]

If an existing entry has a higher version, an older fill must not replace it.

### **6.4 Versioned invalidation**

A safer protocol is:

Version-aware cacheDatabaseReaderVersion-aware cacheDatabaseReader#chatgpt-mermaid-\_r_apq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_apq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_apq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_apq\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_apq\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_apq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_apq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_apq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_apq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_apq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_apq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_apq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_apq\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_apq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_apq\_ p{margin:0;}#chatgpt-mermaid-\_r_apq\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_apq\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apq\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apq\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_apq\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_apq\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_apq\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_apq\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_apq\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_apq\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_apq\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_apq\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_apq\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_apq\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_apq\_ .labelText,#chatgpt-mermaid-\_r_apq\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_apq\_ .loopText,#chatgpt-mermaid-\_r_apq\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_apq\_ .sectionTitle,#chatgpt-mermaid-\_r_apq\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_apq\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_apq\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_apq\_ .noteText,#chatgpt-mermaid-\_r_apq\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_apq\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_apq\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_apq\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_apq\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_apq\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_apq\_ .actor-man circle,#chatgpt-mermaid-\_r_apq\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_apq\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_apq\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_apq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_apq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_apq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_apq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_apq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_apq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_apq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apq\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_apq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_apq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_apq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_apq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_apq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Read value V10V10Commit V11Invalidate through V11Record minimum acceptable versionAttempt fill V10Reject obsolete fill

This prevents a delayed stale fill after the invalidation barrier has been observed.

It does not prevent stale reads before that invalidation arrives.

### **6.5 Delete resurrection**

Suppose account A is deleted at version 12.

If the cache simply removes A and forgets the deletion version, a delayed version-11 fill can recreate it.

A tombstone preserves the necessary ordering evidence:

```plaintext
Key: account:A
Deleted at version: 12
Minimum accepted version: 12
```

The tombstone must survive for the entire relevant stale-message horizon or be replaced by another safe ordering barrier.

BankDDS uses a conservative global applied CDC watermark rather than a durable per-key tombstone table.

### **6.6 Conflicting versions**

Two entries with the same source history and version but different values indicate a broken version contract.

```plaintext
History H, version 42, value 100
History H, version 42, value 200
```

The system should reject the conflict and investigate rather than selecting the latest arrival.

### **6.7 Source-history changes**

A version from one source history cannot automatically be compared with a version from another.

```plaintext
History A: version 5000
History B: version 100
```

History B may be the new authoritative history after recovery.

The cache must explicitly establish the new authority, discard incompatible cached state and prevent old-generation requests from repopulating it.

### **6.8 Read-your-writes**

After a successful write, the application can return a version token.

```json
{
  "history": "H1",
  "minimumVersion": 105
}
```

A subsequent session read must reject cached entries older than version 105.

If the cache cannot satisfy the token, the application routes to an authoritative source capable of satisfying it.

### **6.9 Monotonic reads**

A session that has observed version 105 should not later receive version 103 for the same relevant ordering domain.

This can be enforced using a session minimum-version token, provided the source versions are comparable.

### **6.10 Cache stampede**

\#chatgpt-mermaid-\_r_aqi\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_aqi\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_aqi\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_aqi\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_aqi\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aqi\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_aqi\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_aqi\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_aqi\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_aqi\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_aqi\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_aqi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aqi\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aqi\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_aqi\_ p{margin:0;}#chatgpt-mermaid-\_r_aqi\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aqi\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aqi\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aqi\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_aqi\_ .label text,#chatgpt-mermaid-\_r_aqi\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aqi\_ .node rect,#chatgpt-mermaid-\_r_aqi\_ .node circle,#chatgpt-mermaid-\_r_aqi\_ .node ellipse,#chatgpt-mermaid-\_r_aqi\_ .node polygon,#chatgpt-mermaid-\_r_aqi\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_aqi\_ .rough-node .label text,#chatgpt-mermaid-\_r_aqi\_ .node .label text,#chatgpt-mermaid-\_r_aqi\_ .image-shape .label,#chatgpt-mermaid-\_r_aqi\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_aqi\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_aqi\_ .rough-node .label,#chatgpt-mermaid-\_r_aqi\_ .node .label,#chatgpt-mermaid-\_r_aqi\_ .image-shape .label,#chatgpt-mermaid-\_r_aqi\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_aqi\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_aqi\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aqi\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aqi\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_aqi\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_aqi\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_aqi\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_aqi\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_aqi\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_aqi\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_aqi\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aqi\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aqi\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_aqi\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aqi\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_aqi\_ .icon-shape,#chatgpt-mermaid-\_r_aqi\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_aqi\_ .icon-shape p,#chatgpt-mermaid-\_r_aqi\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_aqi\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_aqi\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_aqi\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_aqi\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_aqi\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_aqi\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_aqi\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_aqi\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_aqi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aqi\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_aqi\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_aqi\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_aqi\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aqi\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_aqi\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_aqi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aqi\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_aqi\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_aqi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aqi\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_aqi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aqi\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_aqi\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_aqi\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_aqi\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_aqi\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_aqi\_ .node rect,#chatgpt-mermaid-\_r_aqi\_ .node circle,#chatgpt-mermaid-\_r_aqi\_ .node ellipse,#chatgpt-mermaid-\_r_aqi\_ .node polygon,#chatgpt-mermaid-\_r_aqi\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_aqi\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_aqi\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_aqi\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_aqi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aqi\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Thousands of requestsHot key expiresConcurrent missesRepeated database queriesConnection pool exhaustionHigher latencyRetries and additionalpressure

The stampede can create a positive feedback loop: increased latency causes more overlapping misses, which further increases latency.

### **6.11 Single-flight loading**

Single-flight coordinates concurrent requests for the same key.

\#chatgpt-mermaid-\_r_aqj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_aqj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_aqj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_aqj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_aqj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aqj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_aqj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_aqj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_aqj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_aqj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_aqj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_aqj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aqj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aqj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_aqj\_ p{margin:0;}#chatgpt-mermaid-\_r_aqj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aqj\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aqj\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aqj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_aqj\_ .label text,#chatgpt-mermaid-\_r_aqj\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aqj\_ .node rect,#chatgpt-mermaid-\_r_aqj\_ .node circle,#chatgpt-mermaid-\_r_aqj\_ .node ellipse,#chatgpt-mermaid-\_r_aqj\_ .node polygon,#chatgpt-mermaid-\_r_aqj\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_aqj\_ .rough-node .label text,#chatgpt-mermaid-\_r_aqj\_ .node .label text,#chatgpt-mermaid-\_r_aqj\_ .image-shape .label,#chatgpt-mermaid-\_r_aqj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_aqj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_aqj\_ .rough-node .label,#chatgpt-mermaid-\_r_aqj\_ .node .label,#chatgpt-mermaid-\_r_aqj\_ .image-shape .label,#chatgpt-mermaid-\_r_aqj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_aqj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_aqj\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aqj\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aqj\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_aqj\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_aqj\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_aqj\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_aqj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_aqj\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_aqj\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_aqj\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aqj\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aqj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_aqj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aqj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_aqj\_ .icon-shape,#chatgpt-mermaid-\_r_aqj\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_aqj\_ .icon-shape p,#chatgpt-mermaid-\_r_aqj\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_aqj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_aqj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_aqj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_aqj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_aqj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_aqj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_aqj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_aqj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_aqj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aqj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_aqj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_aqj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_aqj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aqj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_aqj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_aqj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aqj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_aqj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_aqj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aqj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_aqj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aqj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_aqj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_aqj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_aqj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_aqj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_aqj\_ .node rect,#chatgpt-mermaid-\_r_aqj\_ .node circle,#chatgpt-mermaid-\_r_aqj\_ .node ellipse,#chatgpt-mermaid-\_r_aqj\_ .node polygon,#chatgpt-mermaid-\_r_aqj\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_aqj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_aqj\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_aqj\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_aqj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aqj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Request 1Shared in-flight loadRequest 2Request 3One database queryShared result

A process-local implementation coalesces requests within one application instance.

With 100 application instances, up to 100 independent loads may still occur.

### **6.12 Distributed locks and leases**

A common Redis lease acquisition pattern is:

```redis
SET lock:customer:1001 unique-owner-token NX PX 5000
```

Release should verify the owner token before deleting the lock.

However, consider:

```plaintext
Worker A obtains lease.
Worker A pauses for 10 seconds.
Lease expires.
Worker B obtains lease.
Worker B writes newer state.
Worker A resumes and writes obsolete state.
```

Ownership-token checking during lock release does not prevent Worker A from performing the obsolete write.

The protected resource needs fencing or an equivalent version-based conditional operation.

### **6.13 Fencing tokens**

\\[ AcceptWrite\Rightarrow Epoch\_{incoming}\geq Epoch\_{resource} \\]

A resource must atomically validate the token when performing the protected mutation.

A lock service issuing tokens is insufficient if the resource ignores them.

### **6.14 TTL jitter**

If one million entries are inserted with identical 60-second TTLs, they may expire together.

Randomized expiration distributes the workload:

\\[ TTL=T(1+U[-j,j]) \\]

For \\(T=60s\\) and \\(j=0.2\\), expiration ranges from 48 to 72 seconds.

### **6.15 Probabilistic early refresh**

One representative early-refresh policy triggers when:

\\[ t-\beta\Delta\ln(U)\geq Expiry \\]

Where \\(U\\) is uniformly distributed between zero and one, \\(\Delta\\) estimates recomputation time, and \\(\beta\\) controls refresh aggressiveness.

This spreads refresh attempts before expiration but still benefits from request coalescing.

### **6.16 Stale-while-revalidate and stale-if-error**

| Policy                 | Behavior                                              |
| ---------------------- | ----------------------------------------------------- |
| Stale-while-revalidate | Return permitted stale data while refreshing          |
| Stale-if-error         | Return permitted stale data when refresh fails        |
| Fail closed            | Refuse data that cannot meet its consistency contract |
| Authoritative fallback | Bypass cache and read the source                      |

Stale-if-error can be acceptable for reference information but inappropriate for account authorization, sanctions decisions or other correctness-critical operations.

## **7. CDC-driven cache coherence**

### **7.1 Integrating Lesson 55**

The actual BankDDS v0.11 implementation provides:

- Persistent source history.
- Atomic source rows and change journal.
- Committed transaction envelopes.
- Ordered transaction positions.
- Durable target checkpoints and receipts.
- Duplicate and conflicting-duplicate validation.
- Before-image validation.

These mechanisms can be reused as the foundation for cache invalidation.

\#chatgpt-mermaid-\_r_are\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_are\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_are\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_are\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_are\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_are\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_are\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_are\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_are\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_are\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_are\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_are\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_are\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_are\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_are\_ p{margin:0;}#chatgpt-mermaid-\_r_are\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_are\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_are\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_are\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_are\_ .label text,#chatgpt-mermaid-\_r_are\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_are\_ .node rect,#chatgpt-mermaid-\_r_are\_ .node circle,#chatgpt-mermaid-\_r_are\_ .node ellipse,#chatgpt-mermaid-\_r_are\_ .node polygon,#chatgpt-mermaid-\_r_are\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_are\_ .rough-node .label text,#chatgpt-mermaid-\_r_are\_ .node .label text,#chatgpt-mermaid-\_r_are\_ .image-shape .label,#chatgpt-mermaid-\_r_are\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_are\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_are\_ .rough-node .label,#chatgpt-mermaid-\_r_are\_ .node .label,#chatgpt-mermaid-\_r_are\_ .image-shape .label,#chatgpt-mermaid-\_r_are\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_are\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_are\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_are\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_are\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_are\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_are\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_are\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_are\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_are\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_are\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_are\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_are\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_are\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_are\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_are\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_are\_ .icon-shape,#chatgpt-mermaid-\_r_are\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_are\_ .icon-shape p,#chatgpt-mermaid-\_r_are\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_are\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_are\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_are\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_are\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_are\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_are\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_are\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_are\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_are\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_are\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_are\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_are\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_are\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_are\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_are\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_are\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_are\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_are\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_are\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_are\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_are\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_are\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_are\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_are\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_are\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_are\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_are\_ .node rect,#chatgpt-mermaid-\_r_are\_ .node circle,#chatgpt-mermaid-\_r_are\_ .node ellipse,#chatgpt-mermaid-\_r_are\_ .node polygon,#chatgpt-mermaid-\_r_are\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_are\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_are\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_are\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_are\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_are\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authoritative sourcetransactionSource rowsCommitted CDC journalCDC consumerDurable target checkpointCache invalidationPartitioned cacheVersioned cache-asideloader

### **7.2 Transaction-preserving invalidation**

A transfer modifies accounts A and B within one committed transaction.

The invalidation consumer should process the complete transaction envelope rather than advancing its durable checkpoint after invalidating only A.

Even complete invalidation processing does not establish atomic multi-key cache reads across distributed nodes.

A financial query requiring an atomic account view must use an appropriate authoritative transaction or snapshot.

### **7.3 Durable checkpoint versus volatile cache state**

Consider two independent operations:

```plaintext
1. Persist CDC checkpoint.
2. Invalidate cached entries.
```

A failure between them can leave stale entries while the durable checkpoint indicates completion.

Possible architectures include:

| Architecture                   | Recovery strategy                                      |
| ------------------------------ | ------------------------------------------------------ |
| Volatile cache in same process | Discard all entries after process failure              |
| External Redis cache           | Replay invalidation or use durable generation barriers |
| Transactional cache metadata   | Atomically persist invalidation state where supported  |
| Durable outbox                 | Retry invalidation until acknowledged                  |
| Version-aware reads            | Reject entries older than trusted freshness token      |

BankDDS adopts the first approach, with a dedicated persistent CDC target and volatile cache state.

It does not claim atomicity between SQLite and an external cache.

### **7.4 Duplicate invalidation**

Duplicate invalidations are normally expected.

A version-aware invalidation should not delete a newer cached entry merely because an older invalidation arrives again.

Example:

```plaintext
Cache currently contains V15.
Delayed invalidation for V12 arrives.
Preserve V15.
```

The inherited CDC target additionally validates duplicate transaction fingerprints.

### **7.5 Out-of-order invalidation**

If the consumer expects position 101 but receives 103, it cannot safely assume that position 102 was irrelevant.

BankDDS rejects such gaps through the inherited CDC target.

A production system with multiple source partitions would require partition-scoped checkpoints or a more complex dependency model.

### **7.6 Transactional outbox versus CDC**

| Dimension            | CDC                          | Transactional outbox           |
| -------------------- | ---------------------------- | ------------------------------ |
| Captures             | Committed data changes       | Explicit application events    |
| Application coupling | Often lower                  | Higher                         |
| Business semantics   | Must be interpreted          | Explicit                       |
| Coverage             | Can include multiple writers | Requires writers to use outbox |
| Cache invalidation   | Row-oriented                 | Business-oriented              |

For example, a customer profile cache may depend on five database tables. A business event such as `CustomerProfileChanged` can be easier to interpret than five independent row-change streams.

### **7.7 Rebuild and reconciliation**

A cache should be rebuildable from authoritative state.

The general recovery process is:

\#chatgpt-mermaid-\_r_art\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_art\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_art\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_art\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_art\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_art\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_art\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_art\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_art\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_art\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_art\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_art\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_art\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_art\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_art\_ p{margin:0;}#chatgpt-mermaid-\_r_art\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_art\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_art\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_art\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_art\_ .label text,#chatgpt-mermaid-\_r_art\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_art\_ .node rect,#chatgpt-mermaid-\_r_art\_ .node circle,#chatgpt-mermaid-\_r_art\_ .node ellipse,#chatgpt-mermaid-\_r_art\_ .node polygon,#chatgpt-mermaid-\_r_art\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_art\_ .rough-node .label text,#chatgpt-mermaid-\_r_art\_ .node .label text,#chatgpt-mermaid-\_r_art\_ .image-shape .label,#chatgpt-mermaid-\_r_art\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_art\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_art\_ .rough-node .label,#chatgpt-mermaid-\_r_art\_ .node .label,#chatgpt-mermaid-\_r_art\_ .image-shape .label,#chatgpt-mermaid-\_r_art\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_art\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_art\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_art\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_art\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_art\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_art\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_art\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_art\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_art\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_art\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_art\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_art\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_art\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_art\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_art\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_art\_ .icon-shape,#chatgpt-mermaid-\_r_art\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_art\_ .icon-shape p,#chatgpt-mermaid-\_r_art\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_art\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_art\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_art\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_art\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_art\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_art\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_art\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_art\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_art\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_art\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_art\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_art\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_art\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_art\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_art\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_art\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_art\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_art\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_art\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_art\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_art\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_art\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_art\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_art\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_art\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_art\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_art\_ .node rect,#chatgpt-mermaid-\_r_art\_ .node circle,#chatgpt-mermaid-\_r_art\_ .node ellipse,#chatgpt-mermaid-\_r_art\_ .node polygon,#chatgpt-mermaid-\_r_art\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_art\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_art\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_art\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_art\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_art\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Discard incompatible entriesEstablish source historyRecover CDC positionWarm selected keysReconcileResume normal traffic

Cache reconciliation can compare current cached values with an authoritative snapshot.

A mismatch may indicate ordinary invalidation lag, a stale-fill defect or unauthorized cache mutation. Its interpretation depends on the declared freshness contract.

## **8. Cross-platform caching technologies**

### **8.1 Technology comparison**

| Technology                     | Architecture                     | Typical strength                                 |
| ------------------------------ | -------------------------------- | ------------------------------------------------ |
| Redis                          | In-memory data structures        | General distributed caching                      |
| Valkey                         | Redis-derived open-source server | Compatible ecosystem and clustering              |
| Memcached                      | Distributed memory object cache  | Simple disposable caching                        |
| Hazelcast                      | Distributed data grid            | JVM-oriented distributed computation and caching |
| Apache Ignite                  | Distributed data platform        | Data grid, SQL and distributed processing        |
| ASP.NET Core IMemoryCache      | Process-local cache              | Low-latency L1                                   |
| ASP.NET Core IDistributedCache | Distributed cache abstraction    | Provider-independent byte-oriented interface     |
| ASP.NET Core HybridCache       | L1/L2 abstraction                | Combined caching and local stampede protection   |
| Azure Managed Redis            | Managed Redis service            | Azure-integrated cache operations                |

Exact features, compatibility, licensing and managed-service availability should be checked for the selected release.

### **8.2 Redis versus Memcached**

| Dimension              | Redis                              | Memcached                              |
| ---------------------- | ---------------------------------- | -------------------------------------- |
| Data structures        | Rich                               | Primarily opaque values                |
| Persistence            | Supported                          | Normally disposable                    |
| Replication            | Supported                          | Generally client-managed distribution  |
| Clustering             | Native Redis Cluster               | Client-side distribution commonly used |
| Conditional operations | Transactions, scripts and commands | CAS and basic atomic operations        |
| Operational complexity | Higher                             | Lower                                  |

Memcached is attractive when the requirement is simply a disposable distributed object cache.

### **8.3 Database-specific caching considerations**

| Database   | Internal cache                     | External cache concern                          |
| ---------- | ---------------------------------- | ----------------------------------------------- |
| SQL Server | Buffer pool and plan cache         | CDC lag, transaction boundaries                 |
| PostgreSQL | Shared buffers and OS page cache   | WAL decoding, replica staleness                 |
| MySQL      | InnoDB buffer pool                 | Binlog history and replica lag                  |
| Databricks | Engine and data caching mechanisms | Analytical freshness and invalidation semantics |

External application caches do not replace database index engineering, execution-plan optimization or proper capacity planning.

### **8.4 SQL Server versioned read example**

A row-level version can support conditional cache replacement.

```sql
CREATE TABLE dbo.CustomerProfile
(
    CustomerId BIGINT PRIMARY KEY,
    DisplayName NVARCHAR(200) NOT NULL,
    CacheVersion BIGINT NOT NULL DEFAULT 1
);
```

```sql
UPDATE dbo.CustomerProfile
SET
    DisplayName = @DisplayName,
    CacheVersion = CacheVersion + 1
OUTPUT
    inserted.CustomerId,
    inserted.CacheVersion
WHERE CustomerId = @CustomerId;
```

The version increment and data mutation share one database transaction.

A row-local version is not a global transaction ordering mechanism. Deleting and recreating the row also requires a generation or tombstone policy.

### **8.5 PostgreSQL example**

```sql
UPDATE customer_profile
SET
    display_name = $1,
    cache_version = cache_version + 1
WHERE customer_id = $2
RETURNING customer_id, cache_version;
```

A transactional outbox record can be inserted in the same transaction.

### **8.6 MySQL example**

```sql
START TRANSACTION;

UPDATE customer_profile
SET
    display_name = ?,
    cache_version = cache_version + 1
WHERE customer_id = ?;

SELECT customer_id, cache_version
FROM customer_profile
WHERE customer_id = ?;

COMMIT;
```

The application should publish or capture the invalidation only according to a safe committed-state protocol.

### **8.7 Azure reference architecture**

\#chatgpt-mermaid-\_r_asu\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_asu\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_asu\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_asu\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_asu\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_asu\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_asu\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_asu\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_asu\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_asu\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_asu\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_asu\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_asu\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_asu\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_asu\_ p{margin:0;}#chatgpt-mermaid-\_r_asu\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_asu\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_asu\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_asu\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_asu\_ .label text,#chatgpt-mermaid-\_r_asu\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_asu\_ .node rect,#chatgpt-mermaid-\_r_asu\_ .node circle,#chatgpt-mermaid-\_r_asu\_ .node ellipse,#chatgpt-mermaid-\_r_asu\_ .node polygon,#chatgpt-mermaid-\_r_asu\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_asu\_ .rough-node .label text,#chatgpt-mermaid-\_r_asu\_ .node .label text,#chatgpt-mermaid-\_r_asu\_ .image-shape .label,#chatgpt-mermaid-\_r_asu\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_asu\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_asu\_ .rough-node .label,#chatgpt-mermaid-\_r_asu\_ .node .label,#chatgpt-mermaid-\_r_asu\_ .image-shape .label,#chatgpt-mermaid-\_r_asu\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_asu\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_asu\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_asu\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_asu\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_asu\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_asu\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_asu\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_asu\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_asu\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_asu\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_asu\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_asu\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_asu\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_asu\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_asu\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_asu\_ .icon-shape,#chatgpt-mermaid-\_r_asu\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_asu\_ .icon-shape p,#chatgpt-mermaid-\_r_asu\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_asu\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_asu\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_asu\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_asu\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_asu\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_asu\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_asu\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_asu\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_asu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_asu\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_asu\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_asu\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_asu\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_asu\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_asu\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_asu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_asu\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_asu\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_asu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_asu\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_asu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_asu\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_asu\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_asu\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_asu\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_asu\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_asu\_ .node rect,#chatgpt-mermaid-\_r_asu\_ .node circle,#chatgpt-mermaid-\_r_asu\_ .node ellipse,#chatgpt-mermaid-\_r_asu\_ .node polygon,#chatgpt-mermaid-\_r_asu\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_asu\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_asu\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_asu\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_asu\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_asu\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Azure Front Door / APIManagementASP.NET Core servicesProcess-local HybridCacheAzure Managed RedisAzure SQL / PostgreSQLCDC or transactional outboxEvent Hubs / Service BusInvalidation workersAzure Monitor

Production design considerations include private connectivity, managed identity where supported, TLS, availability zones, memory sizing, failover capacity and service-specific persistence options.

Current Azure service SKUs and release-specific capabilities have not been live-verified in this lesson.

## **9. C# and ASP.NET Core implementation patterns**

### **9.1 Cache contract**

```csharp
public sealed record CacheEnvelope<T>(
    string HistoryId,
    long Version,
    T? Value,
    bool Exists
);
```

The `Exists` field distinguishes a negative cache entry from an absent cache entry.

### **9.2 IMemoryCache**

```csharp
builder.Services.AddMemoryCache();
```

```csharp
public sealed class CustomerCache(
    IMemoryCache cache,
    ICustomerRepository repository)
{
    public async Task<Customer?> GetAsync(
        long id,
        CancellationToken ct)
    {
        var key = $"customer:{id}";

        return await cache.GetOrCreateAsync(
            key,
            async entry =>
            {
                entry.AbsoluteExpirationRelativeToNow =
                    TimeSpan.FromMinutes(2);

                return await repository.FindAsync(id, ct);
            });
    }
}
```

This is a basic cache-aside implementation.

`GetOrCreateAsync` should not be assumed to provide complete per-key single-flight synchronization.

### **9.3 IDistributedCache**

```csharp
builder.Services.AddStackExchangeRedisCache(options =>
{
    options.Configuration =
        builder.Configuration.GetConnectionString("Redis");

    options.InstanceName = "banking:";
});
```

Example:

```csharp
var key = $"customer:{customerId}";

var cached = await cache.GetStringAsync(key, ct);

if (cached is not null)
{
    return JsonSerializer.Deserialize<Customer>(cached);
}

var customer = await repository.FindAsync(customerId, ct);

await cache.SetStringAsync(
    key,
    JsonSerializer.Serialize(customer),
    new DistributedCacheEntryOptions
    {
        AbsoluteExpirationRelativeToNow =
            TimeSpan.FromMinutes(2)
    },
    ct);

return customer;
```

The example is intentionally basic. It does not prevent delayed stale fills.

### **9.4 HybridCache**

```csharp
builder.Services.AddHybridCache();
```

Representative use:

```csharp
public sealed class CustomerReadService(
    HybridCache cache,
    ICustomerRepository repository)
{
    public async ValueTask<Customer?> GetAsync(
        long customerId,
        CancellationToken ct)
    {
        return await cache.GetOrCreateAsync(
            $"customer:{customerId}",
            async token =>
                await repository.FindAsync(
                    customerId,
                    token),
            options: new HybridCacheEntryOptions
            {
                Expiration = TimeSpan.FromMinutes(5),
                LocalCacheExpiration =
                    TimeSpan.FromSeconds(30)
            },
            cancellationToken: ct);
    }
}
```

HybridCache simplifies multilevel caching and concurrent loading within its supported coordination scope.

It should not be assumed to establish cross-process single-flight or strict distributed cache coherence.

### **9.5 StackExchange.Redis connection management**

```csharp
builder.Services.AddSingleton<IConnectionMultiplexer>(
    _ => ConnectionMultiplexer.Connect(
        builder.Configuration
            .GetConnectionString("Redis")!));
```

Reuse the multiplexer rather than establishing a new Redis connection for every request.

Production configuration should include appropriate connection timeouts, TLS, authentication, reconnect behavior and operational telemetry.

### **9.6 Atomic version-aware Redis fill**

The following illustrative Lua script assumes that versions are fixed-width, zero-padded decimal strings so lexical ordering matches numeric ordering.

The version barrier and cache entry must use keys in the same cluster slot.

```lua
-- KEYS[1]: durable-enough version barrier
-- KEYS[2]: cache entry
-- ARGV[1]: source history
-- ARGV[2]: fixed-width version
-- ARGV[3]: serialized value
-- ARGV[4]: TTL in milliseconds

local history = redis.call(
    'HGET', KEYS[1], 'history'
)

local minimum = redis.call(
    'HGET', KEYS[1], 'version'
)

if history and history ~= ARGV[1] then
    return -1
end

if minimum and ARGV[2] < minimum then
    return 0
end

local currentHistory = redis.call(
    'HGET', KEYS[2], 'history'
)

local currentVersion = redis.call(
    'HGET', KEYS[2], 'version'
)

if currentHistory and currentHistory ~= ARGV[1] then
    return -1
end

if currentVersion and ARGV[2] < currentVersion then
    return 0
end

if currentVersion == ARGV[2] then
    local oldValue = redis.call(
        'HGET', KEYS[2], 'value'
    )

    if oldValue ~= ARGV[3] then
        return -2
    end
end

redis.call(
    'HSET', KEYS[2],
    'history', ARGV[1],
    'version', ARGV[2],
    'value', ARGV[3]
)

redis.call('PEXPIRE', KEYS[2], ARGV[4])

return 1
```

The script atomically compares and replaces values on the Redis execution boundary.

It does not solve the problem of losing or evicting the barrier itself. A complete implementation needs a corresponding invalidation script, history initialization, protected metadata, recovery and failover semantics.

Using Lua numeric conversion for arbitrary 64-bit integer versions can also introduce precision problems, which is why this example uses fixed-width strings.

### **9.7 Financial authorization boundary**

```csharp
public async Task<AuthorizationResult> AuthorizeAsync(
    PaymentRequest request,
    CancellationToken ct)
{
    // Cached profile information may assist presentation
    // or routing, but does not authorize funds.

    return await authoritativePaymentService
        .AuthorizeAndReserveAsync(request, ct);
}
```

Authorization and reservation must share an appropriate authoritative concurrency-control boundary.

Reading an authoritative balance and subsequently performing an unrelated write is not necessarily safe either.

All C#, Lua and native database examples in this lesson are instructional and were not compiled or executed.

## **10. Build from scratch — BankDDS v0.12**

### **10.1 Actual implementation deliverable**

**BankDDS v0.12 — Distributed Cache Model**

Download complete BankDDS v0.12 package

Built from the actual BankDDS v0.11 archive.

Complete regression suite

# **177 / 177**

Actual regression runtime

# **7.024 s**

Inherited tests passed

# **157**

New cache tests passed

# **20**

All 44 inherited files preserved byte-for-byte

Actual CDC source and target integration

Inherited partition routing reused

48-file ZIP archive integrity verified

### **10.2 Baseline verification**

I extracted the actual previous archive and executed its complete regression suite before introducing the caching subsystem.

Actual baseline result:

```plaintext
----------------------------------------------------------------------
Ran 157 tests in 3.827s

OK
```

The inherited CDC, event-store, partition-map, storage, indexing and query interfaces were inspected.

No inherited file was modified.

### **10.3 Package structure**

```plaintext
bankdds_v12/
├── simulator.py
├── consistency.py
├── raft.py
├── replication.py
├── transactions.py
├── sharding.py
├── distributed_query.py
├── storage.py
├── indexing.py
├── event_store.py
├── cdc.py
├── caching.py                NEW
├── test_caching.py           NEW
├── README-v12.md             NEW
├── regression-v12.txt        NEW
└── All remaining inherited files
```

### **10.4 Implementation architecture**

\#chatgpt-mermaid-\_r_avh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_avh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_avh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_avh\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_avh\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_avh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_avh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_avh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_avh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_avh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_avh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_avh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_avh\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_avh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_avh\_ p{margin:0;}#chatgpt-mermaid-\_r_avh\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_avh\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_avh\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_avh\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_avh\_ .label text,#chatgpt-mermaid-\_r_avh\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_avh\_ .node rect,#chatgpt-mermaid-\_r_avh\_ .node circle,#chatgpt-mermaid-\_r_avh\_ .node ellipse,#chatgpt-mermaid-\_r_avh\_ .node polygon,#chatgpt-mermaid-\_r_avh\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_avh\_ .rough-node .label text,#chatgpt-mermaid-\_r_avh\_ .node .label text,#chatgpt-mermaid-\_r_avh\_ .image-shape .label,#chatgpt-mermaid-\_r_avh\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_avh\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_avh\_ .rough-node .label,#chatgpt-mermaid-\_r_avh\_ .node .label,#chatgpt-mermaid-\_r_avh\_ .image-shape .label,#chatgpt-mermaid-\_r_avh\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_avh\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_avh\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_avh\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_avh\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_avh\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_avh\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_avh\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_avh\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_avh\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_avh\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_avh\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_avh\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_avh\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_avh\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_avh\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_avh\_ .icon-shape,#chatgpt-mermaid-\_r_avh\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_avh\_ .icon-shape p,#chatgpt-mermaid-\_r_avh\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_avh\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_avh\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_avh\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_avh\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_avh\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_avh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_avh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_avh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_avh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_avh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_avh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_avh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_avh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_avh\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_avh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_avh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_avh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_avh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_avh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_avh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_avh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_avh\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_avh\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_avh\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_avh\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_avh\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_avh\_ .node rect,#chatgpt-mermaid-\_r_avh\_ .node circle,#chatgpt-mermaid-\_r_avh\_ .node ellipse,#chatgpt-mermaid-\_r_avh\_ .node polygon,#chatgpt-mermaid-\_r_avh\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_avh\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_avh\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_avh\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_avh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_avh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Cache-aside clientCache coordinatorInherited PartitionMapNode A: bounded LRUNode B: bounded LRUNode C: bounded LRUAuthoritative CDC SourcePersistent source journalInherited CDC TargetDurable checkpoint andreceiptsCommitted-batchinvalidationIndependent cachereconciliation

The cache nodes are in-memory Python objects, not independent processes or network servers.

The source and CDC target are actual persistent SQLite databases inherited from v0.11.

### **10.5 Capability matrix**

| Capability                         | Implementation status  |
| ---------------------------------- | ---------------------- |
| Per-node bounded entry capacity    | Implemented            |
| LRU eviction                       | Implemented            |
| Explicit admission                 | Implemented            |
| Deterministic clock injection      | Implemented            |
| Absolute TTL                       | Implemented            |
| Negative caching                   | Implemented            |
| Source-history identity            | Implemented            |
| Versioned entries                  | Implemented            |
| Version-aware invalidation         | Implemented            |
| Stale-fill rejection               | Implemented            |
| Deletion resurrection protection   | Global watermark model |
| Deterministic partition routing    | Implemented            |
| Cache-node failure                 | Simulated              |
| Authoritative fallback             | Implemented            |
| Durable invalidation progress      | Inherited CDC target   |
| Duplicate batch validation         | Inherited CDC target   |
| Conflicting batch rejection        | Inherited CDC target   |
| Transaction-position gap rejection | Inherited CDC target   |
| Independent reconciliation         | Implemented            |
| Event-store adapter integration    | Tested                 |
| Concurrent request coalescing      | Not implemented        |
| Distributed locks                  | Theory only            |
| Cache replication                  | Not implemented        |
| Real network distribution          | Not implemented        |
| Redis protocol compatibility       | Not implemented        |

### **10.6 Actual cache fill representation**

```python
@dataclass(frozen=True)
class Fill:
    history: str
    pos: int
    key: str
    value: int | None
```

`None` represents an absent source record.

The source position is the global committed journal head associated with the read, not an independently allocated per-key version.

### **10.7 Actual initialization**

The implementation uses the inherited partition map and a per-node `OrderedDict`.

```python
self.mapping = PartitionMap(nodes)
self.epoch = self.mapping.epoch

self.data = {
    n: OrderedDict()
    for n in self.mapping.shards
}

self.offline = set()
self.stats = Counter()

self.cursor, self.rows = target.state()

if self.cursor[0] != source.history:
    raise ValueError("history mismatch")
```

Each node has its own entry-count capacity.

For three nodes with capacity 1,000, the maximum number of resident cache entries is 3,000.

This does not bound the complete process memory because the inherited CDC target mirror, receipt history and materialized row state can grow independently.

### **10.8 Deterministic clock**

```python
def now(self):
    t = self.clock()

    if not math.isfinite(t) or t < self.last_time:
        raise ValueError("clock")

    self.last_time = t
    return t
```

Injecting the clock allows expiration tests without sleeping.

For a production process-local TTL, a monotonic clock is generally preferable to a wall clock that can move backward.

### **10.9 Atomic source read and version capture**

A critical implementation detail is that the source value and journal head are read inside the same SQLite transaction.

```python
def capture(self, k):
    self.check()
    key(k)

    with tx(self.source.path) as c:
        h = c.execute(
            "SELECT history FROM identity"
        ).fetchone()[0]

        p = c.execute(
            """
            SELECT COALESCE(MAX(pos),0)
            FROM journal
            """
        ).fetchone()[0]

        r = c.execute(
            "SELECT v FROM rows WHERE k=?",
            (k,)
        ).fetchone()

    if h != self.cursor[0]:
        raise ValueError("history mismatch")

    self.stats["loads"] += 1

    return Fill(
        h,
        p,
        k,
        r[0] if r else None
    )
```

Reading the value first and the version in an unrelated transaction could incorrectly label an obsolete value with a newer version.

The inherited transaction helper uses `BEGIN IMMEDIATE`, which simplifies consistency but introduces writer-reservation overhead.

### **10.10 Actual admission and stale-fill protection**

The central admission rule is:

```python
if f.pos < self.cursor[1]:
    self.stats["stale_reject"] += 1
    return False
```

The durable CDC checkpoint acts as a global minimum acceptable version for newly admitted fills.

This is conservative.

An old fill for an unchanged key can be rejected merely because an unrelated transaction advanced the global checkpoint.

That trade-off avoids maintaining a separate unbounded per-key deletion barrier in the cache.

### **10.11 Conflict detection**

When a fill corresponds exactly to the applied CDC checkpoint, its value is checked against the target mirror:

```python
if (
    f.pos == self.cursor[1]
    and f.value != self.rows.get(f.key)
):
    raise ValueError("conflicting version")
```

The implementation also checks an existing cache entry:

```python
old = d.get(f.key)

if old and f.pos < old[0].pos:
    self.stats["stale_reject"] += 1
    return False

if (
    old
    and f.pos == old[0].pos
    and f.value != old[0].value
):
    raise ValueError("conflicting version")
```

These checks assume trusted fill objects generated through the source capture interface.

They do not authenticate arbitrary future-version fills.

### **10.12 Actual LRU eviction**

```python
d[f.key] = (f, t + self.ttl)
d.move_to_end(f.key)

if len(d) > self.capacity:
    d.popitem(last=False)
    self.stats["evictions"] += 1
```

The oldest access-order entry is removed when capacity is exceeded.

Expiration is checked lazily during access. There is no active expiration sweeper.

### **10.13 Actual cache-aside read**

```python
def get(self, k, authoritative=False):
    self.check()
    key(k)

    t = self.now()
    n = self.mapping.route(k).shard
    d = self.data[n]

    if authoritative or n in self.offline:
        self.stats["fallback"] += 1
        return self.capture(k).value

    if k in d:
        f, expiry = d[k]

        if t < expiry:
            d.move_to_end(k)
            self.stats["hits"] += 1
            return f.value

        del d[k]
        self.stats["expired"] += 1

    self.stats["misses"] += 1

    f = self.capture(k)

    if f.pos < self.cursor[1]:
        raise ValueError("source behind checkpoint")

    self.admit(f)

    return f.value
```

A negative cached value is a normal hit if the entry exists and has not expired.

The authoritative bypass does not populate or refresh the cache.

### **10.14 Read state machine**

\#chatgpt-mermaid-\_r_b1k\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b1k\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b1k\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b1k\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b1k\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b1k\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b1k\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b1k\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b1k\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b1k\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b1k\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b1k\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b1k\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b1k\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b1k\_ p{margin:0;}#chatgpt-mermaid-\_r_b1k\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b1k\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b1k\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b1k\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b1k\_ .label text,#chatgpt-mermaid-\_r_b1k\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b1k\_ .node rect,#chatgpt-mermaid-\_r_b1k\_ .node circle,#chatgpt-mermaid-\_r_b1k\_ .node ellipse,#chatgpt-mermaid-\_r_b1k\_ .node polygon,#chatgpt-mermaid-\_r_b1k\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b1k\_ .rough-node .label text,#chatgpt-mermaid-\_r_b1k\_ .node .label text,#chatgpt-mermaid-\_r_b1k\_ .image-shape .label,#chatgpt-mermaid-\_r_b1k\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b1k\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b1k\_ .rough-node .label,#chatgpt-mermaid-\_r_b1k\_ .node .label,#chatgpt-mermaid-\_r_b1k\_ .image-shape .label,#chatgpt-mermaid-\_r_b1k\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b1k\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b1k\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b1k\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b1k\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b1k\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b1k\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b1k\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b1k\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b1k\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_b1k\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b1k\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b1k\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b1k\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b1k\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b1k\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b1k\_ .icon-shape,#chatgpt-mermaid-\_r_b1k\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b1k\_ .icon-shape p,#chatgpt-mermaid-\_r_b1k\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_b1k\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b1k\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b1k\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b1k\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b1k\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b1k\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b1k\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b1k\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b1k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b1k\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b1k\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b1k\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b1k\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b1k\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b1k\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b1k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b1k\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b1k\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b1k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b1k\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b1k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b1k\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b1k\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b1k\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b1k\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b1k\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b1k\_ .node rect,#chatgpt-mermaid-\_r_b1k\_ .node circle,#chatgpt-mermaid-\_r_b1k\_ .node ellipse,#chatgpt-mermaid-\_r_b1k\_ .node polygon,#chatgpt-mermaid-\_r_b1k\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b1k\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b1k\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b1k\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b1k\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b1k\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Get keyValidate history andplacementAuthoritative read or nodeofflineRead sourceCached entry eligiblePromote LRU and returnCapture source value andversionValidate version barrierAdmit and evict if necessaryReturn source valueYesNoYesNo

### **10.15 Actual CDC invalidation**

```python
def apply(self, b, fail=False):
    self.check()

    changed = self.target.apply(
        b,
        fail=fail
    )

    self.cursor, self.rows = self.target.state()

    if changed:
        for k, _, _ in b.changes:
            d = self.data[
                self.mapping.route(k).shard
            ]

            old = d.get(k)

            if old and old[0].pos <= b.pos:
                del d[k]

        self.stats["batches"] += 1

    else:
        self.stats["duplicates"] += 1

    return changed
```

The actual inherited CDC target validates and durably applies the complete transaction before the cache processes its invalidations.

A newer cached fill is preserved when an older transaction invalidation arrives.

### **10.16 Invalidation progress**

```python
def sync(self, limit=100):
    self.check()

    for b in self.source.read(
        self.cursor[1],
        limit
    ):
        self.apply(b)

    return self.cursor[1]
```

The source is read from the inherited target's applied checkpoint.

The target must be exclusively owned by this cache coordination path. Independent external advancement of the target would violate the model's assumptions.

### **10.17 Delete resurrection protection**

Consider this actual supported schedule:

```plaintext
Position 1: A = 100
Reader captures A at position 1.
Position 2: A is deleted.
CDC applies position 2.
Cache invalidates A.
Reader attempts delayed position-1 fill.
Admission rejects it.
```

The watermark remains durable even when the deleted key has no cache entry.

### **10.18 Node failure and recovery**

```python
def fail(self, n):
    self.data[n].clear()
    self.offline.add(n)

def recover(self, n):
    self.data[n].clear()
    self.offline.discard(n)
```

An offline node's keys use authoritative fallback.

Recovery begins with an empty node.

There is no automatic remapping, replica promotion or network-level failure detection.

### **10.19 Actual reconciliation**

```python
def reconcile(self):
    self.check()

    s = self.source.snapshot()
    expected = dict(s.rows)
    t = self.now()

    if s.history != self.cursor[0]:
        raise ValueError("history mismatch")

    return {
        k: (expected.get(k), f.value)
        for d in self.data.values()
        for k, (f, e) in d.items()
        if t < e
        and expected.get(k) != f.value
    }
```

Reconciliation compares live cached entries against a source snapshot.

It does not require every authoritative record to be cached, because cache incompleteness is normal.

### **10.20 Correctness argument and limitations**

Under the model's sequential, trusted-caller assumptions:

1. Source capture associates values with a consistent committed journal position.
2. The CDC target accepts complete compatible transactions in order.
3. The durable checkpoint never moves backward through supported operations.
4. A newly admitted fill cannot precede that checkpoint.
5. An invalidation removes affected cached entries no newer than its transaction.
6. A newer fill cannot be overwritten by an older fill while the newer entry or relevant barrier remains available.

These properties prevent the tested stale-fill and deletion-resurrection schedules.

They do not establish global monotonic reads or linearizable coherence. For example, a newer fill that is ahead of the CDC checkpoint can be evicted, after which an older delayed fill above the checkpoint may still be admitted.

A stronger production design would require durable per-key high-watermarks or equivalent generation and version guarantees.

### **10.21 Failure window after durable CDC commit**

The implementation performs:

```plaintext
Commit target transaction.
Read updated target state.
Invalidate volatile entries.
```

If an exception occurs after the target commit but before volatile invalidation completes, the cache instance must be discarded and reconstructed.

A process restart naturally discards its volatile entries. Continuing to use the same partially updated instance is not guaranteed safe.

Automatic recovery of this failure window remains technical debt.

## **11. Source-code investigation and performance engineering**

### **11.1 Representative Redis source-code map**

The following paths are useful investigation entry points:

```plaintext
redis/src/
├── server.c
├── networking.c
├── ae.c
├── io_threads.c
├── db.c
├── dict.c
├── expire.c
├── evict.c
├── object.c
├── t_string.c
├── t_hash.c
├── t_zset.c
├── replication.c
├── cluster.c
├── sentinel.c
├── rdb.c
├── aof.c
└── scripting.c
```

Exact paths and module boundaries vary by Redis release.

Upstream repositories were not downloaded, compiled or traced during this lesson.

### **11.2 Conceptual Redis GET call flow**

```plaintext
Socket readable
    → Read client input
    → Parse RESP command
    → Resolve command
    → Check permissions
    → Lookup key
    → Evaluate expiration
    → Retrieve object
    → Encode response
    → Queue network output
```

For source investigation, trace where expiration, access statistics, eviction metadata and replication interactions occur.

### **11.3 BankDDS actual complexity**

| Operation           | Approximate complexity                       |
| ------------------- | -------------------------------------------- |
| Bucket routing      | Expected constant time with fixed placement  |
| Cache hit           | Expected \\(O(1)\\)                          |
| LRU promotion       | \\(O(1)\\)                                   |
| LRU eviction        | \\(O(1)\\)                                   |
| Source capture      | Indexed row lookup plus transaction overhead |
| Cache admission     | Expected \\(O(1)\\)                          |
| Batch invalidation  | \\(O(m)\\) cache operations                  |
| Target state reload | \\(O(N)\\) materialization                   |
| Reconciliation      | \\(O(N+C)\\)                                 |
| Node failure        | \\(O(C_n)\\) entry removal                   |

Here \\(m\\) is the number of changes in a transaction, \\(N\\) is the target row count, and \\(C\\) is the number of cache entries.

A significant limitation is that every CDC application reloads the entire target state.

This makes the educational implementation unsuitable for high-volume production invalidation.

### **11.4 Serialization cost model**

\\[ L\_{total}=L\_{serialize}+L\_{network} +L\_{server}+L\_{deserialize} \\]

A distributed cache can be slower than an indexed database lookup when:

- The cached value is very large.
- Serialization dominates processing.
- The cache is geographically distant.
- The database query is already inexpensive.
- Cache contention or queueing is severe.

### **11.5 Cache performance optimization matrix**

| Bottleneck                | Optimization                                |
| ------------------------- | ------------------------------------------- |
| Network round trips       | Pipelining, L1 cache                        |
| Large values              | Payload reduction, compression              |
| Hot keys                  | Local caching, controlled replication       |
| Excessive eviction        | Better admission, capacity increase         |
| High fragmentation        | Memory and allocator investigation          |
| Stampede                  | Single-flight, TTL jitter                   |
| Expensive misses          | Query optimization, refresh-ahead           |
| Invalidation lag          | Consumer capacity and partition tuning      |
| Full-state reconciliation | Partitioned comparison                      |
| Full target reload        | Incremental checkpoint and metadata updates |
| Cold restart              | Controlled popularity-based warming         |

### **11.6 Cost-performance trade-off**

Assume a workload generates 100,000 reads/s.

Without caching, the database must support the entire workload.

At a 98% hit ratio, the normal database read workload falls to approximately 2,000 reads/s.

However, the database may still require additional failover capacity, load shedding or a degraded operating mode to survive a cache outage.

The cheapest steady-state design is not necessarily the most resilient design.

## **12. Observability, diagnostics and capacity planning**

### **12.1 Operational metrics**

```plaintext
cache_requests_total
cache_hits_total
cache_misses_total
cache_negative_hits_total
cache_evictions_total
cache_expirations_total
cache_admission_rejections_total
cache_stale_fill_rejections_total
cache_conflicting_versions_total
cache_backend_loads_total
cache_fallback_requests_total

cache_entries
cache_memory_bytes
cache_capacity_bytes
cache_inflight_loads
cache_request_duration_seconds
cache_backend_load_duration_seconds

cache_invalidation_checkpoint
cache_invalidation_lag_seconds
cache_reconciliation_mismatches
cache_node_available
```

These are proposed production instrumentation contracts.

BankDDS implements a local `Counter` for selected operations, not a Prometheus exporter.

### **12.2 Representative monitoring dashboard**

### **Banking cache operations**

Synthetic telemetry

Hit ratio

# **97.4%**

Cache p99 latency

# **2.8 ms**

Memory utilization

# **78%**

Invalidation lag

# **4.2 s**

Backend requests/s

# **2,600**

Stale fills rejected/min

# **38**

70%77.5%85%92.5%100%10:0010:0510:1010:1510:2010:2510:30

Illustrative cache-node outage followed by gradual warm-up.

### **12.3 Redis diagnostic commands**

```redis
INFO stats
INFO memory
INFO clients
INFO replication
INFO persistence
INFO commandstats
SLOWLOG GET 20
LATENCY DOCTOR
CLUSTER INFO
CLUSTER NODES
```

Some commands require appropriate configuration, permissions or deployment modes.

Avoid running expensive keyspace inspection operations indiscriminately against production systems.

### **12.4 Prometheus hit ratio**

```promql
sum(rate(cache_hits_total[5m]))
/
sum(rate(cache_requests_total[5m]))
```

A zero-request interval should be treated as unavailable or undefined rather than automatically reporting perfect effectiveness.

### **12.5 Backend amplification**

```promql
sum(rate(cache_backend_loads_total[5m]))
/
sum(rate(cache_misses_total[5m]))
```

A ratio below one can indicate effective coalescing, while a ratio above one may indicate retries or multiple backend operations per miss.

The counters must describe compatible request populations.

### **12.6 OpenTelemetry architecture**

\#chatgpt-mermaid-\_r_b42\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b42\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b42\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b42\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b42\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b42\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b42\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b42\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b42\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b42\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b42\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b42\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b42\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b42\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b42\_ p{margin:0;}#chatgpt-mermaid-\_r_b42\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b42\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b42\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b42\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b42\_ .label text,#chatgpt-mermaid-\_r_b42\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b42\_ .node rect,#chatgpt-mermaid-\_r_b42\_ .node circle,#chatgpt-mermaid-\_r_b42\_ .node ellipse,#chatgpt-mermaid-\_r_b42\_ .node polygon,#chatgpt-mermaid-\_r_b42\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b42\_ .rough-node .label text,#chatgpt-mermaid-\_r_b42\_ .node .label text,#chatgpt-mermaid-\_r_b42\_ .image-shape .label,#chatgpt-mermaid-\_r_b42\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b42\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b42\_ .rough-node .label,#chatgpt-mermaid-\_r_b42\_ .node .label,#chatgpt-mermaid-\_r_b42\_ .image-shape .label,#chatgpt-mermaid-\_r_b42\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b42\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b42\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b42\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b42\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b42\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b42\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b42\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b42\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b42\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_b42\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b42\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b42\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b42\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b42\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b42\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b42\_ .icon-shape,#chatgpt-mermaid-\_r_b42\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b42\_ .icon-shape p,#chatgpt-mermaid-\_r_b42\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_b42\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b42\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b42\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b42\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b42\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b42\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b42\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b42\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b42\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b42\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b42\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b42\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b42\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b42\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b42\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b42\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b42\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b42\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b42\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b42\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b42\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b42\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b42\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b42\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b42\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b42\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b42\_ .node rect,#chatgpt-mermaid-\_r_b42\_ .node circle,#chatgpt-mermaid-\_r_b42\_ .node ellipse,#chatgpt-mermaid-\_r_b42\_ .node polygon,#chatgpt-mermaid-\_r_b42\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b42\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b42\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b42\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b42\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b42\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}HTTP requestCache lookup spanCache hitCache missDatabase load spanCache admission spanCDC consumerInvalidation spanTelemetry collector

Useful attributes include cache layer, outcome, operation, payload size class, source type and invalidation result.

Avoid raw customer IDs, account balances and sensitive cache values in metrics and ordinary tracing attributes.

### **12.7 Failure capacity planning**

Assume 80,000 incoming reads/s, 95% cache hit ratio and database capacity of 15,000 reads/s.

Normal database traffic:

\\[ 80000(1-0.95)=4000/s \\]

During complete cache failure:

\\[ 80000/s \\]

The database can serve only:

\\[ \frac{15000}{80000}=18.75\\% \\]

of incoming demand at the assumed capacity.

The architecture needs explicit traffic prioritization, load shedding, rate limiting and controlled recovery rather than unrestricted fallback.

## **13. Enterprise banking scenarios**

### **13.1 Data classification and caching policy**

| Data class                    | Illustrative TTL  | Consistency requirement           |
| ----------------------------- | ----------------- | --------------------------------- |
| Country codes                 | 24 hours          | Eventual                          |
| Bank branch metadata          | 1 hour            | Eventual                          |
| Customer display profile      | 2 minutes         | Version-aware                     |
| Product descriptions          | 10 minutes        | Eventual                          |
| Payment status                | 5–30 seconds      | Lifecycle-aware                   |
| Account balance display       | Short or bypass   | Explicit freshness                |
| Available funds authorization | No ordinary cache | Authoritative transaction         |
| Fraud features                | Seconds           | Event-time and freshness contract |
| Sanctions decisions           | Policy-dependent  | Strict governed freshness         |
| Session metadata              | Session-dependent | Security-aware invalidation       |

These TTLs are illustrative architecture choices, not regulatory requirements.

### **13.2 Account balance display versus authorization**

Customer dashboard

# **SGD 1,000**

Cached balance, observed 15 seconds ago

Suitable only under an explicit display freshness contract.

Authoritative available funds

# **SGD 600**

After a newly committed reservation

Authorization must use the authoritative concurrency-controlled state.

A payment of SGD 800 must not be approved merely because the cached display balance is SGD 1,000.

### **13.3 Payment status**

Payment statuses may follow a state machine:

\#chatgpt-mermaid-\_r_b4j\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b4j\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b4j\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b4j\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b4j\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b4j\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b4j\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b4j\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b4j\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b4j\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b4j\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b4j\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b4j\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b4j\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b4j\_ p{margin:0;}#chatgpt-mermaid-\_r_b4j\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b4j\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b4j\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b4j\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b4j\_ .label text,#chatgpt-mermaid-\_r_b4j\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b4j\_ .node rect,#chatgpt-mermaid-\_r_b4j\_ .node circle,#chatgpt-mermaid-\_r_b4j\_ .node ellipse,#chatgpt-mermaid-\_r_b4j\_ .node polygon,#chatgpt-mermaid-\_r_b4j\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b4j\_ .rough-node .label text,#chatgpt-mermaid-\_r_b4j\_ .node .label text,#chatgpt-mermaid-\_r_b4j\_ .image-shape .label,#chatgpt-mermaid-\_r_b4j\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b4j\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b4j\_ .rough-node .label,#chatgpt-mermaid-\_r_b4j\_ .node .label,#chatgpt-mermaid-\_r_b4j\_ .image-shape .label,#chatgpt-mermaid-\_r_b4j\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b4j\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b4j\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b4j\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b4j\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b4j\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b4j\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b4j\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b4j\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b4j\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_b4j\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b4j\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b4j\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b4j\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b4j\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b4j\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b4j\_ .icon-shape,#chatgpt-mermaid-\_r_b4j\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b4j\_ .icon-shape p,#chatgpt-mermaid-\_r_b4j\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_b4j\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b4j\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b4j\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b4j\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b4j\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b4j\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b4j\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b4j\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b4j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b4j\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b4j\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b4j\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b4j\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b4j\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b4j\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b4j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b4j\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b4j\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b4j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b4j\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b4j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b4j\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b4j\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b4j\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b4j\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b4j\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b4j\_ .node rect,#chatgpt-mermaid-\_r_b4j\_ .node circle,#chatgpt-mermaid-\_r_b4j\_ .node ellipse,#chatgpt-mermaid-\_r_b4j\_ .node polygon,#chatgpt-mermaid-\_r_b4j\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b4j\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b4j\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b4j\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b4j\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b4j\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ReceivedAuthorizedPostedSettledRejectedCancelled

A delayed cache fill must not regress a settled payment to an earlier status.

However, legitimate reversals and compensating transactions should be represented explicitly rather than assuming every business status is numerically increasing.

### **13.4 Exchange rates**

Cached exchange rates should include:

```json
{
  "currencyPair": "USD/SGD",
  "rateVersion": 10542,
  "rate": "1.350000",
  "effectiveTime": "source-defined",
  "validUntil": "source-defined",
  "source": "approved-rate-provider"
}
```

A displayed indicative rate and a legally binding execution rate may require different consistency and validity contracts.

### **13.5 Fraud features**

Cached features can include recent transaction counts, merchant risk categories and customer behavioral aggregates.

The feature pipeline must distinguish event time from processing time and account for duplicate events and delayed invalidations.

A stale feature should not silently be treated as a current authoritative risk assessment.

### **13.6 Session management**

Session caching introduces security-specific requirements:

| Risk                            | Control                                   |
| ------------------------------- | ----------------------------------------- |
| Revoked session remains cached  | Revocation propagation and short validity |
| Privilege changes not reflected | Authorization versioning                  |
| Cross-tenant key collision      | Tenant-scoped keys                        |
| Sensitive session data exposure | Encryption and access control             |
| Session loss during failover    | Explicit session recovery policy          |
| Cached token beyond expiry      | Enforce original token validity           |

Cache TTL must never extend the validity of an expired authentication token.

### **13.7 Tenant isolation**

Representative key namespace:

```plaintext
banking:prod:tenant-42:customer:1001:v3
```

A namespace helps avoid accidental collisions but is not an authorization boundary by itself.

Enforce tenant identity, permissions and resource isolation separately.

### **13.8 End-of-day cache pressure**

An end-of-day workload may read millions of historical records that are rarely reused.

If every result is admitted to an LRU cache, the scan can evict active customer profiles and payment status entries.

Possible controls include admission filtering, dedicated analytical caches, separate resource pools and bypassing the cache for one-time scans.

### **13.9 Cache outage and disaster recovery**

\#chatgpt-mermaid-\_r_b53\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b53\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b53\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b53\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b53\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b53\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b53\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b53\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b53\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b53\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b53\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b53\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b53\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b53\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b53\_ p{margin:0;}#chatgpt-mermaid-\_r_b53\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b53\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b53\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b53\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b53\_ .label text,#chatgpt-mermaid-\_r_b53\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b53\_ .node rect,#chatgpt-mermaid-\_r_b53\_ .node circle,#chatgpt-mermaid-\_r_b53\_ .node ellipse,#chatgpt-mermaid-\_r_b53\_ .node polygon,#chatgpt-mermaid-\_r_b53\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b53\_ .rough-node .label text,#chatgpt-mermaid-\_r_b53\_ .node .label text,#chatgpt-mermaid-\_r_b53\_ .image-shape .label,#chatgpt-mermaid-\_r_b53\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b53\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b53\_ .rough-node .label,#chatgpt-mermaid-\_r_b53\_ .node .label,#chatgpt-mermaid-\_r_b53\_ .image-shape .label,#chatgpt-mermaid-\_r_b53\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b53\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b53\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b53\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b53\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b53\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b53\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b53\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b53\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b53\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_b53\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b53\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b53\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b53\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b53\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b53\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b53\_ .icon-shape,#chatgpt-mermaid-\_r_b53\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b53\_ .icon-shape p,#chatgpt-mermaid-\_r_b53\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_b53\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b53\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b53\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b53\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b53\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b53\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b53\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b53\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b53\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b53\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b53\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b53\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b53\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b53\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b53\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b53\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b53\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b53\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b53\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b53\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b53\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b53\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b53\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b53\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b53\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b53\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b53\_ .node rect,#chatgpt-mermaid-\_r_b53\_ .node circle,#chatgpt-mermaid-\_r_b53\_ .node ellipse,#chatgpt-mermaid-\_r_b53\_ .node polygon,#chatgpt-mermaid-\_r_b53\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b53\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b53\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b53\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b53\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b53\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Cache outageOpen circuit breakerClassify incoming requestsCritical authoritativeoperationsNoncritical read operationsReserved database capacityRate limit or permitteddegraded responseRestore cache nodesControlled warm-upValidate invalidation historyResume normal routing

A cache disaster-recovery plan should not blindly restore old cached financial state without validating source history.

## **14. Practical laboratories and actual regression testing**

### **14.1 Laboratory setup**

Download BankDDS v0.12.

```bash
unzip bankdds_v12.zip -d bankdds_v12
cd bankdds_v12

python3 -m unittest -v
```

The package uses Python and SQLite from the standard library, together with the inherited POSIX-compatible storage implementation.

### **14.2 Lab A — Initialize the cache cluster**

```python
from cdc import Source, Target
from caching import Cache

source = Source("source.db")
target = Target("target.db")

target.bootstrap(source.snapshot())

clock = [0]

cache = Cache(
    source,
    target,
    nodes=["A", "B", "C"],
    capacity=100,
    ttl=30,
    clock=lambda: clock[0]
)
```

Use fresh database files for these examples.

### **14.3 Lab B — Cache hit and miss**

```python
source.mutate(
    "initialize",
    [("account:A", 10000)]
)

assert cache.get("account:A") == 10000
assert cache.get("account:A") == 10000

print(cache.stats)
```

The first access loads the authoritative source. The second access is a cache hit.

### **14.4 Lab C — TTL expiration**

```python
source.mutate(
    "update-A",
    [("account:A", 7500)]
)

assert cache.get("account:A") == 10000

clock[0] = 30

assert cache.get("account:A") == 7500
```

This demonstrates that the cached value can remain stale before expiration or invalidation.

### **14.5 Lab D — CDC invalidation**

```python
source.mutate(
    "update-A-again",
    [("account:A", 6000)]
)

cache.sync()

assert cache.get("account:A") == 6000
```

The complete CDC journal is consumed from the persistent target checkpoint.

### **14.6 Lab E — Negative caching**

```python
assert cache.get("account:missing") is None
assert cache.get("account:missing") is None
```

The second request is a negative cache hit.

### **14.7 Lab F — Delayed stale fill**

```python
old_fill = cache.capture("account:A")

source.mutate(
    "new-balance",
    [("account:A", 5000)]
)

cache.sync()

assert cache.admit(old_fill) is False
assert cache.get("account:A") == 5000
```

The global applied watermark rejects the delayed fill.

### **14.8 Lab G — Delete resurrection**

```python
old_fill = cache.capture("account:A")

source.mutate(
    "delete-A",
    [("account:A", None)]
)

cache.sync()

assert cache.admit(old_fill) is False
assert cache.get("account:A") is None
```

Deletion is used here to demonstrate cache semantics, not to model real account closure.

### **14.9 Lab H — Duplicate invalidation**

```python
source.mutate(
    "new-record",
    [("account:B", 100)]
)

batch = source.read(cache.cursor[1])[0]

assert cache.apply(batch) is True
assert cache.apply(batch) is False
```

The inherited target receipt identifies the identical duplicate.

### **14.10 Lab I — Conflicting invalidation**

```python
from dataclasses import replace

conflict = replace(
    batch,
    changes=(("account:B", None, 999),)
)

try:
    cache.apply(conflict)
except ValueError as error:
    print(error)
```

The inherited target rejects the conflicting transaction fingerprint.

### **14.11 Lab J — Node failure**

```python
node = cache.mapping.route(
    "account:B"
).shard

cache.fail(node)

source.mutate(
    "update-B",
    [("account:B", 200)]
)

assert cache.get("account:B") == 200

cache.recover(node)
```

The offline node's cache entries are discarded, and reads use authoritative fallback.

### **14.12 Lab K — Authoritative bypass**

```python
balance = cache.get(
    "account:B",
    authoritative=True
)
```

This reads the source rather than returning a cached value.

It is still not an authorization-and-reservation transaction.

### **14.13 Lab L — Reconciliation**

```python
cache.get("account:B")

source.mutate(
    "another-update",
    [("account:B", 300)]
)

print(cache.reconcile())
```

Expected when the old value remains cached:

```python
{"account:B": (300, 200)}
```

After synchronization:

```python
cache.sync()

assert cache.reconcile() == {}
```

### **14.14 Lab M — Persistent checkpoint recovery**

```python
reopened_target = Target("target.db")

reopened_cache = Cache(
    source,
    reopened_target,
    ["A", "B", "C"],
    capacity=100,
    ttl=30,
    clock=lambda: clock[0]
)

print(reopened_cache.cursor)
```

The durable CDC checkpoint is recovered.

The cache itself begins empty.

### **14.15 Lab N — Event-store integration**

```python
from event_store import EventStore
from cdc import import_events

events = EventStore("events.db")

events.append(
    "ACCOUNT-X",
    0,
    "command-001",
    [
        ("event-001", "deposit", 10000)
    ]
)

event_source = Source("event-source.db")
event_target = Target("event-target.db")

event_target.bootstrap(
    event_source.snapshot()
)

event_cache = Cache(
    event_source,
    event_target,
    ["A", "B"],
    100,
    30,
    lambda: 0
)

import_events(events, event_source)

event_cache.sync()

assert event_cache.get("ACCOUNT-X") == 10000
```

This connects the actual inherited event-store adapter to the new cache implementation.

### **14.16 Actual regression results**

All 20 new tests passed.

| Test                    | Verified behavior                          | Result |
| ----------------------- | ------------------------------------------ | ------ |
| `test_hit`              | Repeated access avoids another source load | Pass   |
| `test_expiry`           | Deterministic TTL expiration               | Pass   |
| `test_lru`              | LRU promotion and bounded eviction         | Pass   |
| `test_negative`         | Cached absence                             | Pass   |
| `test_invalidation`     | CDC-driven invalidation                    | Pass   |
| `test_duplicate`        | Identical batch replay                     | Pass   |
| `test_conflict`         | Conflicting batch rejection                | Pass   |
| `test_stale_fill`       | Delayed fill rejection                     | Pass   |
| `test_delete`           | Delete resurrection prevention             | Pass   |
| `test_history`          | Incompatible fill history rejected         | Pass   |
| `test_failure`          | Node failure and fallback                  | Pass   |
| `test_reconcile`        | Stale value detection and repair           | Pass   |
| `test_restart`          | Persistent checkpoint reopening            | Pass   |
| `test_batch_rollback`   | Atomic CDC batch rollback                  | Pass   |
| `test_newer_fill`       | Newer fill survives older invalidation     | Pass   |
| `test_version_conflict` | Same-version conflict rejected             | Pass   |
| `test_authoritative`    | Explicit cache bypass                      | Pass   |
| `test_partition`        | Multi-node bounded capacity                | Pass   |
| `test_gap`              | Missing CDC predecessor rejected           | Pass   |
| `test_event_adapter`    | Actual event-store integration             | Pass   |

Actual complete regression output:

```plaintext
----------------------------------------------------------------------
Ran 177 tests in 7.024s

OK
```

The 157 inherited tests include the existing storage, secondary-index and distributed-query regression cases.

Those inherited interfaces remain unchanged. No new cache-specific storage or query-engine adapter was introduced.

### **14.17 Extended laboratory roadmap**

| Laboratory                                   | Status   |
| -------------------------------------------- | -------- |
| 20 new cache regression cases                | Executed |
| Complete inherited regression suite          | Executed |
| Concurrent single-flight implementation      | Proposed |
| Deterministic stampede load simulation       | Proposed |
| Redis Lua versioned invalidation             | Proposed |
| Redis Cluster resharding                     | Proposed |
| Network partition and failover               | Proposed |
| Process termination after checkpoint commit  | Proposed |
| Cache barrier eviction                       | Proposed |
| Source-history rotation                      | Proposed |
| L1 invalidation across application processes | Proposed |
| Azure Managed Redis deployment               | Proposed |
| ASP.NET Core HybridCache integration         | Proposed |
| Zipf workload benchmarking                   | Proposed |
| Banking cache-outage load shedding           | Proposed |

The executed tests validate educational behavior. Their runtime is not a production cache-throughput benchmark.

## **15. Production readiness, recovery runbooks and architecture decisions**

### **15.1 Engineering decision matrix**

| Requirement                    | Preferred architecture                |
| ------------------------------ | ------------------------------------- |
| Lowest process-local latency   | L1 memory cache                       |
| Shared application cache       | Redis or equivalent L2                |
| Simple disposable object cache | Memcached                             |
| L1/L2 application abstraction  | HybridCache                           |
| Frequent repeated misses       | Single-flight and negative caching    |
| High workload skew             | Frequency-aware admission             |
| Reliable business invalidation | Transactional outbox                  |
| Multi-writer row invalidation  | CDC                                   |
| Stale-fill prevention          | Version-aware conditional admission   |
| Delete resurrection prevention | Durable tombstones or safe watermarks |
| Financial authorization        | Authoritative transaction             |
| Cache outage resilience        | Reserved capacity and load shedding   |
| Source-history recovery        | Generation-aware rebuild              |

### **15.2 Runbook — cache outage**

\#chatgpt-mermaid-\_r_b8k\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b8k\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b8k\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b8k\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b8k\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b8k\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b8k\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b8k\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b8k\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b8k\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b8k\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b8k\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b8k\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b8k\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b8k\_ p{margin:0;}#chatgpt-mermaid-\_r_b8k\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b8k\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b8k\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b8k\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b8k\_ .label text,#chatgpt-mermaid-\_r_b8k\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b8k\_ .node rect,#chatgpt-mermaid-\_r_b8k\_ .node circle,#chatgpt-mermaid-\_r_b8k\_ .node ellipse,#chatgpt-mermaid-\_r_b8k\_ .node polygon,#chatgpt-mermaid-\_r_b8k\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b8k\_ .rough-node .label text,#chatgpt-mermaid-\_r_b8k\_ .node .label text,#chatgpt-mermaid-\_r_b8k\_ .image-shape .label,#chatgpt-mermaid-\_r_b8k\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b8k\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b8k\_ .rough-node .label,#chatgpt-mermaid-\_r_b8k\_ .node .label,#chatgpt-mermaid-\_r_b8k\_ .image-shape .label,#chatgpt-mermaid-\_r_b8k\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b8k\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b8k\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b8k\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b8k\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b8k\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b8k\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b8k\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b8k\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b8k\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_b8k\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b8k\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b8k\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b8k\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b8k\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b8k\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b8k\_ .icon-shape,#chatgpt-mermaid-\_r_b8k\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b8k\_ .icon-shape p,#chatgpt-mermaid-\_r_b8k\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_b8k\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b8k\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b8k\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b8k\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b8k\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b8k\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b8k\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b8k\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b8k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b8k\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b8k\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b8k\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b8k\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b8k\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b8k\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b8k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b8k\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b8k\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b8k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b8k\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b8k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b8k\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b8k\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b8k\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b8k\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b8k\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b8k\_ .node rect,#chatgpt-mermaid-\_r_b8k\_ .node circle,#chatgpt-mermaid-\_r_b8k\_ .node ellipse,#chatgpt-mermaid-\_r_b8k\_ .node polygon,#chatgpt-mermaid-\_r_b8k\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b8k\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b8k\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b8k\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b8k\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b8k\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Cache availability alertVerify network and nodehealthOpen circuit breaker ifnecessaryProtect database capacityPrioritize critical operationsRecover cache serviceValidate source historyControlled cache warm-upMonitor backendconvergenceRestore normal traffic

Do not allow unlimited fallback traffic to overwhelm the authoritative database.

### **15.3 Runbook — cache stampede**

Identify the affected key population and measure concurrent backend loads.

Enable or strengthen request coalescing, apply rate limits and distribute expiration times.

If appropriate, temporarily serve explicitly permitted stale data while refreshing.

Do not apply stale-serving policies to workloads that require authoritative current state.

### **15.4 Runbook — invalidation lag**

| Step | Action                                      |
| ---- | ------------------------------------------- |
| 1    | Compare source and invalidation checkpoints |
| 2    | Measure capture and consumer lag            |
| 3    | Identify blocked or poisoned transactions   |
| 4    | Validate retained source history            |
| 5    | Bypass cache for affected critical reads    |
| 6    | Restore safe processing capacity            |
| 7    | Reconcile cached values                     |
| 8    | Resume normal freshness policy              |

### **15.5 Runbook — conflicting cache versions**

When the same history and version are associated with different payloads, quarantine the affected key or ordering domain.

Preserve both payloads, validate the source version contract and determine whether the cause is serialization, unauthorized mutation, source divergence or incorrect routing.

Rebuild from trusted authoritative state rather than selecting the latest arrival.

### **15.6 Runbook — memory exhaustion**

Investigate logical cache memory, resident memory, fragmentation, big keys, eviction rates, persistence overhead and replication buffers.

Possible actions include reducing admission, removing obsolete key generations, isolating workloads or increasing capacity.

Avoid uncontrolled full-cache deletion because it can trigger a database outage through cold-cache amplification.

### **15.7 Architecture decision records**

Continuing the Lesson 55 ADR register:

| ADR         | Decision                                                |
| ----------- | ------------------------------------------------------- |
| ADR-DDS-095 | Treat application cache as derived state                |
| ADR-DDS-096 | Use cache-aside with authoritative fallback             |
| ADR-DDS-097 | Bound per-node cache entry capacity                     |
| ADR-DDS-098 | Use deterministic partition routing                     |
| ADR-DDS-099 | Associate fills with source history and version         |
| ADR-DDS-100 | Use CDC checkpoint as conservative admission barrier    |
| ADR-DDS-101 | Preserve newer fills during older invalidations         |
| ADR-DDS-102 | Reuse persistent CDC transaction receipts               |
| ADR-DDS-103 | Discard volatile entries during recovery                |
| ADR-DDS-104 | Keep financial authorization authoritative              |
| ADR-DDS-105 | Independently reconcile cache contents                  |
| ADR-DDS-106 | Explicitly model rather than claim network distribution |

#### **ADR-DDS-100 — Global admission watermark**

**Context:** A delayed fill can recreate obsolete or deleted data after invalidation.

**Decision:** Reject newly admitted fills older than the durable CDC checkpoint.

**Consequences:** The barrier survives cache eviction and restart through the inherited target.

**Trade-off:** Unrelated source changes can reject otherwise valid fills. Fills newer than the checkpoint require additional ordering protection for stronger monotonic guarantees.

#### **ADR-DDS-103 — Volatile cache recovery**

**Context:** Atomically updating a persistent CDC checkpoint and independent cache state is difficult.

**Decision:** Keep cache entries volatile and reconstruct an empty cache after failure.

**Consequences:** Restart cannot preserve obsolete resident entries.

**Trade-off:** Cold-cache recovery increases authoritative load, and an in-process exception after target commit requires explicit cache disposal.

### **15.8 Risk register**

| Risk ID     | Risk                           | Severity | Required control                  |
| ----------- | ------------------------------ | -------- | --------------------------------- |
| DDS-R056-01 | Stale financial authorization  | Critical | Authoritative transaction         |
| DDS-R056-02 | Delayed stale fill             | Critical | Version-aware admission           |
| DDS-R056-03 | Delete resurrection            | High     | Durable ordering barrier          |
| DDS-R056-04 | Source-history divergence      | Critical | History lifecycle management      |
| DDS-R056-05 | Lost invalidation              | High     | Durable replay and reconciliation |
| DDS-R056-06 | Checkpoint/cache inconsistency | Critical | Recovery protocol                 |
| DDS-R056-07 | Cache stampede                 | High     | Single-flight and rate limiting   |
| DDS-R056-08 | Complete cache outage          | Critical | Database protection               |
| DDS-R056-09 | Hot-key overload               | High     | Workload-aware architecture       |
| DDS-R056-10 | Memory exhaustion              | High     | Capacity and admission controls   |
| DDS-R056-11 | Cross-tenant data exposure     | Critical | Tenant authorization              |
| DDS-R056-12 | Session revocation delay       | Critical | Security-aware invalidation       |
| DDS-R056-13 | Obsolete lease holder writes   | Critical | Resource fencing                  |
| DDS-R056-14 | Stale replica fills            | High     | Authoritative version contract    |
| DDS-R056-15 | Cache poisoning                | Critical | Trusted loaders and validation    |
| DDS-R056-16 | Cold-start database overload   | High     | Controlled warm-up                |
| DDS-R056-17 | L1/L2 divergence               | High     | Multilevel coherence protocol     |
| DDS-R056-18 | Same-version payload conflict  | Critical | Conflict rejection                |

### **15.9 Technical debt register**

Continuing from DDS-TD255:

| ID        | Outstanding capability                                        | Priority |
| --------- | ------------------------------------------------------------- | -------- |
| DDS-TD256 | Actual concurrent single-flight loading                       | High     |
| DDS-TD257 | Deterministic stampede simulation                             | High     |
| DDS-TD258 | Network-distributed cache nodes                               | High     |
| DDS-TD259 | Cache replication and failover                                | High     |
| DDS-TD260 | Durable per-key version barriers                              | Critical |
| DDS-TD261 | Stronger monotonic-read protection                            | Critical |
| DDS-TD262 | Authenticated cache fill envelopes                            | Critical |
| DDS-TD263 | Automatic recovery after checkpoint/invalidation interruption | Critical |
| DDS-TD264 | Incremental target-state updates                              | High     |
| DDS-TD265 | Byte-based capacity accounting                                | High     |
| DDS-TD266 | Active expiration processing                                  | Medium   |
| DDS-TD267 | Negative-cache-specific TTL                                   | Medium   |
| DDS-TD268 | TTL jitter and refresh-ahead                                  | High     |
| DDS-TD269 | LFU and TinyLFU admission                                     | Medium   |
| DDS-TD270 | Online cache resharding                                       | High     |
| DDS-TD271 | Source-history rotation protocol                              | Critical |
| DDS-TD272 | Distributed fencing integration                               | Critical |
| DDS-TD273 | Cache circuit breaker                                         | High     |
| DDS-TD274 | Authoritative fallback rate limiting                          | Critical |
| DDS-TD275 | Cache warming scheduler                                       | High     |
| DDS-TD276 | Multilevel L1/L2 invalidation                                 | High     |
| DDS-TD277 | Redis-compatible adapter                                      | High     |
| DDS-TD278 | Native .NET integration                                       | High     |
| DDS-TD279 | Prometheus and OpenTelemetry exporters                        | High     |
| DDS-TD280 | Concurrent and process-crash testing                          | Critical |
| DDS-TD281 | Cache throughput and latency benchmarks                       | High     |
| DDS-TD282 | Tenant isolation and security enforcement                     | Critical |
| DDS-TD283 | Financial authorization integration                           | Critical |

Inherited technical debt remains outstanding unless explicitly resolved.

### **15.10 Production readiness checklist**

### **Production caching readiness**

0/24

Define authoritative source and cache consistency contract

Classify cached data by business criticality

Establish source-history and version semantics

Prevent delayed stale fills

Prevent deletion resurrection

Handle duplicate and conflicting invalidations

Persist recoverable invalidation progress

Define checkpoint/cache interruption recovery

Bound memory and entry capacity

Choose appropriate admission and eviction policies

Implement absolute freshness limits

Protect against cache stampedes

Control authoritative fallback traffic

Implement cache outage load shedding

Validate cache-node failover behavior

Protect version barriers from unsafe eviction

Establish L1/L2 coherence

Enforce tenant isolation and authorization

Monitor cache latency and backend amplification

Monitor CDC invalidation lag

Reconcile cache state independently

Test concurrent and process-crash recovery

Validate cold-start and warm-up capacity

Keep financial authorization authoritative

Copy checklist

## **16. References, implementation summary and next milestone**

### **16.1 Foundational literature**

| Reference                                          | Contribution                                   |
| -------------------------------------------------- | ---------------------------------------------- |
| Designing Data-Intensive Applications              | Derived data, replication and consistency      |
| ARC: A Self-Tuning, Low Overhead Replacement Cache | Adaptive eviction                              |
| TinyLFU: A Highly Efficient Cache Admission Policy | Frequency-aware admission                      |
| Optimal Probabilistic Cache Stampede Prevention    | Early refresh                                  |
| The Tail at Scale                                  | Distributed latency amplification              |
| Scaling Memcache at Facebook                       | Large-scale cache architecture and consistency |

### **16.2 Official documentation and source repositories**

| Technology          | Reference                                                                                                                  |
| ------------------- | -------------------------------------------------------------------------------------------------------------------------- |
| Redis               | [Official documentation](https://redis.io/docs/latest/?utm_source=chatgpt.com)                                             |
| Redis               | [Eviction policies](https://redis.io/docs/latest/develop/reference/eviction/?utm_source=chatgpt.com)                       |
| Redis               | [Cluster specification](https://redis.io/docs/latest/operate/oss_and_stack/reference/cluster-spec/?utm_source=chatgpt.com) |
| Redis               | [Persistence](https://redis.io/docs/latest/operate/oss_and_stack/management/persistence/?utm_source=chatgpt.com)           |
| Redis               | [Source repository](https://github.com/redis/redis?utm_source=chatgpt.com)                                                 |
| Valkey              | [Official documentation](https://valkey.io/topics/?utm_source=chatgpt.com)                                                 |
| Valkey              | [Source repository](https://github.com/valkey-io/valkey?utm_source=chatgpt.com)                                            |
| Memcached           | [Official documentation](https://docs.memcached.org/?utm_source=chatgpt.com)                                               |
| Hazelcast           | [Documentation](https://docs.hazelcast.com/?utm_source=chatgpt.com)                                                        |
| Apache Ignite       | [Documentation](https://ignite.apache.org/docs/latest/?utm_source=chatgpt.com)                                             |
| ASP.NET Core        | [Caching overview](https://learn.microsoft.com/en-us/aspnet/core/performance/caching/overview?utm_source=chatgpt.com)      |
| .NET                | [HybridCache](https://learn.microsoft.com/en-us/aspnet/core/performance/caching/hybrid?utm_source=chatgpt.com)             |
| StackExchange.Redis | [Documentation](https://stackexchange.github.io/StackExchange.Redis/?utm_source=chatgpt.com)                               |
| Azure               | [Azure Managed Redis](https://learn.microsoft.com/en-us/azure/redis/?utm_source=chatgpt.com)                               |
| Caffeine            | [Source and caching algorithms](https://github.com/ben-manes/caffeine?utm_source=chatgpt.com)                              |
| Debezium            | [CDC documentation](https://debezium.io/documentation/?utm_source=chatgpt.com)                                             |

These are reference entry points. Current contents and release-specific capabilities were not live-verified.

### **16.3 Actual implementation verification**

| Verification                          | Result        |
| ------------------------------------- | ------------- |
| Actual BankDDS v0.11 archive accessed | Successful    |
| Inherited baseline tests              | 157 passed    |
| Baseline runtime                      | 3.827 seconds |
| Inherited files preserved             | 44 of 44      |
| New implementation                    | `caching.py`  |
| New tests                             | 20 passed     |
| Complete regression suite             | 177 passed    |
| Complete runtime                      | 7.024 seconds |
| Persistent CDC integration            | Passed        |
| Event-store integration               | Passed        |
| LRU and TTL behavior                  | Passed        |
| Stale-fill protection                 | Passed        |
| Delete resurrection protection        | Passed        |
| Node failure and fallback             | Passed        |
| Reconciliation                        | Passed        |
| Final archive                         | 48 files      |
| ZIP integrity                         | Verified      |

### **16.4 Explicit implementation limitations**

The principal implementation decision was to reuse the actual persistent CDC target as the durable invalidation checkpoint and maintain the cache as disposable in-memory state.

| Area                   | Limitation                                                            |
| ---------------------- | --------------------------------------------------------------------- |
| Distribution           | Simulated nodes within one Python process                             |
| Concurrency            | Sequential trusted callers                                            |
| Single-flight          | Explained but not implemented                                         |
| Stampede modeling      | Mathematical examples only                                            |
| Capacity               | Entry-count bound, not byte bound                                     |
| Expiration             | Lazy absolute TTL                                                     |
| Version barriers       | Conservative global checkpoint                                        |
| Monotonic reads        | Not guaranteed across all eviction and delayed-fill schedules         |
| History lifecycle      | Incompatible history rejection, no automated rotation                 |
| Authentication         | Trusted fills and CDC batches                                         |
| Invalidation atomicity | SQLite commit and volatile invalidation are separate                  |
| Failure recovery       | Cache must be discarded after an interrupted post-commit invalidation |
| Target ownership       | Requires exclusive ownership                                          |
| Performance            | Full target state reload after each applied batch                     |
| Replication            | No cache replicas                                                     |
| Resharding             | Placement epoch changes rejected                                      |
| Source outage          | Errors propagate; no stale-if-error implementation                    |
| Redis compatibility    | None claimed                                                          |
| Financial correctness  | No authoritative ledger or authorization                              |
| External testing       | Native databases, Redis, cloud and C# not executed                    |
| Durability testing     | No actual abrupt process termination or power-loss test               |

All 177 regression tests passed, but that does not establish production distributed cache correctness.

### **16.5 Essential engineering principles**

| Principle                              | Implication                                  |
| -------------------------------------- | -------------------------------------------- |
| Cache is derived state                 | Maintain authoritative ownership             |
| Hit ratio is not enough                | Measure avoided backend cost                 |
| TTL is not consistency                 | Establish explicit freshness contracts       |
| Invalidation is asynchronous           | Account for propagation delay                |
| Deletion alone is unsafe               | Preserve ordering evidence                   |
| Version numbers belong to histories    | Reject incompatible generations              |
| Locks are not fencing                  | Validate authority at the protected resource |
| Pipelining is not atomicity            | Use the appropriate execution boundary       |
| Cache outages amplify backend traffic  | Engineer degraded operating modes            |
| Cache admission matters                | Protect the useful working set               |
| CDC checkpoints are correctness state  | Recover them safely                          |
| Cached balances do not authorize funds | Use authoritative financial transactions     |

### **16.6 BankDDS evolution**

0501001502000.10.20.30.40.50.60.70.80.90.100.110.12

| Version | Capability                             |
| ------- | -------------------------------------- |
| v0.1    | Distributed communication simulator    |
| v0.2    | Distributed consistency                |
| v0.3    | Educational Raft consensus             |
| v0.4    | Committed-state replication            |
| v0.5    | Persistent transaction coordination    |
| v0.6    | Partitioning and sharding              |
| v0.7    | Distributed query optimizer            |
| v0.8    | Persistent LSM storage                 |
| v0.9    | Secondary-index architecture           |
| v0.10   | Event sourcing and CQRS                |
| v0.11   | Persistent CDC                         |
| v0.12   | Version-aware distributed cache model  |
| v0.13   | Distributed messaging — next           |
| v1.0    | Integrated platform capstone — pending |

### **16.7 Master curriculum progress**

# **53.85%**

56 covered · 48 remaining

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

12/14

05 — Application & System Performance Engineering

0/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

Curriculum coverage, not independently assessed mastery.

### **16.8 Remaining Phase 04 milestones**

| Lesson | Topic                              | BankDDS    | Status   |
| ------ | ---------------------------------- | ---------- | -------- |
| 45–55  | Distributed systems through CDC    | v0.1–v0.11 | Complete |
| 56     | Distributed Caching Architecture   | v0.12      | Complete |
| 57     | Distributed Messaging Architecture | v0.13      | Next     |
| 58     | Distributed Data Platform Capstone | v1.0       | Pending  |

# **Next lesson — Lesson 57: Distributed Messaging Architecture**

Lesson 57 will connect the existing event store, CDC journal, transaction coordinator and cache subsystem through a persistent educational messaging architecture.

\#chatgpt-mermaid-\_r_bc7\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bc7\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bc7\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bc7\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bc7\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bc7\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bc7\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bc7\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bc7\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bc7\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bc7\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bc7\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bc7\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bc7\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bc7\_ p{margin:0;}#chatgpt-mermaid-\_r_bc7\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bc7\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bc7\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bc7\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bc7\_ .label text,#chatgpt-mermaid-\_r_bc7\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bc7\_ .node rect,#chatgpt-mermaid-\_r_bc7\_ .node circle,#chatgpt-mermaid-\_r_bc7\_ .node ellipse,#chatgpt-mermaid-\_r_bc7\_ .node polygon,#chatgpt-mermaid-\_r_bc7\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bc7\_ .rough-node .label text,#chatgpt-mermaid-\_r_bc7\_ .node .label text,#chatgpt-mermaid-\_r_bc7\_ .image-shape .label,#chatgpt-mermaid-\_r_bc7\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bc7\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bc7\_ .rough-node .label,#chatgpt-mermaid-\_r_bc7\_ .node .label,#chatgpt-mermaid-\_r_bc7\_ .image-shape .label,#chatgpt-mermaid-\_r_bc7\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bc7\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bc7\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bc7\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bc7\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bc7\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bc7\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bc7\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bc7\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bc7\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bc7\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bc7\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bc7\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bc7\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bc7\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bc7\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bc7\_ .icon-shape,#chatgpt-mermaid-\_r_bc7\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bc7\_ .icon-shape p,#chatgpt-mermaid-\_r_bc7\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bc7\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bc7\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bc7\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bc7\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bc7\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bc7\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bc7\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bc7\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bc7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bc7\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bc7\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bc7\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bc7\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bc7\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bc7\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bc7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bc7\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bc7\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bc7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bc7\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bc7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bc7\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bc7\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bc7\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bc7\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bc7\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bc7\_ .node rect,#chatgpt-mermaid-\_r_bc7\_ .node circle,#chatgpt-mermaid-\_r_bc7\_ .node ellipse,#chatgpt-mermaid-\_r_bc7\_ .node polygon,#chatgpt-mermaid-\_r_bc7\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bc7\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bc7\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bc7\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bc7\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bc7\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authoritative transactionTransactional outbox / CDCDurable message brokerConsumer groupCache invalidation consumerCQRS projection consumerFinancial workflow consumerInbox and checkpointBankDDS cacheRead modelAuthoritative transactionservice

## **Complete Lesson 57 prompt**

Start Lesson 57 — Distributed Messaging Architecture.

Continue Phase 04 — Distributed Data Systems & Architecture of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Include messaging fundamentals, asynchronous communication, temporal decoupling, queues, topics, publish-subscribe, competing consumers, point-to-point communication, event notifications, event-carried state transfer, commands, domain events, integration events, request-reply, message envelopes, correlation IDs, causation IDs, message identity, idempotency keys, schema evolution and serialization.

Include durable message brokers, append-only logs, partitions, segments, offsets, indexes, consumer groups, consumer ownership, partition assignment, rebalancing, cooperative rebalancing, static membership, heartbeats, visibility timeouts, message locks, acknowledgement protocols, offset commits, consumer checkpoints, publisher confirms, producer retries, batching, compression, flow control, prefetch, backpressure, retention, log compaction, tombstones, replication, leader election, quorum acknowledgements and broker failover.

Include at-most-once, at-least-once and exactly-once processing boundaries, idempotent producers, idempotent consumers, transactional producers, transactional outbox, transactional inbox, CDC-based publication, duplicate detection, conflicting duplicates, ordering guarantees, per-key ordering, partition ordering, cross-partition ordering limitations, transaction envelopes, poison messages, dead-letter queues, retry queues, exponential backoff, delayed delivery, scheduled messages, replay, checkpoint recovery, fencing tokens, stale consumer ownership, message expiration and recovery from retention gaps.

Explain why broker acknowledgements do not independently establish financial transaction completion, why exactly-once messaging does not automatically establish exactly-once external business effects and why financial workflows require authoritative state, stable identities and independent reconciliation.

Compare Apache Kafka, RabbitMQ, Apache Pulsar, NATS JetStream, Redis Streams, Azure Service Bus, Azure Event Hubs, AWS SQS/SNS, Google Cloud Pub/Sub and relevant .NET messaging libraries including MassTransit and Azure SDKs.

Include Kafka log internals, segment files, offset indexes, time indexes, page cache, zero-copy concepts, producer batching, partitioners, consumer fetch, ISR, high watermark, last stable offset, leader epochs, KRaft metadata consensus, producer IDs, sequence numbers, transactions and read-committed consumption. Include RabbitMQ exchanges, bindings, queues, quorum queues, acknowledgements, publisher confirms and prefetch. Include Azure Service Bus sessions, locks, duplicate detection, transactions and dead-lettering.

Include mathematical models for message throughput, bandwidth, partition capacity, batching efficiency, Little's Law, queue growth, backlog catch-up, consumer concurrency, partition skew, retry amplification, acknowledgement latency, retention sizing, replication overhead, end-to-end tail latency, poison-message blocking and recovery duration.

Implement BankDDS v0.12 to v0.13 using the actual previous package. Inspect the actual simulator, Raft, transaction coordinator, event store, CDC, partition routing and caching interfaces. Preserve all inherited files and regression tests.

Implement an educational persistent message broker with partitioned append-only messages, stable message identity, deterministic routing, per-partition offsets, durable producer deduplication, conflicting-payload rejection, consumer-group checkpoints, explicit acknowledgement, ordered consumption, replay, consumer ownership epochs or fencing where feasible, duplicate delivery modeling, retry behavior and controlled poison-message handling.

Where feasible, integrate the actual inherited CDC journal as a message source, preserve committed transaction envelopes, implement durable publication progress or clearly document its boundary, integrate the actual v0.12 cache as an invalidation consumer and demonstrate an idempotent target application protocol. Reuse inherited event-store and transaction components without claiming atomic cross-database effects.

Implement meaningful executable tests for persistent append, ordering, duplicate publication, conflicting identity, partition routing, independent consumer groups, restart recovery, redelivery, acknowledgement, checkpoint gaps, stale ownership, retry, poison messages, CDC publication, cache invalidation integration and inherited compatibility.

Execute the complete inherited and new regression suite. Clearly distinguish actual persistence from simulated distribution, actual synchronization from sequential execution, local idempotent effects from network delivery guarantees, and tested behavior from proposed production capabilities.

Include enterprise banking scenarios for payment orchestration, transaction notifications, ledger posting, settlement integration, fraud detection, regulatory reporting, end-of-day processing, event replay, duplicate payments, unknown outcomes, message backlog, broker outages, financial reconciliation and operational resilience.

Include mathematical foundations, internal architecture diagrams, message-sequence diagrams, Python and C# implementations, SQL examples, Kafka and RabbitMQ commands, Azure messaging architecture, representative source-code investigation, actual implementation measurements, observability, controlled failure laboratories, production recovery runbooks, engineering decision matrices, architecture decision records, risk register and technical debt.

Build upon Lessons 37, 43 and 45–56 without unnecessary repetition. Follow our established 16-section learning standard. Distinguish actual executed tests and measurements from illustrative examples. No knowledge assessment. Maximum 5,000 lines.

Start Lesson 57&#x20;

## **Lesson 56 deliverables**

**BankDDS v0.12 — Complete package**

48 files, including all inherited implementations and the new cache subsystem.

**Cache implementation — caching.py**

LRU, TTL, versioned fills, partition routing, CDC invalidation and fallback.

**Cache regression tests — test_caching.py**

20 new executable regression tests.

**Implementation documentation**

Architecture, execution instructions, assumptions and limitations.

**Complete regression evidence**

177 tests passed in 7.024 seconds — actual execution.

**Lesson 56 completed.** BankDDS v0.12 is ready as the educational baseline for Lesson 57 — Distributed Messaging Architecture.

Two lessons remain in Phase 04, and 48 lessons remain in the complete master curriculum.
