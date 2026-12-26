# **Lesson 37 — Database Replication Internals**

**Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum**

Phase 03 — Database Reliability Engineering (DBRE)

Master curriculum

# **37 / 104**

35.6% curriculum coverage

Phase 03 — DBRE

# **5 / 12**

41.7% phase coverage

Previous lesson Disaster Recovery Engineering

Current capstone **BankDBRE v0.4 → v0.5**

Database engines **SQL Server · PostgreSQL · MySQL**

Engineering level **Senior / Principal**

Knowledge assessment None

In Lesson 34, we studied high availability, quorum and fencing. Lesson 35 covered backup and recovery. Lesson 36 examined regional disaster recovery and the controlled transfer of authoritative business state.

In Lesson 37, we investigate the machinery that makes many of those capabilities possible: **database replication**.

Our focus is not simply how to configure replicas, but how transactions move through database engines, how replication preserves ordering and durability, why replicas fall behind, how consistency guarantees are established, and how to diagnose and recover divergent histories.

# **1. Fundamental theory — Database replication**

## **1.1 What is replication?**

Database replication is the process of maintaining copies of database state or database changes across multiple database instances.

A replication system must answer six fundamental engineering questions:

| Question               | Engineering concern                                          |
| ---------------------- | ------------------------------------------------------------ |
| What is replicated?    | Pages, physical log records, rows, statements or events      |
| When is it replicated? | Before or after transaction acknowledgment                   |
| How is it transported? | Streaming, polling, batching or messaging                    |
| In what order?         | Log order, commit order or dependency order                  |
| When is it durable?    | Memory receipt, operating-system write or persistent storage |
| When is it visible?    | After replay, transaction commit or consistency barrier      |

These distinctions determine the actual guarantees of a replication architecture.

## **1.2 The replication pipeline**

Conceptual replication pipeline. Actual engines can overlap stages and use different acknowledgment boundaries.

A replica can be connected, receiving transactions and durably storing logs while still serving stale query results.

**Replication connectivity, replication durability and replication visibility are three different properties.**

## **1.3 Replication versus related technologies**

| Technology          | Primary purpose                                | Historical recovery       | Live copy            |
| ------------------- | ---------------------------------------------- | ------------------------- | -------------------- |
| Replication         | Maintain another database state                | Limited                   | Yes                  |
| Backup              | Preserve recoverable history                   | Yes                       | No                   |
| Change data capture | Expose database changes                        | Retention-dependent       | Not necessarily      |
| High availability   | Maintain service availability                  | Not inherent              | Usually              |
| Disaster recovery   | Recover from major disruption                  | Strategy-dependent        | Optional             |
| Event sourcing      | Store business events as authoritative history | Yes, subject to retention | Not inherent         |
| Sharding            | Distribute ownership of different data         | Not inherent              | Different partitions |

Replication is not a substitute for backup. A destructive transaction may be faithfully replicated to every replica.

## **1.4 Physical replication**

Physical replication transfers storage-engine-level changes, commonly through transaction log or WAL records.

It does not necessarily transfer complete data pages for every change.

\#chatgpt-mermaid-\_r_b8o\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b8o\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b8o\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b8o\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_b8o\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b8o\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b8o\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b8o\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b8o\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b8o\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b8o\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b8o\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_b8o\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_b8o\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b8o\_ p{margin:0;}#chatgpt-mermaid-\_r_b8o\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b8o\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b8o\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b8o\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b8o\_ .label text,#chatgpt-mermaid-\_r_b8o\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b8o\_ .node rect,#chatgpt-mermaid-\_r_b8o\_ .node circle,#chatgpt-mermaid-\_r_b8o\_ .node ellipse,#chatgpt-mermaid-\_r_b8o\_ .node polygon,#chatgpt-mermaid-\_r_b8o\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_b8o\_ .rough-node .label text,#chatgpt-mermaid-\_r_b8o\_ .node .label text,#chatgpt-mermaid-\_r_b8o\_ .image-shape .label,#chatgpt-mermaid-\_r_b8o\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b8o\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b8o\_ .rough-node .label,#chatgpt-mermaid-\_r_b8o\_ .node .label,#chatgpt-mermaid-\_r_b8o\_ .image-shape .label,#chatgpt-mermaid-\_r_b8o\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b8o\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b8o\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_b8o\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_b8o\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_b8o\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_b8o\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_b8o\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_b8o\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_b8o\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_b8o\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b8o\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b8o\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b8o\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b8o\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b8o\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b8o\_ .icon-shape,#chatgpt-mermaid-\_r_b8o\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_b8o\_ .icon-shape p,#chatgpt-mermaid-\_r_b8o\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_b8o\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b8o\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_b8o\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b8o\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b8o\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_b8o\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b8o\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b8o\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b8o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b8o\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b8o\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b8o\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b8o\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b8o\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_b8o\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b8o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b8o\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b8o\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b8o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b8o\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b8o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b8o\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_b8o\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_b8o\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b8o\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b8o\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_b8o\_ .node rect,#chatgpt-mermaid-\_r_b8o\_ .node circle,#chatgpt-mermaid-\_r_b8o\_ .node ellipse,#chatgpt-mermaid-\_r_b8o\_ .node polygon,#chatgpt-mermaid-\_r_b8o\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b8o\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b8o\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b8o\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b8o\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_b8o\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL transactionStorage enginePhysical or physiological logReplica recovery engineReplica data pages

Examples:

- SQL Server Availability Groups.
- PostgreSQL physical streaming replication.

Advantages include high fidelity, relatively low transformation overhead and support for complete database or cluster recovery within the relevant replication scope.

Limitations include tighter engine-version compatibility, limited filtering and dependency on compatible storage formats.

## **1.5 Logical replication**

Logical replication transfers changes expressed at a logical data level.

For example:

```json
{
  "transaction_id": "T1001",
  "table": "accounts",
  "operation": "UPDATE",
  "key": 101,
  "after": {
    "balance_units": 950000
  }
}
```

The receiver interprets the logical change and applies it using its own storage engine.

\#chatgpt-mermaid-\_r_b94\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b94\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b94\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b94\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_b94\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b94\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b94\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b94\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b94\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b94\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b94\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b94\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_b94\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_b94\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b94\_ p{margin:0;}#chatgpt-mermaid-\_r_b94\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b94\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b94\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b94\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b94\_ .label text,#chatgpt-mermaid-\_r_b94\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b94\_ .node rect,#chatgpt-mermaid-\_r_b94\_ .node circle,#chatgpt-mermaid-\_r_b94\_ .node ellipse,#chatgpt-mermaid-\_r_b94\_ .node polygon,#chatgpt-mermaid-\_r_b94\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_b94\_ .rough-node .label text,#chatgpt-mermaid-\_r_b94\_ .node .label text,#chatgpt-mermaid-\_r_b94\_ .image-shape .label,#chatgpt-mermaid-\_r_b94\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b94\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b94\_ .rough-node .label,#chatgpt-mermaid-\_r_b94\_ .node .label,#chatgpt-mermaid-\_r_b94\_ .image-shape .label,#chatgpt-mermaid-\_r_b94\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b94\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b94\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_b94\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_b94\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_b94\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_b94\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_b94\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_b94\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_b94\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_b94\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b94\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b94\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b94\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b94\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_b94\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b94\_ .icon-shape,#chatgpt-mermaid-\_r_b94\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_b94\_ .icon-shape p,#chatgpt-mermaid-\_r_b94\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_b94\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b94\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_b94\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b94\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b94\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_b94\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b94\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b94\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b94\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b94\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b94\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b94\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b94\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b94\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_b94\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b94\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b94\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b94\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b94\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b94\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b94\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b94\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_b94\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_b94\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b94\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b94\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_b94\_ .node rect,#chatgpt-mermaid-\_r_b94\_ .node circle,#chatgpt-mermaid-\_r_b94\_ .node ellipse,#chatgpt-mermaid-\_r_b94\_ .node polygon,#chatgpt-mermaid-\_r_b94\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b94\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b94\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b94\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b94\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_b94\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Source transaction logLogical decoderRow changesSubscriber apply processSubscriber storage engine

Examples include PostgreSQL publications and subscriptions, SQL Server transactional replication and MySQL row-based binary log replication.

Logical replication can support selective replication, migration and integration scenarios, subject to schema, datatype and engine compatibility.

## **1.6 Physical versus logical replication**

| Dimension                | Physical                           | Logical                                 |
| ------------------------ | ---------------------------------- | --------------------------------------- |
| Replication unit         | Storage-engine log changes         | Logical row or statement changes        |
| Schema flexibility       | Low                                | Higher                                  |
| Table filtering          | Generally limited                  | Often supported                         |
| Index layout             | Closely tied to source             | Can sometimes differ                    |
| Cross-version migration  | Restricted                         | Often more flexible                     |
| Cross-engine integration | Generally unsuitable               | Possible with translation               |
| Apply overhead           | Recovery-engine replay             | Logical execution and index maintenance |
| DDL behavior             | Often inherent in physical history | Feature-dependent                       |
| Common use               | HA and DR                          | Migration, distribution, integration    |

## **1.7 Statement-based versus row-based replication**

Consider:

```sql
UPDATE accounts
SET balance_units = balance_units - 5000
WHERE account_id = 101;
```

Statement-based replication transmits the statement or an equivalent logical instruction.

Row-based replication transmits the affected row changes.

Illustrative full row image. Actual row-event contents depend on engine configuration.

Statement-based replication can be compact for large updates, but nondeterministic expressions, environment differences and execution semantics introduce complexity.

Row-based replication usually provides more deterministic change application but can produce much larger logs for statements affecting millions of rows.

## **1.8 Replication topology**

**Single primary**

Centralized write authority

**Cascading**

Reduced source fan-out

**Multi-primary**

Requires conflict coordination

**Delayed replica**

Intentional replay delay

Cascading reduces direct connections and bandwidth demand on the source, but introduces additional transport stages and failure dependencies.

Delayed replicas can provide a limited window for responding to destructive logical changes. They do not replace independently protected backups.

# **2. Mathematical foundations of replication**

## **2.1 Replication progress watermarks**

For a single compatible, byte-addressable log history, define:

| Symbol    | Meaning                                   |
| --------- | ----------------------------------------- |
| \\(L_c\\) | Source committed and durable log position |
| \\(L_s\\) | Source transmitted position               |
| \\(L_r\\) | Replica received position                 |
| \\(L_w\\) | Replica written position                  |
| \\(L_f\\) | Replica durably flushed position          |
| \\(L_a\\) | Replica applied position                  |

Under a simplified pipeline that sends durable source history and applies only durable received history:

\\[ L_a\leq L_f\leq L_w\leq L_r\leq L_s\leq L_c \\]

Actual engines can overlap stages differently. A monitoring system must use the documented semantics of each watermark.

### **Replication progress at a particular instant**

Transport gap

# **40 MB**

Durability gap

# **20 MB**

Replay gap

# **60 MB**

The replica is missing 60 MB of source-durable history at its own durable boundary, but its visible data is 120 MB behind.

Those are different operational risks.

## **2.2 Replication lag decomposition**

\\[ B\_{\text{send}}=L_c-L_s \\]

\\[ B\_{\text{network}}=L_s-L_r \\]

\\[ B\_{\text{durability}}=L_r-L_f \\]

\\[ B\_{\text{apply}}=L_f-L_a \\]

Total unapplied history:

\\[ B\_{\text{total}}=L_c-L_a \\]

Therefore:

\\[ B\_{\text{total}}= B\_{\text{send}}+ B\_{\text{network}}+ B\_{\text{durability}}+ B\_{\text{apply}} \\]

This decomposition is much more useful than a single dashboard displaying replication lag in seconds.

For example:

| Observed condition         | Likely investigation                          |
| -------------------------- | --------------------------------------------- |
| Large send queue           | Source CPU, log capture, transport scheduling |
| Large network gap          | Bandwidth, packet loss, RTT, flow control     |
| Large receive-to-flush gap | Replica log storage                           |
| Large flush-to-apply gap   | Replay CPU, data I/O, locks, dependencies     |

The formulas apply to compatible byte positions. SQL Server LSNs and MySQL GTID sets must not be treated as ordinary byte counters.

## **2.3 Replication as a queueing network**

\#chatgpt-mermaid-\_r_bas\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bas\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bas\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bas\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bas\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bas\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bas\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bas\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bas\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bas\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bas\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bas\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bas\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bas\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bas\_ p{margin:0;}#chatgpt-mermaid-\_r_bas\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bas\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bas\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bas\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bas\_ .label text,#chatgpt-mermaid-\_r_bas\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bas\_ .node rect,#chatgpt-mermaid-\_r_bas\_ .node circle,#chatgpt-mermaid-\_r_bas\_ .node ellipse,#chatgpt-mermaid-\_r_bas\_ .node polygon,#chatgpt-mermaid-\_r_bas\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_bas\_ .rough-node .label text,#chatgpt-mermaid-\_r_bas\_ .node .label text,#chatgpt-mermaid-\_r_bas\_ .image-shape .label,#chatgpt-mermaid-\_r_bas\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bas\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bas\_ .rough-node .label,#chatgpt-mermaid-\_r_bas\_ .node .label,#chatgpt-mermaid-\_r_bas\_ .image-shape .label,#chatgpt-mermaid-\_r_bas\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bas\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bas\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bas\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bas\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_bas\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_bas\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bas\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bas\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bas\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_bas\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bas\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bas\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bas\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bas\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bas\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bas\_ .icon-shape,#chatgpt-mermaid-\_r_bas\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bas\_ .icon-shape p,#chatgpt-mermaid-\_r_bas\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_bas\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bas\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bas\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bas\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bas\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bas\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bas\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bas\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bas\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bas\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bas\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bas\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bas\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bas\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_bas\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bas\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bas\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bas\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bas\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bas\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bas\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bas\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bas\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bas\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bas\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bas\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_bas\_ .node rect,#chatgpt-mermaid-\_r_bas\_ .node circle,#chatgpt-mermaid-\_r_bas\_ .node ellipse,#chatgpt-mermaid-\_r_bas\_ .node polygon,#chatgpt-mermaid-\_r_bas\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bas\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bas\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bas\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bas\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bas\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Log generationSend queueNetwork transportReceive queueDurable flushReplay queueApply workers

Let the effective stage capacities be:

- \\(\mu_s\\): sender throughput.
- \\(\mu_n\\): network throughput.
- \\(\mu_f\\): durable flush throughput.
- \\(\mu_a\\): replay throughput.

The sustainable pipeline throughput is bounded by:

\\[ \mu\_{\text{pipeline}}\leq \min(\mu_s,\mu_n,\mu_f,\mu_a) \\]

For example:

| Stage             | Capacity |
| ----------------- | -------- |
| Source sender     | 300 MB/s |
| Network           | 250 MB/s |
| Replica log flush | 400 MB/s |
| Replica replay    | 120 MB/s |

The effective bottleneck is replica replay at 120 MB/s.

Increasing network capacity from 250 MB/s to 1 GB/s will not eliminate this bottleneck.

## **2.4 Backlog growth**

Let:

\\[ g=\text{log generation rate} \\]

\\[ r=\text{effective replication stage throughput} \\]

Then:

\\[ B(t)=\max(0,B_0+(g-r)t) \\]

Suppose the source generates 180 MB/s while the replica applies 120 MB/s.

After 20 minutes:

\\[ B=(180-120)\times1200 \\]

\\[ B=72000\text{ MB}=72\text{ GB} \\]

If replay capacity increases to 240 MB/s while the source continues generating 180 MB/s:

\\[ T\_{\text{catch-up}}= \frac{72000}{240-180} =1200\text{ seconds} \\]

The replica requires another 20 minutes to catch up.

## **2.5 Replication backlog over time**

0 GB20 GB40 GB60 GB80 GB0510152025303540

The first 20 minutes represent insufficient replay capacity. At minute 20, replay capacity increases to 240 MB/s.

These are calculated illustrative values, not database benchmark measurements.

## **2.6 Bandwidth-delay product**

High-latency networks require sufficient in-flight data to achieve high throughput.

\\[ BDP=Bandwidth\times RTT \\]

For a 10 Gbit/s network with 40 ms RTT:

\\[ BDP=10^{10}\times0.04 \\]

\\[ BDP=400000000\text{ bits}=50\text{ MB} \\]

Approximately 50 MB of data must be in flight to fully utilize the theoretical link capacity.

With an effective TCP window of only 4 MiB:

\\[ Throughput\leq\frac{4\times2^{20}}{0.04} \\]

Approximately 105 MB/s, or 0.84 Gbit/s.

This simplified model excludes congestion, retransmissions and application-level flow control.

## **2.7 Compression mathematics**

Let:

- \\(g\\): uncompressed log generation rate.
- \\(c\\): compressed size divided by original size.
- \\(N\\): available network throughput.

Then:

\\[ NetworkDemand=cg \\]

If compression reduces 200 MB/s of logs to 80 MB/s:

\\[ c=0.4 \\]

The network demand decreases by 60%.

However, compression introduces CPU consumption at both endpoints.

| Condition                                | Compression effect             |
| ---------------------------------------- | ------------------------------ |
| Network bottleneck, spare CPU            | Often beneficial               |
| CPU bottleneck, abundant network         | Potentially harmful            |
| Highly compressible changes              | Greater benefit                |
| Already compressed or encrypted payloads | Limited benefit                |
| Small latency-sensitive transactions     | Additional processing overhead |

Compression must be evaluated across the complete replication pipeline.

## **2.8 Synchronous replication latency**

A simplified commit latency model:

\\[ T_c=T_p+\max(T_l,RTT+T_f) \\]

Where:

- \\(T_p\\): local transaction processing.
- \\(T_l\\): local log flush.
- \\(T_f\\): required remote flush.

Suppose:

```plaintext
Local processing:       0.4 ms
Local flush:            0.8 ms
Remote flush:           1.2 ms
Network RTT:           30.0 ms
```

Then:

\\[ T_c=0.4+\max(0.8,31.2)=31.6\text{ ms} \\]

For a single sequential client:

\\[ TPS\approx\frac{1000}{31.6}=31.65 \\]

This is not the throughput limit of the entire database. Multiple concurrent transactions can overlap their waiting periods.

## **2.9 Group commit**

Suppose one durable log flush takes 2 ms.

Without batching:

\\[ Flushes/s=\frac{1000}{2}=500 \\]

If 20 transactions share each flush:

\\[ TPS\_{\text{flush bound}}=500\times20=10000 \\]

07,00014,00021,00028,00015102050

Group commit amortizes durable I/O across multiple transactions. It may also amortize replication acknowledgment overhead.

The trade-off is that batching can introduce queueing delay, and throughput eventually becomes constrained by other stages.

## **2.10 Parallel replay scalability**

Using Amdahl's Law:

\\[ S(n)=\frac{1}{s+\frac{1-s}{n}} \\]

Where \\(s\\) is the serial fraction of the replay workload.

If 20% of replay is effectively serial:

| Workers   | Theoretical speedup |
| --------- | ------------------- |
| 1         | 1.00×               |
| 2         | 1.67×               |
| 4         | 2.50×               |
| 8         | 3.33×               |
| 16        | 4.00×               |
| Unlimited | 5.00×               |

Increasing apply workers cannot eliminate transaction dependencies, commit-order barriers, hot-row contention or serial DDL operations.

# **3. Internal architecture — Transaction capture and log transport**

## **3.1 Relationship with WAL and transaction recovery**

Recall the write-ahead logging principle from our database internals lessons:

> Required recovery log records must become durable before corresponding dirty data pages are written to durable storage.

