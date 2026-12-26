# **Lesson 51 — Distributed Query Optimizer**

**Phase 04 — Distributed Data Systems & Architecture**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

Current lesson

# **51 / 104**

Phase 04

# **7 / 14**

Implementation target

**BankDDS v0.6 → v0.7**

Curriculum coverage after lesson

**49.04%**

Prerequisites: Lessons 02–20, 25–27 and 45–50. No knowledge assessment.

In Lesson 26, we studied the local cost-based query optimizer. In Lesson 50, we introduced partition maps, shard routing, data locality, workload skew and controlled partition migration.

Lesson 51 brings these foundations together.

A traditional query optimizer answers:

> Which physical operators should execute this query, and in what order?

A distributed query optimizer must additionally answer:

> On which machines should those operators execute, how should intermediate results be distributed, and how can we minimize coordination, network traffic and critical-path latency?

This additional dimension makes distributed query optimization one of the most challenging areas of database engineering.

## **Lesson structure**

| Section | Engineering topic                                 |
| ------- | ------------------------------------------------- |
| 01      | Distributed query processing fundamentals         |
| 02      | Mathematical foundations and cost models          |
| 03      | Distributed optimizer architecture                |
| 04      | Distribution properties and query transformations |
| 05      | Distributed join algorithms                       |
| 06      | Exchange operators and distributed execution      |
| 07      | Distributed statistics and cardinality estimation |
| 08      | Adaptive execution, skew and fault tolerance      |
| 09      | Cross-platform database comparison                |
| 10      | Source-code investigation                         |
| 11      | BankDDS v0.7 implementation                       |
| 12      | Performance engineering and diagnostics           |
| 13      | Practical laboratories                            |
| 14      | Enterprise banking architecture                   |
| 15      | Production readiness and engineering decisions    |
| 16      | References, summary and next milestone            |

## **1. Distributed query processing fundamentals**

### **1.1 Local versus distributed query optimization**

Consider the following query:

```sql
SELECT
    c.CustomerId,
    SUM(p.AmountMinorUnits) AS TotalPayment
FROM Customers AS c
JOIN Payments AS p
    ON c.CustomerId = p.CustomerId
WHERE p.Status = 'SETTLED'
GROUP BY c.CustomerId;
```

In a traditional single-instance relational database, the optimizer considers index access, join algorithms, join ordering, aggregation, memory grants and local parallelism.

In a distributed database, it must also consider whether customers and payments reside on the same machines.

### **1.2 Optimization dimensions**

| Dimension        | Local optimizer            | Distributed optimizer                       |
| ---------------- | -------------------------- | ------------------------------------------- |
| Access path      | Scan, seek, lookup         | Local access plus shard selection           |
| Join order       | Relational join tree       | Join tree plus placement                    |
| Join algorithm   | Hash, merge, nested loop   | Local, broadcast, shuffle, remote lookup    |
| Statistics       | Table and index statistics | Global and partition-level statistics       |
| Memory           | Local operator memory      | Per-worker memory and distributed buffering |
| Parallelism      | Threads and cores          | Threads, processes and machines             |
| Data movement    | Memory and storage         | Memory, storage and network                 |
| Failure handling | Local execution errors     | Worker, network and fragment failures       |
| Cost objective   | CPU, I/O, elapsed time     | CPU, I/O, network, skew and coordination    |

### **1.3 Distributed relational algebra**

The fundamental relational operators remain unchanged:

| Operator              | Symbol        | Purpose             |
| --------------------- | ------------- | ------------------- |
| Selection             | \\(\sigma\\)  | Filter rows         |
| Projection            | \\(\pi\\)     | Select columns      |
| Join                  | \\(\bowtie\\) | Combine relations   |
| Aggregation           | \\(\gamma\\)  | Group and summarize |
| Union                 | \\(\cup\\)    | Combine result sets |
| Duplicate elimination | \\(\delta\\)  | Remove duplicates   |
| Sorting               | \\(\tau\\)    | Establish ordering  |

Distributed execution introduces physical data-movement operators.

For teaching purposes, define:

\\[ E\_{hash(k)}(R) \\]

as redistribution of relation \\(R\\) by hash key \\(k\\).

Similarly:

\\[ E\_{broadcast}(R) \\]

replicates a relation to participating workers, and:

\\[ E\_{gather}(R) \\]

collects distributed results at a destination.

These are illustrative algebraic notations, not standardized SQL operators.

### **1.4 Distributed execution stages**

A representative pipeline is:

```plaintext
SQL text
  → Parser
  → Binder and semantic validation
  → Logical relational plan
  → Logical transformations
  → Distributed physical optimization
  → Fragment generation
  → Worker scheduling
  → Local operator execution
  → Network exchanges
  → Final result assembly
```

The logical plan describes what the query computes.

The physical plan describes how it computes the result.

The distributed physical plan additionally describes where each operation executes and how rows move between execution locations.

### **1.5 Shared-nothing versus shared-storage execution**

In a shared-nothing system, workers own or access specific partitions through independent storage resources.

In a disaggregated shared-storage architecture, compute workers may read from common remote storage.

This changes the cost model substantially.

| Architecture          | Important optimization concern                    |
| --------------------- | ------------------------------------------------- |
| Shared nothing        | Partition ownership and co-location               |
| Shared disk           | Storage contention and cache coordination         |
| Disaggregated storage | Remote reads, caching and compute scheduling      |
| Federated query       | Connector capabilities and remote pushdown        |
| MPP analytics         | Shuffle volume, parallel scans and worker balance |

Even with shared storage, network exchanges between compute workers can remain expensive.

### **1.6 The central engineering principle**

**The fastest distributed operation is often the one that avoids moving data altogether.**

A good optimizer reduces data as early as possible, exploits existing placement and moves only the intermediate results required to preserve query semantics.

## **2. Mathematical foundations and distributed cost models**

### **2.1 Extending the traditional cost model**

A simplified local database cost model is:

\\[ C\_{local}=C\_{CPU}+C\_{IO}+C\_{memory} \\]

A distributed optimizer must consider additional costs:

\\[ C\_{distributed}= C\_{local}+C\_{network}+C\_{coordination} +C\_{serialization}+C\_{spill} \\]

A more useful optimization objective may combine resource consumption, critical-path latency and execution risk:

\\[ J(P)= \alpha T(P)+\beta CPU(P)+ \gamma IO(P)+\delta Network(P)+\epsilon Risk(P) \\]

Here \\(P\\) is a candidate physical execution plan. The coefficients must normalize the different units and express workload priorities.

For an interactive banking API, latency may dominate. For a large analytical workload, total resource consumption and monetary cost may be more important.

### **2.2 Network transfer cost**

A simple communication model is:

\\[ T\_{network}=mL+\frac{B}{BW} \\]

Where:

| Variable | Meaning                                   |
| -------- | ----------------------------------------- |
| \\(m\\)  | Number of sequential communication rounds |
| \\(L\\)  | Communication startup latency             |
| \\(B\\)  | Bytes transferred                         |
| \\(BW\\) | Effective network throughput              |

The model excludes queueing, retransmission, serialization and overlapping transfers.

Suppose an execution stage transfers 2 GB over an effective 250 MB/s connection.

\\[ T\_{transfer}=\frac{2000}{250}=8s \\]

Reducing the intermediate result to 100 MB reduces this component to 0.4 seconds.

This is why projection and predicate pushdown matter so much.

### **2.3 Total work versus elapsed time**

Consider four workers:

### **Parallel execution and the critical path**

Worker A

2.1s

Worker B

2.4s

Worker C

8.2s

Worker D

2.3s

Total worker time

# **15.0 s**

Parallel stage duration

# **8.2 s**

Illustrative timings. The slowest worker determines stage completion when a synchronization barrier is required.

Total work:

\\[ W=\sum\_{i=1}^{N}T_i \\]

Parallel stage latency, assuming simultaneous starts:

\\[ T\_{stage}\approx\max_i(T_i) \\]

Reducing total work does not necessarily reduce critical-path latency.

An optimizer must account for both.

### **2.4 Distributed execution as a DAG**

A distributed execution plan is frequently represented as a directed acyclic graph.

\#chatgpt-mermaid-\_r_4uf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4uf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4uf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4uf\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4uf\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4uf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4uf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4uf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4uf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4uf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4uf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4uf\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4uf\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4uf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4uf\_ p{margin:0;}#chatgpt-mermaid-\_r_4uf\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4uf\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4uf\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4uf\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4uf\_ .label text,#chatgpt-mermaid-\_r_4uf\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4uf\_ .node rect,#chatgpt-mermaid-\_r_4uf\_ .node circle,#chatgpt-mermaid-\_r_4uf\_ .node ellipse,#chatgpt-mermaid-\_r_4uf\_ .node polygon,#chatgpt-mermaid-\_r_4uf\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4uf\_ .rough-node .label text,#chatgpt-mermaid-\_r_4uf\_ .node .label text,#chatgpt-mermaid-\_r_4uf\_ .image-shape .label,#chatgpt-mermaid-\_r_4uf\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4uf\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4uf\_ .rough-node .label,#chatgpt-mermaid-\_r_4uf\_ .node .label,#chatgpt-mermaid-\_r_4uf\_ .image-shape .label,#chatgpt-mermaid-\_r_4uf\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4uf\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4uf\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4uf\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4uf\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4uf\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4uf\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4uf\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4uf\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4uf\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4uf\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4uf\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4uf\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4uf\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4uf\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4uf\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4uf\_ .icon-shape,#chatgpt-mermaid-\_r_4uf\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4uf\_ .icon-shape p,#chatgpt-mermaid-\_r_4uf\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4uf\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4uf\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4uf\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4uf\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4uf\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4uf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4uf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4uf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4uf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4uf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4uf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4uf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uf\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4uf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4uf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4uf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4uf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4uf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uf\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4uf\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4uf\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4uf\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4uf\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4uf\_ .node rect,#chatgpt-mermaid-\_r_4uf\_ .node circle,#chatgpt-mermaid-\_r_4uf\_ .node ellipse,#chatgpt-mermaid-\_r_4uf\_ .node polygon,#chatgpt-mermaid-\_r_4uf\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4uf\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4uf\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4uf\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4uf\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4uf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Scan customersShuffle customersScan paymentsShuffle paymentsHash joinPartial aggregationExchangeFinal aggregation

For a simplified DAG with blocking dependencies:

\\[ T(v)=C(v)+\max\_{u\in pred(v)}T(u) \\]

The longest dependency path determines completion time.

Real execution engines also support pipelining, where downstream operators start consuming rows before upstream operators finish.

### **2.5 Amdahl's Law**

If fraction \\(p\\) of a workload is parallelizable:

\\[ Speedup(N)=\frac{1}{(1-p)+p/N} \\]

Ideal speedup95% parallelizable80% parallelizable

0918273612481632

Distributed coordination, final aggregation and serial metadata operations limit scalability.

Communication overhead can make actual speedup even lower than Amdahl's idealized prediction.

### **2.6 Fan-out tail latency**

From Lesson 50, assuming independent worker latency distributions:

\\[ P(T\_{query}\le t)=F(t)^N \\]

If a worker meets a latency target with probability 0.99:

| Participating workers | Probability all meet target |
| --------------------- | --------------------------- |
| 1                     | 99.00%                      |
| 4                     | 96.06%                      |
| 8                     | 92.27%                      |
| 16                    | 85.15%                      |
| 32                    | 72.50%                      |
| 64                    | 52.56%                      |

To achieve a 99% query-level success probability across 32 independent workers:

\\[ F(t)\ge0.99^{1/32}\approx0.999686 \\]

Each worker must meet the target approximately 99.9686% of the time.

This illustrates why shard pruning is also a reliability and latency optimization.

### **2.7 Cost-model calibration**

A practical optimizer may use calibrated coefficients:

\\[ C= c_sN\_{scan} +c_fN\_{filter} +c_hN\_{hash} +c_bB\_{network} +c_dB\_{spill} +c_mM\_{messages} \\]

Coefficients should be derived from controlled measurements on representative hardware and workloads.

They are not universal constants.

For example, the relative cost of network movement changes when moving from:

- Same-host execution to cross-host execution.
- Same-zone communication to cross-region communication.
- Uncompressed row transport to compressed columnar transport.
- In-memory execution to storage-backed execution.

The optimizer should distinguish estimated cardinality, estimated resource consumption and predicted elapsed time.

## **3. Distributed optimizer internal architecture**

### **3.1 Optimizer pipeline**

\#chatgpt-mermaid-\_r_4uv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4uv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4uv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4uv\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4uv\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4uv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4uv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4uv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4uv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4uv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4uv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4uv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4uv\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4uv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4uv\_ p{margin:0;}#chatgpt-mermaid-\_r_4uv\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4uv\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4uv\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4uv\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4uv\_ .label text,#chatgpt-mermaid-\_r_4uv\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4uv\_ .node rect,#chatgpt-mermaid-\_r_4uv\_ .node circle,#chatgpt-mermaid-\_r_4uv\_ .node ellipse,#chatgpt-mermaid-\_r_4uv\_ .node polygon,#chatgpt-mermaid-\_r_4uv\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4uv\_ .rough-node .label text,#chatgpt-mermaid-\_r_4uv\_ .node .label text,#chatgpt-mermaid-\_r_4uv\_ .image-shape .label,#chatgpt-mermaid-\_r_4uv\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4uv\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4uv\_ .rough-node .label,#chatgpt-mermaid-\_r_4uv\_ .node .label,#chatgpt-mermaid-\_r_4uv\_ .image-shape .label,#chatgpt-mermaid-\_r_4uv\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4uv\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4uv\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4uv\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4uv\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4uv\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4uv\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4uv\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4uv\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4uv\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4uv\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4uv\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4uv\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4uv\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4uv\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4uv\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4uv\_ .icon-shape,#chatgpt-mermaid-\_r_4uv\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4uv\_ .icon-shape p,#chatgpt-mermaid-\_r_4uv\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4uv\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4uv\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4uv\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4uv\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4uv\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4uv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4uv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4uv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4uv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4uv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4uv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4uv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uv\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4uv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4uv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4uv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4uv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4uv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uv\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4uv\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4uv\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4uv\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4uv\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4uv\_ .node rect,#chatgpt-mermaid-\_r_4uv\_ .node circle,#chatgpt-mermaid-\_r_4uv\_ .node ellipse,#chatgpt-mermaid-\_r_4uv\_ .node polygon,#chatgpt-mermaid-\_r_4uv\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4uv\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4uv\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4uv\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4uv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4uv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL parserBinder and catalogLogical relational planLogical rewrite rulesMemo and equivalencegroupsTable and partition statisticsCost-based searchPlacement and physicalpropertiesSelected distributed physicalplanFragment generatorSchedulerWorker executionRuntime statisticsAdaptive optimization

### **3.2 Parser and binder**

The parser produces an abstract syntax tree.

The binder resolves:

- Table and column identities.
- Data types and implicit conversions.
- Function and operator definitions.
- Correlated references.
- Catalog metadata.
- Access-control requirements.

Distributed systems must additionally resolve placement metadata, connector capabilities and transaction or snapshot requirements.

### **3.3 Logical plan**

For:

```sql
SELECT
    c.Region,
    SUM(p.AmountMinorUnits)
FROM Customers c
JOIN Payments p
    ON c.CustomerId = p.CustomerId
WHERE p.Status = 'SETTLED'
GROUP BY c.Region;
```

