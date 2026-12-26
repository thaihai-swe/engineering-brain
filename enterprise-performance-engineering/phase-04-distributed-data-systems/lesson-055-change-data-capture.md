# **Lesson 55 — Change Data Capture Engineering**

**Phase 04 — Distributed Data Systems & Architecture**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Dimension                | Scope                                          |
| ------------------------ | ---------------------------------------------- |
| Lesson                   | 55 of 104                                      |
| Phase progress           | 11 of 14 lessons                               |
| Previous lesson          | Event Sourcing & CQRS                          |
| Implementation           | BankDDS v0.10 → v0.11                          |
| Primary technologies     | SQL Server, PostgreSQL, MySQL, Python, C#/.NET |
| Integration technologies | Debezium, Kafka Connect, Azure, Databricks     |
| Learning standard        | 16 sections                                    |
| Knowledge assessment     | None                                           |

In Lesson 54, we established an authoritative event store, deterministic aggregate reconstruction, persistent projection checkpoints and independent read-model reconciliation.

In Lesson 55, we investigate how to extract committed changes from existing transactional systems without requiring those systems to adopt event sourcing.

The central engineering objective is **reliable propagation of committed database changes while preserving transaction boundaries, ordering, recoverability and financial correctness.**

## **1. Change Data Capture fundamentals**

### **1.1 What is CDC?**

Change Data Capture (CDC) is a mechanism for identifying and extracting changes made to a source database and making those changes available to downstream consumers.

Instead of repeatedly copying an entire database, CDC captures incremental mutations:

- INSERT — creation of a record.
- UPDATE — modification of an existing record.
- DELETE — removal of a record.
- Transaction metadata — grouping and ordering of committed mutations.
- Schema changes — structural changes, where supported by the capture mechanism.

\#chatgpt-mermaid-\_r_985\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_985\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_985\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_985\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_985\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_985\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_985\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_985\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_985\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_985\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_985\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_985\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_985\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_985\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_985\_ p{margin:0;}#chatgpt-mermaid-\_r_985\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_985\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_985\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_985\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_985\_ .label text,#chatgpt-mermaid-\_r_985\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_985\_ .node rect,#chatgpt-mermaid-\_r_985\_ .node circle,#chatgpt-mermaid-\_r_985\_ .node ellipse,#chatgpt-mermaid-\_r_985\_ .node polygon,#chatgpt-mermaid-\_r_985\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_985\_ .rough-node .label text,#chatgpt-mermaid-\_r_985\_ .node .label text,#chatgpt-mermaid-\_r_985\_ .image-shape .label,#chatgpt-mermaid-\_r_985\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_985\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_985\_ .rough-node .label,#chatgpt-mermaid-\_r_985\_ .node .label,#chatgpt-mermaid-\_r_985\_ .image-shape .label,#chatgpt-mermaid-\_r_985\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_985\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_985\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_985\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_985\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_985\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_985\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_985\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_985\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_985\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_985\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_985\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_985\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_985\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_985\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_985\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_985\_ .icon-shape,#chatgpt-mermaid-\_r_985\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_985\_ .icon-shape p,#chatgpt-mermaid-\_r_985\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_985\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_985\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_985\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_985\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_985\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_985\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_985\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_985\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_985\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_985\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_985\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_985\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_985\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_985\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_985\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_985\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_985\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_985\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_985\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_985\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_985\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_985\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_985\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_985\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_985\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_985\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_985\_ .node rect,#chatgpt-mermaid-\_r_985\_ .node circle,#chatgpt-mermaid-\_r_985\_ .node ellipse,#chatgpt-mermaid-\_r_985\_ .node polygon,#chatgpt-mermaid-\_r_985\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_985\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_985\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_985\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_985\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_985\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transactional applicationSource databaseTransaction logCDC connectorDurable change streamOperational data storeData warehouseSearch indexFraud analytics

### **1.2 Full extraction versus incremental capture**

Consider a core banking database containing 100 million account records, of which 500,000 change daily.

Assuming an average record size of 1 KB:

Daily full extraction

# **100 GB**

100 million records

Daily incremental extraction

# **500 MB**

500,000 changes

Under these simplified assumptions, incremental extraction reduces the logical data volume by 99.5%.

Actual CDC traffic can be higher because of before images, transaction metadata, repeated updates, serialization and transport overhead.

### **1.3 CDC versus related patterns**

| Pattern              | Primary responsibility               | Authoritative source               |
| -------------------- | ------------------------------------ | ---------------------------------- |
| CDC                  | Capture committed data changes       | Source database                    |
| Event sourcing       | Persist domain facts                 | Domain event store                 |
| Transactional outbox | Reliably publish integration events  | Application transaction            |
| Database replication | Maintain database copies             | Primary database or replicated log |
| ETL                  | Extract, transform and load datasets | Source systems                     |
| Streaming ingestion  | Continuously ingest records          | Event or change streams            |
| Audit logging        | Record actions and evidence          | Audit subsystem                    |
| Message broker       | Transport and distribute messages    | Published messages                 |
| CQRS                 | Separate command and query models    | Command-side state or history      |

CDC can feed CQRS projections, but it does not require CQRS.

Similarly, CDC can capture changes to an event-store table, but the captured row changes and the underlying domain events remain conceptually different.

### **1.4 CDC capture methods**

| Method             | Mechanism                              | Deletes                       | Transaction fidelity          | Source overhead        |
| ------------------ | -------------------------------------- | ----------------------------- | ----------------------------- | ---------------------- |
| Log-based          | Read transaction logs                  | Supported                     | Potentially high              | Usually relatively low |
| Trigger-based      | Write changes using database triggers  | Supported                     | High if transactional         | Additional write cost  |
| Timestamp polling  | Query modified timestamps              | Usually requires soft deletes | Limited                       | Repeated queries       |
| Version polling    | Query modification counters            | Requires additional design    | Limited                       | Repeated queries       |
| Full comparison    | Compare source and target snapshots    | Supported                     | Low                           | Potentially high       |
| Application outbox | Explicit application-generated records | Domain-defined                | High within local transaction | Additional writes      |

### **1.5 Log-based CDC**

Log-based CDC consumes information already generated by a database's transaction and recovery mechanisms.

The conceptual pipeline is:

\#chatgpt-mermaid-\_r_98u\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_98u\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_98u\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_98u\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_98u\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_98u\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_98u\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_98u\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_98u\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_98u\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_98u\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_98u\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_98u\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_98u\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_98u\_ p{margin:0;}#chatgpt-mermaid-\_r_98u\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_98u\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_98u\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_98u\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_98u\_ .label text,#chatgpt-mermaid-\_r_98u\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_98u\_ .node rect,#chatgpt-mermaid-\_r_98u\_ .node circle,#chatgpt-mermaid-\_r_98u\_ .node ellipse,#chatgpt-mermaid-\_r_98u\_ .node polygon,#chatgpt-mermaid-\_r_98u\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_98u\_ .rough-node .label text,#chatgpt-mermaid-\_r_98u\_ .node .label text,#chatgpt-mermaid-\_r_98u\_ .image-shape .label,#chatgpt-mermaid-\_r_98u\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_98u\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_98u\_ .rough-node .label,#chatgpt-mermaid-\_r_98u\_ .node .label,#chatgpt-mermaid-\_r_98u\_ .image-shape .label,#chatgpt-mermaid-\_r_98u\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_98u\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_98u\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_98u\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_98u\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_98u\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_98u\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_98u\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_98u\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_98u\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_98u\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_98u\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_98u\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_98u\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_98u\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_98u\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_98u\_ .icon-shape,#chatgpt-mermaid-\_r_98u\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_98u\_ .icon-shape p,#chatgpt-mermaid-\_r_98u\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_98u\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_98u\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_98u\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_98u\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_98u\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_98u\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_98u\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_98u\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_98u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98u\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_98u\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_98u\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_98u\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98u\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_98u\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_98u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98u\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_98u\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_98u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98u\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_98u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98u\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_98u\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_98u\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_98u\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_98u\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_98u\_ .node rect,#chatgpt-mermaid-\_r_98u\_ .node circle,#chatgpt-mermaid-\_r_98u\_ .node ellipse,#chatgpt-mermaid-\_r_98u\_ .node polygon,#chatgpt-mermaid-\_r_98u\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_98u\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_98u\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_98u\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_98u\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_98u\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL statementStorage engine mutationTransaction log recordsCommit recordLogical change decodingTransaction envelopeCDC publication

The connector must distinguish committed transactions from aborted or incomplete transactions.

Reading a physical mutation from a transaction log does not necessarily mean that the corresponding transaction committed.

### **1.6 Trigger-based CDC**

A trigger can insert change records into a dedicated change table within the same source transaction.

```sql
CREATE TABLE AccountChangeLog
(
    ChangeId BIGINT IDENTITY PRIMARY KEY,
    AccountId BIGINT NOT NULL,
    Operation CHAR(1) NOT NULL,
    OldBalance BIGINT NULL,
    NewBalance BIGINT NULL,
    RecordedAt DATETIME2 NOT NULL
        DEFAULT SYSUTCDATETIME()
);
```

A simplified SQL Server update trigger:

```sql
CREATE TRIGGER dbo.Accounts_CDC_Update
ON dbo.Accounts
AFTER UPDATE
AS
BEGIN
    SET NOCOUNT ON;

    INSERT INTO dbo.AccountChangeLog
    (
        AccountId,
        Operation,
        OldBalance,
        NewBalance
    )
    SELECT
        i.AccountId,
        'U',
        d.BalanceMinor,
        i.BalanceMinor
    FROM inserted AS i
    INNER JOIN deleted AS d
        ON i.AccountId = d.AccountId;
END;
```

This example assumes an immutable account primary key. Inserts, deletes and primary-key changes require additional handling.

Because the trigger runs within the source transaction, its change records roll back when the source transaction rolls back.

However, the identity values are not necessarily commit-ordered positions.

### **1.7 Polling-based CDC and its limitations**

A common incremental extraction query is:

```sql
SELECT *
FROM Accounts
WHERE ModifiedAt > @LastWatermark
ORDER BY ModifiedAt;
```

This appears simple but introduces several correctness problems.

| Problem                        | Consequence                                |
| ------------------------------ | ------------------------------------------ |
| Equal timestamps               | Records may be skipped                     |
| Clock differences              | Incorrect ordering                         |
| Late transaction commits       | Changes can fall behind the watermark      |
| Physical deletes               | Deleted records disappear without evidence |
| Multiple updates between polls | Intermediate changes are lost              |
| Timestamp precision            | Multiple changes share one value           |
| Uncommitted reads              | Invalid downstream state                   |

A composite watermark such as `(ModifiedAt, AccountId)` helps with timestamp ties but does not solve every late-commit or repeated-update problem.

For financial replication requiring complete committed transaction history, ordinary timestamp polling is generally insufficient.

## **2. Transaction-log architecture and change representation**

### **2.1 Physical versus logical log records**

Database transaction logs primarily exist to support transactional durability and recovery.

They are not necessarily designed as convenient application-level event streams.

| Physical or recovery-oriented representation | Logical CDC representation     |
| -------------------------------------------- | ------------------------------ |
| Page modification                            | Account balance updated        |
| Index entry modification                     | Record inserted                |
| Undo information                             | Previous column values         |
| Redo information                             | New column values              |
| Transaction commit record                    | Committed transaction boundary |
| Storage allocation record                    | Usually excluded from row CDC  |

A CDC decoder transforms relevant engine-specific information into a logical change representation.

### **2.2 Committed versus rolled-back changes**

CDC decoderTransaction logDatabaseApplicationCDC decoderTransaction logDatabaseApplication#chatgpt-mermaid-\_r_9b9\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9b9\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9b9\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9b9\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9b9\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9b9\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9b9\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9b9\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9b9\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9b9\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9b9\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9b9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9b9\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9b9\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9b9\_ p{margin:0;}#chatgpt-mermaid-\_r_9b9\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_9b9\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9b9\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9b9\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9b9\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9b9\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_9b9\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9b9\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9b9\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9b9\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9b9\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9b9\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9b9\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9b9\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_9b9\_ .labelText,#chatgpt-mermaid-\_r_9b9\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9b9\_ .loopText,#chatgpt-mermaid-\_r_9b9\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9b9\_ .sectionTitle,#chatgpt-mermaid-\_r_9b9\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9b9\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_9b9\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9b9\_ .noteText,#chatgpt-mermaid-\_r_9b9\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_9b9\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_9b9\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_9b9\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_9b9\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_9b9\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_9b9\_ .actor-man circle,#chatgpt-mermaid-\_r_9b9\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_9b9\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9b9\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9b9\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9b9\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9b9\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9b9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9b9\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9b9\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9b9\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9b9\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9b9\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9b9\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9b9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9b9\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9b9\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9b9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9b9\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9b9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9b9\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}BEGINUPDATE Account AMutation recordUPDATE Account BMutation recordCOMMITCommit recordCommitted transactionPublish logical changes

If the transaction aborts, a committed-state CDC pipeline must not publish its mutations as committed business facts.

Some connectors stream parts of large transactions before the final commit decision. Consumers of those protocols must respect the corresponding transaction-completion semantics.

### **2.3 Before and after images**

Consider:

```sql
UPDATE Accounts
SET BalanceMinor = 75000
WHERE AccountId = 'A1001';
```

A logical CDC record might contain:

```json
{
  "operation": "UPDATE",
  "key": {
    "accountId": "A1001"
  },
  "before": {
    "balanceMinor": 100000
  },
  "after": {
    "balanceMinor": 75000
  }
}
```

The availability of complete before images depends on database configuration, logging mode and connector capabilities.

### **2.4 Operation types**

| Operation     | Before image               | After image        |
| ------------- | -------------------------- | ------------------ |
| INSERT        | Absent                     | New row            |
| UPDATE        | Previous row, if available | New row            |
| DELETE        | Previous row or key        | Absent             |
| Snapshot read | Not applicable             | Existing row       |
| Tombstone     | Usually not a row image    | Null message value |

A delete event and a Kafka tombstone are related but distinct.

A delete event communicates that a source record was removed. A Kafka tombstone is a null-valued keyed record used by log-compaction mechanisms.

### **2.5 Primary-key changes**

Suppose an account identifier changes from A1001 to A2001.

Depending on the source and connector, this may appear as:

```plaintext
DELETE key=A1001
INSERT key=A2001
```

If the target processes only the insertion, it retains a stale duplicate.

Primary-key changes therefore require explicit old-key removal and new-key insertion semantics, ideally preserving the relevant transaction boundary.

### **2.6 Production CDC envelope**

```json
{
  "source": {
    "system": "core-banking",
    "database": "payments",
    "historyId": "history-001",
    "schema": "dbo",
    "table": "Accounts"
  },
  "transaction": {
    "id": "TX-100",
    "commitPosition": "engine-specific-position",
    "eventOrdinal": 2,
    "eventCount": 3
  },
  "eventId": "history-001:TX-100:2",
  "operation": "UPDATE",
  "schemaVersion": 4,
  "key": {
    "accountId": "A1001"
  },
  "before": {
    "balanceMinor": 100000
  },
  "after": {
    "balanceMinor": 75000
  }
}
```

The important design principle is that event identity, transaction identity and source position solve different problems.

### **2.7 Transaction envelopes**

For a transfer of SGD 250:

### **Committed transaction TX-100**

One authoritative transaction boundary

**Account A**

Debit

−25,000

**Account B**

Credit

+25,000

**Net change**

### **0**

Amounts in SGD minor units

If the target applies the debit and credit in separate transactions, it may temporarily expose an unbalanced financial state.

Transaction-preserving CDC therefore requires more than ordered row delivery. It requires a target application boundary capable of atomically applying the relevant group of changes.

### **2.8 Source-position taxonomy**

| Position               | System        | Meaning                                     |
| ---------------------- | ------------- | ------------------------------------------- |
| LSN                    | SQL Server    | Transaction-log location                    |
| LSN                    | PostgreSQL    | WAL byte position                           |
| Binlog file and offset | MySQL         | Location in binary-log history              |
| GTID                   | MySQL         | Transaction identity within GTID history    |
| SCN                    | Oracle        | Logical database change number              |
| Offset                 | Kafka         | Position within a topic partition           |
| Stream revision        | Event store   | Position within an aggregate stream         |
| Connector offset       | CDC connector | Connector-specific recovery state           |
| Transaction position   | BankDDS v0.11 | Contiguous committed local journal position |

These positions cannot generally be compared across unrelated databases, histories or partitions.

### **2.9 Source history identity**

A position is insufficient without identifying the history to which it belongs.

```plaintext
History A, position 5000
History B, position 5000
```

These may represent completely different committed transactions.

A robust recovery token conceptually contains:

\\[ Token=(SourceIdentity,HistoryIdentity,Position) \\]

This is particularly important after failover, point-in-time restoration, database cloning and rebootstrap.

BankDDS v0.11 persists a source-history UUID and rejects batches from a different history. It does not automatically detect divergent histories created by cloning or restoring the same database file.

## **3. Mathematical foundations of CDC engineering**

### **3.1 Change generation rate**

Let:

\\[ \lambda_t=TransactionsPerSecond \\]

\\[ E_c=AverageChangesPerTransaction \\]

\\[ B_c=AverageSerializedChangeBytes \\]

Then:

\\[ \lambda_c=\lambda_tE_c \\]

\\[ R_c=\lambda_tE_cB_c \\]

For 8,000 transactions/s, four changes per transaction and 1,200 bytes per change:

\\[ \lambda_c=32000\ changes/s \\]

\\[ R_c=38.4\ MB/s \\]

Daily logical CDC volume:

\\[ 38.4\times86400=3.31776\ TB/day \\]

### **3.2 Before-image amplification**

Assume a row has an average size of 600 bytes and an event envelope adds 200 bytes.

| Representation                        | Serialized size before compression |
| ------------------------------------- | ---------------------------------- |
| After image only                      | 800 bytes                          |
| Before and after images               | 1,400 bytes                        |
| Key and changed columns, illustrative | 350 bytes                          |

Full before-and-after images consume 75% more space than the after-image-only representation in this example.

The additional data may be justified by reconciliation, audit, conditional application and debugging requirements.

### **3.3 Network bandwidth**

For the preceding 38.4 MB/s change stream:

\\[ Bandwidth=38.4\times8=307.2\ Mbps \\]

If CDC is allowed to consume at most 60% of the provisioned network bandwidth:

\\[ RequiredBandwidth\geq\frac{307.2}{0.6} =512\ Mbps \\]

This excludes protocol overhead, retransmissions, snapshots and other traffic.

### **3.4 Backlog growth**

Let \\(\lambda\\) represent change generation and \\(\mu\\) represent target application throughput.

\\[ B(t)=\max(0,B_0+(\lambda-\mu)t) \\]

When the target is unavailable for \\(T\\) seconds:

\\[ B=\lambda T \\]

At 32,000 changes/s, a two-hour outage creates:

\\[ 32000\times7200=230400000 \\]

Approximately 230.4 million pending changes.

### **3.5 Catch-up capacity**

After recovery:

\\[ T\_{catchup}=\frac{B}{\mu-\lambda} \\]

Assume the recovered target can process 50,000 changes/s while the source continues generating 32,000 changes/s.

\\[ T\_{catchup}=\frac{230400000}{18000} =12800s \\]

Approximately 3 hours and 33 minutes.

0M65M130M195M260M0123455.56

The two-hour outage results in approximately 5.56 hours from initial failure to complete convergence.

### **3.6 Log retention sizing**

A simplified minimum retention requirement is:

\\[ Storage\_{retention}\geq R\_{log}T\_{retention}F \\]

Where \\(F\\) is a safety factor.

For a database generating 80 MB/s of transaction logs, retaining 12 hours with a 1.5 safety factor:

\\[ 80\times43200\times1.5 =5184000\ MB \\]

Approximately 5.184 TB.

Source transaction-log generation must be measured separately from serialized CDC output. They are not generally equal.

### **3.7 Snapshot duration**

For a 4 TB source dataset and effective snapshot throughput of 250 MB/s:

\\[ T\_{snapshot}=\frac{4000000}{250} =16000s \\]

Approximately 4.44 hours.

If changes continue at 38.4 MB/s during that snapshot:

\\[ Backlog=38.4\times16000 =614400\ MB \\]

Approximately 614.4 GB of logical change traffic must be accommodated if streaming application does not occur concurrently.

### **3.8 Snapshot and streaming recovery objective**

A simplified rebootstrap duration is:

\\[ T\_{rebootstrap}= T\_{snapshot} +T\_{catchup} +T\_{validation} +T\_{cutover} \\]

A recovery-time objective of 30 minutes cannot be met by a 4.44-hour full snapshot.

Production designs may therefore require retained checkpoints, warm standby targets, incremental recovery or independently maintained snapshots.

### **3.9 Batch sizing**

Assume each target transaction has fixed overhead \\(F\\) and each change costs \\(C\\) seconds to apply.

For batch size \\(n\\):

\\[ Throughput(n)=\frac{n}{F+nC} \\]

Using illustrative values \\(F=2ms\\) and \\(C=20\mu s\\):

| Batch size | Modeled throughput |
| ---------- | ------------------ |
| 1          | 495 changes/s      |
| 10         | 4,545 changes/s    |
| 100        | 25,000 changes/s   |
| 1,000      | 45,455 changes/s   |
| 10,000     | 49,505 changes/s   |

015K30K45K60K1101001,00010,000

Batching amortizes fixed overhead but increases memory use, transaction duration, rollback cost and potentially replication lag.

A batching policy must not split an authoritative source transaction when target transaction preservation is required.

### **3.10 Checkpoint frequency**

If a consumer persists its checkpoint every \\(K\\) processed changes, a crash can require replaying up to approximately \\(K\\) changes, assuming the processing protocol supports safe replay.

Under a uniform failure point:

\\[ E[Replay]\approx\frac{K-1}{2} \\]