Replication reuses transaction history to reconstruct changes on another database instance.

A simplified source transaction lifecycle:

Replication senderTransaction logStorage engineApplicationReplication senderTransaction logStorage engineApplication#chatgpt-mermaid-\_r_bbl\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bbl\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bbl\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bbl\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bbl\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bbl\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bbl\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bbl\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bbl\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bbl\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bbl\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bbl\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bbl\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bbl\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bbl\_ p{margin:0;}#chatgpt-mermaid-\_r_bbl\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_bbl\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bbl\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bbl\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_bbl\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bbl\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_bbl\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_bbl\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_bbl\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_bbl\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bbl\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_bbl\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_bbl\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_bbl\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_bbl\_ .labelText,#chatgpt-mermaid-\_r_bbl\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_bbl\_ .loopText,#chatgpt-mermaid-\_r_bbl\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_bbl\_ .sectionTitle,#chatgpt-mermaid-\_r_bbl\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_bbl\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_bbl\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bbl\_ .noteText,#chatgpt-mermaid-\_r_bbl\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_bbl\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_bbl\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_bbl\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_bbl\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_bbl\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_bbl\_ .actor-man circle,#chatgpt-mermaid-\_r_bbl\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_bbl\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bbl\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bbl\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bbl\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bbl\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bbl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bbl\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bbl\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bbl\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bbl\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bbl\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_bbl\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bbl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bbl\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bbl\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bbl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bbl\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bbl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bbl\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}BEGINUPDATE accountGenerate change recordsCOMMITGenerate commit recordDurable flushReplicable log historyCommit acknowledgment

The relative timing of transmission and application acknowledgment depends on replication mode and engine implementation.

## **3.2 Transaction log record categories**

| Record category    | Example responsibility                                  |
| ------------------ | ------------------------------------------------------- |
| Transaction begin  | Establish transaction context                           |
| Data modification  | Describe page or row changes                            |
| Index modification | Maintain index structures                               |
| Allocation         | Allocate or initialize storage                          |
| Transaction commit | Establish successful completion                         |
| Transaction abort  | Establish rollback outcome                              |
| Checkpoint         | Record recovery-related progress                        |
| Compensation       | Describe rollback-related changes in applicable engines |
| Metadata           | Represent catalog or structural changes                 |

Physical replication may replay low-level modifications from transactions that have not yet committed. The recovery engine and visibility rules prevent those changes from becoming ordinary committed data prematurely.

Logical replication generally reconstructs transaction-level changes and preserves transactional application boundaries, although large transactions may be streamed before their final commit decision.

## **3.3 SQL Server LSN**

A SQL Server Log Sequence Number identifies a position in transaction log history.

Conceptually, an LSN contains components associated with the virtual log file sequence, log block and record position.

Illustrative representation:

```plaintext
0000002A:000001B0:0003
```

Important properties:

- LSNs identify ordered log history.
- They participate in backup and recovery chains.
- They are used to describe replication progress.
- Recovery forks matter when comparing histories.
- They are not portable transaction identifiers across arbitrary databases.

Do not assume subtracting two SQL Server LSN representations produces the number of bytes between them.

## **3.4 PostgreSQL WAL LSN**

PostgreSQL represents WAL positions using `pg_lsn`.

Example:

```plaintext
0/16B6C50
```

The textual representation corresponds to a 64-bit WAL location expressed using hexadecimal components.

PostgreSQL provides supported arithmetic:

```sql
SELECT pg_wal_lsn_diff(
    '0/2000000'::pg_lsn,
    '0/1000000'::pg_lsn
);
```

Expected result:

```plaintext
16777216
```

That is 16 MiB.

An LSN alone does not establish compatible history after timeline divergence. Timeline and cluster identity must also be considered.

## **3.5 MySQL GTID**

A MySQL Global Transaction Identifier identifies a transaction rather than a byte position.

Traditional GTID representation:

```plaintext
source_uuid:transaction_number
```

Example:

```plaintext
aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:1-1000
```

This represents a set containing transactions 1 through 1000 for that source identifier.

GTID set operations support replication positioning and divergence investigation.

```sql
SELECT GTID_SUBSET(
    'aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:1-980',
    'aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:1-1000'
);
```

Expected result:

```plaintext
1
```

A GTID set is not necessarily a contiguous global sequence across all transaction origins.

## **3.6 Identifier comparison**

| Property                            | SQL Server LSN         | PostgreSQL LSN                         | MySQL GTID                       |
| ----------------------------------- | ---------------------- | -------------------------------------- | -------------------------------- |
| Represents                          | Log record position    | WAL byte position                      | Transaction identity             |
| Native byte-distance arithmetic     | No general subtraction | Yes                                    | No                               |
| Multiple history branches           | Recovery forks         | Timelines                              | Origin-specific transaction sets |
| Transaction completeness comparison | Log/recovery metadata  | WAL history and transaction boundaries | Set operations                   |
| Used for recovery                   | Yes                    | Yes                                    | Yes                              |
| Global business operation identity  | No                     | No                                     | No                               |

Financial applications still require their own stable operation identifiers.

## **3.7 Log sender architecture**

A replication sender typically performs some combination of:

1. Determine the receiver's requested starting position.
2. Locate the required log records.
3. Read from log buffers or durable log files.
4. Package records into transport messages.
5. Optionally compress and encrypt the transport.
6. Transmit batches.
7. Receive progress acknowledgments.
8. Adjust flow control and retention state.

The sender must distinguish a slow receiver from a disconnected receiver.

A reconnecting replica should resume from an appropriate verified position rather than blindly requesting the latest source position.

## **3.8 Log receiver architecture**

The receiver commonly maintains:

- Connection and authentication state.
- Incoming transport buffers.
- Received log position.
- Durable write position.
- Error and retry state.
- Feedback to the sender.
- Coordination with the replay subsystem.

Receiving data does not necessarily mean it has survived an operating-system or storage failure.

## **3.9 Transport protocols**

| Engine                         | Replication transport                                             |
| ------------------------------ | ----------------------------------------------------------------- |
| SQL Server Availability Groups | SQL Server database mirroring/HADR endpoint transport             |
| PostgreSQL                     | PostgreSQL replication protocol over its client/server connection |
| MySQL asynchronous replication | Binary log streaming protocol                                     |
| MySQL Group Replication        | Group communication and recovery mechanisms                       |

All can be affected by network RTT, throughput, packet loss, encryption overhead, connection interruptions and endpoint authentication.

## **3.10 Network flow control**

Consider a receiver that accepts log records at 300 MB/s but flushes them at only 100 MB/s.

Without bounded buffers:

\\[ MemoryGrowth=200\text{ MB/s} \\]

After one minute:

\\[ MemoryGrowth=12\text{ GB} \\]

A practical replication system needs backpressure.

\#chatgpt-mermaid-\_r_bcu\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bcu\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bcu\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bcu\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bcu\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bcu\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bcu\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bcu\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bcu\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bcu\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bcu\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bcu\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bcu\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bcu\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bcu\_ p{margin:0;}#chatgpt-mermaid-\_r_bcu\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bcu\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bcu\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bcu\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bcu\_ .label text,#chatgpt-mermaid-\_r_bcu\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bcu\_ .node rect,#chatgpt-mermaid-\_r_bcu\_ .node circle,#chatgpt-mermaid-\_r_bcu\_ .node ellipse,#chatgpt-mermaid-\_r_bcu\_ .node polygon,#chatgpt-mermaid-\_r_bcu\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_bcu\_ .rough-node .label text,#chatgpt-mermaid-\_r_bcu\_ .node .label text,#chatgpt-mermaid-\_r_bcu\_ .image-shape .label,#chatgpt-mermaid-\_r_bcu\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bcu\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bcu\_ .rough-node .label,#chatgpt-mermaid-\_r_bcu\_ .node .label,#chatgpt-mermaid-\_r_bcu\_ .image-shape .label,#chatgpt-mermaid-\_r_bcu\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bcu\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bcu\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bcu\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bcu\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_bcu\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_bcu\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bcu\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bcu\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bcu\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_bcu\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bcu\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bcu\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bcu\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bcu\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bcu\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bcu\_ .icon-shape,#chatgpt-mermaid-\_r_bcu\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bcu\_ .icon-shape p,#chatgpt-mermaid-\_r_bcu\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_bcu\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bcu\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bcu\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bcu\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bcu\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bcu\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bcu\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bcu\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bcu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bcu\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bcu\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bcu\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bcu\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bcu\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_bcu\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bcu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bcu\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bcu\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bcu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bcu\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bcu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bcu\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bcu\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bcu\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bcu\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bcu\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_bcu\_ .node rect,#chatgpt-mermaid-\_r_bcu\_ .node circle,#chatgpt-mermaid-\_r_bcu\_ .node ellipse,#chatgpt-mermaid-\_r_bcu\_ .node polygon,#chatgpt-mermaid-\_r_bcu\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bcu\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bcu\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bcu\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bcu\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bcu\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SenderBounded receive bufferDurable log writerReplayHigh-water markDurable progress

Backpressure can propagate toward the source, increasing queue lengths, log retention and potentially commit latency.

# **4. Replication acknowledgment and durability internals**

## **4.1 Asynchronous replication**

ReplicaPrimaryClientReplicaPrimaryClient#chatgpt-mermaid-\_r_bcv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bcv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bcv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bcv\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bcv\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bcv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bcv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bcv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bcv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bcv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bcv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bcv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bcv\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bcv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bcv\_ p{margin:0;}#chatgpt-mermaid-\_r_bcv\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_bcv\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bcv\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bcv\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_bcv\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bcv\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_bcv\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_bcv\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_bcv\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_bcv\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bcv\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_bcv\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_bcv\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_bcv\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_bcv\_ .labelText,#chatgpt-mermaid-\_r_bcv\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_bcv\_ .loopText,#chatgpt-mermaid-\_r_bcv\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_bcv\_ .sectionTitle,#chatgpt-mermaid-\_r_bcv\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_bcv\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_bcv\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bcv\_ .noteText,#chatgpt-mermaid-\_r_bcv\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_bcv\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_bcv\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_bcv\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_bcv\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_bcv\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_bcv\_ .actor-man circle,#chatgpt-mermaid-\_r_bcv\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_bcv\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bcv\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bcv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bcv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bcv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bcv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bcv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bcv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bcv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bcv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bcv\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_bcv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bcv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bcv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bcv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bcv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bcv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bcv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bcv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CommitLocal durable flushSuccessSend logRemote durable flushApply transaction

The primary does not wait for the remote replica before returning success.

Advantages:

- Lower commit latency.
- Less coupling to remote network availability.
- Suitable for distant regions and many read replicas.

Disadvantage: acknowledged transactions may be missing after loss of the source.

## **4.2 Synchronous replication**

Required replicaPrimaryClientRequired replicaPrimaryClient#chatgpt-mermaid-\_r_bd0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bd0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bd0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bd0\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bd0\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bd0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bd0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bd0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bd0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bd0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bd0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bd0\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bd0\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bd0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bd0\_ p{margin:0;}#chatgpt-mermaid-\_r_bd0\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_bd0\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bd0\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bd0\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_bd0\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bd0\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_bd0\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_bd0\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_bd0\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_bd0\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bd0\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_bd0\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_bd0\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_bd0\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_bd0\_ .labelText,#chatgpt-mermaid-\_r_bd0\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_bd0\_ .loopText,#chatgpt-mermaid-\_r_bd0\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_bd0\_ .sectionTitle,#chatgpt-mermaid-\_r_bd0\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_bd0\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_bd0\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bd0\_ .noteText,#chatgpt-mermaid-\_r_bd0\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_bd0\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_bd0\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_bd0\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_bd0\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_bd0\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_bd0\_ .actor-man circle,#chatgpt-mermaid-\_r_bd0\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_bd0\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bd0\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bd0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bd0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bd0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bd0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bd0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bd0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bd0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bd0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bd0\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_bd0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bd0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bd0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bd0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bd0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bd0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bd0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bd0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CommitLocal log flushSend transaction historyDurable flushDurable acknowledgmentSuccessReplay

The client waits until the configured remote acknowledgment requirement is satisfied.

This diagram represents remote-flush acknowledgment. Some engines and configurations support different boundaries.

Synchronous replication does not automatically guarantee:

- Replica read-after-write visibility.
- Availability during every network partition.
- Protection against shared storage or administrative failures.
- Zero data loss if failover selects an insufficiently synchronized replica.

## **4.3 Semi-synchronous replication**

Semi-synchronous replication occupies a middle ground.

In MySQL, the source can wait for acknowledgment that a replica has received and logged the required transaction events.

The replica does not need to have applied the transaction.

Depending on configuration and timeout behavior, the source may revert to asynchronous replication.

The protection level is therefore a runtime property, not simply a configuration checkbox.

## **4.4 Acknowledgment boundaries**

The meaning of durable depends on the storage stack correctly honoring flush requests and the assumed failure domain.

## **4.5 Quorum acknowledgment**

Suppose a primary has three eligible replicas.

Their durable acknowledgment latencies are:

```plaintext
Replica A:  2 ms
Replica B:  5 ms
Replica C: 40 ms
```

Ignoring other processing:

| Policy             | Remote acknowledgment latency |
| ------------------ | ----------------------------- |
| Any one replica    | 2 ms                          |
| Any two replicas   | 5 ms                          |
| All three replicas | 40 ms                         |

For a policy requiring any \\(k\\) replicas, acknowledgment latency is approximately the \\(k\\)-th smallest eligible response time.

However, acknowledgment quorum is not necessarily the same as a consensus quorum.

A system that waits for two replicas to flush data does not automatically implement safe leader election, log agreement or split-brain prevention.

## **4.6 Failure semantics**

| Failure point                                        | Possible outcome                                         |
| ---------------------------------------------------- | -------------------------------------------------------- |
| Before local commit                                  | Transaction may roll back                                |
| After local commit, before remote flush              | Async failover may lose transaction                      |
| After remote flush, before replay                    | Transaction may survive but remain temporarily invisible |
| After commit, before client response                 | Client outcome is ambiguous                              |
| After replica replay, before acknowledgment feedback | Source may underestimate replica progress                |

A payment application must handle ambiguous commit outcomes using durable operation identities, not uncontrolled retries.

# **5. Transaction ordering, dependency tracking and parallel apply**

## **5.1 Different meanings of transaction order**

Replication systems may distinguish:

- Transaction start order.
- Log-record generation order.
- Commit order.
- Transport order.
- Apply execution order.
- Apply commit order.
- Client-observed visibility order.

Consider:

```plaintext
T1 begins
T2 begins
T2 modifies account B
T1 modifies account A
T2 commits
T1 commits
```

Start order is T1, T2.

Commit order is T2, T1.

These are not interchangeable.

## **5.2 Serial replay**

A simple replica applies transactions one at a time.

```plaintext
T1 → T2 → T3 → T4 → T5
```

This provides straightforward ordering but may underutilize available CPU and storage resources.

## **5.3 Parallel replay**

Independent operations may execute concurrently.

Suppose:

| Transaction | Writes           |
| ----------- | ---------------- |
| T1          | Account A        |
| T2          | Account B        |
| T3          | Account A        |
| T4          | Account C        |
| T5          | Accounts A and B |

The relevant dependency graph is:

\#chatgpt-mermaid-\_r_be0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_be0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_be0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_be0\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_be0\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_be0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_be0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_be0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_be0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_be0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_be0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_be0\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_be0\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_be0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_be0\_ p{margin:0;}#chatgpt-mermaid-\_r_be0\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_be0\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_be0\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_be0\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_be0\_ .label text,#chatgpt-mermaid-\_r_be0\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_be0\_ .node rect,#chatgpt-mermaid-\_r_be0\_ .node circle,#chatgpt-mermaid-\_r_be0\_ .node ellipse,#chatgpt-mermaid-\_r_be0\_ .node polygon,#chatgpt-mermaid-\_r_be0\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_be0\_ .rough-node .label text,#chatgpt-mermaid-\_r_be0\_ .node .label text,#chatgpt-mermaid-\_r_be0\_ .image-shape .label,#chatgpt-mermaid-\_r_be0\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_be0\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_be0\_ .rough-node .label,#chatgpt-mermaid-\_r_be0\_ .node .label,#chatgpt-mermaid-\_r_be0\_ .image-shape .label,#chatgpt-mermaid-\_r_be0\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_be0\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_be0\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_be0\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_be0\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_be0\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_be0\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_be0\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_be0\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_be0\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_be0\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_be0\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_be0\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_be0\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_be0\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_be0\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_be0\_ .icon-shape,#chatgpt-mermaid-\_r_be0\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_be0\_ .icon-shape p,#chatgpt-mermaid-\_r_be0\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_be0\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_be0\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_be0\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_be0\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_be0\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_be0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_be0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_be0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_be0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_be0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_be0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_be0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_be0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_be0\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_be0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_be0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_be0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_be0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_be0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_be0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_be0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_be0\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_be0\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_be0\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_be0\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_be0\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_be0\_ .node rect,#chatgpt-mermaid-\_r_be0\_ .node circle,#chatgpt-mermaid-\_r_be0\_ .node ellipse,#chatgpt-mermaid-\_r_be0\_ .node polygon,#chatgpt-mermaid-\_r_be0\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_be0\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_be0\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_be0\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_be0\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_be0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}T1: AT3: AT5: A, BT2: BT4: C

T1, T2 and T4 can potentially execute concurrently.

T3 depends on T1.

T5 depends on earlier relevant modifications to both A and B.

This is a simplified write-dependency model. Real engines must also account for constraints, metadata, reads, transaction visibility and engine-specific ordering requirements.

## **5.4 Write-set dependency tracking**

A transaction's write set describes the logical records or conflict identifiers it modifies.

For transactions \\(T_i\\) and \\(T_j\\):

\\[ W_i\cap W_j\neq\varnothing \\]

indicates a potential write-write dependency.

Example:

\\[ W_1=\\{A,B\\} \\]

\\[ W_2=\\{C,D\\} \\]

\\[ W_3=\\{B,E\\} \\]

T1 and T2 have disjoint write sets.

T1 and T3 overlap on B.

Write-set independence alone is not sufficient to prove arbitrary SQL transactions can be safely reordered.

Foreign keys, unique indexes, predicates and schema changes can introduce additional dependencies.

## **5.5 Commit-order preservation**

A parallel apply system may execute T2 before T1 finishes but prevent T2 from becoming externally committed before T1.

### **Parallel execution with ordered commit**

ExecutionWaiting for earlier commit

A long-running earlier transaction can delay the visibility of many later transactions.

This is a form of head-of-line blocking.

## **5.6 Hot-key serialization**

Consider 10,000 transactions updating the same settlement account.

Even if the replica has 64 apply workers, the workload may remain largely serialized because the transactions conflict on the same record.

Contrast this with 10,000 independent account updates distributed across 10,000 accounts.

The second workload offers much more parallelism.

**Replication performance depends on workload dependency structure, not merely CPU count.**

## **5.7 Large transactions**

A transaction modifying five million rows can cause:

- Large transaction log generation.
- Long logical decoding duration.
- Large receive or relay-log queues.
- Replay worker monopolization.
- Commit-order stalls.
- Increased replication slot retention.
- Delayed downstream visibility.

Breaking bulk work into smaller transactions can improve operational behavior, but only when the application's atomicity requirements permit it.

Never split a financial transfer into independently committed debit and credit operations merely to reduce replication lag.

# **6. SQL Server replication internals**

## **6.1 SQL Server replication technology families**

SQL Server provides several technologies with different purposes.