A logical plan could be:

```plaintext
Aggregate
  Group: Region
  SUM: AmountMinorUnits
  |
  InnerJoin: CustomerId
    |-- Customers
    |
    +-- Filter: Status = SETTLED
          |
          Payments
```

No physical machine placement has yet been selected.

### **3.4 Physical distributed plan**

A possible physical plan:

```plaintext
FinalHashAggregate [Coordinator]
  |
  GatherExchange
    |
    PartialHashAggregate [Workers]
      |
      LocalHashJoin
        |-- CustomerScan
        |
        +-- PaymentScan
              Filter: Status = SETTLED
```

This plan is valid when both tables are compatibly distributed by `CustomerId`.

Otherwise, one or more redistribution operators may be necessary.

### **3.5 Volcano and Cascades frameworks**

The Volcano and Cascades optimizer frameworks provide foundations for extensible cost-based optimization.

Important concepts include:

| Concept             | Responsibility                                      |
| ------------------- | --------------------------------------------------- |
| Transformation rule | Generate logically equivalent expressions           |
| Implementation rule | Convert logical operators to physical alternatives  |
| Memo group          | Store equivalent expressions                        |
| Group expression    | Represent one alternative                           |
| Physical property   | Describe required execution characteristics         |
| Enforcer            | Introduce an operator satisfying a missing property |
| Cost bound          | Prune alternatives unlikely to improve the result   |

A distributed optimizer extends the property system to include data distribution and execution location.

### **3.6 Memo structure**

The same logical expression can have different best physical implementations depending on what its parent operator requires.

### **3.7 Property-aware optimization**

A conceptual optimizer routine:

```python
def optimize(group, required_properties):
    best = None

    for expression in group.expressions:
        for implementation in physical_rules(expression):
            children = optimize_children(
                implementation
            )

            candidate = build_plan(
                implementation,
                children
            )

            candidate = enforce_properties(
                candidate,
                required_properties
            )

            if best is None or candidate.cost < best.cost:
                best = candidate

    return best
```

A real Cascades-style implementation additionally needs memoization, rule scheduling, cycle handling, cost bounds and property derivation.

### **3.8 Interesting distributions**

Suppose the optimizer must execute:

```plaintext
A JOIN B ON CustomerId
  JOIN C ON AccountId
```

It may be cheapest to redistribute `A JOIN B` by `AccountId` before the next join.

But another plan may preserve `AccountId` distribution earlier, avoiding an expensive exchange later.

An interesting distribution is a physical placement property worth retaining because it may benefit a downstream operator.

This is analogous to interesting sort orders in traditional query optimization.

### **3.9 Join search complexity**

For \\(N\\) distinct relations, there are \\(N!\\) possible left-deep join orders before considering equivalence reductions.

The number of ordered full binary tree arrangements is:

\\[ N!\times Catalan(N-1) \\]

Distributed planning multiplies this search space by physical join strategies, placement choices, exchange alternatives and execution locations.

Practical optimizers therefore use dynamic programming, heuristic search, transformation rules, pruning and time budgets.

BankDDS v0.7 implements a much narrower two-input join strategy search, not a complete Cascades optimizer.

## **4. Distribution properties and query transformations**

### **4.1 Physical distribution properties**

| Property    | Meaning                                            |
| ----------- | -------------------------------------------------- |
| Singleton   | All rows reside at one execution location          |
| Hash(key)   | Rows with the same key map to the same destination |
| Range(key)  | Rows are distributed across ordered key intervals  |
| Round-robin | Rows are distributed without key affinity          |
| Replicated  | Every participating worker has a copy              |
| Unknown     | No useful distribution guarantee is available      |

A physical property must describe more than the distribution-key name.

Compatible hash distribution requires compatible hashing, partition boundaries, bucket ownership and participating execution locations.

### **4.2 Required versus delivered properties**

A hash join may require:

```plaintext
Left input:  Hash(CustomerId)
Right input: Hash(CustomerId)
```

Suppose its children deliver:

```plaintext
Customers: Hash(CustomerId)
Payments:  Hash(PaymentId)
```

The optimizer can insert an exchange for the payments input.

```plaintext
HashJoin(CustomerId)
├── Customers [Hash(CustomerId)]
└── RepartitionExchange(CustomerId)
      └── Payments [Hash(PaymentId)]
```

The exchange acts as a physical-property enforcer.

### **4.3 Partition and shard pruning**

Consider:

```sql
SELECT *
FROM Accounts
WHERE AccountId = 'account-1001';
```

If `AccountId` is the distribution key, the router can resolve the owning shard directly.

Distinguish:

- **Shard pruning:** avoids contacting irrelevant distributed owners.
- **Partition pruning:** avoids accessing irrelevant storage partitions.
- **Index access:** avoids scanning unnecessary records within a selected partition.

These optimizations can operate together.

### **4.4 Predicate pushdown**

Original plan:

```plaintext
Coordinator Filter(Status = SETTLED)
    GatherExchange
        Worker Scan(Payments)
```

Optimized plan:

```plaintext
GatherExchange
    Worker Filter(Status = SETTLED)
        Worker Scan(Payments)
```

If a table contains 100 million rows and only 1% match, predicate pushdown can reduce exchanged row count by approximately 100 times.

Pushdown must preserve semantics, especially around outer joins, nondeterministic expressions, collations and connector-specific function behavior.

### **4.5 Projection pushdown**

```sql
SELECT CustomerId, AmountMinorUnits
FROM Payments
WHERE Status = 'SETTLED';
```

A worker should avoid transmitting unrelated columns such as payment descriptions, metadata and large documents.

Suppose:

| Input                  | Rows       | Average row width | Total  |
| ---------------------- | ---------- | ----------------- | ------ |
| Full table             | 10 million | 500 B             | 5 GB   |
| Projected rows         | 10 million | 24 B              | 240 MB |
| Filtered and projected | 100,000    | 24 B              | 2.4 MB |

Combined filtering and projection reduce the illustrative exchange volume from 5 GB to 2.4 MB.

That is approximately a 2,083-fold reduction.

### **4.6 Partial and final aggregation**

For:

```sql
SELECT Currency, SUM(AmountMinorUnits)
FROM LedgerEntries
GROUP BY Currency;
```

Each worker can compute local sums.

Instead of transmitting millions of individual ledger entries, workers transmit one partial result per currency.

### **4.7 Aggregate decomposability**

| Aggregate      | Distributed partial state       | Final operation                      |
| -------------- | ------------------------------- | ------------------------------------ |
| SUM            | Sum                             | Sum partial sums                     |
| COUNT          | Count                           | Sum partial counts                   |
| MIN            | Minimum                         | Minimum of partial minima            |
| MAX            | Maximum                         | Maximum of partial maxima            |
| AVG            | Sum and count                   | Total sum divided by total count     |
| Variance       | Mergeable statistical state     | Merge and finalize                   |
| COUNT DISTINCT | Distinct sets or sketches       | Global deduplication or sketch merge |
| Exact median   | Potentially large ordered state | Global order-statistic calculation   |

A common error is averaging averages.

Suppose:

- Worker A: average 100 from 10 rows.
- Worker B: average 20 from 90 rows.

Incorrect:

\\[ AVG=\frac{100+20}{2}=60 \\]

Correct:

\\[ AVG=\frac{100(10)+20(90)}{100}=28 \\]

### **4.8 Distributed DISTINCT**

For:

```sql
SELECT DISTINCT CustomerId
FROM Payments;
```

If all records for a customer are guaranteed to reside on one worker, local deduplication may be sufficient before gathering.

Otherwise:

```plaintext
Local DISTINCT
    → Repartition by CustomerId
        → Final DISTINCT
            → Gather
```

Local distinct counts cannot simply be summed when values overlap between partitions.

### **4.9 Distributed sorting and Top-N**

For:

```sql
SELECT PaymentId, AmountMinorUnits
FROM Payments
ORDER BY AmountMinorUnits DESC, PaymentId
FETCH FIRST 100 ROWS ONLY;
```

Each worker can retain its local top 100 rows.

The coordinator then merges these candidates and selects the global top 100.

For 32 workers:

\\[ CandidateRows\le32\times100=3200 \\]

This is valid when all workers use the same deterministic ordering and the global query has ordinary Top-N semantics.

`WITH TIES`, offsets and nondeterministic ordering require additional care.

### **4.10 Distributed window functions**

```sql
SELECT
    AccountId,
    PostingDate,
    EntryId,
    SUM(AmountMinorUnits) OVER (
        PARTITION BY AccountId
        ORDER BY PostingDate, EntryId
        ROWS UNBOUNDED PRECEDING
    ) AS RunningBalance
FROM LedgerEntries;
```

A suitable physical plan is:

```plaintext
Repartition by AccountId, if required
    → Sort by AccountId, PostingDate, EntryId
        → Window aggregation
```

If ledger entries are already co-located by account, redistribution may be unnecessary.

A window without a partition clause can require substantially more global coordination.

### **4.11 Subqueries, semi-joins and anti-joins**

A correlated subquery may be decorrelated into a join or semi-join.

```sql
SELECT c.CustomerId
FROM Customers c
WHERE EXISTS (
    SELECT 1
    FROM Payments p
    WHERE p.CustomerId = c.CustomerId
      AND p.Status = 'SETTLED'
);
```

The optimizer may transmit only distinct qualifying customer keys rather than full payment rows.

Anti-joins require particular care with SQL NULL semantics. `NOT IN` is not generally interchangeable with `NOT EXISTS` when NULL values are possible.

## **5. Distributed join algorithms**

### **5.1 Co-located join**

Both relations are distributed compatibly on the join key.

Join redistribution cost:

\\[ B\_{exchange}=0 \\]

Final result gathering may still require network communication.

Co-location is generally preferable when compatible placement exists and local workloads are sufficiently balanced.

### **5.2 Broadcast join**

A small input is copied to every participating worker.

For an input of size \\(B_R\\) distributed across \\(N\\) workers, where each row already has one local copy:

\\[ B\_{broadcast}\approx(N-1)B_R \\]

If the input originates at a separate coordinator, the transfer may instead approach \\(NB_R\\).

Broadcast joins are useful when the build side is small enough to fit comfortably in each worker's memory.

### **5.3 Repartition or shuffle join**

Both inputs are redistributed by their join keys.

Assuming independent uniform original and destination placement:

\\[ B\_{shuffle}\approx (B_L+B_R)\left(1-\frac1N\right) \\]

If one input already satisfies the required distribution, only the other input needs redistribution.

### **5.4 Broadcast versus shuffle cost calculator**

### **Compare distributed join exchange costs**

Workers

**8**

Left input

**1,000 MB**

Right input

**100 MB**

Broadcast right

**700 MB**

Shuffle both

**962.5 MB**

Lower modeled exchange volume: Broadcast right

Assumes uniform independent placement, one existing copy per input row, no compression and no final-result gathering. Memory and CPU costs are excluded.

### **5.5 Broadcast threshold derivation**

Broadcast is cheaper than shuffling both inputs when:

\\[ (N-1)B_R< \frac{N-1}{N}(B_L+B_R) \\]

For \\(N>1\\), simplifying gives:

\\[ NB_R\<B_L+B_R \\]

\\[ B_R<\frac{B_L}{N-1} \\]

For eight workers and a 1 GB left input, the right input must be smaller than approximately 142.86 MB under this simplified model.

The threshold changes when memory limits, existing placement or different communication topologies are considered.

### **5.6 Broadcast memory amplification**

Suppose a broadcast build input occupies 500 MB after hash-table construction.

With 32 workers:

\\[ Memory\_{cluster}=32\times500MB=16GB \\]

Every worker needs sufficient local memory.

A network-cheap broadcast can therefore be rejected because of memory constraints.

### **5.7 Remote lookup join**

A small outer relation can issue targeted lookups against a distributed indexed inner relation.

```plaintext
Outer rows
    → Resolve inner shard by key
        → Remote indexed lookup
            → Join result
```

Without batching:

\\[ T\approx N\_{outer}\times L\_{RPC} \\]

For 10,000 sequential lookups at 2 ms each, communication startup alone is approximately 20 seconds.

Batching keys by shard can substantially reduce communication rounds.

### **5.8 Distributed merge join**

A merge join benefits from compatible ordering and distribution.

If inputs are already range-partitioned and sorted by the join key, workers may join locally.

Otherwise, the engine may need repartitioning and sorting before merging.

Important costs include sorting, spill I/O, ordered exchange and range-boundary correctness.

### **5.9 Semi-join reduction**

Suppose:

```plaintext
Customers: 1 million rows
Payments:  100 million rows
```

Only 5,000 customer keys qualify.

Rather than transferring complete customer records, the optimizer can transmit qualifying keys to payment workers and eliminate irrelevant payment rows before the full join.

This is especially useful when the key set is much smaller than the fact table.

### **5.10 Bloom filters and runtime filters**

A Bloom filter represents approximate set membership.

Its false-positive probability is approximately:

\\[ p=\left(1-e^{-kn/m}\right)^k \\]

Where \\(m\\) is the number of bits, \\(n\\) is the number of inserted keys and \\(k\\) is the number of hash functions.

Optimal hash count:

\\[ k\approx\frac mn\ln2 \\]

Required bit count:

\\[ m\approx-\frac{n\ln p}{(\ln2)^2} \\]

For one million keys and a 1% false-positive target, the filter requires approximately 9.59 million bits, or 1.2 MB.

A correctly constructed Bloom filter has no false negatives for inserted values.

False positives still require exact join verification.

### **5.11 Join strategy decision matrix**

| Strategy            | Best starting conditions                | Main risk                                    |
| ------------------- | --------------------------------------- | -------------------------------------------- |
| Co-located          | Compatible distribution                 | Existing skew                                |
| Broadcast           | Small build input                       | Replicated memory                            |
| Shuffle             | Large incompatible inputs               | Network and spill                            |
| One-sided shuffle   | One input already correctly distributed | Uneven destination load                      |
| Remote lookup       | Small outer input, indexed inner key    | RPC amplification                            |
| Merge               | Compatible sorted inputs                | Sorting and exchange costs                   |
| Semi-join reduction | Small qualifying key set                | Additional execution stages                  |
| Runtime filter      | Selective build keys                    | Filter construction and delayed availability |

## **6. Exchange operators and distributed execution**

### **6.1 Exchange operators**

An exchange separates producer and consumer execution contexts.

| Exchange    | Distribution behavior                           |
| ----------- | ----------------------------------------------- |
| Gather      | Many producers to one consumer                  |
| Broadcast   | Each row to every consumer                      |
| Repartition | Each row to one key-selected consumer           |
| Round-robin | Rows distributed among consumers                |
| Merge       | Ordered streams combined into an ordered output |

**Gather**

All rows collected

**Broadcast**

Every row copied to all destinations

**Repartition**

Each row routed by key

**Round-robin**

Successive rows distributed

An all-to-all repartition topology does not mean every row is broadcast. Each row normally selects one destination.

### **6.2 Plan fragments**

An exchange often creates a fragment boundary.

```plaintext
Fragment 0 — Coordinator
    FinalAggregate
        ExchangeReceiver

Fragment 1 — Workers
    PartialAggregate
        HashJoin
            Scan(Customers)
            Scan(Payments)
        ExchangeSender
```

A fragment may have multiple execution instances across different workers.