Persisting the checkpoint with every source transaction provides a simpler correctness boundary but may increase commit overhead.

### **3.11 Partition skew**

For \\(P\\) partitions, each with capacity \\(\mu_p\\), and hottest-partition traffic fraction \\(f\_{max}\\):

\\[ \lambda\_{max}\leq\frac{\mu_p}{f\_{max}} \\]

With 32 partitions capable of 5,000 changes/s each:

| Hottest partition share | Effective cluster ceiling |
| ----------------------- | ------------------------- |
| 3.125%                  | 160,000/s                 |
| 10%                     | 50,000/s                  |
| 25%                     | 20,000/s                  |

Partitioning by customer, account or tenant can create hot partitions even when the total cluster has substantial unused capacity.

All calculations in this section are engineering models, not measured BankDDS performance.

## **4. SQL Server CDC and Change Tracking internals**

### **4.1 SQL Server transaction-log architecture**

SQL Server uses write-ahead logging to protect transactional changes.

Conceptually:

\#chatgpt-mermaid-\_r_9do\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9do\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9do\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9do\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9do\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9do\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9do\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9do\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9do\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9do\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9do\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9do\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9do\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9do\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9do\_ p{margin:0;}#chatgpt-mermaid-\_r_9do\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9do\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9do\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9do\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9do\_ .label text,#chatgpt-mermaid-\_r_9do\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9do\_ .node rect,#chatgpt-mermaid-\_r_9do\_ .node circle,#chatgpt-mermaid-\_r_9do\_ .node ellipse,#chatgpt-mermaid-\_r_9do\_ .node polygon,#chatgpt-mermaid-\_r_9do\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9do\_ .rough-node .label text,#chatgpt-mermaid-\_r_9do\_ .node .label text,#chatgpt-mermaid-\_r_9do\_ .image-shape .label,#chatgpt-mermaid-\_r_9do\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9do\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9do\_ .rough-node .label,#chatgpt-mermaid-\_r_9do\_ .node .label,#chatgpt-mermaid-\_r_9do\_ .image-shape .label,#chatgpt-mermaid-\_r_9do\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9do\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9do\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9do\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9do\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9do\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9do\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9do\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9do\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9do\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_9do\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9do\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9do\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9do\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9do\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9do\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9do\_ .icon-shape,#chatgpt-mermaid-\_r_9do\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9do\_ .icon-shape p,#chatgpt-mermaid-\_r_9do\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_9do\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9do\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9do\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9do\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9do\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9do\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9do\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9do\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9do\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9do\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9do\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9do\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9do\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9do\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9do\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9do\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9do\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9do\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9do\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9do\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9do\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9do\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9do\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9do\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9do\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9do\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9do\_ .node rect,#chatgpt-mermaid-\_r_9do\_ .node circle,#chatgpt-mermaid-\_r_9do\_ .node ellipse,#chatgpt-mermaid-\_r_9do\_ .node polygon,#chatgpt-mermaid-\_r_9do\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9do\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9do\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9do\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9do\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9do\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Query processorStorage engineBuffer poolLog bufferTransaction logCDC capture processCDC change tablesDownstream consumer

Relevant internal concepts include log records, log sequence numbers, transaction identifiers, virtual log files, log flushing, recovery and log truncation.

SQL Server is proprietary, so implementation details should be distinguished from documented behavior and experimentally observed behavior.

### **4.2 SQL Server CDC architecture**

SQL Server CDC captures supported changes from the transaction log and materializes them into change tables.

Representative objects include:

```plaintext
cdc.change_tables
cdc.captured_columns
cdc.lsn_time_mapping
cdc.<capture_instance>_CT
cdc.fn_cdc_get_all_changes_<capture_instance>
cdc.fn_cdc_get_net_changes_<capture_instance>
```

In conventional SQL Server deployments, capture and cleanup processing commonly uses SQL Server Agent jobs. Managed-service behavior can differ.

### **4.3 Enable CDC**

For a dedicated laboratory database:

```sql
USE BankingLab;
GO

EXEC sys.sp_cdc_enable_db;
GO
```

Create a source table:

```sql
CREATE TABLE dbo.Accounts
(
    AccountId BIGINT PRIMARY KEY,
    BalanceMinor BIGINT NOT NULL,
    Currency CHAR(3) NOT NULL
);
```

Enable CDC on the table:

```sql
EXEC sys.sp_cdc_enable_table
    @source_schema = N'dbo',
    @source_name = N'Accounts',
    @role_name = N'cdc_reader',
    @supports_net_changes = 1;
```

Appropriate database permissions, service support and SQL Server Agent configuration are required.

### **4.4 Generate changes**

```sql
INSERT INTO dbo.Accounts
VALUES
    (1001, 100000, 'SGD'),
    (1002, 50000, 'SGD');

BEGIN TRANSACTION;

UPDATE dbo.Accounts
SET BalanceMinor = BalanceMinor - 25000
WHERE AccountId = 1001;

UPDATE dbo.Accounts
SET BalanceMinor = BalanceMinor + 25000
WHERE AccountId = 1002;

COMMIT TRANSACTION;
```

CDC capture is asynchronous, so the changes may not be immediately available in the capture tables after commit.

### **4.5 Read captured changes**

```sql
DECLARE @from_lsn BINARY(10);
DECLARE @to_lsn BINARY(10);

SET @from_lsn =
    sys.fn_cdc_get_min_lsn('dbo_Accounts');

SET @to_lsn =
    sys.fn_cdc_get_max_lsn();

SELECT *
FROM cdc.fn_cdc_get_all_changes_dbo_Accounts
(
    @from_lsn,
    @to_lsn,
    'all update old'
);
```

Common CDC metadata columns include:

| Column           | Responsibility                              |
| ---------------- | ------------------------------------------- |
| `__$start_lsn`   | Commit-associated LSN                       |
| `__$seqval`      | Ordering information within the transaction |
| `__$operation`   | Operation classification                    |
| `__$update_mask` | Captured-column change information          |

Typical operation values:

| Value | Meaning             |
| ----- | ------------------- |
| 1     | Delete              |
| 2     | Insert              |
| 3     | Update before image |
| 4     | Update after image  |

Consumers should use documented ordering semantics rather than assuming that an arbitrary query's output order is guaranteed.

### **4.6 Incremental LSN checkpointing**

The CDC query interval is inclusive.

After successfully applying all required changes through a saved upper boundary, the next lower boundary can be calculated with:

```sql
SET @from_lsn =
    sys.fn_cdc_increment_lsn(@previous_to_lsn);
```

Before reading, verify that the required lower boundary remains within the capture instance's retained range.

If cleanup has removed required changes, silently advancing to the new minimum LSN would create a data-loss gap.

### **4.7 All changes versus net changes**

Suppose a record changes:

```plaintext
Balance 100 → 120 → 150 → 130
```

An all-changes consumer can receive the individual mutations.

A net-changes consumer may receive only the effective result over the requested interval.

| Use case                                  | Preferred capture semantics      |
| ----------------------------------------- | -------------------------------- |
| Historical financial audit                | All changes                      |
| Current-state cache synchronization       | Net changes may suffice          |
| Intermediate fraud signals                | All changes                      |
| Current-state analytical replica          | Depends on requirements          |
| Transaction-preserving ledger integration | All required transaction changes |

Net changes cannot reconstruct intermediate business states that have been collapsed.

### **4.8 Capture and cleanup**

The capture process advances through the transaction log and populates change tables.

The cleanup process removes older captured data according to retention configuration.

Two different backlogs must be monitored:

1. Changes not yet captured from the source transaction log.
2. Captured changes not yet processed by downstream consumers.

A capture process that falls behind can contribute to transaction-log retention pressure. A downstream consumer that falls behind can exceed change-table retention even when capture itself is healthy.

### **4.9 SQL Server diagnostic queries**

```sql
SELECT *
FROM sys.dm_cdc_log_scan_sessions
ORDER BY session_id DESC;
```

```sql
SELECT *
FROM sys.dm_cdc_errors;
```

```sql
SELECT
    name,
    recovery_model_desc,
    log_reuse_wait_desc
FROM sys.databases
WHERE name = DB_NAME();
```

```sql
EXEC sys.sp_cdc_help_jobs;
```

Investigate capture latency, scan errors, cleanup configuration, transaction-log growth and consumer checkpoint age together.

### **4.10 SQL Server Change Tracking**

Change Tracking is a lighter-weight mechanism for identifying rows that have changed since a synchronization version.

```sql
ALTER DATABASE BankingLab
SET CHANGE_TRACKING = ON
(
    CHANGE_RETENTION = 2 DAYS,
    AUTO_CLEANUP = ON
);
```

```sql
ALTER TABLE dbo.Accounts
ENABLE CHANGE_TRACKING
WITH (TRACK_COLUMNS_UPDATED = ON);
```

Read changes:

```sql
SELECT *
FROM CHANGETABLE
(
    CHANGES dbo.Accounts,
    @last_sync_version
) AS CT;
```

The consumer typically joins change metadata to current source rows to obtain current values.

A correct synchronization implementation should validate the minimum valid version and establish a consistent read boundary, commonly using an appropriate snapshot transaction.

### **4.11 CDC versus Change Tracking**

| Capability                           | SQL Server CDC                 | Change Tracking                       |
| ------------------------------------ | ------------------------------ | ------------------------------------- |
| Historical row changes               | Yes, within retention          | Not full history                      |
| Before images                        | Supported for relevant updates | No                                    |
| Current-state synchronization        | Yes                            | Yes                                   |
| Transaction-log capture              | Yes                            | Different internal tracking mechanism |
| Multiple intermediate updates        | Can retain                     | Generally consolidated                |
| Financial change-history integration | More suitable                  | Limited                               |
| Lightweight cache synchronization    | Possible                       | Often suitable                        |

The correct choice depends on whether the downstream system needs historical mutations or only enough information to synchronize current state.

## **5. PostgreSQL WAL and logical decoding**

### **5.1 Physical WAL versus logical decoding**

PostgreSQL uses Write-Ahead Logging (WAL) to support crash recovery, physical replication and point-in-time recovery.

Logical decoding interprets WAL information and reconstructs logical database changes.

\#chatgpt-mermaid-\_r_9gn\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9gn\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9gn\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9gn\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9gn\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9gn\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9gn\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9gn\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9gn\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9gn\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9gn\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9gn\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9gn\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9gn\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9gn\_ p{margin:0;}#chatgpt-mermaid-\_r_9gn\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9gn\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9gn\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9gn\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9gn\_ .label text,#chatgpt-mermaid-\_r_9gn\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9gn\_ .node rect,#chatgpt-mermaid-\_r_9gn\_ .node circle,#chatgpt-mermaid-\_r_9gn\_ .node ellipse,#chatgpt-mermaid-\_r_9gn\_ .node polygon,#chatgpt-mermaid-\_r_9gn\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9gn\_ .rough-node .label text,#chatgpt-mermaid-\_r_9gn\_ .node .label text,#chatgpt-mermaid-\_r_9gn\_ .image-shape .label,#chatgpt-mermaid-\_r_9gn\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9gn\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9gn\_ .rough-node .label,#chatgpt-mermaid-\_r_9gn\_ .node .label,#chatgpt-mermaid-\_r_9gn\_ .image-shape .label,#chatgpt-mermaid-\_r_9gn\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9gn\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9gn\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9gn\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9gn\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9gn\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9gn\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9gn\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9gn\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9gn\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_9gn\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9gn\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9gn\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9gn\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9gn\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9gn\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9gn\_ .icon-shape,#chatgpt-mermaid-\_r_9gn\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9gn\_ .icon-shape p,#chatgpt-mermaid-\_r_9gn\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_9gn\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9gn\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9gn\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9gn\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9gn\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9gn\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9gn\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9gn\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9gn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9gn\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9gn\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9gn\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9gn\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9gn\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9gn\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9gn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9gn\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9gn\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9gn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9gn\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9gn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9gn\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9gn\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9gn\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9gn\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9gn\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9gn\_ .node rect,#chatgpt-mermaid-\_r_9gn\_ .node circle,#chatgpt-mermaid-\_r_9gn\_ .node ellipse,#chatgpt-mermaid-\_r_9gn\_ .node polygon,#chatgpt-mermaid-\_r_9gn\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9gn\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9gn\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9gn\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9gn\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9gn\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL transactionHeap and indexmodificationsWAL recordsLogical decodingReorder bufferOutput pluginReplication protocolCDC connectorDownstream target

Physical replication reproduces storage-level changes. Logical replication and CDC communicate higher-level changes.

### **5.2 Logical decoding components**

| Component                | Responsibility                           |
| ------------------------ | ---------------------------------------- |
| WAL                      | Recovery-oriented change history         |
| Logical decoding context | Tracks decoding state                    |
| Reorder buffer           | Organizes transaction changes            |
| Replication slot         | Retains required decoding history        |
| Output plugin            | Encodes logical changes                  |
| Publication              | Defines replicated table/change scope    |
| Subscription             | Receives and applies logical replication |
| Replica identity         | Identifies modified or deleted rows      |

### **5.3 Configure logical replication**

Representative laboratory configuration:

```ini
wal_level = logical
max_replication_slots = 10
max_wal_senders = 10
```

Configuration changes may require a server restart.

Create a publication:

```sql
CREATE PUBLICATION banking_publication
FOR TABLE accounts, payments, ledger_entries;
```

A native PostgreSQL subscriber can consume the publication using a subscription.

```sql
CREATE SUBSCRIPTION banking_subscription
CONNECTION
    'host=source-db dbname=banking user=replicator'
PUBLICATION banking_publication;
```

Authentication, network security, target schema creation and replication permissions must be configured separately.

### **5.4 Replication slots**

A logical replication slot preserves information needed by a logical consumer.

```sql
SELECT
    slot_name,
    plugin,
    slot_type,
    active,
    restart_lsn,
    confirmed_flush_lsn
FROM pg_replication_slots;
```

| Field                 | Interpretation                                 |
| --------------------- | ---------------------------------------------- |
| `restart_lsn`         | Oldest WAL location that may still be needed   |
| `confirmed_flush_lsn` | Position acknowledged by the logical consumer  |
| `active`              | Whether a consumer is currently using the slot |
| `plugin`              | Logical output plugin                          |

A consumer's acknowledged position is not automatically proof that every downstream business effect has committed.

That depends on when and why the connector acknowledges progress.

### **5.5 WAL retention pressure**

```sql
SELECT
    slot_name,
    active,
    pg_wal_lsn_diff(
        pg_current_wal_lsn(),
        restart_lsn
    ) AS retained_distance_bytes
FROM pg_replication_slots
WHERE slot_type = 'logical';
```

This estimates the WAL distance associated with each slot. It is not necessarily the exact disk space attributable exclusively to that slot.

A disconnected logical consumer may cause substantial WAL retention.

Depending on configuration, PostgreSQL can retain large amounts of WAL or invalidate a slot whose required history is no longer available.

### **5.6 Replica identity**

By default, PostgreSQL generally uses the primary key as replica identity when one exists.

```sql
ALTER TABLE accounts
REPLICA IDENTITY DEFAULT;
```

To request fuller old-row information:

```sql
ALTER TABLE accounts
REPLICA IDENTITY FULL;
```

| Mode        | General purpose                |
| ----------- | ------------------------------ |
| DEFAULT     | Primary-key identity           |
| USING INDEX | Eligible unique-index identity |
| FULL        | Entire old row as identity     |
| NOTHING     | No replica identity            |

`REPLICA IDENTITY FULL` can increase WAL volume and downstream row-matching cost.

It should not be enabled indiscriminately across every large table.

### **5.7 Logical output plugins**

PostgreSQL's logical decoding architecture supports output plugins.

Representative options include:

- `pgoutput` — native logical replication protocol.
- `test_decoding` — instructional textual decoding.
- `wal2json` — separately installed JSON-oriented plugin.

Debezium commonly uses PostgreSQL's logical replication capabilities with `pgoutput`.

### **5.8 Transaction ordering and large transactions**

Logical decoding must associate changes with their originating transactions.

Consider:

```plaintext
Transaction A starts
Transaction A modifies 100,000 rows
Transaction B starts
Transaction B modifies one row
Transaction B commits
Transaction A commits
```

Transaction start order differs from commit order.

A CDC consumer must not assume that the first transaction encountered in WAL is the first committed transaction.

Large transactions can require substantial buffering or spill storage. Protocols supporting streaming of in-progress transactions still require consumers to honor commit and abort boundaries.

### **5.9 Initial snapshot and exported consistency boundary**

A correct PostgreSQL bootstrap needs to coordinate a consistent database snapshot with a logical decoding position.

Conceptually:

TargetPostgreSQLConnectorTargetPostgreSQLConnector#chatgpt-mermaid-\_r_9i4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9i4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9i4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9i4\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9i4\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9i4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9i4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9i4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9i4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9i4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9i4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9i4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9i4\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9i4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9i4\_ p{margin:0;}#chatgpt-mermaid-\_r_9i4\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_9i4\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9i4\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9i4\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9i4\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9i4\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_9i4\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9i4\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9i4\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9i4\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9i4\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9i4\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9i4\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9i4\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_9i4\_ .labelText,#chatgpt-mermaid-\_r_9i4\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9i4\_ .loopText,#chatgpt-mermaid-\_r_9i4\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9i4\_ .sectionTitle,#chatgpt-mermaid-\_r_9i4\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9i4\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_9i4\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9i4\_ .noteText,#chatgpt-mermaid-\_r_9i4\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_9i4\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_9i4\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_9i4\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_9i4\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_9i4\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_9i4\_ .actor-man circle,#chatgpt-mermaid-\_r_9i4\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_9i4\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9i4\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9i4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9i4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9i4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9i4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9i4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9i4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9i4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9i4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9i4\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9i4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9i4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9i4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9i4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9i4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9i4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9i4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9i4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Establish logical decoding boundaryConsistent snapshot and positionRead rows using associated snapshotLoad initial rowsConsume retained logical changesApply subsequent committed transactions

The snapshot and decoding boundary must be associated by the source protocol.

Independently calling `pg_current_wal_lsn()` and then executing unrelated SELECT statements does not establish this guarantee.

### **5.10 Logical replication failover**

A production failover design must establish whether the promoted server has:

- The required committed data.
- Compatible WAL history.
- The required logical replication slot state.
- A valid continuation position.
- An authoritative source identity.
- Protection against the previous primary continuing to accept writes.

PostgreSQL logical-slot failover capabilities vary by release and configuration.

Do not assume that physical failover automatically makes every logical CDC consumer resumable.

### **5.11 PostgreSQL diagnostic investigation**

```sql
SELECT
    pid,
    application_name,
    state,
    sent_lsn,
    write_lsn,
    flush_lsn,
    replay_lsn
FROM pg_stat_replication;
```

```sql
SELECT *
FROM pg_stat_subscription;
```

```sql
SELECT *
FROM pg_stat_activity
WHERE backend_xmin IS NOT NULL;
```

Long-running snapshots, retained WAL, logical decoding spill activity and consumer progress are important diagnostic dimensions.

## **6. MySQL binary logs and Oracle redo-based CDC**

### **6.1 MySQL InnoDB redo versus binary log**

MySQL has distinct logging mechanisms.

| Mechanism       | Primary responsibility                 |
| --------------- | -------------------------------------- |
| InnoDB redo log | Storage-engine crash recovery          |
| InnoDB undo log | Rollback and MVCC                      |
| Binary log      | Replication and logical change history |
| Relay log       | Received replication events            |

A typical MySQL CDC connector consumes the binary log rather than directly interpreting InnoDB redo pages.

\#chatgpt-mermaid-\_r_9iq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9iq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9iq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9iq\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9iq\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9iq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9iq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9iq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9iq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9iq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9iq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9iq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9iq\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9iq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9iq\_ p{margin:0;}#chatgpt-mermaid-\_r_9iq\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9iq\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9iq\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9iq\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9iq\_ .label text,#chatgpt-mermaid-\_r_9iq\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9iq\_ .node rect,#chatgpt-mermaid-\_r_9iq\_ .node circle,#chatgpt-mermaid-\_r_9iq\_ .node ellipse,#chatgpt-mermaid-\_r_9iq\_ .node polygon,#chatgpt-mermaid-\_r_9iq\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9iq\_ .rough-node .label text,#chatgpt-mermaid-\_r_9iq\_ .node .label text,#chatgpt-mermaid-\_r_9iq\_ .image-shape .label,#chatgpt-mermaid-\_r_9iq\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9iq\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9iq\_ .rough-node .label,#chatgpt-mermaid-\_r_9iq\_ .node .label,#chatgpt-mermaid-\_r_9iq\_ .image-shape .label,#chatgpt-mermaid-\_r_9iq\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9iq\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9iq\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9iq\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9iq\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9iq\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9iq\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9iq\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9iq\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9iq\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_9iq\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9iq\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9iq\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9iq\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9iq\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9iq\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9iq\_ .icon-shape,#chatgpt-mermaid-\_r_9iq\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9iq\_ .icon-shape p,#chatgpt-mermaid-\_r_9iq\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_9iq\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9iq\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9iq\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9iq\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9iq\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9iq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9iq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9iq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9iq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9iq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9iq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9iq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9iq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9iq\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9iq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9iq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9iq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9iq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9iq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9iq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9iq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9iq\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9iq\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9iq\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9iq\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9iq\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9iq\_ .node rect,#chatgpt-mermaid-\_r_9iq\_ .node circle,#chatgpt-mermaid-\_r_9iq\_ .node ellipse,#chatgpt-mermaid-\_r_9iq\_ .node polygon,#chatgpt-mermaid-\_r_9iq\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9iq\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9iq\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9iq\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9iq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9iq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL transactionInnoDBRedo logUndo logBinary log transaction cacheCommitted binary logReplication or CDC readerLogical change records

The database coordinates storage-engine commit and binary-log persistence. Its durability settings influence the guarantees available to downstream replication.

### **6.2 Binary-log formats**

