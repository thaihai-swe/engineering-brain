# **Lesson 48 — Distributed Replication Architecture**

**Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum**

Phase 04 — Distributed Data Systems & Architecture

Curriculum coverage including this lesson

# **48 / 104**

46.15% of master curriculum

Phase 04 coverage

# **4 / 14**

28.57% of distributed systems phase

**Capstone:** BankDDS v0.3 → v0.4

**Previous lesson:** Consensus Algorithms

**Next lesson:** Distributed Transactions

Lesson 37 examined database replication internals, including SQL Server transaction logs, PostgreSQL WAL and MySQL binary logs.

Lessons 45–47 established distributed communication, consistency models and consensus algorithms.

Lesson 48 brings these concepts together at the distributed storage architecture level. Our objective is to understand how systems maintain multiple copies of authoritative data while balancing durability, consistency, availability, geographic distribution, recovery time and performance.

## **1. Fundamental theory of distributed replication**

### **1.1 What is replication?**

Replication is the process of maintaining multiple copies of logical data or state across independent storage locations.

Its primary objectives are fault tolerance, durability, availability, read scalability, geographic locality and operational continuity.

However, replication alone does not guarantee any particular consistency model.

Three replicas can contain three different versions of the same record. The replication protocol determines whether that divergence is permitted, how it is detected and how it is resolved.

### **1.2 Replication versus other distributed mechanisms**

| Mechanism                | Responsibility                                 |
| ------------------------ | ---------------------------------------------- |
| Replication              | Maintain multiple copies of state              |
| Consensus                | Establish authoritative decisions              |
| Partitioning             | Divide data into independently managed subsets |
| Distributed transactions | Coordinate atomic effects across resources     |
| Backup                   | Preserve recoverable historical state          |
| Caching                  | Maintain disposable copies for performance     |
| CDC                      | Publish changes from an authoritative source   |
| Anti-entropy             | Detect and repair divergent replica state      |

A production distributed database typically combines several of these mechanisms.

### **1.3 Replication architecture families**

| Architecture      | Write authority                        | Principal challenge           |
| ----------------- | -------------------------------------- | ----------------------------- |
| Single leader     | One authoritative writer               | Failover and stale leadership |
| Multi-leader      | Multiple writable leaders              | Concurrent write conflicts    |
| Leaderless        | Coordinator communicates with replicas | Version reconciliation        |
| Chain replication | Writes enter chain head                | Chain reconfiguration         |
| Consensus-backed  | Leader plus protocol quorum            | Coordination latency          |
| Primary-backup    | Designated primary                     | Safe promotion and durability |

### **1.4 Replication representation**

| Representation  | Replicated content                        | Example                        |
| --------------- | ----------------------------------------- | ------------------------------ |
| Physical        | Storage-level changes or recovery records | PostgreSQL physical WAL        |
| Logical         | Logical row or object changes             | PostgreSQL logical replication |
| Statement-based | Executed database statements              | MySQL statement-based binlog   |
| Row-based       | Changed row images                        | MySQL row-based binlog         |
| Operation-based | Commands applied to state                 | Replicated state machines      |
| State-based     | Entire state or mergeable state fragments | State-based CRDTs              |

Physical replication generally requires closer compatibility between source and target storage formats.

Logical replication enables greater transformation and version flexibility, but requires careful treatment of schemas, transaction boundaries, identities and unsupported object types.

### **1.5 Replication is not backup**

Replication can rapidly propagate accidental deletion, malicious modification, application defects and incorrect financial postings.

Independent, historically recoverable backups remain mandatory even when every transaction is synchronously replicated.

## **2. Mathematical foundations of replication**

### **2.1 Replication factor**

The replication factor, RF, describes the number of copies maintained for a logical data item.

For a dataset of size \\(D\\):

\\[ Storage\_{raw}=D\times RF \\]

For a 4 TB database:

| Replication factor | Raw storage | Additional replica storage |
| ------------------ | ----------- | -------------------------- |
| 1                  | 4 TB        | 0 TB                       |
| 2                  | 8 TB        | 4 TB                       |
| 3                  | 12 TB       | 8 TB                       |
| 5                  | 20 TB       | 16 TB                      |

Actual physical consumption also includes indexes, logs, snapshots, temporary data, compression and storage-engine amplification.

### **2.2 Replica availability**

Assuming independent replica availability \\(p\\), the probability that at least one of \\(N\\) replicas is available is:

\\[ A\_{any}=1-(1-p)^N \\]

For a majority-based system:

\\[ A\_{quorum}= \sum\_{k=Q}^{N} \binom Nk p^k(1-p)^{N-k} \\]

Where:

\\[ Q=\lfloor N/2\rfloor+1 \\]

Assuming individual replica availability of 99%:

| Replicas | At least one available | Majority available |
| -------- | ---------------------- | ------------------ |
| 1        | 99%                    | 99%                |
| 3        | 99.9999%               | 99.9702%           |
| 5        | 99.99999999%           | 99.99901494%       |

These are mathematical illustrations, not production availability forecasts.

The independence assumption is particularly dangerous in cloud architecture. Shared networking, storage, identity services, software versions and operational procedures can create correlated failures.

### **2.3 Read and write quorums**

Let:

- \\(N\\): replication factor.
- \\(W\\): replicas required to acknowledge a write.
- \\(R\\): replicas consulted for a read.

A conventional quorum-intersection condition is:

\\[ R+W>N \\]

For intersecting write quorums:

\\[ 2W>N \\]

### **Read/write quorum explorer**

Replication factor N

**3**

Read quorum R

**2**

Write quorum W

**2**

1

W

2

R+W

3

R

Minimum R/W overlap

# **1**

Minimum W/W overlap

# **1**

Read and write quorums must intersect

Fixed replica membership is assumed. Quorum intersection alone does not establish linearizability.

### **2.4 Why quorum intersection is insufficient**

Even with \\(N=3,R=2,W=2\\), strong consistency can fail if the protocol permits:

- Sloppy quorums involving different replica sets.
- Concurrent writes with ambiguous version ordering.
- Incorrect timestamp-based conflict resolution.
- Partially completed writes.
- Unsafe membership changes.
- Reads that select the wrong version.

An atomic-register protocol such as ABD adds version ordering and appropriate read/write-back phases to quorum communication.

Raft instead establishes an authoritative ordered history through consensus.

### **2.5 Replication latency**

For parallel synchronous replication, let follower acknowledgment latencies be sorted:

\\[ a\_{(1)}\le a\_{(2)}\le \cdots \le a\_{(N-1)} \\]

If the leader counts toward the write quorum:

\\[ T\_{quorum}\approx a\_{(W-1)} \\]

This assumes \\(W\ge2\\), successful communication and equivalent eligible acknowledgment semantics.

For five replicas with follower acknowledgment times of 2, 4, 12 and 40 ms:

| Required total copies | Remote acknowledgment contribution |
| --------------------- | ---------------------------------- |
| 1                     | 0 ms                               |
| 2                     | 2 ms                               |
| 3                     | 4 ms                               |
| 4                     | 12 ms                              |
| 5                     | 40 ms                              |

Requiring all replicas to acknowledge makes foreground latency sensitive to the slowest replica.

### **2.6 Backlog and catch-up mathematics**

Let:

- \\(B_0\\): initial replication backlog.
- \\(g\\): source log-generation rate.
- \\(r\\): replica processing rate.

\\[ B(t)=\max(0,B_0+(g-r)t) \\]

When \\(r>g\\):

\\[ T\_{catchup}=\frac{B_0}{r-g} \\]

### **Replica recovery calculator**

Initial backlog

**120 GB**

Source generation rate

**40 MB/s**

Replica processing rate

**100 MB/s**

Net catch-up capacity

# **60 MB/s**

Estimated catch-up time

# **33.3 min**

Illustrative constant-rate model using decimal GB and MB. Real catch-up rates vary with workload, storage and transaction dependencies.

## **3. Replication topology and internal architecture**

### **3.1 Single-leader replication**

All authoritative writes pass through one leader per replication group.

\#chatgpt-mermaid-\_r_d14\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_d14\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_d14\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_d14\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_d14\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d14\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_d14\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_d14\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_d14\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_d14\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_d14\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_d14\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d14\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d14\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_d14\_ p{margin:0;}#chatgpt-mermaid-\_r_d14\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d14\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d14\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d14\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_d14\_ .label text,#chatgpt-mermaid-\_r_d14\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d14\_ .node rect,#chatgpt-mermaid-\_r_d14\_ .node circle,#chatgpt-mermaid-\_r_d14\_ .node ellipse,#chatgpt-mermaid-\_r_d14\_ .node polygon,#chatgpt-mermaid-\_r_d14\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_d14\_ .rough-node .label text,#chatgpt-mermaid-\_r_d14\_ .node .label text,#chatgpt-mermaid-\_r_d14\_ .image-shape .label,#chatgpt-mermaid-\_r_d14\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_d14\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_d14\_ .rough-node .label,#chatgpt-mermaid-\_r_d14\_ .node .label,#chatgpt-mermaid-\_r_d14\_ .image-shape .label,#chatgpt-mermaid-\_r_d14\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_d14\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_d14\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d14\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d14\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_d14\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_d14\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_d14\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_d14\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_d14\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_d14\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_d14\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d14\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d14\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_d14\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d14\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_d14\_ .icon-shape,#chatgpt-mermaid-\_r_d14\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_d14\_ .icon-shape p,#chatgpt-mermaid-\_r_d14\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_d14\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_d14\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_d14\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_d14\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_d14\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_d14\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_d14\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_d14\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_d14\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d14\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_d14\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_d14\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_d14\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d14\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_d14\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_d14\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d14\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_d14\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_d14\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d14\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_d14\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d14\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_d14\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_d14\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_d14\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_d14\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_d14\_ .node rect,#chatgpt-mermaid-\_r_d14\_ .node circle,#chatgpt-mermaid-\_r_d14\_ .node ellipse,#chatgpt-mermaid-\_r_d14\_ .node polygon,#chatgpt-mermaid-\_r_d14\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_d14\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_d14\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_d14\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_d14\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d14\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ClientLeaderAuthoritative logFollower 1Follower 2Remote replicaRead routing

Advantages include straightforward write ordering, fewer application-level conflicts and simpler enforcement of transactional constraints.

The main architectural challenge is establishing safe authority during leader replacement.

### **3.2 Multi-leader replication**

Multiple leaders independently accept writes and exchange changes.

Useful scenarios include geographically distributed applications, disconnected operation and workloads with naturally partitioned ownership.

The principal difficulty is concurrent updates to the same logical object.

For example:

```plaintext
Initial balance: SGD 1,000

Region A accepts withdrawal of SGD 800.
Region B accepts withdrawal of SGD 700.

Both regions independently observe sufficient funds.
```

After reconciliation, the combined withdrawals exceed the initial balance.

Ordinary last-write-wins or counter merging cannot repair the original authorization decisions.

Financial systems should normally assign exclusive write ownership to a balance or use a transaction protocol that coordinates the invariant.

### **3.3 Leaderless replication**

A coordinator sends reads and writes to multiple replicas.

