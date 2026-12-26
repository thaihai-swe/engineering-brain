# **Lesson 36 — Disaster Recovery Engineering**

**Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum**

Phase 03 — Database Reliability Engineering (DBRE)

Master curriculum

# **36 / 104**

34.6% curriculum coverage

Phase 03 — DBRE

# **4 / 12**

33.3% phase coverage

Previous lesson Backup & Restore Engineering

Current project **BankDBRE v0.4**

Engineering level **Senior / Principal**

Knowledge assessment None

Lesson 34 addressed high availability, leadership, quorum and fencing. Lesson 35 addressed backup chains, point-in-time recovery, immutable repositories and financial reconciliation.

Lesson 36 integrates these capabilities into **disaster recovery at the business-service level**.

A database that has successfully recovered is not necessarily a recovered banking service. Applications, identity systems, encryption keys, network routes, messaging infrastructure, external settlement systems and financial correctness must also be restored.

# **1. Fundamental theory — Disaster recovery**

## **1.1 High availability versus disaster recovery versus business continuity**

These disciplines address different failure scopes.

| Dimension          | High availability (HA)             | Disaster recovery (DR)                | Business continuity (BC)                     |
| ------------------ | ---------------------------------- | ------------------------------------- | -------------------------------------------- |
| Primary objective  | Maintain service availability      | Recover from major disruption         | Continue essential business operations       |
| Typical failure    | Server, process, availability zone | Region, data center, major compromise | Technology, personnel, facilities, suppliers |
| Recovery mechanism | Failover                           | Regional recovery or reconstruction   | Technical and organizational alternatives    |
| Time horizon       | Seconds to minutes                 | Minutes to days                       | Entire disruption lifecycle                  |
| Scope              | Technical components               | Technology and service dependencies   | Whole organization                           |
| Primary metrics    | Availability, failover duration    | RPO, RTO                              | MTD, business impact                         |

Conceptual relationship between the three resilience disciplines.

## **1.2 Disaster classification**

A disaster does not necessarily involve physical destruction.

| Disaster category   | Examples                                        |
| ------------------- | ----------------------------------------------- |
| Infrastructure      | Regional power failure, storage failure         |
| Network             | Regional isolation, routing failure             |
| Data                | Widespread corruption, accidental deletion      |
| Security            | Ransomware, privileged identity compromise      |
| Cloud control plane | Resource-management service disruption          |
| Dependency          | Identity provider, DNS or key-management outage |
| Operational         | Failed deployment, destructive automation       |
| Supplier            | Payment network or telecommunications outage    |

Different disasters require different recovery strategies.

For example, promoting an asynchronous replica may address regional infrastructure loss, but it may be inappropriate when a destructive transaction has already replicated to that region.

## **1.3 Business impact analysis (BIA)**

Business impact analysis identifies the consequences of service disruption and determines which recovery capabilities the organization needs.

A BIA should establish:

- Critical business processes and their owners.
- Financial, operational, customer and regulatory consequences of downtime.
- Maximum tolerable disruption.
- Acceptable data-loss exposure.
- Minimum viable service capacity.
- Internal and external dependencies.
- Recovery priorities and required resources.

For a banking platform, the core ledger, payment authorization, settlement processing, reconciliation, reporting and analytics may require different recovery tiers.

## **1.4 Recovery tiers**

The following is a proposed educational banking classification, not a regulatory requirement.

| Tier   | Example service              | RPO      | RTO      |
| ------ | ---------------------------- | -------- | -------- |
| Tier 0 | Core financial ledger        | 0–60 sec | 5–30 min |
| Tier 1 | Payment processing           | 60 sec   | 30 min   |
| Tier 2 | Customer account services    | 5 min    | 1 hour   |
| Tier 3 | Reconciliation and reporting | 1 hour   | 4 hours  |
| Tier 4 | Historical analytics         | 24 hours | 48 hours |

A zero-RPO requirement must be defined precisely: zero loss of which transactions, acknowledged at which boundary, under which failure assumptions?

## **1.5 Maximum tolerable downtime**

Maximum tolerable downtime (MTD), sometimes discussed alongside maximum tolerable period of disruption (MTPD), describes the point beyond which disruption produces unacceptable business consequences.

Recovery time objective (RTO) should fit inside this limit.

A simplified planning constraint is:

\\[ RTO+WRT\leq MTD \\]

Where WRT is work recovery time: the time needed for remaining business verification, backlog processing and operational recovery after technical restoration.

Avoid counting these activities twice if the organization's RTO already includes them.

Example:

```plaintext
Maximum tolerable downtime:  120 minutes
Technical recovery objective: 30 minutes
Business work recovery:       45 minutes
Remaining contingency:        45 minutes
```

## **1.6 Disaster recovery objectives**

Actual recovery-point loss can be expressed as:

\\[ RPO\_{\text{actual}}=t\_{\text{failure}}-t\_{\text{recoverable}} \\]

Actual service recovery duration:

\\[ RTO\_{\text{actual}}=t\_{\text{service validated}}-t\_{\text{failure}} \\]

For financial systems, elapsed time alone is insufficient. Also measure missing acknowledged operations, affected monetary amounts, duplicate effects and unsettled transactions.

# **2. Mathematical foundations of disaster recovery**

## **2.1 Regional failure probability**

In Lesson 34, we considered independent component failures and quorum availability.

Regional disaster recovery requires a more realistic model because failures may be correlated.

Suppose two regions each have an unavailability probability of:

\\[ q_A=q_B=0.001 \\]

Under independence:

\\[ P(A\cap B)=q_Aq_B=0.000001 \\]

This corresponds to theoretical combined infrastructure availability of:

\\[ 1-0.000001=99.9999\\% \\]

However, the independence assumption may be invalid.

Both regions could depend on the same identity provider, administrative account, DNS provider, software deployment pipeline or cryptographic key hierarchy.

A more useful conditional model is:

\\[ P(A\cap B)=P(A)P(B\mid A) \\]

If:

\\[ P(B\mid A)=0.1 \\]

Then:

\\[ P(A\cap B)=0.001\times0.1=0.0001 \\]

The joint failure probability becomes 100 times greater than the independent estimate.

These are illustrative probabilities, not measured cloud-region reliability statistics.

## **2.2 Common-cause failure model**

Let:

- \\(q_c\\): probability of a common-cause outage.
- \\(q_A,q_B\\): conditional regional failure probabilities when the common cause is absent.

Then:

\\[ Q\_{\text{system}}=q_c+(1-q_c)q_Aq_B \\]

Even excellent independent regional availability cannot compensate for a substantial common-cause failure probability.

| Shared dependency              | Common-cause exposure                            |
| ------------------------------ | ------------------------------------------------ |
| Microsoft Entra tenant         | Identity compromise or authentication disruption |
| Centralized DNS                | Both regions become unreachable                  |
| Shared deployment pipeline     | Faulty deployment reaches both regions           |
| Shared database credentials    | Compromise spreads across regions                |
| Shared key-management boundary | Both databases become inaccessible               |
| Shared backup administrator    | All recovery copies become vulnerable            |
| Shared application logic       | Incorrect transactions replicate everywhere      |

Multi-region architecture is not automatically multi-failure-domain architecture.

## **2.3 Cross-region synchronous commit latency**

A simplified synchronous replication commit model:

\\[ T\_{\text{commit}}\approx T\_{\text{local processing}}+ \max(T\_{\text{local flush}},RTT+T\_{\text{remote flush}}) \\]

Assume:

```plaintext
Local processing:       0.5 ms
Local log flush:        1.0 ms
Remote log flush:       1.5 ms
Cross-region RTT:      40.0 ms
```

Then:

\\[ T\_{\text{commit}}\approx0.5+\max(1,41.5) \\]

\\[ T\_{\text{commit}}\approx42\text{ ms} \\]

Without remote acknowledgment, the simplified local commit latency is approximately 1.5 ms.

Synchronous commitLocal commit

0 ms35 ms70 ms105 ms140 ms0510204080120

This is a simplified latency model. Actual engines use group commit, pipelining, batching and different acknowledgment semantics.

For a single serial transaction stream:

\\[ TPS\_{\max}\approx\frac{1000}{42}=23.8 \\]

This is not the maximum throughput of the entire database. Concurrent transaction streams can overlap waiting periods.

Using Little's Law, achieving 10,000 TPS with a mean transaction duration of 42 ms requires approximately:

\\[ L=\lambda W=10000\times0.042=420 \\]

Approximately 420 transactions would be in flight on average, assuming a stable workload.

## **2.4 Asynchronous replication backlog**

Let:

\\[ g=\text{source log generation rate} \\]

\\[ r=\text{effective remote durable receive rate} \\]

\\[ B=\text{unreplicated log backlog} \\]

The fluid approximation is:

\\[ B(t)=\max(0,B_0+(g-r)t) \\]

If \\(g>r\\), backlog grows.

If \\(r>g\\), backlog can shrink.

If \\(g=r\\), existing backlog does not drain.

Example:

```plaintext
Log generation:          120 MB/s
Remote durable receive:   80 MB/s
Duration:                 15 minutes
```

\\[ B=(120-80)\times900=36000\text{ MB} \\]

The resulting backlog is 36 GB.

After transport capacity increases to 200 MB/s:

\\[ T\_{\text{catch-up}}=\frac{36000}{200-120} \\]

\\[ T\_{\text{catch-up}}=450\text{ seconds} \\]

The system requires approximately 7.5 minutes to catch up while production continues generating logs.

## **2.5 Interactive regional replication capacity model**

### **Regional replication backlog simulator**

Source log generation**120 MB/s**

Remote durable receive rate**80 MB/s**

Degraded replication duration**15 min**

Receive rate after remediation**200 MB/s**

Accumulated backlog

# **36.00 GB**

Estimated catch-up time

# **7.5 min**

Approximate log-time exposure

# **300.0 sec**

Replication condition

Backlog growing

Illustrative constant-rate fluid model. Log-time exposure is not a verified transaction-level RPO.

## **2.6 Distinguishing transport lag from replay lag**

A replica can receive log records without having applied them.

\#chatgpt-mermaid-\_r_9o6\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9o6\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9o6\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9o6\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9o6\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9o6\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9o6\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9o6\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9o6\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9o6\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9o6\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9o6\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9o6\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9o6\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9o6\_ p{margin:0;}#chatgpt-mermaid-\_r_9o6\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9o6\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9o6\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9o6\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9o6\_ .label text,#chatgpt-mermaid-\_r_9o6\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9o6\_ .node rect,#chatgpt-mermaid-\_r_9o6\_ .node circle,#chatgpt-mermaid-\_r_9o6\_ .node ellipse,#chatgpt-mermaid-\_r_9o6\_ .node polygon,#chatgpt-mermaid-\_r_9o6\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9o6\_ .rough-node .label text,#chatgpt-mermaid-\_r_9o6\_ .node .label text,#chatgpt-mermaid-\_r_9o6\_ .image-shape .label,#chatgpt-mermaid-\_r_9o6\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9o6\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9o6\_ .rough-node .label,#chatgpt-mermaid-\_r_9o6\_ .node .label,#chatgpt-mermaid-\_r_9o6\_ .image-shape .label,#chatgpt-mermaid-\_r_9o6\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9o6\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9o6\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9o6\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9o6\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9o6\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9o6\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9o6\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9o6\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9o6\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9o6\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9o6\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9o6\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9o6\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9o6\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9o6\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9o6\_ .icon-shape,#chatgpt-mermaid-\_r_9o6\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9o6\_ .icon-shape p,#chatgpt-mermaid-\_r_9o6\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9o6\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9o6\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9o6\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9o6\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9o6\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9o6\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9o6\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9o6\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9o6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9o6\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9o6\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9o6\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9o6\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9o6\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9o6\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9o6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9o6\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9o6\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9o6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9o6\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9o6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9o6\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9o6\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9o6\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9o6\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9o6\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9o6\_ .node rect,#chatgpt-mermaid-\_r_9o6\_ .node circle,#chatgpt-mermaid-\_r_9o6\_ .node ellipse,#chatgpt-mermaid-\_r_9o6\_ .node polygon,#chatgpt-mermaid-\_r_9o6\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9o6\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9o6\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9o6\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9o6\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9o6\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Source committedSource log sentRemote receivedRemote durably flushedRemote replayedAvailable for queries

Define:

\\[ L_s=\text{source durable log position} \\]

\\[ L_d=\text{remote durable log position} \\]

\\[ L_a=\text{remote applied log position} \\]

For byte-addressable log positions on compatible histories:

\\[ B\_{\text{transport}}=L_s-L_d \\]

\\[ B\_{\text{replay}}=L_d-L_a \\]

Transport backlog primarily affects data-loss exposure.

Replay backlog primarily affects promotion duration and query freshness.

| Condition                    | Potential RPO impact                         | Potential RTO impact      |
| ---------------------------- | -------------------------------------------- | ------------------------- |
| Log not transmitted          | Yes                                          | Yes                       |
| Log received but not durable | Yes                                          | Yes                       |
| Log durable but not applied  | Usually recoverable under stated assumptions | Yes                       |
| Log applied                  | Lower exposure                               | Lower recovery processing |
| Transaction history diverged | Requires reconciliation                      | Potentially severe        |

Do not directly subtract SQL Server structured LSNs or MySQL GTID sets as though they were byte counters.

## **2.7 Financial data-loss exposure**

Suppose a payment platform processes 2,000 transactions per second.

An asynchronous replica is missing approximately 45 seconds of committed history.

\\[ N\_{\text{potentially missing}}=2000\times45=90000 \\]

If the average payment value is SGD 120:

\\[ V\_{\text{affected}}=90000\times120 \\]

\\[ V\_{\text{affected}}=\text{SGD }10.8\text{ million} \\]

This represents illustrative gross transaction value requiring investigation, not necessarily financial loss.

Some transactions may already exist in external payment networks, durable message systems or independent acknowledgment records.

## **2.8 Recovery critical-path mathematics**

A disaster recovery workflow is a directed acyclic graph (DAG).

For recovery task \\(i\\):

\\[ ES_i=\max\_{j\in pred(i)}EF_j \\]

\\[ EF_i=ES_i+d_i \\]

Where:

- \\(ES_i\\): earliest start.
- \\(EF_i\\): earliest finish.
- \\(d_i\\): task duration.
- \\(pred(i)\\): predecessor tasks.

The theoretical recovery duration is:

\\[ T\_{\text{recovery}}=\max_i EF_i \\]

This assumes sufficient resources and no unexpected failures or retries.

### **Example recovery dependency graph**

\#chatgpt-mermaid-\_r_9od\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9od\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9od\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9od\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9od\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9od\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9od\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9od\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9od\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9od\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9od\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9od\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9od\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9od\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9od\_ p{margin:0;}#chatgpt-mermaid-\_r_9od\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9od\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9od\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9od\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9od\_ .label text,#chatgpt-mermaid-\_r_9od\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9od\_ .node rect,#chatgpt-mermaid-\_r_9od\_ .node circle,#chatgpt-mermaid-\_r_9od\_ .node ellipse,#chatgpt-mermaid-\_r_9od\_ .node polygon,#chatgpt-mermaid-\_r_9od\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9od\_ .rough-node .label text,#chatgpt-mermaid-\_r_9od\_ .node .label text,#chatgpt-mermaid-\_r_9od\_ .image-shape .label,#chatgpt-mermaid-\_r_9od\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9od\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9od\_ .rough-node .label,#chatgpt-mermaid-\_r_9od\_ .node .label,#chatgpt-mermaid-\_r_9od\_ .image-shape .label,#chatgpt-mermaid-\_r_9od\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9od\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9od\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9od\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9od\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9od\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9od\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9od\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9od\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9od\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9od\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9od\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9od\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9od\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9od\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9od\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9od\_ .icon-shape,#chatgpt-mermaid-\_r_9od\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9od\_ .icon-shape p,#chatgpt-mermaid-\_r_9od\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9od\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9od\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9od\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9od\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9od\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9od\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9od\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9od\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9od\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9od\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9od\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9od\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9od\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9od\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9od\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9od\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9od\_ .node rect,#chatgpt-mermaid-\_r_9od\_ .node circle,#chatgpt-mermaid-\_r_9od\_ .node ellipse,#chatgpt-mermaid-\_r_9od\_ .node polygon,#chatgpt-mermaid-\_r_9od\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9od\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9od\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9od\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9od\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9od\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Declare disaster: 2mFence primary: 3mPrepare networking: 5mRecover identity and keys:4mPromote database: 4mStart applications: 3mReconcile: 6mTraffic cutover: 2m

### **Illustrative recovery schedule**

Sequential execution**29 minutes**

Dependency-aware execution**21 minutes**

Remaining margin against 30-minute RTO**9 minutes**

Critical-path optimization is often more effective than optimizing individual database recovery commands.

# **3. Internal architecture — Regional recovery patterns**

## **3.1 Cold standby**

The recovery region contains backups, infrastructure definitions and recovery procedures, but little or no running application infrastructure.

\#chatgpt-mermaid-\_r_9oo\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9oo\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9oo\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9oo\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9oo\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9oo\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9oo\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9oo\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9oo\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9oo\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9oo\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9oo\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9oo\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9oo\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9oo\_ p{margin:0;}#chatgpt-mermaid-\_r_9oo\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9oo\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9oo\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9oo\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9oo\_ .label text,#chatgpt-mermaid-\_r_9oo\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9oo\_ .node rect,#chatgpt-mermaid-\_r_9oo\_ .node circle,#chatgpt-mermaid-\_r_9oo\_ .node ellipse,#chatgpt-mermaid-\_r_9oo\_ .node polygon,#chatgpt-mermaid-\_r_9oo\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9oo\_ .rough-node .label text,#chatgpt-mermaid-\_r_9oo\_ .node .label text,#chatgpt-mermaid-\_r_9oo\_ .image-shape .label,#chatgpt-mermaid-\_r_9oo\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9oo\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9oo\_ .rough-node .label,#chatgpt-mermaid-\_r_9oo\_ .node .label,#chatgpt-mermaid-\_r_9oo\_ .image-shape .label,#chatgpt-mermaid-\_r_9oo\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9oo\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9oo\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9oo\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9oo\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9oo\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9oo\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9oo\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9oo\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9oo\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9oo\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9oo\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9oo\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9oo\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9oo\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9oo\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9oo\_ .icon-shape,#chatgpt-mermaid-\_r_9oo\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9oo\_ .icon-shape p,#chatgpt-mermaid-\_r_9oo\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9oo\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9oo\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9oo\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9oo\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9oo\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9oo\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9oo\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9oo\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9oo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9oo\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9oo\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9oo\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9oo\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9oo\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9oo\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9oo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9oo\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9oo\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9oo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9oo\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9oo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9oo\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9oo\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9oo\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9oo\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9oo\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9oo\_ .node rect,#chatgpt-mermaid-\_r_9oo\_ .node circle,#chatgpt-mermaid-\_r_9oo\_ .node ellipse,#chatgpt-mermaid-\_r_9oo\_ .node polygon,#chatgpt-mermaid-\_r_9oo\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9oo\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9oo\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9oo\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9oo\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9oo\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Production regionProtected backupsProvision recovery regionRestore databaseDeploy applicationResume serviceDisaster recovery