The scheduler must determine placement, available resources, dependencies and communication endpoints.

### **6.3 Pipelined versus blocking operators**

| Operator         | Typical behavior                             |
| ---------------- | -------------------------------------------- |
| Filter           | Streaming                                    |
| Projection       | Streaming                                    |
| Nested-loop join | Often streaming                              |
| Hash join        | Build-side blocking                          |
| Hash aggregation | Often blocking or partially streaming        |
| Sort             | Generally blocking                           |
| Top-N            | Bounded state, usually final-output blocking |
| Exchange         | Can be streaming or materialized             |

Pipelining reduces time to first row and can reduce intermediate storage.

Materialization can improve recoverability and decouple producer and consumer scheduling, at the cost of storage and latency.

### **6.4 Backpressure**

Suppose producers generate 500 MB/s but consumers process only 300 MB/s.

\\[ \frac{dQ}{dt}=500-300=200MB/s \\]

With 2 GB of available buffering:

\\[ T\_{fill}=\frac{2000}{200}=10s \\]

Without backpressure, the exchange exhausts its buffer in approximately ten seconds.

\#chatgpt-mermaid-\_r_52t\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_52t\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_52t\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_52t\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_52t\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_52t\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_52t\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_52t\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_52t\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_52t\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_52t\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_52t\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_52t\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_52t\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_52t\_ p{margin:0;}#chatgpt-mermaid-\_r_52t\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_52t\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_52t\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_52t\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_52t\_ .label text,#chatgpt-mermaid-\_r_52t\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_52t\_ .node rect,#chatgpt-mermaid-\_r_52t\_ .node circle,#chatgpt-mermaid-\_r_52t\_ .node ellipse,#chatgpt-mermaid-\_r_52t\_ .node polygon,#chatgpt-mermaid-\_r_52t\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_52t\_ .rough-node .label text,#chatgpt-mermaid-\_r_52t\_ .node .label text,#chatgpt-mermaid-\_r_52t\_ .image-shape .label,#chatgpt-mermaid-\_r_52t\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_52t\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_52t\_ .rough-node .label,#chatgpt-mermaid-\_r_52t\_ .node .label,#chatgpt-mermaid-\_r_52t\_ .image-shape .label,#chatgpt-mermaid-\_r_52t\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_52t\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_52t\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_52t\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_52t\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_52t\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_52t\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_52t\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_52t\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_52t\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_52t\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_52t\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_52t\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_52t\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_52t\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_52t\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_52t\_ .icon-shape,#chatgpt-mermaid-\_r_52t\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_52t\_ .icon-shape p,#chatgpt-mermaid-\_r_52t\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_52t\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_52t\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_52t\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_52t\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_52t\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_52t\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_52t\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_52t\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_52t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_52t\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_52t\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_52t\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_52t\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_52t\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_52t\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_52t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_52t\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_52t\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_52t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_52t\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_52t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_52t\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_52t\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_52t\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_52t\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_52t\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_52t\_ .node rect,#chatgpt-mermaid-\_r_52t\_ .node circle,#chatgpt-mermaid-\_r_52t\_ .node ellipse,#chatgpt-mermaid-\_r_52t\_ .node polygon,#chatgpt-mermaid-\_r_52t\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_52t\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_52t\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_52t\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_52t\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_52t\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ProducerBounded exchange bufferConsumerCredits or capacity signals

Production exchange mechanisms may use credit-based flow control, bounded queues, asynchronous I/O and cancellation propagation.

### **6.5 Serialization and compression**

A distributed row may pass through several representations:

```plaintext
Internal tuple
    → Serialized batch
        → Compressed network frame
            → Network transport
                → Decompression
                    → Deserialized batch
                        → Consumer operator
```

Columnar transport can improve compression and vectorized processing.

However, compression trades network bytes for CPU consumption.

A simplified break-even condition is:

\\[ T\_{compression}+T\_{decompression} < \frac{B\_{original}-B\_{compressed}}{BW} \\]

The optimizer or execution engine may choose different compression settings depending on available bandwidth and CPU pressure.

### **6.6 Distributed memory grants**

Memory must be considered at multiple levels:

```plaintext
Cluster resource budget
    → Worker resource budget
        → Query memory budget
            → Fragment budget
                → Operator budget
```

If ten concurrent queries each broadcast a 500 MB hash table to a worker, the worker may require at least 5 GB for those build tables alone.

This excludes scan buffers, exchange buffers, other operators and runtime overhead.

### **6.7 Spill handling**

When an operator exceeds its memory budget, it may partition intermediate state and write some partitions to storage.

A grace hash join typically:

1. Partitions both inputs by hash.
2. Writes partitions that cannot fit in memory.
3. Processes matching partition pairs.
4. Recursively repartitions oversized partitions if necessary.

Distributed shuffle and local spilling are distinct costs.

A plan can have low network traffic but severe local spill amplification.

### **6.8 Exchange deadlocks and scheduling**

A bounded exchange can contribute to execution deadlock if producers occupy all available resources while consumers cannot be scheduled.

Representative situation:

```plaintext
All worker slots occupied by producers
    → Exchange buffers fill
        → Producers wait for consumers
            → Consumers cannot obtain worker slots
```

The scheduler must account for fragment dependencies, pipeline scheduling and resource reservations.

This is different from a database transaction lock deadlock.

## **7. Distributed statistics and cardinality estimation**

### **7.1 Local and global statistics**

Each shard can maintain:

| Statistic            | Purpose                        |
| -------------------- | ------------------------------ |
| Row count            | Base cardinality               |
| Average row width    | Transfer and memory estimation |
| NDV                  | Equality and join selectivity  |
| Histogram            | Range selectivity              |
| Most common values   | Heavy-hitter detection         |
| NULL fraction        | SQL predicate semantics        |
| Min/max              | Partition elimination          |
| Correlation          | Multi-column selectivity       |
| Statistics timestamp | Freshness evaluation           |

Global statistics must combine local information without incorrectly assuming partitions are identical.

### **7.2 Global row counts**

For disjoint horizontal partitions:

\\[ N\_{global}=\sum_iN_i \\]

This is straightforward if all statistics refer to compatible snapshots.

With asynchronous collection, global statistics may combine different observation times.

### **7.3 Global NDV**

Distinct-value counts cannot generally be summed.

Shard A has 1,000 distinct values. Shard B has 1,200. Their global union contains 1,800 values, not 2,200.

For two sets:

\\[ |A\cup B|=|A|+|B|-|A\cap B| \\]

### **7.4 HyperLogLog**

HyperLogLog estimates distinct cardinality using compact mergeable sketches.

Its approximate relative standard error is:

\\[ RSE\approx\frac{1.04}{\sqrt m} \\]

For \\(m=16384\\) registers:

\\[ RSE\approx0.8125\\% \\]

This is a statistical error estimate, not a deterministic maximum error guarantee.

Compatible sketches can be merged by taking the maximum corresponding register values.

```plaintext
Shard A HLL ──┐
Shard B HLL ──┼── Register-wise maximum → Global HLL
Shard C HLL ──┘
```

HyperLogLog is useful for optimizer statistics and approximate analytics.

It is not appropriate as a substitute for exact financial reconciliation.

### **7.5 Equality selectivity**

Under a uniform-distribution assumption:

\\[ Selectivity(k=v)\approx\frac1{NDV(k)} \\]

For a table containing ten million rows and one million distinct account IDs:

\\[ EstimatedRows=\frac{10000000}{1000000}=10 \\]

A clearing account may actually have millions of matching records.

Most-common-value statistics help the optimizer distinguish ordinary values from heavy hitters.

### **7.6 Distributed join cardinality**

A common simplified equijoin estimate is:

\\[ |R\bowtie S|\approx \frac{|R||S|} {\max(NDV(R.k),NDV(S.k))} \\]

This assumes approximately uniform frequencies and suitable value-domain containment.

The exact inner equijoin cardinality, excluding SQL NULL matches, is:

\\[ |R\bowtie S|=\sum_v f_R(v)f_S(v) \\]

Heavy hitters can dominate this sum.

### **7.7 Join skew example**

Suppose:

| Key | Left frequency | Right frequency | Join rows |
| --- | -------------- | --------------- | --------- |
| A   | 10             | 10              | 100       |
| B   | 20             | 20              | 400       |
| C   | 1,000          | 1,000           | 1,000,000 |

The hot key C produces over 99.9% of the join output.

A perfectly balanced input row distribution does not guarantee balanced join execution.

### **7.8 Cardinality error propagation**

Define Q-error for positive estimates and actual cardinalities:

\\[ Q=\max\left(\frac EA,\frac AE\right) \\]

Suppose a join pipeline has:

| Operator | Estimated rows | Actual rows | Q-error |
| -------- | -------------- | ----------- | ------- |
| Filter   | 1,000          | 10,000      | 10      |
| Join 1   | 5,000          | 500,000     | 100     |
| Join 2   | 20,000         | 20,000,000  | 1,000   |

The resulting errors can affect:

- Join ordering.
- Broadcast eligibility.
- Memory grants.
- Exchange partition count.
- Spill probability.
- Worker allocation.

For zero cardinalities, diagnostic systems need a defined convention rather than dividing by zero.

### **7.9 Correlated predicates**

```sql
WHERE Country = 'SG'
  AND Currency = 'SGD'
```

An independence assumption may estimate:

\\[ P(Country=SG)\times P(Currency=SGD) \\]

But these attributes may be strongly correlated.

A distributed optimizer may require multi-column statistics, conditional distributions or domain-specific constraints.

### **7.10 Statistics freshness**

Statistics can become inaccurate after:

- Large batch ingestion.
- Tenant migration.
- Partition splitting.
- Seasonal workload changes.
- End-of-day settlement.
- Changes in customer behavior.

A cost model should expose the age and confidence of its inputs.

Accurate statistics from an obsolete placement epoch may still produce invalid routing decisions.

## **8. Adaptive execution, skew and fault tolerance**

### **8.1 Static versus adaptive optimization**

A static optimizer chooses a physical plan before execution.

An adaptive execution engine can modify selected decisions using runtime observations.

\#chatgpt-mermaid-\_r_53p\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_53p\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_53p\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_53p\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_53p\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_53p\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_53p\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_53p\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_53p\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_53p\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_53p\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_53p\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_53p\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_53p\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_53p\_ p{margin:0;}#chatgpt-mermaid-\_r_53p\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_53p\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_53p\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_53p\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_53p\_ .label text,#chatgpt-mermaid-\_r_53p\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_53p\_ .node rect,#chatgpt-mermaid-\_r_53p\_ .node circle,#chatgpt-mermaid-\_r_53p\_ .node ellipse,#chatgpt-mermaid-\_r_53p\_ .node polygon,#chatgpt-mermaid-\_r_53p\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_53p\_ .rough-node .label text,#chatgpt-mermaid-\_r_53p\_ .node .label text,#chatgpt-mermaid-\_r_53p\_ .image-shape .label,#chatgpt-mermaid-\_r_53p\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_53p\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_53p\_ .rough-node .label,#chatgpt-mermaid-\_r_53p\_ .node .label,#chatgpt-mermaid-\_r_53p\_ .image-shape .label,#chatgpt-mermaid-\_r_53p\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_53p\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_53p\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_53p\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_53p\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_53p\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_53p\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_53p\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_53p\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_53p\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_53p\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_53p\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_53p\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_53p\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_53p\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_53p\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_53p\_ .icon-shape,#chatgpt-mermaid-\_r_53p\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_53p\_ .icon-shape p,#chatgpt-mermaid-\_r_53p\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_53p\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_53p\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_53p\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_53p\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_53p\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_53p\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_53p\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_53p\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_53p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_53p\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_53p\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_53p\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_53p\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_53p\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_53p\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_53p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_53p\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_53p\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_53p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_53p\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_53p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_53p\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_53p\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_53p\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_53p\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_53p\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_53p\_ .node rect,#chatgpt-mermaid-\_r_53p\_ .node circle,#chatgpt-mermaid-\_r_53p\_ .node ellipse,#chatgpt-mermaid-\_r_53p\_ .node polygon,#chatgpt-mermaid-\_r_53p\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_53p\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_53p\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_53p\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_53p\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_53p\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Initial estimatesInitial physical planExecute stageCollect actual rows and bytesMaterial estimation error?Continue planReoptimize remaining stagesUpdated execution strategyNoYes

Adaptation must respect already-produced results, materialized state and execution semantics.

### **8.2 Adaptive join selection**

Suppose the optimizer initially estimates a filtered table at 2 GB and selects a shuffle join.

Runtime execution reveals that the table actually contains only 10 MB.

An adaptive engine may switch the remaining join to broadcast if:

- The required data is available.
- Memory budgets permit it.
- The stage can be safely replanned.
- No already-produced results would be duplicated.

Spark SQL Adaptive Query Execution is a prominent example of runtime plan adaptation.

### **8.3 Heavy-hitter detection**

Heavy hitters can be identified using:

| Technique              | Characteristic                     |
| ---------------------- | ---------------------------------- |
| Exact frequency map    | Accurate but potentially large     |
| Sampling               | Low cost, probabilistic            |
| Count-Min Sketch       | Compact approximate frequencies    |
| Space-Saving algorithm | Approximate frequent-item tracking |
| Histogram MCV          | Integrated optimizer statistics    |

The execution engine may detect skew using actual shuffle partition sizes rather than only pre-execution statistics.

### **8.4 Skew-aware joins**

Consider eight shuffle partitions:

0 MB650 MB1.3K MB2K MB2.6K MB01234567

One partition contains 2.4 GB while the others contain approximately 100 MB.

Possible remediation includes splitting the heavy partition, selectively replicating the smaller matching input, changing join strategy or scheduling additional tasks.

### **8.5 Join salting**

Suppose a hot join key is `merchant-1001`.

The large input is assigned a salt:

```plaintext
merchant-1001#0
merchant-1001#1
merchant-1001#2
merchant-1001#3
```

The corresponding smaller input rows must be replicated across the relevant salts.

Each large-input row must match exactly the required smaller-input rows.

Naively salting both inputs independently can lose valid matches. Replicating both inputs indiscriminately can duplicate results.

### **8.6 Speculative execution**

A scheduler may execute a duplicate copy of a slow task on another worker.

```plaintext
Original task ──────────────── slow
       |
       +── Speculative copy ─── complete
```

The system accepts one valid output and discards the other.

This can mitigate stragglers caused by machine-specific issues.

It does not inherently solve deterministic data skew: both copies may process the same oversized partition.

Speculation also increases resource consumption.

### **8.7 Fault-tolerant query execution**

| Failure              | Possible response                           |
| -------------------- | ------------------------------------------- |
| Worker process crash | Retry affected task or fragment             |
| Lost exchange output | Recompute or retrieve materialized output   |
| Network partition    | Timeout, cancel or retry                    |
| Stale placement      | Refresh metadata and safely replan          |
| Coordinator crash    | Recover durable query state or restart      |
| Snapshot unavailable | Fail rather than mix inconsistent histories |
| Resource exhaustion  | Spill, reschedule or terminate              |

Retrying a query stage requires deterministic or otherwise recoverable semantics.

For financial data, correctness must not be sacrificed to return a partial result that appears complete.

### **8.8 Distributed snapshot consistency**

A distributed query may read several shards at different times.

Without a common consistent snapshot, it could observe:

```plaintext
Shard A: Debit already visible
Shard B: Credit not yet visible
```