Replica CReplica BReplica ACoordinatorClientReplica CReplica BReplica ACoordinatorClient#chatgpt-mermaid-\_r_d19\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_d19\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_d19\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_d19\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_d19\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d19\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_d19\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_d19\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_d19\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_d19\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_d19\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_d19\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d19\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d19\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_d19\_ p{margin:0;}#chatgpt-mermaid-\_r_d19\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_d19\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d19\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d19\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_d19\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d19\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_d19\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_d19\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_d19\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_d19\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_d19\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_d19\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_d19\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_d19\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_d19\_ .labelText,#chatgpt-mermaid-\_r_d19\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_d19\_ .loopText,#chatgpt-mermaid-\_r_d19\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_d19\_ .sectionTitle,#chatgpt-mermaid-\_r_d19\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_d19\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_d19\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_d19\_ .noteText,#chatgpt-mermaid-\_r_d19\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_d19\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_d19\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_d19\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_d19\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_d19\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_d19\_ .actor-man circle,#chatgpt-mermaid-\_r_d19\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_d19\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_d19\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_d19\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_d19\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_d19\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_d19\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d19\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_d19\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_d19\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_d19\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d19\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_d19\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_d19\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d19\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_d19\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_d19\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d19\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_d19\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d19\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}par[Replication]May remain temporarily behindWrite version 12Store version 12Store version 12Store version 12ACKACKWrite acknowledged

Dynamo-style architectures use combinations of quorum operations, version metadata, hinted handoff and anti-entropy.

Their consistency guarantees depend on the precise protocol rather than the absence of a permanent leader.

### **3.4 Chain replication**

In the classic chain replication architecture, writes enter the head and propagate through the chain. The tail serves reads and establishes completion according to the protocol.

This can provide strong consistency with efficient pipelining, but chain membership and failure recovery must be coordinated safely.

### **3.5 Consensus-backed replication**

Raft-backed storage systems maintain many independent replication groups.

Each group maintains its own term, log, commit index and replica membership.

This architecture distributes write authority across groups rather than creating a single global bottleneck.

Transactions spanning multiple groups still require additional coordination.

### **3.6 Replica roles**

| Role            | Stores data              | Votes      | Typical responsibility         |
| --------------- | ------------------------ | ---------- | ------------------------------ |
| Leader          | Yes                      | Yes        | Coordinate writes              |
| Voting follower | Yes                      | Yes        | Replication and elections      |
| Learner         | Yes                      | No         | Catch-up before promotion      |
| Read replica    | Usually                  | Usually no | Read scalability               |
| Witness         | Implementation-dependent | Often      | Authority or quorum assistance |
| Archive replica | Historical data          | No         | Retention and recovery         |

A witness must not automatically be counted as a full durable data copy.

## **4. Replication pipelines and durability semantics**

### **4.1 The complete replication pipeline**

Each stage can become an independent bottleneck.

### **4.2 Replication watermarks**

For an ordered log, define:

\\[ L_c=\text{source committed position} \\]

\\[ L_r=\text{replica received position} \\]

\\[ L_f=\text{replica durable flush position} \\]

\\[ L_a=\text{replica applied position} \\]

Within a compatible history and appropriate position domain:

\\[ L_a\le L_f\le L_r \\]

The source committed position is a separate boundary. Replicas may receive records that are not yet committed.

### **Illustrative committed-prefix replication progress**

Source committed

10,000

Replica received

9,900

Replica flushed

9,700

Replica applied

9,400

Receive gap

# **100**

Flush gap

# **200**

Apply gap

# **300**

Positions represent abstract ordered entries, not interchangeable SQL Server LSNs, PostgreSQL WAL locations or MySQL GTIDs.

A replica may be fully durable but still unable to serve a sufficiently fresh read.

### **4.3 Acknowledgment boundaries**

| Acknowledgment boundary | What it establishes                               |
| ----------------------- | ------------------------------------------------- |
| Source memory           | Operation reached volatile source state           |
| Source durable log      | Source has persisted required recovery evidence   |
| Remote receive          | Replica received the required records             |
| Remote durable flush    | Replica persisted required records                |
| Remote apply            | Replica executed the required changes             |
| Consensus commit        | Protocol established authoritative log commitment |

The acknowledgment boundary must be explicitly documented.

Remote receipt does not necessarily mean remote persistence. Remote persistence does not necessarily mean remote read visibility.

### **4.4 Synchronous replication**

The source waits for a configured remote condition before acknowledging success.

This can provide zero acknowledged-data loss for specified failure scenarios, provided that the acknowledgment, durability, promotion and fencing requirements all hold.

It does not protect against every possible disaster or correlated failure.

### **4.5 Asynchronous replication**

The source acknowledges without waiting for the remote replica to satisfy the replication condition.

Advantages:

- Lower foreground write latency.
- Reduced WAN sensitivity.
- Greater geographic flexibility.

Disadvantages include potential acknowledged-data loss during promotion and stale replica reads.

### **4.6 Semi-synchronous replication**

Semi-synchronous systems wait for a remote acknowledgment under specified conditions, but may not wait for application or may fall back to asynchronous behavior.

MySQL semi-synchronous replication is a representative example.

The engineering question is not simply whether semi-sync is enabled. It is whether the required acknowledgment was obtained for the particular transaction and what happens when the acknowledgment timeout expires.

### **4.7 Flow control and backpressure**

A replication sender cannot indefinitely generate more data than the receiver can process.

Production mechanisms include bounded queues, receiver credits, rate limiting, adaptive batching, disk spill, workload throttling and admission control.

Without backpressure:

```plaintext
Slow replica
    → Retained log growth
    → Source disk pressure
    → Increased write latency
    → Client retries
    → Additional workload pressure
    → Potential outage
```

Replication reliability therefore depends on capacity management as well as protocol correctness.

## **5. Replica placement and geographic replication**

### **5.1 Failure-domain-aware placement**

A replica count is meaningful only when considered alongside the placement of those replicas.

| Failure domain        | Example                             |
| --------------------- | ----------------------------------- |
| Process               | Database process crash              |
| Host                  | Physical or virtual machine failure |
| Rack                  | Shared power or network failure     |
| Availability zone     | Datacenter-scale disruption         |
| Region                | Geographic service disruption       |
| Administrative domain | Compromised credentials             |
| Software domain       | Common defective software release   |

Three replicas on one physical host provide little protection against host failure.

Three replicas using one compromised administrative identity may provide little protection against malicious deletion.

### **5.2 Regional HA with asynchronous DR**

This architecture separates low-latency regional high availability from geographically distant disaster recovery.

A complete primary-region failure can still lose acknowledged transactions that had not reached the remote durable boundary.

### **5.3 Globally synchronous replication**

Consider five voting replicas:

| Region    | Voters |
| --------- | ------ |
| Singapore | 2      |
| Tokyo     | 2      |
| Sydney    | 1      |

A majority requires three votes.

No individual region contains a majority. Consequently, every new majority commitment requires communication across at least two regions.

This placement can survive the loss of any one region, assuming the remaining replicas can communicate and have suitable state.

The trade-off is WAN-dependent write latency.

### **5.4 Illustrative geographic latency comparison**

0 ms50 ms100 ms150 ms200 msSame zoneCross-zoneNearby regionDistant regionIntercontinental

These values are synthetic. They are not measured cloud-region RTTs.

The architecture should be evaluated using actual end-to-end quorum latency, including network, storage, serialization and application processing.

### **5.5 Regional survivability rule**

For a fixed majority-based group, losing a region containing \\(n_r\\) voters leaves:

\\[ N\_{remaining}=N-n_r \\]

Progress requires:

\\[ N-n_r\ge Q \\]

For five voters, placing three in one region means losing that region destroys the majority.

A five-voter deployment is not automatically region-resilient.

## **6. Replica consistency, read routing and session guarantees**

### **6.1 Read-routing policies**

| Policy                | Guarantee or objective                                              |
| --------------------- | ------------------------------------------------------------------- |
| Primary read          | Route to authoritative primary; authority still requires validation |
| Nearest replica       | Optimize geographic latency                                         |
| Least-loaded replica  | Optimize resource utilization                                       |
| Minimum applied index | Preserve a required history prefix                                  |
| Bounded staleness     | Enforce a defined freshness bound                                   |
| ReadIndex             | Establish a suitable linearizable read boundary                     |
| Quorum read           | Read multiple replicas under a defined protocol                     |

### **6.2 Read-your-writes**

A payment application creates a transaction and immediately queries its status.

If the status query is routed to a lagging replica, it may incorrectly report that the payment does not exist.

A consistency token can carry the minimum required replication position.

```json
{
  "history_id": "payments-group-17",
  "minimum_applied_index": 105420
}
```

The router selects a replica only if:

\\[ History\_{replica}=History\_{token} \\]

\\[ AppliedIndex\_{replica}\ge RequiredIndex \\]

This provides a minimum-prefix requirement under a trusted, compatible committed history.

It does not independently establish linearizability.

### **6.3 Read eligibility example**

### **Consistency-aware replica selection**

Required applied index

**105,420**

**Replica A**

105,430 · Compatible history

Eligible

**Replica B**

105,425 · Compatible history

Eligible

**Replica C**

105,410 · Compatible history

Ineligible

**Replica D**

105,430 · Different history

Ineligible

A numerically higher position from an incompatible history must not satisfy the token.

### **6.4 Bounded staleness**

Bounded staleness may be expressed in time, versions or log positions.

Examples:

```plaintext
Maximum time lag: 5 seconds
Maximum version lag: 100 committed operations
Minimum required index: 105420
```

These are not interchangeable without additional assumptions.

A replica that has applied 100 fewer transactions might be milliseconds behind during peak traffic or hours behind during an idle period.

Time-based lag measurements also require careful treatment of clock synchronization and missing heartbeat evidence.

### **6.5 Monotonic reads**

A user should not observe a newer version and subsequently observe an older version of the same history.

A session can retain:

\\[ RequiredIndex\_{new}= \max(RequiredIndex\_{old},ObservedIndex) \\]

The next read must satisfy the updated token.

### **6.6 C# consistency-aware routing example**

```csharp
public sealed record ReadToken(
    string History,
    long MinimumAppliedIndex);

public sealed record ReplicaStatus(
    string Endpoint,
    string History,
    long AppliedIndex,
    bool Healthy,
    DateTimeOffset ObservedAt);

public static class ReplicaRouter
{
    public static ReplicaStatus? Select(
        IEnumerable<ReplicaStatus> replicas,
        ReadToken token,
        DateTimeOffset now,
        TimeSpan maximumTelemetryAge)
    {
        return replicas
            .Where(r =>
                r.Healthy &&
                r.History == token.History &&
                r.AppliedIndex >= token.MinimumAppliedIndex &&
                r.ObservedAt <= now &&
                now - r.ObservedAt <= maximumTelemetryAge)
            .OrderByDescending(r => r.AppliedIndex)
            .FirstOrDefault();
    }
}
```

This is an illustrative routing policy, not a complete consistency protocol.

Production serving endpoints must validate their own eligibility. Router telemetry alone cannot prevent a race involving replica replacement or history changes.

When no eligible replica exists, the application can wait for a bounded period, route to a validated authoritative endpoint or explicitly fail the freshness requirement.

## **7. Divergence, conflict resolution and anti-entropy**

### **7.1 Types of replica divergence**

| Divergence           | Cause                                           |
| -------------------- | ----------------------------------------------- |
| Missing suffix       | Replica has not received recent operations      |
| Apply backlog        | Received changes are not yet applied            |
| Conflicting suffix   | Previous leader accepted uncommitted operations |
| Concurrent versions  | Multiple leaders independently modified an item |
| Missing records      | Replication failure or incorrect filtering      |
| Corrupted state      | Storage or software failure                     |
| Incompatible history | Restore, promotion or cluster replacement       |

Different divergence types require different repair mechanisms.

### **7.2 Version vectors**

Version vectors distinguish causal ordering from concurrency.

Suppose two replicas maintain counters for A and B:

```plaintext
Version X = {A: 3, B: 1}
Version Y = {A: 2, B: 2}
```

Neither vector dominates the other.

The versions are concurrent.

A vector \\(V\\) dominates \\(U\\) when:

\\[ \forall i,\ V_i\ge U_i \\]

and at least one component is greater.

Concurrent versions require an explicit merge or conflict-resolution policy.