Characteristics:

- Lowest standing infrastructure cost.
- Strong historical recovery capability when backups are independently protected.
- Longer provisioning and restore duration.
- Greater exposure to capacity shortages during widespread incidents.

Suitable for lower-criticality services with relatively generous RTO requirements.

## **3.2 Pilot-light architecture**

Essential recovery components remain operational, while the remaining infrastructure is provisioned or scaled during recovery.

Examples include a remote database replica, private networking, identity integration and an artifact repository.

Application compute may be stopped or minimally deployed.

## **3.3 Warm standby**

A functional but reduced-capacity service exists in the recovery region.

During recovery:

1. Fence the original primary.
2. Promote the recovery database.
3. Scale application infrastructure.
4. Validate service dependencies.
5. Reconcile financial state.
6. Redirect traffic.

Warm standby provides faster recovery than cold standby but introduces continuous infrastructure cost.

## **3.4 Hot standby**

The recovery environment is continuously running and provisioned for rapid service restoration.

Database replication, networking, identity, application deployment and monitoring are maintained continuously.

Hot standby reduces infrastructure preparation time but does not eliminate fencing, promotion, transaction reconciliation or traffic failover.

## **3.5 Recovery architecture comparison**

**Cold standby**

Provision and restore after disaster

**Pilot light**

Essential data and infrastructure maintained

**Warm standby**

Functional reduced-capacity environment

**Hot standby**

Continuously provisioned recovery environment

Solid green components represent continuously maintained capabilities; dashed components require provisioning or scaling.

| Architecture  | Standing cost | Typical recovery speed | Operational complexity |
| ------------- | ------------- | ---------------------- | ---------------------- |
| Cold          | Low           | Slow                   | Moderate               |
| Pilot light   | Low–medium    | Moderate               | Moderate               |
| Warm          | Medium–high   | Fast                   | High                   |
| Hot           | High          | Very fast              | High                   |
| Active-active | High          | Potentially continuous | Very high              |

These are relative classifications, not guaranteed RTO values.

## **3.6 Active-passive regional architecture**

\#chatgpt-mermaid-\_r_9p4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9p4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9p4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9p4\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9p4\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9p4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9p4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9p4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9p4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9p4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9p4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9p4\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9p4\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9p4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9p4\_ p{margin:0;}#chatgpt-mermaid-\_r_9p4\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9p4\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9p4\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9p4\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9p4\_ .label text,#chatgpt-mermaid-\_r_9p4\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9p4\_ .node rect,#chatgpt-mermaid-\_r_9p4\_ .node circle,#chatgpt-mermaid-\_r_9p4\_ .node ellipse,#chatgpt-mermaid-\_r_9p4\_ .node polygon,#chatgpt-mermaid-\_r_9p4\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9p4\_ .rough-node .label text,#chatgpt-mermaid-\_r_9p4\_ .node .label text,#chatgpt-mermaid-\_r_9p4\_ .image-shape .label,#chatgpt-mermaid-\_r_9p4\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9p4\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9p4\_ .rough-node .label,#chatgpt-mermaid-\_r_9p4\_ .node .label,#chatgpt-mermaid-\_r_9p4\_ .image-shape .label,#chatgpt-mermaid-\_r_9p4\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9p4\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9p4\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9p4\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9p4\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9p4\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9p4\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9p4\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9p4\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9p4\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9p4\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9p4\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9p4\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9p4\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9p4\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9p4\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9p4\_ .icon-shape,#chatgpt-mermaid-\_r_9p4\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9p4\_ .icon-shape p,#chatgpt-mermaid-\_r_9p4\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9p4\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9p4\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9p4\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9p4\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9p4\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9p4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9p4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9p4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9p4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9p4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9p4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9p4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9p4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9p4\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9p4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9p4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9p4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9p4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9p4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9p4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9p4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9p4\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9p4\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9p4\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9p4\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9p4\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9p4\_ .node rect,#chatgpt-mermaid-\_r_9p4\_ .node circle,#chatgpt-mermaid-\_r_9p4\_ .node ellipse,#chatgpt-mermaid-\_r_9p4\_ .node polygon,#chatgpt-mermaid-\_r_9p4\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9p4\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9p4\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9p4\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9p4\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9p4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CustomersGlobal traffic routingRegion A applicationsRegion A primary databaseLocal synchronous standbyRegion B databaseRegion B standbyapplicationsIndependent immutablebackupAsync replicationRecovery route

Only one region owns database write authority at a time.

This is generally easier to reason about for a strongly consistent financial ledger.

## **3.7 Active-active regional architecture**

Both regions serve application traffic.

However, active-active application deployment does not necessarily mean multi-primary database writes.

There are several distinct patterns.

| Pattern                                             | Write authority                         |
| --------------------------------------------------- | --------------------------------------- |
| Active-active applications, single database primary | One database region                     |
| Partitioned active-active                           | One writer per partition                |
| Globally consistent distributed database            | Coordinated consensus                   |
| Asynchronous multi-primary                          | Multiple writers with conflict handling |

For financial balances, unrestricted asynchronous multi-primary writes are particularly difficult to make correct.

Suppose two regions independently observe an available balance of SGD 100.

```plaintext
Region A authorizes withdrawal of SGD 80.
Region B authorizes withdrawal of SGD 80.
```

Each regional operation appears locally valid.

Combined:

\\[ 100-80-80=-60 \\]

Conflict resolution after replication cannot undo an external cash withdrawal that has already occurred.

Possible solutions include account ownership, strongly coordinated transactions, escrow-style allocation of spending rights or explicit business restrictions.

## **3.8 Failure-domain architecture**

A robust regional design separates:

| Failure domain        | Required consideration                           |
| --------------------- | ------------------------------------------------ |
| Compute               | Independent regional capacity                    |
| Storage               | Independent durable data copies                  |
| Network               | Separate routing and connectivity                |
| Identity              | Recoverable administrative access                |
| Keys                  | Recoverable cryptographic material               |
| Deployment            | Independent access to trusted artifacts          |
| Operations            | Documented recovery ownership                    |
| Backup                | Protection from shared administrative compromise |
| External integrations | Alternative connectivity and reconciliation      |

# **4. Implementation internals — Disaster recovery control plane**

## **4.1 Disaster declaration**

A disaster declaration is an operational authorization to execute recovery procedures that may change write authority, expose data loss or redirect customer traffic.

It should establish:

| Evidence          | Purpose                                            |
| ----------------- | -------------------------------------------------- |
| Incident identity | Correlate actions and audit records                |
| Failure scope     | Distinguish local failure from regional disaster   |
| Primary status    | Determine whether the original writer is reachable |
| Replica state     | Assess recoverable transaction history             |
| Estimated RPO     | Establish potential data-loss exposure             |
| Recovery target   | Select the authoritative recovery region           |
| Approval          | Authorize potentially irreversible operations      |

A health probe failure alone is not sufficient evidence that a database primary has stopped accepting writes.

## **4.2 Disaster recovery state machine**

\#chatgpt-mermaid-\_r_9pf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9pf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9pf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9pf\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9pf\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9pf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9pf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9pf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9pf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9pf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9pf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9pf\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9pf\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9pf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9pf\_ p{margin:0;}#chatgpt-mermaid-\_r_9pf\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9pf\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_9pf\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_9pf\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9pf\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9pf\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_9pf\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_9pf\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_9pf\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_9pf\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9pf\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_9pf\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_9pf\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_9pf\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9pf\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9pf\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9pf\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9pf\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9pf\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_9pf\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9pf\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9pf\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_9pf\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_9pf\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9pf\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9pf\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9pf\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9pf\_ .cluster-label,#chatgpt-mermaid-\_r_9pf\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9pf\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_9pf\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9pf\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_9pf\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_9pf\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9pf\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_9pf\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_9pf\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9pf\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_9pf\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_9pf\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_9pf\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9pf\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9pf\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_9pf\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_9pf\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_9pf\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9pf\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_9pf\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_9pf\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9pf\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9pf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9pf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9pf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9pf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9pf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9pf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9pf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9pf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9pf\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9pf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9pf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9pf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9pf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9pf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9pf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9pf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9pf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}NormalSuspectedDisasterDeclaredFencedPromotedIsolatedValidatingBlockedReadyServingDRResynchronizingFailbackReadyFalse alarmAuthorizedValidation failedRemediationValidation passedCutover approvedControlled failback

The control plane must distinguish between:

- Database promotion.
- Application readiness.
- Financial validation.
- Customer traffic authorization.

They are separate milestones.

## **4.3 Split-brain prevention**

Split brain occurs when multiple nodes or regions believe they possess authoritative write access.

\#chatgpt-mermaid-\_r_9pm\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9pm\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9pm\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9pm\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9pm\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9pm\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9pm\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9pm\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9pm\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9pm\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9pm\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9pm\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9pm\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9pm\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9pm\_ p{margin:0;}#chatgpt-mermaid-\_r_9pm\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9pm\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9pm\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9pm\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9pm\_ .label text,#chatgpt-mermaid-\_r_9pm\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9pm\_ .node rect,#chatgpt-mermaid-\_r_9pm\_ .node circle,#chatgpt-mermaid-\_r_9pm\_ .node ellipse,#chatgpt-mermaid-\_r_9pm\_ .node polygon,#chatgpt-mermaid-\_r_9pm\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9pm\_ .rough-node .label text,#chatgpt-mermaid-\_r_9pm\_ .node .label text,#chatgpt-mermaid-\_r_9pm\_ .image-shape .label,#chatgpt-mermaid-\_r_9pm\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9pm\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9pm\_ .rough-node .label,#chatgpt-mermaid-\_r_9pm\_ .node .label,#chatgpt-mermaid-\_r_9pm\_ .image-shape .label,#chatgpt-mermaid-\_r_9pm\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9pm\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9pm\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9pm\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9pm\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9pm\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9pm\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9pm\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9pm\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9pm\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9pm\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9pm\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9pm\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9pm\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9pm\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9pm\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9pm\_ .icon-shape,#chatgpt-mermaid-\_r_9pm\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9pm\_ .icon-shape p,#chatgpt-mermaid-\_r_9pm\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9pm\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9pm\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9pm\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9pm\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9pm\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9pm\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9pm\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9pm\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9pm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9pm\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9pm\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9pm\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9pm\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9pm\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9pm\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9pm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9pm\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9pm\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9pm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9pm\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9pm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9pm\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9pm\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9pm\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9pm\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9pm\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9pm\_ .node rect,#chatgpt-mermaid-\_r_9pm\_ .node circle,#chatgpt-mermaid-\_r_9pm\_ .node ellipse,#chatgpt-mermaid-\_r_9pm\_ .node polygon,#chatgpt-mermaid-\_r_9pm\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9pm\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9pm\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9pm\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9pm\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9pm\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Network partitionOriginal primary still runningRecovery replica unreachablefrom primaryAccepts writesUnsafe promotionAccepts conflicting writesDivergent financial histories

The correct design requires an enforceable mechanism that prevents the old primary from continuing authoritative writes.

### **Fencing mechanisms**

| Mechanism                 | Description                                        |
| ------------------------- | -------------------------------------------------- |
| Quorum-based authority    | Requires majority or consensus decision            |
| Storage fencing           | Revokes access to authoritative storage            |
| STONITH                   | Forces the previous node offline                   |
| Network fencing           | Blocks relevant write paths                        |
| Credential revocation     | Prevents authorized application writes             |
| Lease and epoch fencing   | Rejects operations from obsolete leaders           |
| Provider-managed failover | Uses supported service-specific authority controls |

Network isolation and credential revocation may be insufficient if existing sessions, background processes or alternative network paths remain active.

## **4.4 Fencing tokens and leadership epochs**

Suppose the original primary owns epoch 41.

After a valid failover, the recovery primary owns epoch 42.

A protected resource must reject operations using obsolete epochs.

```python
def authorize_write(request_epoch, authoritative_epoch):
    if request_epoch != authoritative_epoch:
        raise RuntimeError("Stale write authority")
```

The important requirement is that the authoritative epoch must be enforced by the actual protected resource or a sufficiently strong coordination mechanism.

A token checked only in one application process cannot fence another independent database writer.

## **4.5 Quorum across regions**

Consider three voting members:

```plaintext
Region A: 2 voters
Region B: 1 voter
```

If Region A disappears, Region B has only one of three votes.

It cannot form a majority.

This architecture may tolerate individual node failures but not the loss of Region A.

A third independent voting location can help certain two-region architectures, subject to the database's supported quorum model.

A witness provides voting assistance; it does not necessarily contain recoverable database data.

## **4.6 Lease safety**

A lease-based authority design depends on assumptions concerning:

- Clock drift.
- Lease duration.
- Process pauses.
- Network partitions.
- Renewal behavior.
- Enforcement of expiration.
- Durability of leadership transitions.

A process that pauses for longer than its lease must not resume issuing authoritative writes using its old lease.

This is why fencing tokens are often necessary in addition to lease expiry.

## **4.7 Failover versus switchover versus failback**

| Operation       | Meaning                                                 |
| --------------- | ------------------------------------------------------- |
| Switchover      | Planned transfer of authority                           |
| Failover        | Transfer following a failure                            |
| Forced failover | Recovery despite potentially incomplete synchronization |
| Failback        | Controlled return to a preferred region                 |
| Re-seeding      | Rebuilding a replica from authoritative history         |

Failback is not simply reversing the original failover command.

After recovery-region writes have occurred, the former primary may contain divergent history.

## **4.8 Recovery orchestration properties**

A production DR orchestrator should support:

- Idempotent operations.
- Durable workflow state.
- Explicit preconditions.
- Bounded retries and timeouts.
- Independent approval gates.
- Recovery from interrupted orchestration.
- Engine-specific authority checks.
- Tamper-evident audit records.
- Safe handling of uncertain outcomes.

A failed API request does not necessarily mean the underlying operation failed. The orchestrator must inspect actual resource state before retrying a promotion.

# **5. SQL Server regional disaster recovery**

## **5.1 Availability Groups across regions**

SQL Server Always On Availability Groups provide database replication between availability replicas.

A common regional architecture uses synchronous replication locally and asynchronous replication to a remote region.

\#chatgpt-mermaid-\_r_9q7\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9q7\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9q7\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9q7\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9q7\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9q7\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9q7\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9q7\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9q7\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9q7\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9q7\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9q7\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9q7\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9q7\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9q7\_ p{margin:0;}#chatgpt-mermaid-\_r_9q7\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9q7\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9q7\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9q7\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9q7\_ .label text,#chatgpt-mermaid-\_r_9q7\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9q7\_ .node rect,#chatgpt-mermaid-\_r_9q7\_ .node circle,#chatgpt-mermaid-\_r_9q7\_ .node ellipse,#chatgpt-mermaid-\_r_9q7\_ .node polygon,#chatgpt-mermaid-\_r_9q7\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9q7\_ .rough-node .label text,#chatgpt-mermaid-\_r_9q7\_ .node .label text,#chatgpt-mermaid-\_r_9q7\_ .image-shape .label,#chatgpt-mermaid-\_r_9q7\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9q7\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9q7\_ .rough-node .label,#chatgpt-mermaid-\_r_9q7\_ .node .label,#chatgpt-mermaid-\_r_9q7\_ .image-shape .label,#chatgpt-mermaid-\_r_9q7\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9q7\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9q7\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9q7\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9q7\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9q7\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9q7\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9q7\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9q7\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9q7\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9q7\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9q7\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9q7\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9q7\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9q7\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9q7\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9q7\_ .icon-shape,#chatgpt-mermaid-\_r_9q7\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9q7\_ .icon-shape p,#chatgpt-mermaid-\_r_9q7\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9q7\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9q7\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9q7\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9q7\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9q7\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9q7\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9q7\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9q7\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9q7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9q7\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9q7\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9q7\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9q7\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9q7\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9q7\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9q7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9q7\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9q7\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9q7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9q7\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9q7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9q7\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9q7\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9q7\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9q7\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9q7\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9q7\_ .node rect,#chatgpt-mermaid-\_r_9q7\_ .node circle,#chatgpt-mermaid-\_r_9q7\_ .node ellipse,#chatgpt-mermaid-\_r_9q7\_ .node polygon,#chatgpt-mermaid-\_r_9q7\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9q7\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9q7\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9q7\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9q7\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9q7\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Region BRegion ARemote secondaryPrimaryLocal secondarySynchronous commitAsynchronous commit

Local synchronous commit can protect acknowledged transactions under supported failover conditions.

Remote asynchronous commit reduces cross-region latency but permits data-loss exposure.

## **5.2 Synchronous versus asynchronous commit**

| Property                    | Synchronous commit                              | Asynchronous commit                |
| --------------------------- | ----------------------------------------------- | ---------------------------------- |
| Commit acknowledgment       | May wait for required remote log hardening      | Does not wait for remote hardening |
| Cross-region latency impact | Significant                                     | Lower                              |
| Data-loss exposure          | Lower under appropriate synchronized conditions | Potentially nonzero                |
| Network disruption          | May affect commit behavior or protection level  | Backlog grows                      |
| Typical usage               | Local HA                                        | Regional DR                        |

Synchronous commit mode alone does not guarantee zero loss under every failure condition. Replica synchronization state, required synchronized secondaries and failover policy matter.

## **5.3 Distributed Availability Groups**

A Distributed Availability Group (DAG) connects two underlying Availability Groups.