| Format    | Representation                              |
| --------- | ------------------------------------------- |
| STATEMENT | Executed SQL statements                     |
| ROW       | Logical row mutations                       |
| MIXED     | Selection between statement and row logging |

Row-based logging is generally the most suitable foundation for row-oriented CDC.

Representative laboratory settings:

```ini
[mysqld]
server_id = 101
log_bin = mysql-bin
binlog_format = ROW
binlog_row_image = FULL
gtid_mode = ON
enforce_gtid_consistency = ON
```

These settings must be checked against the exact MySQL release and deployment configuration.

### **6.3 Binary-log event structure**

A representative committed transaction can contain:

```plaintext
GTID event
BEGIN
TABLE_MAP event
UPDATE_ROWS event
UPDATE_ROWS event
XID event
```

A decoder uses table-map metadata to interpret row-event column values.

The commit boundary identifies when the complete transaction becomes eligible for committed-state application.

### **6.4 Before and after images**

`binlog_row_image` affects the amount of row information recorded.

| Mode    | General behavior                                                    |
| ------- | ------------------------------------------------------------------- |
| FULL    | Full row images where applicable                                    |
| MINIMAL | Reduced images containing required identity and changed information |
| NOBLOB  | Reduced logging of some unchanged large values                      |

A connector expecting complete before-and-after records must account for the actual source logging configuration.

### **6.5 GTID semantics**

A Global Transaction Identifier identifies a transaction within MySQL GTID history.

Representative form:

```plaintext
server-uuid:transaction-number
```

A GTID set can describe multiple transaction ranges.

```plaintext
uuid-A:1-10000,
uuid-B:1-500
```

GTID sets are not universal scalar offsets.

They are particularly useful for determining which transactions a replica has executed and for resuming replication across compatible server histories.

### **6.6 Diagnostic commands**

```sql
SHOW BINARY LOGS;
```

```sql
SHOW BINARY LOG STATUS;
```

```sql
SELECT @@GLOBAL.gtid_executed;
```

```sql
SELECT @@GLOBAL.gtid_purged;
```

```sql
SHOW VARIABLES LIKE 'binlog_row_image';
```

```sql
SHOW VARIABLES LIKE 'binlog_expire_logs_seconds';
```

For a replica:

```sql
SHOW REPLICA STATUS\G
```

Command availability and naming differ across MySQL versions. For example, older releases use `SHOW MASTER STATUS` rather than `SHOW BINARY LOG STATUS`.

### **6.7 Inspect binary logs**

For an authorized local laboratory:

```bash
mysqlbinlog \
  --base64-output=DECODE-ROWS \
  --verbose \
  mysql-bin.000001
```

This helps inspect transaction boundaries and row events.

Binary logs can contain sensitive production data. Access and retention must be appropriately restricted.

### **6.8 MySQL durability settings**

Two important settings are:

```ini
innodb_flush_log_at_trx_commit = 1
sync_binlog = 1
```

These are commonly associated with stronger local durability configurations.

Actual durability still depends on storage behavior, operating-system semantics and the database's commit protocol.

Neither setting independently establishes replicated durability or end-to-end CDC delivery.

### **6.9 MySQL schema history**

A row-event decoder must know how to interpret the table schema at the time an event was generated.

Consider:

```plaintext
Position 100: UPDATE table with schema V1
Position 101: ALTER TABLE
Position 102: UPDATE table with schema V2
```

Decoding position 100 using only schema V2 can produce incorrect results.

Connectors therefore need an appropriate schema-history mechanism, not merely the current source schema.

### **6.10 Oracle redo and GoldenGate**

Oracle uses redo logs and System Change Numbers (SCNs) as important components of transaction recovery and change processing.

Representative Oracle CDC architecture:

\#chatgpt-mermaid-\_r_9l1\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9l1\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9l1\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9l1\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9l1\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9l1\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9l1\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9l1\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9l1\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9l1\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9l1\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9l1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9l1\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9l1\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9l1\_ p{margin:0;}#chatgpt-mermaid-\_r_9l1\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9l1\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9l1\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9l1\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9l1\_ .label text,#chatgpt-mermaid-\_r_9l1\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9l1\_ .node rect,#chatgpt-mermaid-\_r_9l1\_ .node circle,#chatgpt-mermaid-\_r_9l1\_ .node ellipse,#chatgpt-mermaid-\_r_9l1\_ .node polygon,#chatgpt-mermaid-\_r_9l1\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9l1\_ .rough-node .label text,#chatgpt-mermaid-\_r_9l1\_ .node .label text,#chatgpt-mermaid-\_r_9l1\_ .image-shape .label,#chatgpt-mermaid-\_r_9l1\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9l1\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9l1\_ .rough-node .label,#chatgpt-mermaid-\_r_9l1\_ .node .label,#chatgpt-mermaid-\_r_9l1\_ .image-shape .label,#chatgpt-mermaid-\_r_9l1\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9l1\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9l1\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9l1\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9l1\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9l1\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9l1\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9l1\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9l1\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9l1\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_9l1\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9l1\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9l1\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9l1\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9l1\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9l1\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9l1\_ .icon-shape,#chatgpt-mermaid-\_r_9l1\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9l1\_ .icon-shape p,#chatgpt-mermaid-\_r_9l1\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_9l1\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9l1\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9l1\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9l1\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9l1\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9l1\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9l1\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9l1\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9l1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9l1\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9l1\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9l1\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9l1\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9l1\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9l1\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9l1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9l1\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9l1\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9l1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9l1\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9l1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9l1\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9l1\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9l1\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9l1\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9l1\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9l1\_ .node rect,#chatgpt-mermaid-\_r_9l1\_ .node circle,#chatgpt-mermaid-\_r_9l1\_ .node ellipse,#chatgpt-mermaid-\_r_9l1\_ .node polygon,#chatgpt-mermaid-\_r_9l1\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9l1\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9l1\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9l1\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9l1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9l1\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Oracle databaseOnline and archived redoExtract or log-miningcomponentTrail or change streamApply componentTarget database

Relevant technologies include Oracle LogMiner and Oracle GoldenGate.

Important engineering concerns include supplemental logging, transaction assembly, redo retention, SCN-based recovery, schema evolution and large-transaction handling.

Exact capabilities depend on Oracle version, connector implementation and licensing.

### **6.11 Cross-engine comparison**

| Dimension              | SQL Server                      | PostgreSQL                         | MySQL                  | Oracle                           |
| ---------------------- | ------------------------------- | ---------------------------------- | ---------------------- | -------------------------------- |
| Primary CDC foundation | Transaction log                 | WAL                                | Binary log             | Redo                             |
| Native position        | LSN                             | LSN                                | File/offset, GTID      | SCN and redo positions           |
| Retention mechanism    | Log and CDC cleanup             | WAL and slots                      | Binlog retention       | Redo/archive retention           |
| Logical row capture    | CDC capture tables              | Logical decoding                   | Row events             | Log mining/extraction            |
| Before-image control   | Capture semantics               | Replica identity                   | Row-image setting      | Supplemental logging             |
| Schema evolution       | Capture-instance considerations | Relation metadata and DDL handling | Schema history         | Dictionary and metadata handling |
| Failover recovery      | Deployment-dependent            | Slot/history-dependent             | GTID/history-dependent | Redo/history-dependent           |

The common architectural concepts are similar, but their concrete positions and recovery contracts are not interchangeable.

## **7. Consistent snapshots, incremental snapshots and streaming**

### **7.1 The snapshot-streaming race**

Consider this unsafe bootstrap:

```plaintext
1. Read all source rows.
2. Determine current log position.
3. Start CDC from that position.
```

A source mutation occurring between steps 1 and 2 can be missed permanently.

### **7.2 Correct snapshot contract**

A snapshot must represent source state at a known committed boundary \\(H\\).

Let \\(S_H\\) be that state and \\(C_i\\) represent subsequent committed transactions.

Then:

\\[ S_N=Apply(S_H,C\_{H+1},\ldots,C_N) \\]

This is the fundamental snapshot-plus-streaming reconstruction contract.

\#chatgpt-mermaid-\_r_9lc\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9lc\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9lc\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9lc\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9lc\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9lc\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9lc\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9lc\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9lc\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9lc\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9lc\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9lc\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9lc\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9lc\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9lc\_ p{margin:0;}#chatgpt-mermaid-\_r_9lc\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9lc\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9lc\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9lc\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9lc\_ .label text,#chatgpt-mermaid-\_r_9lc\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9lc\_ .node rect,#chatgpt-mermaid-\_r_9lc\_ .node circle,#chatgpt-mermaid-\_r_9lc\_ .node ellipse,#chatgpt-mermaid-\_r_9lc\_ .node polygon,#chatgpt-mermaid-\_r_9lc\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9lc\_ .rough-node .label text,#chatgpt-mermaid-\_r_9lc\_ .node .label text,#chatgpt-mermaid-\_r_9lc\_ .image-shape .label,#chatgpt-mermaid-\_r_9lc\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9lc\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9lc\_ .rough-node .label,#chatgpt-mermaid-\_r_9lc\_ .node .label,#chatgpt-mermaid-\_r_9lc\_ .image-shape .label,#chatgpt-mermaid-\_r_9lc\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9lc\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9lc\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9lc\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9lc\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9lc\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9lc\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9lc\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9lc\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9lc\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_9lc\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9lc\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9lc\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9lc\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9lc\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9lc\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9lc\_ .icon-shape,#chatgpt-mermaid-\_r_9lc\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9lc\_ .icon-shape p,#chatgpt-mermaid-\_r_9lc\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_9lc\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9lc\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9lc\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9lc\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9lc\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9lc\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9lc\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9lc\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9lc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lc\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9lc\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9lc\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9lc\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lc\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9lc\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9lc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lc\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9lc\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9lc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lc\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9lc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lc\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9lc\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9lc\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9lc\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9lc\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9lc\_ .node rect,#chatgpt-mermaid-\_r_9lc\_ .node circle,#chatgpt-mermaid-\_r_9lc\_ .node ellipse,#chatgpt-mermaid-\_r_9lc\_ .node polygon,#chatgpt-mermaid-\_r_9lc\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9lc\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9lc\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9lc\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9lc\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9lc\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Consistent source snapshotat HInitialize targetRetained changes after HOrdered transactionapplicationTarget at position NIndependent reconciliation

### **7.3 Snapshot isolation**

A long-running snapshot needs a stable view of source data.

Depending on the database, this may involve MVCC snapshots, locking or engine-specific exported snapshot mechanisms.

Potential operational costs include:

| Engine                | Potential snapshot cost                                |
| --------------------- | ------------------------------------------------------ |
| SQL Server            | Version-store growth and retained row versions         |
| PostgreSQL            | Old tuple retention and vacuum interference            |
| MySQL                 | Undo-history growth and purge delay                    |
| Distributed databases | Retained historical versions and distributed read cost |

Snapshot consistency is not free.

### **7.4 Incremental snapshots**

Large databases may be snapshotted in chunks.

```sql
SELECT AccountId, BalanceMinor
FROM Accounts
WHERE AccountId > @LastKey
ORDER BY AccountId
OFFSET 0 ROWS
FETCH NEXT 10000 ROWS ONLY;
```

Keyset pagination avoids repeatedly scanning increasingly large OFFSET ranges.

However, chunking alone does not establish consistency while source mutations continue.

### **7.5 Low and high watermarks**

A representative incremental snapshot protocol:

Change streamDatabaseConnectorChange streamDatabaseConnector#chatgpt-mermaid-\_r_9lo\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9lo\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9lo\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9lo\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9lo\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9lo\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9lo\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9lo\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9lo\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9lo\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9lo\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9lo\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9lo\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9lo\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9lo\_ p{margin:0;}#chatgpt-mermaid-\_r_9lo\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_9lo\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lo\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lo\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9lo\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9lo\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_9lo\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9lo\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9lo\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9lo\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9lo\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9lo\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9lo\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9lo\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_9lo\_ .labelText,#chatgpt-mermaid-\_r_9lo\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9lo\_ .loopText,#chatgpt-mermaid-\_r_9lo\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9lo\_ .sectionTitle,#chatgpt-mermaid-\_r_9lo\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9lo\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_9lo\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9lo\_ .noteText,#chatgpt-mermaid-\_r_9lo\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_9lo\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_9lo\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_9lo\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_9lo\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_9lo\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_9lo\_ .actor-man circle,#chatgpt-mermaid-\_r_9lo\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_9lo\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9lo\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9lo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9lo\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9lo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9lo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lo\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9lo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lo\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Establish low watermarkRead key-range chunkSnapshot rowsEstablish high watermarkChanges between watermarksResolve snapshot and streaming overlapEmit reconciled chunk

The protocol must resolve changes occurring during the chunk read.

For example:

| Key | Snapshot observation | Concurrent CDC event | Required final handling             |
| --- | -------------------- | -------------------- | ----------------------------------- |
| A   | Balance 100          | Update to 120        | Do not overwrite 120 with stale 100 |
| B   | Balance 200          | Delete               | Do not resurrect B                  |
| C   | Absent               | Insert 300           | Preserve inserted C                 |
| D   | Balance 400          | No change            | Emit snapshot value                 |

Debezium incremental snapshots use watermark-based techniques to coordinate snapshot reads and streaming changes. Exact algorithms and supported signaling mechanisms depend on connector version.

### **7.6 Snapshot strategies**

| Strategy                | Advantage                     | Limitation                              |
| ----------------------- | ----------------------------- | --------------------------------------- |
| Blocking snapshot       | Simple consistency boundary   | Source availability impact              |
| MVCC snapshot           | Concurrent source writes      | Retained history cost                   |
| Backup-based bootstrap  | Efficient for large databases | Requires compatible recovery position   |
| Incremental snapshot    | Bounded chunk processing      | Complex overlap handling                |
| Parallel snapshot       | Higher extraction throughput  | Coordinated consistency required        |
| Shadow-target bootstrap | Safe production publication   | Additional storage and operational cost |

### **7.7 Rebootstrap**

Rebootstrap becomes necessary when the required source history is unavailable or untrustworthy.

Typical causes include expired CDC retention, invalid replication slots, incompatible source failover, corrupted checkpoints and irrecoverable target inconsistency.

A production rebootstrap should normally build a new target generation, catch it up, validate it and publish it only after the required checks pass.

BankDDS v0.11 implements one-time atomic bootstrap into a dedicated local target. It does not implement online shadow-target publication.

## **8. Distributed CDC delivery and recovery protocols**

### **8.1 End-to-end architecture**

\#chatgpt-mermaid-\_r_9lv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9lv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9lv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9lv\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9lv\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9lv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9lv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9lv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9lv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9lv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9lv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9lv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9lv\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9lv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9lv\_ p{margin:0;}#chatgpt-mermaid-\_r_9lv\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9lv\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9lv\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9lv\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9lv\_ .label text,#chatgpt-mermaid-\_r_9lv\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9lv\_ .node rect,#chatgpt-mermaid-\_r_9lv\_ .node circle,#chatgpt-mermaid-\_r_9lv\_ .node ellipse,#chatgpt-mermaid-\_r_9lv\_ .node polygon,#chatgpt-mermaid-\_r_9lv\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9lv\_ .rough-node .label text,#chatgpt-mermaid-\_r_9lv\_ .node .label text,#chatgpt-mermaid-\_r_9lv\_ .image-shape .label,#chatgpt-mermaid-\_r_9lv\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9lv\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9lv\_ .rough-node .label,#chatgpt-mermaid-\_r_9lv\_ .node .label,#chatgpt-mermaid-\_r_9lv\_ .image-shape .label,#chatgpt-mermaid-\_r_9lv\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9lv\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9lv\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9lv\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9lv\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9lv\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9lv\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9lv\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9lv\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9lv\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_9lv\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9lv\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9lv\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9lv\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9lv\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9lv\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9lv\_ .icon-shape,#chatgpt-mermaid-\_r_9lv\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9lv\_ .icon-shape p,#chatgpt-mermaid-\_r_9lv\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_9lv\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9lv\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9lv\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9lv\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9lv\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9lv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9lv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9lv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9lv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9lv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9lv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9lv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lv\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9lv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9lv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9lv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9lv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9lv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9lv\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9lv\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9lv\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9lv\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9lv\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9lv\_ .node rect,#chatgpt-mermaid-\_r_9lv\_ .node circle,#chatgpt-mermaid-\_r_9lv\_ .node ellipse,#chatgpt-mermaid-\_r_9lv\_ .node polygon,#chatgpt-mermaid-\_r_9lv\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9lv\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9lv\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9lv\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9lv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9lv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Source transactionCommitted source logCDC capture connectorConnector offsetDurable brokerTarget consumerTarget transactionTarget rowsInbox and checkpointBroker acknowledgement

There are multiple independent progress boundaries.

| Boundary             | Meaning                               |
| -------------------- | ------------------------------------- |
| Source head          | Latest committed source transaction   |
| Capture position     | Source history decoded                |
| Publication position | Changes accepted by transport         |
| Consumer position    | Changes delivered or fetched          |
| Apply checkpoint     | Changes durably applied to target     |
| Validation watermark | Target state independently reconciled |

A healthy capture position does not establish a healthy target.

### **8.2 Failure windows**

| Failure point                                  | Potential result                    |
| ---------------------------------------------- | ----------------------------------- |
| Source commits before capture                  | Change waits in retained log        |
| Connector publishes before saving offset       | Duplicate publication               |
| Connector saves offset before safe publication | Possible lost change                |
| Consumer receives before target commit         | Safe redelivery if not acknowledged |
| Target commits before consumer acknowledgement | Duplicate delivery                  |
| Consumer acknowledges before target commit     | Possible lost target effect         |
| Target mutation commits before checkpoint      | Duplicate application risk          |
| Checkpoint commits before target mutation      | Permanent omission risk             |

The ordering of durable operations determines the recovery contract.

### **8.3 Atomic target application**

The preferred local target transaction contains:

```plaintext
BEGIN

Validate source history.
Validate next transaction position.
Validate duplicate identity.
Apply all source transaction mutations.
Persist transaction receipt.
Advance target checkpoint.

COMMIT
```

If any step fails, the entire transaction rolls back.

This is the actual approach implemented in BankDDS v0.11.

### **8.4 Duplicate delivery**

Suppose a consumer applies transaction 100 successfully but crashes before acknowledging the broker.

On restart, transaction 100 is delivered again.

The target should distinguish:

| Incoming transaction                     | Required behavior                |
| ---------------------------------------- | -------------------------------- |
| Same identity and same payload           | Idempotent no-op                 |
| Same identity and different payload      | Reject conflicting duplicate     |
| Next valid position                      | Apply                            |
| Future position with missing predecessor | Reject or buffer                 |
| Different source history                 | Reject pending explicit recovery |

Blindly ignoring every message whose position is below the checkpoint can conceal conflicting history.

### **8.5 Before-image validation**

Consider a source change:

```plaintext
Account A: 100 → 70
```

The target currently contains 90.

Blindly setting the target to 70 can conceal an earlier inconsistency.

A stricter consumer can require:

\\[ TargetCurrentValue=BeforeImage \\]

If the condition fails, stop the affected stream and investigate.

Before-image validation is useful but not universally possible. Some source CDC formats do not contain complete old values.

It also does not prove historical correctness if incorrect changes happen to produce matching current values.

### **8.6 Conditional versioned upserts**

A target can maintain a source version per key.

Representative SQL:

```sql
UPDATE TargetAccounts
SET
    BalanceMinor = @AfterBalance,
    SourceVersion = @IncomingVersion
WHERE AccountId = @AccountId
  AND SourceVersion < @IncomingVersion;
```

A complete implementation also handles inserts, deletes, same-version conflicts and source-history changes.

For deleted records, a persistent version tombstone may be required to prevent an older insert from resurrecting the record.

BankDDS uses contiguous transaction positions and retained transaction receipts rather than per-key version tombstones.

### **8.7 Out-of-order processing**

Suppose the source emits:

```plaintext
Position 101: A = 100
Position 102: A = 70
Position 103: A = 120
```

If the consumer processes 103 before 102 and applies both without version checks, the final target value becomes 70 instead of 120.

Possible solutions include strict sequential processing, per-key ordering, conditional version updates and bounded reordering buffers.

For transaction-preserving financial replication, per-key ordering alone may be insufficient because one transaction can affect multiple keys.

### **8.8 Parallelism versus transaction preservation**

**Partition by account**

High parallelism; cross-partition transaction coordination required.

**Preserve transaction**

Preserves local atomic visibility; may limit parallelism.

Partitioning by transaction ID alone also does not automatically preserve ordering between transactions affecting the same account.

A production scheduler may need dependency tracking or explicit serialization domains.

### **8.9 Exactly-once boundaries**

| Claim                            | What must be established                                             |
| -------------------------------- | -------------------------------------------------------------------- |
| Exactly-once publication         | Broker and producer transaction protocol                             |
| Exactly-once local target effect | Atomic deduplication and target mutation                             |
| Exactly-once financial effect    | Authoritative business identity and financial transaction invariants |
| Exactly-once external payment    | External payment protocol and reconciliation                         |
| Exactly-once recovery            | Compatible retained history and durable recovery state               |

BankDDS v0.11 establishes tested idempotent local target application for its supported transaction model.

It does not establish exactly-once network delivery or exactly-once external financial effects.

### **8.10 Schema evolution**

CDC schema changes can affect both decoding and target application.

| Source change            | Target consideration                     |
| ------------------------ | ---------------------------------------- |
| Add nullable column      | Often backward-compatible                |
| Add required column      | Requires defaults or migration           |
| Rename column            | Mapping and compatibility changes        |
| Drop column              | Consumer compatibility                   |
| Change numeric precision | Potential financial rounding or overflow |
| Change primary key       | Repartitioning and identity migration    |
| Change data type         | Conversion and historical decoding       |

A schema registry or schema-history store helps preserve interpretation, but does not independently guarantee business compatibility.