| Technology                | Primary function                   |
| ------------------------- | ---------------------------------- |
| Availability Groups       | Database-level HA and DR           |
| Transactional replication | Logical data distribution          |
| Snapshot replication      | Point-in-time dataset distribution |
| Merge replication         | Distributed change synchronization |
| Change Data Capture       | Expose captured row changes        |
| Change Tracking           | Identify changed rows              |
| Log shipping              | Backup-based standby recovery      |

These technologies should not be treated as equivalent.

## **6.2 Availability Group log transport**

\#chatgpt-mermaid-\_r_beb\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_beb\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_beb\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_beb\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_beb\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_beb\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_beb\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_beb\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_beb\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_beb\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_beb\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_beb\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_beb\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_beb\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_beb\_ p{margin:0;}#chatgpt-mermaid-\_r_beb\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_beb\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_beb\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_beb\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_beb\_ .label text,#chatgpt-mermaid-\_r_beb\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_beb\_ .node rect,#chatgpt-mermaid-\_r_beb\_ .node circle,#chatgpt-mermaid-\_r_beb\_ .node ellipse,#chatgpt-mermaid-\_r_beb\_ .node polygon,#chatgpt-mermaid-\_r_beb\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_beb\_ .rough-node .label text,#chatgpt-mermaid-\_r_beb\_ .node .label text,#chatgpt-mermaid-\_r_beb\_ .image-shape .label,#chatgpt-mermaid-\_r_beb\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_beb\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_beb\_ .rough-node .label,#chatgpt-mermaid-\_r_beb\_ .node .label,#chatgpt-mermaid-\_r_beb\_ .image-shape .label,#chatgpt-mermaid-\_r_beb\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_beb\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_beb\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_beb\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_beb\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_beb\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_beb\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_beb\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_beb\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_beb\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_beb\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_beb\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_beb\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_beb\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_beb\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_beb\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_beb\_ .icon-shape,#chatgpt-mermaid-\_r_beb\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_beb\_ .icon-shape p,#chatgpt-mermaid-\_r_beb\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_beb\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_beb\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_beb\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_beb\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_beb\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_beb\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_beb\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_beb\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_beb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_beb\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_beb\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_beb\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_beb\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_beb\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_beb\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_beb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_beb\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_beb\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_beb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_beb\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_beb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_beb\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_beb\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_beb\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_beb\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_beb\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_beb\_ .node rect,#chatgpt-mermaid-\_r_beb\_ .node circle,#chatgpt-mermaid-\_r_beb\_ .node ellipse,#chatgpt-mermaid-\_r_beb\_ .node polygon,#chatgpt-mermaid-\_r_beb\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_beb\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_beb\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_beb\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_beb\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_beb\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}User transactionTransaction log generationPrimary log cache and flushLog captureHADR transportSecondary receiveSecondary log hardeningRedo subsystemSecondary database pagesAcknowledgment

Availability Groups replicate transaction log records.

The secondary hardens received log data and redoes the required changes.

A readable secondary can lag behind the primary even when synchronous commit protection is operating.

## **6.3 SQL Server log send queue**

The log send queue represents log data awaiting transmission to a secondary according to the relevant DMV semantics.

A growing queue can indicate:

- Network throughput shortage.
- Disconnected secondary.
- Transport flow control.
- Source scheduling pressure.
- Replication throughput below log generation.

It can also contribute to transaction log retention pressure.

## **6.4 SQL Server redo queue**

The redo queue represents hardened secondary log that has not yet been redone.

Potential causes include:

- Insufficient secondary CPU.
- Data-file storage latency.
- Redo dependency constraints.
- Resource competition from readable-secondary workloads.
- Blocking associated with secondary schema access.
- Large transactions or structural changes.

Parallel redo is available in supported SQL Server configurations, but the actual worker allocation and behavior depend on version and workload.

## **6.5 HADR diagnostics**

```sql
SELECT
    ag.name AS availability_group,
    ar.replica_server_name,
    DB_NAME(drs.database_id) AS database_name,

    drs.is_local,
    drs.is_primary_replica,
    drs.synchronization_state_desc,
    drs.synchronization_health_desc,

    drs.log_send_queue_size,
    drs.log_send_rate,

    drs.redo_queue_size,
    drs.redo_rate,

    drs.last_sent_lsn,
    drs.last_received_lsn,
    drs.last_hardened_lsn,
    drs.last_redone_lsn,

    drs.last_commit_time

FROM sys.dm_hadr_database_replica_states AS drs

JOIN sys.availability_replicas AS ar
    ON ar.replica_id = drs.replica_id

JOIN sys.availability_groups AS ag
    ON ag.group_id = ar.group_id;
```

Run diagnostics on the appropriate replica. Some values may be unavailable or delayed depending on locality and role.

## **6.6 Estimated replay duration**

```sql
SELECT
    DB_NAME(database_id) AS database_name,
    redo_queue_size,
    redo_rate,

    CAST(redo_queue_size AS decimal(19, 2))
        / NULLIF(redo_rate, 0)
        AS estimated_redo_seconds

FROM sys.dm_hadr_database_replica_states

WHERE is_local = 1;
```

This estimates how long the existing redo queue would take to drain at the reported rate, assuming no additional incoming work.

For a live primary, use net drain capacity when estimating catch-up.

## **6.7 SQL Server replication wait statistics**

```sql
SELECT
    wait_type,
    waiting_tasks_count,
    wait_time_ms,
    signal_wait_time_ms

FROM sys.dm_os_wait_stats

WHERE wait_type LIKE 'HADR%'
   OR wait_type IN (
       'WRITELOG',
       'REDO_THREAD_PENDING_WORK',
       'PARALLEL_REDO_WORKER_WAIT_WORK'
   )

ORDER BY wait_time_ms DESC;
```

Representative interpretations:

| Wait                             | Investigation                               |
| -------------------------------- | ------------------------------------------- |
| `HADR_SYNC_COMMIT`               | Required synchronous replica acknowledgment |
| `WRITELOG`                       | Transaction log flush latency               |
| `HADR_DATABASE_FLOW_CONTROL`     | Database-level transport flow control       |
| `HADR_TRANSPORT_FLOW_CONTROL`    | Transport flow control                      |
| `REDO_THREAD_PENDING_WORK`       | Redo worker waiting for work                |
| `PARALLEL_REDO_WORKER_WAIT_WORK` | Parallel redo worker waiting for work       |

Some waits are normal background or idle waits. A high cumulative wait value does not independently establish a performance defect.

Measure deltas over a representative workload interval.

## **6.8 Transaction log retention**

```sql
SELECT
    name,
    recovery_model_desc,
    log_reuse_wait_desc

FROM sys.databases

WHERE database_id > 4;
```

A log reuse wait of `AVAILABILITY_REPLICA` can indicate that availability replica progress is preventing log truncation.

Transactional replication or CDC can also affect log reuse through their capture requirements.

## **6.9 SQL Server transactional replication architecture**

Key components:

| Component             | Responsibility                                |
| --------------------- | --------------------------------------------- |
| Publisher             | Hosts published data                          |
| Publication           | Defines a replication collection              |
| Article               | Defines a replicated object                   |
| Log Reader Agent      | Reads eligible changes from the publisher log |
| Distributor           | Hosts replication distribution infrastructure |
| Distribution database | Stores replication commands and metadata      |
| Distribution Agent    | Delivers and applies changes                  |
| Subscriber            | Receives published changes                    |

Transactional replication is logical distribution, not a complete physical copy of the source database.

## **6.10 Transactional replication latency**

Latency can arise between:

```plaintext
Publisher commit
    ↓
Log Reader Agent capture
    ↓
Distribution database persistence
    ↓
Distribution Agent delivery
    ↓
Subscriber commit
```

Replication Monitor and tracer tokens can help distinguish publisher-to-distributor latency from distributor-to-subscriber latency.

Representative procedures include:

```sql
EXEC sys.sp_posttracertoken
    @publication = N'BankingPublication';
```

Use the appropriate replication monitoring procedures to retrieve tracer-token history and delivery latency.

## **6.11 Change Data Capture**

CDC exposes captured changes through change tables and supported query functions.

Example setup in a disposable database:

```sql
EXEC sys.sp_cdc_enable_db;
```

```sql
EXEC sys.sp_cdc_enable_table
    @source_schema = N'dbo',
    @source_name = N'accounts',
    @role_name = NULL,
    @supports_net_changes = 1;
```

CDC capture mechanisms process transaction log changes and maintain change records.

The exact capture-job implementation depends on the SQL Server or Azure deployment.

CDC does not automatically maintain a writable or failover-ready secondary database.

## **6.12 Availability Groups versus transactional replication versus CDC**

| Capability                          | AG                       | Transactional replication | CDC                     |
| ----------------------------------- | ------------------------ | ------------------------- | ----------------------- |
| Replicate database recovery history | Yes                      | No                        | No                      |
| Maintain subscriber tables          | Secondary database       | Yes                       | No automatic subscriber |
| Select specific tables              | Not ordinary AG behavior | Yes                       | Yes                     |
| Support database failover           | Yes                      | Not inherently            | No                      |
| Expose logical changes              | Not primary purpose      | Internally                | Yes                     |
| Application integration             | Limited                  | Yes                       | Yes                     |
| Data transformation                 | Limited                  | Configuration-dependent   | Downstream consumer     |

## **6.13 Readable secondary behavior**

SQL Server readable secondaries support read workloads under the engine's secondary visibility semantics.

A query may see a transactionally consistent but older database state.

Read-only routing can use an AG listener and appropriate connection settings:

```plaintext
Server=banking-ag.example.internal;
Database=Banking;
ApplicationIntent=ReadOnly;
MultiSubnetFailover=True;
Encrypt=True;
```

Read-only routing does not provide a per-request read-after-write consistency guarantee.

# **7. PostgreSQL replication internals**

## **7.1 Physical streaming replication**

PostgreSQL physical replication streams WAL records from a primary to a standby.

\#chatgpt-mermaid-\_r_bfu\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bfu\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bfu\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bfu\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bfu\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bfu\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bfu\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bfu\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bfu\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bfu\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bfu\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bfu\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bfu\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bfu\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bfu\_ p{margin:0;}#chatgpt-mermaid-\_r_bfu\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bfu\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bfu\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bfu\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bfu\_ .label text,#chatgpt-mermaid-\_r_bfu\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bfu\_ .node rect,#chatgpt-mermaid-\_r_bfu\_ .node circle,#chatgpt-mermaid-\_r_bfu\_ .node ellipse,#chatgpt-mermaid-\_r_bfu\_ .node polygon,#chatgpt-mermaid-\_r_bfu\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_bfu\_ .rough-node .label text,#chatgpt-mermaid-\_r_bfu\_ .node .label text,#chatgpt-mermaid-\_r_bfu\_ .image-shape .label,#chatgpt-mermaid-\_r_bfu\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bfu\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bfu\_ .rough-node .label,#chatgpt-mermaid-\_r_bfu\_ .node .label,#chatgpt-mermaid-\_r_bfu\_ .image-shape .label,#chatgpt-mermaid-\_r_bfu\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bfu\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bfu\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bfu\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bfu\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_bfu\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_bfu\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bfu\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bfu\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bfu\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_bfu\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bfu\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bfu\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bfu\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bfu\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bfu\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bfu\_ .icon-shape,#chatgpt-mermaid-\_r_bfu\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bfu\_ .icon-shape p,#chatgpt-mermaid-\_r_bfu\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_bfu\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bfu\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bfu\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bfu\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bfu\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bfu\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bfu\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bfu\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bfu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bfu\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bfu\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bfu\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bfu\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bfu\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_bfu\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bfu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bfu\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bfu\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bfu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bfu\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bfu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bfu\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bfu\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bfu\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bfu\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bfu\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_bfu\_ .node rect,#chatgpt-mermaid-\_r_bfu\_ .node circle,#chatgpt-mermaid-\_r_bfu\_ .node ellipse,#chatgpt-mermaid-\_r_bfu\_ .node polygon,#chatgpt-mermaid-\_r_bfu\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bfu\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bfu\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bfu\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bfu\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bfu\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}WAL insertionWAL buffersPrimary WAL filesWAL senderWAL receiverStandby WAL filesStartup recovery processStandby data files

The standby uses recovery machinery to reconstruct database state.

Physical replication ordinarily operates at cluster scope rather than individual table scope.

## **7.2 WAL sender and receiver**

The WAL sender is a source-side process responsible for replication communication.

The WAL receiver is a standby-side process that receives streamed WAL and writes it into the standby's WAL storage.

The startup/recovery process applies the WAL.

This separation allows transport and replay to progress independently.

## **7.3 PostgreSQL replication protocol**

Representative replication commands include:

```plaintext
IDENTIFY_SYSTEM
```

```plaintext
START_REPLICATION SLOT regional_dr PHYSICAL 0/3000000
```

These are replication-protocol commands, not ordinary application SQL statements.

The protocol supports streamed WAL data, keepalive messages and standby status updates.

Standby feedback can report write, flush and apply positions.

## **7.4 PostgreSQL replication diagnostics**

On the primary:

```sql
SELECT
    application_name,
    client_addr,
    state,
    sync_state,

    sent_lsn,
    write_lsn,
    flush_lsn,
    replay_lsn,

    pg_wal_lsn_diff(
        pg_current_wal_lsn(),
        sent_lsn
    ) AS send_gap_bytes,

    pg_wal_lsn_diff(
        sent_lsn,
        write_lsn
    ) AS transport_write_gap_bytes,

    pg_wal_lsn_diff(
        write_lsn,
        flush_lsn
    ) AS durability_gap_bytes,

    pg_wal_lsn_diff(
        flush_lsn,
        replay_lsn
    ) AS replay_gap_bytes,

    write_lag,
    flush_lag,
    replay_lag

FROM pg_stat_replication;
```

The lag interval columns describe observed acknowledgment timing, not a direct prediction of catch-up duration.

They may become null during idle periods.

## **7.5 Standby diagnostics**

```sql
SELECT
    pg_is_in_recovery(),

    pg_last_wal_receive_lsn(),

    pg_last_wal_replay_lsn(),

    pg_wal_lsn_diff(
        pg_last_wal_receive_lsn(),
        pg_last_wal_replay_lsn()
    ) AS receive_replay_gap_bytes,

    pg_last_xact_replay_timestamp();
```

An old last-replayed transaction timestamp can indicate inactivity rather than a replication fault.

Always correlate with source WAL activity.

## **7.6 Replication slots**

Replication slots retain required history for replication consumers.

Two important categories:

| Slot type | Purpose                                      |
| --------- | -------------------------------------------- |
| Physical  | Retain WAL required by physical standby      |
| Logical   | Retain WAL and related decoding requirements |

Create a physical replication slot:

```sql
SELECT *
FROM pg_create_physical_replication_slot(
    'regional_dr'
);
```

Inspect slots:

```sql
SELECT
    slot_name,
    slot_type,
    active,
    restart_lsn,
    confirmed_flush_lsn,
    xmin,
    catalog_xmin,

    pg_wal_lsn_diff(
        pg_current_wal_lsn(),
        restart_lsn
    ) AS retained_wal_bytes

FROM pg_replication_slots;
```

Some fields are applicable only to particular slot types.

## **7.7 WAL retention mathematics**

Suppose a logical replication consumer disconnects for six hours while the source generates 75 MB/s of WAL.

\\[ WAL\_{\text{retained}}=75\times6\times3600 \\]

\\[ WAL\_{\text{retained}}=1620000\text{ MB} \\]

Approximately 1.62 TB.

0 GB450 GB900 GB1.4K GB1.8K GB0123456

Replication slots can therefore convert a downstream outage into primary storage exhaustion.

`max_slot_wal_keep_size` can constrain certain retention behavior, but a replica or consumer may then lose the ability to resume from its previous position.

## **7.8 Synchronous replication settings**

```ini
synchronous_standby_names = 'ANY 2 (replica_a, replica_b, replica_c)'
```

This requests acknowledgment from any two of the listed synchronous standby candidates under the applicable commit configuration.

| `synchronous_commit` | Behavior                                  |
| -------------------- | ----------------------------------------- |
| `off`                | Does not wait for local durable flush     |
| `local`              | Waits for local durable flush             |
| `remote_write`       | Waits for required standby OS-level write |
| `on`                 | Waits for required standby durable flush  |
| `remote_apply`       | Waits for required standby replay         |

Remote guarantees depend on the synchronous standby configuration and the transaction's setting.

`remote_apply` can support stronger read-after-write behavior on the participating standby, but not arbitrary replicas or pre-existing old snapshots.

## **7.9 Hot standby conflicts**

A standby query may require an old row version that the primary has already removed through vacuum-related cleanup.

When the corresponding WAL record is replayed, the standby must resolve the conflict.

Possible outcomes include delayed replay or cancellation of the conflicting standby query.

```sql
SELECT *
FROM pg_stat_database_conflicts;
```

Relevant configuration includes:

```ini
max_standby_streaming_delay = '30s'
hot_standby_feedback = on
```

`hot_standby_feedback` can reduce certain cleanup conflicts, but may increase primary table bloat by delaying removal of old row versions.

This is a trade-off between replica query availability, replay freshness and primary storage efficiency.

## **7.10 Physical replay versus logical parallel apply**

Do not assume that PostgreSQL physical standby replay has the same parallel transaction-apply architecture as MySQL multithreaded logical replication.

Physical recovery processes WAL in its required recovery order. I/O prefetch and other recovery optimizations may improve throughput.

PostgreSQL logical replication has separate mechanisms for logical apply workers, table synchronization and supported parallel application of streamed transactions.

## **7.11 Logical decoding**

Logical decoding transforms WAL into logical transaction changes.

\#chatgpt-mermaid-\_r_bhl\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bhl\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bhl\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bhl\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bhl\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bhl\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bhl\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bhl\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bhl\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bhl\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bhl\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bhl\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bhl\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bhl\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bhl\_ p{margin:0;}#chatgpt-mermaid-\_r_bhl\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bhl\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bhl\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bhl\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bhl\_ .label text,#chatgpt-mermaid-\_r_bhl\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bhl\_ .node rect,#chatgpt-mermaid-\_r_bhl\_ .node circle,#chatgpt-mermaid-\_r_bhl\_ .node ellipse,#chatgpt-mermaid-\_r_bhl\_ .node polygon,#chatgpt-mermaid-\_r_bhl\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_bhl\_ .rough-node .label text,#chatgpt-mermaid-\_r_bhl\_ .node .label text,#chatgpt-mermaid-\_r_bhl\_ .image-shape .label,#chatgpt-mermaid-\_r_bhl\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bhl\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bhl\_ .rough-node .label,#chatgpt-mermaid-\_r_bhl\_ .node .label,#chatgpt-mermaid-\_r_bhl\_ .image-shape .label,#chatgpt-mermaid-\_r_bhl\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bhl\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bhl\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bhl\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bhl\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_bhl\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_bhl\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bhl\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bhl\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bhl\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_bhl\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bhl\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bhl\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bhl\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bhl\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bhl\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bhl\_ .icon-shape,#chatgpt-mermaid-\_r_bhl\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bhl\_ .icon-shape p,#chatgpt-mermaid-\_r_bhl\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_bhl\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bhl\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bhl\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bhl\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bhl\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bhl\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bhl\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bhl\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bhl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bhl\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bhl\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bhl\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bhl\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bhl\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_bhl\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bhl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bhl\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bhl\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bhl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bhl\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bhl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bhl\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bhl\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bhl\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bhl\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bhl\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_bhl\_ .node rect,#chatgpt-mermaid-\_r_bhl\_ .node circle,#chatgpt-mermaid-\_r_bhl\_ .node ellipse,#chatgpt-mermaid-\_r_bhl\_ .node polygon,#chatgpt-mermaid-\_r_bhl\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bhl\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bhl\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bhl\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bhl\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bhl\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Physical WAL recordsLogical decodingTransaction reconstructionReorder bufferOutput pluginReplication protocolLogical consumer