\#chatgpt-mermaid-\_r_9qk\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9qk\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9qk\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9qk\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9qk\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9qk\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9qk\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9qk\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9qk\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9qk\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9qk\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9qk\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9qk\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9qk\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9qk\_ p{margin:0;}#chatgpt-mermaid-\_r_9qk\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9qk\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9qk\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9qk\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9qk\_ .label text,#chatgpt-mermaid-\_r_9qk\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9qk\_ .node rect,#chatgpt-mermaid-\_r_9qk\_ .node circle,#chatgpt-mermaid-\_r_9qk\_ .node ellipse,#chatgpt-mermaid-\_r_9qk\_ .node polygon,#chatgpt-mermaid-\_r_9qk\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9qk\_ .rough-node .label text,#chatgpt-mermaid-\_r_9qk\_ .node .label text,#chatgpt-mermaid-\_r_9qk\_ .image-shape .label,#chatgpt-mermaid-\_r_9qk\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9qk\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9qk\_ .rough-node .label,#chatgpt-mermaid-\_r_9qk\_ .node .label,#chatgpt-mermaid-\_r_9qk\_ .image-shape .label,#chatgpt-mermaid-\_r_9qk\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9qk\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9qk\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9qk\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9qk\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9qk\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9qk\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9qk\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9qk\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9qk\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9qk\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9qk\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9qk\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9qk\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9qk\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9qk\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9qk\_ .icon-shape,#chatgpt-mermaid-\_r_9qk\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9qk\_ .icon-shape p,#chatgpt-mermaid-\_r_9qk\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9qk\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9qk\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9qk\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9qk\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9qk\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9qk\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9qk\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9qk\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9qk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9qk\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9qk\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9qk\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9qk\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9qk\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9qk\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9qk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9qk\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9qk\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9qk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9qk\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9qk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9qk\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9qk\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9qk\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9qk\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9qk\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9qk\_ .node rect,#chatgpt-mermaid-\_r_9qk\_ .node circle,#chatgpt-mermaid-\_r_9qk\_ .node ellipse,#chatgpt-mermaid-\_r_9qk\_ .node polygon,#chatgpt-mermaid-\_r_9qk\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9qk\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9qk\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9qk\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9qk\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9qk\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Availability Group BAvailability Group AForwarderLocal secondaryGlobal primaryLocal secondaryDistributed AG transport

The forwarder is the primary replica of the receiving underlying AG, while receiving data from the distributed AG's global primary.

Benefits include separation of underlying AG infrastructures and regional recovery flexibility.

Important limitations include:

- Distributed AG failover requires supported manual procedures.
- Underlying AG synchronization and distributed synchronization are separate concerns.
- Listener and application routing require explicit design.
- SQL Server versions and platform configurations influence supported failover procedures.

## **5.4 SQL Server replication observability**

Run the following diagnostic query in an appropriate Availability Group environment:

```sql
SELECT
    ag.name AS availability_group,
    ar.replica_server_name,
    DB_NAME(drs.database_id) AS database_name,

    drs.is_local,
    drs.is_primary_replica,
    drs.synchronization_state_desc,
    drs.synchronization_health_desc,

    drs.log_send_queue_size AS send_queue_kb,
    drs.log_send_rate AS send_rate_kb_sec,

    drs.redo_queue_size AS redo_queue_kb,
    drs.redo_rate AS redo_rate_kb_sec,

    drs.last_sent_lsn,
    drs.last_hardened_lsn,
    drs.last_redone_lsn,
    drs.last_commit_time

FROM sys.dm_hadr_database_replica_states AS drs

JOIN sys.availability_replicas AS ar
    ON drs.replica_id = ar.replica_id

JOIN sys.availability_groups AS ag
    ON ar.group_id = ag.group_id;
```

Visibility differs depending on the replica where the query executes. Remote state information can be delayed.

### **Estimate redo duration**

Suppose:

```plaintext
Redo queue: 12,000,000 KB
Redo rate:      80,000 KB/s
```

\\[ T\_{\text{redo}}\approx\frac{12000000}{80000}=150\text{ seconds} \\]

This is an approximate backlog-drain estimate assuming stable replay throughput and no additional incoming redo.

It excludes promotion, database recovery, application readiness and reconciliation.

## **5.5 Planned Availability Group failover**

For a conventional AG, a supported planned failover can be initiated on an eligible synchronized secondary:

```sql
ALTER AVAILABILITY GROUP [BankingAG]
FAILOVER;
```

Preconditions include the appropriate replica configuration, synchronization state and authority to perform the operation.

This command is not a generic procedure for distributed AGs.

## **5.6 Forced failover**

A conventional AG may support forced failover with potential data loss:

```sql
ALTER AVAILABILITY GROUP [BankingAG]
FORCE_FAILOVER_ALLOW_DATA_LOSS;
```

**Production restriction:** this operation requires an approved disaster-recovery procedure, verification of the intended target, assessment of lost history and prevention of conflicting writes.

The presence of the words `ALLOW_DATA_LOSS` is significant. A successful command does not establish that all acknowledged payments survived.

## **5.7 SQL Server log shipping**

Log shipping uses recurring transaction log backup, copy and restore operations.

\#chatgpt-mermaid-\_r_9re\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9re\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9re\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9re\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9re\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9re\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9re\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9re\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9re\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9re\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9re\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9re\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9re\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9re\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9re\_ p{margin:0;}#chatgpt-mermaid-\_r_9re\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9re\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9re\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9re\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9re\_ .label text,#chatgpt-mermaid-\_r_9re\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9re\_ .node rect,#chatgpt-mermaid-\_r_9re\_ .node circle,#chatgpt-mermaid-\_r_9re\_ .node ellipse,#chatgpt-mermaid-\_r_9re\_ .node polygon,#chatgpt-mermaid-\_r_9re\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9re\_ .rough-node .label text,#chatgpt-mermaid-\_r_9re\_ .node .label text,#chatgpt-mermaid-\_r_9re\_ .image-shape .label,#chatgpt-mermaid-\_r_9re\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9re\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9re\_ .rough-node .label,#chatgpt-mermaid-\_r_9re\_ .node .label,#chatgpt-mermaid-\_r_9re\_ .image-shape .label,#chatgpt-mermaid-\_r_9re\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9re\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9re\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9re\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9re\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9re\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9re\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9re\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9re\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9re\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9re\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9re\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9re\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9re\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9re\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9re\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9re\_ .icon-shape,#chatgpt-mermaid-\_r_9re\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9re\_ .icon-shape p,#chatgpt-mermaid-\_r_9re\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9re\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9re\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9re\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9re\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9re\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9re\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9re\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9re\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9re\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9re\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9re\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9re\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9re\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9re\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9re\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9re\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9re\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9re\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9re\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9re\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9re\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9re\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9re\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9re\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9re\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9re\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9re\_ .node rect,#chatgpt-mermaid-\_r_9re\_ .node circle,#chatgpt-mermaid-\_r_9re\_ .node ellipse,#chatgpt-mermaid-\_r_9re\_ .node polygon,#chatgpt-mermaid-\_r_9re\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9re\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9re\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9re\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9re\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9re\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Primary databaseLog backup jobBackup shareRemote copy jobRestore jobSecondary databaseMonitoring

The secondary remains in an appropriate restoring or standby state.

Unlike Availability Groups, log shipping is based on backup artifacts rather than a continuously maintained AG transport session.

## **5.8 Log shipping RPO**

A simplified worst-case estimate:

\\[ RPO\approx T_b+T_c+T_r+T\_{\text{delay}} \\]

Where:

- \\(T_b\\): backup scheduling and completion delay.
- \\(T_c\\): copy scheduling and transfer delay.
- \\(T_r\\): restore scheduling and processing delay.
- \\(T\_{\text{delay}}\\): intentional restore delay.

For recoverable rather than already-applied history, copied durable log backups may reduce actual data-loss exposure.

An intentionally delayed secondary can help recover from certain destructive logical changes, provided the harmful log interval has not already been applied.

It is not a replacement for immutable backups.

## **5.9 Log shipping monitoring**

```sql
SELECT
    primary_server,
    primary_database,
    secondary_server,
    secondary_database,
    last_copied_file,
    last_copied_date,
    last_restored_file,
    last_restored_date,
    last_restored_latency

FROM msdb.dbo.log_shipping_monitor_secondary;
```

Monitor backup age, copy delay, restore delay, missing log files and secondary disk capacity.

## **5.10 SQL Server recovery dependencies**

Availability Group replication does not automatically reproduce every instance-level dependency.

Validate:

| Dependency           | Recovery concern                     |
| -------------------- | ------------------------------------ |
| SQL Server logins    | SID and authentication compatibility |
| SQL Agent jobs       | Duplicate or missing execution       |
| Linked servers       | Remote connectivity and credentials  |
| Certificates         | TDE and backup encryption            |
| Database master keys | Cryptographic accessibility          |
| Server permissions   | Authorization correctness            |
| SQL configuration    | Workload compatibility               |
| External file paths  | Imports, exports and integration     |
| Listener             | Client connectivity                  |

An application may fail after successful database promotion because its SQL login or required certificate is absent.

## **5.11 Application connection strings**

Representative .NET SQL Server connection string:

```plaintext
Server=tcp:banking-ag.example.internal,1433;
Database=BankingLedger;
Integrated Security=True;
Encrypt=True;
TrustServerCertificate=False;
MultiSubnetFailover=True;
Connect Timeout=15;
```

`MultiSubnetFailover=True` is useful for supported multi-subnet AG listener configurations.

It does not provide database fencing, transaction replay safety or guaranteed immediate recovery.

## **5.12 SQL Server source and internals boundary**

SQL Server is proprietary. Engineering analysis should distinguish documented behavior and observable interfaces from inferred internal algorithms.

Relevant diagnostic surfaces include:

- HADR dynamic management views.
- Always On health Extended Events.
- SQL Server error logs.
- Windows Server Failover Cluster diagnostics, where applicable.
- SQL Agent history.
- Query Store and wait statistics.

# **6. PostgreSQL regional disaster recovery**

## **6.1 Remote streaming replication**

PostgreSQL physical streaming replication continuously transfers WAL to standby servers.

\#chatgpt-mermaid-\_r_9ru\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9ru\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9ru\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9ru\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9ru\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9ru\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9ru\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9ru\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9ru\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9ru\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9ru\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9ru\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9ru\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9ru\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9ru\_ p{margin:0;}#chatgpt-mermaid-\_r_9ru\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9ru\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9ru\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9ru\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9ru\_ .label text,#chatgpt-mermaid-\_r_9ru\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9ru\_ .node rect,#chatgpt-mermaid-\_r_9ru\_ .node circle,#chatgpt-mermaid-\_r_9ru\_ .node ellipse,#chatgpt-mermaid-\_r_9ru\_ .node polygon,#chatgpt-mermaid-\_r_9ru\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9ru\_ .rough-node .label text,#chatgpt-mermaid-\_r_9ru\_ .node .label text,#chatgpt-mermaid-\_r_9ru\_ .image-shape .label,#chatgpt-mermaid-\_r_9ru\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9ru\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9ru\_ .rough-node .label,#chatgpt-mermaid-\_r_9ru\_ .node .label,#chatgpt-mermaid-\_r_9ru\_ .image-shape .label,#chatgpt-mermaid-\_r_9ru\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9ru\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9ru\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9ru\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9ru\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9ru\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9ru\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9ru\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9ru\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9ru\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9ru\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9ru\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9ru\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9ru\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9ru\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9ru\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9ru\_ .icon-shape,#chatgpt-mermaid-\_r_9ru\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9ru\_ .icon-shape p,#chatgpt-mermaid-\_r_9ru\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9ru\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9ru\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9ru\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9ru\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9ru\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9ru\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9ru\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9ru\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9ru\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9ru\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9ru\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9ru\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9ru\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9ru\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9ru\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9ru\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9ru\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9ru\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9ru\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9ru\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9ru\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9ru\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9ru\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9ru\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9ru\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9ru\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9ru\_ .node rect,#chatgpt-mermaid-\_r_9ru\_ .node circle,#chatgpt-mermaid-\_r_9ru\_ .node ellipse,#chatgpt-mermaid-\_r_9ru\_ .node polygon,#chatgpt-mermaid-\_r_9ru\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9ru\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9ru\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9ru\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9ru\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9ru\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Primary PostgreSQLWAL senderRemote WAL receiverDurable standby WALStartup / replay processHot standby queriesIndependent WAL archive

A regional standby can receive WAL through streaming replication and, when configured, retrieve missing required WAL from an archive.

## **6.2 Standby configuration**

Representative PostgreSQL configuration:

```ini
wal_level = replica

max_wal_senders = 10

max_replication_slots = 10

archive_mode = on

archive_command = '/usr/local/bin/archive-wal "%p" "%f"'
```

On a recovery standby:

```ini
primary_conninfo = 'host=pg-primary.example.internal port=5432 user=replicator sslmode=verify-full'

primary_slot_name = 'regional_dr'

restore_command = '/usr/local/bin/restore-wal "%f" "%p"'

hot_standby = on
```

The environment must also provide appropriate authentication, certificates, replication permissions and a `standby.signal` file.

Passwords should not be embedded in ordinary infrastructure repositories.

## **6.3 Synchronous replication acknowledgment levels**

PostgreSQL supports several `synchronous_commit` settings.

| Setting        | Relevant acknowledgment behavior                             |
| -------------- | ------------------------------------------------------------ |
| `off`          | Does not wait for local durable commit                       |
| `local`        | Waits for local WAL flush                                    |
| `remote_write` | Waits for configured synchronous standby OS-level write      |
| `on`           | Waits for local flush and required synchronous standby flush |
| `remote_apply` | Additionally waits for required standby replay               |

Remote waiting depends on an appropriate synchronous standby configuration.

Example:

```ini
synchronous_standby_names = 'ANY 1 (local_a, local_b)'
```

A remote regional standby may remain asynchronous while local standbys satisfy synchronous commit requirements.

## **6.4 PostgreSQL replication diagnostics**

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
        flush_lsn
    ) AS durable_receive_gap_bytes,

    pg_wal_lsn_diff(
        flush_lsn,
        replay_lsn
    ) AS replay_gap_bytes,

    write_lag,
    flush_lag,
    replay_lag

FROM pg_stat_replication;
```

The reported lag intervals are not direct predictions of how long a standby will take to catch up.

They can also be null during inactivity.

On the standby:

```sql
SELECT
    pg_is_in_recovery(),
    pg_last_wal_receive_lsn(),
    pg_last_wal_replay_lsn(),
    pg_last_xact_replay_timestamp();
```

A large difference between current time and the last replayed transaction timestamp does not necessarily mean replication is broken. The primary may simply be idle.

## **6.5 Replication slots and WAL retention**

Replication slots prevent required WAL from being removed prematurely under their configured retention behavior.

However, a disconnected regional standby can cause WAL retention to grow.

```sql
SELECT
    slot_name,
    slot_type,
    active,
    restart_lsn,

    pg_wal_lsn_diff(
        pg_current_wal_lsn(),
        restart_lsn
    ) AS retained_wal_bytes

FROM pg_replication_slots;
```

A slot retaining 100 MB/s of WAL for four hours may require:

\\[ 100\times4\times3600=1440000\text{ MB} \\]

Approximately 1.44 TB of WAL.

Retention limits such as `max_slot_wal_keep_size` can protect primary storage, but exceeding them may invalidate the standby's ability to continue from its previous position.

Capacity protection and replica recoverability must be designed together.

## **6.6 PostgreSQL promotion**

After authority and fencing requirements have been satisfied:

```sql
SELECT pg_promote(
    wait => true,
    wait_seconds => 60
);
```

Alternatively:

```bash
pg_ctl promote -D /var/lib/postgresql/data
```

Promotion creates a new writable history and timeline.

The original primary must not independently resume accepting authoritative writes.

## **6.7 Timeline divergence**

The former primary cannot safely rejoin merely by restarting streaming replication.

It must be reconciled and rewound or rebuilt from the new authoritative history.

## **6.8 pg_rewind**

`pg_rewind` can help synchronize a diverged PostgreSQL cluster with another copy of the same cluster.

Representative operation:

```bash
pg_rewind \
  --target-pgdata=/recovery/former-primary \
  --source-server="host=new-primary.example.internal dbname=postgres user=rewind_user sslmode=verify-full" \
  --progress