### **7.3 Conflict-resolution strategies**

| Strategy              | Suitable use                    | Principal limitation                           |
| --------------------- | ------------------------------- | ---------------------------------------------- |
| Last-write-wins       | Replaceable preferences         | Can silently lose concurrent changes           |
| Multi-value register  | Preserve competing values       | Requires later resolution                      |
| CRDT counter          | Mergeable counters              | Does not enforce arbitrary balance constraints |
| Set union             | Additive membership             | Removal semantics require care                 |
| Application merge     | Domain-specific objects         | Complex correctness requirements               |
| Exclusive ownership   | Financial aggregates            | Requires authority coordination                |
| Manual reconciliation | Exceptional financial conflicts | Operational cost and delay                     |

Last-write-wins should not be the default conflict policy for authoritative payment or ledger records.

### **7.4 Read repair**

A coordinator reads several replicas and identifies inconsistent versions.

It returns the version selected by the protocol and may repair stale replicas.

```plaintext
Replica A: version 12
Replica B: version 12
Replica C: version 10

Selected version: 12
Repair target: Replica C
```

Read repair helps frequently accessed data converge.

Cold data may remain inconsistent indefinitely without background repair.

### **7.5 Hinted handoff**

When an intended replica is unavailable, another node may temporarily retain a hint describing the missed update.

After the target returns, the hint is replayed.

Hints are not a substitute for comprehensive repair. They can expire, be lost or become insufficient after extended outages.

### **7.6 Anti-entropy and Merkle trees**

Anti-entropy compares replica state and repairs differences.

Merkle trees reduce the amount of data that must be compared.

If root hashes match, the represented datasets are equivalent with high probability, assuming consistent canonicalization and a suitable hash function.

If they differ, descend into mismatching branches.

### **7.7 Canonical financial checksums**

Checksums require consistent representations of:

- Primary keys and row ordering.
- Null values and empty strings.
- Decimal precision and scale.
- Currency codes.
- Time zones and timestamp precision.
- Character encoding.
- Schema versions.
- Transaction boundaries.

A checksum over inconsistent serialization formats can report false divergence.

A matching checksum also cannot prove that the source data was financially correct.

### **7.8 Tombstones and deleted-data resurrection**

A deleted record may be represented by a tombstone.

```plaintext
Version 10: account preference exists
Version 11: tombstone
```

If a replica misses version 11 and tombstones are removed before repair, the stale replica may later reintroduce version 10.

Safe tombstone garbage collection must account for replica outage duration, repair progress, membership changes and the protocol's deletion semantics.

This is particularly important for privacy deletion and regulatory retention workflows.

## **8. Replica bootstrap, snapshots and log compaction**

### **8.1 The bootstrap problem**

A new replica cannot always replay the entire historical log.

A common solution is:

\#chatgpt-mermaid-\_r_d3m\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_d3m\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_d3m\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_d3m\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_d3m\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3m\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_d3m\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_d3m\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_d3m\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_d3m\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_d3m\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_d3m\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d3m\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d3m\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_d3m\_ p{margin:0;}#chatgpt-mermaid-\_r_d3m\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3m\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3m\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3m\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_d3m\_ .label text,#chatgpt-mermaid-\_r_d3m\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3m\_ .node rect,#chatgpt-mermaid-\_r_d3m\_ .node circle,#chatgpt-mermaid-\_r_d3m\_ .node ellipse,#chatgpt-mermaid-\_r_d3m\_ .node polygon,#chatgpt-mermaid-\_r_d3m\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_d3m\_ .rough-node .label text,#chatgpt-mermaid-\_r_d3m\_ .node .label text,#chatgpt-mermaid-\_r_d3m\_ .image-shape .label,#chatgpt-mermaid-\_r_d3m\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_d3m\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_d3m\_ .rough-node .label,#chatgpt-mermaid-\_r_d3m\_ .node .label,#chatgpt-mermaid-\_r_d3m\_ .image-shape .label,#chatgpt-mermaid-\_r_d3m\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_d3m\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_d3m\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d3m\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d3m\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_d3m\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_d3m\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_d3m\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_d3m\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_d3m\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_d3m\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_d3m\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3m\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3m\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_d3m\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3m\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_d3m\_ .icon-shape,#chatgpt-mermaid-\_r_d3m\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_d3m\_ .icon-shape p,#chatgpt-mermaid-\_r_d3m\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_d3m\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_d3m\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_d3m\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_d3m\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_d3m\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_d3m\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_d3m\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_d3m\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_d3m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d3m\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_d3m\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_d3m\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_d3m\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d3m\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_d3m\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_d3m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d3m\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_d3m\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_d3m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d3m\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_d3m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d3m\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_d3m\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_d3m\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_d3m\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_d3m\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_d3m\_ .node rect,#chatgpt-mermaid-\_r_d3m\_ .node circle,#chatgpt-mermaid-\_r_d3m\_ .node ellipse,#chatgpt-mermaid-\_r_d3m\_ .node polygon,#chatgpt-mermaid-\_r_d3m\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_d3m\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_d3m\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_d3m\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_d3m\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d3m\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Establish source historyCapture consistent snapshotRecord snapshot watermarkTransfer and verify snapshotInstall state atomicallyReplay subsequent logentriesCatch up and validateEnable eligible replica role

The snapshot and incremental log must form a complete, nonconflicting history.

### **8.2 Snapshot consistency boundary**

A snapshot through log position \\(S\\) represents:

\\[ State_S=\delta(State_0,Log[1:S]) \\]

Recovery then applies:

\\[ Log[S+1:T] \\]

Incorrectly choosing the snapshot boundary can create missing or duplicate operations.

### **8.3 Snapshot metadata**

A production snapshot manifest should include information such as:

```json
{
  "format_version": 1,
  "cluster_id": "bank-dds-prod",
  "replication_group": "payments-17",
  "history_id": "history-001",
  "last_included_index": 105420,
  "last_included_term": 42,
  "schema_version": 7,
  "checksum_algorithm": "SHA-256",
  "checksum": "<computed digest>"
}
```

Additional requirements may include encryption metadata, membership configuration, object manifests, signatures and application deduplication state.

### **8.4 Snapshot transfer cost**

For snapshot size \\(D\\) and effective transfer bandwidth \\(b\\):

\\[ T\_{transfer}\ge\frac{D}{b} \\]

Illustrative example:

```plaintext
Snapshot size:       2 TB
Effective bandwidth: 250 MB/s
Source log rate:     40 MB/s
```

Minimum transfer time:

\\[ \frac{2,000,000}{250}=8000\text{ seconds} \\]

Approximately 2 hours and 13 minutes.

During transfer, the source generates:

\\[ 40\times8000=320000\text{ MB} \\]

Approximately 320 GB of additional log.

Snapshot provisioning must therefore account for incremental catch-up, not just initial transfer duration.

### **8.5 Log compaction**

True consensus-log compaction requires preserving the index and term boundary needed by elections, replication and snapshot installation.

Deleting old entries from an ordinary array without adapting these mechanisms is unsafe.

### **8.6 Log retention versus replica recovery**

A system can retain sufficient history for incremental recovery or compact history and require snapshot installation for sufficiently lagging replicas.

Long retention increases storage consumption.

Aggressive compaction increases snapshot-transfer frequency.

The retention policy should account for maximum expected outage, source log-generation rate, recovery bandwidth and operational recovery objectives.

### **8.7 Membership and rebalancing**

Safe rebalancing follows a controlled lifecycle:

```plaintext
Provision learner
    → Bootstrap
    → Catch up
    → Validate
    → Promote using membership protocol
    → Transfer leadership if required
    → Remove old replica safely
```

Do not remove a healthy voter merely because a replacement server has started.

The replacement must satisfy the required state, membership and durability conditions.

## **9. Cross-platform replication architecture**

### **9.1 Comprehensive comparison**

| Technology              | Main replication model                 | Authority and consistency considerations                 |
| ----------------------- | -------------------------------------- | -------------------------------------------------------- |
| SQL Server AG           | Physical transaction-log replication   | Primary authority, synchronous/asynchronous modes        |
| PostgreSQL              | Physical WAL and logical changes       | Primary/standby, configurable synchronous commit         |
| MySQL InnoDB            | Binary-log replication                 | GTID histories, asynchronous or semi-sync                |
| MySQL Group Replication | Group communication and certification  | Group membership and transaction consistency             |
| Cassandra               | Leaderless, partitioned replication    | Tunable consistency, repair, LWT for specific operations |
| Dynamo-style systems    | Leaderless or coordinator-based        | Version reconciliation and quorum policies               |
| Redis                   | Primary-replica replication            | Primarily asynchronous, failover loss possible           |
| etcd                    | Raft replicated state machine          | Consensus-backed authoritative state                     |
| CockroachDB             | Per-range Raft replication             | Distributed SQL transactions above replication           |
| TiKV                    | Per-region Raft replication            | Distributed transactional key-value storage              |
| Kafka                   | Leader and in-sync replica replication | Partition log durability and metadata coordination       |
| Azure Cosmos DB         | Managed distributed replication        | Configurable consistency contracts                       |

### **9.2 SQL Server Availability Groups**

SQL Server maintains secondary database copies through transaction-log transport, hardening and redo.

Important diagnostic distinctions:

```plaintext
Log send queue
    ≠ Redo queue
    ≠ Data-loss exposure
    ≠ Read freshness
```

Diagnostic query:

```sql
SELECT
    DB_NAME(database_id) AS database_name,
    is_local,
    synchronization_state_desc,
    synchronization_health_desc,
    log_send_queue_size,
    log_send_rate,
    redo_queue_size,
    redo_rate,
    last_hardened_lsn,
    last_redone_lsn
FROM sys.dm_hadr_database_replica_states;
```

The availability and freshness of remote DMV observations depend on the connection context and replica role.

SQL Server LSNs must not be treated as simple byte counters.

### **9.3 PostgreSQL streaming replication**

PostgreSQL exposes separate sent, written, flushed and replayed WAL positions.

Run on the primary:

```sql
SELECT
    application_name,
    state,
    sync_state,
    sent_lsn,
    write_lsn,
    flush_lsn,
    replay_lsn,
    pg_wal_lsn_diff(
        pg_current_wal_lsn(),
        replay_lsn
    ) AS replay_gap_bytes
FROM pg_stat_replication;
```

Replication-slot retention:

```sql
SELECT
    slot_name,
    slot_type,
    active,
    restart_lsn,
    confirmed_flush_lsn,
    pg_wal_lsn_diff(
        pg_current_wal_lsn(),
        restart_lsn
    ) AS retained_wal_bytes
FROM pg_replication_slots;
```

Slots can protect required WAL from premature removal, but inactive or slow consumers can cause substantial source storage pressure.

### **9.4 PostgreSQL acknowledgment levels**

| `synchronous_commit` setting | Simplified behavior                                                |
| ---------------------------- | ------------------------------------------------------------------ |
| `off`                        | Does not wait for local WAL flush for every commit                 |
| `local`                      | Waits for local durability, not synchronous standby acknowledgment |
| `remote_write`               | Waits for configured standby OS-level write                        |
| `on`                         | Waits for configured synchronous standby durable flush             |
| `remote_apply`               | Waits for configured standby replay                                |

Remote behavior requires appropriate synchronous standby configuration.

These modes represent materially different latency, durability and visibility contracts.

### **9.5 MySQL InnoDB replication**

MySQL replication distinguishes InnoDB redo logging from server-level binary logging.

```plaintext
InnoDB transaction
    → Redo / binary-log coordination
    → Binary log
    → Replica receiver
    → Relay log
    → Replica applier
    → InnoDB state
```

Inspect a configured replica:

```sql
SHOW REPLICA STATUS\G
```

Inspect worker-level progress:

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