The decoder must reconstruct transaction boundaries, catalog information and row changes from physical history.

Large transactions can require substantial decoding memory or spill processing.

Relevant configuration includes `logical_decoding_work_mem`.

## **7.12 Publications and subscriptions**

On the publisher:

```sql
CREATE PUBLICATION banking_publication
FOR TABLE accounts, ledger_entries;
```

On the subscriber, after creating compatible tables:

```sql
CREATE SUBSCRIPTION banking_subscription

CONNECTION
'host=publisher.example.internal
 dbname=banking
 user=replicator
 sslmode=verify-full'

PUBLICATION banking_publication;
```

Authentication credentials should be managed securely.

A typical initial synchronization involves copying existing table data and coordinating subsequent logical changes.

## **7.13 Replica identity**

Logical replication needs an appropriate way to identify rows affected by updates and deletes.

A primary key commonly provides the default replica identity.

```sql
ALTER TABLE accounts
REPLICA IDENTITY DEFAULT;
```

An alternative:

```sql
ALTER TABLE accounts
REPLICA IDENTITY FULL;
```

`FULL` can increase logical replication volume and subscriber lookup cost because additional old-row information is transmitted.

Use an appropriate stable key where possible.

## **7.14 Logical replication limitations**

Important considerations include:

| Area                    | Concern                                                                                |
| ----------------------- | -------------------------------------------------------------------------------------- |
| DDL                     | Ordinary logical replication does not automatically replicate arbitrary schema changes |
| Sequences               | Sequence state requires separate handling                                              |
| Initial copy            | Can consume significant network and storage resources                                  |
| Constraints             | Subscriber changes may fail                                                            |
| Local subscriber writes | Can cause conflicts or divergence                                                      |
| Large transactions      | Decoding and apply pressure                                                            |
| Replication origins     | Required for tracking replicated transaction origin                                    |
| Failover slots          | Require supported configuration and synchronization                                    |

Logical replication is useful for version upgrades and migrations, but it is not automatically a complete cluster failover mechanism.

## **7.15 Logical replication monitoring**

```sql
SELECT *
FROM pg_stat_subscription;
```

```sql
SELECT *
FROM pg_stat_subscription_stats;
```

```sql
SELECT *
FROM pg_replication_origin_status;
```

These views expose subscription workers, progress, error statistics and replication-origin state according to the deployed version.

## **7.16 Replication origins**

Replication origins help identify the source of replicated transactions and track replay progress.

They are useful for:

- Avoiding replication loops in supported topologies.
- Tracking remote transaction progress.
- Maintaining logical replication metadata.
- Distinguishing local and replicated changes.

They do not independently resolve conflicting business updates.

# **8. MySQL InnoDB replication internals**

## **8.1 InnoDB redo log versus binary log**

This distinction is fundamental.

| Property                           | InnoDB redo log                  | MySQL binary log               |
| ---------------------------------- | -------------------------------- | ------------------------------ |
| Layer                              | Storage engine                   | MySQL server                   |
| Primary purpose                    | Crash recovery                   | Replication and PITR           |
| Change representation              | Storage-engine changes           | Logical replication events     |
| Used by ordinary MySQL replication | Not directly                     | Yes                            |
| Transaction coordination           | InnoDB durability                | Coordinated with engine commit |
| Retention                          | Recovery/checkpoint requirements | Configured history retention   |

Ordinary MySQL replication does not stream InnoDB redo records directly to another InnoDB instance.

It primarily uses binary log events.

## **8.2 Binary log commit coordination**

MySQL must coordinate storage-engine transaction commit with binary log persistence.

A simplified internal two-phase commit model:

\#chatgpt-mermaid-\_r_bip\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bip\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bip\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bip\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bip\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bip\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bip\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bip\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bip\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bip\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bip\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bip\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bip\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bip\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bip\_ p{margin:0;}#chatgpt-mermaid-\_r_bip\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bip\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bip\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bip\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bip\_ .label text,#chatgpt-mermaid-\_r_bip\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bip\_ .node rect,#chatgpt-mermaid-\_r_bip\_ .node circle,#chatgpt-mermaid-\_r_bip\_ .node ellipse,#chatgpt-mermaid-\_r_bip\_ .node polygon,#chatgpt-mermaid-\_r_bip\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_bip\_ .rough-node .label text,#chatgpt-mermaid-\_r_bip\_ .node .label text,#chatgpt-mermaid-\_r_bip\_ .image-shape .label,#chatgpt-mermaid-\_r_bip\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bip\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bip\_ .rough-node .label,#chatgpt-mermaid-\_r_bip\_ .node .label,#chatgpt-mermaid-\_r_bip\_ .image-shape .label,#chatgpt-mermaid-\_r_bip\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bip\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bip\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bip\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bip\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_bip\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_bip\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bip\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bip\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bip\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_bip\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bip\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bip\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bip\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bip\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bip\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bip\_ .icon-shape,#chatgpt-mermaid-\_r_bip\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bip\_ .icon-shape p,#chatgpt-mermaid-\_r_bip\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_bip\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bip\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bip\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bip\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bip\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bip\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bip\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bip\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bip\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bip\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bip\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bip\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bip\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bip\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_bip\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bip\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bip\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bip\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bip\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bip\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bip\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bip\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bip\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bip\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bip\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bip\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_bip\_ .node rect,#chatgpt-mermaid-\_r_bip\_ .node circle,#chatgpt-mermaid-\_r_bip\_ .node ellipse,#chatgpt-mermaid-\_r_bip\_ .node polygon,#chatgpt-mermaid-\_r_bip\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bip\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bip\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bip\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bip\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bip\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transaction ready to commitPrepare InnoDB transactionWrite binary log eventsBinary log durabilityboundaryCommit InnoDB transactionClient acknowledgment

Group commit and crash recovery coordinate these stages to maintain consistency between storage-engine state and binary log history.

This is a conceptual model, not a complete representation of every internal commit path.

## **8.3 Durability configuration**

Common production settings for strong local durability are:

```ini
innodb_flush_log_at_trx_commit = 1
sync_binlog = 1
```

These settings are intended to make transaction redo and binary log durability stronger at commit boundaries.

Actual durability still depends on the operating system, filesystem, storage hardware and supported failure assumptions.

Relaxing either setting can improve some workloads but changes crash-loss exposure.

## **8.4 Binary log formats**

Historically, MySQL supports statement-based, row-based and mixed logging formats.

| Format    | Behavior                                               |
| --------- | ------------------------------------------------------ |
| Statement | Log SQL instructions                                   |
| Row       | Log affected row changes                               |
| Mixed     | Choose statement or row logging under applicable rules |

Row-based logging is the modern default and preferred basis for most replication architectures.

Configuration availability and deprecation status must be checked for the deployed MySQL version.

## **8.5 Row image**

Representative configuration:

```ini
binlog_row_image = FULL
```

Alternative:

```ini
binlog_row_image = MINIMAL
```

A full row image can be useful for downstream change consumers that require complete before/after information.

Minimal row images can reduce replication volume but may not satisfy every CDC or audit integration requirement.

## **8.6 MySQL replication pipeline**

\#chatgpt-mermaid-\_r_bj6\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bj6\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bj6\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bj6\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bj6\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bj6\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bj6\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bj6\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bj6\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bj6\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bj6\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bj6\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bj6\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bj6\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bj6\_ p{margin:0;}#chatgpt-mermaid-\_r_bj6\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bj6\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bj6\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bj6\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bj6\_ .label text,#chatgpt-mermaid-\_r_bj6\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bj6\_ .node rect,#chatgpt-mermaid-\_r_bj6\_ .node circle,#chatgpt-mermaid-\_r_bj6\_ .node ellipse,#chatgpt-mermaid-\_r_bj6\_ .node polygon,#chatgpt-mermaid-\_r_bj6\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_bj6\_ .rough-node .label text,#chatgpt-mermaid-\_r_bj6\_ .node .label text,#chatgpt-mermaid-\_r_bj6\_ .image-shape .label,#chatgpt-mermaid-\_r_bj6\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bj6\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bj6\_ .rough-node .label,#chatgpt-mermaid-\_r_bj6\_ .node .label,#chatgpt-mermaid-\_r_bj6\_ .image-shape .label,#chatgpt-mermaid-\_r_bj6\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bj6\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bj6\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bj6\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bj6\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_bj6\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_bj6\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bj6\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bj6\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bj6\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_bj6\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bj6\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bj6\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bj6\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bj6\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bj6\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bj6\_ .icon-shape,#chatgpt-mermaid-\_r_bj6\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bj6\_ .icon-shape p,#chatgpt-mermaid-\_r_bj6\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_bj6\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bj6\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bj6\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bj6\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bj6\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bj6\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bj6\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bj6\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bj6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bj6\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bj6\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bj6\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bj6\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bj6\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_bj6\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bj6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bj6\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bj6\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bj6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bj6\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bj6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bj6\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bj6\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bj6\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bj6\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bj6\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_bj6\_ .node rect,#chatgpt-mermaid-\_r_bj6\_ .node circle,#chatgpt-mermaid-\_r_bj6\_ .node ellipse,#chatgpt-mermaid-\_r_bj6\_ .node polygon,#chatgpt-mermaid-\_r_bj6\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bj6\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bj6\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bj6\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bj6\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bj6\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}InnoDB transactionBinary logBinlog dump threadReplica receiverRelay logApply coordinatorWorker 1Worker 2Worker NReplica commit

The relay log is a local copy of received replication events.

It decouples source transport from replica application.

## **8.7 GTID-based automatic positioning**

Representative MySQL 8.4 replication configuration:

```sql
CHANGE REPLICATION SOURCE TO

    SOURCE_HOST = 'mysql-primary.example.internal',

    SOURCE_PORT = 3306,

    SOURCE_USER = 'replicator',

    SOURCE_AUTO_POSITION = 1,

    SOURCE_SSL = 1,

    SOURCE_SSL_VERIFY_SERVER_CERT = 1;
```

```sql
START REPLICA;
```

Additional authentication and certificate configuration is required.

GTID-based positioning allows the source and replica to identify missing transactions using transaction identities rather than manually selecting binary log file positions.

Required history must still be available.

## **8.8 GTID set comparison**

Suppose:

```plaintext
Source:
aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:1-1000

Replica:
aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:1-950
```

Missing history:

```sql
SELECT GTID_SUBTRACT(
    'aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:1-1000',
    'aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:1-950'
);
```

Expected:

```plaintext
aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:951-1000
```

Now suppose the replica also contains:

```plaintext
bbbbbbbb-bbbb-bbbb-bbbb-bbbbbbbbbbbb:1-3
```

These replica-only transactions require investigation.

They may be legitimate topology history or errant transactions.

## **8.9 Multithreaded replica appliers**

MySQL supports parallel replica application through a coordinator and multiple worker threads.

Representative configuration:

```ini
replica_parallel_workers = 8
replica_preserve_commit_order = ON
```

The actual degree of parallelism depends on transaction dependency information and workload structure.

More workers can increase:

- CPU consumption.
- Memory usage.
- Lock contention.
- Storage concurrency.
- Commit-order waiting.

## **8.10 Logical clock and dependency metadata**

MySQL binary log transaction metadata can describe dependency relationships using logical timestamps such as sequence numbers and last-committed information.

Illustrative representation:

| Transaction | Sequence number | Last committed |
| ----------- | --------------- | -------------- |
| T1          | 1               | 0              |
| T2          | 2               | 0              |
| T3          | 3               | 0              |
| T4          | 4               | 3              |
| T5          | 5               | 3              |

T1, T2 and T3 may be eligible for overlapping application under the relevant dependency rules.

T4 and T5 depend on progress through the preceding dependency boundary.

The exact dependency-generation algorithms and configuration knobs vary by MySQL version.

## **8.11 Replica monitoring**

```sql
SHOW REPLICA STATUS\G
```

Important fields:

| Field                   | Meaning                          |
| ----------------------- | -------------------------------- |
| `Replica_IO_Running`    | Receiver status                  |
| `Replica_SQL_Running`   | Applier status                   |
| `Retrieved_Gtid_Set`    | Retrieved transaction identities |
| `Executed_Gtid_Set`     | Executed transaction identities  |
| `Relay_Log_Space`       | Relay-log storage usage          |
| `Seconds_Behind_Source` | Approximate lag indicator        |
| `Last_IO_Error`         | Receiver error                   |
| `Last_SQL_Error`        | Apply error                      |

A receiver can be healthy while the applier is stopped.

A reported lag of zero is not sufficient evidence of complete source history.

## **8.12 Worker-level diagnostics**

```sql
SELECT
    CHANNEL_NAME,
    WORKER_ID,
    SERVICE_STATE,

    LAST_APPLIED_TRANSACTION,
    APPLYING_TRANSACTION,

    LAST_ERROR_NUMBER,
    LAST_ERROR_MESSAGE

FROM performance_schema
    .replication_applier_status_by_worker;
```

Coordinator diagnostics:

```sql
SELECT *
FROM performance_schema
    .replication_applier_status_by_coordinator;
```

Connection diagnostics:

```sql
SELECT
    CHANNEL_NAME,
    SERVICE_STATE,
    RECEIVED_TRANSACTION_SET,
    LAST_ERROR_NUMBER,
    LAST_ERROR_MESSAGE

FROM performance_schema
    .replication_connection_status;
```

These surfaces help distinguish transport failure, worker failure and apply backlog.

## **8.13 Waiting for GTID visibility**

MySQL provides a function for waiting until a GTID set has been executed locally.

```sql
SELECT WAIT_FOR_EXECUTED_GTID_SET(
    'aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:1001',
    2
);
```

A successful wait indicates the requested GTID set is included in the server's executed history.

The application must still use an appropriate transaction snapshot and verify compatible topology history.

## **8.14 Semi-synchronous monitoring**

```sql
SHOW GLOBAL STATUS
LIKE 'Rpl_semi_sync%';
```

Monitor whether semi-synchronous protection is active, how many transactions are acknowledged under it and whether timeout fallback has occurred.

Do not rely solely on plugin installation status.

## **8.15 Group Replication**

Group Replication introduces coordinated group membership, transaction dissemination and certification.

\#chatgpt-mermaid-\_r_blg\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_blg\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_blg\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_blg\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_blg\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_blg\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_blg\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_blg\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_blg\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_blg\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_blg\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_blg\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_blg\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_blg\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_blg\_ p{margin:0;}#chatgpt-mermaid-\_r_blg\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_blg\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_blg\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_blg\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_blg\_ .label text,#chatgpt-mermaid-\_r_blg\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_blg\_ .node rect,#chatgpt-mermaid-\_r_blg\_ .node circle,#chatgpt-mermaid-\_r_blg\_ .node ellipse,#chatgpt-mermaid-\_r_blg\_ .node polygon,#chatgpt-mermaid-\_r_blg\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_blg\_ .rough-node .label text,#chatgpt-mermaid-\_r_blg\_ .node .label text,#chatgpt-mermaid-\_r_blg\_ .image-shape .label,#chatgpt-mermaid-\_r_blg\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_blg\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_blg\_ .rough-node .label,#chatgpt-mermaid-\_r_blg\_ .node .label,#chatgpt-mermaid-\_r_blg\_ .image-shape .label,#chatgpt-mermaid-\_r_blg\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_blg\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_blg\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_blg\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_blg\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_blg\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_blg\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_blg\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_blg\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_blg\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_blg\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_blg\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_blg\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_blg\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_blg\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_blg\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_blg\_ .icon-shape,#chatgpt-mermaid-\_r_blg\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_blg\_ .icon-shape p,#chatgpt-mermaid-\_r_blg\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_blg\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_blg\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_blg\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_blg\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_blg\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_blg\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_blg\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_blg\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_blg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_blg\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_blg\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_blg\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_blg\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_blg\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_blg\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_blg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_blg\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_blg\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_blg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_blg\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_blg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_blg\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_blg\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_blg\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_blg\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_blg\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_blg\_ .node rect,#chatgpt-mermaid-\_r_blg\_ .node circle,#chatgpt-mermaid-\_r_blg\_ .node ellipse,#chatgpt-mermaid-\_r_blg\_ .node polygon,#chatgpt-mermaid-\_r_blg\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_blg\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_blg\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_blg\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_blg\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_blg\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transaction executionWrite-set extractionGroup communicationGlobal ordering andcertificationAccepted transactionConflicting transactionrejectedMember apply queues

Certification helps detect conflicting concurrent transactions under the supported Group Replication model.

Group Replication can operate in single-primary or supported multi-primary modes.

It is not a general solution for every business-level invariant involving external systems.

## **8.16 Group Replication consistency levels**

MySQL Group Replication supports consistency settings including:

| Level                        | General intent                                             |
| ---------------------------- | ---------------------------------------------------------- |
| `EVENTUAL`                   | Permit eventual visibility                                 |
| `BEFORE_ON_PRIMARY_FAILOVER` | Protect visibility during primary transition               |
| `BEFORE`                     | Wait for required preceding transactions before execution  |
| `AFTER`                      | Wait for relevant transaction application on other members |
| `BEFORE_AND_AFTER`           | Combine before and after requirements                      |

These settings introduce different latency and availability trade-offs.

The exact guarantees should be evaluated against the transaction type and deployed configuration.

## **8.17 Group Replication flow control**

If one group member applies transactions much more slowly than other members, its queues can grow.

Flow control can throttle transaction processing to prevent excessive divergence in member progress.

```sql
SELECT *
FROM performance_schema
    .replication_group_member_stats;
```

Investigate transaction certification queues, remote apply queues and conflict statistics.

## **8.18 ClusterSet internals**

InnoDB ClusterSet combines multiple InnoDB Clusters through asynchronous inter-cluster replication.

\#chatgpt-mermaid-\_r_bls\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bls\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bls\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bls\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bls\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bls\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bls\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bls\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bls\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bls\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bls\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bls\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bls\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bls\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bls\_ p{margin:0;}#chatgpt-mermaid-\_r_bls\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bls\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bls\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bls\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bls\_ .label text,#chatgpt-mermaid-\_r_bls\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bls\_ .node rect,#chatgpt-mermaid-\_r_bls\_ .node circle,#chatgpt-mermaid-\_r_bls\_ .node ellipse,#chatgpt-mermaid-\_r_bls\_ .node polygon,#chatgpt-mermaid-\_r_bls\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_bls\_ .rough-node .label text,#chatgpt-mermaid-\_r_bls\_ .node .label text,#chatgpt-mermaid-\_r_bls\_ .image-shape .label,#chatgpt-mermaid-\_r_bls\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bls\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bls\_ .rough-node .label,#chatgpt-mermaid-\_r_bls\_ .node .label,#chatgpt-mermaid-\_r_bls\_ .image-shape .label,#chatgpt-mermaid-\_r_bls\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bls\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bls\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bls\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bls\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_bls\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_bls\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bls\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bls\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bls\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_bls\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bls\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bls\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bls\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bls\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bls\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bls\_ .icon-shape,#chatgpt-mermaid-\_r_bls\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bls\_ .icon-shape p,#chatgpt-mermaid-\_r_bls\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_bls\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bls\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bls\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bls\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bls\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bls\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bls\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bls\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bls\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bls\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bls\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bls\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bls\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bls\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_bls\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bls\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bls\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bls\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bls\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bls\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bls\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bls\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bls\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bls\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bls\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bls\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_bls\_ .node rect,#chatgpt-mermaid-\_r_bls\_ .node circle,#chatgpt-mermaid-\_r_bls\_ .node ellipse,#chatgpt-mermaid-\_r_bls\_ .node polygon,#chatgpt-mermaid-\_r_bls\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bls\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bls\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bls\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bls\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bls\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Region B clusterRegion A clusterReplica cluster primaryMember 2Member 3PrimaryMember 2Member 3Async ClusterSet channel