A distributed balance report might temporarily show missing money.

Depending on the database, consistent reads may require distributed timestamps, MVCC snapshots, transaction coordination or explicit snapshot barriers.

BankDDS v0.7 uses a sequential, static input model. It does not implement distributed snapshot isolation.

## **9. Cross-platform database comparison**

### **9.1 SQL Server parallel query execution**

SQL Server supports intra-query parallelism through exchange operators, including:

```plaintext
Distribute Streams
Repartition Streams
Gather Streams
```

A representative parallel aggregation plan:

```plaintext
Gather Streams
    |
Global Aggregate
    |
Repartition Streams
    |
Local Aggregate
    |
Parallel Index Scan
```

These exchanges normally coordinate execution threads within the SQL Server engine. They should not be confused with shared-nothing network shuffles between independent database instances.

### **9.2 SQL Server diagnostic example**

```sql
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
SET STATISTICS XML ON;

SELECT
    CustomerId,
    SUM(AmountMinorUnits) AS TotalPayment
FROM dbo.Payments
WHERE Status = 'SETTLED'
GROUP BY CustomerId
OPTION (MAXDOP 8);

SET STATISTICS XML OFF;
SET STATISTICS TIME OFF;
SET STATISTICS IO OFF;
```

Inspect:

| Plan evidence                | Interpretation               |
| ---------------------------- | ---------------------------- |
| Estimated versus actual rows | Cardinality error            |
| Actual rows per thread       | Parallel worker skew         |
| Exchange operators           | Parallel distribution        |
| Memory grant                 | Workspace allocation         |
| Spill warnings               | Insufficient operator memory |
| Wait statistics              | Runtime bottlenecks          |

`MAXDOP 8` sets a maximum degree of parallelism for the query; it does not guarantee eight workers or a parallel plan.

### **9.3 SQL Server distributed queries**

Linked servers and external data-access mechanisms can introduce remote execution and data movement.

The optimizer's ability to push operations to remote sources depends on provider capabilities, query shape and supported semantics.

A remote scan returning millions of rows for local filtering is a common distributed-query anti-pattern.

### **9.4 PostgreSQL parallel execution**

PostgreSQL uses operators such as:

```plaintext
Gather
Gather Merge
Parallel Seq Scan
Partial Aggregate
Finalize Aggregate
Parallel Hash Join
```

Example:

```sql
EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS
)
SELECT
    customer_id,
    SUM(amount_minor_units)
FROM payments
WHERE status = 'SETTLED'
GROUP BY customer_id;
```

Illustrative plan:

```plaintext
Finalize HashAggregate
  Group Key: customer_id
  -> Gather
       Workers Planned: 4
       -> Partial HashAggregate
            -> Parallel Seq Scan on payments
```

Actual plans depend on data, statistics, configuration and available workers.

### **9.5 PostgreSQL partition-wise joins**

Partition-wise join optimization can execute compatible joins separately for corresponding partitions.

```sql
SET enable_partitionwise_join = on;
SET enable_partitionwise_aggregate = on;
```

This can reduce unnecessary intermediate work and improve partition locality.

However, it can increase planning complexity and the number of memory-consuming operators.

Native PostgreSQL partition-wise execution is not automatically multi-host distributed SQL.

### **9.6 PostgreSQL foreign data wrappers**

With `postgres_fdw`, supported predicates, projections, joins and aggregates may be pushed to a remote PostgreSQL server.

```sql
EXPLAIN (VERBOSE)
SELECT
    customer_id,
    SUM(amount_minor_units)
FROM foreign_payments
WHERE status = 'SETTLED'
GROUP BY customer_id;
```

Inspect the remote SQL generated by the foreign scan.

Pushdown eligibility depends on server mappings, expressions, data types and connector capabilities.

### **9.7 MySQL**

MySQL supports cost-based join optimization, hash joins in supported cases, index lookups and partition pruning.

```sql
EXPLAIN FORMAT=TREE
SELECT
    c.customer_id,
    SUM(p.amount_minor_units)
FROM customers c
JOIN payments p
    ON p.customer_id = c.customer_id
WHERE p.status = 'SETTLED'
GROUP BY c.customer_id;
```

Runtime inspection:

```sql
EXPLAIN ANALYZE
SELECT
    c.customer_id,
    SUM(p.amount_minor_units)
FROM customers c
JOIN payments p
    ON p.customer_id = c.customer_id
WHERE p.status = 'SETTLED'
GROUP BY c.customer_id;
```

Standard MySQL/InnoDB is not a general-purpose shared-nothing distributed SQL engine. Distributed execution typically requires additional architecture or technology.

### **9.8 Citus**

Citus extends PostgreSQL with distributed planning and execution.

\#chatgpt-mermaid-\_r_561\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_561\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_561\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_561\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_561\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_561\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_561\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_561\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_561\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_561\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_561\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_561\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_561\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_561\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_561\_ p{margin:0;}#chatgpt-mermaid-\_r_561\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_561\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_561\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_561\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_561\_ .label text,#chatgpt-mermaid-\_r_561\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_561\_ .node rect,#chatgpt-mermaid-\_r_561\_ .node circle,#chatgpt-mermaid-\_r_561\_ .node ellipse,#chatgpt-mermaid-\_r_561\_ .node polygon,#chatgpt-mermaid-\_r_561\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_561\_ .rough-node .label text,#chatgpt-mermaid-\_r_561\_ .node .label text,#chatgpt-mermaid-\_r_561\_ .image-shape .label,#chatgpt-mermaid-\_r_561\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_561\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_561\_ .rough-node .label,#chatgpt-mermaid-\_r_561\_ .node .label,#chatgpt-mermaid-\_r_561\_ .image-shape .label,#chatgpt-mermaid-\_r_561\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_561\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_561\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_561\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_561\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_561\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_561\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_561\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_561\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_561\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_561\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_561\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_561\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_561\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_561\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_561\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_561\_ .icon-shape,#chatgpt-mermaid-\_r_561\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_561\_ .icon-shape p,#chatgpt-mermaid-\_r_561\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_561\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_561\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_561\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_561\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_561\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_561\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_561\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_561\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_561\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_561\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_561\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_561\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_561\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_561\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_561\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_561\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_561\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_561\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_561\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_561\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_561\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_561\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_561\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_561\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_561\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_561\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_561\_ .node rect,#chatgpt-mermaid-\_r_561\_ .node circle,#chatgpt-mermaid-\_r_561\_ .node ellipse,#chatgpt-mermaid-\_r_561\_ .node polygon,#chatgpt-mermaid-\_r_561\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_561\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_561\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_561\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_561\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_561\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL queryCitus coordinatorDistributed plannerTask 1Task 2Task 3PostgreSQL worker APostgreSQL worker BPostgreSQL worker CCoordinator merge

Important planning patterns include:

- Single-shard router queries.
- Co-located distributed joins.
- Reference-table joins.
- Repartitioning where supported.
- Distributed aggregation.
- Coordinator-side processing.

The distribution column is central to efficient query design.

### **9.9 Vitess**

Vitess uses shard-aware query planning and routing for MySQL.

Representative execution flow:

```plaintext
SQL
    → VTGate planner
        → Vindex resolution
            → Targeted route or scatter
                → MySQL tablet execution
                    → Result merge
```

A query containing a suitable Vindex predicate may target a single shard.

Without sufficient routing information, a scatter query may contact many shards.

Vitess's execution architecture and supported distributed operators differ from general MPP analytical engines.

### **9.10 CockroachDB**

CockroachDB combines distributed SQL planning with a range-partitioned, replicated KV layer.

Important architectural concepts:

```plaintext
SQL optimizer
    → Physical SQL plan
        → Distributed SQL processors
            → Range-aware KV requests
                → Replicated storage
```

The optimizer must account for locality, index access, distributed execution and transaction semantics.

SQL execution placement and KV replica placement are related but distinct.

### **9.11 TiDB and TiKV**

TiDB separates SQL processing from distributed storage.

```plaintext
TiDB SQL optimizer
    → Distributed execution plan
        → TiKV coprocessor tasks
        → TiFlash analytical tasks where applicable
```

Predicate and aggregation pushdown can reduce data returned from storage nodes.

TiFlash and MPP execution introduce additional analytical execution and exchange capabilities.

### **9.12 Trino**

Trino is a distributed SQL query engine commonly used for federated analytics.

\#chatgpt-mermaid-\_r_56k\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_56k\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_56k\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_56k\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_56k\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_56k\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_56k\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_56k\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_56k\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_56k\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_56k\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_56k\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_56k\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_56k\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_56k\_ p{margin:0;}#chatgpt-mermaid-\_r_56k\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_56k\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_56k\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_56k\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_56k\_ .label text,#chatgpt-mermaid-\_r_56k\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_56k\_ .node rect,#chatgpt-mermaid-\_r_56k\_ .node circle,#chatgpt-mermaid-\_r_56k\_ .node ellipse,#chatgpt-mermaid-\_r_56k\_ .node polygon,#chatgpt-mermaid-\_r_56k\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_56k\_ .rough-node .label text,#chatgpt-mermaid-\_r_56k\_ .node .label text,#chatgpt-mermaid-\_r_56k\_ .image-shape .label,#chatgpt-mermaid-\_r_56k\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_56k\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_56k\_ .rough-node .label,#chatgpt-mermaid-\_r_56k\_ .node .label,#chatgpt-mermaid-\_r_56k\_ .image-shape .label,#chatgpt-mermaid-\_r_56k\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_56k\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_56k\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_56k\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_56k\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_56k\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_56k\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_56k\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_56k\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_56k\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_56k\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_56k\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_56k\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_56k\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_56k\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_56k\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_56k\_ .icon-shape,#chatgpt-mermaid-\_r_56k\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_56k\_ .icon-shape p,#chatgpt-mermaid-\_r_56k\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_56k\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_56k\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_56k\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_56k\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_56k\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_56k\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_56k\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_56k\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_56k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_56k\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_56k\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_56k\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_56k\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_56k\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_56k\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_56k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_56k\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_56k\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_56k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_56k\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_56k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_56k\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_56k\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_56k\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_56k\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_56k\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_56k\_ .node rect,#chatgpt-mermaid-\_r_56k\_ .node circle,#chatgpt-mermaid-\_r_56k\_ .node ellipse,#chatgpt-mermaid-\_r_56k\_ .node polygon,#chatgpt-mermaid-\_r_56k\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_56k\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_56k\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_56k\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_56k\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_56k\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ClientCoordinatorLogical and distributedplannerStage schedulerWorker AWorker BWorker CConnectors and storage

Important concepts include stages, tasks, splits, drivers, exchanges, connector pushdown, dynamic filtering and cost-based join distribution.

A connector's statistics and pushdown capabilities can materially influence plan quality.

### **9.13 Spark SQL and Databricks**

Spark SQL uses the Catalyst optimization framework and distributed execution stages.

```plaintext
SQL / DataFrame
    → Unresolved logical plan
        → Analyzed logical plan
            → Optimized logical plan
                → Physical plan
                    → Spark execution stages
```

Example:

```python
payments = spark.table("banking.payments")
customers = spark.table("banking.customers")

result = (
    payments
    .filter("status = 'SETTLED'")
    .join(customers, "customer_id")
    .groupBy("region")
    .sum("amount_minor_units")
)

result.explain("formatted")
```

Broadcast hint:

```python
from pyspark.sql.functions import broadcast

result = payments.join(
    broadcast(customers),
    "customer_id"
)
```

Hints should be applied only after validating input size, memory and actual execution behavior.

Databricks additionally provides its own runtime optimizations and execution technologies, including Photon where supported. Photon is not the same execution implementation as standard open-source Spark.

### **9.14 Azure Synapse dedicated SQL pools**

Dedicated SQL pools use distributed execution with table distribution strategies such as hash, round-robin and replication.

Representative DDL:

```sql
CREATE TABLE dbo.Payments (
    PaymentId BIGINT NOT NULL,
    CustomerId BIGINT NOT NULL,
    AmountMinorUnits BIGINT NOT NULL
)
WITH (
    DISTRIBUTION = HASH(CustomerId),
    CLUSTERED COLUMNSTORE INDEX
);
```

Distributed request steps can be investigated through supported DMVs:

```sql
SELECT
    request_id,
    step_index,
    operation_type,
    distribution_type,
    status,
    total_elapsed_time,
    row_count
FROM sys.dm_pdw_request_steps
WHERE request_id = 'QID...'
ORDER BY step_index;
```

Replace the request ID with an actual request from the environment.

Data movement operations are particularly important when diagnosing distributed joins.

### **9.15 BigQuery and Snowflake**

Both platforms provide distributed analytical execution with managed infrastructure and proprietary optimization components.

| Dimension            | BigQuery                            | Snowflake                                 |
| -------------------- | ----------------------------------- | ----------------------------------------- |
| Execution model      | Distributed managed stages          | Distributed virtual warehouse execution   |
| Storage organization | Managed columnar storage            | Micro-partitioned storage                 |
| Optimization focus   | Pruning, shuffle, stage parallelism | Pruning, execution distribution, spilling |
| Diagnostic interface | Execution details and query plan    | Query Profile                             |
| Resource model       | Slots and managed scheduling        | Warehouse compute resources               |

Their internal implementations are not fully exposed through public source code.

### **9.16 Consolidated platform matrix**

| Platform                   | Primary execution scope                | Important optimization mechanisms        |
| -------------------------- | -------------------------------------- | ---------------------------------------- |
| SQL Server                 | Single-engine parallelism              | Exchanges, memory grants, batch mode     |
| PostgreSQL                 | Local and parallel SQL                 | Gather, partition-wise execution         |
| MySQL                      | Local relational execution             | Join ordering, indexes, pruning          |
| Citus                      | Distributed PostgreSQL                 | Router queries, co-location              |
| Vitess                     | Sharded MySQL                          | Vindex routing, scatter reduction        |
| CockroachDB                | Distributed transactional SQL          | Range locality, distributed processors   |
| TiDB                       | Distributed SQL and storage            | Coprocessor pushdown, MPP                |
| Trino                      | Federated distributed analytics        | Exchanges, splits, dynamic filters       |
| Spark SQL                  | Distributed batch and analytical SQL   | Catalyst, shuffle, AQE                   |
| Databricks                 | Managed data engineering and analytics | Spark optimization, Photon               |
| Synapse dedicated SQL pool | MPP SQL analytics                      | Distribution keys, data movement         |
| BigQuery                   | Managed distributed analytics          | Stage execution, pruning, shuffle        |
| Snowflake                  | Distributed cloud analytics            | Micro-partition pruning, query profiling |

All platform examples in this lesson are instructional. No native database or cloud engine was provisioned to execute them.

## **10. Source-code investigation**

### **10.1 Representative source-code map**

| Project     | Investigation area                                        |
| ----------- | --------------------------------------------------------- |
| PostgreSQL  | `src/backend/optimizer/`                                  |
| PostgreSQL  | `src/backend/executor/nodeGather.c`                       |
| PostgreSQL  | `src/backend/executor/nodeHashjoin.c`                     |
| MySQL       | `sql/join_optimizer/`                                     |
| MySQL       | `sql/iterators/`                                          |
| Citus       | `src/backend/distributed/planner/`                        |
| Vitess      | `go/vt/vtgate/planbuilder/`                               |
| Vitess      | `go/vt/vtgate/engine/`                                    |
| CockroachDB | `pkg/sql/opt/`                                            |
| CockroachDB | `pkg/sql/distsql/`                                        |
| TiDB        | `pkg/planner/`                                            |
| Trino       | `core/trino-main/src/main/java/io/trino/sql/planner/`     |
| Spark       | `sql/catalyst/`                                           |
| Spark       | `sql/core/src/main/scala/org/apache/spark/sql/execution/` |