### **8.11 Poison records**

A poison record is a change that repeatedly fails processing.

Possible causes include unsupported schema, invalid encoding, missing target constraints, unexpected before images or application defects.

For a financial transaction stream, moving the record to a dead-letter queue and advancing the checkpoint may violate completeness.

The safer policy is to quarantine the affected transaction, stop unsafe checkpoint advancement, repair the problem and replay.

### **8.12 Source failover and fencing**

After failover:

\#chatgpt-mermaid-\_r_9mr\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9mr\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9mr\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9mr\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9mr\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9mr\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9mr\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9mr\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9mr\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9mr\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9mr\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9mr\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9mr\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9mr\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9mr\_ p{margin:0;}#chatgpt-mermaid-\_r_9mr\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9mr\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9mr\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9mr\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9mr\_ .label text,#chatgpt-mermaid-\_r_9mr\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9mr\_ .node rect,#chatgpt-mermaid-\_r_9mr\_ .node circle,#chatgpt-mermaid-\_r_9mr\_ .node ellipse,#chatgpt-mermaid-\_r_9mr\_ .node polygon,#chatgpt-mermaid-\_r_9mr\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9mr\_ .rough-node .label text,#chatgpt-mermaid-\_r_9mr\_ .node .label text,#chatgpt-mermaid-\_r_9mr\_ .image-shape .label,#chatgpt-mermaid-\_r_9mr\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9mr\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9mr\_ .rough-node .label,#chatgpt-mermaid-\_r_9mr\_ .node .label,#chatgpt-mermaid-\_r_9mr\_ .image-shape .label,#chatgpt-mermaid-\_r_9mr\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9mr\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9mr\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9mr\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9mr\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9mr\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9mr\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9mr\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9mr\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9mr\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_9mr\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9mr\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9mr\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9mr\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9mr\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9mr\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9mr\_ .icon-shape,#chatgpt-mermaid-\_r_9mr\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9mr\_ .icon-shape p,#chatgpt-mermaid-\_r_9mr\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_9mr\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9mr\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9mr\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9mr\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9mr\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9mr\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9mr\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9mr\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9mr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9mr\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9mr\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9mr\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9mr\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9mr\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9mr\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9mr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9mr\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9mr\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9mr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9mr\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9mr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9mr\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9mr\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9mr\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9mr\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9mr\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9mr\_ .node rect,#chatgpt-mermaid-\_r_9mr\_ .node circle,#chatgpt-mermaid-\_r_9mr\_ .node ellipse,#chatgpt-mermaid-\_r_9mr\_ .node polygon,#chatgpt-mermaid-\_r_9mr\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9mr\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9mr\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9mr\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9mr\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9mr\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Source primary failureFence obsolete writerEstablish new authoritativesourceValidate source historyCheckpoint compatibleResume from retainedpositionControlled rebootstrapReconcileYesNo

A source connector should not blindly resume from a numeric position against a newly promoted database.

The source history, retained changes and acknowledged financial transactions must be validated.

## **9. Debezium, Kafka Connect and managed CDC platforms**

### **9.1 Debezium architecture**

Debezium is an open-source CDC platform with connectors for multiple database technologies.

A common deployment uses Kafka Connect.

\#chatgpt-mermaid-\_r_9mt\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9mt\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9mt\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9mt\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9mt\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9mt\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9mt\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9mt\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9mt\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9mt\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9mt\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9mt\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9mt\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9mt\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9mt\_ p{margin:0;}#chatgpt-mermaid-\_r_9mt\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9mt\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9mt\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9mt\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9mt\_ .label text,#chatgpt-mermaid-\_r_9mt\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9mt\_ .node rect,#chatgpt-mermaid-\_r_9mt\_ .node circle,#chatgpt-mermaid-\_r_9mt\_ .node ellipse,#chatgpt-mermaid-\_r_9mt\_ .node polygon,#chatgpt-mermaid-\_r_9mt\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9mt\_ .rough-node .label text,#chatgpt-mermaid-\_r_9mt\_ .node .label text,#chatgpt-mermaid-\_r_9mt\_ .image-shape .label,#chatgpt-mermaid-\_r_9mt\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9mt\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9mt\_ .rough-node .label,#chatgpt-mermaid-\_r_9mt\_ .node .label,#chatgpt-mermaid-\_r_9mt\_ .image-shape .label,#chatgpt-mermaid-\_r_9mt\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9mt\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9mt\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9mt\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9mt\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9mt\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9mt\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9mt\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9mt\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9mt\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_9mt\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9mt\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9mt\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9mt\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9mt\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9mt\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9mt\_ .icon-shape,#chatgpt-mermaid-\_r_9mt\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9mt\_ .icon-shape p,#chatgpt-mermaid-\_r_9mt\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_9mt\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9mt\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9mt\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9mt\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9mt\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9mt\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9mt\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9mt\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9mt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9mt\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9mt\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9mt\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9mt\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9mt\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9mt\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9mt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9mt\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9mt\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9mt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9mt\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9mt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9mt\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9mt\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9mt\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9mt\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9mt\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9mt\_ .node rect,#chatgpt-mermaid-\_r_9mt\_ .node circle,#chatgpt-mermaid-\_r_9mt\_ .node ellipse,#chatgpt-mermaid-\_r_9mt\_ .node polygon,#chatgpt-mermaid-\_r_9mt\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9mt\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9mt\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9mt\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9mt\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9mt\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL ServerDebezium source connectorsPostgreSQLMySQLKafka Connect workersKafka topicsConnector offsetsSchema history whererequiredSink connectorStream processorCustom consumer

### **9.2 Representative PostgreSQL connector configuration**

```json
{
  "name": "banking-postgres",
  "config": {
    "connector.class": "io.debezium.connector.postgresql.PostgresConnector",
    "database.hostname": "postgres",
    "database.port": "5432",
    "database.user": "cdc_reader",
    "database.password": "${file:/secrets/db.properties:password}",
    "database.dbname": "banking",
    "topic.prefix": "banking",
    "plugin.name": "pgoutput",
    "slot.name": "banking_cdc",
    "publication.name": "banking_publication",
    "table.include.list": "public.accounts,public.payments",
    "snapshot.mode": "initial",
    "provide.transaction.metadata": "true"
  }
}
```

This is a representative configuration, not an executed deployment.

The secret-provider configuration, connector version, source publication and database permissions must be established separately.

### **9.3 Debezium event structure**

A simplified event:

```json
{
  "before": {
    "account_id": 1001,
    "balance_minor": 100000
  },
  "after": {
    "account_id": 1001,
    "balance_minor": 75000
  },
  "source": {
    "db": "banking",
    "table": "accounts",
    "lsn": 123456789
  },
  "op": "u",
  "ts_ms": 1798286400000
}
```

Common operation codes include:

| Code | Meaning                   |
| ---- | ------------------------- |
| `c`  | Create                    |
| `u`  | Update                    |
| `d`  | Delete                    |
| `r`  | Snapshot read             |
| `t`  | Truncate, where supported |

Actual fields vary by connector and configuration.

### **9.4 Kafka Connect internal state**

In distributed mode, Kafka Connect uses internal topics to maintain configuration, offset and status information.

Representative configuration:

```properties
group.id=banking-connect-cluster

config.storage.topic=connect-configs
offset.storage.topic=connect-offsets
status.storage.topic=connect-status

config.storage.replication.factor=3
offset.storage.replication.factor=3
status.storage.replication.factor=3
```

Connector offsets must be protected because they determine restart behavior.

Manually modifying them can cause duplication, omissions or incompatible recovery.

### **9.5 Kafka partition ordering**

Kafka provides ordering within a partition.

It does not provide one total ordering across all topic partitions.

If a transaction changes rows published to multiple topics or partitions, downstream consumers must reconstruct the required transaction boundary using appropriate metadata and buffering.

A single row-oriented sink connector should not automatically be assumed to preserve source transaction atomicity.

### **9.6 Transaction metadata**

Debezium can expose transaction metadata for supported connectors.

This can help identify transaction boundaries and event ordering.

A transaction-preserving consumer must still handle:

- Missing transaction fragments.
- Duplicate fragments.
- Delayed end markers.
- Cross-topic ordering.
- Large transaction memory usage.
- Restart recovery of partially assembled transactions.

Transaction metadata is an input to correctness, not the complete correctness mechanism.

### **9.7 Azure CDC architectures**

| Service                       | Architectural role                                         |
| ----------------------------- | ---------------------------------------------------------- |
| Azure Data Factory            | Managed data integration and supported incremental capture |
| Azure Event Hubs              | Partitioned event transport                                |
| Azure Service Bus             | Enterprise messaging and workflow integration              |
| Azure Functions               | Event processing                                           |
| Azure Container Apps          | Hosted custom connectors and consumers                     |
| AKS                           | Containerized CDC platform                                 |
| Azure SQL                     | Transactional source or target                             |
| Azure Database for PostgreSQL | Logical-decoding source or relational target               |
| Azure Data Lake Storage       | Durable analytical landing zone                            |
| Azure Monitor                 | Operational telemetry                                      |

A representative Azure architecture:

\#chatgpt-mermaid-\_r_9no\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9no\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9no\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9no\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9no\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9no\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9no\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9no\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9no\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9no\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9no\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9no\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9no\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9no\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9no\_ p{margin:0;}#chatgpt-mermaid-\_r_9no\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9no\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9no\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9no\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9no\_ .label text,#chatgpt-mermaid-\_r_9no\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9no\_ .node rect,#chatgpt-mermaid-\_r_9no\_ .node circle,#chatgpt-mermaid-\_r_9no\_ .node ellipse,#chatgpt-mermaid-\_r_9no\_ .node polygon,#chatgpt-mermaid-\_r_9no\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9no\_ .rough-node .label text,#chatgpt-mermaid-\_r_9no\_ .node .label text,#chatgpt-mermaid-\_r_9no\_ .image-shape .label,#chatgpt-mermaid-\_r_9no\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9no\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9no\_ .rough-node .label,#chatgpt-mermaid-\_r_9no\_ .node .label,#chatgpt-mermaid-\_r_9no\_ .image-shape .label,#chatgpt-mermaid-\_r_9no\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9no\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9no\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9no\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9no\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9no\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9no\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9no\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9no\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9no\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_9no\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9no\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9no\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9no\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9no\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9no\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9no\_ .icon-shape,#chatgpt-mermaid-\_r_9no\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9no\_ .icon-shape p,#chatgpt-mermaid-\_r_9no\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_9no\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9no\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9no\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9no\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9no\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9no\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9no\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9no\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9no\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9no\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9no\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9no\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9no\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9no\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9no\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9no\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9no\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9no\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9no\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9no\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9no\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9no\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9no\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9no\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9no\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9no\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9no\_ .node rect,#chatgpt-mermaid-\_r_9no\_ .node circle,#chatgpt-mermaid-\_r_9no\_ .node ellipse,#chatgpt-mermaid-\_r_9no\_ .node polygon,#chatgpt-mermaid-\_r_9no\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9no\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9no\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9no\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9no\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9no\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Azure SQL or PostgreSQLCDC connectorEvent Hubs or KafkaStream processorOperational data storeData lakeAnalytical platformAzure Monitor

### **9.8 Databricks Lakeflow Connect**

Lakeflow Connect provides managed and standard ingestion capabilities for supported sources.

For your Databricks data engineering learning roadmap, CDC connects directly to incremental ingestion, Unity Catalog governance, streaming tables and Delta Lake processing.

A representative analytical pipeline:

\#chatgpt-mermaid-\_r_9od\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9od\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9od\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9od\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9od\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9od\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9od\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9od\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9od\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9od\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9od\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9od\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9od\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9od\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9od\_ p{margin:0;}#chatgpt-mermaid-\_r_9od\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9od\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9od\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9od\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9od\_ .label text,#chatgpt-mermaid-\_r_9od\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9od\_ .node rect,#chatgpt-mermaid-\_r_9od\_ .node circle,#chatgpt-mermaid-\_r_9od\_ .node ellipse,#chatgpt-mermaid-\_r_9od\_ .node polygon,#chatgpt-mermaid-\_r_9od\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9od\_ .rough-node .label text,#chatgpt-mermaid-\_r_9od\_ .node .label text,#chatgpt-mermaid-\_r_9od\_ .image-shape .label,#chatgpt-mermaid-\_r_9od\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9od\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9od\_ .rough-node .label,#chatgpt-mermaid-\_r_9od\_ .node .label,#chatgpt-mermaid-\_r_9od\_ .image-shape .label,#chatgpt-mermaid-\_r_9od\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9od\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9od\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9od\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9od\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9od\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9od\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9od\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9od\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9od\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_9od\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9od\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9od\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9od\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9od\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9od\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9od\_ .icon-shape,#chatgpt-mermaid-\_r_9od\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9od\_ .icon-shape p,#chatgpt-mermaid-\_r_9od\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_9od\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9od\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9od\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9od\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9od\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9od\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9od\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9od\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9od\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9od\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9od\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9od\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9od\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9od\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9od\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9od\_ .node rect,#chatgpt-mermaid-\_r_9od\_ .node circle,#chatgpt-mermaid-\_r_9od\_ .node ellipse,#chatgpt-mermaid-\_r_9od\_ .node polygon,#chatgpt-mermaid-\_r_9od\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9od\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9od\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9od\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9od\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9od\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Operational databaseLakeflow Connect or CDCingestionBronze change recordsSilver current state andhistoryGold banking analyticsAudit and reconciliation

An illustrative Delta Lake current-state merge:

```sql
MERGE INTO silver.accounts AS target
USING staged_account_changes AS source
ON target.account_id = source.account_id

WHEN MATCHED
    AND source.operation = 'DELETE'
    AND source.source_version > target.source_version
THEN DELETE

WHEN MATCHED
    AND source.operation <> 'DELETE'
    AND source.source_version > target.source_version
THEN UPDATE SET
    target.balance_minor = source.balance_minor,
    target.source_version = source.source_version

WHEN NOT MATCHED
    AND source.operation <> 'DELETE'
THEN INSERT
(
    account_id,
    balance_minor,
    source_version
)
VALUES
(
    source.account_id,
    source.balance_minor,
    source.source_version
);
```

This example requires additional safeguards:

- Deduplicate or otherwise resolve multiple source rows matching the same target key.
- Preserve deletion-version evidence if older events may arrive later.
- Compare versions only within compatible source histories.
- Preserve required transaction boundaries.
- Validate target state independently.

Without retained deletion-version evidence, a delayed insert can resurrect a deleted account.

### **9.9 Platform decision matrix**

| Requirement                              | Candidate architecture                           |
| ---------------------------------------- | ------------------------------------------------ |
| SQL Server historical row changes        | Native SQL Server CDC                            |
| Lightweight SQL Server synchronization   | Change Tracking                                  |
| PostgreSQL-to-PostgreSQL replication     | Native logical replication                       |
| Heterogeneous database CDC               | Debezium or managed CDC                          |
| High-volume event transport              | Kafka or Event Hubs                              |
| Managed analytical ingestion             | Lakeflow Connect or comparable managed ingestion |
| Business integration events              | Transactional outbox                             |
| Financial transaction-preserving replica | Explicit transaction-aware CDC consumer          |
| Simple periodic reference data           | Batch extraction                                 |

Current connector availability, service limits and managed-service capabilities were not live-verified for this lesson.

## **10. Build from scratch — BankDDS v0.11**

### **10.1 Actual implementation deliverable**

**BankDDS v0.11 — Persistent Change Data Capture**

Download complete BankDDS v0.11 package

Derived from the actual BankDDS v0.10 archive

Complete regression suite

# **157 / 157**

Actual regression runtime

# **4.757 s**

Inherited tests passed

# **139**

New CDC tests passed

# **18**

All 40 inherited files preserved byte-for-byte

Actual persistent source and target transactions

Event-store, LSM, secondary-index and query integration

44-file ZIP archive integrity verified

### **10.2 Inherited package verification**

I extracted the actual `bankdds_v10.zip` package, inspected its event-store implementation and integration tests, and executed its complete inherited regression suite before adding the CDC subsystem.

The baseline result was:

```plaintext
----------------------------------------------------------------------
Ran 139 tests in 2.412s

OK
```

All 40 inherited files were subsequently compared byte-for-byte against the original archive.

No inherited implementation or regression test was modified.

### **10.3 Package structure**

```plaintext
bankdds_v11/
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
├── cdc.py                     NEW
├── test_cdc.py                NEW
├── README-v11.md              NEW
├── regression-v11.txt         NEW
└── All remaining inherited files
```

### **10.4 Implementation decision**

The new CDC subsystem uses two separate SQLite database files:

- A transactional source database containing primary rows and a change journal.
- A transactional target database containing replicated rows, transaction receipts and a durable checkpoint.

This establishes actual local transactional behavior without changing the inherited LSM engine.

The source change journal is maintained by the application inside the same transaction as source mutations.

**It is not a native SQLite WAL decoder, SQL Server transaction-log reader, PostgreSQL logical decoder or MySQL binary-log parser.**

### **10.5 Actual implementation architecture**

\#chatgpt-mermaid-\_r_9pj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9pj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9pj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9pj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9pj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9pj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9pj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9pj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9pj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9pj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9pj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9pj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9pj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9pj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9pj\_ p{margin:0;}#chatgpt-mermaid-\_r_9pj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9pj\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9pj\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9pj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9pj\_ .label text,#chatgpt-mermaid-\_r_9pj\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9pj\_ .node rect,#chatgpt-mermaid-\_r_9pj\_ .node circle,#chatgpt-mermaid-\_r_9pj\_ .node ellipse,#chatgpt-mermaid-\_r_9pj\_ .node polygon,#chatgpt-mermaid-\_r_9pj\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9pj\_ .rough-node .label text,#chatgpt-mermaid-\_r_9pj\_ .node .label text,#chatgpt-mermaid-\_r_9pj\_ .image-shape .label,#chatgpt-mermaid-\_r_9pj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9pj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9pj\_ .rough-node .label,#chatgpt-mermaid-\_r_9pj\_ .node .label,#chatgpt-mermaid-\_r_9pj\_ .image-shape .label,#chatgpt-mermaid-\_r_9pj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9pj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9pj\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9pj\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9pj\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9pj\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9pj\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9pj\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9pj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9pj\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_9pj\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9pj\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9pj\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9pj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9pj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9pj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9pj\_ .icon-shape,#chatgpt-mermaid-\_r_9pj\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9pj\_ .icon-shape p,#chatgpt-mermaid-\_r_9pj\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_9pj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9pj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9pj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9pj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9pj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9pj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9pj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9pj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9pj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9pj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9pj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9pj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9pj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9pj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9pj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9pj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9pj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9pj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9pj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9pj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9pj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9pj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9pj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9pj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9pj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9pj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9pj\_ .node rect,#chatgpt-mermaid-\_r_9pj\_ .node circle,#chatgpt-mermaid-\_r_9pj\_ .node ellipse,#chatgpt-mermaid-\_r_9pj\_ .node polygon,#chatgpt-mermaid-\_r_9pj\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9pj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9pj\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9pj\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9pj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9pj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Source mutation requestSource SQLite transactionPrimary rowsCommitted change journalOrdered transaction batchesConsistent snapshotTarget bootstrapTarget SQLite transactionTarget rowsTransaction receiptsDurable checkpointIndependent reconciliationInherited LSM storageInherited secondary indexInherited query engineInherited event storeDomain-event adapter

### **10.6 Implementation capability matrix**

| Capability                                         | Status                  |
| -------------------------------------------------- | ----------------------- |
| Persistent source identity                         | Implemented             |
| Atomic source mutation and change journal          | Implemented             |
| Committed transaction envelopes                    | Implemented             |
| Ordered transaction positions                      | Implemented             |
| Stable transaction identity                        | Implemented             |
| Stable change identity through transaction ordinal | Implemented by contract |
| Source-operation idempotency                       | Implemented             |
| Consistent source snapshot                         | Implemented             |
| Snapshot boundary tracking                         | Implemented             |
| Atomic target bootstrap                            | Implemented             |
| Durable target checkpoint                          | Implemented             |
| Atomic target transaction application              | Implemented             |
| Before-image validation                            | Implemented             |
| Exact duplicate detection                          | Implemented             |
| Conflicting duplicate rejection                    | Implemented             |
| Missing-position rejection                         | Implemented             |
| Delete propagation                                 | Implemented             |
| Restart persistence                                | Implemented             |
| Source-to-target reconciliation                    | Implemented             |
| Inherited event-store adapter                      | Implemented             |
| Inherited LSM/index integration                    | Implemented             |
| Inherited query integration                        | Implemented             |
| Native transaction-log mining                      | Not implemented         |
| Distributed source failover                        | Not implemented         |
| Incremental chunked snapshots                      | Theory only             |
| Schema-history evolution                           | Theory only             |
| Shadow-target cutover                              | Theory only             |
| Replicated durability                              | Not implemented         |

### **10.7 Actual transaction envelope**

```python
from dataclasses import dataclass

@dataclass(frozen=True)
class Batch:
    history: str
    pos: int
    operation: str
    changes: tuple

    @property
    def fingerprint(self):
        return digest([
            self.history,
            self.pos,
            self.operation,
            self.changes
        ])
```

Each change is represented as:

```python
(key, before, after)
```

For example:

```python
Batch(
    history="source-history-uuid",
    pos=17,
    operation="transfer-001",
    changes=(
        ("A", 10000, 7500),
        ("B", 5000, 7500)
    )
)
```

The stable change identity is conceptually:

\\[ ChangeId=(History,TransactionPosition,Ordinal) \\]

The implementation does not separately persist a UUID for each individual row change.

### **10.8 Actual snapshot representation**

```python
@dataclass(frozen=True)
class Snapshot:
    history: str
    pos: int
    rows: tuple
```

Example:

```python
Snapshot(
    history="source-history-uuid",
    pos=17,
    rows=(
        ("A", 7500),
        ("B", 7500)
    )
)
```