```

Important prerequisites include compatible cluster history, required WAL availability and the appropriate data checksum or `wal_log_hints` configuration, together with other documented requirements.

The target must be in a suitable stopped state.

If rewind prerequisites cannot be satisfied, create a fresh physical base backup.

## **6.9 PostgreSQL HA orchestration**

Common PostgreSQL ecosystem approaches include Patroni, repmgr and pg_auto_failover.

Patroni commonly coordinates leadership through a distributed configuration store.

\#chatgpt-mermaid-\_r_9tg\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9tg\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9tg\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9tg\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9tg\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9tg\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9tg\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9tg\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9tg\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9tg\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9tg\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9tg\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9tg\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9tg\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9tg\_ p{margin:0;}#chatgpt-mermaid-\_r_9tg\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9tg\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9tg\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9tg\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9tg\_ .label text,#chatgpt-mermaid-\_r_9tg\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9tg\_ .node rect,#chatgpt-mermaid-\_r_9tg\_ .node circle,#chatgpt-mermaid-\_r_9tg\_ .node ellipse,#chatgpt-mermaid-\_r_9tg\_ .node polygon,#chatgpt-mermaid-\_r_9tg\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9tg\_ .rough-node .label text,#chatgpt-mermaid-\_r_9tg\_ .node .label text,#chatgpt-mermaid-\_r_9tg\_ .image-shape .label,#chatgpt-mermaid-\_r_9tg\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9tg\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9tg\_ .rough-node .label,#chatgpt-mermaid-\_r_9tg\_ .node .label,#chatgpt-mermaid-\_r_9tg\_ .image-shape .label,#chatgpt-mermaid-\_r_9tg\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9tg\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9tg\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9tg\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9tg\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9tg\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9tg\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9tg\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9tg\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9tg\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9tg\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9tg\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9tg\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9tg\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9tg\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9tg\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9tg\_ .icon-shape,#chatgpt-mermaid-\_r_9tg\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9tg\_ .icon-shape p,#chatgpt-mermaid-\_r_9tg\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9tg\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9tg\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9tg\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9tg\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9tg\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9tg\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9tg\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9tg\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9tg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9tg\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9tg\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9tg\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9tg\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9tg\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9tg\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9tg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9tg\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9tg\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9tg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9tg\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9tg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9tg\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9tg\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9tg\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9tg\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9tg\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9tg\_ .node rect,#chatgpt-mermaid-\_r_9tg\_ .node circle,#chatgpt-mermaid-\_r_9tg\_ .node ellipse,#chatgpt-mermaid-\_r_9tg\_ .node polygon,#chatgpt-mermaid-\_r_9tg\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9tg\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9tg\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9tg\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9tg\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9tg\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Patroni node ADistributed configurationstorePatroni node BPatroni node CPostgreSQL APostgreSQL BPostgreSQL C

The distributed configuration store itself requires an appropriate quorum and failure-domain design.

Automatic failover across regions must account for network partitions, synchronous replication policy, data-loss tolerance and fencing.

## **6.10 PostgreSQL recovery source-code investigation**

| Source location                             | Engineering responsibility           |
| ------------------------------------------- | ------------------------------------ |
| `src/backend/replication/walsender.c`       | WAL transmission                     |
| `src/backend/replication/walreceiver.c`     | WAL reception                        |
| `src/backend/replication/syncrep.c`         | Synchronous replication coordination |
| `src/backend/replication/slot.c`            | Replication slots                    |
| `src/backend/access/transam/xlogrecovery.c` | WAL recovery                         |
| `src/backend/access/transam/timeline.c`     | Timeline handling                    |
| `src/backend/postmaster/startup.c`          | Startup and recovery process         |
| `src/bin/pg_rewind/`                        | Divergent cluster rewind             |

Use the source tree matching the deployed PostgreSQL release.

# **7. MySQL InnoDB regional disaster recovery**

## **7.1 Asynchronous replication architecture**

MySQL replication transfers binary log events from a source to a replica.

\#chatgpt-mermaid-\_r_9tn\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9tn\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9tn\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9tn\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9tn\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9tn\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9tn\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9tn\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9tn\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9tn\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9tn\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9tn\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9tn\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9tn\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9tn\_ p{margin:0;}#chatgpt-mermaid-\_r_9tn\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9tn\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9tn\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9tn\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9tn\_ .label text,#chatgpt-mermaid-\_r_9tn\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9tn\_ .node rect,#chatgpt-mermaid-\_r_9tn\_ .node circle,#chatgpt-mermaid-\_r_9tn\_ .node ellipse,#chatgpt-mermaid-\_r_9tn\_ .node polygon,#chatgpt-mermaid-\_r_9tn\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9tn\_ .rough-node .label text,#chatgpt-mermaid-\_r_9tn\_ .node .label text,#chatgpt-mermaid-\_r_9tn\_ .image-shape .label,#chatgpt-mermaid-\_r_9tn\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9tn\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9tn\_ .rough-node .label,#chatgpt-mermaid-\_r_9tn\_ .node .label,#chatgpt-mermaid-\_r_9tn\_ .image-shape .label,#chatgpt-mermaid-\_r_9tn\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9tn\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9tn\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9tn\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9tn\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9tn\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9tn\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9tn\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9tn\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9tn\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9tn\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9tn\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9tn\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9tn\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9tn\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9tn\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9tn\_ .icon-shape,#chatgpt-mermaid-\_r_9tn\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9tn\_ .icon-shape p,#chatgpt-mermaid-\_r_9tn\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9tn\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9tn\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9tn\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9tn\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9tn\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9tn\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9tn\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9tn\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9tn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9tn\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9tn\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9tn\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9tn\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9tn\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9tn\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9tn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9tn\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9tn\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9tn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9tn\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9tn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9tn\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9tn\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9tn\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9tn\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9tn\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9tn\_ .node rect,#chatgpt-mermaid-\_r_9tn\_ .node circle,#chatgpt-mermaid-\_r_9tn\_ .node ellipse,#chatgpt-mermaid-\_r_9tn\_ .node polygon,#chatgpt-mermaid-\_r_9tn\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9tn\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9tn\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9tn\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9tn\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9tn\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Source transactionBinary logBinlog senderReplica receiverRelay logReplica applierReplica InnoDB tables

The receiver and applier can progress at different rates.

A replica may have received transactions that are not yet applied.

Durability of received events depends on the relevant relay-log and replication configuration.

## **7.2 GTID architecture**

A Global Transaction Identifier identifies a transaction in replication history.

Conceptually:

```plaintext
source_uuid:transaction_number
```

Example:

```plaintext
aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:1-1000
```

GTID sets allow engineers to compare transaction identities rather than relying only on binary log filenames and positions.

## **7.3 Detect missing and divergent transactions**

Illustrative SQL:

```sql
SET @source_gtids =
    'aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:1-1000';

SET @replica_gtids =
    'aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:1-980';

SELECT GTID_SUBTRACT(
    @source_gtids,
    @replica_gtids
) AS missing_on_replica;
```

Expected result:

```plaintext
aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:981-1000
```

Check the reverse difference:

```sql
SELECT GTID_SUBTRACT(
    @replica_gtids,
    @source_gtids
) AS replica_only_transactions;
```

Replica-only GTIDs may indicate legitimate local activity or divergent history. They require investigation.

GTID completeness does not independently prove financial payload correctness.

## **7.4 MySQL replica diagnostics**

```sql
SHOW REPLICA STATUS\G
```

Important fields include:

| Field                   | Purpose                               |
| ----------------------- | ------------------------------------- |
| `Replica_IO_Running`    | Receiver status                       |
| `Replica_SQL_Running`   | Applier status                        |
| `Retrieved_Gtid_Set`    | Retrieved transaction identities      |
| `Executed_Gtid_Set`     | Executed transaction identities       |
| `Seconds_Behind_Source` | Approximate replication lag indicator |
| `Last_IO_Error`         | Transport failure                     |
| `Last_SQL_Error`        | Apply failure                         |
| `Relay_Log_Space`       | Relay-log storage usage               |

`Seconds_Behind_Source` is not a guaranteed measure of potential transaction loss.

## **7.5 MySQL Performance Schema replication monitoring**

```sql
SELECT
    CHANNEL_NAME,
    SERVICE_STATE,
    RECEIVED_TRANSACTION_SET,
    LAST_ERROR_NUMBER,
    LAST_ERROR_MESSAGE

FROM performance_schema.replication_connection_status;
```

Inspect parallel apply workers:

```sql
SELECT
    CHANNEL_NAME,
    WORKER_ID,
    SERVICE_STATE,
    LAST_APPLIED_TRANSACTION,
    APPLYING_TRANSACTION,
    LAST_ERROR_NUMBER,
    LAST_ERROR_MESSAGE

FROM performance_schema.replication_applier_status_by_worker;
```

These views help distinguish receiver failure, apply failure and worker-level bottlenecks.

## **7.6 Semi-synchronous replication**

MySQL semi-synchronous replication can require acknowledgment from a configured number of replicas before the source returns commit success.

The acknowledgment concerns receipt and logging of the relevant transaction events, not necessarily completion of transaction application.

Depending on configuration and timeout behavior, the source can revert to asynchronous replication.

Therefore:

> Semi-synchronous replication is not equivalent to a globally consistent multi-region consensus database.

Monitor whether the required protection is currently active rather than assuming that enabling the plugin permanently guarantees it.

## **7.7 MySQL InnoDB Cluster**

InnoDB Cluster uses Group Replication together with MySQL Shell administration and MySQL Router.

A typical local architecture:

\#chatgpt-mermaid-\_r_9v3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9v3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9v3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9v3\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9v3\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9v3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9v3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9v3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9v3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9v3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9v3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9v3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9v3\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9v3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9v3\_ p{margin:0;}#chatgpt-mermaid-\_r_9v3\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9v3\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9v3\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9v3\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9v3\_ .label text,#chatgpt-mermaid-\_r_9v3\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9v3\_ .node rect,#chatgpt-mermaid-\_r_9v3\_ .node circle,#chatgpt-mermaid-\_r_9v3\_ .node ellipse,#chatgpt-mermaid-\_r_9v3\_ .node polygon,#chatgpt-mermaid-\_r_9v3\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9v3\_ .rough-node .label text,#chatgpt-mermaid-\_r_9v3\_ .node .label text,#chatgpt-mermaid-\_r_9v3\_ .image-shape .label,#chatgpt-mermaid-\_r_9v3\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9v3\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9v3\_ .rough-node .label,#chatgpt-mermaid-\_r_9v3\_ .node .label,#chatgpt-mermaid-\_r_9v3\_ .image-shape .label,#chatgpt-mermaid-\_r_9v3\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9v3\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9v3\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9v3\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9v3\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9v3\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9v3\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9v3\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9v3\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9v3\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9v3\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9v3\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9v3\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9v3\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9v3\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9v3\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9v3\_ .icon-shape,#chatgpt-mermaid-\_r_9v3\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9v3\_ .icon-shape p,#chatgpt-mermaid-\_r_9v3\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9v3\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9v3\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9v3\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9v3\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9v3\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9v3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9v3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9v3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9v3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9v3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9v3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9v3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9v3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9v3\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9v3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9v3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9v3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9v3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9v3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9v3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9v3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9v3\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9v3\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9v3\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9v3\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9v3\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9v3\_ .node rect,#chatgpt-mermaid-\_r_9v3\_ .node circle,#chatgpt-mermaid-\_r_9v3\_ .node ellipse,#chatgpt-mermaid-\_r_9v3\_ .node polygon,#chatgpt-mermaid-\_r_9v3\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9v3\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9v3\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9v3\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9v3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9v3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ApplicationMySQL RouterGroup primaryGroup member 2Group member 3

Group Replication provides group membership and transaction coordination within its supported operating model.

Deploying a single group across distant regions introduces latency, quorum and network-partition trade-offs.

## **7.8 MySQL InnoDB ClusterSet**

ClusterSet connects multiple InnoDB Clusters through asynchronous replication.

\#chatgpt-mermaid-\_r_9vi\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9vi\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9vi\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9vi\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9vi\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9vi\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9vi\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9vi\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9vi\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9vi\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9vi\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9vi\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9vi\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9vi\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9vi\_ p{margin:0;}#chatgpt-mermaid-\_r_9vi\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9vi\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9vi\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9vi\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9vi\_ .label text,#chatgpt-mermaid-\_r_9vi\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9vi\_ .node rect,#chatgpt-mermaid-\_r_9vi\_ .node circle,#chatgpt-mermaid-\_r_9vi\_ .node ellipse,#chatgpt-mermaid-\_r_9vi\_ .node polygon,#chatgpt-mermaid-\_r_9vi\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9vi\_ .rough-node .label text,#chatgpt-mermaid-\_r_9vi\_ .node .label text,#chatgpt-mermaid-\_r_9vi\_ .image-shape .label,#chatgpt-mermaid-\_r_9vi\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9vi\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9vi\_ .rough-node .label,#chatgpt-mermaid-\_r_9vi\_ .node .label,#chatgpt-mermaid-\_r_9vi\_ .image-shape .label,#chatgpt-mermaid-\_r_9vi\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9vi\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9vi\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9vi\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9vi\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9vi\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9vi\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9vi\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9vi\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9vi\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9vi\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9vi\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9vi\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9vi\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9vi\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9vi\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9vi\_ .icon-shape,#chatgpt-mermaid-\_r_9vi\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9vi\_ .icon-shape p,#chatgpt-mermaid-\_r_9vi\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9vi\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9vi\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9vi\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9vi\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9vi\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9vi\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9vi\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9vi\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9vi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9vi\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9vi\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9vi\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9vi\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9vi\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9vi\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9vi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9vi\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9vi\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9vi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9vi\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9vi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9vi\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9vi\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9vi\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9vi\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9vi\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9vi\_ .node rect,#chatgpt-mermaid-\_r_9vi\_ .node circle,#chatgpt-mermaid-\_r_9vi\_ .node ellipse,#chatgpt-mermaid-\_r_9vi\_ .node polygon,#chatgpt-mermaid-\_r_9vi\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9vi\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9vi\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9vi\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9vi\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9vi\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Replica cluster - Region BPrimary cluster - Region AReplica cluster primarySecondary memberSecondary memberPrimary memberSecondary memberSecondary memberClusterSet asynchronouschannel

This combines local cluster availability with regional disaster recovery.

It does not eliminate asynchronous cross-region data-loss exposure.

## **7.9 ClusterSet administration**

Representative MySQL Shell JavaScript commands for an existing configured environment:

```javascript
var cs = dba.getClusterSet();

cs.status({extended: 1});
```

Planned primary-cluster switchover:

```javascript
cs.setPrimaryCluster("region-b");
```

Emergency failover:

```javascript
cs.forcePrimaryCluster("region-b");
```

Emergency failover can invalidate the former primary cluster and may lose transactions that were not replicated.

Use the exact supported MySQL Shell procedure, including required handling of unreachable or invalidated clusters.

Do not assume that an unreachable old primary has been physically prevented from accepting all possible writes.

## **7.10 ClusterSet failback**

The former primary cluster may require:

- GTID comparison.
- Investigation of errant transactions.
- Reconciliation of externally visible effects.
- Rejoin through supported ClusterSet administration.
- Rebuilding or cloning when histories cannot be safely reconciled.

Representative supported rejoin operation, where prerequisites are satisfied:

```javascript
cs.rejoinCluster("region-a");
```

Do not erase or reset GTID history merely to make a topology appear synchronized.

## **7.11 MySQL source-code investigation**

| Source area                 | Responsibility                         |
| --------------------------- | -------------------------------------- |
| `sql/rpl_source.cc`         | Source-side replication infrastructure |
| `sql/rpl_replica.cc`        | Replica coordination                   |
| `sql/rpl_gtid*.cc`          | GTID processing                        |
| `sql/binlog.cc`             | Binary log infrastructure              |
| `plugin/group_replication/` | Group Replication                      |
| `storage/innobase/log/`     | InnoDB redo infrastructure             |
| `storage/innobase/trx/`     | InnoDB transaction processing          |

Source paths can change between versions.

MySQL Shell ClusterSet administration is a separate orchestration layer from the InnoDB storage engine.

# **8. Azure regional disaster recovery engineering**

## **8.1 Azure recovery layers**

Azure managed database services provide service-specific recovery capabilities, but the application architecture remains responsible for business-service restoration.

\#chatgpt-mermaid-\_r_a0j\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a0j\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a0j\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a0j\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_a0j\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a0j\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a0j\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a0j\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a0j\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a0j\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a0j\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a0j\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a0j\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a0j\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a0j\_ p{margin:0;}#chatgpt-mermaid-\_r_a0j\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a0j\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a0j\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a0j\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a0j\_ .label text,#chatgpt-mermaid-\_r_a0j\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a0j\_ .node rect,#chatgpt-mermaid-\_r_a0j\_ .node circle,#chatgpt-mermaid-\_r_a0j\_ .node ellipse,#chatgpt-mermaid-\_r_a0j\_ .node polygon,#chatgpt-mermaid-\_r_a0j\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_a0j\_ .rough-node .label text,#chatgpt-mermaid-\_r_a0j\_ .node .label text,#chatgpt-mermaid-\_r_a0j\_ .image-shape .label,#chatgpt-mermaid-\_r_a0j\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a0j\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a0j\_ .rough-node .label,#chatgpt-mermaid-\_r_a0j\_ .node .label,#chatgpt-mermaid-\_r_a0j\_ .image-shape .label,#chatgpt-mermaid-\_r_a0j\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a0j\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a0j\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a0j\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a0j\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_a0j\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_a0j\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a0j\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a0j\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a0j\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_a0j\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a0j\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a0j\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a0j\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a0j\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a0j\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a0j\_ .icon-shape,#chatgpt-mermaid-\_r_a0j\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a0j\_ .icon-shape p,#chatgpt-mermaid-\_r_a0j\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_a0j\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a0j\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a0j\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a0j\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a0j\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_a0j\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a0j\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a0j\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a0j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a0j\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a0j\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a0j\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a0j\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a0j\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_a0j\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a0j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a0j\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a0j\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a0j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a0j\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a0j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a0j\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_a0j\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_a0j\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a0j\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a0j\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_a0j\_ .node rect,#chatgpt-mermaid-\_r_a0j\_ .node circle,#chatgpt-mermaid-\_r_a0j\_ .node ellipse,#chatgpt-mermaid-\_r_a0j\_ .node polygon,#chatgpt-mermaid-\_r_a0j\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a0j\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a0j\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a0j\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a0j\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a0j\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Global traffic managementRegional application platformRecovery applicationplatformPrimary managed databaseRecovery databaseIdentity and key managementMessaging and externalintegrationsIndependent backupprotectionGeo replication

## **8.2 Azure SQL Database active geo-replication**

Active geo-replication maintains asynchronous secondary databases in supported configurations.

Typical use cases include:

- Regional disaster recovery.
- Geographic read workloads.
- Planned regional migration.
- Reduced recovery time compared with conventional backup restoration.

Applications must account for replication lag and endpoint changes.

## **8.3 Azure SQL failover groups**

Failover groups provide coordinated failover capabilities and listener endpoints for supported Azure SQL deployments.

Conceptually:

```plaintext
Application
    ↓
Read-write listener
    ↓