These are representative investigation entry points. Exact paths and class names can change between releases.

### **10.2 PostgreSQL investigation**

Trace:

```plaintext
PlannerInfo
    → RelOptInfo
        → Path alternatives
            → Cheapest paths
                → Plan construction
                    → Executor nodes
```

Focus on how PostgreSQL represents parallel paths, parameterized paths, join paths and partitioned relations.

### **10.3 CockroachDB optimizer investigation**

Investigate the relationship between:

```plaintext
Memo groups
    → Logical expressions
        → Physical properties
            → Exploration rules
                → Costing
                    → Physical plan construction
```

This provides a useful connection between the Cascades concepts from Lesson 26 and a distributed transactional SQL system.

### **10.4 Spark investigation**

Representative classes and concepts to investigate:

| Component             | Responsibility               |
| --------------------- | ---------------------------- |
| Catalyst Analyzer     | Resolve logical expressions  |
| Catalyst Optimizer    | Logical transformations      |
| SparkPlanner          | Physical planning strategies |
| ShuffleExchangeExec   | Shuffle boundary             |
| BroadcastExchangeExec | Broadcast materialization    |
| BroadcastHashJoinExec | Broadcast hash join          |
| SortMergeJoinExec     | Sort-merge join              |
| AdaptiveSparkPlanExec | Adaptive execution           |
| AQEShuffleReadExec    | Adaptive shuffle consumption |

The investigation should trace an actual SQL query from logical plan through physical plan and runtime adaptation.

### **10.5 Trino investigation**

Follow the progression:

```plaintext
Logical plan
    → Cost-based transformations
        → Exchange insertion
            → Distributed plan fragments
                → Stage execution
                    → Tasks and operators
```

Study how connector statistics influence join distribution, and how dynamic filtering can reduce probe-side scanning.

### **10.6 Investigation status**

The actual BankDDS v0.6 package was accessed, and its six inherited implementation modules were inspected at the interface level. The full inherited sharding implementation was inspected for integration.

No upstream database source repository was checked out, compiled or live-verified. The source-code map above is a structured investigation guide rather than a claim that every upstream implementation was inspected during this lesson.

## **11. Build from scratch — BankDDS v0.7**

### **11.1 Actual implementation deliverable**

**BankDDS v0.7 — Distributed Query Optimizer**

Extended directly from the actual BankDDS v0.6 package

Download complete BankDDS v0.7 package

Complete regression suite

# **96 / 96**

Actual execution duration

# **0.394 s**

Inherited tests passed

# **79**

New tests passed

# **17**

All 24 inherited files preserved byte-for-byte

Actual inherited PartitionMap integration

28-file ZIP archive integrity verified

### **11.2 Inherited baseline verification**

Before adding the new query module, I extracted the actual `bankdds_v06.zip` and executed its original regression suite.

```plaintext
----------------------------------------------------------------------
Ran 79 tests in 0.362s

OK
```

The inherited implementation remains unchanged.

| Module                 | Existing capability                       | Role in v0.7    |
| ---------------------- | ----------------------------------------- | --------------- |
| `simulator.py`         | Deterministic network and logical clocks  | Preserved       |
| `consistency.py`       | Replicated registers and history checking | Preserved       |
| `raft.py`              | Educational consensus                     | Preserved       |
| `replication.py`       | Committed-prefix projections              | Preserved       |
| `transactions.py`      | SQLite-backed 2PC                         | Preserved       |
| `sharding.py`          | Partition maps, epochs and routing        | Directly reused |
| `distributed_query.py` | Distributed relational execution          | New             |

### **11.3 Implementation scope**

The new engine implements a restricted distributed relational workload.

| Capability                               | Implementation  |
| ---------------------------------------- | --------------- |
| Partition-aware table placement          | Implemented     |
| Equality predicate pruning               | Implemented     |
| Predicate pushdown                       | Implemented     |
| Projection pushdown                      | Implemented     |
| Scatter-gather scan                      | Implemented     |
| Exact local row and NDV statistics       | Implemented     |
| Approximate cardinality estimation       | Implemented     |
| Partial and final SUM                    | Implemented     |
| Co-located inner equijoin                | Implemented     |
| Broadcast-left and broadcast-right joins | Implemented     |
| Repartition join                         | Implemented     |
| Alternative-plan comparison              | Implemented     |
| Deterministic exchange-byte accounting   | Implemented     |
| Centralized result verification          | Tested          |
| Worker failure injection                 | Implemented     |
| Stale placement rejection                | Implemented     |
| SQL parser and binder                    | Not implemented |
| General multi-join memo optimizer        | Not implemented |
| Actual network execution                 | Not implemented |
| Distributed MVCC snapshot                | Not implemented |

### **11.4 Implementation architecture**

### **11.5 New package files**

```plaintext
bankdds_v07/
├── All 24 inherited v0.6 files
├── distributed_query.py
├── test_distributed_query.py
├── README-v07.md
└── regression-v07.txt
```

### **11.6 Actual distributed table implementation**

The `Table` class uses the inherited `PartitionMap` directly.

```python
class Table:
    def __init__(self, mapping, columns, key, rows):
        self.mapping, self.epoch = (
            mapping,
            mapping.epoch
        )

        self.columns, self.key = tuple(columns), key

        if (
            len(set(self.columns)) != len(self.columns)
            or key not in self.columns
        ):
            raise ValueError('schema')

        self.parts = {
            s: []
            for s in mapping.shards
        }

        for row in rows:
            if (
                set(row) != set(self.columns)
                or any(
                    type(v) not in (str, int)
                    for v in row.values()
                )
                or not isinstance(row[key], str)
                or not row[key]
            ):
                raise ValueError('row')

            owner = mapping.route(row[key]).shard
            self.parts[owner].append(dict(row))
```

The implementation deliberately restricts values to non-null strings and integers.

Partition keys must be nonempty strings.

Duplicate rows are allowed because SQL inner joins ordinarily use bag semantics rather than set semantics.

### **11.7 Placement epoch validation**

```python
def check(self):
    if self.epoch != self.mapping.epoch:
        raise StaleRoute('table placement epoch')
```

A table records the catalog epoch under which it was constructed.

If the inherited partition map changes ownership, the query engine rejects the obsolete table rather than silently reading incorrectly placed data.

This is a conservative correctness decision.

The current implementation requires rebuilding the table from authoritative input after a placement change. It does not automatically migrate relational rows with the inherited key-value store.

### **11.8 Actual local statistics**

```python
def stats(self):
    self.check()

    return {
        s: {
            'rows': len(rs),
            'bytes': sum(map(wire, rs)),
            'ndv': {
                c: len({r[c] for r in rs})
                for c in self.columns
            }
        }
        for s, rs in self.parts.items()
    }
```

These statistics are calculated exactly from the current in-memory rows.

This is useful for controlled experiments but expensive for production-scale data.

A production implementation would maintain or sample statistics separately rather than scanning every table whenever the planner compares alternatives.

### **11.9 Actual scan representation**

```python
from dataclasses import dataclass

@dataclass(frozen=True)
class Scan:
    table: Table
    columns: tuple
    equal: tuple = ()
```

A query specifies:

- Input table.
- Required output columns.
- Equality predicates.

Example:

```python
query = Scan(
    table=payments,
    columns=('customer_id', 'amount'),
    equal=(('status', 'SETTLED'),)
)
```

There is no SQL parser. The structured query object represents a restricted bound relational operation.

### **11.10 Actual shard pruning**

The core pruning behavior is:

```python
for c, v in self.equal:
    if c == self.table.key:
        return (
            (self.table.mapping.route(v).shard,)
            if isinstance(v, str) and v
            else ()
        )

return self.table.mapping.shards
```

An equality predicate on the distribution key selects one shard.

Other predicates do not establish shard ownership and therefore require scatter execution.

Contradictory predicates remain subject to exact filtering during execution.

### **11.11 Actual cardinality estimation**

```python
def estimate(self):
    stats = self.table.stats()
    n = 0.0
    b = 0.0

    for s in self.targets():
        st = stats[s]
        count = float(st['rows'])

        for c, v in self.equal:
            count /= max(1, st['ndv'][c])

        n += count

        b += (
            count
            * st['bytes']
            / max(1, st['rows'])
            * len(self.columns)
            / len(self.table.columns)
        )

    return n, b
```

The model uses uniform equality selectivity and estimates projected width proportionally to the number of selected columns.

It does not yet model most-common values, correlations, actual projected column widths or join output cardinality.

This is intentionally a simple estimator whose errors can be investigated.

### **11.12 Actual scan execution**

```python
def scan(self, q):
    if q.table.mapping is not self.mapping:
        raise ValueError('different map')

    out = {
        s: []
        for s in self.mapping.shards
    }

    for s in q.targets():
        self.ready(s)

        for r in q.table.parts[s]:
            self.scanned[s] += 1

            if all(r[c] == v for c, v in q.equal):
                out[s].append({
                    c: r[c]
                    for c in q.columns
                })

    return out
```

Predicate and projection pushdown happen before any gather or join exchange.

The engine records the number of input rows examined per worker.

### **11.13 Actual network-byte accounting**

```python
import json

def wire(row):
    return len(
        json.dumps(
            row,
            sort_keys=True,
            separators=(',', ':')
        ).encode()
    )
```

Exchange accounting:

```python
def send(self, kind, source, target, row):
    self.ready(source)

    if target is not None:
        self.ready(target)

    if source != target:
        self.bytes[kind] += wire(row)
```

The coordinator is represented by destination `None`.

The byte counter measures serialized JSON payload lengths for simulated remote transfers.

It excludes TCP/IP headers, RPC framing, compression, encryption, retransmission and message-batch overhead.

These are actual deterministic payload counts from the implementation, not measured physical network traffic.

### **11.14 Actual alternative-plan enumeration**

```python
def alternatives(self, l, r, lk, rk):
    if (
        lk not in l.columns
        or rk not in r.columns
        or l.table.mapping is not self.mapping
        or r.table.mapping is not self.mapping
    ):
        raise ValueError('join schema/map')

    ln, lb = l.estimate()
    rn, rb = r.estimate()

    n = len(self.mapping.shards)

    plans = {
        'broadcast_right': rb * (n - 1),
        'broadcast_left': lb * (n - 1),
        'shuffle': (lb + rb) * (1 - 1/n)
    }

    if (
        l.table.key == lk
        and r.table.key == rk
    ):
        plans['colocated'] = 0.0

    return plans
```

The optimizer compares modeled exchange bytes.

Because both tables must reference the same actual `PartitionMap`, compatible partition-key joins can use co-located execution.

### **11.15 Plan selection**

```python
plans = self.alternatives(l, r, lk, rk)

strategy = strategy or min(
    plans,
    key=plans.get
)

if strategy not in plans:
    raise ValueError('invalid strategy')
```

A caller can allow automatic selection or explicitly force a supported join strategy for controlled comparisons.

The current cost function does not include CPU, memory, output gathering, skew or latency.

### **11.16 Actual repartition and broadcast implementation**

The executor uses one common redistribution routine.

```python
def redistribute(parts, key, broadcast):
    out = {
        s: []
        for s in self.mapping.shards
    }

    for src, rs in parts.items():
        for row in rs:
            value = row[key]

            targets = (
                self.mapping.shards
                if broadcast
                else (
                    self.mapping.route(
                        str(value)
                    ).shard,
                )
            )

            for dst in targets:
                self.send(
                    strategy,
                    src,
                    dst,
                    row
                )

                out[dst].append(row)

    return out
```

For broadcast, each input row is delivered to all workers.

For shuffle, each input row is assigned to one destination.

The shuffle hashes the string representation of join values. Integer and string representations may therefore share a destination, but the subsequent exact equality comparison still distinguishes their types.

### **11.17 Actual local hash join**

```python
from collections import defaultdict

out = {
    s: []
    for s in self.mapping.shards
}

for s in self.mapping.shards:
    if not a[s] or not b[s]:
        continue

    self.ready(s)

    index = defaultdict(list)

    for row in b[s]:
        index[row[rk]].append(row)

    for row in a[s]:
        for other in index[row[lk]]:
            out[s].append({
                'left': row,
                'right': other
            })

    self.join_work[s] += (
        len(a[s])
        + len(b[s])
        + len(out[s])
    )

return self.gather(out)
```

The hash table stores a list of matching rows for every key.

This preserves duplicate multiplicities.

For example:

```plaintext
Left key A:  3 rows
Right key A: 4 rows

Join output: 3 × 4 = 12 rows
```

Using a dictionary that retains only one row per key would produce incorrect SQL bag semantics.

### **11.18 Actual partial and final aggregation**

```python
def aggregate(self, q, group, amount):
    if (
        group not in q.columns
        or amount not in q.columns
    ):
        raise ValueError('aggregate columns')

    result = defaultdict(int)

    for s, rs in self.scan(q).items():
        local = defaultdict(int)

        for r in rs:
            if type(r[amount]) is not int:
                raise ValueError('integer sum')

            local[r[group]] += r[amount]

        for k, v in local.items():
            self.send(
                'partial',
                s,
                None,
                {'group': k, 'sum': v}
            )

            result[k] += v

    return dict(result)
```

The implementation supports grouped integer SUM.

Python integers provide arbitrary-precision arithmetic, but this model does not implement SQL numeric type coercion, NULL behavior, fixed-width overflow or currency validation.

### **11.19 Actual plan explanation**

```python
def explain(self, l, r, lk, rk):
    plans = self.alternatives(l, r, lk, rk)

    return {
        'left_targets': l.targets(),
        'right_targets': r.targets(),
        'left_estimate': l.estimate(),
        'right_estimate': r.estimate(),
        'exchange_byte_estimates': plans,
        'selected': min(plans, key=plans.get)
    }
```

This exposes the optimizer's assumptions rather than returning an unexplained strategy.

### **11.20 Complexity analysis**

Let \\(L\\) and \\(R\\) be the input row counts, \\(N\\) the worker count and \\(J\\) the output row count.

| Operation          | Approximate complexity                   |
| ------------------ | ---------------------------------------- |
| Table construction | \\(O(L)\\), excluding key hashing cost   |
| Exact statistics   | \\(O(L \times C)\\), for \\(C\\) columns |
| Scan               | \\(O(L)\\), or selected-shard rows       |
| Local hash join    | Expected \\(O(L+R+J)\\)                  |
| Broadcast right    | \\(O(NR)\\) distribution work            |
| Repartition both   | \\(O(L+R)\\) distribution work           |
| Grouped SUM        | Expected \\(O(L)\\)                      |
| Final gather       | \\(O(J)\\) for join output               |

Memory consumption includes all materialized inputs, redistributed rows, hash tables and result rows.

The implementation is not a bounded-memory execution engine.

### **11.21 Actual execution experiment**

I executed all four supported join strategies against the same dataset:

```plaintext
Workers:       A, B, C
Left rows:     40
Right rows:    15
Join key NDV:  7
Join type:     Inner equijoin
Output rows:   86
```