A snapshot is trusted input in the educational implementation. It is not cryptographically authenticated or independently bound to a source manifest.

### **10.9 Actual transaction helper**

```python
@contextmanager
def tx(path):
    c = sqlite3.connect(
        path,
        isolation_level=None,
        timeout=10
    )

    try:
        c.execute("PRAGMA synchronous=FULL")
        c.execute("BEGIN IMMEDIATE")

        yield c

        c.commit()

    except BaseException:
        c.rollback()
        raise

    finally:
        c.close()
```

`BEGIN IMMEDIATE` serializes writers to the same SQLite database.

The implementation also uses this helper for reads and snapshots, meaning those operations acquire a writer reservation unnecessarily. This simplifies consistency but limits concurrency.

### **10.10 Actual source schema**

The source contains three tables.

```sql
CREATE TABLE identity
(
    id INTEGER PRIMARY KEY CHECK(id = 1),
    history TEXT NOT NULL
);
```

```sql
CREATE TABLE rows
(
    k TEXT PRIMARY KEY,
    v INTEGER NOT NULL
);
```

```sql
CREATE TABLE journal
(
    pos INTEGER PRIMARY KEY,
    op TEXT UNIQUE NOT NULL,
    request TEXT NOT NULL,
    changes TEXT NOT NULL
);
```

| Table      | Responsibility                       |
| ---------- | ------------------------------------ |
| `identity` | Persistent source-history UUID       |
| `rows`     | Authoritative integer-valued records |
| `journal`  | Committed transaction envelopes      |

`None` represents absence or deletion in the Python interface. The implementation does not support SQL NULL as an ordinary stored value.

### **10.11 Source-history initialization**

```python
c.execute(
    "INSERT OR IGNORE INTO identity VALUES(1,?)",
    (uuid.uuid4().hex,)
)

self.history = c.execute(
    "SELECT history FROM identity"
).fetchone()[0]
```

Reopening the same database preserves its history UUID.

Creating a new source database generates a new UUID.

Copying an existing database file also copies its UUID. Consequently, this mechanism does not detect divergent clones or automatically establish a new history after restoration.

### **10.12 Source-operation identity**

The source calculates a canonical request fingerprint.

```python
updates = tuple(tuple(x) for x in updates)

request = digest(updates)
```

For a repeated operation ID:

```python
old = c.execute(
    """
    SELECT pos, request
    FROM journal
    WHERE op=?
    """,
    (operation,)
).fetchone()

if old:
    if old[1] != request:
        raise ValueError("operation reuse")

    return old[0]
```

The original committed position is returned when the request is identical.

Reusing the same operation identity with different updates is rejected.

### **10.13 Actual atomic source mutation**

The core source implementation is:

```python
changes = []

for k, v in updates:
    row = c.execute(
        "SELECT v FROM rows WHERE k=?",
        (k,)
    ).fetchone()

    before = row[0] if row else None

    if v is None:
        c.execute(
            "DELETE FROM rows WHERE k=?",
            (k,)
        )
    else:
        c.execute(
            "INSERT OR REPLACE INTO rows VALUES(?,?)",
            (k, v)
        )

    changes.append((k, before, v))

p = c.execute(
    """
    INSERT INTO journal(op, request, changes)
    VALUES(?,?,?)
    """,
    (
        operation,
        request,
        canonical(changes)
    )
).lastrowid

if fail:
    raise RuntimeError("source rollback")

return p
```

This runs inside the source transaction helper.

Both the primary mutations and journal envelope commit together.

If the injected exception occurs, both roll back.

### **10.14 Source transaction state machine**

\#chatgpt-mermaid-\_r_9s5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9s5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9s5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9s5\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9s5\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9s5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9s5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9s5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9s5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9s5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9s5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9s5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9s5\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9s5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9s5\_ p{margin:0;}#chatgpt-mermaid-\_r_9s5\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9s5\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9s5\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9s5\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9s5\_ .label text,#chatgpt-mermaid-\_r_9s5\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9s5\_ .node rect,#chatgpt-mermaid-\_r_9s5\_ .node circle,#chatgpt-mermaid-\_r_9s5\_ .node ellipse,#chatgpt-mermaid-\_r_9s5\_ .node polygon,#chatgpt-mermaid-\_r_9s5\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9s5\_ .rough-node .label text,#chatgpt-mermaid-\_r_9s5\_ .node .label text,#chatgpt-mermaid-\_r_9s5\_ .image-shape .label,#chatgpt-mermaid-\_r_9s5\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9s5\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9s5\_ .rough-node .label,#chatgpt-mermaid-\_r_9s5\_ .node .label,#chatgpt-mermaid-\_r_9s5\_ .image-shape .label,#chatgpt-mermaid-\_r_9s5\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9s5\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9s5\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9s5\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9s5\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9s5\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9s5\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9s5\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9s5\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9s5\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_9s5\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9s5\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9s5\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9s5\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9s5\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9s5\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9s5\_ .icon-shape,#chatgpt-mermaid-\_r_9s5\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9s5\_ .icon-shape p,#chatgpt-mermaid-\_r_9s5\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_9s5\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9s5\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9s5\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9s5\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9s5\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9s5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9s5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9s5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9s5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9s5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9s5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9s5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9s5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9s5\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9s5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9s5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9s5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9s5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9s5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9s5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9s5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9s5\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9s5\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9s5\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9s5\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9s5\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9s5\_ .node rect,#chatgpt-mermaid-\_r_9s5\_ .node circle,#chatgpt-mermaid-\_r_9s5\_ .node ellipse,#chatgpt-mermaid-\_r_9s5\_ .node polygon,#chatgpt-mermaid-\_r_9s5\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9s5\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9s5\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9s5\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9s5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9s5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Mutation requestValidate identifiers andvaluesBegin source transactionExisting operation IDReturn original positionRejectRead before imagesApply source mutationsAppend transaction envelopeFailureRollback rows and journalCommitReturn committed positionIdentical requestConflicting requestNew operationYesNo

### **10.15 Commit-order guarantee and its scope**

The implementation uses one journal row per committed source transaction.

SQLite serializes source write transactions, and the application never deletes journal rows.

Under these assumptions, journal positions form a contiguous committed sequence.

This is not a general property of SQL identity columns, sequences or arbitrary concurrent database writers.

Direct SQL writes to the source rows can bypass the journal completely. Production systems would require restricted access or a database-level capture mechanism.

### **10.16 Actual consistent snapshot extraction**

```python
def snapshot(self):
    with tx(self.path) as c:
        p = c.execute(
            "SELECT COALESCE(MAX(pos),0) FROM journal"
        ).fetchone()[0]

        return Snapshot(
            self.history,
            p,
            tuple(c.execute(
                "SELECT k,v FROM rows ORDER BY k"
            ))
        )
```

The snapshot position and source rows are read inside one SQLite transaction.

A concurrent source writer cannot commit between the boundary query and the row query while this transaction holds its writer reservation.

The complete snapshot is materialized in memory.

### **10.17 Actual ordered change extraction**

```python
def read(self, after, limit=100):
    if (
        type(after) is not int
        or after < 0
        or type(limit) is not int
        or limit <= 0
    ):
        raise ValueError("cursor")

    with tx(self.path) as c:
        head = c.execute(
            "SELECT COALESCE(MAX(pos),0) FROM journal"
        ).fetchone()[0]

        if after > head:
            raise ValueError("future cursor")

        return [
            Batch(
                self.history,
                p,
                o,
                tuple(
                    tuple(x)
                    for x in json.loads(ch)
                )
            )
            for p, o, ch in c.execute(
                """
                SELECT pos,op,changes
                FROM journal
                WHERE pos>?
                ORDER BY pos
                LIMIT ?
                """,
                (after, limit)
            )
        ]
```

The limit counts complete transactions, not individual row changes.

One large transaction can therefore exceed the intended memory budget even when `limit=1`.

### **10.18 Actual target schema**

```sql
CREATE TABLE cursor
(
    id INTEGER PRIMARY KEY CHECK(id = 1),
    history TEXT NOT NULL,
    base INTEGER NOT NULL,
    pos INTEGER NOT NULL
);
```

```sql
CREATE TABLE rows
(
    k TEXT PRIMARY KEY,
    v INTEGER NOT NULL
);
```

```sql
CREATE TABLE receipts
(
    pos INTEGER PRIMARY KEY,
    op TEXT UNIQUE NOT NULL,
    fingerprint TEXT NOT NULL
);
```

| Field                  | Responsibility                            |
| ---------------------- | ----------------------------------------- |
| `history`              | Source history bound to the target        |
| `base`                 | Initial snapshot boundary                 |
| `pos`                  | Latest applied transaction                |
| `receipts.pos`         | Applied transaction position              |
| `receipts.op`          | Applied operation identity                |
| `receipts.fingerprint` | Payload evidence for duplicate validation |

### **10.19 Actual atomic bootstrap**

```python
with tx(self.path) as c:
    if c.execute(
        "SELECT 1 FROM cursor"
    ).fetchone():
        raise ValueError("already initialized")

    c.executemany(
        "INSERT INTO rows VALUES(?,?)",
        s.rows
    )

    c.execute(
        "INSERT INTO cursor VALUES(1,?,?,?)",
        (
            s.history,
            s.pos,
            s.pos
        )
    )
```

The target rows and initial checkpoint commit together.

The target rejects repeated initialization.

This is a one-time bootstrap API, not a production rebootstrap or migration cutover mechanism.

### **10.20 Actual target validation and application**

The target first verifies history and position.

```python
r = c.execute(
    "SELECT history,base,pos FROM cursor"
).fetchone()

if not r or r[0] != b.history:
    raise ValueError("history mismatch")

_, base, p = r

if b.pos <= p:
    old = c.execute(
        """
        SELECT fingerprint
        FROM receipts
        WHERE pos=?
        """,
        (b.pos,)
    ).fetchone()

    if old and old[0] == b.fingerprint:
        return False

    raise ValueError(
        "unverifiable or conflicting duplicate"
    )

if b.pos != p + 1:
    raise ValueError("position gap")
```

An exact duplicate applied after bootstrap returns `False`, indicating that no new mutation was required.

A transaction at or before the original snapshot boundary has no individual receipt. Such a duplicate is rejected as unverifiable rather than silently accepted.

### **10.21 Actual before-image checks**

```python
for k, a, v in b.changes:
    old = c.execute(
        "SELECT v FROM rows WHERE k=?",
        (k,)
    ).fetchone()

    if (old[0] if old else None) != a:
        raise ValueError("before image mismatch")

    if v is None:
        c.execute(
            "DELETE FROM rows WHERE k=?",
            (k,)
        )
    else:
        c.execute(
            "INSERT OR REPLACE INTO rows VALUES(?,?)",
            (k, v)
        )
```

Changes are applied in the original transaction order.

Multiple mutations to the same key within one batch can therefore use the preceding mutation's result as their before image.

### **10.22 Actual atomic receipt and checkpoint**

```python
c.execute(
    "INSERT INTO receipts VALUES(?,?,?)",
    (
        b.pos,
        b.operation,
        b.fingerprint
    )
)

if fail:
    raise RuntimeError("target rollback")

c.execute(
    "UPDATE cursor SET pos=?",
    (b.pos,)
)

return True
```

The target rows, receipt and checkpoint all share the same transaction.

An exception after the receipt insertion still rolls back every target mutation.

### **10.23 Target application state machine**

\#chatgpt-mermaid-\_r_9tp\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9tp\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9tp\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9tp\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9tp\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9tp\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9tp\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9tp\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9tp\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9tp\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9tp\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9tp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9tp\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9tp\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9tp\_ p{margin:0;}#chatgpt-mermaid-\_r_9tp\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9tp\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9tp\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9tp\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9tp\_ .label text,#chatgpt-mermaid-\_r_9tp\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9tp\_ .node rect,#chatgpt-mermaid-\_r_9tp\_ .node circle,#chatgpt-mermaid-\_r_9tp\_ .node ellipse,#chatgpt-mermaid-\_r_9tp\_ .node polygon,#chatgpt-mermaid-\_r_9tp\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9tp\_ .rough-node .label text,#chatgpt-mermaid-\_r_9tp\_ .node .label text,#chatgpt-mermaid-\_r_9tp\_ .image-shape .label,#chatgpt-mermaid-\_r_9tp\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9tp\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9tp\_ .rough-node .label,#chatgpt-mermaid-\_r_9tp\_ .node .label,#chatgpt-mermaid-\_r_9tp\_ .image-shape .label,#chatgpt-mermaid-\_r_9tp\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9tp\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9tp\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9tp\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9tp\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9tp\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9tp\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9tp\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9tp\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9tp\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_9tp\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9tp\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9tp\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9tp\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9tp\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9tp\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9tp\_ .icon-shape,#chatgpt-mermaid-\_r_9tp\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9tp\_ .icon-shape p,#chatgpt-mermaid-\_r_9tp\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_9tp\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9tp\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9tp\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9tp\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9tp\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9tp\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9tp\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9tp\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9tp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9tp\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9tp\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9tp\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9tp\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9tp\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9tp\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9tp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9tp\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9tp\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9tp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9tp\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9tp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9tp\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9tp\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9tp\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9tp\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9tp\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9tp\_ .node rect,#chatgpt-mermaid-\_r_9tp\_ .node circle,#chatgpt-mermaid-\_r_9tp\_ .node ellipse,#chatgpt-mermaid-\_r_9tp\_ .node polygon,#chatgpt-mermaid-\_r_9tp\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9tp\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9tp\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9tp\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9tp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9tp\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Receive transaction batchValidate historyPositionCompare receipt fingerprintIdempotent no-opRejectValidate before imagesApply complete batchPersist receiptAdvance checkpointCommit atomicallyAlready processedIdenticalConflicting or unknownFuture with gapNext expected

### **10.24 Formal correctness argument under the model**

Let:

- \\(S_p\\) be source state after transaction \\(p\\).
- \\(T_p\\) be target state after applying transaction \\(p\\).
- \\(B_p\\) be the authoritative change batch at position \\(p\\).

The bootstrap establishes:

\\[ T_H=S_H \\]

Assume:

\\[ T_p=S_p \\]

The source transitions according to:

\\[ S\_{p+1}=Apply(S_p,B\_{p+1}) \\]

The target accepts only the next compatible batch and applies the same mutations:

\\[ T\_{p+1}=Apply(T_p,B\_{p+1}) \\]

Therefore, by substitution:

\\[ T\_{p+1}=S\_{p+1} \\]

By induction, the target remains equivalent to the source at each successfully applied boundary, provided the initial snapshot is correct, batches are authentic and complete, source history remains append-only, and no unauthorized target mutations occur.

This is a conditional correctness argument for the implemented model, not a formal verification of arbitrary distributed CDC systems.

### **10.25 Actual reconciliation**

```python
def reconcile(self, source):
    s = source.snapshot()

    cursor, actual = self.state()

    if cursor != (s.history, s.pos):
        raise ValueError("different boundaries")

    expected = dict(s.rows)

    return {
        k: (
            expected.get(k),
            actual.get(k)
        )
        for k in expected.keys() | actual.keys()
        if expected.get(k) != actual.get(k)
    }
```

The validator independently reads source rows and target rows.

It requires both states to correspond to the same history and position.

Example:

```python
{
    "ACCOUNT-A": (7500, 7000)
}
```

This means the source contains 7,500 while the target contains 7,000.

The source and target snapshots are not obtained through one distributed transaction. Boundary equality and stable append-only history are required assumptions.

Latest-state equality also cannot prove that every intermediate historical change was correctly processed.

### **10.26 Actual inherited event-store adapter**

The new module imports the actual v0.10 event store's reducer and committed event history.

```python
def import_events(store, source):
    from event_store import evolve

    with store.tx() as c:
        rows = c.execute(
            """
            SELECT pos,stream,kind,amount,command
            FROM events
            ORDER BY pos
            """
        ).fetchall()

    from itertools import groupby

    balances = {}

    for command, group in groupby(
        rows,
        key=lambda r: r[4]
    ):
        updates = []

        for _, s, k, a, _ in group:
            balances[s] = evolve(
                balances.get(s, 0),
                k,
                a
            )

            updates.append(
                (s, balances[s])
            )

        source.mutate(
            "event:" + command,
            updates
        )
```

This adapter preserves contiguous event-store command batches when converting them into source row mutations.

For example:

```plaintext
Domain command C1
    Deposit 100
    Withdraw 30
```

Becomes:

```plaintext
CDC transaction event:C1
    Account A: absent → 100
    Account A: 100 → 70
```

The target applies both changes atomically.

The adapter rereads and reconstructs the complete event history on every invocation. Source-operation idempotency prevents already imported command batches from being applied again.

Important limitations:

- It has no independent durable adapter checkpoint.
- It assumes one stable event-store history.
- It does not persistently bind that event store's identity to the CDC source.
- It requires a dedicated CDC source and exclusive adapter ownership.
- Event-store persistence and CDC-source import are separate transactions.

This is an event-store subscription adapter, not transaction-log CDC.

### **10.27 Actual inherited LSM and index integration**

```python
def export_index(self, index):
    _, desired = self.state()

    actual = {
        r["key"]: r["value"]
        for rows in
            index.primary.table().parts.values()
        for r in rows
    }

    for k in actual.keys() - desired.keys():
        index.delete(k)

    for k, v in desired.items():
        index.put(k, v)

    return index.rebuild()
```

This exports the target's current absolute values to the actual inherited persistent LSM and secondary-index implementation.

Deleted source records are removed from the external primary and index.

The export is not atomic with the CDC target checkpoint. A crash during export can leave the external store partially updated.

Repeating export under stable state and exclusive ownership can repair that state.

### **10.28 Actual query-engine integration**

```python
def table(self, mapping):
    return Table(
        mapping,
        ("key", "value"),
        "key",
        [
            {"key": k, "value": v}
            for k, v in self.state()[1].items()
        ]
    )
```

The inherited distributed query engine receives a materialized representation of the CDC target.

This is actual interface integration with the inherited educational query engine, not network-distributed SQL execution.

## **11. Source-code investigation and C# implementation patterns**

### **11.1 Upstream investigation map**

| Technology    | Investigation area                                          |
| ------------- | ----------------------------------------------------------- |
| PostgreSQL    | WAL decoding, transaction reordering, slots                 |
| MySQL         | Binary-log generation, group commit, row events             |
| Debezium      | Snapshot coordination, source offsets, transaction metadata |
| Kafka Connect | Source tasks, offset persistence, worker recovery           |
| Kafka         | Partition logs, producer transactions, consumer groups      |
| SQLite        | Pager, journaling, B-tree transactions                      |

Representative PostgreSQL source paths:

```plaintext
src/backend/replication/logical/
├── decode.c
├── logical.c
├── reorderbuffer.c
└── logicalfuncs.c

src/backend/replication/
├── slot.c
└── walsender.c
```

Representative MySQL investigation paths:

```plaintext
sql/
├── binlog.cc
├── log_event.cc
└── rpl_gtid*

storage/innobase/
├── trx/
└── log/
```

Representative Debezium modules:

```plaintext
debezium-core/
debezium-connector-postgres/
debezium-connector-mysql/
debezium-connector-sqlserver/
```

These are investigation entry points. External upstream repositories were not downloaded, compiled or traced during this lesson, and exact paths should be checked against the selected release.

### **11.2 CDC decoder call-flow investigation**

The conceptual source-side flow is:

```plaintext
Read log record
    → Identify transaction
    → Resolve relation metadata
    → Decode row values
    → Buffer or stream transaction changes
    → Observe commit or abort
    → Construct committed change records
    → Publish records
    → Persist recoverable source offset
```

Investigate where each implementation handles large transactions, schema changes, aborts, spill storage and connector restart.

### **11.3 C# transaction envelope**

```csharp
public sealed record RowChange(
    string Key,
    long? Before,
    long? After
);

public sealed record ChangeBatch(
    string HistoryId,
    long Position,
    string OperationId,
    IReadOnlyList<RowChange> Changes
);

public sealed record CdcCheckpoint(
    string HistoryId,
    long Position
);
```

These contracts mirror the educational BankDDS model.

A production implementation should include schema identity, transaction metadata, serialization rules and appropriately scoped source identities.

### **11.4 CDC source abstraction**

```csharp
public interface ICdcSource
{
    IAsyncEnumerable<ChangeBatch> ReadAsync(
        CdcCheckpoint checkpoint,
        CancellationToken cancellationToken);
}
```

The source contract should define:

- Whether positions are contiguous or opaque.
- Whether batches contain complete committed transactions.
- How source-history changes are communicated.
- Whether duplicates are possible.
- How retention gaps are detected.

### **11.5 Target abstraction**

```csharp
public interface ICdcTarget
{
    Task<CdcCheckpoint> GetCheckpointAsync(
        CancellationToken cancellationToken);

    Task<bool> ApplyAsync(
        ChangeBatch batch,
        CancellationToken cancellationToken);
}
```

`ApplyAsync` must return only after the target transaction has successfully committed or an already committed identical transaction has been identified.

### **11.6 Background CDC consumer**

```csharp
public sealed class CdcWorker(
    ICdcSource source,
    ICdcTarget target,
    ILogger<CdcWorker> logger
) : BackgroundService
{
    protected override async Task ExecuteAsync(
        CancellationToken stoppingToken)
    {
        while (!stoppingToken.IsCancellationRequested)
        {
            var checkpoint =
                await target.GetCheckpointAsync(
                    stoppingToken);

            await foreach (
                var batch in source.ReadAsync(
                    checkpoint,
                    stoppingToken))
            {
                await target.ApplyAsync(
                    batch,
                    stoppingToken);

                logger.LogDebug(
                    "Applied CDC position {Position}",
                    batch.Position);
            }

            await Task.Delay(
                TimeSpan.FromMilliseconds(250),
                stoppingToken);
        }
    }
}
```

This example assumes a source reader that can safely resume from the durable target checkpoint.