Local Group Replication coordination and regional asynchronous replication provide different guarantees.

A locally certified transaction can still be missing from the remote cluster after a regional disaster.

This is the architectural connection to Lesson 36.

# **9. Replica consistency and application read routing**

## **9.1 Eventual consistency**

A replica is eventually consistent if, under the relevant assumptions, it converges toward source state when updates cease and replication completes.

Eventual consistency does not establish how long convergence will take.

It also does not guarantee that consecutive application reads will observe increasingly recent state.

## **9.2 Read-after-write consistency**

Consider a customer transferring SGD 500.

```plaintext
Primary before transfer:  SGD 2,000
Primary after transfer:   SGD 1,500
Replica before replay:    SGD 2,000
```

If the application reads from a lagging replica immediately after commit, the customer may see the old balance.

## **9.3 Monotonic reads**

Monotonic reads require that a client's later reads do not move backward in observed history.

Suppose:

```plaintext
Replica A applied position: 1050
Replica B applied position: 1010
```

A client reads from A, then B.

The second read may observe an older state than the first.

A load balancer distributing requests purely by round-robin can violate monotonic-read expectations.

## **9.4 Causal consistency**

If operation B causally depends on operation A, an observer should not see B without the required preceding effect of A.

For example:

```plaintext
A: Create beneficiary
B: Submit payment to beneficiary
```

A downstream application observing the payment but not the beneficiary may encounter an invalid business view.

Causal consistency across multiple databases or services requires dependency tracking beyond a single database replica position.

## **9.5 Consistency guarantee hierarchy**

| Guarantee          | Meaning                                                  |
| ------------------ | -------------------------------------------------------- |
| Eventual           | Replicas converge under appropriate conditions           |
| Read-your-writes   | Client observes its own completed writes                 |
| Monotonic reads    | Client does not move backward in observed history        |
| Monotonic writes   | Client's writes respect required session order           |
| Causal consistency | Causally related operations are observed in order        |
| Linearizability    | Operations appear to occur atomically in real-time order |

These guarantees concern different aspects of system behavior. They are not all interchangeable with SQL transaction isolation levels.

## **9.6 Replication progress tokens**

A useful application-level approach is to associate a completed write with a replication progress token.

Conceptually:

```json
{
  "history": "banking-primary-epoch-42",
  "position": 1050
}
```

A subsequent read can use a replica only if:

\\[ L\_{\text{replica applied}}\geq L\_{\text{required}} \\]

and the replica's history is compatible with the token.

The token must correspond to the required committed operation, not merely an arbitrary sampled log position.

## **9.7 Replica routing algorithm**

\#chatgpt-mermaid-\_r_bml\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bml\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bml\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bml\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bml\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bml\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bml\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bml\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bml\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bml\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bml\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bml\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bml\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bml\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bml\_ p{margin:0;}#chatgpt-mermaid-\_r_bml\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bml\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bml\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bml\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bml\_ .label text,#chatgpt-mermaid-\_r_bml\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bml\_ .node rect,#chatgpt-mermaid-\_r_bml\_ .node circle,#chatgpt-mermaid-\_r_bml\_ .node ellipse,#chatgpt-mermaid-\_r_bml\_ .node polygon,#chatgpt-mermaid-\_r_bml\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_bml\_ .rough-node .label text,#chatgpt-mermaid-\_r_bml\_ .node .label text,#chatgpt-mermaid-\_r_bml\_ .image-shape .label,#chatgpt-mermaid-\_r_bml\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bml\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bml\_ .rough-node .label,#chatgpt-mermaid-\_r_bml\_ .node .label,#chatgpt-mermaid-\_r_bml\_ .image-shape .label,#chatgpt-mermaid-\_r_bml\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bml\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bml\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bml\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bml\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_bml\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_bml\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bml\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bml\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bml\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_bml\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bml\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bml\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bml\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bml\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bml\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bml\_ .icon-shape,#chatgpt-mermaid-\_r_bml\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bml\_ .icon-shape p,#chatgpt-mermaid-\_r_bml\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_bml\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bml\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bml\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bml\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bml\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bml\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bml\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bml\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bml\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bml\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bml\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bml\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bml\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bml\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_bml\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bml\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bml\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bml\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bml\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bml\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bml\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bml\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bml\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bml\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bml\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bml\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_bml\_ .node rect,#chatgpt-mermaid-\_r_bml\_ .node circle,#chatgpt-mermaid-\_r_bml\_ .node ellipse,#chatgpt-mermaid-\_r_bml\_ .node polygon,#chatgpt-mermaid-\_r_bml\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bml\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bml\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bml\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bml\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bml\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Read requestConsistency required?Select healthy replicaInspect required tokenCompatible replica caughtup?Read from eligible replicaBounded waitCaught up?Fallback to primary or failexplicitlyEventualRead after writeYesNoYesNo

A bounded wait prevents an indefinitely stale replica from blocking a customer request forever.

## **9.8 Python routing example**

```python
def select_replica(replicas, history, token):
    eligible = [
        replica
        for replica in replicas
        if replica.eligible(history, token)
    ]

    if not eligible:
        return None  # Caller selects primary or waits.

    return max(
        eligible,
        key=lambda replica: replica.applied
    )
```

This example uses the BankDBRE model introduced later.

Production routing should additionally consider latency, capacity, health, failure domains and freshness requirements.

## **9.9 Banking read-routing policy**

| Workload                        | Proposed consistency policy              |
| ------------------------------- | ---------------------------------------- |
| Payment authorization           | Authoritative transaction processing     |
| Available balance validation    | Primary or equivalently strong authority |
| Immediate payment confirmation  | Read-your-writes                         |
| Customer transaction history    | Monotonic/session consistency            |
| Historical statement generation | Bounded staleness or defined snapshot    |
| Fraud decisioning               | Explicit freshness requirement           |
| Regulatory reporting            | Verified completeness and cutoff         |
| Product catalog                 | Eventual consistency often acceptable    |
| Historical analytics            | Replica or analytical platform           |

A stale read must not become the sole authorization basis for an irreversible financial operation.

# **10. Replication divergence, conflicts and recovery**

## **10.1 What is replication divergence?**

Divergence occurs when two database histories or states no longer correspond as required by the replication topology.

Common causes include:

- Forced failover with missing history.
- Unauthorized writes to a replica.
- Multi-primary conflicts.
- Skipped replication errors.
- Inconsistent schemas.
- Incorrect initial seeding.
- Corruption.
- Incorrect filtering.
- Replication loops.
- Operational mistakes.

## **10.2 Divergent history**

After histories diverge, a larger numerical position does not necessarily represent a more complete or authoritative database.

## **10.3 Logical apply conflicts**

Examples:

| Conflict                    | Possible cause                                       |
| --------------------------- | ---------------------------------------------------- |
| Duplicate primary key       | Subscriber local write or inconsistent initial state |
| Missing target row          | Previous missing or filtered change                  |
| Unique constraint violation | Conflicting values                                   |
| Foreign key violation       | Dependency or schema mismatch                        |
| Datatype conversion failure | Incompatible schema                                  |
| Permission failure          | Subscriber authorization change                      |

Blindly skipping a failed transaction can create persistent divergence.

For financial data, skipping a transaction may remove one or more required accounting effects.

## **10.4 Errant transactions**

In MySQL, an errant transaction is commonly understood as a transaction executed on a server that does not belong to the expected authoritative history for its topology.

GTID set differences help identify candidates.

```sql
SELECT GTID_SUBTRACT(
    @replica_executed,
    @authoritative_executed
) AS replica_only_gtids;
```

Before remediation, establish whether the transactions are truly unauthorized, whether they produced external effects and whether they must be preserved for investigation.

## **10.5 Replication checksums**

Checksums can operate at different levels.

| Level                      | Detects                                     |
| -------------------------- | ------------------------------------------- |
| Transport checksum         | Transmission corruption                     |
| Log-record checksum        | Corrupted log records                       |
| Page checksum              | Certain physical page corruption            |
| Table checksum             | Differences in selected table contents      |
| Transaction payload digest | Differences in logical transaction evidence |
| Financial reconciliation   | Missing or inconsistent business effects    |

A healthy transport checksum does not prove that the source and replica contain equivalent business data.

## **10.6 Canonical row hashing**

A simple Python example:

```python
import hashlib
import json


def row_digest(row):
    payload = json.dumps(
        row,
        sort_keys=True,
        separators=(",", ":"),
        ensure_ascii=False,
        allow_nan=False
    ).encode("utf-8")

    return hashlib.sha256(payload).hexdigest()
```

For production cross-engine comparison, define canonical representations for:

- Decimal precision.
- Currency amounts.
- Timestamps and time zones.
- NULL values.
- Unicode normalization.
- Binary values.
- Column ordering.
- Schema versions.

The example alone is not a complete cross-engine canonicalization standard.

## **10.7 Chunked verification**

Hashing a multi-terabyte table in one operation can be expensive.

Instead, partition the verification workload into stable key ranges.

```plaintext
Chunk 1: account_id 1–100,000
Chunk 2: account_id 100,001–200,000
Chunk 3: account_id 200,001–300,000
```

For each chunk, collect:

```plaintext
Snapshot or consistency boundary
Row count
Canonical row digest aggregate
Minimum and maximum key
Financial control totals
```

Compare equivalent logical snapshots.

Comparing a live source with a lagging replica at different transaction boundaries can produce false divergence alerts.

## **10.8 Merkle tree comparison**

A Merkle tree recursively combines hashes of data ranges.

\#chatgpt-mermaid-\_r_bns\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bns\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bns\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bns\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bns\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bns\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bns\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bns\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bns\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bns\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bns\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bns\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bns\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bns\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bns\_ p{margin:0;}#chatgpt-mermaid-\_r_bns\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bns\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bns\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bns\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bns\_ .label text,#chatgpt-mermaid-\_r_bns\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bns\_ .node rect,#chatgpt-mermaid-\_r_bns\_ .node circle,#chatgpt-mermaid-\_r_bns\_ .node ellipse,#chatgpt-mermaid-\_r_bns\_ .node polygon,#chatgpt-mermaid-\_r_bns\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_bns\_ .rough-node .label text,#chatgpt-mermaid-\_r_bns\_ .node .label text,#chatgpt-mermaid-\_r_bns\_ .image-shape .label,#chatgpt-mermaid-\_r_bns\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bns\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bns\_ .rough-node .label,#chatgpt-mermaid-\_r_bns\_ .node .label,#chatgpt-mermaid-\_r_bns\_ .image-shape .label,#chatgpt-mermaid-\_r_bns\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bns\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bns\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bns\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bns\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_bns\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_bns\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bns\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bns\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bns\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_bns\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bns\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bns\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bns\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bns\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bns\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bns\_ .icon-shape,#chatgpt-mermaid-\_r_bns\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bns\_ .icon-shape p,#chatgpt-mermaid-\_r_bns\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_bns\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bns\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bns\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bns\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bns\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bns\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bns\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bns\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bns\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bns\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bns\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bns\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bns\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bns\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_bns\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bns\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bns\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bns\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bns\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bns\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bns\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bns\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bns\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bns\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bns\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bns\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_bns\_ .node rect,#chatgpt-mermaid-\_r_bns\_ .node circle,#chatgpt-mermaid-\_r_bns\_ .node ellipse,#chatgpt-mermaid-\_r_bns\_ .node polygon,#chatgpt-mermaid-\_r_bns\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bns\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bns\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bns\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bns\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bns\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Root hashHash ranges 1–2Hash ranges 3–4Range 1 hashRange 2 hashRange 3 hashRange 4 hash

If the root hashes differ, recursively compare child hashes to identify differing ranges.

The initial tree construction still requires reading the relevant data. The benefit is efficient localization and comparison when suitable tree structures are available.

## **10.9 Re-seeding architecture**

When replication cannot safely resume:

\#chatgpt-mermaid-\_r_bnt\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bnt\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bnt\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bnt\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bnt\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bnt\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bnt\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bnt\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bnt\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bnt\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bnt\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bnt\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bnt\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bnt\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bnt\_ p{margin:0;}#chatgpt-mermaid-\_r_bnt\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bnt\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bnt\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bnt\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bnt\_ .label text,#chatgpt-mermaid-\_r_bnt\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bnt\_ .node rect,#chatgpt-mermaid-\_r_bnt\_ .node circle,#chatgpt-mermaid-\_r_bnt\_ .node ellipse,#chatgpt-mermaid-\_r_bnt\_ .node polygon,#chatgpt-mermaid-\_r_bnt\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_bnt\_ .rough-node .label text,#chatgpt-mermaid-\_r_bnt\_ .node .label text,#chatgpt-mermaid-\_r_bnt\_ .image-shape .label,#chatgpt-mermaid-\_r_bnt\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bnt\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bnt\_ .rough-node .label,#chatgpt-mermaid-\_r_bnt\_ .node .label,#chatgpt-mermaid-\_r_bnt\_ .image-shape .label,#chatgpt-mermaid-\_r_bnt\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bnt\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bnt\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bnt\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bnt\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_bnt\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_bnt\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bnt\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bnt\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bnt\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_bnt\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bnt\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bnt\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bnt\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bnt\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bnt\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bnt\_ .icon-shape,#chatgpt-mermaid-\_r_bnt\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bnt\_ .icon-shape p,#chatgpt-mermaid-\_r_bnt\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_bnt\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bnt\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bnt\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bnt\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bnt\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bnt\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bnt\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bnt\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bnt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bnt\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bnt\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bnt\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bnt\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bnt\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_bnt\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bnt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bnt\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bnt\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bnt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bnt\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bnt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bnt\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bnt\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bnt\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bnt\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bnt\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_bnt\_ .node rect,#chatgpt-mermaid-\_r_bnt\_ .node circle,#chatgpt-mermaid-\_r_bnt\_ .node ellipse,#chatgpt-mermaid-\_r_bnt\_ .node polygon,#chatgpt-mermaid-\_r_bnt\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bnt\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bnt\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bnt\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bnt\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bnt\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Detect unrecoverablereplication gapPreserve divergent evidenceSelect authoritative sourceCreate consistent seedRecord seed log boundaryRestore or clone replicaReplay subsequent historyVerify consistencyReturn replica to service

A consistent seed must be paired with the correct subsequent log history.

Otherwise, changes can be omitted or applied twice.

## **10.10 Cross-engine re-seeding options**

| Engine              | Common approach                                                        |
| ------------------- | ---------------------------------------------------------------------- |
| SQL Server AG       | Automatic seeding or supported backup/restore preparation              |
| PostgreSQL physical | `pg_basebackup` and subsequent WAL streaming                           |
| PostgreSQL logical  | Initial table synchronization plus logical changes                     |
| MySQL               | Supported physical backup, clone or logical seed plus GTID positioning |
| MySQL ClusterSet    | Supported cluster provisioning and rejoin procedures                   |

`pg_rewind` may avoid a full PostgreSQL re-seed when its prerequisites are satisfied.

## **10.11 Re-seeding capacity**

Suppose a database contains 4 TB of data and effective seed transfer throughput is 250 MB/s.

\\[ T\_{\text{seed}}=\frac{4000000}{250} \\]

\\[ T\_{\text{seed}}=16000\text{ seconds} \\]

Approximately 4 hours 27 minutes.

If production generates 100 MB/s of required log history during that interval:

\\[ WAL\_{\text{additional}}=100\times16000 \\]

\\[ WAL\_{\text{additional}}=1.6\text{ TB} \\]

Re-seeding requires planning for both baseline data transfer and ongoing log retention.

# **11. Replication performance engineering and observability**

## **11.1 Unified replication monitoring architecture**

\#chatgpt-mermaid-\_r_bnu\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bnu\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bnu\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bnu\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bnu\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bnu\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bnu\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bnu\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bnu\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bnu\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bnu\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bnu\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bnu\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bnu\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bnu\_ p{margin:0;}#chatgpt-mermaid-\_r_bnu\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bnu\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bnu\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bnu\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bnu\_ .label text,#chatgpt-mermaid-\_r_bnu\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bnu\_ .node rect,#chatgpt-mermaid-\_r_bnu\_ .node circle,#chatgpt-mermaid-\_r_bnu\_ .node ellipse,#chatgpt-mermaid-\_r_bnu\_ .node polygon,#chatgpt-mermaid-\_r_bnu\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_bnu\_ .rough-node .label text,#chatgpt-mermaid-\_r_bnu\_ .node .label text,#chatgpt-mermaid-\_r_bnu\_ .image-shape .label,#chatgpt-mermaid-\_r_bnu\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bnu\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bnu\_ .rough-node .label,#chatgpt-mermaid-\_r_bnu\_ .node .label,#chatgpt-mermaid-\_r_bnu\_ .image-shape .label,#chatgpt-mermaid-\_r_bnu\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bnu\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bnu\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bnu\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bnu\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_bnu\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_bnu\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bnu\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bnu\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bnu\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_bnu\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bnu\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bnu\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bnu\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bnu\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bnu\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bnu\_ .icon-shape,#chatgpt-mermaid-\_r_bnu\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bnu\_ .icon-shape p,#chatgpt-mermaid-\_r_bnu\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_bnu\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bnu\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bnu\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bnu\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bnu\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bnu\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bnu\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bnu\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bnu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bnu\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bnu\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bnu\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bnu\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bnu\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_bnu\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bnu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bnu\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bnu\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bnu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bnu\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bnu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bnu\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bnu\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bnu\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bnu\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bnu\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_bnu\_ .node rect,#chatgpt-mermaid-\_r_bnu\_ .node circle,#chatgpt-mermaid-\_r_bnu\_ .node ellipse,#chatgpt-mermaid-\_r_bnu\_ .node polygon,#chatgpt-mermaid-\_r_bnu\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bnu\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bnu\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bnu\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bnu\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bnu\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL Server HADR DMVsMetrics collectorPostgreSQL replication viewsMySQL Performance SchemaNetwork and storagetelemetryApplication freshness probesNormalized replication modelDashboards and alertsRecovery readinessFinancial reconciliation

Vendor-specific metrics should be normalized carefully without discarding their original semantics.

## **11.2 Recommended BankDBRE metrics**

| Metric                                    | Purpose                       |
| ----------------------------------------- | ----------------------------- |
| `replication_connected`                   | Transport availability        |
| `replication_send_backlog_bytes`          | Source-side queue             |
| `replication_receive_backlog_bytes`       | Transport or receive gap      |
| `replication_durable_backlog_bytes`       | Unhardened source history     |
| `replication_apply_backlog_bytes`         | Durable but unapplied history |
| `replication_generation_bytes_per_second` | Source workload rate          |
| `replication_apply_bytes_per_second`      | Replay capacity               |
| `replication_retained_log_bytes`          | Source retention pressure     |
| `replication_apply_errors_total`          | Apply failures                |
| `replication_consistency_probe_seconds`   | End-to-end freshness          |
| `replication_history_compatible`          | Verified history relationship |
| `replication_missing_operations`          | Financial completeness        |