Both tables were initially distributed by the join key.

### **Actual serialized payload accounting**

All strategies produced the same 86 result rows

Join redistribution

Result gather

0 B1.5K B3K B4.5K B6K BCo-locatedBroadcast RBroadcast LShuffle

| Strategy        | Total payload |
| --------------- | ------------- |
| Co-located      | 4,392 B       |
| Broadcast right | 4,882 B       |
| Broadcast left  | 5,732 B       |
| Shuffle         | 4,392 B       |

The shuffle transferred zero remote join-input bytes because the inputs already satisfied the required placement.

This exposes a limitation of the simplified shuffle cost model: it assumes uniform independent movement even when existing distribution makes movement unnecessary.

The executor accounts for actual simulated destinations correctly; the estimator is less precise.

### **11.22 Actual worker-level join work**

Co-located

Broadcast right

Broadcast left

0255075100ABC

The work counter is defined as:

\\[ Work_i=InputLeft_i+InputRight_i+Output_i \\]

It is an actual operation-volume proxy recorded by the implementation, not measured CPU time.

Broadcasting the larger left relation creates more replicated input work.

### **11.23 Centralized reference verification**

The regression suite independently calculates the expected join result using a centralized nested-loop expression:

```python
expected = [
    {'left': a, 'right': b}
    for a in left_rows
    for b in right_rows
    if a['id'] == b['id']
]
```

Results are compared as multisets:

```python
from collections import Counter

def bag(rows):
    return Counter(
        json.dumps(r, sort_keys=True)
        for r in rows
    )
```

This checks both row contents and duplicate multiplicities without incorrectly requiring a specific unordered execution sequence.

### **11.24 Actual failure handling**

An offline worker is represented by an injected failure flag.

```python
class WorkerUnavailable(RuntimeError):
    pass

def ready(self, s):
    if s in self.offline:
        raise WorkerUnavailable(s)
```

A required worker failure raises an exception rather than returning an apparently complete partial result.

A pruned, irrelevant offline worker does not prevent a targeted query from succeeding.

This is a sequential failure model, not actual process termination or network fault injection.

### **11.25 Implementation files**

| File                      | Purpose                       |
| ------------------------- | ----------------------------- |
| bankdds_v07.zip           | Complete 28-file package      |
| distributed_query.py      | Planner and executor          |
| test_distributed_query.py | New regression tests          |
| README-v07.md             | Usage and limitations         |
| regression-v07.txt        | Actual complete test evidence |

Run locally:

```bash
unzip bankdds_v07.zip -d bankdds_v07

cd bankdds_v07

python3 -m unittest -v
```

Python 3.10 or later is required. No third-party dependencies are necessary.

## **12. Performance engineering and diagnostics**

### **12.1 Distributed query forensic methodology**

A distributed query investigation should proceed through the following layers:

```plaintext
Query semantics
    → Logical plan
        → Estimated cardinalities
            → Physical operators
                → Distribution properties
                    → Exchange volumes
                        → Worker-level actual rows
                            → Memory and spill
                                → Critical-path timing
                                    → Resource contention
```

Do not immediately optimize the operator with the highest estimated cost percentage.

That estimate may be inaccurate, and the true bottleneck may be a downstream exchange or a single overloaded worker.

### **12.2 Execution-plan comparison**

Consider an illustrative analytical query.

**Plan A — inefficient:**

```plaintext
Coordinator Aggregate
  Gather 50,000,000 rows
    Distributed Join
      Shuffle Payments
      Broadcast Customers
```

**Plan B — optimized:**

```plaintext
Final Aggregate
  Gather 600 partial rows
    Partial Aggregate
      Co-located Join
        Filtered Payment Scan
        Projected Customer Scan
```

| Metric                  | Plan A     | Plan B |
| ----------------------- | ---------- | ------ |
| Gather rows             | 50 million | 600    |
| Gather row width        | 100 B      | 40 B   |
| Gather payload          | 5 GB       | 24 KB  |
| Join redistribution     | Required   | None   |
| Final aggregation input | 50 million | 600    |

These are illustrative values, not measurements from a native engine.

The final gather alone is reduced by approximately 208,333 times.

### **12.3 Inclusive and exclusive operator timing**

Inclusive operator time may include time spent waiting for child operators.

Exclusive time attempts to isolate work attributable to the operator itself.

Distributed pipelines complicate this interpretation because:

- Producers and consumers overlap.
- Workers execute concurrently.
- Network waiting may appear in several operators.
- Blocking operators delay downstream execution.
- Per-task elapsed times cannot simply be summed into query wall-clock time.

A critical-path analysis is more informative than adding every reported operator duration.

### **12.4 Exchange amplification**

Define:

\\[ ExchangeAmplification= \frac{InternalExchangeBytes}{FinalResultBytes} \\]

A query that transfers 20 GB internally to return 10 MB has an amplification factor of 2,000.

A high value is not automatically incorrect, but it identifies an opportunity to investigate pushdown, co-location and join strategy.

### **12.5 Worker skew**

Define:

\\[ Skew\_{max}= \frac{\max_i Work_i} {\frac1N\sum_i Work_i} \\]

Other useful measures include maximum-to-median duration, coefficient of variation and the ratio of the largest shuffle partition to the median partition.

### **12.6 Proposed production metrics**

| Metric                             | Purpose                    |
| ---------------------------------- | -------------------------- |
| `dds_query_duration_seconds`       | End-to-end latency         |
| `dds_query_stage_duration_seconds` | Stage timing               |
| `dds_query_planning_seconds`       | Optimizer overhead         |
| `dds_query_fanout`                 | Participating worker count |
| `dds_query_rows_scanned_total`     | Scan volume                |
| `dds_query_rows_returned_total`    | Result volume              |
| `dds_exchange_bytes_total`         | Exchange payload volume    |
| `dds_exchange_wait_seconds_total`  | Communication backpressure |
| `dds_query_spill_bytes_total`      | Spill volume               |
| `dds_worker_skew_ratio`            | Execution imbalance        |
| `dds_query_cardinality_qerror`     | Estimation quality         |
| `dds_query_replans_total`          | Adaptive replanning        |
| `dds_query_retries_total`          | Failure recovery           |
| `dds_query_failures_total`         | Failed execution           |
| `dds_query_stale_epoch_total`      | Invalid placement metadata |

These are proposed instrumentation definitions. BankDDS v0.7 exposes in-memory counters but does not export live Prometheus or OpenTelemetry metrics.

### **12.7 PromQL — query latency**

```promql
histogram_quantile(
  0.99,
  sum by (le, workload) (
    rate(dds_query_duration_seconds_bucket[5m])
  )
)
```

### **12.8 PromQL — exchange traffic**

```promql
sum by (exchange_type) (
  rate(dds_exchange_bytes_total[5m])
)
```

### **12.9 PromQL — worker imbalance**

```promql
max(
  sum by (worker) (
    rate(dds_query_rows_scanned_total[5m])
  )
)
/
avg(
  sum by (worker) (
    rate(dds_query_rows_scanned_total[5m])
  )
)
```

Production monitoring must handle missing workers and zero denominators.

### **12.10 Illustrative distributed execution dashboard**

### **Distributed query execution profile**

Synthetic data

Query duration

# **12.8 s**

Shuffle volume

# **8.4 GB**

Maximum worker skew

# **3.7×**

Spill volume

# **2.1 GB**

**Stage durations**

0 s2 s4 s6 s8 sScanShuffleJoinAggregateGather

**Worker join-stage duration**

0 s2 s4 s6 s8 sABCDEF

Worker C is the straggler. Stage durations can overlap, so their sum need not equal end-to-end query duration.

### **12.11 OpenTelemetry trace structure**

```plaintext
distributed.query
├── optimizer.bind
├── optimizer.statistics
├── optimizer.search
├── scheduler.allocate
├── stage.scan
│   ├── worker.A.scan
│   ├── worker.B.scan
│   └── worker.C.scan
├── stage.exchange
├── stage.join
│   ├── worker.A.join
│   ├── worker.B.join
│   └── worker.C.join
├── stage.aggregate
└── result.gather
```

Useful span attributes include query fingerprint, plan fingerprint, stage ID, operator type, worker identity, exchange type, actual rows, estimated rows, bytes transferred and spill bytes.

Avoid placing account identifiers or raw sensitive SQL parameters in metric labels.

### **12.12 C# bounded scatter-gather example**

```csharp
public sealed record ShardTarget(
    string ShardId,
    long Epoch
);

public interface IShardQueryClient
{
    Task<IReadOnlyList<T>> ExecuteAsync<T>(
        ShardTarget target,
        string queryId,
        CancellationToken cancellationToken
    );
}

public sealed class DistributedQueryRunner(
    IShardQueryClient client)
{
    public async Task<IReadOnlyList<T>> ExecuteAsync<T>(
        IReadOnlyList<ShardTarget> targets,
        string queryId,
        int maxConcurrency,
        CancellationToken cancellationToken)
    {
        using var gate = new SemaphoreSlim(maxConcurrency);
        using var linked =
            CancellationTokenSource.CreateLinkedTokenSource(
                cancellationToken
            );

        var tasks = targets.Select(async target =>
        {
            await gate.WaitAsync(linked.Token);

            try
            {
                return await client.ExecuteAsync<T>(
                    target,
                    queryId,
                    linked.Token
                );
            }
            catch
            {
                linked.Cancel();
                throw;
            }
            finally
            {
                gate.Release();
            }
        }).ToArray();

        var results = await Task.WhenAll(tasks);

        return results.SelectMany(x => x).ToArray();
    }
}
```

This illustrates bounded concurrent requests and cooperative cancellation.

It is not a complete distributed query engine: it materializes results, lacks a shared snapshot token, does not implement streaming backpressure and assumes remote clients honor cancellation.

The C# example was not compiled or executed.

## **13. Practical implementation laboratories**

### **13.1 Laboratory A — Create distributed relations**

```python
from sharding import PartitionMap
from distributed_query import Table, Scan, Engine

mapping = PartitionMap(
    ['A', 'B', 'C'],
    buckets=64
)

customers = Table(
    mapping,
    columns=('customer_id', 'region'),
    key='customer_id',
    rows=[
        {'customer_id': 'C1', 'region': 'SG'},
        {'customer_id': 'C2', 'region': 'MY'},
        {'customer_id': 'C3', 'region': 'SG'}
    ]
)

payments = Table(
    mapping,
    columns=(
        'customer_id',
        'amount',
        'status'
    ),
    key='customer_id',
    rows=[
        {
            'customer_id': 'C1',
            'amount': 10000,
            'status': 'SETTLED'
        },
        {
            'customer_id': 'C2',
            'amount': 20000,
            'status': 'SETTLED'
        },
        {
            'customer_id': 'C3',
            'amount': 30000,
            'status': 'PENDING'
        }
    ]
)
```

Both tables use the same partition map and distribution key.

This makes a co-located join eligible.

### **13.2 Laboratory B — Targeted query execution**

```python
query = Scan(
    payments,
    columns=('customer_id', 'amount'),
    equal=(('customer_id', 'C1'),)
)

engine = Engine(mapping)

result = engine.gather(
    engine.scan(query)
)

print(result)
print(engine.scanned)
print(engine.bytes)
```

Expected result:

```python
[
    {
        'customer_id': 'C1',
        'amount': 10000
    }
]
```

Only the shard owning `C1` needs to be scanned.

Equivalent targeted pruning behavior passed the actual regression suite.

### **13.3 Laboratory C — Compare join alternatives**

```python
left = Scan(
    customers,
    columns=('customer_id', 'region')
)

right = Scan(
    payments,
    columns=('customer_id', 'amount'),
    equal=(('status', 'SETTLED'),)
)

engine = Engine(mapping)

explanation = engine.explain(
    left,
    right,
    'customer_id',
    'customer_id'
)

print(explanation)
```

The optimizer should select `colocated` because its modeled redistribution cost is zero.

### **13.4 Laboratory D — Execute every strategy**

```python
for strategy in [
    'colocated',
    'broadcast_right',
    'broadcast_left',
    'shuffle'
]:
    engine = Engine(mapping)

    result = engine.join(
        left,
        right,
        'customer_id',
        'customer_id',
        strategy
    )

    print(
        strategy,
        len(result),
        dict(engine.bytes),
        dict(engine.join_work)
    )
```

All four strategies should return equivalent join results.

Their communication and replicated input work may differ.

### **13.5 Laboratory E — Partial aggregation**

```python
query = Scan(
    payments,
    columns=('customer_id', 'amount'),
    equal=(('status', 'SETTLED'),)
)

engine = Engine(mapping)

result = engine.aggregate(
    query,
    group='customer_id',
    amount='amount'
)

print(result)
print(engine.bytes)
```

Expected result:

```python
{
    'C1': 10000,
    'C2': 20000
}
```

The pending payment is excluded before aggregation.

### **13.6 Laboratory F — Non-co-located join**

Create another payments table distributed by payment identity rather than customer identity.

```python
distributed_payments = Table(
    mapping,
    columns=(
        'payment_id',
        'customer_id',
        'amount'
    ),
    key='payment_id',
    rows=[
        {
            'payment_id': 'P1',
            'customer_id': 'C1',
            'amount': 10000
        },
        {
            'payment_id': 'P2',
            'customer_id': 'C2',
            'amount': 20000
        }
    ]
)

right = Scan(
    distributed_payments,
    ('customer_id', 'amount')
)

engine = Engine(mapping)

print(
    engine.alternatives(
        left,
        right,
        'customer_id',
        'customer_id'
    )
)
```

`colocated` is no longer eligible.

The engine must compare broadcast and repartition alternatives.

### **13.7 Laboratory G — Hot-key skew**

```python
hot_table = Table(
    mapping,
    ('customer_id', 'amount'),
    'customer_id',
    [
        {
            'customer_id': 'CLEARING',
            'amount': i
        }
        for i in range(10000)
    ]
)

for shard, stats in hot_table.stats().items():
    print(shard, stats['rows'])
```

All 10,000 records belong to one owner.

This demonstrates that a uniform hash function cannot divide one logical key across independent owners without changing the placement semantics.

The regression suite executed an equivalent 100-row extreme-skew experiment.

### **13.8 Laboratory H — Worker failure and pruning**

```python
owner = mapping.route('C1').shard

offline = [
    s for s in mapping.shards
    if s != owner
]

engine = Engine(
    mapping,
    offline=offline
)

result = engine.gather(
    engine.scan(
        Scan(
            payments,
            ('amount',),
            (('customer_id', 'C1'),)
        )
    )
)

print(result)
```

The targeted query succeeds because its required owner remains available.

A scatter query requiring offline workers should fail.

This demonstrates that partition pruning reduces the failure surface as well as communication cost.

### **13.9 Laboratory I — Stale placement rejection**

```python
from sharding import Store, StaleRoute

store = Store(mapping)

bucket = mapping.bucket('C1')

source = mapping.owners[bucket]

target = next(
    s for s in mapping.shards
    if s != source
)

store.begin_move(bucket, target)
store.cutover()

try:
    Engine(mapping).scan(
        Scan(payments, ('amount',))
    )
except StaleRoute:
    print('Obsolete table placement rejected')
```

The inherited store migration increments the partition-map epoch.

The query table detects the change and refuses to execute using its obsolete placement.

This exact integration behavior was tested.

### **13.10 Actual regression suite**