Current primary server
```

After failover, the listener resolves to the appropriate primary endpoint.

Read-only listener behavior is separately governed by service configuration.

| Capability                      | Active geo-replication                | Failover groups          |
| ------------------------------- | ------------------------------------- | ------------------------ |
| Asynchronous geographic replica | Yes                                   | Yes                      |
| Stable failover listener        | Not inherent to basic geo-replication | Yes                      |
| Coordinated database failover   | Individual database-oriented          | Group-oriented           |
| Automatic failover policy       | Service-specific                      | Supported configurations |
| Application reconciliation      | Customer responsibility               | Customer responsibility  |

A coordinated group failover does not automatically establish atomic business consistency across independently updated databases.

## **8.4 Azure SQL geo-restore**

Geo-restore reconstructs a database from geographically protected backup history where supported and configured.

It is different from promoting an already-running geographic replica.

| Property              | Geo-replication failover | Geo-restore                  |
| --------------------- | ------------------------ | ---------------------------- |
| Recovery baseline     | Existing replica         | Backup history               |
| Standing replica cost | Yes                      | Not necessarily              |
| Recovery duration     | Generally shorter        | Generally longer             |
| RPO                   | Replication progress     | Backup replication progress  |
| Use case              | Aggressive regional RTO  | Lower-cost regional recovery |

Actual availability depends on backup redundancy, service tier and regional conditions.

## **8.5 Azure SQL Managed Instance**

Managed Instance regional recovery requires consideration of instance-level capabilities in addition to database state.

Validate:

- Managed Instance failover group configuration.
- Network and subnet requirements.
- Instance connectivity.
- Logins and SQL Agent dependencies.
- Linked servers.
- Service identities.
- Certificates and external data sources.
- Application connection endpoints.

Do not assume every instance-level object follows the same replication behavior as user database data.

## **8.6 Azure PostgreSQL Flexible Server**

Potential regional recovery approaches include supported cross-region read replicas, replica promotion and geographically redundant backup recovery.

A regional read replica is distinct from local zone-redundant HA.

Important engineering considerations:

| Area          | Recovery requirement                         |
| ------------- | -------------------------------------------- |
| Replica state | Assess replay and recoverable WAL            |
| Promotion     | Use supported service operation              |
| Networking    | Validate private connectivity                |
| DNS           | Update or use supported endpoint abstraction |
| Parameters    | Validate workload configuration              |
| Extensions    | Confirm availability and compatibility       |
| Identity      | Verify application authentication            |
| HA            | Re-establish required local protection       |

## **8.7 Azure MySQL Flexible Server**

Regional recovery may use supported read replicas or geo-redundant backup restore.

The application must account for:

- Asynchronous replication.
- Replica promotion.
- Connection endpoint changes.
- Database user configuration.
- Private network dependencies.
- Regional capacity and supported SKUs.
- Re-establishment of HA and backup policies.

## **8.8 Infrastructure as code**

A DR environment should be reproducible through reviewed infrastructure definitions.

Illustrative BankDBRE policy:

```yaml
service: banking-ledger

regions:
  primary: southeastasia
  recovery: eastasia

database:
  topology: active-passive

  local_replication:
    mode: synchronous

  regional_replication:
    mode: asynchronous

recovery:
  rpo_seconds: 60
  rto_seconds: 1800

  require_fencing: true
  require_independent_approval: true
  require_financial_reconciliation: true

dependencies:
  - private-network
  - private-dns
  - identity
  - key-management
  - container-registry
  - application-compute
  - messaging
  - external-payment-connectivity

backup:
  independent_immutable_copy: required
```

This is a conceptual policy schema, not deployable Bicep or Terraform.

The Singapore and Hong Kong Azure region identifiers are illustrative choices. Actual region selection must consider service availability, latency, data sovereignty, regulatory approval and capacity.

## **8.9 Infrastructure deployment dependencies**

\#chatgpt-mermaid-\_r_a13\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a13\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a13\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a13\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_a13\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a13\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a13\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a13\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a13\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a13\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a13\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a13\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a13\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a13\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a13\_ p{margin:0;}#chatgpt-mermaid-\_r_a13\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a13\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a13\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a13\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a13\_ .label text,#chatgpt-mermaid-\_r_a13\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a13\_ .node rect,#chatgpt-mermaid-\_r_a13\_ .node circle,#chatgpt-mermaid-\_r_a13\_ .node ellipse,#chatgpt-mermaid-\_r_a13\_ .node polygon,#chatgpt-mermaid-\_r_a13\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_a13\_ .rough-node .label text,#chatgpt-mermaid-\_r_a13\_ .node .label text,#chatgpt-mermaid-\_r_a13\_ .image-shape .label,#chatgpt-mermaid-\_r_a13\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a13\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a13\_ .rough-node .label,#chatgpt-mermaid-\_r_a13\_ .node .label,#chatgpt-mermaid-\_r_a13\_ .image-shape .label,#chatgpt-mermaid-\_r_a13\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a13\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a13\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a13\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a13\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_a13\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_a13\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a13\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a13\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a13\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_a13\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a13\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a13\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a13\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a13\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a13\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a13\_ .icon-shape,#chatgpt-mermaid-\_r_a13\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a13\_ .icon-shape p,#chatgpt-mermaid-\_r_a13\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_a13\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a13\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a13\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a13\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a13\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_a13\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a13\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a13\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a13\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a13\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a13\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a13\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a13\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a13\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_a13\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a13\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a13\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a13\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a13\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a13\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a13\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a13\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_a13\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_a13\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a13\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a13\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_a13\_ .node rect,#chatgpt-mermaid-\_r_a13\_ .node circle,#chatgpt-mermaid-\_r_a13\_ .node ellipse,#chatgpt-mermaid-\_r_a13\_ .node polygon,#chatgpt-mermaid-\_r_a13\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a13\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a13\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a13\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a13\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a13\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Resource hierarchyRegional networkingManaged identitiesPrivate DNS and endpointsKey accessDatabase and messagingApplication deploymentReadiness validationTraffic authorization

IaC should not depend entirely on services located in the failed region.

Recovery artifacts, deployment credentials and infrastructure state must remain accessible during the disaster.

## **8.10 Azure regional recovery decision matrix**

| Requirement                  | Preferred capability to evaluate                     |
| ---------------------------- | ---------------------------------------------------- |
| Local zone failure           | Zone-redundant HA                                    |
| Aggressive regional RTO      | Pre-provisioned geographic replica                   |
| Lower-cost regional recovery | Geo-redundant backup and restore                     |
| Logical corruption           | PITR or protected historical backup                  |
| Administrative compromise    | Independently protected recovery copies              |
| Application continuity       | Multi-region application deployment                  |
| Key availability             | Supported redundant and recoverable key architecture |

# **9. Performance and disaster recovery capacity engineering**

## **9.1 Minimum viable service capacity**

A recovery region does not necessarily need to serve every production workload immediately.

It must support the critical workload defined by the BIA.

Suppose:

```plaintext
Normal workload:                 20,000 TPS
Minimum critical workload:        8,000 TPS
Measured recovery-region limit:   5,000 TPS
```

The recovery region is undersized even though its database is technically operational.

\\[ CapacityDeficit=8000-5000=3000\ TPS \\]

A recovery plan may temporarily suspend analytics, reporting and noncritical batch processing.

## **9.2 Backlog processing after service restoration**

Suppose a payment service receives 3,000 requests per second during a 20-minute disruption.

\\[ B=3000\times1200=3,600,000 \\]

After recovery, processing capacity is 5,000 requests per second while new requests continue arriving at 3,000 per second.

\\[ T\_{\text{drain}}=\frac{3600000}{5000-3000} \\]

\\[ T\_{\text{drain}}=1800\text{ seconds} \\]

It takes another 30 minutes to drain the backlog.

A service may therefore be technically available while remaining operationally degraded.

## **9.3 Recovery capacity headroom**

Let:

\\[ C\_{\text{required}}=\lambda\_{\text{live}}+\frac{B}{T\_{\text{drain target}}} \\]

For a backlog of 3.6 million operations, a live arrival rate of 3,000/s and a required drain time of ten minutes:

\\[ C\_{\text{required}}=3000+\frac{3600000}{600} \\]

\\[ C\_{\text{required}}=9000\text{ operations/s} \\]

The recovery region must support 9,000 operations per second to satisfy both objectives.

## **9.4 Interactive recovery capacity calculator**

### **Post-disaster workload recovery model**

Incoming operations**3,000/s**

Service disruption**20 min**

Recovery processing capacity**5,000/s**

Desired backlog drain time**10 min**

Accumulated operations

# **3,600,000**

Backlog drain duration

# **30.0 min**

Required processing capacity

# **9,000/s**

Disruption plus backlog drain

# **50.0 min**

Assumes all requests are durably queued, constant arrival rates and no retries or duplicate processing.

## **9.5 Cold-cache recovery**

After regional failover, the recovery database may have a colder buffer pool and different workload history.

Potential effects include:

- Increased physical reads.
- Higher storage latency.
- Query compilation overhead.
- Missing application cache entries.
- Connection establishment spikes.
- Increased CPU consumption.
- Higher memory pressure.

A successful failover benchmark using an already-warm standby may underestimate actual disaster recovery latency.

## **9.6 Connection storms**

Suppose 500 application instances each open a connection pool of 100 connections after failover.

\\[ N\_{\text{connections}}=500\times100=50000 \\]

The recovery database may be unable to accept this sudden connection demand.

Mitigation includes bounded connection pools, exponential backoff, randomized retry delays, admission control and gradual traffic ramp-up.

## **9.7 Traffic ramp-up**

0%30%60%90%120%013581215

Each stage should have defined health and financial validation gates.

Traffic ramp-up consumes part of the recovery time budget.

## **9.8 Regional network capacity**

A 200 MB/s log-generation rate requires at least:

\\[ 200\times8=1600\text{ Mbit/s} \\]

That is 1.6 Gbit/s of effective payload throughput before protocol overhead, retransmissions, encryption overhead and other network traffic.

Provisioning exactly 1.6 Gbit/s provides no catch-up headroom.

If the design must drain a 100 GB backlog in ten minutes:

\\[ R\_{\text{additional}}=\frac{100000}{600}=166.67\text{ MB/s} \\]

Required effective throughput:

\\[ R\_{\text{total}}=200+166.67=366.67\text{ MB/s} \\]

Approximately 2.93 Gbit/s of payload throughput.

## **9.9 Recovery architecture economics**

Illustrative cost comparison:

| Architecture | Annual infrastructure cost | Assumed outage recovery |
| ------------ | -------------------------- | ----------------------- |
| Cold         | $30,000                    | 8 hours                 |
| Pilot light  | $70,000                    | 3 hours                 |
| Warm         | $180,000                   | 45 minutes              |
| Hot          | $350,000                   | 10 minutes              |

These are invented educational inputs, not cloud-provider quotations.

A simplified annualized risk model:

\\[ ExpectedCost=C\_{\text{DR}}+\lambda_dE[L\_{\text{incident}}] \\]

Where \\(\lambda_d\\) is expected disaster frequency.

Financial institutions must also consider regulatory requirements, customer harm, liquidity risk, reputational impact and extreme-tail losses that expected monetary cost alone may not adequately represent.

# **10. Application recovery, DNS, identity and external consistency**

## **10.1 DNS failover**

DNS-based routing changes the endpoint returned to clients.

It does not terminate existing connections or prevent writes to the old primary.

A DNS record with a 30-second TTL does not guarantee every client reconnects within 30 seconds.

Clients may have existing connection pools, operating-system caching, resolver-specific behavior or application-level endpoint caching.

## **10.2 Global traffic management**

Common traffic management mechanisms include DNS-based routing, global reverse proxies, application gateways and database-specific listeners.

| Mechanism                     | Main function                         |
| ----------------------------- | ------------------------------------- |
| DNS routing                   | Endpoint resolution                   |
| Global HTTP proxy             | Application request routing           |
| AG listener                   | SQL Server connection abstraction     |
| Azure SQL failover listener   | Managed database endpoint abstraction |
| MySQL Router                  | Cluster-aware connection routing      |
| Application service discovery | Internal endpoint discovery           |

The traffic plane and write-authority plane must remain separate.

## **10.3 Application retry semantics**

A database connection can fail after the server commits a transaction but before the application receives the response.

DatabasePayment applicationDatabasePayment application#chatgpt-mermaid-\_r_a28\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a28\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a28\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a28\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_a28\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a28\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a28\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a28\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a28\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a28\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a28\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a28\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a28\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a28\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a28\_ p{margin:0;}#chatgpt-mermaid-\_r_a28\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_a28\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a28\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a28\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_a28\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a28\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_a28\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_a28\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_a28\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_a28\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a28\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_a28\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_a28\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_a28\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_a28\_ .labelText,#chatgpt-mermaid-\_r_a28\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_a28\_ .loopText,#chatgpt-mermaid-\_r_a28\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_a28\_ .sectionTitle,#chatgpt-mermaid-\_r_a28\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_a28\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_a28\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_a28\_ .noteText,#chatgpt-mermaid-\_r_a28\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_a28\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_a28\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_a28\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_a28\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_a28\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_a28\_ .actor-man circle,#chatgpt-mermaid-\_r_a28\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_a28\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_a28\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_a28\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a28\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a28\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a28\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a28\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a28\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a28\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a28\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a28\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_a28\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a28\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a28\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a28\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a28\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a28\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a28\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a28\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Submit payment OP-1001Commit transactionConnection fails before responseOutcome unknownRetry with same operation identityExisting committed result

Without idempotency, retries can create duplicate payments.

A durable operation identity must be checked transactionally with the financial update.

## **10.4 C# application recovery pattern**

Illustrative interface:

```csharp
public sealed record PaymentRequest(
    Guid OperationId,
    long AccountId,
    long AmountUnits,
    string Currency);

public interface IPaymentService
{
    Task<PaymentResult> SubmitAsync(
        PaymentRequest request,
        CancellationToken cancellationToken);
}
```

The service should:

1. Start an appropriate database transaction.
2. Insert or retrieve the unique operation identity.
3. Verify the request payload matches any existing operation.
4. Apply ledger changes exactly once within the database transaction.
5. Persist the result and required outbox record.
6. Commit.
7. Return the stored result.

A retry must preserve the same operation identity.

Do not generate a new operation ID merely because the previous database connection failed.

## **10.5 EF Core execution strategies**

Representative SQL Server configuration:

```csharp
services.AddDbContext<BankingDbContext>(options =>
{
    options.UseSqlServer(
        connectionString,
        sql => sql.EnableRetryOnFailure(
            maxRetryCount: 5,
            maxRetryDelay: TimeSpan.FromSeconds(15),
            errorNumbersToAdd: null));
});
```

For manually controlled transactions, use the appropriate execution-strategy pattern to retry the complete transactional unit.

Automatic retries do not independently solve commit ambiguity.

Database uniqueness constraints and application idempotency remain necessary.

## **10.6 Transactional outbox during DR**

\#chatgpt-mermaid-\_r_a2p\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a2p\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a2p\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a2p\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_a2p\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a2p\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a2p\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a2p\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a2p\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a2p\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a2p\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a2p\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a2p\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a2p\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a2p\_ p{margin:0;}#chatgpt-mermaid-\_r_a2p\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a2p\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a2p\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a2p\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a2p\_ .label text,#chatgpt-mermaid-\_r_a2p\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a2p\_ .node rect,#chatgpt-mermaid-\_r_a2p\_ .node circle,#chatgpt-mermaid-\_r_a2p\_ .node ellipse,#chatgpt-mermaid-\_r_a2p\_ .node polygon,#chatgpt-mermaid-\_r_a2p\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_a2p\_ .rough-node .label text,#chatgpt-mermaid-\_r_a2p\_ .node .label text,#chatgpt-mermaid-\_r_a2p\_ .image-shape .label,#chatgpt-mermaid-\_r_a2p\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a2p\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a2p\_ .rough-node .label,#chatgpt-mermaid-\_r_a2p\_ .node .label,#chatgpt-mermaid-\_r_a2p\_ .image-shape .label,#chatgpt-mermaid-\_r_a2p\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a2p\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a2p\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a2p\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a2p\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_a2p\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_a2p\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a2p\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a2p\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a2p\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_a2p\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a2p\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a2p\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a2p\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a2p\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a2p\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a2p\_ .icon-shape,#chatgpt-mermaid-\_r_a2p\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a2p\_ .icon-shape p,#chatgpt-mermaid-\_r_a2p\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_a2p\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a2p\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a2p\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a2p\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a2p\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_a2p\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a2p\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a2p\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a2p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a2p\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a2p\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a2p\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a2p\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a2p\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_a2p\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a2p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a2p\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a2p\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a2p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a2p\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a2p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a2p\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_a2p\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_a2p\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a2p\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a2p\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_a2p\_ .node rect,#chatgpt-mermaid-\_r_a2p\_ .node circle,#chatgpt-mermaid-\_r_a2p\_ .node ellipse,#chatgpt-mermaid-\_r_a2p\_ .node polygon,#chatgpt-mermaid-\_r_a2p\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a2p\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a2p\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a2p\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a2p\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a2p\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment transactionLedger entriesOutbox recordDispatcherMessage brokerConsumer inboxExternal settlement

Consider:

```plaintext
Ledger commit: successful
Outbox dispatch: successful
External settlement: successful
Regional database replication: incomplete
```

After forced failover, the recovery database may be missing both the payment and its outbox record even though the external settlement occurred.

Alternatively, the outbox record may survive while its dispatched marker does not.

Both cases require reconciliation.

## **10.7 Recovery consistency across multiple systems**

Let:

\\[ D=\text{recovered database operation identities} \\]

\\[ M=\text{durably recorded message identities} \\]

\\[ S=\text{external settlement identities} \\]

Potential discrepancies:

| Set                | Interpretation                                           |
| ------------------ | -------------------------------------------------------- |
| \\(S\setminus D\\) | External settlement without recovered database operation |
| \\(D\setminus S\\) | Recovered operation not present in settlement evidence   |
| \\(M\setminus D\\) | Message without corresponding recovered operation        |
| \\(D\setminus M\\) | Operation without expected message evidence              |

These sets identify cases requiring classification. Not every difference represents an error because some operations may legitimately be pending or ineligible for settlement.

## **10.8 Azure Service Bus recovery considerations**

Messaging disaster recovery must distinguish namespace configuration recovery from actual message-data recovery.

Different Azure Service Bus geographic recovery capabilities have different replication semantics and availability requirements.

Do not assume that a geographic alias or namespace failover automatically preserves every queued message.

The architecture should document:

| Item                        | Required evidence                      |
| --------------------------- | -------------------------------------- |
| Queue and topic definitions | Recreated or replicated                |
| Message data                | Actual supported replication semantics |
| Dead-letter queues          | Recovery or preservation procedure     |
| Duplicate detection         | Configuration and window limitations   |
| Consumer state              | Durable idempotency records            |
| Session state               | Recovery behavior                      |
| External effects            | Independent reconciliation             |

## **10.9 Identity recovery**

A DR application may require:

- Microsoft Entra identities.
- Managed identity assignments.
- Service principals.
- Database roles.
- TLS certificates.
- Emergency administrative access.
- External identity federation.
- Private network authorization.

Recreating an identity with the same display name does not necessarily recreate its original principal identifier or permissions.

## **10.10 Key recovery**

Encryption can become a recovery dependency.

For example:

```plaintext
Database restored successfully
        ↓