These are proposed normalized metric names, not built-in metrics shared by all three engines.

## **11.3 Illustrative replication dashboard**

Example production topology — simulated telemetry

Source generation

# **180 MB/s**

Local replica replay

# **210 MB/s**

Regional replica replay

# **120 MB/s**

60 MB/s backlog growth

Regional replay queue

# **72 GB**

Local HA replica**210 MB/s**

Regional DR replica**120 MB/s**

Source generation**180 MB/s**

Regional replay capacity is insufficient for the current workload. Transport may still be healthy.

## **11.4 Replication heartbeat**

An application-level heartbeat can measure end-to-end visibility.

Example schema:

```sql
CREATE TABLE replication_heartbeat (
    heartbeat_id INTEGER PRIMARY KEY,
    sequence_number BIGINT NOT NULL,
    source_timestamp TIMESTAMP NOT NULL
);
```

Use an appropriate datetime type for each engine. In SQL Server, `TIMESTAMP` means `rowversion`, so use `datetime2` instead.

Periodically update the heartbeat on the primary:

```sql
UPDATE replication_heartbeat
SET
    sequence_number = sequence_number + 1,
    source_timestamp = CURRENT_TIMESTAMP
WHERE heartbeat_id = 1;
```

Read the heartbeat from the replica and compare its sequence with the authoritative source.

Time-based comparisons require appropriate clock synchronization and timestamp semantics.

A heartbeat measures its own replication path. It may not capture every table-specific or parallel-apply delay.

## **11.5 Alert on growth, not just absolute backlog**

Suppose the replay queue is 20 GB.

That could represent:

- A stable backlog.
- A rapidly growing backlog.
- A backlog draining quickly.
- An intentional replay delay.

Define:

\\[ GrowthRate=\frac{B(t_2)-B(t_1)}{t_2-t_1} \\]

A positive sustained growth rate indicates insufficient effective capacity during the observed interval.

## **11.6 Predicting retention exhaustion**

Let:

\\[ F=\text{available storage headroom} \\]

\\[ g_r=\text{net retained log growth rate} \\]

Then:

\\[ T\_{\text{exhaustion}}=\frac{F}{g_r} \\]

Example:

```plaintext
Available log storage:  500 GB
Retained log growth:     80 MB/s
```

\\[ T=\frac{500000}{80}=6250\text{ seconds} \\]

Approximately 104 minutes.

An alert that fires only when storage reaches 95% utilization may provide insufficient remediation time.

## **11.7 Replication diagnosis matrix**

| Symptom                             | Investigate first                                      |
| ----------------------------------- | ------------------------------------------------------ |
| Primary commit latency increases    | Sync acknowledgment and local log flush                |
| Send queue grows                    | Network, sender and flow control                       |
| Durable gap grows                   | Receiver and replica log storage                       |
| Replay queue grows                  | Apply CPU, storage and dependencies                    |
| Logical worker stops                | Apply error and schema consistency                     |
| WAL directory grows                 | Slots, archiving and consumer progress                 |
| Read freshness deteriorates         | Replay progress and routing                            |
| Replica-only transactions appear    | Unauthorized writes and topology history               |
| Lag reported as zero but data stale | Metric semantics and independent heartbeat             |
| All replicas slow simultaneously    | Source generation, shared network or common dependency |

## **11.8 Performance optimization sequence**

Use the following engineering order:

1. Measure source log generation.
2. Separate transport, durability and apply gaps.
3. Identify the limiting pipeline stage.
4. Correlate database waits with operating-system metrics.
5. Inspect transaction sizes and dependency structure.
6. Tune the actual bottleneck.
7. Verify improvement under equivalent workload.
8. Recheck durability and consistency guarantees.

Do not improve apparent replication performance by silently weakening durability or skipping changes.

# **12. Build from scratch — BankDBRE v0.5**

## **12.1 Implementation objective**

BankDBRE v0.5 extends the actual BankDBRE v0.4 archive created in Lesson 36.

The previous six Python source files were extracted and preserved. Two new files implement and test a replication pipeline model.

The new model covers:

- Ordered transaction reception.
- Separate received, flushed and applied watermarks.
- Duplicate delivery handling.
- Replication gap detection.
- Divergent transaction detection.
- Simulated crash recovery.
- Flush-based and apply-based acknowledgment policies.
- Replica read eligibility.
- Transaction payload digests.
- Integration with the existing disaster recovery validation gates.

## **12.2 Download the complete project**

**Download BankDBRE v0.5 — Python project**

Complete inherited HA, backup, DR and new replication modules with automated regression tests.

&#x20;36 of 36 tests passed

Individual new source files:

replication.py · test_replication.py

## **12.3 Project structure**

```plaintext
bankdbre_v05/
├── ha_model.py
├── test_ha_model.py
├── backup.py
├── test_backup.py
├── dr.py
├── test_dr.py
├── replication.py
└── test_replication.py
```

Python 3.11 or later is appropriate for the complete package.

No third-party dependencies are required.

## **12.4 Implementation architecture**

\#chatgpt-mermaid-\_r_bpp\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bpp\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bpp\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bpp\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bpp\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bpp\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bpp\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bpp\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bpp\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bpp\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bpp\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bpp\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bpp\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bpp\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bpp\_ p{margin:0;}#chatgpt-mermaid-\_r_bpp\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bpp\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bpp\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bpp\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bpp\_ .label text,#chatgpt-mermaid-\_r_bpp\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bpp\_ .node rect,#chatgpt-mermaid-\_r_bpp\_ .node circle,#chatgpt-mermaid-\_r_bpp\_ .node ellipse,#chatgpt-mermaid-\_r_bpp\_ .node polygon,#chatgpt-mermaid-\_r_bpp\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_bpp\_ .rough-node .label text,#chatgpt-mermaid-\_r_bpp\_ .node .label text,#chatgpt-mermaid-\_r_bpp\_ .image-shape .label,#chatgpt-mermaid-\_r_bpp\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bpp\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bpp\_ .rough-node .label,#chatgpt-mermaid-\_r_bpp\_ .node .label,#chatgpt-mermaid-\_r_bpp\_ .image-shape .label,#chatgpt-mermaid-\_r_bpp\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bpp\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bpp\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bpp\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bpp\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_bpp\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_bpp\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bpp\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bpp\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bpp\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_bpp\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bpp\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bpp\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bpp\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bpp\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bpp\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bpp\_ .icon-shape,#chatgpt-mermaid-\_r_bpp\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bpp\_ .icon-shape p,#chatgpt-mermaid-\_r_bpp\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_bpp\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bpp\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bpp\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bpp\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bpp\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bpp\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bpp\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bpp\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bpp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bpp\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bpp\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bpp\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bpp\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bpp\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_bpp\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bpp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bpp\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bpp\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bpp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bpp\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bpp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bpp\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bpp\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bpp\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bpp\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bpp\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_bpp\_ .node rect,#chatgpt-mermaid-\_r_bpp\_ .node circle,#chatgpt-mermaid-\_r_bpp\_ .node ellipse,#chatgpt-mermaid-\_r_bpp\_ .node polygon,#chatgpt-mermaid-\_r_bpp\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bpp\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bpp\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bpp\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bpp\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bpp\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Source transaction objectsHistory and sequencevalidationReplica receive logSimulated flush watermarkOrdered transaction applyReplica row stateAcknowledgment policyRead consistency gateTransaction evidence digestsExisting DR reconciliationgateAuthorized service cutover

The model is deliberately smaller than a real database replication engine.

Its purpose is to make the safety boundaries explicit and executable.

## **12.5 Transaction representation**

The actual implementation:

```python
from dataclasses import dataclass
import hashlib
import json


@dataclass(frozen=True)
class Transaction:
    position: int
    operation: str
    changes: tuple[tuple[str, int], ...]

    def digest(self):
        return hashlib.sha256(
            json.dumps(
                [
                    self.position,
                    self.operation,
                    self.changes
                ],
                separators=(",", ":")
            ).encode()
        ).hexdigest()
```

Example transaction:

```python
Transaction(
    position=1,
    operation="P1001",
    changes=(
        ("account:A", 90000),
        ("account:B", 110000)
    )
)
```

The changes contain absolute values rather than arithmetic increments.

The position is a teaching-model transaction sequence number, not a SQL Server LSN, PostgreSQL WAL byte position or MySQL GTID.

The digest includes the position, operation identity and ordered changes.

## **12.6 Replica state**

```python
class Replica:

    def __init__(self, history):
        self.history = history
        self.log = []

        self.flushed = self.applied = 0

        self.rows = {}
        self.operations = set()

    @property
    def received(self):
        return len(self.log)
```

The model maintains:

| State        | Meaning                             |
| ------------ | ----------------------------------- |
| `history`    | Required compatible source history  |
| `log`        | Received transaction sequence       |
| `received`   | Latest contiguous received position |
| `flushed`    | Simulated durable boundary          |
| `applied`    | Latest applied position             |
| `rows`       | Materialized replica state          |
| `operations` | Applied operation identities        |

The principal invariant is:

\\[ 0\leq applied\leq flushed\leq received \\]

## **12.7 Receive validation**

Actual implementation:

```python
def receive(self, history, tx):

    if history != self.history or tx.position < 1:
        raise ValueError("history or position")

    if tx.position <= self.received:

        if self.log[tx.position - 1] != tx:
            raise ValueError("divergence")

        return

    if tx.position != self.received + 1:
        raise ValueError("gap")

    self.log.append(tx)
```

This enforces three important rules.

| Rule                         | Behavior                                       |
| ---------------------------- | ---------------------------------------------- |
| Same history required        | Reject incompatible source history             |
| Contiguous position required | Reject missing intermediate transactions       |
| Exact duplicate permitted    | Ignore retransmission of identical transaction |

If the same position contains a different transaction, the model rejects it as divergence.

Example:

```python
from replication import Replica, Transaction

replica = Replica("history-1")

tx = Transaction(
    1,
    "P1001",
    (("A", 900), ("B", 1100))
)

replica.receive("history-1", tx)

# Exact retransmission: accepted.
replica.receive("history-1", tx)

print(replica.received)
```

Expected:

```plaintext
1
```

## **12.8 Simulated durable flush**

```python
def flush(self, position):

    if not self.flushed <= position <= self.received:
        raise ValueError("flush boundary")

    self.flushed = position
```

The method prevents:

- Moving the flush watermark backward.
- Flushing a position that has not been received.

It is a simulated durability boundary. It does not perform file writes or `fsync`.

## **12.9 Ordered transaction application**

```python
def apply(self, position):

    if not self.applied <= position <= self.flushed:
        raise ValueError("apply boundary")

    while self.applied < position:

        tx = self.log[self.applied]

        if tx.operation in self.operations:
            raise ValueError("duplicate operation")

        updated = self.rows.copy()

        for key, value in tx.changes:
            updated[key] = value

        self.rows = updated

        self.operations.add(tx.operation)

        self.applied += 1
```

This method applies transactions sequentially.

It prepares a copy of the row state before publishing the changes of an individual transaction.

It also rejects repeated business operation identities at different positions.

The implementation is not a concurrent transaction engine. Its state publication is intended for single-process, single-threaded educational use.

## **12.10 Replication pipeline example**

```python
from replication import Replica, Transaction

replica = Replica("banking-history-1")

replica.receive(
    "banking-history-1",
    Transaction(
        1,
        "P1001",
        (("A", 900), ("B", 1100))
    )
)

print(
    replica.received,
    replica.flushed,
    replica.applied
)

replica.flush(1)

print(
    replica.received,
    replica.flushed,
    replica.applied
)

replica.apply(1)

print(
    replica.received,
    replica.flushed,
    replica.applied
)

print(replica.rows)
```

Expected:

```plaintext
1 0 0
1 1 0
1 1 1
{'A': 900, 'B': 1100}
```

The example demonstrates why received, durable and visible progress must be tracked separately.

## **12.11 Replication gap decomposition**

Actual implementation:

```python
def gaps(self, source_position):

    if source_position < self.received:
        raise ValueError("source behind replica")

    return (
        source_position - self.received,
        self.received - self.flushed,
        self.flushed - self.applied
    )
```

Suppose:

```plaintext
Source position:  1000
Received:          980
Flushed:           960
Applied:           900
```

The model returns:

```plaintext
(20, 20, 60)
```

These represent transaction-position gaps, not byte quantities.

## **12.12 Simulated crash recovery**

```python
def crash(self):

    del self.log[self.flushed:]

    self.rows = {}
    self.operations = set()

    self.applied = 0

    self.apply(self.flushed)
```

The model discards the unflushed suffix and reconstructs materialized state from the simulated durable prefix.

\#chatgpt-mermaid-\_r_bsc\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bsc\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bsc\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bsc\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_bsc\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bsc\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bsc\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bsc\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bsc\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bsc\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bsc\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bsc\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bsc\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bsc\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bsc\_ p{margin:0;}#chatgpt-mermaid-\_r_bsc\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bsc\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bsc\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bsc\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bsc\_ .label text,#chatgpt-mermaid-\_r_bsc\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bsc\_ .node rect,#chatgpt-mermaid-\_r_bsc\_ .node circle,#chatgpt-mermaid-\_r_bsc\_ .node ellipse,#chatgpt-mermaid-\_r_bsc\_ .node polygon,#chatgpt-mermaid-\_r_bsc\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_bsc\_ .rough-node .label text,#chatgpt-mermaid-\_r_bsc\_ .node .label text,#chatgpt-mermaid-\_r_bsc\_ .image-shape .label,#chatgpt-mermaid-\_r_bsc\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bsc\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bsc\_ .rough-node .label,#chatgpt-mermaid-\_r_bsc\_ .node .label,#chatgpt-mermaid-\_r_bsc\_ .image-shape .label,#chatgpt-mermaid-\_r_bsc\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bsc\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bsc\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bsc\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bsc\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_bsc\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_bsc\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bsc\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bsc\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bsc\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_bsc\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bsc\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bsc\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bsc\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bsc\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_bsc\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bsc\_ .icon-shape,#chatgpt-mermaid-\_r_bsc\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_bsc\_ .icon-shape p,#chatgpt-mermaid-\_r_bsc\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_bsc\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bsc\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_bsc\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bsc\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bsc\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_bsc\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bsc\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bsc\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bsc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsc\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bsc\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bsc\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bsc\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsc\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_bsc\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bsc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsc\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bsc\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bsc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsc\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bsc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsc\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bsc\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_bsc\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bsc\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bsc\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_bsc\_ .node rect,#chatgpt-mermaid-\_r_bsc\_ .node circle,#chatgpt-mermaid-\_r_bsc\_ .node ellipse,#chatgpt-mermaid-\_r_bsc\_ .node polygon,#chatgpt-mermaid-\_r_bsc\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bsc\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bsc\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bsc\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bsc\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_bsc\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Replica crash simulationDiscard unflushed suffixReset materialized stateReplay durable transactionprefixReconstructed replica state

Example:

```python
r = Replica("h1")

r.receive(
    "h1",
    Transaction(1, "P1", (("A", 900),))
)

r.flush(1)

r.receive(
    "h1",
    Transaction(2, "P2", (("A", 800),))
)

r.crash()

print(r.received)
print(r.applied)
print(r.rows)
```

Expected:

```plaintext
1
1
{'A': 900}
```

The second transaction was received but not flushed, so it is lost in the simulated crash.

## **12.13 Acknowledgment policy**

Actual implementation:

```python
def acknowledged(
    position,
    replicas,
    history,
    required=1,
    mode="flush"
):

    if (
        mode not in ("flush", "apply")
        or required < 0
        or position < 1
    ):
        raise ValueError("ack policy")

    unique = {
        id(r): r
        for r in replicas
    }.values()

    return sum(
        r.history == history
        and (
            r.flushed
            if mode == "flush"
            else r.applied
        ) >= position

        for r in unique

    ) >= required
```

The function counts eligible replica objects satisfying the requested boundary.

Duplicate references to the same replica object are counted only once.

Example:

```python
from replication import acknowledged

acknowledged(
    position=100,
    replicas=[replica_a, replica_b],
    history="h1",
    required=2,
    mode="flush"
)
```

This evaluates a modeled remote acknowledgment policy.

It does not implement distributed quorum, membership management, local source durability or network communication.

## **12.14 Read consistency gate**

```python
def eligible(self, history, token):

    return (
        history == self.history
        and 0 <= token <= self.applied
    )
```

A replica is eligible only when:

1. Its history matches the requested history.
2. Its applied position satisfies the requested token.

The actual tests verify that flushing a transaction does not make the replica eligible for a read requiring that transaction.

## **12.15 Financial evidence generation**

```python
def evidence(self):

    return {
        t.operation: t.digest()
        for t in self.log[:self.applied]
    }
```

This creates an operation-to-digest mapping for the applied transaction prefix.

It integrates directly with the BankDBRE v0.4 recovery model.

```python
from dr import Recovery

expected = {
    transaction.operation:
        transaction.digest()
}

recovery = Recovery(expected)

recovery.declare("commander")

recovery.fence(
    "operator",
    confirmed=True
)

recovery.promote("operator")

recovery.validate(
    actor="validator",
    recovered=replica.evidence(),
    settled=[transaction.operation],
    integrity=True,
    dependencies=True
)

recovery.cutover("service-owner")
```

If the required transaction has not been applied, the evidence is incomplete and the existing recovery gate rejects validation.

## **12.16 Actual automated test execution**

Total tests

# **36**

Passed

# **36**

Failed

# **0**

Inherited HA tests**8/8**

Inherited backup tests**8/8**

Inherited DR tests**10/10**

New replication tests**10/10**

Actual measured local test execution duration: 0.125 seconds.

New test coverage:

| Test                       | Verified behavior                                         | Result |
| -------------------------- | --------------------------------------------------------- | ------ |
| `test_boundaries`          | Received, flushed and applied boundaries                  | Pass   |
| `test_gap`                 | Missing transaction position rejected                     | Pass   |
| `test_duplicate`           | Identical retransmission accepted                         | Pass   |
| `test_divergence`          | Conflicting transaction at same position rejected         | Pass   |
| `test_history`             | Incompatible history rejected                             | Pass   |
| `test_crash`               | Unflushed suffix discarded                                | Pass   |
| `test_ack`                 | Flush/apply acknowledgment and duplicate replica handling | Pass   |
| `test_read_token`          | Applied watermark required for fresh reads                | Pass   |
| `test_duplicate_operation` | Repeated business operation rejected                      | Pass   |
| `test_dr_integration`      | Replication evidence controls DR cutover                  | Pass   |

Actual execution output:

```plaintext
----------------------------------------------------------------------
Ran 36 tests in 0.125s

OK
```

## **12.17 Execute the project locally**

```bash
unzip bankdbre_v05.zip -d bankdbre_v05

cd bankdbre_v05

python3 -m unittest -v
```

Execute only the new replication tests:

```bash
python3 -m unittest test_replication -v
```

## **12.18 Implementation limitations**

| Capability                      | Status          |
| ------------------------------- | --------------- |
| Actual previous package reused  | Completed       |
| Ordered transaction reception   | Implemented     |
| Duplicate delivery detection    | Implemented     |
| Gap and divergence detection    | Implemented     |
| Separate replication watermarks | Implemented     |
| Simulated crash recovery        | Implemented     |
| Remote acknowledgment policy    | Implemented     |
| Replica read token validation   | Implemented     |
| DR reconciliation integration   | Implemented     |
| Persistent replica WAL          | Not implemented |
| Real network transport          | Not implemented |
| Parallel replay scheduler       | Not implemented |
| Compression                     | Not implemented |
| Distributed membership          | Not implemented |
| SQL Server replication adapter  | Not implemented |
| PostgreSQL replication adapter  | Not implemented |
| MySQL replication adapter       | Not implemented |
| Production throughput benchmark | Not performed   |