# **96 tests passed**

79 inherited + 17 new tests

test_colocated

Co-located join matches centralized reference

PASS

test_broadcast_right

Broadcast-right bag correctness

PASS

test_broadcast_left

Broadcast-left bag correctness

PASS

test_shuffle

Shuffle join correctness

PASS

test_nonlocal

Non-co-located join and actual redistribution

PASS

test_prune

Partition pruning and projection

PASS

test_aggregate

Partial and final SUM correctness

PASS

test_failure

Required worker failure rejection

PASS

test_pruned_failure

Irrelevant worker failures tolerated

PASS

test_epoch

Actual inherited migration invalidates obsolete table

PASS

test_stats

Exact partition row statistics

PASS

test_explain

Eligible co-located strategy selection

PASS

test_bytes

Exact broadcast payload accounting

PASS

test_skew

Extreme hot-key placement

PASS

test_empty

Empty-input join correctness

PASS

test_invalid

Invalid projection rejection

PASS

test_map

Incompatible partition-map rejection

PASS

Actual terminal output:

```plaintext
----------------------------------------------------------------------
Ran 96 tests in 0.394s

OK
```

The regression duration is a local execution measurement, not a distributed performance benchmark.

### **13.11 Extended laboratory roadmap**

| Lab   | Experiment                                | Status   |
| ----- | ----------------------------------------- | -------- |
| 01–17 | New query-engine regression cases         | Executed |
| 18    | Four-strategy payload comparison          | Executed |
| 19    | Worker-level join work comparison         | Executed |
| 20    | SQL Server parallel worker skew           | Proposed |
| 21    | PostgreSQL partition-wise join            | Proposed |
| 22    | MySQL partition pruning                   | Proposed |
| 23    | Citus co-located versus repartition join  | Proposed |
| 24    | Vitess targeted versus scatter query      | Proposed |
| 25    | Trino broadcast versus partitioned join   | Proposed |
| 26    | Spark AQE join conversion                 | Proposed |
| 27    | Spark skew-partition splitting            | Proposed |
| 28    | Synapse distributed request forensics     | Proposed |
| 29    | Runtime Bloom filter effectiveness        | Proposed |
| 30    | Distributed snapshot consistency          | Proposed |
| 31    | Exchange backpressure and bounded buffers | Proposed |
| 32    | Worker termination during execution       | Proposed |
| 33    | Shuffle spill and recovery                | Proposed |
| 34    | Cost-model calibration                    | Proposed |
| 35    | End-of-day financial query reconciliation | Proposed |

## **14. Enterprise banking case study**

### **14.1 Banking workload**

Consider a banking platform with the following illustrative data volumes.

| Relation          | Rows        | Distribution |
| ----------------- | ----------- | ------------ |
| Customers         | 30 million  | CustomerId   |
| Accounts          | 80 million  | AccountId    |
| Payments          | 2 billion   | PaymentId    |
| LedgerEntries     | 5 billion   | AccountId    |
| CurrencyReference | 200         | Replicated   |
| DailyBalances     | 500 million | AccountId    |

The operational partitioning strategy favors account-local transaction processing.

The analytical workload frequently joins data by customer, payment, legal entity, currency and accounting period.

No single distribution key optimizes every access pattern.

### **14.2 End-of-day financial aggregation**

```sql
SELECT
    LegalEntity,
    Currency,
    SUM(DebitMinorUnits) AS TotalDebit,
    SUM(CreditMinorUnits) AS TotalCredit
FROM LedgerEntries
WHERE PostingDate >= @StartDate
  AND PostingDate < @EndDate
GROUP BY
    LegalEntity,
    Currency;
```

An efficient distributed plan:

```plaintext
Final aggregation
    → Gather partial results
        → Partial aggregation per shard
            → Project required columns
                → Filter posting period
                    → Pruned ledger partitions
```

The optimizer should avoid transferring individual ledger entries when mergeable partial aggregates are sufficient.

### **14.3 Illustrative exchange reduction**

Suppose the daily workload contains:

- 500 million ledger entries.
- 64 participating workers.
- 40 legal entities.
- 20 currencies.
- 48 bytes per projected ledger row.

Without partial aggregation:

\\[ 500000000\times48=24GB \\]

With at most 800 group combinations per worker:

\\[ 64\times40\times20=51200 \\]

Assuming 64 bytes per partial aggregate:

\\[ 51200\times64=3.2768MB \\]

### **Modeled end-of-day exchange reduction**

Raw projected ledger rows

**24 GB**

Partial aggregate payload

**3.28 MB**

# **99.986% reduction**

Illustrative upper bound on partial group count; excludes protocol overhead and other execution stages.

The financial aggregation remains exact if all workers read a compatible snapshot and use correct numeric and grouping semantics.

### **14.4 Financial correctness versus query speed**

A fast report is not necessarily a correct report.

Suppose a transfer of SGD 100 has:

```plaintext
Debit shard:  -100 SGD
Credit shard: +100 SGD
```

A report reading the debit after commitment and the credit before visibility can produce:

```plaintext
Observed net movement: -100 SGD
```

This is a distributed read-consistency problem, not an aggregation arithmetic problem.

### **14.5 Financial query invariants**

A production financial query should preserve:

\\[ \sum Debit=\sum Credit \\]

Within the appropriate currency, legal entity and accounting scope.

Additional invariants include:

- Every required acknowledged payment appears in the report.
- Journal postings are complete and associated with the correct payment.
- Duplicate operations do not inflate aggregates.
- Currency units are never mixed without explicit conversion.
- Snapshot boundaries are consistent.
- Reconciliation evidence is independently verifiable.

A balanced total alone cannot prove that every payment is present.

### **14.6 Account statement query**

```sql
SELECT
    EntryId,
    PostingDate,
    AmountMinorUnits,
    SUM(AmountMinorUnits) OVER (
        ORDER BY PostingDate, EntryId
        ROWS UNBOUNDED PRECEDING
    ) AS RunningMovement
FROM LedgerEntries
WHERE AccountId = @AccountId
ORDER BY PostingDate, EntryId;
```

If `AccountId` is the distribution key:

```plaintext
Route to one shard
    → Partition pruning
        → Ordered index access
            → Window aggregation
```

The running movement is not necessarily the account's absolute balance. A statement covering only a limited period also needs the correct opening balance.

### **14.7 Fraud detection query**

A fraud investigation may identify accounts connected to a suspicious merchant.

```sql
SELECT
    p.AccountId,
    COUNT(*) AS PaymentCount,
    SUM(p.AmountMinorUnits) AS TotalAmount
FROM Payments p
JOIN SuspiciousMerchants m
    ON p.MerchantId = m.MerchantId
WHERE p.CreatedAt >= @WindowStart
GROUP BY p.AccountId;
```

If `SuspiciousMerchants` is small, broadcasting its qualifying keys or using a runtime filter may be appropriate.

The optimizer must still account for hot merchants, result cardinality and the requirement for exact verification.

### **14.8 Global payment investigation**

Operational payment lookup:

```sql
SELECT *
FROM Payments
WHERE PaymentId = @PaymentId;
```

If `PaymentId` is the distribution key, this is a targeted query.

But joining all ledger entries for the payment may require additional routing:

```plaintext
PaymentId
    → Payment owner
        → SourceAccountId and DestinationAccountId
            → Targeted ledger lookups
```

A distributed remote lookup plan can be more efficient than broadcasting the payment ID across every ledger shard.

### **14.9 Regulatory reporting architecture**

This proposed architecture separates transactional consistency boundaries from analytical execution placement.

It also separates query performance optimization from independent financial validation.

### **14.10 Workload isolation**

Large analytical joins should not consume the resources required by payment authorization and ledger posting.

Possible controls include workload groups, query memory limits, concurrency quotas, dedicated analytical replicas, separate analytical compute, admission control and bounded exchange bandwidth.

The database's peak analytical throughput is less important than preserving the service-level objectives of critical financial operations.

## **15. Production readiness and engineering decisions**

### **15.1 Optimization decision matrix**

| Observed condition              | Preferred investigation            |
| ------------------------------- | ---------------------------------- |
| Excessive shard fan-out         | Distribution-key predicates        |
| Large remote scan               | Predicate and projection pushdown  |
| Large gather before aggregation | Partial aggregation                |
| Small join input                | Broadcast eligibility              |
| Compatible distribution         | Co-located join                    |
| One compatible input            | One-sided shuffle                  |
| Large incompatible inputs       | Repartition join                   |
| Small outer input               | Batched remote lookup              |
| High join-key skew              | Heavy-hitter handling              |
| High spill volume               | Cardinality and memory grants      |
| Slow single worker              | Skew, contention or straggler      |
| High planning latency           | Search-space pruning               |
| Frequent stale routes           | Metadata stability                 |
| Inconsistent financial results  | Snapshot and transaction semantics |

### **15.2 Runbook — excessive distributed query latency**

\#chatgpt-mermaid-\_r_5js\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5js\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5js\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5js\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5js\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5js\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5js\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5js\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5js\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5js\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5js\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5js\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5js\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5js\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5js\_ p{margin:0;}#chatgpt-mermaid-\_r_5js\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5js\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5js\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5js\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5js\_ .label text,#chatgpt-mermaid-\_r_5js\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5js\_ .node rect,#chatgpt-mermaid-\_r_5js\_ .node circle,#chatgpt-mermaid-\_r_5js\_ .node ellipse,#chatgpt-mermaid-\_r_5js\_ .node polygon,#chatgpt-mermaid-\_r_5js\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5js\_ .rough-node .label text,#chatgpt-mermaid-\_r_5js\_ .node .label text,#chatgpt-mermaid-\_r_5js\_ .image-shape .label,#chatgpt-mermaid-\_r_5js\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5js\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5js\_ .rough-node .label,#chatgpt-mermaid-\_r_5js\_ .node .label,#chatgpt-mermaid-\_r_5js\_ .image-shape .label,#chatgpt-mermaid-\_r_5js\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5js\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5js\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5js\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5js\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5js\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5js\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5js\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5js\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5js\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5js\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5js\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5js\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5js\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5js\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5js\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5js\_ .icon-shape,#chatgpt-mermaid-\_r_5js\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5js\_ .icon-shape p,#chatgpt-mermaid-\_r_5js\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5js\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5js\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5js\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5js\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5js\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5js\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5js\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5js\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5js\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5js\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5js\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5js\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5js\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5js\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5js\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5js\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5js\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5js\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5js\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5js\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5js\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5js\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5js\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5js\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5js\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5js\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5js\_ .node rect,#chatgpt-mermaid-\_r_5js\_ .node circle,#chatgpt-mermaid-\_r_5js\_ .node ellipse,#chatgpt-mermaid-\_r_5js\_ .node polygon,#chatgpt-mermaid-\_r_5js\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5js\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5js\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5js\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5js\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5js\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Identify slow queryfingerprintCompare estimated andactual rowsInspect participating shardsInspect exchange volumeDominant bottleneckPushdown and localityHeavy hitters and workerplacementMemory and cardinalityOperator and join efficiencyReduce fan-outValidate optimized resultRegression and productionmonitoringNetworkSkewSpillCPUCoordination

### **15.3 Runbook — broadcast join memory exhaustion**

| Step | Action                                           |
| ---- | ------------------------------------------------ |
| 1    | Identify broadcast build relation                |
| 2    | Compare estimated and actual build size          |
| 3    | Inspect per-worker memory and concurrent queries |
| 4    | Determine whether filters were pushed down       |
| 5    | Inspect statistics freshness                     |
| 6    | Evaluate shuffle or co-located alternatives      |
| 7    | Apply bounded concurrency or memory controls     |
| 8    | Verify result equivalence                        |
| 9    | Monitor spill, latency and resource regression   |

Do not simply increase every worker's memory allocation without considering cluster-wide concurrency.

### **15.4 Runbook — distributed query skew**

First determine whether the imbalance originates from input placement, filtering, join-key frequency, output multiplicity or worker resource contention.

A skewed input may require different remediation from a skewed join output.

Use per-worker actual rows, hash-table sizes, exchange bytes, spill volume and task durations to identify the dominant cause.

### **15.5 Runbook — incorrect financial query results**

Suspend consumption of affected reports when correctness is uncertain.

Establish the intended accounting scope and snapshot boundary, then compare the expected payment identities, actual ledger entries, transaction outcomes and settlement evidence.

Only resume report publication after reconciliation establishes completeness and correctness.

Performance improvements must never bypass this validation.

### **15.6 Architecture decision records**

| ADR         | Decision                                                        |
| ----------- | --------------------------------------------------------------- |
| ADR-DDS-042 | Represent distribution as a physical planning property          |
| ADR-DDS-043 | Prefer compatible co-location over unnecessary redistribution   |
| ADR-DDS-044 | Push safe filters and projections toward data owners            |
| ADR-DDS-045 | Use mergeable partial aggregation where semantics permit        |
| ADR-DDS-046 | Separate modeled exchange cost from actual payload accounting   |
| ADR-DDS-047 | Preserve bag semantics and verify centralized equivalence       |
| ADR-DDS-048 | Reject obsolete placement epochs                                |
| ADR-DDS-049 | Fail incomplete required-worker execution                       |
| ADR-DDS-050 | Separate financial snapshot correctness from query optimization |

**ADR-DDS-046 — Educational network-aware optimizer**

**Context:** BankDDS v0.6 provides deterministic partition placement but not a general relational execution engine or actual distributed storage.

**Decision:** Implement a restricted two-input relational planner and sequential executor. Compare co-located, broadcast-left, broadcast-right and shuffle alternatives using estimated exchange payload volume.

**Alternatives considered:** Full Cascades optimizer, integration with the MiniDB optimizer, actual networked worker processes and distributed SQL parsing.

**Consequences:** The implementation supports reproducible plan comparison, exact result verification, actual inherited placement integration and deterministic payload accounting.

**Trade-off:** It does not yet optimize multi-join plans, predict elapsed time, enforce memory budgets or execute distributed snapshots.

### **15.7 Risk register additions**

| Risk ID     | Risk                                  | Severity | Required control                       |
| ----------- | ------------------------------------- | -------- | -------------------------------------- |
| DDS-R051-01 | Incorrect distributed join result     | Critical | Reference-result verification          |
| DDS-R051-02 | Duplicate output after retry          | Critical | Attempt identity and output commitment |
| DDS-R051-03 | Inconsistent financial snapshot       | Critical | Distributed snapshot protocol          |
| DDS-R051-04 | Obsolete placement accepted           | Critical | Epoch validation and authority         |
| DDS-R051-05 | Broadcast memory exhaustion           | High     | Build-size and memory admission        |
| DDS-R051-06 | Shuffle network saturation            | High     | Costing and bandwidth controls         |
| DDS-R051-07 | Cardinality underestimation           | High     | Statistics and adaptive planning       |
| DDS-R051-08 | Heavy-hitter skew                     | High     | Skew-aware execution                   |
| DDS-R051-09 | Exchange buffer exhaustion            | High     | Backpressure                           |
| DDS-R051-10 | Partial result reported as complete   | Critical | Failure propagation                    |
| DDS-R051-11 | Query retry mixes snapshots           | Critical | Snapshot-preserving retry              |
| DDS-R051-12 | Analytical workload disrupts payments | Critical | Workload isolation                     |
| DDS-R051-13 | Sensitive query telemetry leakage     | High     | Redaction and access control           |