Required encryption key inaccessible
        ↓
Application cannot read protected data
        ↓
Business service unavailable
```

Key recovery exercises must test actual access to required historical key versions, certificates and private keys.

A backup strategy that preserves encrypted data but not recoverable cryptographic material is incomplete.

## **10.11 Recovery of external integrations**

Before enabling payment processing in the recovery region, validate:

| Integration           | Recovery check                     |
| --------------------- | ---------------------------------- |
| Payment networks      | Connectivity and authorization     |
| Settlement providers  | Last accepted operation identities |
| Fraud systems         | Required decisioning capability    |
| Notification services | Duplicate prevention               |
| Regulatory reporting  | Completeness and timing            |
| File transfer systems | Transfer checkpoints               |
| Scheduled jobs        | Single execution authority         |

Application readiness must include business dependency readiness.

# **11. Failure scenarios, observability and production runbooks**

## **11.1 Regional DR observability architecture**

\#chatgpt-mermaid-\_r_a3e\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a3e\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a3e\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a3e\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_a3e\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a3e\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a3e\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a3e\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a3e\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a3e\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a3e\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a3e\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a3e\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a3e\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a3e\_ p{margin:0;}#chatgpt-mermaid-\_r_a3e\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a3e\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a3e\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a3e\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a3e\_ .label text,#chatgpt-mermaid-\_r_a3e\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a3e\_ .node rect,#chatgpt-mermaid-\_r_a3e\_ .node circle,#chatgpt-mermaid-\_r_a3e\_ .node ellipse,#chatgpt-mermaid-\_r_a3e\_ .node polygon,#chatgpt-mermaid-\_r_a3e\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_a3e\_ .rough-node .label text,#chatgpt-mermaid-\_r_a3e\_ .node .label text,#chatgpt-mermaid-\_r_a3e\_ .image-shape .label,#chatgpt-mermaid-\_r_a3e\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a3e\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a3e\_ .rough-node .label,#chatgpt-mermaid-\_r_a3e\_ .node .label,#chatgpt-mermaid-\_r_a3e\_ .image-shape .label,#chatgpt-mermaid-\_r_a3e\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a3e\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a3e\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a3e\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a3e\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_a3e\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_a3e\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a3e\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a3e\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a3e\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_a3e\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a3e\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a3e\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a3e\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a3e\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a3e\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a3e\_ .icon-shape,#chatgpt-mermaid-\_r_a3e\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a3e\_ .icon-shape p,#chatgpt-mermaid-\_r_a3e\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_a3e\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a3e\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a3e\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a3e\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a3e\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_a3e\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a3e\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a3e\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a3e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a3e\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a3e\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a3e\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a3e\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a3e\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_a3e\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a3e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a3e\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a3e\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a3e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a3e\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a3e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a3e\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_a3e\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_a3e\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a3e\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a3e\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_a3e\_ .node rect,#chatgpt-mermaid-\_r_a3e\_ .node circle,#chatgpt-mermaid-\_r_a3e\_ .node ellipse,#chatgpt-mermaid-\_r_a3e\_ .node polygon,#chatgpt-mermaid-\_r_a3e\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a3e\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a3e\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a3e\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a3e\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a3e\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Primary region telemetryIndependent monitoringRecovery region telemetryBackup repositoriesExternal synthetic probesFinancial reconciliationRecovery SLO evaluationIncident commandRecovery orchestrationRecovery evidence

Monitoring must remain available when the primary region is unavailable.

## **11.2 Core regional recovery metrics**

| Proposed BankDBRE metric                  | Meaning                               |
| ----------------------------------------- | ------------------------------------- |
| `replication_transport_backlog_bytes`     | Data not yet durably received         |
| `replication_replay_backlog_bytes`        | Received but unapplied history        |
| `recoverable_point_age_seconds`           | Latest verified recovery-point age    |
| `replication_channel_available`           | Transport availability                |
| `regional_write_authority_epoch`          | Current authority generation          |
| `regional_capacity_operations_per_second` | Recovery processing capability        |
| `dr_recovery_duration_seconds`            | Actual recovery duration              |
| `dr_missing_acknowledged_operations`      | Missing acknowledged transactions     |
| `dr_payload_mismatch_count`               | Financial payload mismatches          |
| `dr_external_settlement_mismatch_count`   | External reconciliation discrepancies |
| `dr_last_successful_exercise_timestamp`   | Latest validated exercise             |

These are proposed vendor-neutral metric names, not universally built-in database metrics.

## **11.3 Recovery readiness SLI**

A useful operational measure is the proportion of time the recovery architecture satisfies its required preconditions.

\\[ SLI\_{\text{ready}}= \frac{T\_{\text{recovery-ready}}}{T\_{\text{observed}}} \\]

A recovery-ready state might require:

- Remote replication within the approved RPO.
- Sufficient regional compute capacity.
- Available identity and key dependencies.
- Valid protected backup chains.
- Recent successful restore and failover exercises.

A replica that is online but several hours behind production is not necessarily recovery-ready.

## **11.4 Failure-mode and effects analysis**

| Failure                    | Consequence                           | Required response                        |
| -------------------------- | ------------------------------------- | ---------------------------------------- |
| Primary region unavailable | Service interruption                  | Assess authority and regional recovery   |
| Network partition          | Possible split brain                  | Fence before promotion                   |
| Remote replica lagging     | Missing transaction exposure          | Quantify recoverable history             |
| Remote replica corrupted   | Invalid recovery state                | Select protected backup                  |
| Shared identity outage     | Both regions inaccessible             | Invoke approved emergency access         |
| Missing key version        | Encrypted data unavailable            | Recover protected key material           |
| DNS propagation delayed    | Partial customer connectivity         | Validate routing and client reconnection |
| Connection storm           | Recovery database overload            | Admission control and bounded retries    |
| Outbox divergence          | Duplicate or missing external effects | Reconcile operation identities           |
| Former primary returns     | Conflicting write history             | Keep fenced and investigate              |
| Regional capacity shortage | RTO violation                         | Pre-provision or reserve capacity        |
| Orchestrator interrupted   | Uncertain recovery state              | Inspect actual state before resuming     |

## **11.5 Regional disaster recovery runbook**

1. **Detect and classify.** Confirm incident scope, dependency failures and customer impact.
2. **Declare and authorize.** Establish incident command, recovery region and approved recovery objectives.
3. **Contain and preserve.** Preserve transaction history, logs and forensic evidence.
4. **Fence the former primary.** Establish enforceable exclusive write authority.
5. **Evaluate recoverability.** Inspect remote durable history, backup availability and potential data loss.
6. **Promote or restore.** Establish the recovery database without enabling ordinary customer writes.
7. **Recover dependencies.** Validate networking, identity, keys, messaging and application infrastructure.
8. **Reconcile.** Verify financial invariants, acknowledged transactions and external settlement effects.
9. **Approve cutover.** Obtain the required operational and business authorization.
10. **Restore traffic gradually.** Observe service health, financial correctness and recovery capacity.
11. **Stabilize and document.** Measure actual RPO/RTO and preserve recovery evidence.

## **11.6 Recovery authorization matrix**

| Action                     | Example accountable role                     |
| -------------------------- | -------------------------------------------- |
| Declare disaster           | Incident commander                           |
| Assess database history    | Database reliability engineer                |
| Confirm fencing            | Infrastructure and database authority owners |
| Accept potential data loss | Authorized business risk owner               |
| Validate ledger            | Financial operations                         |
| Approve traffic cutover    | Authorized service owner                     |
| Approve failback           | Change and recovery authority                |
| Review evidence            | Risk, audit and compliance                   |

The actual RACI model must be defined by the organization.

## **11.7 Abort and hold conditions**

Recovery automation should stop or hold traffic when:

- Exclusive write authority cannot be established.
- Recovery history is uncertain beyond approved tolerance.
- Financial invariants fail.
- Required identity or cryptographic dependencies are unavailable.
- The recovery database cannot support minimum service capacity.
- The intended recovery target is ambiguous.
- External payment effects cannot be safely reconciled.

The safest recovery outcome may be temporary restricted service rather than immediate unrestricted write availability.

## **11.8 Failback runbook**

\#chatgpt-mermaid-\_r_a3l\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a3l\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a3l\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a3l\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_a3l\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a3l\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a3l\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a3l\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a3l\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a3l\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a3l\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a3l\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a3l\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a3l\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a3l\_ p{margin:0;}#chatgpt-mermaid-\_r_a3l\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a3l\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a3l\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a3l\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a3l\_ .label text,#chatgpt-mermaid-\_r_a3l\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a3l\_ .node rect,#chatgpt-mermaid-\_r_a3l\_ .node circle,#chatgpt-mermaid-\_r_a3l\_ .node ellipse,#chatgpt-mermaid-\_r_a3l\_ .node polygon,#chatgpt-mermaid-\_r_a3l\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_a3l\_ .rough-node .label text,#chatgpt-mermaid-\_r_a3l\_ .node .label text,#chatgpt-mermaid-\_r_a3l\_ .image-shape .label,#chatgpt-mermaid-\_r_a3l\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a3l\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a3l\_ .rough-node .label,#chatgpt-mermaid-\_r_a3l\_ .node .label,#chatgpt-mermaid-\_r_a3l\_ .image-shape .label,#chatgpt-mermaid-\_r_a3l\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a3l\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a3l\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a3l\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a3l\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_a3l\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_a3l\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a3l\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a3l\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a3l\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_a3l\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a3l\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a3l\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a3l\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a3l\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a3l\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a3l\_ .icon-shape,#chatgpt-mermaid-\_r_a3l\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a3l\_ .icon-shape p,#chatgpt-mermaid-\_r_a3l\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_a3l\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a3l\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a3l\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a3l\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a3l\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_a3l\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a3l\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a3l\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a3l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a3l\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a3l\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a3l\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a3l\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a3l\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_a3l\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a3l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a3l\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a3l\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a3l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a3l\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a3l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a3l\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_a3l\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_a3l\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a3l\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a3l\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_a3l\_ .node rect,#chatgpt-mermaid-\_r_a3l\_ .node circle,#chatgpt-mermaid-\_r_a3l\_ .node ellipse,#chatgpt-mermaid-\_r_a3l\_ .node polygon,#chatgpt-mermaid-\_r_a3l\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a3l\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a3l\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a3l\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a3l\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a3l\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Recovery region servingInvestigate former primaryPreserve divergent historyRewind or rebuild formerprimaryReplicate authoritativehistoryValidate synchronizationAuthorize plannedswitchoverQuiesce and fence currentwriterTransfer write authorityValidate and redirect trafficRe-establish regionalprotection

The former primary should remain isolated until its history is compatible with the authoritative recovery database.

# **12. Build from scratch — BankDBRE v0.4**

## **12.1 Implementation objective**

BankDBRE v0.4 extends the actual BankDBRE v0.3 package from Lesson 35.

The previous implementation included:

| Version | Capability                                                                                                 |
| ------- | ---------------------------------------------------------------------------------------------------------- |
| v0.2    | HA policy simulation, quorum, epochs and fencing                                                           |
| v0.3    | Actual SQLite backup and restore, integrity checks and abstract log-chain planning                         |
| v0.4    | Recovery dependency scheduling, regional backlog modeling, recovery authorization and reconciliation gates |

I extracted the existing v0.3 ZIP and retained its four Python source files. Two new files implement and test the DR model.

## **12.2 Download the executable project**

**Download BankDBRE v0.4 — complete Python project**

Six Python source files, inherited backup and HA functionality, disaster recovery policy model and automated regression tests.

&#x20;26 of 26 automated tests passed

Individual new files: dr.py · test_dr.py.

## **12.3 Project structure**

```plaintext
bankdbre_v04/
├── ha_model.py
├── test_ha_model.py
├── backup.py
├── test_backup.py
├── dr.py
└── test_dr.py
```

No third-party Python dependencies are required. Python 3.11 or later is appropriate because the inherited backup module uses `hashlib.file_digest`.

## **12.4 Implementation architecture**

\#chatgpt-mermaid-\_r_a45\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a45\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a45\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a45\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_a45\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a45\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a45\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a45\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a45\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a45\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a45\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a45\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a45\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a45\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a45\_ p{margin:0;}#chatgpt-mermaid-\_r_a45\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a45\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a45\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a45\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a45\_ .label text,#chatgpt-mermaid-\_r_a45\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a45\_ .node rect,#chatgpt-mermaid-\_r_a45\_ .node circle,#chatgpt-mermaid-\_r_a45\_ .node ellipse,#chatgpt-mermaid-\_r_a45\_ .node polygon,#chatgpt-mermaid-\_r_a45\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_a45\_ .rough-node .label text,#chatgpt-mermaid-\_r_a45\_ .node .label text,#chatgpt-mermaid-\_r_a45\_ .image-shape .label,#chatgpt-mermaid-\_r_a45\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a45\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a45\_ .rough-node .label,#chatgpt-mermaid-\_r_a45\_ .node .label,#chatgpt-mermaid-\_r_a45\_ .image-shape .label,#chatgpt-mermaid-\_r_a45\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a45\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a45\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a45\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a45\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_a45\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_a45\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a45\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a45\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a45\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_a45\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a45\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a45\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a45\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a45\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a45\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a45\_ .icon-shape,#chatgpt-mermaid-\_r_a45\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a45\_ .icon-shape p,#chatgpt-mermaid-\_r_a45\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_a45\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a45\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a45\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a45\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a45\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_a45\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a45\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a45\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a45\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a45\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a45\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a45\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a45\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a45\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_a45\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a45\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a45\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a45\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a45\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a45\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a45\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a45\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_a45\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_a45\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a45\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a45\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_a45\_ .node rect,#chatgpt-mermaid-\_r_a45\_ .node circle,#chatgpt-mermaid-\_r_a45\_ .node ellipse,#chatgpt-mermaid-\_r_a45\_ .node polygon,#chatgpt-mermaid-\_r_a45\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a45\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a45\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a45\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a45\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a45\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Recovery policy modelDisaster declarationFencing evidence gatePromotion and epochtransitionIsolated recovery stateExisting backup moduleIndependent operationevidenceReconciliationIntegrity and dependencygatesIndependent cutoverapprovalServing recovery regionControlled failback gate

The implementation is a deterministic, single-process policy model. It does not issue real regional database promotion or infrastructure commands.

## **12.5 Recovery dependency scheduler**

The new module defines recovery tasks:

```python
from dataclasses import dataclass

@dataclass(frozen=True)
class Task:
    name: str
    seconds: float
    depends: tuple = ()
```

Example:

```python
from dr import Task, schedule

tasks = [
    Task("declare", 120),

    Task("fence", 180, ("declare",)),

    Task("network", 300, ("declare",)),

    Task("identity", 240, ("declare",)),

    Task(
        "promote",
        240,
        ("fence", "identity")
    ),

    Task(
        "application",
        180,
        ("network", "promote")
    ),

    Task(
        "reconcile",
        360,
        ("application",)
    ),

    Task(
        "cutover",
        120,
        ("reconcile",)
    )
]

windows, duration = schedule(tasks)

print(windows)
print(duration)
```

Expected output duration:

```plaintext
1260 seconds
```

That is 21 minutes, corresponding to the mathematical model in Section 2.

The implementation calculates earliest start and finish times using recursive dependency traversal and memoization.

Its algorithmic complexity is approximately:

\\[ O(V+E) \\]

Where \\(V\\) is the number of tasks and \\(E\\) the number of dependency edges.

It rejects missing dependencies, cycles, duplicate task names and invalid durations.

It does not implement resource-constrained scheduling, stochastic task duration or actual parallel task execution.

## **12.6 Replication backlog implementation**

The actual new module contains:

```python
from math import isfinite

def backlog(initial, generation, receive, seconds):

    if any(
        not isfinite(x) or x < 0
        for x in (
            initial,
            generation,
            receive,
            seconds
        )
    ):
        raise ValueError("rate")

    return max(
        0,
        initial + (generation - receive) * seconds
    )
```

Catch-up estimation:

```python
def catchup(pending, generation, receive):

    backlog(
        pending,
        generation,
        receive,
        0
    )

    return (
        0 if not pending
        else pending / (receive - generation)
        if receive > generation
        else float("inf")
    )
```

Example:

```python
from dr import backlog, catchup

pending = backlog(
    initial=0,
    generation=120,
    receive=80,
    seconds=900
)

duration = catchup(
    pending,
    generation=120,
    receive=200
)

print(pending)
print(duration)
```

Expected and regression-tested values:

```plaintext
36000
450.0
```

Units are consistent with the caller's selected data-rate units.

## **12.7 Recovery state model**

The actual implementation initializes:

```python
class Recovery:

    def __init__(self, acknowledged):

        self.expected = dict(acknowledged)

        self.state = "NORMAL"

        self.epoch = 1

        self.audit = []
```

The `acknowledged` mapping contains operation identities and expected payload identifiers.

State transitions are checked:

```python
def _require(self, state):

    if self.state != state:
        raise ValueError("invalid transition")
```

The simplified state machine:

\#chatgpt-mermaid-\_r_a5u\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a5u\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a5u\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a5u\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_a5u\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a5u\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a5u\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a5u\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a5u\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a5u\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a5u\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a5u\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a5u\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a5u\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a5u\_ p{margin:0;}#chatgpt-mermaid-\_r_a5u\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a5u\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_a5u\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_a5u\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a5u\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_a5u\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_a5u\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_a5u\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_a5u\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_a5u\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_a5u\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_a5u\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_a5u\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_a5u\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a5u\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a5u\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a5u\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a5u\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a5u\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_a5u\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a5u\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a5u\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_a5u\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_a5u\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_a5u\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_a5u\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a5u\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_a5u\_ .cluster-label,#chatgpt-mermaid-\_r_a5u\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a5u\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_a5u\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_a5u\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_a5u\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_a5u\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_a5u\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_a5u\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_a5u\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_a5u\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_a5u\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_a5u\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_a5u\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a5u\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a5u\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_a5u\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_a5u\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_a5u\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a5u\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_a5u\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_a5u\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5u\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_a5u\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a5u\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a5u\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a5u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5u\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a5u\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a5u\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a5u\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5u\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_a5u\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a5u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5u\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a5u\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a5u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5u\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a5u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5u\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}NORMALDECLAREDFENCEDISOLATEDVALIDATEDSERVINGApproved failbackconditions

## **12.8 Fencing and promotion**

Actual promotion method:

```python
def promote(self, actor):

    self._require("FENCED")

    if not actor:
        raise ValueError("actor")

    self.epoch += 1

    self._advance("ISOLATED", actor)