GTIDs represent transaction identities. They should be compared using set operations rather than ordinary numeric subtraction.

```sql
SELECT GTID_SUBTRACT(
    @required_gtid_set,
    @@GLOBAL.gtid_executed
) AS missing_transactions;
```

An empty result indicates the required GTID set is covered, subject to valid history and transaction identity assumptions.

### **9.6 Cassandra**

Cassandra distributes partitions across replica sets and supports configurable consistency levels.

Illustrative CQL:

```sql
CREATE KEYSPACE bank_lab
WITH replication = {
    'class': 'NetworkTopologyStrategy',
    'dc1': 3,
    'dc2': 3
};
```

The datacenter names must match the actual deployment.

Typical consistency levels include `ONE`, `QUORUM`, `LOCAL_QUORUM`, `EACH_QUORUM` and `ALL`.

Lightweight transactions provide stronger coordination for supported conditional operations. They should not be confused with ordinary quorum writes.

### **9.7 Redis**

Redis replication is generally asynchronous.

The `WAIT` command can wait for replicas to acknowledge replication progress:

```redis
SET payment:lab:100 status-pending
WAIT 1 1000
```

This does not transform Redis into a strongly consistent distributed transaction database.

Replication acknowledgment, persistence configuration, failover selection and possible data loss must be considered separately.

Useful diagnostic commands:

```redis
INFO replication
ROLE
INFO persistence
```

### **9.8 Kafka**

Kafka separates metadata coordination from partition data replication.

Important concepts:

- Replication factor.
- Leader and follower replicas.
- In-sync replica set.
- High watermark.
- Producer acknowledgments.
- Minimum in-sync replicas.
- Last stable offset for transactional visibility.

A commonly used durability-oriented configuration is:

```properties
# Topic configuration
min.insync.replicas=2

# Producer configuration
acks=all
enable.idempotence=true
```

Assuming replication factor three, this configuration aims to preserve useful write availability after one replica failure while requiring appropriate ISR acknowledgment.

Kafka producer idempotence does not independently make an external database update or settlement request exactly once.

### **9.9 Azure distributed data platforms**

| Azure service                 | Architecture consideration                              |
| ----------------------------- | ------------------------------------------------------- |
| Azure SQL Database            | Managed HA, zone redundancy and geo-replication options |
| Azure SQL Managed Instance    | Managed SQL Server-compatible HA and DR                 |
| Azure Database for PostgreSQL | Managed HA and read-replica capabilities                |
| Azure Database for MySQL      | Managed HA and read replicas                            |
| Azure Cosmos DB               | Multi-region distribution and configurable consistency  |
| Azure Managed Redis           | Cache replication and supported availability options    |
| Azure Event Hubs              | Managed partitioned event-streaming infrastructure      |

Service tier, region, configuration and feature availability affect the exact guarantees.

Do not assume all managed replicas provide identical acknowledgment semantics, zero regional RPO or transparent failover.

## **10. Source-code investigation and implementation internals**

### **10.1 Representative source map**

| Project    | Source area                                 | Investigation target                        |
| ---------- | ------------------------------------------- | ------------------------------------------- |
| PostgreSQL | `src/backend/replication/walsender.c`       | WAL transmission                            |
| PostgreSQL | `src/backend/replication/walreceiver.c`     | WAL reception                               |
| PostgreSQL | `src/backend/replication/slot.c`            | Replication-slot lifecycle                  |
| PostgreSQL | `src/backend/replication/syncrep.c`         | Synchronous acknowledgment                  |
| PostgreSQL | `src/backend/access/transam/xlogrecovery.c` | Recovery and replay                         |
| MySQL      | `sql/rpl_replica.cc`                        | Replica lifecycle                           |
| MySQL      | `sql/rpl_rli.cc`                            | Relay-log state                             |
| MySQL      | `sql/rpl_gtid*`                             | GTID tracking                               |
| MySQL      | `plugin/group_replication/`                 | Group replication                           |
| Redis      | `src/replication.c`                         | Replication backlog and synchronization     |
| etcd Raft  | `raft.go`, `log.go`                         | Replication and commitment                  |
| TiKV       | `components/raftstore/`                     | Replicated regions                          |
| Cassandra  | `org/apache/cassandra/service/`             | Coordination and storage services           |
| Cassandra  | `org/apache/cassandra/repair/`              | Anti-entropy repair                         |
| Kafka      | `core/`, `storage/`, `raft/`                | Partition storage and metadata coordination |

These are representative investigation entry points. Exact file layouts vary by release.

### **10.2 Replication sender internals**

A typical sender maintains:

```plaintext
Replica identity
Compatible history
Next position to transmit
Last acknowledged position
Outstanding batches
Flow-control window
Retry state
Connection state
```

The sender must distinguish a successfully transmitted message from an acknowledgment that establishes durable progress.

### **10.3 Replication receiver internals**

A typical receiver pipeline:

```plaintext
Decode message
    → Validate source and history
    → Validate position continuity
    → Detect duplicate or conflicting entry
    → Append required data
    → Persist according to durability contract
    → Acknowledge eligible progress
    → Schedule application
```

Duplicate delivery is normal in distributed systems.

The receiver must distinguish an exact duplicate from a different payload using the same position.

### **10.4 Parallel application**

Independent transactions can sometimes be applied concurrently.

For example:

```plaintext
Transaction 101: modifies Account A
Transaction 102: modifies Account B
Transaction 103: modifies Account A
```

Transactions 101 and 102 may be independent.

Transaction 103 depends on the preceding modification to Account A.

Parallel application requires dependency tracking and an appropriate commit-visibility mechanism.

A high worker count does not guarantee high replication throughput when transactions contend on the same hot records.

### **10.5 SQL Server investigation boundary**

SQL Server source code is proprietary.

Supported DMVs, Extended Events, wait statistics and execution traces can establish observable behavior, but should not be presented as direct inspection of internal source algorithms.

No upstream repository checkout or live database source investigation was performed for this lesson.

## **11. Build from scratch — BankDDS v0.4**

### **11.1 Actual implementation deliverable**

**BankDDS v0.4 — Distributed Replication**

Based on the actual BankDDS v0.3 package

Download BankDDS v0.4

Complete regression suite

# **49 / 49**

Actual execution time

# **0.015 s**

Inherited tests passed

# **37**

New replication tests passed

# **12**

All 12 inherited archive files preserved byte-for-byte

ZIP integrity verified

I extracted the actual `bankdds_v03.zip`, inspected its Raft implementation and extended it with a committed-state replication and recovery layer.

The inherited simulator, consistency checker and Raft implementation remain unchanged.

### **11.2 Architectural decision**

The inherited Raft implementation uses array positions as absolute log indices and maintains its complete log history.

Implementing true Raft log compaction would require coordinated changes to:

- Election log eligibility.
- AppendEntries index translation.
- Follower conflict repair.
- Persistent snapshot metadata.
- Snapshot installation.
- Commit and application boundaries.
- Existing safety assertions.

Rather than truncate the voting log unsafely, this milestone introduces a **committed-prefix replication projection**.

It demonstrates bounded application, snapshot validation, recovery and projection-log compaction without changing the inherited consensus protocol.

True voting-replica snapshot bootstrap and durable consensus-log storage remain future implementation work.

### **11.3 Actual package architecture**

The new projection is a derived state layer. It is not an additional voting member or a replacement for the Raft log.

### **11.4 Package structure**

```plaintext
bankdds_v04/
├── simulator.py
├── consistency.py
├── raft.py
├── replication.py             NEW
├── test_simulator.py
├── test_consistency.py
├── test_raft.py
├── test_replication.py        NEW
├── README.md
├── README-v01.md
├── README-v03.md
├── README-v04.md              NEW
├── regression-v01.txt
├── regression.txt
├── regression-v03.txt
└── regression-v04.txt         NEW
```

| New file            | Purpose                                     |
| ------------------- | ------------------------------------------- |
| replication.py      | Replication projection and recovery         |
| test_replication.py | Twelve new tests                            |
| README-v04.md       | Implementation instructions and limitations |
| regression-v04.txt  | Actual regression evidence                  |

### **11.5 Actual snapshot representation**

```python
from dataclasses import dataclass

@dataclass(frozen=True)
class Snapshot:
    history: str
    index: int
    term: int
    values: tuple
    checksum: str
```

The snapshot captures a history identifier, last included index, last included term, complete integer state and SHA-256 checksum.

The integer-only state machine is inherited from Lesson 47.

### **11.6 Actual checksum implementation**

```python
import hashlib
import json

def digest(history, entries):
    return hashlib.sha256(
        json.dumps(
            [history, entries],
            separators=(',', ':')
        ).encode()
    ).hexdigest()
```

The checksum covers snapshot history, position, term and values.

This detects accidental changes to the represented snapshot. It does not authenticate the snapshot source or protect against an attacker who can modify both the data and checksum.

### **11.7 Projection state**

```python
class Projection:
    def __init__(self, history):
        if not isinstance(history, str) or not history:
            raise ValueError('history')

        self.history = history
        self.base = 0
        self.base_term = 0
        self.values = []
        self.tail = []

    @property
    def applied(self):
        return self.base + len(self.tail)

    @property
    def term(self):
        return (
            self.tail[-1][0]
            if self.tail
            else self.base_term
        )
```

The projection maintains:

- A compacted base index.
- A compacted base term.
- Materialized integer state.
- Post-snapshot entries.

Its absolute applied index is independent of the number of retained tail entries.

\\[ AppliedIndex=BaseIndex+TailLength \\]

### **11.8 Actual incremental application**

```python
def append(self, index, term, value):
    if (
        type(index) is not int
        or index != self.applied + 1
    ):
        raise ValueError('gap')

    if (
        type(term) is not int
        or term < max(1, self.term)
        or type(value) is not int
    ):
        raise ValueError('entry')

    self.tail.append((term, value))
    self.values.append(value)
```

This rejects missing positions, decreasing terms and unsupported command types.

It expects exactly the next entry. Repeated synchronization is safe through the controller's progress tracking, rather than through arbitrary duplicate acceptance in `append()`.

### **11.9 Actual bounded synchronization**

```python
def sync(self, node, limit=None):
    if not self.raft.net.nodes[node].online:
        raise RuntimeError('offline')

    if limit is not None and (
        type(limit) is not int or limit < 0
    ):
        raise ValueError('limit')

    p = self.raft.peers[node]
    r = self.projections[node]

    if (
        r.applied > p.commit
        or r.values != p.applied[:r.applied]
    ):
        raise ValueError('divergence')

    end = (
        p.commit
        if limit is None
        else min(p.commit, r.applied + limit)
    )

    for i in range(r.applied + 1, end + 1):
        r.append(i, *p.log[i])

    return end
```

The controller consumes only the local Raft peer's committed prefix.

An isolated leader's uncommitted proposals cannot enter this projection through `sync()`.

The optional limit provides a deterministic application budget.

### **11.10 Snapshot creation and projection compaction**

```python
def snapshot(self):
    v = tuple(self.values)
    i = self.applied
    t = self.term

    return Snapshot(
        self.history,
        i,
        t,
        v,
        digest(self.history, [i, t, v])
    )

def compact(self):
    self.install(self.snapshot())
```

After compaction, the projection retains its materialized state and absolute index but clears its redundant tail entries.

This is projection-tail compaction, not full Raft log compaction.

Because the educational state is an append-only list, the complete materialized state still grows with the number of operations.

### **11.11 Actual recovery validation**

```python
def recover(self, target, source):
    if not all(
        self.raft.net.nodes[n].online
        for n in (target, source)
    ):
        raise RuntimeError('offline')

    s = self.projections[source].snapshot()
    p = self.raft.peers[target]

    if (
        s.index > p.commit
        or tuple(p.applied[:s.index]) != s.values
        or p.log[s.index][0] != s.term
    ):
        raise ValueError('unverified prefix')

    self.projections[target].install(s)
```