### **15.8 Technical debt register**

Continuing the Lesson 50 technical debt numbering:

| ID        | Outstanding capability                    | Priority |
| --------- | ----------------------------------------- | -------- |
| DDS-TD99  | Persistent relational storage             | Critical |
| DDS-TD100 | SQL parser and semantic binder            | High     |
| DDS-TD101 | General relational operator tree          | High     |
| DDS-TD102 | Multi-join cost-based search              | High     |
| DDS-TD103 | Memo and property-aware optimizer         | High     |
| DDS-TD104 | Global statistics and mergeable sketches  | High     |
| DDS-TD105 | Histograms and heavy-hitter estimates     | High     |
| DDS-TD106 | Join output cardinality estimation        | High     |
| DDS-TD107 | Actual projected-width estimation         | Medium   |
| DDS-TD108 | Placement-aware shuffle cost refinement   | High     |
| DDS-TD109 | CPU, I/O and latency cost calibration     | High     |
| DDS-TD110 | Memory admission and spill handling       | Critical |
| DDS-TD111 | Actual worker RPC execution               | High     |
| DDS-TD112 | Streaming exchange and backpressure       | Critical |
| DDS-TD113 | Adaptive query execution                  | High     |
| DDS-TD114 | Distributed sort and Top-N                | Medium   |
| DDS-TD115 | Distributed DISTINCT and window functions | High     |
| DDS-TD116 | Runtime filters and semi-joins            | High     |
| DDS-TD117 | Distributed snapshot isolation            | Critical |
| DDS-TD118 | Transaction-aware query execution         | Critical |
| DDS-TD119 | Fault-tolerant fragment recovery          | High     |
| DDS-TD120 | Relational partition migration            | Critical |
| DDS-TD121 | Native engine benchmark validation        | High     |
| DDS-TD122 | Production telemetry integration          | High     |
| DDS-TD123 | Financial query reconciliation            | Critical |

These are newly identified capabilities. They do not replace or resolve the inherited technical debt from earlier BankDDS versions.

### **15.9 Production readiness checklist**

### **Distributed query production readiness**

0/20

Validate distributed result equivalence

Preserve duplicate and NULL semantics

Verify snapshot consistency

Enforce current placement authority

Maintain global and partition statistics

Calibrate CPU, storage and network costs

Validate broadcast memory budgets

Bound exchange buffers

Implement spill handling

Detect and mitigate join skew

Support safe cancellation

Prevent duplicate retry outputs

Validate worker failure recovery

Monitor estimated versus actual rows

Monitor critical-path latency

Isolate transactional and analytical workloads

Protect sensitive query telemetry

Validate financial reconciliation

Execute native engine benchmarks

Complete production failure testing

Copy checklist

## **16. References, summary and next milestone**

### **16.1 Foundational research**

| Research paper or framework                                                       | Contribution                                                 |
| --------------------------------------------------------------------------------- | ------------------------------------------------------------ |
| Access Path Selection in a Relational Database Management System — System R, 1979 | Cost-based relational optimization                           |
| The Volcano Optimizer Generator, 1993                                             | Extensible optimizer architecture                            |
| The Cascades Framework for Query Optimization, 1995                               | Memo-based transformation and physical-property optimization |
| The Gamma Database Machine Project, 1990                                          | Shared-nothing parallel database execution                   |
| Parallel Database Systems: The Future of High Performance Database Systems, 1992  | Parallel database architecture                               |
| HyperLogLog, 2007                                                                 | Mergeable approximate cardinality estimation                 |
| Dremel, 2010                                                                      | Interactive distributed analytical processing                |
| Spark SQL: Relational Data Processing in Spark, 2015                              | Catalyst and distributed SQL execution                       |
| The Snowflake Elastic Data Warehouse, 2016                                        | Disaggregated cloud analytical architecture                  |
| The Tail at Scale, 2013                                                           | Distributed latency and straggler engineering                |

### **16.2 Official documentation and source repositories**

| Technology    | Reference                                                                                                                                                            |
| ------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| SQL Server    | [Query processing architecture guide](https://learn.microsoft.com/en-us/sql/relational-databases/query-processing-architecture-guide?utm_source=chatgpt.com)         |
| PostgreSQL    | [Parallel query](https://www.postgresql.org/docs/current/parallel-query.html?utm_source=chatgpt.com)                                                                 |
| PostgreSQL    | [Source code](https://github.com/postgres/postgres?utm_source=chatgpt.com)                                                                                           |
| MySQL         | [Optimization documentation](https://dev.mysql.com/doc/refman/8.4/en/optimization.html?utm_source=chatgpt.com)                                                       |
| MySQL         | [Source code](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)                                                                                          |
| Citus         | [Official documentation](https://docs.citusdata.com/?utm_source=chatgpt.com)                                                                                         |
| Citus         | [Source code](https://github.com/citusdata/citus?utm_source=chatgpt.com)                                                                                             |
| Vitess        | [Official documentation](https://vitess.io/docs/?utm_source=chatgpt.com)                                                                                             |
| CockroachDB   | [SQL layer](https://www.cockroachlabs.com/docs/stable/architecture/sql-layer?utm_source=chatgpt.com)                                                                 |
| TiDB          | [Official documentation](https://docs.pingcap.com/tidb/stable/?utm_source=chatgpt.com)                                                                               |
| Trino         | [Cost-based optimization](https://trino.io/docs/current/optimizer/cost-based-optimizations.html?utm_source=chatgpt.com)                                              |
| Trino         | [Source code](https://github.com/trinodb/trino?utm_source=chatgpt.com)                                                                                               |
| Spark         | [SQL performance tuning](https://spark.apache.org/docs/latest/sql-performance-tuning.html?utm_source=chatgpt.com)                                                    |
| Spark         | [Source code](https://github.com/apache/spark?utm_source=chatgpt.com)                                                                                                |
| Databricks    | [Official documentation](https://docs.databricks.com/?utm_source=chatgpt.com)                                                                                        |
| Azure Synapse | [Distributed table design](https://learn.microsoft.com/en-us/azure/synapse-analytics/sql-data-warehouse/sql-data-warehouse-tables-distribute?utm_source=chatgpt.com) |
| BigQuery      | [Query plan explanation](https://cloud.google.com/bigquery/docs/query-plan-explanation?utm_source=chatgpt.com)                                                       |
| Snowflake     | [Query Profile](https://docs.snowflake.com/en/user-guide/ui-query-profile?utm_source=chatgpt.com)                                                                    |

These are established reference entry points. Current documentation contents and version-specific implementation details were not live-verified in this lesson.

### **16.3 Actual implementation verification**

| Verification                                     | Result                  |
| ------------------------------------------------ | ----------------------- |
| Actual BankDDS v0.6 package accessed             | Successful              |
| Inherited implementation modules inspected       | Six, at interface level |
| Full inherited sharding implementation inspected | Yes                     |
| Original regression suite                        | 79 passed               |
| Original regression duration                     | 0.362 seconds           |
| Inherited files preserved                        | 24 of 24                |
| New implementation module                        | `distributed_query.py`  |
| New regression tests                             | 17 passed               |
| Complete regression suite                        | 96 passed               |
| Complete regression duration                     | 0.394 seconds           |
| Centralized join reference comparison            | Passed                  |
| Four-strategy execution experiment               | Completed               |
| Actual inherited partition-map integration       | Passed                  |
| Actual stale-epoch rejection                     | Passed                  |
| ZIP archive contents                             | 28 files                |
| ZIP integrity                                    | Verified                |

### **16.4 Implementation limitations and decisions**

The principal implementation decision was to introduce a restricted, sequential relational execution engine rather than rewrite BankDDS into a full distributed SQL database.

This preserves the actual inherited functionality while providing an executable foundation for later storage and indexing lessons.

Important limitations remain:

- The optimizer compares two-input inner equijoin strategies rather than general multi-join plans.
- Cost selection minimizes estimated exchange bytes, not total execution cost.
- Statistics are calculated directly from in-memory tables rather than maintained incrementally.
- The cardinality estimator assumes uniformity and predicate independence.
- Projected row width is approximated using the number of columns.
- Shuffle cost estimation does not fully account for existing compatible distribution.
- Execution materializes inputs and outputs without memory budgets or spilling.
- Worker failures are simulated flags, not real process or network failures.
- Counters accumulate across operations, including work performed before failed attempts.
- Placement changes invalidate query tables rather than physically migrating them.
- There is no distributed MVCC, SQL NULL semantics, persistent relational storage or financial journal integration.
- No native database, cloud, Docker or Kubernetes experiments were executed.
- No upstream source repositories were checked out.
- C# examples were not compiled.

**BankDDS v0.7 is an executable educational distributed query planner and executor, not a production distributed database engine.**

### **16.5 Essential engineering principles**

| Principle                                | Engineering implication                                     |
| ---------------------------------------- | ----------------------------------------------------------- |
| Placement is a physical property         | The optimizer must reason about where data resides          |
| Avoid unnecessary movement               | Co-location can eliminate entire exchanges                  |
| Reduce data early                        | Push down filters, projections and aggregation              |
| Optimize the critical path               | The slowest worker can determine stage latency              |
| Cardinality controls strategy            | Bad estimates cause poor joins and memory allocation        |
| Network cost is not total cost           | CPU, memory, spill and skew also matter                     |
| Distribution affects correctness         | Equal keys must reach compatible execution locations        |
| Preserve bag semantics                   | Duplicate multiplicities are part of relational correctness |
| Partial results are not complete results | Required-worker failure must be explicit                    |
| Financial correctness precedes speed     | Snapshot and reconciliation guarantees are mandatory        |

### **16.6 BankDDS implementation evolution**

0306090120v0.1v0.2v0.3v0.4v0.5v0.6v0.7

| Version | Implemented capability                       |
| ------- | -------------------------------------------- |
| v0.1    | Distributed communication and logical clocks |
| v0.2    | Consistency models and history checking      |
| v0.3    | Educational Raft consensus                   |
| v0.4    | Committed-state replication                  |
| v0.5    | Persistent transaction coordination          |
| v0.6    | Partition placement and controlled movement  |
| v0.7    | Distributed query planning and execution     |
| v0.8    | Distributed storage engine — next            |

### **16.7 Master curriculum progress**

# **49.04%**

51 covered · 53 remaining

Phase 01 — Database Performance Engineering

20/20

Phase 02 — Advanced Database Internals Engineering

12/12

Phase 03 — Database Reliability Engineering

12/12

Phase 04 — Distributed Data Systems & Architecture

7/14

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
| 52     | Distributed Storage Engine Internals | v0.8    | Next     |
| 53     | Distributed Indexing Architecture    | v0.9    | Pending  |
| 54     | Event Sourcing & CQRS                | v0.10   | Pending  |
| 55     | Change Data Capture Engineering      | v0.11   | Pending  |
| 56     | Distributed Caching Architecture     | v0.12   | Pending  |
| 57     | Distributed Messaging Architecture   | v0.13   | Pending  |
| 58     | Distributed Data Platform Capstone   | v1.0    | Pending  |

# **Next lesson — Lesson 52: Distributed Storage Engine Internals**

In Phase 02, we investigated physical pages, B-trees, buffer pools, MVCC and write-ahead logging.

Lesson 52 extends those foundations into distributed storage architecture, particularly LSM-tree engines, immutable sorted files, compaction, replicated storage, durable partition state and disaggregated compute-storage systems.

## **Complete Lesson 52 prompt**

Start Lesson 52 — Distributed Storage Engine Internals.

Continue Phase 04 — Distributed Data Systems & Architecture of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Include distributed storage architecture, shared-nothing storage, shared-disk storage, disaggregated compute and storage, storage nodes, storage partitions, distributed block storage, object storage, distributed file systems, storage control planes, storage data planes, durable partition ownership, replicated storage, storage quorums, replication versus erasure coding, failure domains, storage placement, data locality, storage consistency, crash consistency and durability guarantees.

Include B-tree versus LSM-tree architecture, log-structured merge trees, write-ahead logging, MemTables, immutable MemTables, SSTables, sorted runs, sparse indexes, block indexes, Bloom filters, fence pointers, block caches, table caches, manifests, sequence numbers, internal keys, tombstones, version chains, MVCC storage, snapshot reads, range scans, merge iterators, point lookups, flush scheduling, compaction scheduling, leveled compaction, size-tiered compaction, universal compaction, FIFO compaction, tombstone garbage collection, compaction filters, write stalls, backpressure and storage recovery.

Include read amplification, write amplification, space amplification, compaction debt, storage fragmentation, compression, block size, checksums, corruption detection, fsync, durable publication, atomic file replacement, directory durability, torn writes, incomplete WAL records, checkpointing, log truncation, crash recovery, backup and restore, storage migration, online rebalancing, incremental snapshots, copy-on-write, immutable storage and remote storage caching.

Include mathematical models for LSM-tree levels, compaction cost, Bloom filter sizing, read/write/space amplification, storage capacity, IOPS, bandwidth, latency, cache hit rates, compaction backlog, write stalls, erasure coding overhead, replica durability and recovery time.

Compare SQL Server storage engine, PostgreSQL heap and WAL, MySQL InnoDB, RocksDB, LevelDB, Pebble, Cassandra, HBase, Bigtable, TiKV, CockroachDB, FoundationDB, Ceph, Azure Storage, Amazon S3, Amazon Aurora and modern disaggregated cloud database storage architectures.

Include source-code investigation of representative open-source storage engines. Distinguish verified behavior, documented behavior and conceptual architecture.

Implement BankDDS v0.7 to v0.8 using the actual previous package. Inspect and preserve all inherited implementation modules and regression tests. Build a persistent educational LSM-tree storage engine with a checksummed WAL, MemTable, immutable sorted files, sparse lookup indexes, tombstones, sequence numbers, point lookups, range scans, flush operations, compaction, manifest management, crash recovery and deterministic read/write amplification accounting.

Integrate the actual BankDDS v0.6 partition map and v0.7 distributed query engine where practical. Introduce persistent partition storage adapters without claiming unsupported distributed atomicity, consensus-backed durability, distributed snapshots or actual network replication. Validate recovery and record correctness against an independent reference model.

Include meaningful regression tests for WAL replay, incomplete records, corruption detection, flush, compaction, tombstone behavior, duplicate versions, range scans, restart recovery, partition routing and query integration. Execute the complete inherited and new regression suite. Preserve working inherited files and clearly document any necessary compatibility changes.

Include mathematical models, internal diagrams, Python and C# examples, controlled laboratories, actual implementation measurements, enterprise banking scenarios, storage observability, production runbooks, engineering decision matrices, architecture decision records, risk register and technical debt.

Build upon Lessons 11, 13, 14, 22–24, 28–31 and 45–51 without unnecessary repetition. Follow our established 16-section learning standard. No knowledge assessment. Maximum 5,000 lines.

Start Lesson 52&#x20;

## **Lesson 51 deliverables**

**BankDDS v0.7 — Complete package**

28 files, including all inherited modules, distributed query planner, executor and regression tests

**Distributed query optimizer implementation**

Partition-aware scans, aggregation, join alternatives and payload accounting

**Distributed query regression tests**

17 new executable tests

**Complete regression evidence**

96 tests passed in 0.394 seconds — actual execution

**Lesson 51 completed. BankDDS v0.7 is ready as the educational implementation baseline for Lesson 52 — Distributed Storage Engine Internals.**