```

A promotion cannot proceed before the model has accepted fencing evidence.

However, `confirmed=True` is a trusted assertion supplied by the caller. The model does not actually fence a database server or implement distributed consensus.

## **12.9 Financial reconciliation implementation**

The new module compares independent expected operation identities against recovered operation identities.

```python
def reconcile(self, recovered, settled):

    self._require("ISOLATED")

    recovered = dict(recovered)

    return {
        "missing":
            set(self.expected) - set(recovered),

        "uncertain":
            set(recovered) - set(self.expected),

        "mismatch": {
            k
            for k in
                self.expected.keys() & recovered.keys()
            if self.expected[k] != recovered[k]
        },

        "settled_missing":
            set(settled) - set(recovered)
    }
```

This identifies four categories:

| Category        | Meaning                                                 |
| --------------- | ------------------------------------------------------- |
| Missing         | Acknowledged operation absent from recovery             |
| Uncertain       | Recovered operation absent from acknowledgment evidence |
| Mismatch        | Same operation identity, different expected payload     |
| Settled missing | External settlement without recovered operation         |

The model conservatively blocks recovery validation if any category remains unresolved.

## **12.10 Validation gate**

```python
def validate(
    self,
    actor,
    recovered,
    settled,
    integrity,
    dependencies
):

    if not actor:
        raise ValueError("actor")

    report = self.reconcile(
        recovered,
        settled
    )

    if (
        not integrity
        or not dependencies
        or any(report.values())
    ):
        raise ValueError("validation failed")

    self._advance("VALIDATED", actor)
```

This combines database integrity, dependency readiness and financial completeness.

The educational model intentionally does not implement an exception workflow for explicitly accepted data loss.

## **12.11 Independent cutover approval**

```python
def cutover(self, actor):

    self._require("VALIDATED")

    if not actor or actor == self.declarer:
        raise ValueError(
            "independent approval required"
        )

    self._advance("SERVING", actor)
```

The model requires a different actor identifier from the disaster declarer.

This is not a production authorization system. It does not authenticate actors or enforce actual organizational roles.

## **12.12 Failback safety gate**

```python
def failback(
    self,
    actor,
    old_primary_reseeded,
    current_primary_fenced,
    verified
):

    self._require("SERVING")

    if not actor or not all((
        old_primary_reseeded,
        current_primary_fenced,
        verified
    )):
        raise ValueError("unsafe failback")

    self.epoch += 1

    self._advance("NORMAL", actor)
```

The method requires assertions that the old primary has been re-seeded, the current writer has been fenced and recovery verification has succeeded.

It models the required safety conditions rather than performing them.

## **12.13 Complete example**

```python
from dr import Recovery

expected = {
    "P1001": "payload-hash-001",
    "P1002": "payload-hash-002"
}

dr = Recovery(expected)

dr.declare("incident-commander")

dr.fence(
    "database-operator",
    confirmed=True
)

dr.promote("database-operator")

recovered = {
    "P1001": "payload-hash-001",
    "P1002": "payload-hash-002"
}

settled = [
    "P1001",
    "P1002"
]

dr.validate(
    actor="recovery-validator",
    recovered=recovered,
    settled=settled,
    integrity=True,
    dependencies=True
)

dr.cutover("service-owner")

print(dr.state)
print(dr.epoch)
print(dr.audit)
```

Expected state:

```plaintext
SERVING
2
```

The audit list contains the recorded state transitions, actor labels and epoch values.

## **12.14 Interactive recovery policy simulation**

### **DR control-plane simulator**

Epoch 1

Current recovery state

# **Normal**

Normal

Disaster declared

Primary fenced

Promoted — isolated

Validated

Serving DR

Failback completed

Declare a regional disaster to begin the modeled recovery procedure.

ResetDeclare disaster&#x20;

Educational state simulation only. No database, cloud resource or traffic endpoint is modified.

## **12.15 Actual automated test execution**

Total tests

# **26**

Passed

# **26**

Failed

# **0**

Inherited HA regression tests**8/8**

Inherited backup regression tests**8/8**

New disaster recovery tests**10/10**

Actual local test execution duration: 0.214 seconds.

New test coverage:

| Test                       | Verified behavior                                    | Result |
| -------------------------- | ---------------------------------------------------- | ------ |
| `test_schedule`            | Dependency-aware recovery duration                   | Pass   |
| `test_cycle`               | Cyclic dependency rejected                           | Pass   |
| `test_missing_dependency`  | Unknown predecessor rejected                         | Pass   |
| `test_backlog`             | Backlog and catch-up calculations                    | Pass   |
| `test_fencing`             | Promotion blocked before fencing                     | Pass   |
| `test_missing_settlement`  | Missing financial operation detected                 | Pass   |
| `test_mismatch_uncertain`  | Payload and acknowledgment discrepancies detected    | Pass   |
| `test_approval_failback`   | Approval and failback preconditions enforced         | Pass   |
| `test_dependencies`        | Unavailable dependencies block validation            | Pass   |
| `test_actual_restore_gate` | Actual SQLite backup/restore integrated with DR gate | Pass   |

Actual test output summary:

```plaintext
----------------------------------------------------------------------
Ran 26 tests in 0.214s

OK
```

## **12.16 Actual backup and recovery integration**

The integration test:

1. Creates a real SQLite ledger database.
2. Inserts two balanced entries.
3. Creates an actual backup using the inherited v0.3 module.
4. Restores that backup into a separate database file.
5. Reads recovered payment identities.
6. Passes those identities into the recovery policy model.
7. Executes validation and cutover gates.
8. Confirms the final modeled state is `SERVING`.

This is more than a pure state-machine test because real backup and restore files are created and inspected.

However, its payload evidence is a simple presence marker, not a cryptographic hash of the complete financial transaction.

## **12.17 Run locally**

```bash
unzip bankdbre_v04.zip -d bankdbre_v04

cd bankdbre_v04

python3 -m unittest -v
```

Run only the new DR tests:

```bash
python3 -m unittest test_dr -v
```

## **12.18 Implementation limitations**

| Capability                         | Status                 |
| ---------------------------------- | ---------------------- |
| Actual previous package reuse      | Completed              |
| Recovery dependency DAG            | Implemented and tested |
| Backlog mathematics                | Implemented and tested |
| Fencing policy gate                | Implemented and tested |
| Promotion epoch transition         | Implemented and tested |
| Financial identity reconciliation  | Implemented and tested |
| Independent actor-label approval   | Implemented and tested |
| Failback safety gate               | Implemented and tested |
| Actual SQLite restore integration  | Implemented and tested |
| Real distributed fencing           | Not implemented        |
| SQL Server regional adapter        | Not implemented        |
| PostgreSQL regional adapter        | Not implemented        |
| MySQL ClusterSet adapter           | Not implemented        |
| Azure resource orchestration       | Not implemented        |
| Durable workflow state             | Not implemented        |
| Authenticated authorization        | Not implemented        |
| Real DNS failover                  | Not implemented        |
| Actual regional failover benchmark | Not performed          |

Additional limitations include in-memory audit records, trusted Boolean evidence inputs, no concurrency control for the DR state machine and no refresh of the acknowledgment baseline for subsequent disaster cycles.

The project demonstrates recovery safety policies; it is not yet a production disaster recovery platform.

# **13. Enterprise banking disaster recovery scenarios**

## **13.1 Reference banking architecture**

The proposed architecture combines local HA, regional asynchronous replication and independent historical recovery.

## **13.2 Scenario A — Regional infrastructure loss**

Illustrative incident:

| Time     | Event                                   |
| -------- | --------------------------------------- |
| 10:00:00 | Primary region becomes unavailable      |
| 10:02:00 | Disaster declared                       |
| 10:05:00 | Fencing confirmed                       |
| 10:06:00 | Identity and key dependencies validated |
| 10:10:00 | Recovery database promoted              |
| 10:13:00 | Application infrastructure ready        |
| 10:19:00 | Financial reconciliation completed      |
| 10:21:00 | Validated service restored              |

Actual modeled RTO:

\\[ RTO=21\text{ minutes} \\]

If the approved RTO is 30 minutes, this illustrative incident satisfies the objective.

Suppose the last verified recoverable transaction boundary was 09:59:35.

\\[ RPO=25\text{ seconds} \\]

A 60-second RPO objective would also be satisfied by this time-based measure.

Nevertheless, every missing acknowledged financial operation still requires appropriate investigation.

## **13.3 Scenario B — Network partition with both regions running**

Region A and Region B cannot communicate.

Region A continues receiving customer traffic.

Region B's monitoring reports that Region A is unreachable.

Unsafe response:

```plaintext
Promote Region B immediately
Redirect some customers
Allow both regions to process payments
```

Safe response:

```plaintext
Establish authoritative incident state
Verify quorum or supported fencing mechanism
Prevent conflicting writes
Assess recoverable history
Promote only under approved authority
```

Network unreachability is not proof of primary failure.

## **13.4 Scenario C — External settlement without recovered ledger record**

Suppose the recovery database contains:

| Operation | Acknowledged | Recovered | Externally settled |
| --------- | ------------ | --------- | ------------------ |
| P1001     | Yes          | Yes       | Yes                |
| P1002     | Yes          | No        | Yes                |
| P1003     | Yes          | Yes       | No                 |
| P1004     | Unknown      | Yes       | Yes                |

Interpretation:

- P1001 is consistent with the available evidence.
- P1002 requires reconstruction or approved financial correction.
- P1003 may require pending-settlement investigation.
- P1004 represents an uncertain acknowledgment outcome.

Blindly retrying all four payments could create duplicate external effects.

## **13.5 Scenario D — Shared identity outage**

Both regional databases remain healthy, but application identities cannot acquire required credentials.

The disaster is not primarily a database availability failure.

Promoting the remote database may provide no benefit.

Recovery requires approved identity continuity measures and verification of application authentication dependencies.

## **13.6 Scenario E — Ransomware affecting both replicas**

A destructive administrative operation is replicated from Region A to Region B.

Both regions contain corrupted state.

The appropriate recovery mechanism is not ordinary geographic replica promotion.

Use an independently protected historical recovery point, clean-room infrastructure and financial reconciliation, as established in Lesson 35.

## **13.7 Scenario F — Failback with divergent histories**

Suppose:

```plaintext
Common history: P1001–P1100

Former primary:
P1101, P1102, P1103

Recovery primary:
P1104, P1105, P1106
```

The former primary's extra operations may have external consequences.

Before re-seeding it, preserve its divergent history and reconcile the affected operations.

Discarding the old database files without investigating those transactions could destroy important financial evidence.

## **13.8 Financial recovery SQL**

Compare expected acknowledgment evidence with recovered operations:

```sql
SELECT
    a.operation_id,
    a.payload_hash AS expected_hash,
    r.payload_hash AS recovered_hash

FROM acknowledged_operations AS a

LEFT JOIN recovered_operations AS r
    ON r.operation_id = a.operation_id

WHERE r.operation_id IS NULL
   OR r.payload_hash <> a.payload_hash;
```

Find external settlements missing from recovery:

```sql
SELECT
    s.operation_id,
    s.settlement_reference,
    s.amount_units,
    s.currency

FROM external_settlement_evidence AS s

LEFT JOIN recovered_operations AS r
    ON r.operation_id = s.operation_id

WHERE r.operation_id IS NULL;
```

Check recovered ledger balance:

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

Independent evidence must be genuinely independent of the failed recovery history.

Restoring the acknowledgment table from the same incomplete database may conceal missing acknowledged operations.

# **14. Practical engineering laboratories**

The database and Azure laboratories below are controlled exercises intended for disposable environments. They have not been executed against live regional infrastructure in this lesson.

The BankDBRE Python tests have been executed.

## **Laboratory 01 — Recovery critical-path analysis**

Use the actual BankDBRE scheduler:

```python
from dr import Task, schedule

tasks = [
    Task("declare", 120),
    Task("fence", 180, ("declare",)),
    Task("network", 300, ("declare",)),
    Task("keys", 240, ("declare",)),
    Task("promote", 240, ("fence", "keys")),
    Task("app", 180, ("network", "promote")),
    Task("reconcile", 360, ("app",)),
    Task("cutover", 120, ("reconcile",))
]

for task, window in schedule(tasks)[0].items():
    print(task, window)
```

Repeat with slower key recovery and faster database promotion.

Determine which changes affect the overall critical path.

## **Laboratory 02 — Replication backlog and capacity**

Model several degraded network scenarios.

| Experiment | Generation | Receive  | Duration |
| ---------- | ---------- | -------- | -------- |
| A          | 100 MB/s   | 100 MB/s | 30 min   |
| B          | 100 MB/s   | 50 MB/s  | 30 min   |
| C          | 100 MB/s   | 0 MB/s   | 30 min   |
| D          | 100 MB/s   | 150 MB/s | 30 min   |

Use `backlog()` and `catchup()`.

Compare estimated log retention capacity and recovery duration.

## **Laboratory 03 — SQL Server planned failover**

In a supported disposable Availability Group environment:

1. Generate synthetic ledger transactions.
2. Record acknowledged operation identities independently.
3. Confirm synchronization.
4. Perform a supported planned failover.
5. Reconnect through the listener.
6. Verify all expected operations.
7. Measure failover and application reconnection duration.

Record database promotion time separately from business-service RTO.

## **Laboratory 04 — SQL Server asynchronous recovery**

Configure a laboratory remote asynchronous replica.

Generate a controlled workload while introducing bounded replication delay.

Inspect:

```sql
SELECT
    synchronization_state_desc,
    log_send_queue_size,
    log_send_rate,
    redo_queue_size,
    redo_rate

FROM sys.dm_hadr_database_replica_states;
```

Perform any forced failover only in the disposable environment after isolating the old writer.

Compare actual missing acknowledged operation identities with the pre-failover backlog estimate.

## **Laboratory 05 — SQL Server log shipping recovery**

Create a laboratory full backup and recurring log backups.

Copy and restore the logs into a separate secondary database.

Measure:

| Metric                   | Unit      |
| ------------------------ | --------- |
| Backup scheduling delay  | Seconds   |
| Copy duration            | Seconds   |
| Restore duration         | Seconds   |
| Latest recoverable point | Timestamp |
| Final recovery duration  | Seconds   |

Introduce an intentional restore delay and compare its effect on recoverability and readiness.

## **Laboratory 06 — PostgreSQL remote streaming replication**

Create a physical standby using `pg_basebackup`.

Inspect:

```sql
SELECT
    application_name,
    state,
    sync_state,
    sent_lsn,
    flush_lsn,
    replay_lsn
FROM pg_stat_replication;
```

Generate controlled WAL activity.

Compare transport backlog and replay backlog.

## **Laboratory 07 — PostgreSQL promotion and timeline divergence**

In a disposable two-cluster environment:

- Stop or otherwise safely fence the original primary.
- Promote the standby.
- Execute synthetic writes on the new primary.
- Inspect the resulting timeline history.
- Evaluate whether the former primary meets `pg_rewind` prerequisites.
- Rewind or rebuild the former primary.
- Rejoin it as a standby.

Never reconnect an unverified former primary as a writable production node.

## **Laboratory 08 — PostgreSQL replication-slot retention**

Temporarily disconnect a laboratory standby while generating a bounded workload.

Measure retained WAL through `pg_replication_slots`.

Restore connectivity and measure catch-up.

Set a predefined maximum disk-usage threshold to avoid uncontrolled WAL growth.

## **Laboratory 09 — MySQL GTID comparison**

Execute:

```sql
SELECT GTID_SUBTRACT(
    'aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:1-100',
    'aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:1-95'
);
```

Expected:

```plaintext
aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa:96-100
```

Repeat with overlapping ranges and replica-only transaction identities.

## **Laboratory 10 — MySQL ClusterSet switchover**

Using a properly configured nonproduction ClusterSet:

1. Inspect cluster and replication status.
2. Generate synthetic payments.
3. Perform a supported planned primary-cluster switchover.
4. Verify MySQL Router connectivity.
5. Compare GTID history.
6. Reconcile recovered payment identities.
7. Record actual recovery duration.

Emergency failover testing should be a separately authorized exercise.

## **Laboratory 11 — Azure regional recovery**

Provision a supported nonproduction regional database recovery architecture.

Validate:

```plaintext
Primary and recovery resource configuration
Replication progress
Regional identity access
Key access
Private DNS
Application deployment
Messaging connectivity
Database promotion
Financial reconciliation
Traffic cutover
```

Record actual provisioning, promotion and validation durations.

Cloud resources may incur charges.

## **Laboratory 12 — Connection storm and retry testing**

Create a synthetic application workload with bounded connection pools.

Simulate a database endpoint interruption.

Compare:

| Configuration | Retry behavior                                        |
| ------------- | ----------------------------------------------------- |
| A             | Immediate retry                                       |
| B             | Fixed retry interval                                  |
| C             | Exponential backoff                                   |
| D             | Exponential backoff with jitter and admission control |

Measure connection attempts, successful reconnections, database CPU and application P99 latency.

Use bounded concurrency to avoid overwhelming the test environment.

## **Laboratory 13 — Outbox reconciliation**

Construct independent sets:

```python
database = {"P1001", "P1003"}

messages = {"P1001", "P1002", "P1003"}

settlements = {"P1001", "P1002"}

print(settlements - database)
print(messages - database)
print(database - settlements)
```

Expected:

```plaintext
{'P1002'}
{'P1002'}
{'P1003'}
```

Classify each discrepancy according to the payment lifecycle rather than automatically retrying or deleting it.

## **Laboratory 14 — Recovery policy fault injection**

Use BankDBRE v0.4:

```python
from dr import Recovery

r = Recovery({"P1001": "hash-001"})

r.declare("commander")