The target must independently possess the corresponding committed and applied Raft history before the projection snapshot can be installed.

This prevents the projection recovery layer from becoming an alternative, uncoordinated authority mechanism.

The `install()` method additionally validates history identity, index and term bounds, snapshot shape, checksum and existing state compatibility.

### **11.12 Actual read eligibility**

```python
def eligible(self, history, index):
    return (
        history == self.history
        and type(index) is int
        and 0 <= index <= self.applied
    )
```

This establishes only a minimum-prefix requirement.

It does not establish that the node is online, that the history label is authenticated or that the returned value is linearizable.

### **11.13 Actual replication metrics**

```python
def metrics(self, node):
    p = self.raft.peers[node]
    r = self.projections[node]

    return dict(
        appended=len(p.log) - 1,
        committed=p.commit,
        raft_applied=len(p.applied),
        projected=r.applied,
        backlog=p.commit - r.applied,
        retained_entries=len(r.tail),
        snapshot_index=r.base
    )
```

The new layer distinguishes the inherited Raft application boundary from its own projection application boundary.

That distinction models architectures where a consensus-backed transactional store feeds a derived read model.

### **11.14 Implementation complexity**

Let \\(n\\) represent the number of applied commands and \\(k\\) the number of new commands.

| Operation                     | Approximate complexity                    |
| ----------------------------- | ----------------------------------------- |
| Append one projection entry   | Amortized \\(O(1)\\)                      |
| Minimum-index eligibility     | \\(O(1)\\)                                |
| Metrics collection            | \\(O(1)\\)                                |
| Synchronize \\(k\\) entries   | \\(O(n+k)\\), including prefix validation |
| Create snapshot               | \\(O(n)\\)                                |
| Validate and install snapshot | \\(O(n)\\)                                |
| Projection compaction         | \\(O(n)\\)                                |

The full-prefix comparison is intentionally simple and conservative.

A production implementation would normally use more efficient durable checkpoints, authenticated history metadata and incremental verification.

### **11.15 Running the package**

```bash
unzip bankdds_v04.zip -d bankdds_v04

cd bankdds_v04

python3 -m unittest -v
```

Python 3.10 or later is sufficient. No third-party packages are required.

## **12. Practical implementation laboratories and actual regression evidence**

### **12.1 Laboratory A — Replicated committed state**

```python
from raft import Raft
from replication import Replication

r = Raft("ABC")
r.elect("A")
r.drain()

x = Replication(r, "bank")

for value in [10, 20, 30]:
    r.propose("A", value)

    for _ in range(4):
        r.replicate("A")
        r.drain()

for node in "ABC":
    x.sync(node)
    print(node, x.projections[node].values)
```

Expected output:

```plaintext
A [10, 20, 30]
B [10, 20, 30]
C [10, 20, 30]
```

Equivalent committed-prefix synchronization behavior is covered by the executed tests.

### **12.2 Laboratory B — Bounded application and backlog**

Using the previous example, create a new projection controller:

```python
x = Replication(r, "bank")

x.sync("A", limit=1)

print(x.metrics("A"))
```

Expected output:

```python
{
    'appended': 3,
    'committed': 3,
    'raft_applied': 3,
    'projected': 1,
    'backlog': 2,
    'retained_entries': 1,
    'snapshot_index': 0
}
```

The consensus state is current, but the derived projection is behind.

### **12.3 Laboratory C — Snapshot compaction**

```python
x.sync("A")

p = x.projections["A"]

print(p.applied)
print(p.tail)

p.compact()

print(p.applied)
print(p.tail)
print(p.values)
```

Expected:

```plaintext
3
[(1, 10), (1, 20), (1, 30)]
3
[]
[10, 20, 30]
```

The absolute applied position is preserved.

### **12.4 Laboratory D — Lagging replica recovery**

```python
r = Raft("ABC")
r.elect("A")
r.drain()

x = Replication(r, "bank")

r.net.partition("A", "C")

r.propose("A", 100)

for _ in range(4):
    r.replicate("A")
    r.drain()

x.sync("A")

try:
    x.recover("C", "A")
except ValueError as error:
    print(error)
```

Expected:

```plaintext
unverified prefix
```

Replica C cannot install a projection snapshot whose prefix its underlying Raft peer has not yet validated.

Restore connectivity:

```python
r.net.heal("A", "C")

for _ in range(4):
    r.replicate("A")
    r.drain()

x.recover("C", "A")

print(x.projections["C"].values)
```

Expected:

```plaintext
[100]
```

The actual regression suite executed this partition, rejection, healing and recovery scenario.

### **12.5 Laboratory E — Snapshot corruption**

```python
from dataclasses import replace

snapshot = x.projections["A"].snapshot()

corrupted = replace(
    snapshot,
    values=(999,)
)

try:
    x.projections["B"].install(corrupted)
except ValueError as error:
    print(error)
```

Expected:

```plaintext
checksum
```

The checksum is no longer compatible with the modified payload.

### **12.6 Laboratory F — Minority partition**

```python
r = Raft("ABC")
r.elect("A")
r.drain()

x = Replication(r, "bank")

r.net.partition("A", "B")
r.net.partition("A", "C")

r.propose("A", 500)

for _ in range(4):
    r.replicate("A")
    r.drain()

x.sync("A")

print(x.metrics("A"))
```

Expected:

```python
{
    'appended': 1,
    'committed': 0,
    'raft_applied': 0,
    'projected': 0,
    'backlog': 0,
    'retained_entries': 0,
    'snapshot_index': 0
}
```

The local proposal exists, but it cannot become visible in the derived committed-state projection.

Notice that the projection backlog is zero. That does not mean the cluster is healthy: the uncommitted proposal backlog is one.

### **12.7 Actual test results**

# **49 tests passed**

Actual complete regression execution

37 inherited12 new

test_backlog

Bounded synchronization and backlog drainage

PASS

test_uncommitted

Exclude uncommitted minority proposals

PASS

test_compaction

Preserve state and absolute index

PASS

test_recover

Validated snapshot recovery and incremental continuation

PASS

test_lagging

Reject premature recovery; succeed after catch-up

PASS

test_corruption

Detect altered snapshot payload

PASS

test_history

Reject incompatible history

PASS

test_stale

Reject older snapshot

PASS

test_eligibility

Enforce minimum applied index and history

PASS

test_offline

Reject offline sync and resume after restart

PASS

test_gap

Reject noncontiguous entry

PASS

test_divergence

Reject conflicting snapshot prefix

PASS

Actual terminal output:

```plaintext
----------------------------------------------------------------------
Ran 49 tests in 0.015s

OK
```

The execution time measures the local Python regression suite. It is not a distributed replication latency or throughput benchmark.

### **12.8 Capability assessment**

| Capability                        | BankDDS v0.4 status |
| --------------------------------- | ------------------- |
| Inherited Raft integration        | Implemented         |
| Committed-prefix synchronization  | Implemented         |
| Bounded application               | Implemented         |
| Replication progress tracking     | Implemented         |
| Snapshot metadata                 | Implemented         |
| Snapshot checksum                 | Implemented         |
| Snapshot compatibility validation | Implemented         |
| Projection recovery               | Implemented         |
| Projection-tail compaction        | Implemented         |
| Minimum-index read eligibility    | Implemented         |
| Partition and recovery tests      | Executed            |
| True Raft InstallSnapshot RPC     | Not implemented     |
| Voting-log compaction             | Not implemented     |
| Actual durable log storage        | Not implemented     |
| Autonomous replica recovery       | Not implemented     |
| Dynamic membership                | Not implemented     |
| ReadIndex                         | Not implemented     |
| Financial ledger state machine    | Not implemented     |

## **13. Replication performance engineering and observability**

### **13.1 Network amplification**

For logical write rate \\(G\\) and replication factor \\(N\\), a simplified direct fan-out architecture generates:

\\[ Network\_{replication}\approx G(N-1) \\]

Assume:

```plaintext
Transactions per second: 20,000
Average log bytes per transaction: 2 KB
Replication factor: 5
```

Source log-generation rate:

\\[ G=20000\times2000=40\text{ MB/s} \\]

Replication network traffic:

\\[ 40\times4=160\text{ MB/s} \\]

Approximately 1.28 Gbps of outbound replication payload, excluding acknowledgments, retransmissions, encryption and protocol overhead.

### **13.2 Storage write amplification**

Let:

- \\(G\\): logical data write rate.
- \\(A_s\\): per-replica storage-engine write amplification.
- \\(N\\): number of full replicas.

A simplified cluster-wide estimate is:

\\[ PhysicalWrites\approx G\times A_s\times N \\]

0 MB/s200 MB/s400 MB/s600 MB/s800 MB/sRF 1RF 2RF 3RF 4RF 5

Illustrative assumptions: 40 MB/s logical writes and storage-engine amplification of 3×.

The actual amplification depends on logging, indexes, compaction, checkpointing, page modification patterns and storage behavior.

### **13.3 Bandwidth-delay product**

A replication connection needs sufficient in-flight data to utilize available bandwidth.

\\[ BDP=Bandwidth\times RTT \\]

For a 1 Gbps connection with 80 ms RTT:

\\[ BDP=125\text{ MB/s}\times0.08=10\text{ MB} \\]

Approximately 10 MB of in-flight data is needed to fully utilize the theoretical link capacity.

If the replication protocol allows only 1 MB outstanding:

\\[ Throughput\le\frac{1}{0.08}=12.5\text{ MB/s} \\]

Increasing bandwidth alone will not solve a protocol-window bottleneck.

### **13.4 Pipeline bottleneck analysis**

Consider the following illustrative capacities:

### **Replication pipeline capacity**

Source log generation

180 MB/s

Serialization

240 MB/s

Network transport

200 MB/s

Replica durable flush

160 MB/s

Replica apply

110 MB/s

Pipeline processing ceiling

# **110 MB/s**

Backlog growth at source rate

# **70 MB/s**

Synthetic capacities. Replica application is the bottleneck.

The source generates 180 MB/s, while the slowest stage processes 110 MB/s.

Without throttling or capacity improvement, the system accumulates approximately 252 GB of backlog per hour.

### **13.5 Replication lag is multidimensional**

A single `replication_lag_seconds` metric is insufficient for advanced diagnosis.

| Lag type        | Potential root cause                     |
| --------------- | ---------------------------------------- |
| Send lag        | Source CPU or transport congestion       |
| Receive lag     | Network throughput or connectivity       |
| Flush lag       | Replica storage latency                  |
| Apply lag       | CPU, locking or transaction dependencies |
| Projection lag  | Downstream application bottleneck        |
| Visibility lag  | Read routing or transaction visibility   |
| Recovery lag    | Snapshot transfer or replay              |
| Observation lag | Stale or missing telemetry               |

### **13.6 Proposed normalized metrics**

| Metric                                        | Meaning                         |
| --------------------------------------------- | ------------------------------- |
| `dds_replication_source_position`             | Authoritative source progress   |
| `dds_replication_received_position`           | Replica receive progress        |
| `dds_replication_flushed_position`            | Replica durability progress     |
| `dds_replication_applied_position`            | Replica application progress    |
| `dds_replication_projected_position`          | Derived-state progress          |
| `dds_replication_backlog_bytes`               | Outstanding replication data    |
| `dds_replication_backlog_entries`             | Outstanding logical entries     |
| `dds_replication_generated_bytes_total`       | Source log generation           |
| `dds_replication_applied_bytes_total`         | Replica processing volume       |
| `dds_replication_snapshot_duration_seconds`   | Snapshot lifecycle duration     |
| `dds_replication_snapshot_failures_total`     | Failed snapshot operations      |
| `dds_replication_history_mismatches_total`    | Incompatible history detections |
| `dds_replication_telemetry_timestamp_seconds` | Observation freshness           |