The new module uses in-memory data structures and copies the row dictionary for each applied transaction. That design is simple but unsuitable for large-scale replication throughput.

It assumes trusted, well-formed transaction objects, a single compatible history and single-threaded execution. It does not independently enforce ledger balancing, validate every input datatype or cryptographically authenticate replication evidence.

The simulated flush watermark is not real storage durability. The simulated crash test is not a process-crash or power-loss experiment.

These are deliberate implementation scope choices for this lesson.

# **13. Enterprise banking replication scenarios**

## **13.1 Reference banking replication architecture**

The architecture separates financial write authority, local durability, regional recovery, read scaling and downstream integration.

## **13.2 Scenario A — Stale balance authorizes an invalid payment**

Suppose:

```plaintext
Original available balance: SGD 1,000

Payment P1: SGD 800
Primary remaining balance: SGD 200
Replica visible balance:   SGD 1,000
```

A second payment for SGD 500 arrives.

If the application authorizes it using only the stale replica balance, it may approve an operation that should fail.

The correct authorization must be enforced against authoritative state using an appropriate atomic transaction and concurrency control.

For example:

```sql
UPDATE accounts
SET balance_units = balance_units - 50000
WHERE account_id = 101
  AND balance_units >= 50000;
```

The application must inspect the affected-row count and perform all associated ledger operations within the required transaction.

## **13.3 Scenario B — End-of-day batch creates replica backlog**

Illustrative workload:

| Metric                  | Normal   | End-of-day |
| ----------------------- | -------- | ---------- |
| Log generation          | 60 MB/s  | 240 MB/s   |
| Replica replay capacity | 150 MB/s | 150 MB/s   |
| Net backlog growth      | 0        | 90 MB/s    |

A 30-minute batch produces:

\\[ B=90\times1800=162000\text{ MB} \\]

162 GB of backlog.

After the batch ends:

\\[ T\_{\text{drain}}= \frac{162000}{150-60} \\]

\\[ T\_{\text{drain}}=1800\text{ seconds} \\]

The replica needs another 30 minutes to catch up.

During this period, freshness-sensitive customer reads should be routed according to their consistency requirements.

## **13.4 Scenario C — Synchronous replica storage slowdown**

Suppose local synchronous acknowledgment latency increases from 2 ms to 50 ms.

Application transaction latency may increase even though the primary CPU remains lightly utilized.

Investigate:

| Layer           | Evidence                                      |
| --------------- | --------------------------------------------- |
| Application     | Commit latency and connection-pool saturation |
| SQL Server      | `HADR_SYNC_COMMIT` and replica queues         |
| PostgreSQL      | Synchronous replication waits and flush lag   |
| MySQL semi-sync | Acknowledgment latency and fallback state     |
| Replica storage | Log-write latency and throughput              |
| Network         | RTT, retransmissions and packet loss          |

Do not immediately disable synchronous protection without assessing the resulting RPO and authorization requirements.

## **13.5 Scenario D — Logical replication misses a schema deployment**

A new column is added to the publisher, but the subscriber schema is not updated compatibly.

The logical apply worker stops.

The source continues processing payments.

Potential consequences:

- Retained transaction history grows.
- Subscriber reporting becomes stale.
- Downstream reconciliation becomes incomplete.
- Primary storage may approach exhaustion.

A controlled deployment sequence should maintain source/subscriber schema compatibility and monitor apply progress throughout the change.

## **13.6 Scenario E — Replica-only settlement operation**

The replica contains a transaction that is absent from the expected authoritative history.

It also produced an external settlement instruction.

Re-seeding the replica may remove the local database record, but it does not reverse the external settlement.

Preserve the divergent history, classify the operation, reconcile with the settlement provider and apply any authorized correction before discarding the evidence.

## **13.7 Scenario F — CDC consumer falls behind**

A fraud analytics consumer processes changes at 20,000 events/s.

The source produces 30,000 events/s for 15 minutes.

\\[ B=(30000-20000)\times900 \\]

\\[ B=9,000,000\text{ events} \\]

Even if the database's HA replica is completely synchronized, the fraud consumer may be substantially stale.

Database replication health and downstream business-event freshness require separate monitoring.

## **13.8 Financial completeness verification**

Assume independent acknowledgment evidence and recovered operation records are available.

```sql
SELECT
    a.operation_id,
    a.payload_hash AS expected_hash,
    r.payload_hash AS actual_hash

FROM acknowledged_operations AS a

LEFT JOIN recovered_operations AS r
    ON r.operation_id = a.operation_id

WHERE r.operation_id IS NULL
   OR r.payload_hash IS NULL
   OR r.payload_hash <> a.payload_hash;
```

This identifies missing or mismatched operations, assuming expected hashes are non-null and canonically generated.

Ledger balancing:

```sql
SELECT
    payment_id,
    currency,
    SUM(amount_units) AS net_amount,
    COUNT(*) AS entry_count

FROM ledger_entries

GROUP BY
    payment_id,
    currency

HAVING SUM(amount_units) <> 0
    OR COUNT(*) < 2;
```

A balanced ledger does not prove completeness.

An entire missing payment can leave the remaining ledger perfectly balanced.

Therefore, financial replication assurance requires both invariant validation and independent operation completeness evidence.

# **14. Controlled engineering laboratories**

The following database laboratories are intended for disposable test environments.

The Python regression suite has been executed. The SQL Server, PostgreSQL and MySQL laboratories have not been executed against live database servers in this lesson.

## **Laboratory 01 — Common financial workload**

Create a small test schema:

```sql
CREATE TABLE l37_accounts (
    account_id BIGINT PRIMARY KEY,
    balance_units BIGINT NOT NULL,
    CHECK (balance_units >= 0)
);
```

```sql
INSERT INTO l37_accounts
    (account_id, balance_units)
VALUES
    (101, 1000000),
    (202, 1000000),
    (303, 1000000);
```

Generate controlled transfers between accounts.

Use engine-appropriate transaction syntax and rollback the entire transfer if the debit cannot be authorized.

Record:

| Metric                   | Unit            |
| ------------------------ | --------------- |
| Transactions committed   | Count           |
| Log generation           | Bytes/s         |
| Commit latency           | Milliseconds    |
| Replica receive progress | Engine-specific |
| Replica durable progress | Engine-specific |
| Replica applied progress | Engine-specific |

## **Laboratory 02 — SQL Server send versus redo backlog**

In a configured Availability Group:

```sql
SELECT
    DB_NAME(database_id) AS database_name,
    log_send_queue_size,
    log_send_rate,
    redo_queue_size,
    redo_rate
FROM sys.dm_hadr_database_replica_states;
```

Run a bounded update workload and sample the DMV at regular intervals.

Determine whether the bottleneck is transmission or redo.

## **Laboratory 03 — SQL Server synchronous commit latency**

Compare the same workload under approved synchronous and asynchronous laboratory configurations.

Collect:

```sql
SELECT
    wait_type,
    waiting_tasks_count,
    wait_time_ms

FROM sys.dm_os_wait_stats

WHERE wait_type IN (
    'HADR_SYNC_COMMIT',
    'WRITELOG'
);
```

Measure interval deltas and application P50, P95 and P99 commit latency.

Do not use cumulative waits alone as the experiment result.

## **Laboratory 04 — SQL Server transactional replication**

Configure a disposable publisher, distributor and subscriber.

Publish the test accounts table.

Perform inserts, updates and deletes.

Use Replication Monitor and tracer tokens to compare capture latency with subscriber delivery latency.

Validate source and subscriber contents at equivalent transaction boundaries.

## **Laboratory 05 — PostgreSQL physical standby**

Representative initial seeding command:

```bash
pg_basebackup \
  -h pg-primary.example.internal \
  -U replicator \
  -D /lab/pg-standby \
  -R \
  -X stream \
  -P
```

Use an empty, appropriate target directory and supported authentication configuration.

After starting the standby, inspect:

```sql
SELECT
    application_name,
    sent_lsn,
    write_lsn,
    flush_lsn,
    replay_lsn
FROM pg_stat_replication;
```

Generate a bounded workload and observe progress.

## **Laboratory 06 — PostgreSQL WAL retention**

Create a dedicated laboratory replication slot.

Disconnect its consumer for a controlled interval.

Monitor:

```sql
SELECT
    slot_name,
    active,

    pg_wal_lsn_diff(
        pg_current_wal_lsn(),
        restart_lsn
    ) AS retained_bytes

FROM pg_replication_slots;
```

Reconnect the consumer and measure retention recovery.

Set a disk-usage abort threshold before starting the experiment.

Remove the unused laboratory slot when the exercise is complete.

## **Laboratory 07 — PostgreSQL replay delay**

On a disposable standby:

```sql
SELECT pg_wal_replay_pause();
```

Generate several source transactions.

Observe receive and replay progress.

Then resume:

```sql
SELECT pg_wal_replay_resume();
```

Measure catch-up time.

A paused standby participating in remote-apply synchronous acknowledgment can block primary commits, so choose the laboratory topology carefully.

## **Laboratory 08 — PostgreSQL logical replication**

Create a publication and subscription for the test accounts table.

Compare:

- Initial table copy duration.
- Insert propagation.
- Update propagation.
- Delete propagation.
- Schema compatibility behavior.
- Subscriber apply errors.

Use a separate test subscriber, not a production financial database.

## **Laboratory 09 — PostgreSQL standby conflict**

Run a long-lived read transaction on a hot standby.

On the primary, generate updates and controlled vacuum activity.

Inspect:

```sql
SELECT *
FROM pg_stat_database_conflicts;
```

Compare behavior with different supported standby-delay and feedback settings.

Record query cancellations, replay delay and primary table bloat indicators.

## **Laboratory 10 — MySQL GTID history comparison**

```sql
SET @source =
'aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:1-100';

SET @replica =
'aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:1-90';

SELECT
    GTID_SUBTRACT(
        @source,
        @replica
    ) AS missing,

    GTID_SUBTRACT(
        @replica,
        @source
    ) AS replica_only;
```

Expected missing set:

```plaintext
aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:91-100
```

The reverse difference is empty.

## **Laboratory 11 — MySQL receiver versus applier**

In a disposable replica:

```sql
STOP REPLICA SQL_THREAD;
```

Continue a bounded source workload.

Inspect:

```sql
SHOW REPLICA STATUS\G
```

The receiver can continue retrieving transactions while the SQL applier is stopped.

Resume:

```sql
START REPLICA SQL_THREAD;
```

Measure relay-log backlog and catch-up.

## **Laboratory 12 — MySQL parallel apply**

Compare supported configurations using:

```plaintext
1 apply worker
4 apply workers
8 apply workers
16 apply workers
```

Run two workload classes:

| Workload | Dependency structure                |
| -------- | ----------------------------------- |
| A        | Independent account updates         |
| B        | Repeated updates to one hot account |

Measure replay throughput, CPU utilization, lock waits and worker utilization.

Expect different scaling characteristics. Actual speedup must be measured.

## **Laboratory 13 — Replica read-after-write**

Using BankDBRE:

```python
from replication import Replica, Transaction

r = Replica("h1")

r.receive(
    "h1",
    Transaction(1, "P1", (("A", 900),))
)

r.flush(1)

print(r.eligible("h1", 1))

r.apply(1)

print(r.eligible("h1", 1))
```

Expected:

```plaintext
False
True
```

The corresponding read-token behavior was verified in the executed test suite.

## **Laboratory 14 — Divergent transaction detection**

```python
r = Replica("h1")

r.receive(
    "h1",
    Transaction(1, "P1", (("A", 900),))
)

r.receive(
    "h1",
    Transaction(1, "P1", (("A", 100),))
)
```

Expected:

```plaintext
ValueError: divergence
```

The replica refuses to silently replace previously received history.

## **Laboratory 15 — Simulated crash at replication boundaries**

Compare the following cases using the model:

| Case | Received | Flushed | Applied | Expected after crash            |
| ---- | -------- | ------- | ------- | ------------------------------- |
| A    | 1        | 0       | 0       | No surviving transaction        |
| B    | 1        | 1       | 0       | Transaction reconstructed       |
| C    | 1        | 1       | 1       | Transaction reconstructed       |
| D    | 2        | 1       | 1       | Only first transaction survives |

This is an in-memory simulation of durability semantics.

A later implementation could extend it with persistent framed logs and subprocess crash injection.

## **Laboratory 16 — Replication capacity planning**

Use the following illustrative inputs:

```python
generation = 180
transport = 250
flush = 300
apply = 120

seconds = 1200

capacity = min(
    transport,
    flush,
    apply
)

backlog = max(
    0,
    (generation - capacity) * seconds
)

print(backlog)
```

Expected:

```plaintext
72000
```

Units are MB when rates are MB/s.

Increase transport capacity and observe that the backlog estimate remains unchanged until the actual replay bottleneck is addressed.

## **Laboratory 17 — Financial DR integration**

Run:

```bash
python3 -m unittest \
  test_replication.ReplicationTests.test_dr_integration \
  -v
```

The integration test verifies:

\#chatgpt-mermaid-\_r_c32\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_c32\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c32\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c32\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_c32\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_c32\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_c32\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_c32\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_c32\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_c32\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_c32\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_c32\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_c32\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_c32\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_c32\_ p{margin:0;}#chatgpt-mermaid-\_r_c32\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_c32\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_c32\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_c32\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_c32\_ .label text,#chatgpt-mermaid-\_r_c32\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_c32\_ .node rect,#chatgpt-mermaid-\_r_c32\_ .node circle,#chatgpt-mermaid-\_r_c32\_ .node ellipse,#chatgpt-mermaid-\_r_c32\_ .node polygon,#chatgpt-mermaid-\_r_c32\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_c32\_ .rough-node .label text,#chatgpt-mermaid-\_r_c32\_ .node .label text,#chatgpt-mermaid-\_r_c32\_ .image-shape .label,#chatgpt-mermaid-\_r_c32\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_c32\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_c32\_ .rough-node .label,#chatgpt-mermaid-\_r_c32\_ .node .label,#chatgpt-mermaid-\_r_c32\_ .image-shape .label,#chatgpt-mermaid-\_r_c32\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_c32\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_c32\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_c32\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_c32\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_c32\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_c32\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_c32\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_c32\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_c32\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_c32\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_c32\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_c32\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_c32\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_c32\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_c32\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_c32\_ .icon-shape,#chatgpt-mermaid-\_r_c32\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_c32\_ .icon-shape p,#chatgpt-mermaid-\_r_c32\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_c32\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_c32\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_c32\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_c32\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_c32\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_c32\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_c32\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_c32\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_c32\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c32\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_c32\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_c32\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_c32\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c32\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_c32\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_c32\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c32\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_c32\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_c32\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c32\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_c32\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c32\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_c32\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_c32\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_c32\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_c32\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_c32\_ .node rect,#chatgpt-mermaid-\_r_c32\_ .node circle,#chatgpt-mermaid-\_r_c32\_ .node ellipse,#chatgpt-mermaid-\_r_c32\_ .node polygon,#chatgpt-mermaid-\_r_c32\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_c32\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_c32\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_c32\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_c32\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_c32\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transaction receivedDR validation blockedFlush and applyEvidence completeDR validation succeedsCutover authorized

This test passed in the actual 36-test execution.

## **Laboratory 18 — Source-code investigation**

Inspect the PostgreSQL and MySQL source trees corresponding to the versions used in your laboratories.

Trace these paths:

```plaintext
Transaction commit
    → log generation
    → replication capture
    → transport
    → receiver
    → durable storage
    → replay
    → acknowledgment
```

Record which parts of the pipeline execute synchronously with client commit and which execute independently.

The source locations in Section 16 provide starting points.

# **15. Production readiness, runbooks and architecture decisions**

## **15.1 Cross-platform replication decision matrix**

| Capability                    | SQL Server                      | PostgreSQL                                | MySQL                                                    |
| ----------------------------- | ------------------------------- | ----------------------------------------- | -------------------------------------------------------- |
| Physical HA replication       | Availability Groups             | Streaming replication                     | Ordinary replication uses binlog                         |
| Logical distribution          | Transactional replication       | Publications/subscriptions                | Binary log replication                                   |
| Change capture                | CDC                             | Logical decoding                          | Binlog consumers                                         |
| Synchronous protection        | AG synchronous commit           | Synchronous replication                   | Group Replication or semi-sync with different guarantees |
| Remote applied acknowledgment | Not ordinary AG commit boundary | `remote_apply`                            | Feature-dependent consistency mechanisms                 |
| Parallel application          | Parallel redo                   | Logical parallel apply in supported cases | Multithreaded appliers                                   |
| History identifier            | LSN/fork                        | LSN/timeline                              | GTID sets                                                |
| Log retention mechanism       | Log reuse requirements          | Replication slots                         | Binlog retention                                         |
| Delayed recovery              | Log shipping delay              | Recovery apply delay                      | Delayed replication                                      |
| Regional topology             | Distributed AG                  | Remote/cascading standby                  | ClusterSet                                               |

## **15.2 Production runbook — Growing replication lag**

1. **Confirm the symptom.** Verify the lag metric's meaning and collect source and replica progress.
2. **Decompose the backlog.** Identify send, receive, durable flush and replay gaps.
3. **Measure growth rate.** Establish whether the backlog is growing, stable or draining.
4. **Identify the bottleneck.** Correlate CPU, storage, network, waits and worker utilization.
5. **Protect storage capacity.** Estimate retained-log exhaustion time.
6. **Protect application correctness.** Remove insufficiently fresh replicas from relevant read routes.
7. **Apply targeted remediation.** Increase capacity, reduce contention or control noncritical workloads.
8. **Validate recovery.** Confirm catch-up, history compatibility and business-data completeness.

## **15.3 Production runbook — Replication apply failure**

| Step | Required action                                      |
| ---- | ---------------------------------------------------- |
| 1    | Preserve the error and failed transaction identity   |
| 2    | Determine whether transport remains active           |
| 3    | Inspect source/subscriber schema and row state       |
| 4    | Identify the underlying conflict                     |
| 5    | Assess financial and external effects                |
| 6    | Correct the root cause through an approved procedure |
| 7    | Resume from verified history or re-seed              |
| 8    | Reconcile and verify affected data                   |
| 9    | Record recovery evidence                             |

Avoid using transaction-skipping mechanisms as a routine solution to replication errors.

## **15.4 Production runbook — Unrecoverable history gap**

If required WAL or binary logs have been removed:

\#chatgpt-mermaid-\_r_c37\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_c37\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c37\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c37\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_c37\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_c37\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_c37\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_c37\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_c37\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_c37\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_c37\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_c37\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_c37\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_c37\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_c37\_ p{margin:0;}#chatgpt-mermaid-\_r_c37\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_c37\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_c37\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_c37\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_c37\_ .label text,#chatgpt-mermaid-\_r_c37\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_c37\_ .node rect,#chatgpt-mermaid-\_r_c37\_ .node circle,#chatgpt-mermaid-\_r_c37\_ .node ellipse,#chatgpt-mermaid-\_r_c37\_ .node polygon,#chatgpt-mermaid-\_r_c37\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_c37\_ .rough-node .label text,#chatgpt-mermaid-\_r_c37\_ .node .label text,#chatgpt-mermaid-\_r_c37\_ .image-shape .label,#chatgpt-mermaid-\_r_c37\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_c37\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_c37\_ .rough-node .label,#chatgpt-mermaid-\_r_c37\_ .node .label,#chatgpt-mermaid-\_r_c37\_ .image-shape .label,#chatgpt-mermaid-\_r_c37\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_c37\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_c37\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_c37\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_c37\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_c37\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_c37\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_c37\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_c37\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_c37\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_c37\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_c37\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_c37\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_c37\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_c37\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_c37\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_c37\_ .icon-shape,#chatgpt-mermaid-\_r_c37\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_c37\_ .icon-shape p,#chatgpt-mermaid-\_r_c37\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_c37\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_c37\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_c37\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_c37\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_c37\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_c37\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_c37\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_c37\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_c37\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c37\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_c37\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_c37\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_c37\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c37\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_c37\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_c37\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c37\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_c37\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_c37\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c37\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_c37\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c37\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_c37\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_c37\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_c37\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_c37\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_c37\_ .node rect,#chatgpt-mermaid-\_r_c37\_ .node circle,#chatgpt-mermaid-\_r_c37\_ .node ellipse,#chatgpt-mermaid-\_r_c37\_ .node polygon,#chatgpt-mermaid-\_r_c37\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_c37\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_c37\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_c37\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_c37\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_c37\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Missing required historySearch protected archivesComplete history available?Recover required log rangePlan consistent re-seedResume and verifyPreserve divergent evidenceRestore authoritative seedCatch upYesNo

Never advance a replication position simply to conceal missing history.

## **15.5 ADR-DBRE-006 — Enterprise replication topology**

| Field                  | Decision                                                                         |
| ---------------------- | -------------------------------------------------------------------------------- |
| Status                 | Proposed                                                                         |
| Context                | Banking workloads require local durability, regional recovery and scalable reads |
| Write authority        | Single authoritative ledger writer                                               |
| Local protection       | Supported synchronous or coordinated replication                                 |
| Regional protection    | Asynchronous by default, subject to approved RPO                                 |
| Read replicas          | Freshness-aware routing                                                          |
| Downstream integration | Logical replication or CDC                                                       |
| Historical recovery    | Independent immutable backups                                                    |
| Monitoring             | Separate transport, durability and apply metrics                                 |
| Divergence handling    | Preserve evidence, reconcile, then rejoin or re-seed                             |

### **Alternatives considered**

| Alternative                             | Reason not selected as default                      |
| --------------------------------------- | --------------------------------------------------- |
| All reads and writes on primary         | Limits workload isolation                           |
| Unrestricted eventual reads             | Unsafe for freshness-sensitive financial operations |
| Synchronous replication to every region | Latency and availability coupling                   |
| Unrestricted multi-primary ledger       | Conflict and invariant complexity                   |
| Replication as sole recovery mechanism  | Replicates destructive changes                      |
| Blind error skipping                    | Can conceal financial divergence                    |

## **15.6 ADR-DBRE-007 — Replica consistency tokens**

| Field            | Decision                                                              |
| ---------------- | --------------------------------------------------------------------- |
| Status           | Proposed                                                              |
| Context          | Healthy replicas may still return stale results                       |
| Decision         | Use explicit consistency requirements for read routing                |
| Token contents   | Compatible history and required progress                              |
| Eligible replica | Applied progress satisfies token                                      |
| Fallback         | Bounded wait, authoritative read or explicit failure                  |
| Benefit          | Supports read-after-write and monotonic-read behavior                 |
| Trade-off        | Additional routing complexity and possible latency                    |
| Limitation       | Cross-service causal consistency requires broader dependency tracking |

## **15.7 ADR-DBRE-008 — Replication evidence and financial reconciliation**

| Field         | Decision                                                        |
| ------------- | --------------------------------------------------------------- |
| Status        | Proposed                                                        |
| Context       | Replication progress alone does not prove financial correctness |
| Decision      | Maintain independent operation and settlement evidence          |
| Verification  | Compare identities, canonical payloads and financial invariants |
| Divergence    | Preserve affected history before remediation                    |
| Recovery gate | Unresolved critical discrepancies block unrestricted cutover    |
| Consequence   | Additional storage, processing and operational controls         |

## **15.8 Production readiness checklist**

**Replication production readiness**

0 / 25 verified

**Topology and durability**

Write authority and fencing defined

Acknowledgment boundary documented

Local and regional failure domains evaluated

Synchronous fallback behavior understood

Independent backup protection maintained

**Replication performance**

Source generation rate measured

Transport and apply capacity benchmarked

Replication backlog growth monitored

Log retention capacity planned

Large transaction and hot-key behavior tested

**Application consistency**

Read consistency requirements classified

Replica freshness routing implemented

Read-after-write behavior validated

Commit ambiguity handled with idempotency

Financial authorization uses authoritative state

**Recovery and assurance**

History compatibility verified

Divergence detection implemented

Re-seeding procedure rehearsed

Independent financial evidence available

External settlement reconciliation tested

**Operational governance**

Replication alerts and runbooks approved

Schema deployment compatibility tested

Replication access secured

Recovery exercises documented

Actual RPO and RTO measured

Operational engineering checklist, not a knowledge assessment.

# **16. Source-code investigation, official references and engineering summary**

## **16.1 PostgreSQL source-code map**

| Source location                                         | Engineering responsibility    |
| ------------------------------------------------------- | ----------------------------- |
| `src/backend/access/transam/xlog.c`                     | WAL infrastructure            |
| `src/backend/access/transam/xloginsert.c`               | WAL insertion                 |
| `src/backend/access/transam/xlogrecovery.c`             | WAL recovery                  |
| `src/backend/replication/walsender.c`                   | WAL transmission              |
| `src/backend/replication/walreceiver.c`                 | WAL reception                 |
| `src/backend/replication/syncrep.c`                     | Synchronous acknowledgment    |
| `src/backend/replication/slot.c`                        | Replication slot management   |
| `src/backend/replication/logical/decode.c`              | Logical decoding              |
| `src/backend/replication/logical/reorderbuffer.c`       | Transaction reconstruction    |
| `src/backend/replication/logical/worker.c`              | Logical apply worker          |
| `src/backend/replication/logical/tablesync.c`           | Initial table synchronization |
| `src/backend/replication/logical/applyparallelworker.c` | Parallel logical apply        |
| `src/backend/replication/logical/origin.c`              | Replication origins           |

Recommended source investigation sequence:

```plaintext
WAL insertion
    → WAL flush
    → WAL sender
    → WAL receiver
    → recovery replay
    → synchronous feedback
    → logical decoding
    → logical apply
```

Use the source tag corresponding to your deployed PostgreSQL version.

## **16.2 MySQL source-code map**

| Source location             | Engineering responsibility                  |
| --------------------------- | ------------------------------------------- |
| `sql/binlog.cc`             | Binary log and commit infrastructure        |
| `sql/rpl_source.cc`         | Source replication infrastructure           |
| `sql/rpl_replica.cc`        | Replica coordination                        |
| `sql/rpl_rli.cc`            | Relay-log metadata                          |
| `sql/rpl_mta_submode.cc`    | Multithreaded apply scheduling              |
| `sql/rpl_gtid*.cc`          | GTID processing                             |
| `sql/rpl_trx_tracking.cc`   | Transaction dependency tracking             |
| `plugin/group_replication/` | Group Replication                           |
| `plugin/semisync/`          | Semi-synchronous replication implementation |
| `storage/innobase/log/`     | InnoDB redo infrastructure                  |
| `storage/innobase/trx/`     | InnoDB transaction infrastructure           |

Paths and algorithms may change between releases.

## **16.3 SQL Server internals investigation boundary**

SQL Server's storage-engine implementation is proprietary.

Use documented architecture and observable behavior through:

- HADR dynamic management views.
- Extended Events.
- SQL Server error logs.
- Replication Monitor.
- Performance counters.
- Wait statistics.
- SQL Agent replication history.
- Controlled workload experiments.

Do not treat inferred internal thread scheduling or undocumented implementation details as established source-code facts.

## **16.4 SQL Server official references**

| Reference                                                                                                                                                                                          | Subject                     |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------- |
| [Always On Availability Groups](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/overview-of-always-on-availability-groups-sql-server?utm_source=chatgpt.com)     | HA replication architecture |
| [Availability modes](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/availability-modes-always-on-availability-groups?utm_source=chatgpt.com)                    | Commit acknowledgment       |
| [HADR database replica states](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-hadr-database-replica-states-transact-sql?utm_source=chatgpt.com) | Send and redo monitoring    |
| [Transactional replication](https://learn.microsoft.com/en-us/sql/relational-databases/replication/transactional/transactional-replication?utm_source=chatgpt.com)                                 | Logical replication         |
| [SQL Server replication](https://learn.microsoft.com/en-us/sql/relational-databases/replication/sql-server-replication?utm_source=chatgpt.com)                                                     | Replication technologies    |
| [Change Data Capture](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/about-change-data-capture-sql-server?utm_source=chatgpt.com)                                        | Change capture              |
| [SQL Server wait statistics](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-wait-stats-transact-sql?utm_source=chatgpt.com)                  | Runtime diagnostics         |

## **16.5 PostgreSQL official references**

| Reference                                                                                                                           | Subject                        |
| ----------------------------------------------------------------------------------------------------------------------------------- | ------------------------------ |
| [PostgreSQL 18 high availability](https://www.postgresql.org/docs/18/high-availability.html?utm_source=chatgpt.com)                 | Replication architecture       |
| [Streaming replication](https://www.postgresql.org/docs/18/warm-standby.html?utm_source=chatgpt.com)                                | Physical replication           |
| [Replication configuration](https://www.postgresql.org/docs/18/runtime-config-replication.html?utm_source=chatgpt.com)              | Slots and synchronous settings |
| [Streaming replication protocol](https://www.postgresql.org/docs/18/protocol-replication.html?utm_source=chatgpt.com)               | Transport messages             |
| [Logical decoding](https://www.postgresql.org/docs/18/logicaldecoding.html?utm_source=chatgpt.com)                                  | WAL decoding                   |
| [Logical replication](https://www.postgresql.org/docs/18/logical-replication.html?utm_source=chatgpt.com)                           | Publications and subscriptions |
| [Logical replication restrictions](https://www.postgresql.org/docs/18/logical-replication-restrictions.html?utm_source=chatgpt.com) | Compatibility limitations      |
| [Monitoring statistics](https://www.postgresql.org/docs/18/monitoring-stats.html?utm_source=chatgpt.com)                            | Replication diagnostics        |
| [PostgreSQL source code](https://github.com/postgres/postgres?utm_source=chatgpt.com)                                               | Internal implementation        |

## **16.6 MySQL official references**

| Reference                                                                                                                | Subject                       |
| ------------------------------------------------------------------------------------------------------------------------ | ----------------------------- |
| [MySQL 8.4 replication](https://dev.mysql.com/doc/refman/8.4/en/replication.html?utm_source=chatgpt.com)                 | Replication architecture      |
| [Replication formats](https://dev.mysql.com/doc/refman/8.4/en/replication-formats.html?utm_source=chatgpt.com)           | Statement and row logging     |
| [GTID replication](https://dev.mysql.com/doc/refman/8.4/en/replication-gtids.html?utm_source=chatgpt.com)                | Transaction identities        |
| [Replication threads](https://dev.mysql.com/doc/refman/8.4/en/replication-threads.html?utm_source=chatgpt.com)           | Receiver and applier          |
| [Semi-synchronous replication](https://dev.mysql.com/doc/refman/8.4/en/replication-semisync.html?utm_source=chatgpt.com) | Remote acknowledgment         |
| [Group Replication](https://dev.mysql.com/doc/refman/8.4/en/group-replication.html?utm_source=chatgpt.com)               | Group coordination            |
| [MySQL Shell 8.4](https://dev.mysql.com/doc/mysql-shell/8.4/en/?utm_source=chatgpt.com)                                  | InnoDB Cluster and ClusterSet |
| [MySQL source code](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)                                        | Internal implementation       |

## **16.7 Essential mathematical formulas**

| Concept                       | Formula                                                   |
| ----------------------------- | --------------------------------------------------------- |
| Pipeline capacity             | \\(\min(\mu_s,\mu_n,\mu_f,\mu_a)\\)                       |
| Send backlog                  | \\(L_c-L_s\\)                                             |
| Network backlog               | \\(L_s-L_r\\)                                             |
| Durability backlog            | \\(L_r-L_f\\)                                             |
| Replay backlog                | \\(L_f-L_a\\)                                             |
| Total visibility gap          | \\(L_c-L_a\\)                                             |
| Backlog growth                | \\(\max(0,B_0+(g-r)t)\\)                                  |
| Catch-up time                 | \\(B/(r-g)\\), when \\(r>g\\)                             |
| Bandwidth-delay product       | \\(Bandwidth\times RTT\\)                                 |
| Compression demand            | \\(cg\\)                                                  |
| Synchronous commit latency    | \\(T_p+\max(T_l,RTT+T_f)\\)                               |
| Group commit throughput bound | \\(BatchSize/FlushDuration\\)                             |
| Parallel replay speedup       | \\(1/(s+(1-s)/n)\\)                                       |
| Retained-log exhaustion time  | \\(F/g_r\\)                                               |
| Replica read eligibility      | Compatible history and \\(L_a\geq L\_{\text{required}}\\) |
| Potential write dependency    | \\(W_i\cap W_j\neq\varnothing\\)                          |

## **16.8 Complete replication mental model**

## **16.9 Critical engineering conclusions**

| Concept                  | What to retain                                      |
| ------------------------ | --------------------------------------------------- |
| Physical replication     | Reconstructs storage-engine state                   |
| Logical replication      | Reconstructs logical data changes                   |
| LSN                      | Identifies engine-specific log history              |
| GTID                     | Identifies replicated transactions                  |
| Remote flush             | Establishes a durability boundary                   |
| Remote apply             | Establishes a stronger visibility boundary          |
| Group commit             | Amortizes durability overhead                       |
| Parallel apply           | Exploits transaction independence                   |
| Replication slots        | Preserve history but introduce retention risk       |
| Relay logs               | Decouple reception from application                 |
| Replication lag          | Multiple independent pipeline gaps                  |
| Consistency tokens       | Control eligibility for freshness-sensitive reads   |
| Divergence               | Requires history investigation, not merely restart  |
| Financial reconciliation | Verifies business completeness beyond engine health |

**The central principle of Lesson 37: replication is an ordered, durability-aware state reconstruction pipeline. Receiving a transaction, preserving it durably and making it visible are separate engineering events.**

## **16.10 Verification and limitations**

| Area                                       | Verification status        |
| ------------------------------------------ | -------------------------- |
| Actual BankDBRE v0.4 archive extracted     | Completed                  |
| Six inherited source files preserved       | Completed                  |
| New replication implementation             | Completed                  |
| New replication tests                      | 10 passed                  |
| Inherited regression tests                 | 26 passed                  |
| Total actual test execution                | 36 passed in 0.125 seconds |
| Real SQLite backup/restore inherited tests | Executed                   |
| Simulated replication crash tests          | Executed                   |
| Replication-to-DR validation integration   | Executed                   |
| Live SQL Server replication experiments    | Not executed               |
| Live PostgreSQL replication experiments    | Not executed               |
| Live MySQL replication experiments         | Not executed               |
| Production replication benchmark           | Not performed              |
| Official documentation live revalidation   | Not performed              |
| Source-code checkout and inspection        | Not performed              |

I selected an in-memory, sequential, single-history replication model for BankDBRE v0.5 rather than implementing a complete networked replication engine.

The mathematical throughput figures, latency examples, dashboard values and banking incidents are illustrative. The automated test count and execution duration are actual measurements.

The source-code maps and official references are provided for further investigation but were not independently revalidated against current releases during this lesson.

# **Learning progress**

Master curriculum coverage

# **37 / 104 lessons**

# **35.6%**

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

5/12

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

2 phases covered · Phase 03 is 41.7% covered · 67 lessons remaining. Curriculum coverage does not imply mastery or completion of every laboratory.

## **Phase 03 — BankDBRE capstone progression**

| Version  | Lesson | Capability                                  | Status              |
| -------- | ------ | ------------------------------------------- | ------------------- |
| v0.1     | 33     | Reliability baseline and SLO engineering    | Covered             |
| v0.2     | 34     | HA policy simulation                        | Covered             |
| v0.3     | 35     | Backup and restore validation               | 16 tests            |
| v0.4     | 36     | Disaster recovery orchestration             | 26 tests            |
| **v0.5** | **37** | **Replication and consistency engineering** | **36 tests passed** |
| v0.6     | 38     | Production maintenance automation           | Next                |
| v0.7     | 39     | Capacity forecasting                        | Pending             |
| v0.8     | 40     | Unified observability                       | Pending             |
| v0.9     | 41     | Incident response automation                | Pending             |
| v0.10    | 42     | Fault injection                             | Pending             |
| v0.11    | 43     | Zero-downtime migration                     | Pending             |
| v1.0     | 44     | Integrated enterprise DBRE platform         | Pending             |

010203040v0.2v0.3v0.4v0.5

# **Next lesson — Lesson 38**

## **Advanced Production Maintenance**

Having established reliability objectives, HA, backup, disaster recovery and replication, we will investigate how to maintain production databases without unnecessarily disrupting these guarantees.

The next lesson connects physical storage maintenance, statistics, MVCC cleanup, transaction log retention, workload scheduling and reliability-aware automation.

| Area        | Upcoming coverage                                                          |
| ----------- | -------------------------------------------------------------------------- |
| SQL Server  | Index maintenance, statistics, DBCC, VLFs, online and resumable operations |
| PostgreSQL  | VACUUM, autovacuum, freezing, bloat, REINDEX, ANALYZE                      |
| MySQL       | InnoDB purge, history list, online DDL, OPTIMIZE and ANALYZE               |
| Reliability | Maintenance budgets, replication impact and workload protection            |
| Automation  | Policy-driven maintenance scheduling and safety gates                      |
| Capstone    | BankDBRE v0.5 → v0.6                                                       |

### **Reusable lesson prompt**

Start Lesson 38 — Advanced Production Maintenance. Continue Phase 03 Database Reliability Engineering with SQL Server, PostgreSQL and MySQL InnoDB production database maintenance principles, preventive versus corrective maintenance, maintenance windows, workload-aware scheduling, index fragmentation versus page density, index rebuild versus reorganize, fill factor, page splits, online and resumable index operations, low-priority locking, statistics maintenance, cardinality estimation impact, SQL Server DBCC CHECKDB, physical consistency checks, transaction log maintenance, virtual log files, log truncation, file growth, TempDB maintenance, PostgreSQL MVCC cleanup, VACUUM, autovacuum internals, dead tuples, visibility maps, free space maps, transaction ID wraparound, freezing, vacuum cost throttling, long-running transactions, table and index bloat, REINDEX CONCURRENTLY, ANALYZE, MySQL InnoDB purge threads, undo retention, history list length, change buffering, persistent statistics, ANALYZE TABLE, OPTIMIZE TABLE, online DDL, instant versus in-place versus copy algorithms, metadata locking, maintenance I/O and CPU budgets, replication backlog impact, backup coordination, maintenance risk assessment, workload forecasting, automated maintenance decision policies, safe cancellation and resumption, production runbooks, observability, source-code investigation, enterprise banking scenarios, controlled laboratories, architecture decision records and BankDBRE v0.5 to v0.6 implementation based on the actual previous package. Follow our established 16-section learning standard. Distinguish actual measurements from illustrative examples and execute available implementation tests. No knowledge assessment.

&#x20;Copy promptStart Lesson 38&#x20;