A broker-based implementation would also acknowledge broker progress only after the target effect becomes durable.

Production workers need classified retry behavior, fencing, backpressure, bounded transaction assembly and poison-record handling.

### **11.7 SQL Server target checkpoint schema**

```sql
CREATE TABLE dbo.CdcCheckpoint
(
    ConsumerName NVARCHAR(200) PRIMARY KEY,
    SourceHistory NVARCHAR(200) NOT NULL,
    Position BIGINT NOT NULL
);
```

```sql
CREATE TABLE dbo.CdcReceipt
(
    ConsumerName NVARCHAR(200) NOT NULL,
    SourceHistory NVARCHAR(200) NOT NULL,
    Position BIGINT NOT NULL,
    OperationId NVARCHAR(200) NOT NULL,
    PayloadHash BINARY(32) NOT NULL,

    PRIMARY KEY
    (
        ConsumerName,
        SourceHistory,
        Position
    ),

    UNIQUE
    (
        ConsumerName,
        SourceHistory,
        OperationId
    )
);
```

### **11.8 Locking the checkpoint**

```sql
BEGIN TRANSACTION;

SELECT
    SourceHistory,
    Position
FROM dbo.CdcCheckpoint
WITH (UPDLOCK, HOLDLOCK)
WHERE ConsumerName = @ConsumerName;
```

The target then validates the source history and expected position, applies all changes, inserts the receipt and advances the checkpoint before committing.

The checkpoint row must be initialized safely, and transaction error handling must ensure rollback.

### **11.9 EF Core transactional application**

```csharp
await using var transaction =
    await db.Database.BeginTransactionAsync(ct);

// Lock or otherwise concurrency-protect checkpoint.

var checkpoint =
    await LoadLockedCheckpointAsync(db, ct);

ValidateHistory(checkpoint, batch);

if (await IsIdenticalDuplicateAsync(
        db, batch, ct))
{
    await transaction.CommitAsync(ct);
    return false;
}

ValidateNextPosition(checkpoint, batch);

foreach (var change in batch.Changes)
{
    await ApplyValidatedChangeAsync(
        db,
        change,
        ct);
}

db.CdcReceipts.Add(CreateReceipt(batch));

checkpoint.Position = batch.Position;

await db.SaveChangesAsync(ct);

await transaction.CommitAsync(ct);

return true;
```

The helper methods are intentionally abstract. They must establish real database locking, duplicate detection and before-image semantics.

An EF Core transaction alone does not prevent two workers from reading the same checkpoint and concurrently applying conflicting changes.

The C# and native database examples in this lesson are instructional and were not compiled or executed.

## **12. CDC performance engineering and observability**

### **12.1 End-to-end latency decomposition**

\\[ L\_{CDC}= L\_{capture} +L\_{decode} +L\_{publish} +L\_{queue} +L\_{consume} +L\_{apply} \\]

Example:

### **Illustrative end-to-end CDC latency**

Source capture

120 ms

Decoding

30 ms

Publication

50 ms

Broker queue

400 ms

Consumer processing

100 ms

Target commit

80 ms

**Total latency**

# **780 ms**

Illustrative values; not measured from BankDDS.

The broker queue is the dominant component in this example. Optimizing target SQL alone would have limited impact on total latency.

### **12.2 Source pressure versus target pressure**

| Symptom                                | Likely investigation                                |
| -------------------------------------- | --------------------------------------------------- |
| Source log growth                      | Capture progress, long transactions, retained slots |
| Capture healthy but target stale       | Broker backlog or consumer throughput               |
| High connector CPU                     | Decoding, serialization, compression                |
| High connector memory                  | Large transactions, snapshot buffers                |
| High target CPU                        | Upsert cost, indexes, transformations               |
| High target I/O                        | Commit frequency, write amplification               |
| Low throughput with idle workers       | Partition skew or ordering constraints              |
| Repeated apply failures                | Schema, before-image or constraint mismatch         |
| Checkpoint advances but data incorrect | Atomicity or validation defect                      |

### **12.3 Actual BankDDS complexity**

Let \\(m\\) be changes in one transaction, \\(N\\) be source rows, \\(J\\) be journal transactions and \\(E\\) be event-store history length.

| Operation            | Approximate complexity                                       |
| -------------------- | ------------------------------------------------------------ |
| Source mutation      | \\(O(m)\\) row operations plus index costs                   |
| Request fingerprint  | Linear in request size                                       |
| Journal append       | Indexed insertion plus serialization                         |
| Snapshot             | \\(O(N)\\) materialization                                   |
| Journal read         | Indexed range scan plus batch decoding                       |
| Target apply         | \\(O(m)\\) row operations plus index costs                   |
| Duplicate validation | Indexed receipt lookup plus fingerprint calculation          |
| Reconciliation       | \\(O(N)\\) state comparison, assuming comparable target size |
| Event-store import   | \\(O(E)\\) history reconstruction per invocation             |
| External export      | Full-state materialization and index reconciliation          |

The source journal and target receipts grow without a retention or compaction policy.

The event-store adapter becomes increasingly expensive as history grows.

### **12.4 Proposed metrics**

```plaintext
cdc_source_head_position
cdc_capture_position
cdc_published_position
cdc_target_checkpoint
cdc_validated_position

cdc_source_changes_total
cdc_published_changes_total
cdc_applied_changes_total

cdc_source_log_retained_bytes
cdc_source_log_retention_remaining_seconds
cdc_target_backlog_transactions
cdc_target_lag_seconds

cdc_snapshot_rows_total
cdc_snapshot_duration_seconds
cdc_apply_duration_seconds

cdc_duplicate_transactions_total
cdc_conflicting_duplicates_total
cdc_position_gaps_total
cdc_before_image_mismatches_total
cdc_reconciliation_mismatches
cdc_source_history_mismatches_total
```

These are proposed instrumentation contracts. BankDDS v0.11 does not expose a Prometheus exporter.

### **12.5 Operational dashboard**

### **Banking CDC pipeline**

Synthetic telemetry

Source generation

# **32,000**

changes/s

Target application

# **27,000**

changes/s

Pending changes

# **18M**

Backlog growth

# **5,000/s**

Target freshness lag

# **9m 40s**

Reconciliation mismatches

# **0**

Source changes/sTarget changes/s

24K27K30K33K36K10:0010:0510:1010:1510:2010:25

Target capacity is below incoming workload. Backlog cannot converge until capacity increases or ingestion decreases.

### **12.6 Prometheus backlog growth**

```promql
sum(rate(cdc_source_changes_total[5m]))
-
sum(rate(cdc_applied_changes_total[5m]))
```

This calculation requires matching source and target event populations.

For example, filtered source events and unfiltered target counters cannot be compared directly.

### **12.7 Catch-up estimate**

```promql
cdc_target_backlog_changes
/
(
    rate(cdc_applied_changes_total[5m])
    -
    rate(cdc_source_changes_total[5m])
)
```

Only evaluate the estimate when target processing exceeds incoming changes.

Otherwise, report that the backlog is not converging.

### **12.8 Retention safety margin**

Let:

\\[ M=T\_{remaining}-T\_{requiredRecovery} \\]

A negative margin means the pipeline may lose its ability to resume before recovery finishes.

For example:

| Metric                      | Value   |
| --------------------------- | ------- |
| Estimated remaining history | 4 hours |
| Expected repair time        | 1 hour  |
| Expected catch-up time      | 4 hours |
| Conservative safety margin  | −1 hour |

The exact calculation depends on whether the connector can preserve required history while consuming it and how retention advances.

### **12.9 OpenTelemetry tracing**

```plaintext
cdc.capture
├── source.read_log
├── transaction.decode
├── schema.resolve
└── broker.publish

cdc.consume
├── transaction.assemble
├── checkpoint.load
├── receipt.validate
├── target.apply
├── checkpoint.persist
└── target.commit
```

Useful trace attributes include connector name, source type, transaction change count, batch size, outcome and retry classification.

Avoid exposing financial row payloads, account numbers and other sensitive values in ordinary logs or high-cardinality metric labels.

### **12.10 Performance optimization matrix**

| Bottleneck                  | Optimization                                        |
| --------------------------- | --------------------------------------------------- |
| Source log decoding         | Tune capture workload and decoder resources         |
| Network bandwidth           | Compression and appropriate image selection         |
| Large transactions          | Bounded spill storage and transaction assembly      |
| Target commit overhead      | Batch complete source transactions safely           |
| Target index maintenance    | Appropriate target index design                     |
| Snapshot extraction         | Key-range chunking and controlled parallelism       |
| Partition skew              | Repartitioning and workload-aware routing           |
| Consumer lag                | Increase safe parallel apply capacity               |
| Full-history adapter replay | Durable incremental adapter checkpoints             |
| Receipt growth              | Governed retention and deduplication horizon        |
| Full-state export           | Incremental versioned export                        |
| Reconciliation cost         | Partitioned checksums and targeted exact comparison |

## **13. Enterprise banking CDC architecture**

### **13.1 Core banking operational data store**

A bank may maintain an operational data store (ODS) that consolidates information from multiple transactional systems.

\#chatgpt-mermaid-\_r_a2u\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a2u\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a2u\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a2u\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a2u\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a2u\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a2u\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a2u\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a2u\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a2u\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a2u\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a2u\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a2u\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a2u\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a2u\_ p{margin:0;}#chatgpt-mermaid-\_r_a2u\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a2u\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a2u\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a2u\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a2u\_ .label text,#chatgpt-mermaid-\_r_a2u\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a2u\_ .node rect,#chatgpt-mermaid-\_r_a2u\_ .node circle,#chatgpt-mermaid-\_r_a2u\_ .node ellipse,#chatgpt-mermaid-\_r_a2u\_ .node polygon,#chatgpt-mermaid-\_r_a2u\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a2u\_ .rough-node .label text,#chatgpt-mermaid-\_r_a2u\_ .node .label text,#chatgpt-mermaid-\_r_a2u\_ .image-shape .label,#chatgpt-mermaid-\_r_a2u\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a2u\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a2u\_ .rough-node .label,#chatgpt-mermaid-\_r_a2u\_ .node .label,#chatgpt-mermaid-\_r_a2u\_ .image-shape .label,#chatgpt-mermaid-\_r_a2u\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a2u\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a2u\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a2u\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a2u\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_a2u\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_a2u\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a2u\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a2u\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a2u\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_a2u\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a2u\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a2u\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a2u\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a2u\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a2u\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a2u\_ .icon-shape,#chatgpt-mermaid-\_r_a2u\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a2u\_ .icon-shape p,#chatgpt-mermaid-\_r_a2u\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_a2u\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a2u\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a2u\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a2u\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a2u\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a2u\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a2u\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a2u\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a2u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a2u\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a2u\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a2u\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a2u\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a2u\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a2u\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a2u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a2u\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a2u\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a2u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a2u\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a2u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a2u\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a2u\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a2u\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a2u\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a2u\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_a2u\_ .node rect,#chatgpt-mermaid-\_r_a2u\_ .node circle,#chatgpt-mermaid-\_r_a2u\_ .node ellipse,#chatgpt-mermaid-\_r_a2u\_ .node polygon,#chatgpt-mermaid-\_r_a2u\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a2u\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a2u\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a2u\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a2u\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a2u\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Core banking SQL ServerCDC capturePayments PostgreSQLCustomer MySQLDurable change streamsTransaction-awareconsumersOperational data storeCustomer serviceOperations dashboardPayment investigationAnalytical data lakeRisk and regulatory reportingIndependent reconciliation

The ODS can support read-heavy workloads without forcing every query onto the core transactional databases.

However, an ODS is usually a derived system. It should not be treated as the authoritative financial posting system.

### **13.2 Transaction-preserving ledger replication**

Consider an internal transfer:

| Account | Before    | Change | After     |
| ------- | --------- | ------ | --------- |
| A       | SGD 1,000 | −250   | SGD 750   |
| B       | SGD 500   | +250   | SGD 750   |
| Total   | SGD 1,500 | 0      | SGD 1,500 |

The authoritative source transaction preserves:

\\[ \sum Balance\_{before}=\sum Balance\_{after} \\]

An incorrectly implemented CDC consumer can expose an intermediate target state:

| Account | Partially applied target |
| ------- | ------------------------ |
| A       | SGD 750                  |
| B       | SGD 500                  |
| Total   | SGD 1,250                |

The target appears to have lost SGD 250 even though the authoritative source transaction is correct.

Transaction-preserving application prevents that particular partial-visibility problem.

### **13.3 Financial correctness versus replication correctness**

These are separate guarantees.

| Guarantee                    | Question answered                                        |
| ---------------------------- | -------------------------------------------------------- |
| Source transaction atomicity | Did all source mutations commit together?                |
| CDC completeness             | Were all required changes captured?                      |
| CDC ordering                 | Were changes processed in the required order?            |
| Target transaction atomicity | Were related changes applied together?                   |
| Target reconciliation        | Does target state match the authoritative source?        |
| Accounting correctness       | Are the underlying financial postings valid?             |
| Settlement correctness       | Do internal postings match external settlement evidence? |

A CDC system can faithfully replicate an incorrect source transaction.

Consequently, source-to-target equality does not establish accounting correctness.

### **13.4 Banking CDC consistency classes**

| Workload                 | Required consistency contract                   |
| ------------------------ | ----------------------------------------------- |
| Account authorization    | Authoritative current state                     |
| Customer balance display | Defined freshness or authoritative fallback     |
| Payment investigation    | Bounded lag and lifecycle completeness          |
| Ledger replica           | Transaction preservation and reconciliation     |
| Fraud analytics          | Low latency, duplicate-safe processing          |
| Regulatory reporting     | Complete, validated reporting boundary          |
| Data warehouse           | Governed historical and current-state semantics |
| Search index             | Eventual convergence and repair                 |
| End-of-day processing    | Explicit cutoff and completeness evidence       |

Different workloads should not inherit one generic CDC freshness SLA.

### **13.5 Fraud analytics**

A fraud-detection pipeline may require rapid access to account activity.

\#chatgpt-mermaid-\_r_a35\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a35\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a35\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a35\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a35\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a35\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a35\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a35\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a35\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a35\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a35\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a35\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a35\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a35\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a35\_ p{margin:0;}#chatgpt-mermaid-\_r_a35\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a35\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a35\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a35\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a35\_ .label text,#chatgpt-mermaid-\_r_a35\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a35\_ .node rect,#chatgpt-mermaid-\_r_a35\_ .node circle,#chatgpt-mermaid-\_r_a35\_ .node ellipse,#chatgpt-mermaid-\_r_a35\_ .node polygon,#chatgpt-mermaid-\_r_a35\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a35\_ .rough-node .label text,#chatgpt-mermaid-\_r_a35\_ .node .label text,#chatgpt-mermaid-\_r_a35\_ .image-shape .label,#chatgpt-mermaid-\_r_a35\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a35\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a35\_ .rough-node .label,#chatgpt-mermaid-\_r_a35\_ .node .label,#chatgpt-mermaid-\_r_a35\_ .image-shape .label,#chatgpt-mermaid-\_r_a35\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a35\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a35\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a35\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a35\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_a35\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_a35\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a35\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a35\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a35\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_a35\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a35\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a35\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a35\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a35\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a35\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a35\_ .icon-shape,#chatgpt-mermaid-\_r_a35\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a35\_ .icon-shape p,#chatgpt-mermaid-\_r_a35\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_a35\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a35\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a35\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a35\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a35\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a35\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a35\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a35\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a35\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a35\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a35\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a35\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a35\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a35\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a35\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a35\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a35\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a35\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a35\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a35\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a35\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a35\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a35\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a35\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a35\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a35\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_a35\_ .node rect,#chatgpt-mermaid-\_r_a35\_ .node circle,#chatgpt-mermaid-\_r_a35\_ .node ellipse,#chatgpt-mermaid-\_r_a35\_ .node polygon,#chatgpt-mermaid-\_r_a35\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a35\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a35\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a35\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a35\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a35\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment transactionCDCStreaming featuresFraud detectionInvestigation or intervention

Potential correctness problems include duplicate transactions inflating transaction counts, delayed events affecting time windows and out-of-order events corrupting velocity calculations.

Feature computation should distinguish event time, source commit time and processing time.

Where fraud decisions are required before payment authorization, asynchronous CDC alone is not sufficient. A synchronous authoritative decision path may also be necessary.

### **13.6 Regulatory reporting**

A report should be associated with an explicit data boundary.

For example:

```plaintext
Reporting period: December 2026
Source history: CORE-HISTORY-17
Required source boundary: P10000000
Target applied boundary: P10000000
Reconciliation: Passed
Schema version: 12
Report generation: R202612-001
```

A report generated merely because the clock reached midnight may omit transactions that have not yet arrived.

Regulatory reporting requires both business-time semantics and evidence of source completeness.

### **13.7 Financial reconciliation sets**

Define:

\\[ A=\text{acknowledged payment identities} \\]

\\[ J=\text{authoritative journal identities} \\]

\\[ C=\text{captured journal identities} \\]

\\[ T=\text{target-applied journal identities} \\]

\\[ S=\text{external settlement identities} \\]

Important differences include:

| Difference | Potential interpretation                                |
| ---------- | ------------------------------------------------------- |
| \\(A-J\\)  | Acknowledged payments lacking required posting evidence |
| \\(J-C\\)  | Authoritative postings not yet captured or missing      |
| \\(C-T\\)  | Captured postings not yet applied                       |
| \\(S-J\\)  | Settled payments lacking matching internal posting      |
| \\(T-J\\)  | Unexpected target postings                              |

These sets must be evaluated at compatible business and processing boundaries.

Payload evidence must also be compared. Matching transaction identities alone cannot detect incorrect amounts, currencies or accounts.

### **13.8 Zero-downtime database migration**

CDC is an important component of the migration architecture from Lesson 43.

\#chatgpt-mermaid-\_r_a6o\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a6o\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a6o\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a6o\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a6o\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6o\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a6o\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a6o\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a6o\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a6o\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a6o\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a6o\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6o\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6o\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a6o\_ p{margin:0;}#chatgpt-mermaid-\_r_a6o\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6o\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6o\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6o\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a6o\_ .label text,#chatgpt-mermaid-\_r_a6o\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6o\_ .node rect,#chatgpt-mermaid-\_r_a6o\_ .node circle,#chatgpt-mermaid-\_r_a6o\_ .node ellipse,#chatgpt-mermaid-\_r_a6o\_ .node polygon,#chatgpt-mermaid-\_r_a6o\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a6o\_ .rough-node .label text,#chatgpt-mermaid-\_r_a6o\_ .node .label text,#chatgpt-mermaid-\_r_a6o\_ .image-shape .label,#chatgpt-mermaid-\_r_a6o\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a6o\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a6o\_ .rough-node .label,#chatgpt-mermaid-\_r_a6o\_ .node .label,#chatgpt-mermaid-\_r_a6o\_ .image-shape .label,#chatgpt-mermaid-\_r_a6o\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a6o\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a6o\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6o\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6o\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_a6o\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_a6o\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a6o\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6o\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6o\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_a6o\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a6o\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6o\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6o\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a6o\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6o\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a6o\_ .icon-shape,#chatgpt-mermaid-\_r_a6o\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a6o\_ .icon-shape p,#chatgpt-mermaid-\_r_a6o\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_a6o\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a6o\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6o\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a6o\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a6o\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a6o\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a6o\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a6o\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a6o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6o\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a6o\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a6o\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a6o\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6o\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a6o\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a6o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6o\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a6o\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a6o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6o\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a6o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6o\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a6o\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a6o\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a6o\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a6o\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_a6o\_ .node rect,#chatgpt-mermaid-\_r_a6o\_ .node circle,#chatgpt-mermaid-\_r_a6o\_ .node ellipse,#chatgpt-mermaid-\_r_a6o\_ .node polygon,#chatgpt-mermaid-\_r_a6o\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a6o\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a6o\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a6o\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a6o\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6o\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Source production databaseConsistent initial snapshotTarget databaseContinuous CDCShadow validationFence source writesCapture final boundaryApply through final boundaryFinancial reconciliationValidation passedSwitch authoritative routingRemain fenced or controlledrecoveryYesNo

A migration cutover requires more than zero reported replication lag.

It also requires source-write fencing, compatible schema, final-boundary validation, financial reconciliation and a controlled rollback or roll-forward strategy.

### **13.9 End-of-day processing scenario**

Assume:

| Parameter                     | Value      |
| ----------------------------- | ---------- |
| Normal change generation      | 25,000/s   |
| Additional end-of-day changes | 40,000/s   |
| Target application capacity   | 45,000/s   |
| End-of-day burst duration     | 30 minutes |

Backlog growth:

\\[ (25000+40000-45000)\times1800 =36000000 \\]

The burst produces 36 million pending changes.

After the burst:

\\[ T\_{catchup}= \frac{36000000}{45000-25000} =1800s \\]

The target requires another 30 minutes to converge.

A reporting process scheduled immediately after the end-of-day batch completes may therefore read incomplete target data.

### **13.10 Banking security and governance**

CDC pipelines can replicate highly sensitive information into additional systems, increasing the number of locations where it must be protected.

| Control area         | Engineering requirement                            |
| -------------------- | -------------------------------------------------- |
| Source access        | Least-privilege capture identity                   |
| Transport            | Authenticated encrypted connections                |
| Payload minimization | Capture only necessary data                        |
| Secrets              | Managed credentials and rotation                   |
| Target authorization | Role-based access control                          |
| Retention            | Governed source and downstream history             |
| Audit                | Connector configuration and offset-change evidence |
| Recovery             | Controlled failover and rebootstrap approval       |
| Data lineage         | Source-to-target traceability                      |
| Financial controls   | Independent reconciliation                         |

Applicable banking and privacy requirements must be evaluated for the actual jurisdiction and deployment.

## **14. Practical laboratories and regression testing**

### **14.1 Laboratory environment**

Download BankDDS v0.11, then run:

```bash
unzip bankdds_v11.zip -d bankdds_v11
cd bankdds_v11

python3 -m unittest -v
```

Requirements:

- Python 3.10 or later.
- Python standard library, including SQLite.
- A compatible POSIX filesystem for inherited storage modules.
- Dedicated laboratory database files.

The package does not require an external database server.

### **14.2 Lab A — Initialize a CDC source and target**

```python
from cdc import Source, Target

source = Source("source.db")
target = Target("target.db")

snapshot = source.snapshot()

target.bootstrap(snapshot)

assert target.state()[1] == {}
```

Use fresh database files for this sequence of examples.

The target is initialized at source position zero.

### **14.3 Lab B — Commit a multi-row transaction**

```python
position = source.mutate(
    "initialize-accounts",
    [
        ("A", 10000),
        ("B", 5000)
    ]
)

assert position == 1
```

Extract the committed transaction:

```python
batches = source.read(after=0)

assert len(batches) == 1

assert batches[0].changes == (
    ("A", None, 10000),
    ("B", None, 5000)
)
```

Two row changes are represented by one committed transaction envelope.

### **14.4 Lab C — Apply a complete transaction**

```python
assert target.apply(batches[0]) is True

assert target.state()[1] == {
    "A": 10000,
    "B": 5000
}

assert target.reconcile(source) == {}
```

The target checkpoint advances to position 1.

### **14.5 Lab D — Model a financial transfer**

```python
source.mutate(
    "transfer-001",
    [
        ("A", 7500),
        ("B", 7500)
    ]
)

batch = source.read(after=1)[0]

assert batch.changes == (
    ("A", 10000, 7500),
    ("B", 5000, 7500)
)

target.apply(batch)

assert sum(target.state()[1].values()) == 15000
```

The two target changes are committed atomically.

The generic CDC source itself does not enforce transfer balance conservation. The example supplies valid absolute balances.

### **14.6 Lab E — Duplicate delivery**

```python
assert target.apply(batch) is False

assert target.state()[1] == {
    "A": 7500,
    "B": 7500
}
```

The previously committed receipt identifies the identical transaction.

No additional target mutation occurs.

### **14.7 Lab F — Conflicting duplicate**

```python
from dataclasses import replace

conflicting = replace(
    batch,
    changes=(
        ("A", 10000, 7000),
        ("B", 5000, 8000)
    )
)

try:
    target.apply(conflicting)
except ValueError as error:
    print(error)
```

Expected:

```plaintext
unverifiable or conflicting duplicate
```

The altered transaction still preserves the total balance, but its payload differs from the authoritative previously applied transaction.

This demonstrates why aggregate balance equality alone is insufficient.

### **14.8 Lab G — Source rollback**

```python
try:
    source.mutate(
        "aborted-operation",
        [
            ("A", 100),
            ("B", 200)
        ],
        fail=True
    )
except RuntimeError:
    pass

assert dict(source.snapshot().rows) == {
    "A": 7500,
    "B": 7500
}

assert source.read(after=2) == []
```

The source rows and change journal roll back together.

### **14.9 Lab H — Interrupted target application**

```python
source.mutate(
    "adjustment-001",
    [
        ("A", 8000)
    ]
)

batch = source.read(after=2)[0]

try:
    target.apply(batch, fail=True)
except RuntimeError:
    pass

assert target.state()[0][1] == 2

assert target.state()[1]["A"] == 7500
```

Retry:

```python
assert target.apply(batch) is True

assert target.state()[0][1] == 3

assert target.state()[1]["A"] == 8000
```

The injected exception rolls back the target mutation, receipt and checkpoint.

### **14.10 Lab I — Delete propagation**

```python
source.mutate(
    "remove-B",
    [
        ("B", None)
    ]
)

batch = source.read(after=3)[0]

assert batch.changes == (
    ("B", 7500, None),
)

target.apply(batch)

assert target.state()[1] == {
    "A": 8000
}
```

The target removes the deleted record.

Deleting an account is used here only to demonstrate CDC semantics; actual banking account closure requires a governed domain and accounting process.

### **14.11 Lab J — Persistent restart recovery**

```python
reopened_source = Source("source.db")
reopened_target = Target("target.db")

assert reopened_target.state()[0][1] == 4

assert reopened_target.reconcile(
    reopened_source
) == {}
```

The source history, target state, transaction receipts and checkpoint survive database reopening.

This is a persistence test, not an actual process-termination or power-loss test.

### **14.12 Lab K — Snapshot plus streaming**

Use a separate source and target:

```python
source2 = Source("snapshot-source.db")

source2.mutate(
    "initial",
    [
        ("A", 100)
    ]
)

snapshot = source2.snapshot()

source2.mutate(
    "later-update",
    [
        ("A", 150)
    ]
)

target2 = Target("snapshot-target.db")
target2.bootstrap(snapshot)

assert target2.state()[1] == {
    "A": 100
}

for batch in source2.read(snapshot.pos):
    target2.apply(batch)

assert target2.state()[1] == {
    "A": 150
}

assert target2.reconcile(source2) == {}
```

This models source changes occurring after snapshot extraction but before target bootstrap.

The actual regression suite does not exercise concurrent threads mutating the source during snapshot extraction.

### **14.13 Lab L — Missing transaction detection**

```python
source3 = Source("gap-source.db")
target3 = Target("gap-target.db")

target3.bootstrap(source3.snapshot())

source3.mutate("one", [("A", 100)])
source3.mutate("two", [("A", 200)])

second_batch = source3.read(after=1)[0]

try:
    target3.apply(second_batch)
except ValueError as error:
    print(error)
```

Expected:

```plaintext
position gap
```

The target refuses to advance past an unprocessed predecessor.

### **14.14 Lab M — Independent reconciliation**

```python
from cdc import tx

with tx("target.db") as connection:
    connection.execute(
        """
        UPDATE rows
        SET v = 7999
        WHERE k = 'A'
        """
    )

assert target.reconcile(source) == {
    "A": (8000, 7999)
}
```

The target checkpoint remains unchanged, but the independent state comparison detects corruption.

This is a controlled laboratory mutation. Production database permissions should prevent unauthorized direct writes to derived targets.

### **14.15 Lab N — Inherited event-store integration**

```python
from event_store import EventStore
from cdc import Source, Target, import_events

events = EventStore("domain-events.db")

events.append(
    "ACCOUNT-A",
    0,
    "command-001",
    [
        ("event-001", "deposit", 10000),
        ("event-002", "withdraw", 2500)
    ]
)

cdc_source = Source("event-cdc.db")

import_events(events, cdc_source)
import_events(events, cdc_source)

assert len(cdc_source.read(0)) == 1
```

Initialize and apply:

```python
from cdc import Snapshot

cdc_target = Target("event-target.db")

cdc_target.bootstrap(
    Snapshot(
        cdc_source.history,
        0,
        ()
    )
)

for batch in cdc_source.read(0):
    cdc_target.apply(batch)

assert cdc_target.state()[1] == {
    "ACCOUNT-A": 7500
}
```

The manually constructed empty snapshot is valid here only because the fresh source began empty at position zero. In general, obtain snapshots through the authoritative source snapshot API.

The inherited event-store command produces one CDC transaction.

### **14.16 Lab O — LSM and secondary-index integration**

```python
from pathlib import Path
from sharding import PartitionMap
from storage import PartitionStorage
from indexing import Index

root = Path("./cdc-index-lab")

mapping = PartitionMap(
    ["A", "B", "C"],
    buckets=64
)

primary = PartitionStorage(
    root / "primary",
    mapping
)

index = Index(
    root / "index",
    primary,
    mode="global"
)

assert cdc_target.export_index(index) == {
    "missing": set(),
    "extra": set()
}

assert index.lookup(7500) == [
    ("ACCOUNT-A", 7500)
]
```

This uses the actual inherited persistent storage and secondary-index implementation.

### **14.17 Lab P — Query-engine integration**

```python
from distributed_query import Engine, Scan

table = cdc_target.table(mapping)

result = Engine(mapping).aggregate(
    Scan(table, ("key", "value")),
    group="key",
    amount="value"
)

assert result == {
    "ACCOUNT-A": 7500
}
```

The target becomes a materialized input to the inherited distributed query engine.

### **14.18 Actual executed regression results**

# **157 tests passed**

139 inherited + 18 new CDC tests

Inherited: 139New: 18

test_commit

Committed source changes reach target

PASS

test_source_rollback

Source rows and journal roll back together

PASS

test_snapshot_boundary

Snapshot plus subsequent mutations

PASS

test_batch

Complete transaction envelope preservation

PASS

test_retry

Source and target idempotency

PASS

test_conflicting_duplicate

Altered duplicate rejected

PASS

test_operation_reuse

Conflicting source operation rejected

PASS

test_restart

Persistent source and target recovery

PASS

test_target_rollback

Atomic target rollback and retry

PASS

test_delete

Delete propagation

PASS

test_gap

Missing predecessor rejected

PASS

test_history

Incompatible source history rejected

PASS

test_before

Before-image mismatch rolls back batch

PASS

test_reconcile

Independent corruption detection

PASS

test_lag

Incompatible reconciliation boundaries rejected

PASS

test_future

Future source cursor rejected

PASS

test_events

Actual event-store adapter integration

PASS

test_index_query

Actual LSM, index, deletion and query integration

PASS

Actual complete regression output:

```plaintext
----------------------------------------------------------------------
Ran 157 tests in 4.757s

OK
```

The test runtime is an actual measurement from the execution environment. It is not a CDC throughput benchmark.

### **14.19 Extended laboratory roadmap**

| Lab   | Experiment                                       | Status   |
| ----- | ------------------------------------------------ | -------- |
| 01–18 | New CDC regression cases                         | Executed |
| 19    | Concurrent source writers                        | Proposed |
| 20    | Concurrent snapshot and source mutation          | Proposed |
| 21    | Actual process termination during source commit  | Proposed |
| 22    | Actual process termination during target commit  | Proposed |
| 23    | Network interruption and redelivery              | Proposed |
| 24    | Source-history divergence after database cloning | Proposed |
| 25    | Retention-gap recovery                           | Proposed |
| 26    | Incremental snapshot watermark protocol          | Proposed |
| 27    | Large-transaction memory and spill testing       | Proposed |
| 28    | Schema evolution during streaming                | Proposed |
| 29    | External export interruption                     | Proposed |
| 30    | Shadow-target rebootstrap and cutover            | Proposed |
| 31    | SQL Server native CDC laboratory                 | Proposed |
| 32    | PostgreSQL logical-decoding laboratory           | Proposed |
| 33    | MySQL binary-log laboratory                      | Proposed |
| 34    | Debezium and Kafka Connect deployment            | Proposed |
| 35    | Databricks incremental CDC ingestion             | Proposed |
| 36    | C# transaction-preserving target worker          | Proposed |
| 37    | Double-entry ledger CDC reconciliation           | Proposed |
| 38    | Source failover and fencing                      | Proposed |

## **15. Production readiness, recovery runbooks and architecture decisions**

### **15.1 CDC architecture selection**

| Requirement                               | Preferred approach                 |
| ----------------------------------------- | ---------------------------------- |
| Capture all committed row changes         | Log-based CDC                      |
| Lightweight current-state synchronization | Change Tracking or equivalent      |
| Publish domain-specific integration facts | Transactional outbox               |
| Preserve business event history           | Event sourcing                     |
| Maintain heterogeneous database replicas  | Transaction-aware CDC              |
| Replicate complete physical database      | Native physical replication        |
| Perform periodic reference-data refresh   | Batch extraction                   |
| Maintain analytical current state         | CDC with version-aware merge       |
| Preserve financial posting boundaries     | Atomic transaction-aware apply     |
| Support large online migrations           | Consistent snapshot plus streaming |

### **15.2 Runbook — CDC lag**

\#chatgpt-mermaid-\_r_ac9\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ac9\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ac9\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ac9\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ac9\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ac9\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ac9\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ac9\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ac9\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ac9\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ac9\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ac9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ac9\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ac9\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ac9\_ p{margin:0;}#chatgpt-mermaid-\_r_ac9\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ac9\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ac9\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ac9\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ac9\_ .label text,#chatgpt-mermaid-\_r_ac9\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ac9\_ .node rect,#chatgpt-mermaid-\_r_ac9\_ .node circle,#chatgpt-mermaid-\_r_ac9\_ .node ellipse,#chatgpt-mermaid-\_r_ac9\_ .node polygon,#chatgpt-mermaid-\_r_ac9\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ac9\_ .rough-node .label text,#chatgpt-mermaid-\_r_ac9\_ .node .label text,#chatgpt-mermaid-\_r_ac9\_ .image-shape .label,#chatgpt-mermaid-\_r_ac9\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ac9\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ac9\_ .rough-node .label,#chatgpt-mermaid-\_r_ac9\_ .node .label,#chatgpt-mermaid-\_r_ac9\_ .image-shape .label,#chatgpt-mermaid-\_r_ac9\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ac9\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ac9\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ac9\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ac9\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ac9\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ac9\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ac9\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ac9\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ac9\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_ac9\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ac9\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ac9\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ac9\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ac9\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ac9\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ac9\_ .icon-shape,#chatgpt-mermaid-\_r_ac9\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ac9\_ .icon-shape p,#chatgpt-mermaid-\_r_ac9\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_ac9\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ac9\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ac9\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ac9\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ac9\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ac9\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ac9\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ac9\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ac9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ac9\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ac9\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ac9\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ac9\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ac9\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ac9\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ac9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ac9\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ac9\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ac9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ac9\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ac9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ac9\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ac9\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ac9\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ac9\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ac9\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ac9\_ .node rect,#chatgpt-mermaid-\_r_ac9\_ .node circle,#chatgpt-mermaid-\_r_ac9\_ .node ellipse,#chatgpt-mermaid-\_r_ac9\_ .node polygon,#chatgpt-mermaid-\_r_ac9\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ac9\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ac9\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ac9\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ac9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ac9\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CDC freshness alertCompare source and capturepositionsCapture behindInvestigate source anddecoderCompare publication andtargetInvestigate broker andconsumerCheck retention safetyRestore processing capacityVerify backlog convergenceReconcile at commonboundaryYesNo

Do not declare recovery complete solely because the consumer process has restarted.

Recovery requires sufficient processing capacity, compatible history and validated target convergence.

### **15.3 Runbook — source log retention pressure**

| Step | Action                                                 |
| ---- | ------------------------------------------------------ |
| 1    | Identify the lagging connector or replication slot     |
| 2    | Determine the oldest required source position          |
| 3    | Measure retained log volume and available storage      |
| 4    | Estimate remaining retention safety margin             |
| 5    | Restore capture progress or increase safe capacity     |
| 6    | Preserve required history where operationally feasible |
| 7    | If history is lost, initiate controlled rebootstrap    |
| 8    | Reconcile before returning the target to service       |

Dropping a PostgreSQL replication slot or advancing a connector offset can relieve retention pressure while permanently destroying the consumer's ability to resume from its previous position.

Such actions require explicit recovery planning.

### **15.4 Runbook — position gap**

When the target expects transaction 101 but receives transaction 103:

```plaintext
Expected: 101
Received: 103
Action: Reject or buffer
Checkpoint: Remains 100
```

Investigate source retention, connector offset changes, broker partitioning, transaction assembly and transport failures.

Recover the missing transactions from trusted retained history. If that is impossible, rebootstrap from a consistent source boundary.

### **15.5 Runbook — conflicting duplicate**

A conflicting duplicate indicates that the same transaction identity has been associated with different payload evidence.

The affected ordering domain should stop advancing.

Preserve both payloads and their source metadata, investigate history divergence or serialization defects, and establish the authoritative transaction before replay.

Do not resolve the conflict by selecting whichever record arrived last.

### **15.6 Runbook — target before-image mismatch**

\#chatgpt-mermaid-\_r_ace\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ace\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ace\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ace\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ace\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ace\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ace\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ace\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ace\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ace\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ace\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ace\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ace\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ace\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ace\_ p{margin:0;}#chatgpt-mermaid-\_r_ace\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ace\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ace\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ace\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ace\_ .label text,#chatgpt-mermaid-\_r_ace\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ace\_ .node rect,#chatgpt-mermaid-\_r_ace\_ .node circle,#chatgpt-mermaid-\_r_ace\_ .node ellipse,#chatgpt-mermaid-\_r_ace\_ .node polygon,#chatgpt-mermaid-\_r_ace\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ace\_ .rough-node .label text,#chatgpt-mermaid-\_r_ace\_ .node .label text,#chatgpt-mermaid-\_r_ace\_ .image-shape .label,#chatgpt-mermaid-\_r_ace\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ace\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ace\_ .rough-node .label,#chatgpt-mermaid-\_r_ace\_ .node .label,#chatgpt-mermaid-\_r_ace\_ .image-shape .label,#chatgpt-mermaid-\_r_ace\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ace\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ace\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ace\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ace\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ace\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ace\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ace\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ace\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ace\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_ace\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ace\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ace\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ace\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ace\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ace\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ace\_ .icon-shape,#chatgpt-mermaid-\_r_ace\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ace\_ .icon-shape p,#chatgpt-mermaid-\_r_ace\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_ace\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ace\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ace\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ace\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ace\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ace\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ace\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ace\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ace\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ace\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ace\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ace\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ace\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ace\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ace\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ace\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ace\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ace\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ace\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ace\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ace\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ace\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ace\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ace\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ace\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ace\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ace\_ .node rect,#chatgpt-mermaid-\_r_ace\_ .node circle,#chatgpt-mermaid-\_r_ace\_ .node ellipse,#chatgpt-mermaid-\_r_ace\_ .node polygon,#chatgpt-mermaid-\_r_ace\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ace\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ace\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ace\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ace\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ace\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Before-image mismatchStop affected apply pathPreserve transactionevidenceValidate source historyInspect prior target receiptsCompare source and targetstateRecoverable missingchangesControlled replayRepair or rebootstrapIndependent reconciliationYesNo

Blindly applying the after image may hide the root cause and leave other records inconsistent.

### **15.7 Runbook — source failover**

Establish the authoritative replacement source and fence the obsolete writer.

Validate source history, retained change positions, connector state and acknowledged financial transactions.

Resume only if the old checkpoint is compatible with the new source history. Otherwise, perform controlled rebootstrap.

BankDDS v0.11 rejects a different history UUID but does not implement the complete failover procedure.

### **15.8 Runbook — target corruption**

For a production target:

1. Disable unsafe read routing.
2. Establish a trusted source boundary.
3. Preserve the corrupted target for investigation.
4. Build or repair a shadow target.
5. Apply subsequent retained changes.
6. Independently reconcile source and target.
7. Publish the validated target generation.

BankDDS supports fresh target bootstrap and replay, but it does not automate shadow generation publication.

### **15.9 Architecture decision records**

Continuing the Lesson 54 ADR register:

| ADR         | Decision                                                   |
| ----------- | ---------------------------------------------------------- |
| ADR-DDS-083 | Distinguish CDC from event sourcing and outbox             |
| ADR-DDS-084 | Capture source mutations and journal atomically            |
| ADR-DDS-085 | Preserve complete committed transaction envelopes          |
| ADR-DDS-086 | Bind checkpoints to source history                         |
| ADR-DDS-087 | Establish consistent snapshot boundaries                   |
| ADR-DDS-088 | Atomically persist target rows, receipts and checkpoints   |
| ADR-DDS-089 | Reject conflicting duplicates and position gaps            |
| ADR-DDS-090 | Validate available before images                           |
| ADR-DDS-091 | Reconcile only at compatible boundaries                    |
| ADR-DDS-092 | Treat external LSM exports as nontransactional projections |
| ADR-DDS-093 | Preserve financial transaction boundaries                  |
| ADR-DDS-094 | Use local SQLite for educational CDC persistence           |

#### **ADR-DDS-084 — Transactional source change journal**

**Context:** The inherited BankDDS storage engine does not provide native transaction-log CDC with atomic multi-key mutations.

**Decision:** Implement a dedicated SQLite source database with primary rows and an application-maintained journal sharing one transaction.

**Consequences:** Committed changes are captured atomically, and rolled-back source mutations do not produce committed journal records.

**Limitations:** Direct SQL writes bypass capture. The implementation is not a native database-log decoder.

#### **ADR-DDS-088 — Atomic target application**

**Context:** Separating target mutations from checkpoint persistence introduces duplicate-application and lost-change failure windows.

**Decision:** Commit complete transaction batches, receipts and checkpoints within one target SQLite transaction.

**Consequences:** The tested injected failures roll back all related target state.

**Limitations:** The guarantee does not extend to external LSM stores, brokers or payment networks.

#### **ADR-DDS-091 — Boundary-aware reconciliation**

**Context:** Comparing a current source with a lagging target can incorrectly classify ordinary replication lag as corruption.

**Decision:** Require matching source history and transaction position before comparing current state.

**Consequences:** Reconciliation distinguishes incompatible boundaries from state mismatches.

**Limitations:** Matching current state does not establish complete historical delivery, and source and target snapshots are not obtained through a distributed transaction.

### **15.10 Risk register**