These are proposed production instrumentation names. BankDDS v0.4 currently returns an in-memory metrics dictionary, not a Prometheus exporter.

### **13.7 Prometheus diagnostic examples**

Projection application backlog:

```promql
dds_replication_applied_position
-
dds_replication_projected_position
```

Log-generation rate:

```promql
rate(
  dds_replication_generated_bytes_total[5m]
)
```

Backlog growth rate:

```promql
deriv(
  dds_replication_backlog_bytes[15m]
)
```

Telemetry age:

```promql
time()
-
dds_replication_telemetry_timestamp_seconds
```

Detect missing telemetry:

```promql
absent_over_time(
  dds_replication_telemetry_timestamp_seconds[5m]
)
```

Production queries must match series labels correctly and distinguish missing observations from healthy zero-valued measurements.

### **13.8 Illustrative Grafana replication dashboard**

### **Payment replication group**

Synthetic data

Available voting replicas

# **3 / 3**

Source log generation

# **42 MB/s**

Remote durable lag

# **2.4 GB**

Remote apply backlog

# **18 GB**

**Replication backlog during recovery**

Receive backlogFlush backlogApply backlog

0 GB20 GB40 GB60 GB80 GB10:0010:1010:2010:3010:4010:5011:00

Network recovery occurs before application recovery. A healthy transport connection does not imply a fully recovered replica.

### **13.9 OpenTelemetry integration architecture**

\#chatgpt-mermaid-\_r_de5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_de5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_de5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_de5\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_de5\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_de5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_de5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_de5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_de5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_de5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_de5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_de5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_de5\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_de5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_de5\_ p{margin:0;}#chatgpt-mermaid-\_r_de5\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_de5\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_de5\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_de5\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_de5\_ .label text,#chatgpt-mermaid-\_r_de5\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_de5\_ .node rect,#chatgpt-mermaid-\_r_de5\_ .node circle,#chatgpt-mermaid-\_r_de5\_ .node ellipse,#chatgpt-mermaid-\_r_de5\_ .node polygon,#chatgpt-mermaid-\_r_de5\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_de5\_ .rough-node .label text,#chatgpt-mermaid-\_r_de5\_ .node .label text,#chatgpt-mermaid-\_r_de5\_ .image-shape .label,#chatgpt-mermaid-\_r_de5\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_de5\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_de5\_ .rough-node .label,#chatgpt-mermaid-\_r_de5\_ .node .label,#chatgpt-mermaid-\_r_de5\_ .image-shape .label,#chatgpt-mermaid-\_r_de5\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_de5\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_de5\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_de5\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_de5\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_de5\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_de5\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_de5\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_de5\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_de5\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_de5\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_de5\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_de5\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_de5\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_de5\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_de5\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_de5\_ .icon-shape,#chatgpt-mermaid-\_r_de5\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_de5\_ .icon-shape p,#chatgpt-mermaid-\_r_de5\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_de5\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_de5\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_de5\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_de5\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_de5\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_de5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_de5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_de5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_de5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_de5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_de5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_de5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_de5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_de5\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_de5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_de5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_de5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_de5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_de5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_de5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_de5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_de5\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_de5\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_de5\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_de5\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_de5\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_de5\_ .node rect,#chatgpt-mermaid-\_r_de5\_ .node circle,#chatgpt-mermaid-\_r_de5\_ .node ellipse,#chatgpt-mermaid-\_r_de5\_ .node polygon,#chatgpt-mermaid-\_r_de5\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_de5\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_de5\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_de5\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_de5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_de5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Replication senderOpenTelemetry CollectorReplication receiverRecovery controllerRead routerPrometheus-compatiblebackendTrace backendAzure MonitorGrafana

Useful trace attributes include replication group, operation type, authority term, snapshot identifier and outcome.

Avoid using payment identifiers or account numbers as metric labels. They create high cardinality and may expose sensitive financial information.

## **14. Enterprise banking architecture and failure engineering**

### **14.1 Case study — Distributed payment platform**

Consider a bank operating a partitioned payment platform across three availability zones and a separate DR region.

Its data architecture contains:

| Data domain           | Replication requirement                       |
| --------------------- | --------------------------------------------- |
| Account balances      | Strong authority and transactional invariants |
| Payment journal       | Durable ordered history                       |
| Idempotency registry  | Same durability boundary as payment effects   |
| Settlement outbox     | Atomic with originating financial transaction |
| Customer preferences  | Potentially weaker consistency                |
| Reporting projections | Asynchronous replication acceptable           |
| Fraud analytics       | Explicit freshness objectives                 |
| Audit evidence        | Independent retention and integrity controls  |

A single replication policy is rarely appropriate for every data domain.

### **14.2 Reference architecture**

The control plane extends the BankDBRE architecture established in Phase 03.

Replication, authority, financial correctness and external settlement reconciliation remain separate responsibilities.

### **14.3 Illustrative RPO exposure**

Suppose:

```plaintext
Payment throughput: 3,000 transactions/s
Remote durable replication lag: 8 seconds
```

Under a simplified steady-rate model:

\\[ PotentiallyExposedTransactions=3000\times8=24000 \\]

Approximately 24,000 transactions may fall within the replication exposure window.

This is not an actual data-loss count.

The precise result requires comparison of independently acknowledged payment identities with the recovered durable history.

### **14.4 Financial recovery validation**

Define:

- \\(A\\): acknowledged payment identities.
- \\(R\\): recovered payment identities.
- \\(S\\): externally settled payment identities.

Missing acknowledged payments:

\\[ Missing=A\setminus R \\]

Uncertain recovered payments:

\\[ Uncertain=R\setminus A \\]

Externally settled but missing locally:

\\[ SettlementGap=S\setminus R \\]

Payload mismatches:

\\[ Mismatch=\\{i\in A\cap R:H(A_i)\ne H(R_i)\\} \\]

The following example is illustrative:

| Evidence                                    | Count   |
| ------------------------------------------- | ------- |
| Acknowledged payments                       | 100,000 |
| Recovered acknowledged payments             | 99,980  |
| Missing acknowledged payments               | 20      |
| Additional recovered payments               | 12      |
| Payload mismatches                          | 2       |
| Externally settled payments missing locally | 3       |

The settlement gap may overlap the missing acknowledged set. These counts must not simply be added together.

### **14.5 Financial reconciliation implementation example**

```python
def reconcile(acknowledged, recovered, settled):
    a = set(acknowledged)
    r = set(recovered)
    s = set(settled)

    return {
        "missing": a - r,
        "uncertain": r - a,
        "payload_mismatch": {
            key for key in a & r
            if acknowledged[key] != recovered[key]
        },
        "settlement_gap": s - r
    }
```

This example assumes dictionaries containing canonical payloads or suitable digests.

It does not replace ledger validation, settlement-status investigation or independently collected acknowledgment evidence.

### **14.6 Double-entry ledger validation**

A portable starting query:

```sql
SELECT
    payment_id,
    currency,
    COUNT(*) AS entry_count,
    SUM(amount_minor_units) AS net_amount
FROM ledger_entries
GROUP BY
    payment_id,
    currency
HAVING
    SUM(amount_minor_units) <> 0
    OR COUNT(*) < 2;
```

For an ordinary two-leg payment, additional checks should validate:

- Expected debit and credit accounts.
- Exact entry count where applicable.
- Currency and amount.
- Unique payment identity.
- Original operation payload.
- Reversal relationships.
- External settlement evidence.

A balanced ledger can still contain duplicated payments or missing transactions.

### **14.7 Failure scenario matrix**

| Failure                     | Expected response                                         |
| --------------------------- | --------------------------------------------------------- |
| Follower process crash      | Continue if quorum remains; recover follower              |
| Follower storage stall      | Monitor backlog; protect source retention                 |
| Leader crash                | Elect eligible successor and reconcile uncertain requests |
| Minority partition          | Prevent new authoritative minority commits                |
| Region loss                 | Invoke approved DR policy and fencing                     |
| Log retention exhausted     | Bootstrap from validated snapshot                         |
| Snapshot corruption         | Reject installation and obtain valid artifact             |
| History mismatch            | Stop automatic application and investigate                |
| Replica stale read          | Reject or route according to consistency contract         |
| Divergent financial history | Restrict unsafe writes and reconcile                      |
| Duplicate delivery          | Apply idempotency rules                                   |
| Missing telemetry           | Treat health and freshness as unknown                     |

### **14.8 Production runbook — Replication lag incident**

\#chatgpt-mermaid-\_r_deu\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_deu\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_deu\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_deu\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_deu\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_deu\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_deu\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_deu\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_deu\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_deu\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_deu\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_deu\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_deu\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_deu\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_deu\_ p{margin:0;}#chatgpt-mermaid-\_r_deu\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_deu\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_deu\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_deu\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_deu\_ .label text,#chatgpt-mermaid-\_r_deu\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_deu\_ .node rect,#chatgpt-mermaid-\_r_deu\_ .node circle,#chatgpt-mermaid-\_r_deu\_ .node ellipse,#chatgpt-mermaid-\_r_deu\_ .node polygon,#chatgpt-mermaid-\_r_deu\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_deu\_ .rough-node .label text,#chatgpt-mermaid-\_r_deu\_ .node .label text,#chatgpt-mermaid-\_r_deu\_ .image-shape .label,#chatgpt-mermaid-\_r_deu\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_deu\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_deu\_ .rough-node .label,#chatgpt-mermaid-\_r_deu\_ .node .label,#chatgpt-mermaid-\_r_deu\_ .image-shape .label,#chatgpt-mermaid-\_r_deu\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_deu\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_deu\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_deu\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_deu\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_deu\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_deu\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_deu\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_deu\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_deu\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_deu\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_deu\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_deu\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_deu\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_deu\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_deu\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_deu\_ .icon-shape,#chatgpt-mermaid-\_r_deu\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_deu\_ .icon-shape p,#chatgpt-mermaid-\_r_deu\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_deu\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_deu\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_deu\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_deu\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_deu\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_deu\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_deu\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_deu\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_deu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_deu\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_deu\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_deu\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_deu\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_deu\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_deu\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_deu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_deu\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_deu\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_deu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_deu\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_deu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_deu\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_deu\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_deu\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_deu\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_deu\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_deu\_ .node rect,#chatgpt-mermaid-\_r_deu\_ .node circle,#chatgpt-mermaid-\_r_deu\_ .node ellipse,#chatgpt-mermaid-\_r_deu\_ .node polygon,#chatgpt-mermaid-\_r_deu\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_deu\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_deu\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_deu\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_deu\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_deu\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Detect replication lagValidate telemetry freshnessIdentify receive, flush orapply bottleneckRetention capacity at risk?Throttle eligible workload orincrease safe capacityInvestigate bottleneckRestore sustainableprocessing rateValidate catch-up and historyRestore eligible read routingRecord incident evidenceYesNo

Do not automatically drop replication slots, purge required binary logs or truncate retained history merely to reduce disk consumption.

Such actions may destroy the ability to recover replicas incrementally.

### **14.9 Production runbook — Replica promotion**

| Stage | Required action                                          |
| ----- | -------------------------------------------------------- |
| 1     | Declare incident and establish authorized decision owner |
| 2     | Identify compatible and eligible recovery candidates     |
| 3     | Determine acknowledged-data exposure                     |
| 4     | Establish fencing of previous authority                  |
| 5     | Execute supported promotion procedure                    |
| 6     | Validate new authority and database integrity            |
| 7     | Restore controlled application traffic                   |
| 8     | Reconcile acknowledged and externally settled payments   |
| 9     | Rebuild or safely rejoin former primary                  |
| 10    | Restore redundancy and close incident                    |