r.promote("operator")
```

Expected:

```plaintext
ValueError: invalid transition
```

The promotion is blocked because fencing has not been established.

Repeat with missing financial operations, unavailable dependencies and invalid cutover approval.

These classes of policy failure are covered by the executed regression suite.

## **Laboratory 15 — Disaster recovery tabletop exercise**

Use the following illustrative scenario:

```plaintext
Primary region unreachable.
Remote replication lag estimated at 45 seconds.
External settlement provider remains operational.
Normal identity administration unavailable.
Immutable backups accessible.
Recovery region has 60% of production capacity.
```

The operational exercise should establish recovery ownership, fencing evidence, approved data-loss tolerance, minimum service capacity, identity recovery, financial reconciliation and traffic authorization.

This is an engineering exercise, not a knowledge assessment.

## **Laboratory 16 — Full recovery evidence collection**

Produce a recovery report containing:

```json
{
  "exercise_id": "DR-LAB-036",
  "environment": "nonproduction",
  "recovery_strategy": "regional-replica-promotion",
  "target_rpo_seconds": 60,
  "target_rto_seconds": 1800,
  "actual_rpo_seconds": null,
  "actual_rto_seconds": null,
  "missing_acknowledged_operations": null,
  "payload_mismatches": null,
  "external_settlement_discrepancies": null,
  "fencing_verified": false,
  "financial_validation": "pending",
  "cutover_approval": "pending"
}
```

Populate the actual measurements only after executing the exercise.

# **15. Production readiness and architecture decision records**

## **15.1 Cross-platform regional DR decision matrix**

| Capability                     | SQL Server                 | PostgreSQL                               | MySQL                                  |
| ------------------------------ | -------------------------- | ---------------------------------------- | -------------------------------------- |
| Local HA                       | Availability Groups / FCI  | Streaming replication plus orchestration | InnoDB Cluster                         |
| Regional replication           | Async AG / Distributed AG  | Remote streaming replication             | Async replication / ClusterSet         |
| Backup-based regional recovery | Log shipping / restore     | Base backup and WAL                      | Physical or logical backup plus binlog |
| Recovery history identity      | LSN and recovery fork      | LSN and timeline                         | GTID set                               |
| Planned role transfer          | Supported AG failover      | Coordinated switchover                   | ClusterSet switchover                  |
| Emergency promotion            | Forced failover            | Standby promotion                        | Forced primary-cluster failover        |
| Former primary recovery        | Rejoin or re-seed          | `pg_rewind` or rebuild                   | Rejoin or rebuild                      |
| Client routing                 | Listener                   | Proxy / orchestration                    | MySQL Router                           |
| Financial reconciliation       | Application responsibility | Application responsibility               | Application responsibility             |

## **15.2 Banking recovery strategy matrix**

| Service                | Proposed strategy                                                 |
| ---------------------- | ----------------------------------------------------------------- |
| Core ledger            | Single authoritative writer, local synchronous HA, regional DR    |
| Payment API            | Multi-region application deployment with controlled write routing |
| Settlement processing  | Durable operation identity and external reconciliation            |
| Customer read services | Geographic read capability where consistency permits              |
| Reconciliation         | Recoverable batch checkpoints and replay                          |
| Regulatory reporting   | Independent historical data protection                            |
| Analytics              | Lower-cost regional recovery where BIA permits                    |

## **15.3 ADR-DBRE-004 — Regional disaster recovery architecture**

| Field                   | Decision                                                       |
| ----------------------- | -------------------------------------------------------------- |
| Status                  | Proposed                                                       |
| Context                 | Local HA cannot independently protect against regional failure |
| Database topology       | Active-passive regional write authority                        |
| Local replication       | Synchronous where supported and justified                      |
| Regional replication    | Asynchronous by default, subject to approved RPO               |
| Recovery infrastructure | Warm or hot according to business tier                         |
| Historical recovery     | Independent immutable backup capability                        |
| Promotion               | Requires verified exclusive write authority                    |
| Data loss               | Must be quantified and handled through approved policy         |
| Traffic cutover         | Separate from database promotion                               |
| Financial validation    | Independent acknowledgment and settlement reconciliation       |
| Failback                | Rewind or rebuild before controlled switchover                 |
| Automation              | Durable, idempotent and auditable orchestration                |
| Recovery testing        | Periodic controlled regional exercises                         |

### **Alternatives considered**

| Alternative                                     | Reason not selected as the default         |
| ----------------------------------------------- | ------------------------------------------ |
| Local HA only                                   | Insufficient regional failure coverage     |
| Backup-only recovery                            | May not satisfy aggressive RTO             |
| Cross-region synchronous replication everywhere | Latency and availability trade-offs        |
| Unrestricted multi-primary ledger               | Difficult financial consistency guarantees |
| Automatic promotion based only on health probes | Split-brain risk                           |
| Immediate unrestricted traffic after promotion  | Unverified business correctness            |
| Direct failback to former primary               | Divergent history risk                     |

### **Consequences**

The selected design introduces additional infrastructure cost, operational complexity, regional replication monitoring and reconciliation requirements.

It provides clearer financial write authority and separately testable local HA, regional recovery and historical recovery capabilities.

## **15.4 ADR-DBRE-005 — Recovery validation before customer traffic**

| Field            | Decision                                                                        |
| ---------------- | ------------------------------------------------------------------------------- |
| Status           | Proposed                                                                        |
| Context          | Database promotion does not prove business-service correctness                  |
| Decision         | Keep promoted database isolated from ordinary customer traffic until validation |
| Required gates   | Fencing, integrity, dependencies, reconciliation and approval                   |
| Failure behavior | Hold or restrict service                                                        |
| Evidence         | Independently retained recovery records                                         |
| Trade-off        | Additional validation time consumes RTO budget                                  |
| Mitigation       | Automate evidence collection and rehearse reconciliation                        |

## **15.5 Production readiness checklist**

**Regional DR readiness**

0 / 24 verified

**Business recovery**

Business impact analysis approved

Recovery tiers and minimum viable capacity defined

RPO and RTO measurable

Maximum tolerable downtime established

**Regional infrastructure**

Recovery-region capacity validated

Independent networking and DNS available

Infrastructure as code recoverable

Identity and encryption-key recovery tested

**Database recovery**

Regional replication monitored

Exclusive write authority enforceable

Planned and emergency failover tested

Independent backup recovery tested

Failback and re-seeding procedures tested

**Financial correctness**

Independent acknowledgment evidence available

Ledger integrity and completeness validated

External settlement reconciliation implemented

Outbox and consumer idempotency validated

Uncertain transaction outcomes investigated

**Operations and governance**

Disaster declaration authority documented

Independent cutover approval defined

Recovery runbooks rehearsed

Recovery evidence retained independently

Actual RPO and RTO measured

Recovery automation interruption tested

Operational readiness tracking, not a knowledge assessment or regulatory certification.

# **16. Official references, engineering summary and progression**

## **16.1 SQL Server references**

| Reference                                                                                                                                                                                          | Subject                             |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------- |
| [Always On Availability Groups](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/overview-of-always-on-availability-groups-sql-server?utm_source=chatgpt.com)     | HA and DR architecture              |
| [Availability modes](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/availability-modes-always-on-availability-groups?utm_source=chatgpt.com)                    | Synchronous and asynchronous commit |
| [Distributed Availability Groups](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/distributed-availability-groups?utm_source=chatgpt.com)                        | Multi-AG architecture               |
| [Failover and failover modes](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/failover-and-failover-modes-always-on-availability-groups?utm_source=chatgpt.com)  | Authority transfer                  |
| [Log shipping](https://learn.microsoft.com/en-us/sql/database-engine/log-shipping/about-log-shipping-sql-server?utm_source=chatgpt.com)                                                            | Backup-based regional recovery      |
| [HADR database replica states](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-hadr-database-replica-states-transact-sql?utm_source=chatgpt.com) | Replication observability           |

## **16.2 PostgreSQL references**

| Reference                                                                                                              | Subject                          |
| ---------------------------------------------------------------------------------------------------------------------- | -------------------------------- |
| [PostgreSQL 18 high availability](https://www.postgresql.org/docs/18/high-availability.html?utm_source=chatgpt.com)    | HA and replication               |
| [Warm standby and streaming replication](https://www.postgresql.org/docs/18/warm-standby.html?utm_source=chatgpt.com)  | Physical standby architecture    |
| [Replication configuration](https://www.postgresql.org/docs/18/runtime-config-replication.html?utm_source=chatgpt.com) | Replication settings             |
| [Continuous archiving and PITR](https://www.postgresql.org/docs/18/continuous-archiving.html?utm_source=chatgpt.com)   | WAL-based recovery               |
| [pg_rewind](https://www.postgresql.org/docs/18/app-pgrewind.html?utm_source=chatgpt.com)                               | Former-primary resynchronization |
| [Monitoring statistics](https://www.postgresql.org/docs/18/monitoring-stats.html?utm_source=chatgpt.com)               | Replication diagnostics          |
| [Patroni documentation](https://patroni.readthedocs.io/en/latest/?utm_source=chatgpt.com)                              | PostgreSQL HA orchestration      |
| [PostgreSQL source](https://github.com/postgres/postgres?utm_source=chatgpt.com)                                       | Internal implementation          |

## **16.3 MySQL references**

| Reference                                                                                                                | Subject                       |
| ------------------------------------------------------------------------------------------------------------------------ | ----------------------------- |
| [MySQL 8.4 replication](https://dev.mysql.com/doc/refman/8.4/en/replication.html?utm_source=chatgpt.com)                 | Replication fundamentals      |
| [GTID replication](https://dev.mysql.com/doc/refman/8.4/en/replication-gtids.html?utm_source=chatgpt.com)                | Transaction history           |
| [Semi-synchronous replication](https://dev.mysql.com/doc/refman/8.4/en/replication-semisync.html?utm_source=chatgpt.com) | Remote acknowledgment         |
| [Group Replication](https://dev.mysql.com/doc/refman/8.4/en/group-replication.html?utm_source=chatgpt.com)               | Local cluster coordination    |
| [MySQL Shell 8.4](https://dev.mysql.com/doc/mysql-shell/8.4/en/?utm_source=chatgpt.com)                                  | InnoDB Cluster and ClusterSet |
| [MySQL source code](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)                                        | Replication internals         |

## **16.4 Azure and application references**

| Reference                                                                                                                                             | Subject                         |
| ----------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------- |
| [Azure SQL active geo-replication](https://learn.microsoft.com/en-us/azure/azure-sql/database/active-geo-replication-overview?utm_source=chatgpt.com) | Geographic database replicas    |
| [Azure SQL failover groups](https://learn.microsoft.com/en-us/azure/azure-sql/database/failover-group-sql-db?utm_source=chatgpt.com)                  | Coordinated regional recovery   |
| [Azure SQL recovery using backups](https://learn.microsoft.com/en-us/azure/azure-sql/database/recovery-using-backups?utm_source=chatgpt.com)          | Geo-restore and PITR            |
| [Azure PostgreSQL Flexible Server](https://learn.microsoft.com/en-us/azure/postgresql/flexible-server/?utm_source=chatgpt.com)                        | Managed PostgreSQL              |
| [Azure MySQL Flexible Server](https://learn.microsoft.com/en-us/azure/mysql/flexible-server/?utm_source=chatgpt.com)                                  | Managed MySQL                   |
| [Azure Well-Architected Reliability](https://learn.microsoft.com/en-us/azure/well-architected/reliability/?utm_source=chatgpt.com)                    | Reliability architecture        |
| [EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency?utm_source=chatgpt.com)                 | Transaction retries             |
| [Azure Service Bus documentation](https://learn.microsoft.com/en-us/azure/service-bus-messaging/?utm_source=chatgpt.com)                              | Messaging recovery capabilities |
| [NIST SP 800-34 Rev. 1](https://csrc.nist.gov/pubs/sp/800/34/r1/final?utm_source=chatgpt.com)                                                         | Contingency planning            |

## **16.5 Essential mathematical formulas**

| Concept                            | Formula                                      |
| ---------------------------------- | -------------------------------------------- |
| Independent joint regional failure | \\(q_Aq_B\\)                                 |
| Conditional joint failure          | \\(P(A)P(B\mid A)\\)                         |
| Common-cause failure               | \\(q_c+(1-q_c)q_Aq_B\\)                      |
| Actual RPO                         | \\(t_f-t_r\\)                                |
| Actual RTO                         | \\(t_v-t_f\\)                                |
| Replication backlog                | \\(\max(0,B_0+(g-r)t)\\)                     |
| Catch-up duration                  | \\(B/(r-g)\\), when \\(r>g\\)                |
| Transport backlog                  | \\(L_s-L_d\\)                                |
| Replay backlog                     | \\(L_d-L_a\\)                                |
| Required recovery capacity         | \\(\lambda+B/T\\)                            |
| Earliest task start                | \\(\max EF\_{\text{predecessors}}\\)         |
| Recovery critical path             | \\(\max EF_i\\)                              |
| Potential missing transactions     | \\(\lambda\times\text{loss interval}\\)      |
| Missing settlements in database    | \\(S\setminus D\\)                           |
| Recovery readiness SLI             | \\(T\_{\text{ready}}/T\_{\text{observed}}\\) |

## **16.6 Complete disaster recovery mental model**

## **16.7 Critical engineering conclusions**

| Concept                  | What to retain                                                 |
| ------------------------ | -------------------------------------------------------------- |
| HA                       | Protects against supported component failures                  |
| DR                       | Reconstructs service after major disruption                    |
| Business continuity      | Preserves essential business operations                        |
| Regional replication     | Reduces recovery time but may expose data loss                 |
| Synchronous commit       | Trades latency and availability for stronger remote durability |
| Fencing                  | Prevents conflicting authoritative writers                     |
| Promotion                | Changes database role, not necessarily business readiness      |
| DNS failover             | Redirects traffic but does not establish write authority       |
| Recovery DAG             | Determines the recovery critical path                          |
| Capacity engineering     | Ensures recovery can sustain live demand and backlog           |
| GTID, LSN and timeline   | Identify recovery history in engine-specific ways              |
| Financial reconciliation | Establishes business correctness beyond database consistency   |
| Failback                 | Requires authoritative history synchronization                 |
| Recovery exercises       | Provide evidence that recovery objectives are achievable       |

**The central principle of Lesson 36: disaster recovery is a controlled transfer and reconstruction of authoritative business state, not merely a database failover.**

## **16.8 Verification, assumptions and limitations**

| Area                                     | Verification status |
| ---------------------------------------- | ------------------- |
| Actual BankDBRE v0.3 package reused      | Completed           |
| BankDBRE v0.4 implementation             | Completed           |
| New DR tests                             | 10 passed           |
| Inherited HA and backup tests            | 16 passed           |
| Actual SQLite backup/restore integration | Executed            |
| Total test execution duration            | 0.214 seconds       |
| Live SQL Server regional failover        | Not executed        |
| Live PostgreSQL regional failover        | Not executed        |
| Live MySQL ClusterSet failover           | Not executed        |
| Live Azure recovery exercise             | Not executed        |
| Production-scale benchmark               | Not performed       |
| Official documentation live revalidation | Not performed       |

I selected a deterministic Python recovery policy model, an abstract dependency scheduler and strict financial reconciliation gates for BankDBRE v0.4.

The model uses trusted evidence assertions instead of real infrastructure fencing and authenticated approval. It is intentionally educational.

All regional latency values, incident timelines, financial exposures, capacity figures and infrastructure costs in this lesson are illustrative unless explicitly identified as actual test measurements.

Version-specific database commands and Azure service capabilities should be checked against the linked documentation before production use.

# **Learning progress**

Master curriculum coverage

# **36 / 104 lessons**

# **34.6%**

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

4/12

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

2 phases covered · Phase 03 is 33.3% covered · 68 lessons remaining. Curriculum coverage does not imply mastery or completion of every laboratory.

## **Phase 03 — BankDBRE capstone progression**

| Version  | Lesson | Capability                                | Status              |
| -------- | ------ | ----------------------------------------- | ------------------- |
| v0.1     | 33     | Reliability baseline and SLO engineering  | Covered             |
| v0.2     | 34     | HA policy simulation                      | Covered             |
| v0.3     | 35     | Backup and restore validation             | 16 tests passed     |
| **v0.4** | **36** | **Disaster recovery orchestration model** | **26 tests passed** |
| v0.5     | 37     | Replication engineering                   | Next                |
| v0.6     | 38     | Production maintenance automation         | Pending             |
| v0.7     | 39     | Capacity forecasting                      | Pending             |
| v0.8     | 40     | Unified observability                     | Pending             |
| v0.9     | 41     | Incident response automation              | Pending             |
| v0.10    | 42     | Fault injection                           | Pending             |
| v0.11    | 43     | Zero-downtime migration                   | Pending             |
| v1.0     | 44     | Integrated enterprise DBRE platform       | Pending             |

# **Next lesson — Lesson 37**

## **Database Replication Internals**

Lesson 36 examined replication as a regional recovery capability. Lesson 37 will investigate how replication actually works inside database engines.

We will move deeper into transaction log capture, transport protocols, durable acknowledgment, replay scheduling, parallel application, replication consistency and divergence detection.

BankDBRE v0.5 — Replication pipeline and consistency engineering.

### **Reusable lesson prompt**

Start Lesson 37 — Database Replication Internals. Continue Phase 03 Database Reliability Engineering with SQL Server, PostgreSQL and MySQL InnoDB replication fundamentals, physical versus logical replication, statement-based versus row-based replication, log capture, log sequence numbers, WAL positions, GTIDs, transaction ordering, log sender and receiver architecture, replication transport protocols, batching, compression, network flow control, durable acknowledgments, synchronous, asynchronous and semi-synchronous replication, group commit, replication slots, WAL retention, relay logs, replication origins, parallel redo and parallel apply, dependency tracking, commit ordering, transaction conflicts, replication lag decomposition, read-after-write consistency, monotonic reads, causal consistency, replica read routing, SQL Server Availability Group log transport and redo, SQL Server transactional replication and CDC distinctions, PostgreSQL physical streaming replication and logical decoding, publications and subscriptions, MySQL binary log replication, multithreaded appliers, Group Replication and ClusterSet internals, replication topology, cascading replicas, delayed replicas, replication divergence, errant transactions, checksums, re-seeding, replication monitoring, mathematical throughput and latency models, source-code investigation, enterprise banking scenarios, controlled laboratories, production runbooks, architecture decision records and BankDBRE v0.4 to v0.5 implementation based on the actual previous package. Follow our established 16-section learning standard. Distinguish actual measurements from illustrative examples and execute available implementation tests. No knowledge assessment.

&#x20;Copy promptStart Lesson 37&#x20;