| Risk ID     | Risk                                       | Severity | Required control                |
| ----------- | ------------------------------------------ | -------- | ------------------------------- |
| DDS-R055-01 | Rolled-back changes published              | Critical | Commit-aware capture            |
| DDS-R055-02 | Missing snapshot-streaming changes         | Critical | Consistent boundary             |
| DDS-R055-03 | Duplicate target effects                   | Critical | Atomic receipt and mutation     |
| DDS-R055-04 | Conflicting duplicate accepted             | Critical | Payload fingerprint validation  |
| DDS-R055-05 | Missing transaction skipped                | Critical | Gap-safe checkpoint             |
| DDS-R055-06 | Partial financial transaction              | Critical | Transaction-preserving apply    |
| DDS-R055-07 | Incorrect source history                   | Critical | History identity and fencing    |
| DDS-R055-08 | Required logs expired                      | Critical | Retention monitoring            |
| DDS-R055-09 | Source storage exhausted                   | Critical | Log capacity planning           |
| DDS-R055-10 | Target backlog cannot converge             | High     | Apply capacity engineering      |
| DDS-R055-11 | Incorrect schema decoding                  | Critical | Schema history                  |
| DDS-R055-12 | Deleted record resurrected                 | High     | Ordering or version tombstones  |
| DDS-R055-13 | Poison transaction skipped                 | Critical | Fail-closed processing          |
| DDS-R055-14 | Corrupted checkpoint                       | Critical | Independent validation          |
| DDS-R055-15 | External projection incomplete             | High     | Reconciliation and repair       |
| DDS-R055-16 | Sensitive data replicated excessively      | Critical | Payload minimization            |
| DDS-R055-17 | Invalid reporting cutoff                   | Critical | Completeness evidence           |
| DDS-R055-18 | Source and target match incorrect ledger   | Critical | Independent accounting controls |
| DDS-R055-19 | Unauthorized source writes bypass journal  | Critical | Controlled write access         |
| DDS-R055-20 | Divergent cloned source retains history ID | Critical | History lifecycle governance    |

### **15.11 Technical debt register**

Continuing from DDS-TD220 in Lesson 54:

| ID        | Outstanding capability                      | Priority |
| --------- | ------------------------------------------- | -------- |
| DDS-TD221 | Native database-log CDC adapters            | High     |
| DDS-TD222 | Source database write-access enforcement    | Critical |
| DDS-TD223 | Authenticated change envelopes              | Critical |
| DDS-TD224 | Trusted snapshot manifests                  | Critical |
| DDS-TD225 | Explicit source-history lifecycle           | Critical |
| DDS-TD226 | Clone and restore divergence detection      | Critical |
| DDS-TD227 | Distributed source failover fencing         | Critical |
| DDS-TD228 | Schema-history registry                     | Critical |
| DDS-TD229 | Multi-table typed row representation        | High     |
| DDS-TD230 | SQL NULL versus deletion semantics          | High     |
| DDS-TD231 | Explicit row-level event identities         | High     |
| DDS-TD232 | Source journal retention and compaction     | High     |
| DDS-TD233 | Receipt retention and deduplication horizon | High     |
| DDS-TD234 | Source retention-gap detection              | Critical |
| DDS-TD235 | Incremental snapshot protocol               | High     |
| DDS-TD236 | Bounded-memory snapshot extraction          | High     |
| DDS-TD237 | Large-transaction spill storage             | High     |
| DDS-TD238 | Parallel transaction dependency scheduling  | High     |
| DDS-TD239 | Durable event-store adapter checkpoint      | High     |
| DDS-TD240 | Persistent event-store adapter identity     | Critical |
| DDS-TD241 | Durable external export watermark           | Critical |
| DDS-TD242 | Incremental external index synchronization  | High     |
| DDS-TD243 | Shadow-target generations                   | Critical |
| DDS-TD244 | Atomic target publication                   | Critical |
| DDS-TD245 | Historical transaction reconciliation       | Critical |
| DDS-TD246 | Independent financial ledger validation     | Critical |
| DDS-TD247 | Concurrent writer stress testing            | Critical |
| DDS-TD248 | Concurrent snapshot stress testing          | High     |
| DDS-TD249 | Actual process-crash recovery testing       | Critical |
| DDS-TD250 | Network failure and redelivery testing      | Critical |
| DDS-TD251 | CDC metrics and tracing exporter            | High     |
| DDS-TD252 | Native .NET and database integration tests  | High     |
| DDS-TD253 | CDC throughput and latency benchmarks       | High     |
| DDS-TD254 | Automatic rebootstrap orchestration         | High     |
| DDS-TD255 | Governed data retention and privacy         | Critical |

Inherited technical debt remains outstanding unless explicitly resolved in a later implementation.

### **15.12 Production readiness checklist**

### **CDC production readiness**

0/25

Define authoritative source identity and history

Choose appropriate capture mechanism

Capture committed changes only

Preserve required transaction boundaries

Establish consistent snapshot and streaming boundary

Validate source position and retention

Use durable consumer checkpoints

Atomically apply target rows and checkpoint

Detect identical and conflicting duplicates

Reject or safely buffer missing positions

Validate before images or source versions

Propagate deletes and primary-key changes

Handle schema evolution and historical decoding

Implement large-transaction memory controls

Establish source failover and fencing

Protect sensitive CDC payloads

Monitor capture and target lag separately

Budget source log retention

Measure catch-up and rebootstrap capacity

Implement poison-record recovery

Independently reconcile compatible boundaries

Preserve financial accounting invariants

Validate external settlement evidence

Test process crashes and network failures

Implement shadow-target publication

Copy checklist

## **16. References, implementation summary and next milestone**

### **16.1 Foundational reading**

| Reference                                                | Main contribution                           |
| -------------------------------------------------------- | ------------------------------------------- |
| Martin Kleppmann — Designing Data-Intensive Applications | Replication, logs, streams and derived data |
| Jim Gray and Andreas Reuter — Transaction Processing     | Transaction and recovery foundations        |
| Pat Helland — Life Beyond Distributed Transactions       | Distributed identity and business workflows |
| Debezium incremental snapshot design                     | Snapshot and streaming coordination         |
| Apache Kafka design documentation                        | Partitioned logs and delivery semantics     |

### **16.2 Official documentation**

| Technology | Reference                                                                                                                                                   |
| ---------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------- |
| SQL Server | [Change Data Capture](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/about-change-data-capture-sql-server?utm_source=chatgpt.com) |
| SQL Server | [Change Tracking](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/about-change-tracking-sql-server?utm_source=chatgpt.com)         |
| PostgreSQL | [Logical decoding](https://www.postgresql.org/docs/current/logicaldecoding.html?utm_source=chatgpt.com)                                                     |
| PostgreSQL | [Logical replication](https://www.postgresql.org/docs/current/logical-replication.html?utm_source=chatgpt.com)                                              |
| PostgreSQL | [Replication slots](https://www.postgresql.org/docs/current/view-pg-replication-slots.html?utm_source=chatgpt.com)                                          |
| MySQL      | [Binary log](https://dev.mysql.com/doc/refman/8.4/en/binary-log.html?utm_source=chatgpt.com)                                                                |
| MySQL      | [GTID replication](https://dev.mysql.com/doc/refman/8.4/en/replication-gtids.html?utm_source=chatgpt.com)                                                   |
| Oracle     | [GoldenGate documentation](https://docs.oracle.com/en/middleware/goldengate/?utm_source=chatgpt.com)                                                        |
| Debezium   | [Official documentation](https://debezium.io/documentation/?utm_source=chatgpt.com)                                                                         |
| Debezium   | [Source repository](https://github.com/debezium/debezium?utm_source=chatgpt.com)                                                                            |
| Kafka      | [Official documentation](https://kafka.apache.org/documentation/?utm_source=chatgpt.com)                                                                    |
| Azure      | [Data Factory documentation](https://learn.microsoft.com/en-us/azure/data-factory/?utm_source=chatgpt.com)                                                  |
| Azure      | [Event Hubs documentation](https://learn.microsoft.com/en-us/azure/event-hubs/?utm_source=chatgpt.com)                                                      |
| Databricks | [Lakeflow Connect](https://docs.databricks.com/aws/en/ingestion/?utm_source=chatgpt.com)                                                                    |
| Delta Lake | [Table updates and MERGE](https://docs.delta.io/latest/delta-update.html?utm_source=chatgpt.com)                                                            |
| SQLite     | [Transactions](https://www.sqlite.org/lang_transaction.html?utm_source=chatgpt.com)                                                                         |
| SQLite     | [Atomic commit](https://www.sqlite.org/atomiccommit.html?utm_source=chatgpt.com)                                                                            |

These are reference entry points. Their current contents and release-specific behavior were not live-verified during this lesson.

### **16.3 Actual implementation verification**

| Verification                            | Result        |
| --------------------------------------- | ------------- |
| Actual BankDDS v0.10 archive accessed   | Successful    |
| Relevant inherited interfaces inspected | Yes           |
| Inherited baseline tests                | 139 passed    |
| Baseline runtime                        | 2.412 seconds |
| Original files preserved                | 40 of 40      |
| New implementation                      | `cdc.py`      |
| New regression tests                    | 18 passed     |
| Complete regression suite               | 157 passed    |
| Complete regression runtime             | 4.757 seconds |
| Atomic source mutation and journal      | Passed        |
| Source rollback                         | Passed        |
| Snapshot boundary recovery              | Passed        |
| Transaction-batch application           | Passed        |
| Duplicate and conflict handling         | Passed        |
| Target rollback                         | Passed        |
| Persistent restart recovery             | Passed        |
| Delete propagation                      | Passed        |
| Position and history validation         | Passed        |
| Independent reconciliation              | Passed        |
| Inherited event-store integration       | Passed        |
| Inherited LSM/index/query integration   | Passed        |
| Final ZIP contents                      | 44 files      |
| ZIP integrity                           | Verified      |

### **16.4 Implementation limitations and decisions**

The principal implementation decision was to use two separate local SQLite databases to establish actual source and target transactional behavior without rewriting inherited BankDDS modules.

The following limitations remain explicit:

| Area                  | Limitation                                                              |
| --------------------- | ----------------------------------------------------------------------- |
| Capture mechanism     | Application-maintained change journal, not native log mining            |
| Distribution          | Local database files, no actual network-distributed CDC                 |
| Durability            | Local SQLite durability, not replicated durability                      |
| Source identity       | Persistent UUID, no automatic clone or restoration divergence detection |
| Source access         | Direct SQL writes can bypass the journal                                |
| Snapshot              | Full materialization and writer reservation                             |
| Snapshot concurrency  | No concurrent stress test                                               |
| Schema                | Integer-valued key-value model, no multi-table schema history           |
| Change identity       | Derived from history, position and ordinal                              |
| Security              | Trusted input, no authenticated change envelopes                        |
| Checkpoints           | Local persistent scalar position                                        |
| Retention             | Unbounded journal and receipt growth                                    |
| Recovery              | Reopening and injected rollback tested, not actual process termination  |
| Event adapter         | Full replay, no durable adapter offset or source identity binding       |
| External export       | Nonatomic, no persistent external watermark                             |
| Reconciliation        | Latest-state comparison only                                            |
| Financial correctness | No authoritative double-entry ledger                                    |
| Failover              | History rejection only, no automated failover                           |
| Rebootstrap           | Fresh target initialization, no shadow publication                      |
| Performance           | No production throughput or latency benchmark                           |
| Native integrations   | SQL Server, PostgreSQL, MySQL, Kafka and cloud deployments not executed |
| C#                    | Examples not compiled                                                   |

All 157 tests passed. This establishes the tested educational behavior, not production distributed CDC correctness.

### **16.5 Essential engineering principles**

| Principle                                             | Engineering implication                             |
| ----------------------------------------------------- | --------------------------------------------------- |
| CDC captures data changes                             | Do not confuse it with domain event sourcing        |
| Log mutation does not imply commit                    | Respect transaction outcomes                        |
| Sequence allocation is not commit ordering            | Establish a safe source-position contract           |
| Positions belong to histories                         | Validate source identity during recovery            |
| Snapshots need an associated boundary                 | Prevent snapshot-streaming gaps                     |
| Row ordering is not transaction atomicity             | Preserve required transaction envelopes             |
| Duplicate delivery is normal                          | Make target effects idempotent                      |
| Conflicting duplicates are dangerous                  | Compare payload evidence                            |
| Checkpoint advancement is a correctness operation     | Commit it with target effects                       |
| Before images can detect divergence                   | Do not silently conceal mismatches                  |
| Retention determines recoverability                   | Monitor required history and capacity               |
| Backlog recovery requires surplus throughput          | Size catch-up capacity explicitly                   |
| Matching state is not matching history                | Reconcile according to required evidence            |
| Replication correctness is not accounting correctness | Validate financial invariants independently         |
| Exactly-once guarantees have boundaries               | Do not generalize local effects to external systems |

### **16.6 BankDDS implementation evolution**

045901351800.10.20.30.40.50.60.70.80.90.100.11

| Version | Implemented capability                                |
| ------- | ----------------------------------------------------- |
| v0.1    | Deterministic distributed communication               |
| v0.2    | Consistency models and history checking               |
| v0.3    | Educational Raft consensus                            |
| v0.4    | Committed-state replication                           |
| v0.5    | Persistent transaction coordination                   |
| v0.6    | Partition placement and controlled movement           |
| v0.7    | Distributed query planning and execution              |
| v0.8    | Persistent LSM storage                                |
| v0.9    | Persistent secondary-index projections                |
| v0.10   | Persistent event store and CQRS                       |
| v0.11   | Persistent CDC and transaction-preserving application |
| v0.12   | Distributed caching — next                            |
| v0.13   | Distributed messaging — pending                       |
| v1.0    | Integrated distributed data platform — pending        |

### **16.7 Master curriculum progress**

# **52.88%**

55 covered · 49 remaining

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

11/14

05 — Application & System Performance Engineering

0/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

Curriculum coverage, not independently assessed mastery.

### **16.8 Remaining Phase 04 roadmap**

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
| 53     | Distributed Indexing Architecture    | v0.9    | Complete |
| 54     | Event Sourcing & CQRS                | v0.10   | Complete |
| 55     | Change Data Capture Engineering      | v0.11   | Complete |
| 56     | Distributed Caching Architecture     | v0.12   | Next     |
| 57     | Distributed Messaging Architecture   | v0.13   | Pending  |
| 58     | Distributed Data Platform Capstone   | v1.0    | Pending  |

# **Next lesson — Lesson 56: Distributed Caching Architecture**

Lesson 55 established committed change propagation, durable target checkpoints and independent source-to-target reconciliation.

Lesson 56 will extend these capabilities into distributed caching, with particular attention to cache invalidation, stale-value prevention, version-aware caching and CDC-driven cache synchronization.

\#chatgpt-mermaid-\_r_afo\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_afo\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_afo\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_afo\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_afo\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afo\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_afo\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_afo\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_afo\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_afo\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_afo\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_afo\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afo\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afo\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_afo\_ p{margin:0;}#chatgpt-mermaid-\_r_afo\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afo\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afo\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afo\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_afo\_ .label text,#chatgpt-mermaid-\_r_afo\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afo\_ .node rect,#chatgpt-mermaid-\_r_afo\_ .node circle,#chatgpt-mermaid-\_r_afo\_ .node ellipse,#chatgpt-mermaid-\_r_afo\_ .node polygon,#chatgpt-mermaid-\_r_afo\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_afo\_ .rough-node .label text,#chatgpt-mermaid-\_r_afo\_ .node .label text,#chatgpt-mermaid-\_r_afo\_ .image-shape .label,#chatgpt-mermaid-\_r_afo\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_afo\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_afo\_ .rough-node .label,#chatgpt-mermaid-\_r_afo\_ .node .label,#chatgpt-mermaid-\_r_afo\_ .image-shape .label,#chatgpt-mermaid-\_r_afo\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_afo\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_afo\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afo\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afo\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_afo\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_afo\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_afo\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_afo\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_afo\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_afo\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_afo\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afo\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afo\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_afo\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afo\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_afo\_ .icon-shape,#chatgpt-mermaid-\_r_afo\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_afo\_ .icon-shape p,#chatgpt-mermaid-\_r_afo\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_afo\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_afo\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_afo\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_afo\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_afo\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_afo\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_afo\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_afo\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_afo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afo\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_afo\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_afo\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_afo\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afo\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_afo\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_afo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afo\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_afo\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_afo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afo\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_afo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afo\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_afo\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_afo\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_afo\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_afo\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_afo\_ .node rect,#chatgpt-mermaid-\_r_afo\_ .node circle,#chatgpt-mermaid-\_r_afo\_ .node ellipse,#chatgpt-mermaid-\_r_afo\_ .node polygon,#chatgpt-mermaid-\_r_afo\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_afo\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_afo\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_afo\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_afo\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afo\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ApplicationLocal L1 cacheDistributed L2 cacheAuthoritative databaseCommitted change journalCDC consumerVersion-aware invalidation

## **Complete Lesson 56 prompt**

Start Lesson 56 — Distributed Caching Architecture.

Continue Phase 04 — Distributed Data Systems & Architecture of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Include caching fundamentals, temporal and spatial locality, working sets, cache hit and miss ratios, byte hit ratios, cache effectiveness, cache admission, eviction, expiration, TTL, sliding expiration, absolute expiration, negative caching, cache-aside, read-through, write-through, write-behind, write-around, refresh-ahead, near caches, L1/L2 caching, hybrid caching, distributed cache topology and authoritative data boundaries.

Include FIFO, LRU, LFU, CLOCK, ARC, TinyLFU, W-TinyLFU, approximate eviction algorithms, frequency sketches, admission policies, memory fragmentation, allocator behavior, cache metadata overhead, serialization, compression, large values, hot keys, big keys, skewed workloads, consistent hashing, rendezvous hashing, virtual nodes, partition placement, replication, failover, cache clustering and resharding.

Include cache coherence, cache consistency models, stale reads, read-your-writes, monotonic reads, version-aware cache entries, generation identifiers, invalidation ordering, invalidation races, stale-fill races, delayed invalidations, lost invalidations, delete tombstones, cache poisoning, cache stampede, thundering herd, dogpile effects, single-flight loading, request coalescing, distributed locking, fencing tokens, lease expiration, probabilistic early refresh, TTL jitter, stale-while-revalidate, stale-if-error, circuit breakers, load shedding and graceful degradation.

Include CDC-driven cache invalidation, transactional outbox-driven invalidation, event-store projections, cache rebuild, replay, durable invalidation checkpoints, duplicate invalidation, out-of-order invalidation, source-history changes, version comparison, cache warming, cold-start recovery, cache reconciliation and fail-closed authoritative fallback.

Distinguish caching from database replication, materialized views, CQRS projections, persistent key-value storage and authoritative financial state. Explain why TTL does not establish strict freshness, why cache invalidation does not independently establish linearizability, why distributed locks without fencing may be unsafe and why cached account balances must not authorize financial transactions unless an appropriate authoritative consistency contract is established.

Include Redis architecture, Redis data structures, event-loop and I/O threading concepts, RESP, pipelining, transactions, Lua scripting, functions, expiration, eviction policies, memory management, RDB, AOF, replication, Sentinel, Redis Cluster, hash slots, MOVED and ASK redirection, failover, WAIT and durability limitations. Include Valkey, Memcached, Hazelcast, Apache Ignite, Azure Managed Redis, ASP.NET Core IMemoryCache, IDistributedCache, HybridCache and StackExchange.Redis.

Include mathematical models for average memory access time, cache hit ratio, backend load reduction, cache capacity, working-set size, Zipf distributions, hot-key amplification, TTL staleness, expiration rates, stampede amplification, request coalescing, network latency, serialization cost, eviction pressure, cache warm-up, recovery duration and cost-performance trade-offs.

Implement BankDDS v0.11 to v0.12 using the actual previous package. Inspect the actual CDC, event-store, storage, indexing, sharding and query interfaces where relevant. Preserve all inherited files and regression tests.

Implement an educational distributed caching subsystem with bounded cache capacity, deterministic clock injection, TTL expiration, explicit cache admission and eviction, LRU or LFU behavior, versioned cache entries, source-history identity, version-aware invalidation, stale-fill rejection, delete tombstones, cache-aside loading, deterministic partition routing, cache-node failure modeling, authoritative fallback, cache statistics and independent reconciliation.

Where feasible, integrate the actual v0.11 CDC source and target as authoritative change providers, preserve committed transaction boundaries for invalidation processing, maintain durable invalidation progress or clearly document its modeling, detect duplicate and conflicting invalidation batches, reject incompatible source histories and prevent delayed stale fills from overwriting newer cache state.

Implement request coalescing or deterministic stampede modeling where feasible. Clearly distinguish actual concurrent synchronization from sequential simulation. Do not claim production Redis compatibility, real network distribution, linearizable cache coherence, distributed locking safety or authoritative financial correctness unless actually implemented and validated.

Include executable tests for cache hits, misses, expiration, eviction, bounded capacity, negative caching, invalidation, duplicate invalidation, conflicting versions, stale-fill races, delete resurrection prevention, source-history changes, node failure, fallback, CDC integration, reconciliation and inherited compatibility. Execute the complete inherited and new regression suite.

Include enterprise banking scenarios for customer profiles, account balance displays, payment status, reference data, exchange rates, fraud features, authorization boundaries, session management, end-of-day cache pressure, cache outage and disaster recovery. Explain why financial correctness must remain anchored to authoritative state.

Include mathematical foundations, internal architecture diagrams, message-sequence diagrams, Redis commands, SQL Server, PostgreSQL, MySQL, Python and C# examples, representative source-code investigation, actual implementation measurements, observability, controlled laboratories, production recovery runbooks, engineering decision matrices, architecture decision records, risk register and technical debt.

Build upon Lessons 24, 37 and 45–55 without unnecessary repetition. Follow our established 16-section learning standard. Distinguish actual executed tests and measurements from illustrative examples. No knowledge assessment. Maximum 5,000 lines.

Start Lesson 56&#x20;

## **Lesson 55 deliverables**

**BankDDS v0.11 — Complete package**

44 files, including all inherited implementations and the new CDC subsystem.

**CDC implementation — cdc.py**

Transactional source journal, snapshots, target application, checkpoints and reconciliation.

**CDC regression tests — test_cdc.py**

18 new executable regression tests.

**Implementation documentation**

Execution instructions, consistency contracts and implementation limitations.

**Complete regression evidence**

157 tests passed in 4.757 seconds — actual execution.

**Lesson 55 completed.** BankDDS v0.11 is ready as the educational baseline for Lesson 56 — Distributed Caching Architecture.

Three lessons remain in Phase 04, and 49 lessons remain in the complete master curriculum.