A successful promotion is not sufficient evidence that the financial service has recovered correctly.

### **14.10 Production runbook — Snapshot installation failure**

Preserve the failed artifact and associated metadata. Determine whether the failure involves corruption, an incompatible format, stale state, history mismatch or incomplete transfer.

Do not bypass checksum or history validation to accelerate recovery.

Obtain a verified snapshot, restore into a controlled environment, replay required incremental changes and validate state before enabling the replica's intended role.

## **15. Controlled laboratories, engineering decisions and production readiness**

### **15.1 Laboratory roadmap**

| Lab | Experiment                                      | Status   |
| --- | ----------------------------------------------- | -------- |
| 01  | Committed-prefix synchronization                | Executed |
| 02  | Bounded application and backlog                 | Executed |
| 03  | Projection compaction                           | Executed |
| 04  | Validated projection snapshot recovery          | Executed |
| 05  | Partition and follower catch-up                 | Executed |
| 06  | Snapshot corruption detection                   | Executed |
| 07  | Incompatible history rejection                  | Executed |
| 08  | Stale snapshot rejection                        | Executed |
| 09  | Minimum-index read eligibility                  | Executed |
| 10  | Simulated crash and restart                     | Executed |
| 11  | Replication position gap rejection              | Executed |
| 12  | Divergent prefix rejection                      | Executed |
| 13  | PostgreSQL WAL retention investigation          | Proposed |
| 14  | SQL Server send and redo queue investigation    | Proposed |
| 15  | MySQL GTID-based replica validation             | Proposed |
| 16  | Redis replication acknowledgment experiment     | Proposed |
| 17  | Cassandra repair and tombstone lifecycle        | Proposed |
| 18  | Kafka ISR degradation                           | Proposed |
| 19  | Geographic replication benchmark                | Proposed |
| 20  | Durable snapshot crash recovery                 | Proposed |
| 21  | Multi-group financial recovery                  | Proposed |
| 22  | True Raft snapshot installation                 | Proposed |
| 23  | Membership rebalancing                          | Proposed |
| 24  | Regional failover and settlement reconciliation | Proposed |

The first twelve laboratories correspond to actual executed BankDDS tests.

The remaining laboratories require additional implementation or isolated infrastructure.

### **15.2 Proposed PostgreSQL replication laboratory**

In a disposable physical replication environment, observe replay progress on the standby:

```sql
SELECT
    pg_is_in_recovery(),
    pg_last_wal_receive_lsn(),
    pg_last_wal_replay_lsn(),
    pg_last_xact_replay_timestamp();
```

Pause replay on the test standby:

```sql
SELECT pg_wal_replay_pause();
```

Generate controlled writes on the primary.

Observe the difference between received and replayed WAL.

Resume replay:

```sql
SELECT pg_wal_replay_resume();
```

Measure catch-up duration, maximum backlog and read freshness.

Replay pause is not a safe general-purpose production troubleshooting action. It can increase WAL retention and affect workloads that depend on standby replay.

### **15.3 Proposed MySQL replication laboratory**

In an isolated conventional asynchronous replica environment:

```sql
STOP REPLICA SQL_THREAD;
```

Generate a controlled transaction workload on the source.

Observe receiver and applier progress:

```sql
SHOW REPLICA STATUS\G
```

Resume application:

```sql
START REPLICA SQL_THREAD;
```

Compare retrieved and executed GTID sets and measure recovery.

This laboratory is intended for ordinary asynchronous replication, not arbitrary Group Replication members.

### **15.4 Proposed Kafka replication laboratory**

Create a test topic in a disposable three-broker cluster:

```bash
kafka-topics.sh \
  --bootstrap-server localhost:9092 \
  --create \
  --topic bank-replication-lab \
  --partitions 3 \
  --replication-factor 3 \
  --config min.insync.replicas=2
```

Inspect partition placement and ISR:

```bash
kafka-topics.sh \
  --bootstrap-server localhost:9092 \
  --describe \
  --topic bank-replication-lab
```

Using the lab's container or process controls, simulate one broker failure and then a second broker failure.

Compare producer behavior with `acks=all`, ISR membership, recovery time and consumer visibility.

These infrastructure commands were not executed during this lesson.

### **15.5 Engineering decision matrix**

| Requirement                                    | Preferred architectural approach                         |
| ---------------------------------------------- | -------------------------------------------------------- |
| Authoritative payment balance                  | Single-writer or consensus-backed transactional storage  |
| Local zero acknowledged-data-loss objective    | Appropriate synchronous durability and safe failover     |
| Low-latency regional writes                    | Local quorum with explicitly governed remote replication |
| Region-loss survival without acknowledged loss | Suitable synchronous cross-region durability             |
| Reporting read scalability                     | Asynchronous read replicas or projections                |
| Concurrent mergeable preferences               | Multi-leader or CRDT-based design                        |
| Replica freshness contract                     | History-aware minimum-position routing                   |
| Linearizable reads                             | Supported ReadIndex or equivalent protocol               |
| Replica bootstrap                              | Consistent snapshot plus incremental replay              |
| Divergence detection                           | Canonical checksums and history verification             |
| Cold-data repair                               | Background anti-entropy                                  |
| Stale-owner protection                         | Resource-enforced fencing                                |
| Cross-partition financial transfer             | Distributed transaction coordination                     |
| Historical recovery                            | Independent validated backups                            |

### **15.6 Architecture decision records**

| ADR         | Decision                                                                           |
| ----------- | ---------------------------------------------------------------------------------- |
| ADR-DDS-017 | Use explicit replication contracts per data domain                                 |
| ADR-DDS-018 | Separate replication durability from application visibility                        |
| ADR-DDS-019 | Place replicas across documented independent failure domains                       |
| ADR-DDS-020 | Enforce compatible-history read eligibility                                        |
| ADR-DDS-021 | Validate snapshots and incremental recovery boundaries                             |
| ADR-DDS-022 | Keep financial reconciliation independent of replication success                   |
| ADR-DDS-023 | Preserve inherited Raft behavior while introducing derived replication projections |

**ADR-DDS-023 — Committed-prefix replication projection**

**Context:** The inherited Raft implementation assumes a complete, zero-based log and does not support snapshot-aware index translation.

**Decision:** Introduce a derived projection that consumes only committed entries, maintains its own absolute application position and supports validated snapshot recovery and tail compaction.

**Consequences:** The existing 37 regression tests and all inherited files remain unchanged. The new layer demonstrates replication progress and recovery semantics without claiming complete consensus-log compaction.

**Deferred alternatives:** Implement full snapshot-aware Raft indexing, durable log storage and InstallSnapshot as a coordinated future change.

### **15.7 Technical debt register**

| ID       | Outstanding capability                        | Priority |
| -------- | --------------------------------------------- | -------- |
| DDS-TD46 | Actual persistent replication log             | Critical |
| DDS-TD47 | Snapshot-aware Raft log indexing              | High     |
| DDS-TD48 | True voting-replica snapshot bootstrap        | High     |
| DDS-TD49 | Atomic durable snapshot installation          | Critical |
| DDS-TD50 | Snapshot authentication and trusted identity  | Critical |
| DDS-TD51 | Efficient incremental prefix verification     | Medium   |
| DDS-TD52 | Bounded materialized state growth             | High     |
| DDS-TD53 | Autonomous catch-up scheduling                | High     |
| DDS-TD54 | Network-based snapshot transfer               | High     |
| DDS-TD55 | Replication bandwidth and latency modeling    | Medium   |
| DDS-TD56 | Multi-group replica placement                 | High     |
| DDS-TD57 | Dynamic membership and rebalancing            | High     |
| DDS-TD58 | Linearizable read protocol                    | Critical |
| DDS-TD59 | Financial transaction state machine           | Critical |
| DDS-TD60 | Integrated external settlement reconciliation | Critical |
| DDS-TD61 | Production telemetry exporter                 | Medium   |

The inherited technical debt from Lessons 45–47 remains applicable.

### **15.8 Production readiness checklist**

### **Replication production readiness**

0/18

Document the consistency and durability contract for every data domain

Identify correlated failure domains and shared dependencies

Validate quorum survivability for each required failure scenario

Distinguish receive, durable flush, commit and apply boundaries

Enforce safe promotion and resource-level fencing

Establish log-retention and snapshot lifecycle policies

Validate snapshot integrity and authenticated provenance

Implement bounded replication queues and backpressure

Monitor replication progress and telemetry freshness

Enforce history-aware read routing

Test prolonged outages and replica bootstrap

Validate membership changes and rebalancing

Maintain independent immutable backups

Verify payment idempotency and financial invariants

Reconcile acknowledged payments and external settlements

Measure actual RPO and RTO through controlled recovery exercises

Maintain approved recovery and rollback runbooks

Complete production capacity and security validation

Copy checklist

## **16. References, summary and next milestone**

### **16.1 Foundational research**

| Paper                                                                     | Principal contribution                              |
| ------------------------------------------------------------------------- | --------------------------------------------------- |
| Dynamo: Amazon's Highly Available Key-value Store                         | Leaderless replication, versioning and repair       |
| Chain Replication for Supporting High Throughput and Availability         | Ordered chain-based replication                     |
| Sharing Memory Robustly in Message-Passing Systems                        | ABD atomic-register construction                    |
| In Search of an Understandable Consensus Algorithm                        | Raft replicated logs                                |
| Viewstamped Replication Revisited                                         | Primary-backup state-machine replication            |
| Spanner: Google's Globally-Distributed Database                           | Geographic replication and distributed transactions |
| The Google File System                                                    | Distributed storage and replica management          |
| Bigtable: A Distributed Storage System for Structured Data                | Large-scale partitioned storage                     |
| COPS: Scalable Causal Consistency for Wide-Area Storage                   | Geographic causal consistency                       |
| A Comprehensive Study of Convergent and Commutative Replicated Data Types | CRDT foundations                                    |

Selected research links:

- [Amazon Dynamo paper](https://www.allthingsdistributed.com/files/amazon-dynamo-sosp2007.pdf?utm_source=chatgpt.com)
- [Chain Replication — USENIX](https://www.usenix.org/legacy/events/osdi04/tech/full_papers/renesse/renesse.pdf?utm_source=chatgpt.com)
- [Raft research paper](https://raft.github.io/raft.pdf?utm_source=chatgpt.com)
- [Spanner research paper](https://research.google/pubs/spanner-googles-globally-distributed-database/?utm_source=chatgpt.com)

### **16.2 Official technical references**

| Technology      | Documentation                                                                                                                                                                      |
| --------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| SQL Server      | [Always On Availability Groups](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/always-on-availability-groups-sql-server?utm_source=chatgpt.com) |
| PostgreSQL      | [High availability and replication](https://www.postgresql.org/docs/current/high-availability.html?utm_source=chatgpt.com)                                                         |
| PostgreSQL      | [Logical replication](https://www.postgresql.org/docs/current/logical-replication.html?utm_source=chatgpt.com)                                                                     |
| MySQL           | [Replication](https://dev.mysql.com/doc/refman/8.4/en/replication.html?utm_source=chatgpt.com)                                                                                     |
| MySQL           | [Group Replication](https://dev.mysql.com/doc/refman/8.4/en/group-replication.html?utm_source=chatgpt.com)                                                                         |
| Cassandra       | [Architecture documentation](https://cassandra.apache.org/doc/latest/cassandra/architecture/?utm_source=chatgpt.com)                                                               |
| Redis           | [Replication](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/?utm_source=chatgpt.com)                                                                   |
| etcd            | [Official documentation](https://etcd.io/docs/?utm_source=chatgpt.com)                                                                                                             |
| CockroachDB     | [Replication layer](https://www.cockroachlabs.com/docs/stable/architecture/replication-layer?utm_source=chatgpt.com)                                                               |
| TiKV            | [Official documentation](https://tikv.org/docs/?utm_source=chatgpt.com)                                                                                                            |
| Kafka           | [Official documentation](https://kafka.apache.org/documentation/?utm_source=chatgpt.com)                                                                                           |
| Azure Cosmos DB | [Consistency levels](https://learn.microsoft.com/en-us/azure/cosmos-db/consistency-levels?utm_source=chatgpt.com)                                                                  |
| Azure SQL       | [Active geo-replication](https://learn.microsoft.com/en-us/azure/azure-sql/database/active-geo-replication-overview?utm_source=chatgpt.com)                                        |
| OpenTelemetry   | [Official documentation](https://opentelemetry.io/docs/?utm_source=chatgpt.com)                                                                                                    |
| Prometheus      | [Official documentation](https://prometheus.io/docs/?utm_source=chatgpt.com)                                                                                                       |

These are established documentation entry points. Their current contents and release-specific behavior were not live-verified during this lesson.

### **16.3 Implementation verification and limitations**

The actual BankDDS v0.3 archive was successfully accessed and used as the baseline.

The following work was performed:

| Verification                     | Result                              |
| -------------------------------- | ----------------------------------- |
| Previous archive extraction      | Successful                          |
| Inherited Raft source inspection | Completed                           |
| Inherited file preservation      | All 12 files verified byte-for-byte |
| New replication module           | Implemented                         |
| New regression tests             | 12 passed                           |
| Complete regression suite        | 49 passed                           |
| ZIP integrity verification       | Passed                              |

The principal implementation decision made without explicit guidance was to introduce a committed-state projection rather than modify the inherited Raft protocol to support full log compaction.

This preserves the working consensus implementation but leaves important requirements incomplete:

- No actual disk durability or persistent snapshot files.
- No true Raft InstallSnapshot RPC.
- No snapshot bootstrap of a voting peer.
- No compaction of the underlying consensus log.
- No authenticated history identity.
- No autonomous recovery or real network transport.
- No production financial ledger implementation.
- No exhaustive protocol verification.

Snapshot recovery requires the target Raft peer to have already applied the corresponding history. The snapshot therefore accelerates or reconstructs the derived projection, not the underlying voting replica.

All native database experiments, C# compilation, distributed benchmarks, cloud deployments and upstream source-code execution remain unperformed.

### **16.4 Key engineering principles**

The essential architectural distinctions from this lesson are:

**Replication is not consensus.** Maintaining copies does not automatically establish authoritative agreement.

**Durability is not visibility.** A replica can persist a transaction without being ready to serve it.

**Quorum intersection is not a complete consistency protocol.** Version ordering, authority and recovery rules still matter.

**Replica count is not failure-domain resilience.** Placement and correlated failures determine survivability.

**Snapshots require exact history boundaries.** Snapshot installation and subsequent replay must preserve completeness and ordering.

**Replica freshness must be an explicit contract.** A healthy endpoint may still return an unacceptable stale result.

**Replication success is not financial correctness.** Idempotency, ledger invariants, acknowledged-payment preservation and settlement reconciliation must be independently validated.

### **16.5 Master curriculum progress**

# **46.15%**

48 covered · 56 remaining

Phase 01 — Database Performance Engineering

20/20

Phase 02 — Advanced Database Internals Engineering

12/12

Phase 03 — Database Reliability Engineering

12/12

Phase 04 — Distributed Data Systems & Architecture

4/14

Phase 05 — Application & System Performance Engineering

0/16

Phase 06 — Cloud Data Platform Engineering

0/10

Phase 07 — Financial & Banking Data Engineering

0/12

Phase 08 — Advanced Performance Engineering Masterclass

0/8

Curriculum coverage, not independently assessed mastery.

### **16.6 Phase 04 roadmap**

| Lesson | Topic                                | BankDDS | Status   |
| ------ | ------------------------------------ | ------- | -------- |
| 45     | Distributed Systems Fundamentals     | v0.1    | Complete |
| 46     | Distributed Consistency Models       | v0.2    | Complete |
| 47     | Consensus Algorithms                 | v0.3    | Complete |
| 48     | Distributed Replication Architecture | v0.4    | Complete |
| 49     | Distributed Transactions             | v0.5    | Next     |
| 50     | Advanced Partitioning & Sharding     | v0.6    | Pending  |
| 51     | Distributed Query Optimizer          | v0.7    | Pending  |
| 52     | Distributed Storage Engine Internals | v0.8    | Pending  |
| 53     | Distributed Indexing Architecture    | v0.9    | Pending  |
| 54     | Event Sourcing & CQRS                | v0.10   | Pending  |
| 55     | Change Data Capture Engineering      | v0.11   | Pending  |
| 56     | Distributed Caching Architecture     | v0.12   | Pending  |
| 57     | Distributed Messaging Architecture   | v0.13   | Pending  |
| 58     | Distributed Data Platform Capstone   | v1.0    | Pending  |

### **16.7 BankDDS implementation evolution**

015304560v0.2v0.3v0.4

| Version | Core capability                                                  |
| ------- | ---------------------------------------------------------------- |
| v0.1    | Deterministic distributed network simulation                     |
| v0.2    | Consistency models and history checking                          |
| v0.3    | Educational Raft consensus                                       |
| v0.4    | Committed-state replication, projections and snapshot validation |
| v0.5    | Distributed transaction coordination — planned                   |

## **Next lesson — Lesson 49: Distributed Transactions**

Lesson 47 established agreement within a replication group.

Lesson 48 established how replicated state is maintained, recovered and exposed to readers.

Lesson 49 addresses the next fundamental problem:

**How can a financial transaction atomically modify data belonging to multiple independently replicated systems?**

For example, transferring SGD 500 between accounts located in different shards requires more than two individually correct Raft groups.

\#chatgpt-mermaid-\_r_djm\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_djm\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_djm\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_djm\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_djm\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_djm\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_djm\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_djm\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_djm\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_djm\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_djm\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_djm\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_djm\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_djm\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_djm\_ p{margin:0;}#chatgpt-mermaid-\_r_djm\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_djm\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_djm\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_djm\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_djm\_ .label text,#chatgpt-mermaid-\_r_djm\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_djm\_ .node rect,#chatgpt-mermaid-\_r_djm\_ .node circle,#chatgpt-mermaid-\_r_djm\_ .node ellipse,#chatgpt-mermaid-\_r_djm\_ .node polygon,#chatgpt-mermaid-\_r_djm\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_djm\_ .rough-node .label text,#chatgpt-mermaid-\_r_djm\_ .node .label text,#chatgpt-mermaid-\_r_djm\_ .image-shape .label,#chatgpt-mermaid-\_r_djm\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_djm\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_djm\_ .rough-node .label,#chatgpt-mermaid-\_r_djm\_ .node .label,#chatgpt-mermaid-\_r_djm\_ .image-shape .label,#chatgpt-mermaid-\_r_djm\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_djm\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_djm\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_djm\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_djm\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_djm\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_djm\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_djm\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_djm\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_djm\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_djm\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_djm\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_djm\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_djm\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_djm\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_djm\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_djm\_ .icon-shape,#chatgpt-mermaid-\_r_djm\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_djm\_ .icon-shape p,#chatgpt-mermaid-\_r_djm\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_djm\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_djm\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_djm\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_djm\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_djm\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_djm\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_djm\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_djm\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_djm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_djm\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_djm\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_djm\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_djm\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_djm\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_djm\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_djm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_djm\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_djm\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_djm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_djm\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_djm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_djm\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_djm\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_djm\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_djm\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_djm\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_djm\_ .node rect,#chatgpt-mermaid-\_r_djm\_ .node circle,#chatgpt-mermaid-\_r_djm\_ .node ellipse,#chatgpt-mermaid-\_r_djm\_ .node polygon,#chatgpt-mermaid-\_r_djm\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_djm\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_djm\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_djm\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_djm\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_djm\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transfer SGD 500Distributed transactioncoordinatorShard A: Debit accountShard B: Credit accountReplication group AReplication group BAtomic transaction outcome

The next lesson will investigate atomic commitment, distributed isolation, transaction recovery and the relationship between consensus and transaction coordination.

Start Lesson 49 — Distributed Transactions.

Continue Phase 04 — Distributed Data Systems & Architecture with distributed transaction fundamentals, local versus distributed ACID transactions, atomic commitment, distributed concurrency control, distributed isolation, global serializability, strict serializability, external consistency, distributed snapshot isolation, write skew, distributed deadlocks, transaction coordinators, resource managers, transaction participants, transaction identifiers, transaction state machines, two-phase commit, prepare and commit phases, durable prepare records, transaction decision logs, presumed abort, presumed commit, read-only participants, one-phase commit optimization, coordinator failures, participant failures, uncertain transactions, blocking behavior, heuristic outcomes, recovery protocols, three-phase commit and its assumptions, Paxos Commit, consensus-backed transaction coordinators, replicated transaction participants, per-shard Raft groups, distributed transaction timestamps, timestamp ordering, hybrid logical clocks, TrueTime, commit wait, distributed MVCC, optimistic and pessimistic concurrency control, distributed two-phase locking, transaction intents, lock resolution, transaction retries, transaction timeout semantics, distributed deadlock detection, transaction fencing, idempotent commit and abort, transaction recovery, XA, MSDTC, System.Transactions, TransactionScope, PostgreSQL prepared transactions, MySQL XA transactions, SQL Server distributed transactions, CockroachDB distributed transactions, TiKV and Percolator transaction architecture, Google Spanner, deterministic transaction processing, Calvin, Saga orchestration and choreography, compensating transactions, transactional outbox and inbox, TCC, escrow techniques, invariant preservation, exactly-once processing boundaries, unknown commit outcomes, cross-shard financial transfers, double-entry ledger correctness, acknowledged payment preservation, settlement reconciliation, financial transaction audit and recovery.

Distinguish consensus from atomic commitment, distributed transactions from asynchronous business workflows, compensation from rollback, and transaction atomicity from end-to-end exactly-once financial effects. Build upon Lessons 16, 28, 29, 30, 37 and 45–48 without unnecessary repetition.

Implement BankDDS v0.4 to v0.5 using the actual previous package. Inspect inherited modules and preserve working functionality. Implement an educational distributed transaction coordinator with explicitly defined transaction states, independent participants, prepare validation, staged writes, authoritative commit or abort decisions, idempotent recovery, coordinator and participant failure scenarios, operation identity, unknown-outcome handling, cross-participant balance transfers and financial invariant validation. Integrate the inherited Raft, replication or deterministic network modules where appropriate. Implement durable decision storage or clearly documented durability modeling where feasible. Do not claim production distributed ACID guarantees unless actually established. Add executable tests and execute the complete inherited and new regression suite.

Include mathematical foundations, internal architecture diagrams, transaction-state diagrams, message-sequence diagrams, SQL Server, PostgreSQL and MySQL examples, Python and C# implementations, source-code investigation, performance analysis, observability, enterprise banking case studies, controlled failure laboratories, recovery runbooks, engineering decision matrices, technical debt and architecture decision records.

Follow our established 16-section learning standard. Distinguish actual measurements from illustrative examples. No knowledge assessment. Maximum 5,000 lines.

Start Lesson 49&#x20;

**Lesson 48 deliverables**

**BankDDS v0.4 — Complete package**

Inherited modules, new replication implementation, tests and documentation

**Replication implementation**

Committed-prefix synchronization and snapshot recovery

**Complete regression evidence**

49 tests passed — actual execution

**Lesson 48 completed. BankDDS v0.4 is ready as the educational baseline for Lesson 49 — Distributed Transactions.**
