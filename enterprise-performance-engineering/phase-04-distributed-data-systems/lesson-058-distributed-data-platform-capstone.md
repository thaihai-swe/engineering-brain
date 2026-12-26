# **Lesson 58 — Distributed Data Platform Capstone**

**Phase 04 — Distributed Data Systems & Architecture**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Learning dimension   | Scope                                                                  |
| -------------------- | ---------------------------------------------------------------------- |
| Lesson               | 58 of 104                                                              |
| Phase milestone      | 14 of 14                                                               |
| Previous lesson      | Distributed Messaging Architecture                                     |
| Capstone project     | BankDDS v0.13 → v1.0                                                   |
| Prerequisite lessons | 45–57                                                                  |
| Engineering focus    | System integration, financial correctness, recovery and reconciliation |
| Programming          | Python, C#, SQL                                                        |
| Learning standard    | 16 sections                                                            |
| Knowledge assessment | None                                                                   |

The objective of this capstone is to move beyond understanding individual distributed-system components and understand how to assemble them into a coherent data platform.

The most important architectural principle is:

**A distributed data platform must have an unambiguous source of truth, explicit consistency boundaries and a recoverable path from authoritative transactions to derived state.**

Combining a consensus algorithm, transaction coordinator, storage engine, message broker and cache does not automatically produce a correct distributed database.

Each component has its own guarantees. The platform must preserve correctness across the boundaries between those guarantees.

## **1. Distributed data platform fundamentals**

### **1.1 From individual mechanisms to a complete system**

During Phase 04, we developed thirteen generations of BankDDS.

| Lesson | Component               | Engineering responsibility             |
| ------ | ----------------------- | -------------------------------------- |
| 45     | Distributed simulator   | Communication and failure modeling     |
| 46     | Consistency models      | Visibility and causal relationships    |
| 47     | Raft                    | Consensus and leader election          |
| 48     | Replication             | Committed-state propagation            |
| 49     | Transaction coordinator | Distributed transaction decisions      |
| 50     | Partitioning            | Data placement and ownership           |
| 51     | Query optimizer         | Distributed relational execution       |
| 52     | Storage engine          | Persistent records and recovery        |
| 53     | Indexing                | Efficient secondary access             |
| 54     | Event sourcing and CQRS | Historical state and projections       |
| 55     | CDC                     | Committed change propagation           |
| 56     | Caching                 | Efficient version-aware reads          |
| 57     | Messaging               | Durable delivery and consumer progress |
| 58     | Platform integration    | End-to-end correctness                 |

The capstone connects these concepts while retaining their individual correctness boundaries.

### **1.2 Target architecture**

\#chatgpt-mermaid-\_r_ckf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ckf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ckf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ckf\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ckf\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ckf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ckf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ckf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ckf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ckf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ckf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ckf\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ckf\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ckf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ckf\_ p{margin:0;}#chatgpt-mermaid-\_r_ckf\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ckf\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ckf\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ckf\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ckf\_ .label text,#chatgpt-mermaid-\_r_ckf\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ckf\_ .node rect,#chatgpt-mermaid-\_r_ckf\_ .node circle,#chatgpt-mermaid-\_r_ckf\_ .node ellipse,#chatgpt-mermaid-\_r_ckf\_ .node polygon,#chatgpt-mermaid-\_r_ckf\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ckf\_ .rough-node .label text,#chatgpt-mermaid-\_r_ckf\_ .node .label text,#chatgpt-mermaid-\_r_ckf\_ .image-shape .label,#chatgpt-mermaid-\_r_ckf\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ckf\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ckf\_ .rough-node .label,#chatgpt-mermaid-\_r_ckf\_ .node .label,#chatgpt-mermaid-\_r_ckf\_ .image-shape .label,#chatgpt-mermaid-\_r_ckf\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ckf\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ckf\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ckf\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ckf\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ckf\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ckf\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ckf\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ckf\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ckf\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_ckf\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ckf\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ckf\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ckf\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ckf\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ckf\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ckf\_ .icon-shape,#chatgpt-mermaid-\_r_ckf\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ckf\_ .icon-shape p,#chatgpt-mermaid-\_r_ckf\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_ckf\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ckf\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ckf\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ckf\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ckf\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ckf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ckf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ckf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ckf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ckf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ckf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ckf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ckf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ckf\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ckf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ckf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ckf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ckf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ckf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ckf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ckf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ckf\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ckf\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ckf\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ckf\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ckf\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ckf\_ .node rect,#chatgpt-mermaid-\_r_ckf\_ .node circle,#chatgpt-mermaid-\_r_ckf\_ .node ellipse,#chatgpt-mermaid-\_r_ckf\_ .node polygon,#chatgpt-mermaid-\_r_ckf\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ckf\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ckf\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ckf\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ckf\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ckf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking APICommand validationAuthoritative financialtransactionLedger and account stateCommitted change journalCDC publicationPersistent messagingDerived projectionsSecondary indexesDistributed query engineVersion-aware cacheRecovery coordinatorIndependent reconciliationDistributed control planeProduction architecture

The solid paths describe the intended integration architecture. The distributed control plane requires additional implementation before it can provide production-grade guarantees.

### **1.3 Authoritative versus derived state**

| Data                        | Classification                              | Recovery strategy                    |
| --------------------------- | ------------------------------------------- | ------------------------------------ |
| Financial postings          | Authoritative                               | Durable recovery and backup          |
| Accepted command identities | Authoritative                               | Preserve durable receipts            |
| Account balances            | Authoritative or transactionally maintained | Reconcile against postings           |
| CDC journal                 | Committed change evidence                   | Replay from durable history          |
| Broker messages             | Transport history                           | Republish from source where possible |
| Read projections            | Derived                                     | Rebuild                              |
| Secondary indexes           | Derived                                     | Reconstruct and validate             |
| Cache entries               | Derived and disposable                      | Invalidate and repopulate            |
| Analytical aggregates       | Derived                                     | Recompute from consistent input      |

A cache must never become the sole evidence that a financial transaction occurred.

Similarly, a broker acknowledgement must never be substituted for an authoritative financial commit.

### **1.4 Control plane versus data plane**

The control plane manages ownership, configuration, membership, placement, failover and recovery decisions.

The data plane performs financial transactions, record access, message delivery and query execution.

| Control plane          | Data plane              |
| ---------------------- | ----------------------- |
| Partition placement    | Record reads and writes |
| Leader election        | Transaction execution   |
| Ownership epochs       | Message processing      |
| Schema management      | Query execution         |
| Recovery orchestration | CDC application         |
| Configuration changes  | Cache lookups           |

A control-plane decision is effective only when the affected data-plane resources enforce it.

For example, electing a new leader does not prevent an obsolete leader from writing to an external database unless that database enforces an appropriate fencing mechanism.

### **1.5 Capstone financial invariants**

The platform should enforce the following invariants within its authoritative transaction boundary:

\\[ Balance_a \geq 0 \\]

For accounts where overdrafts are not permitted.

\\[ \sum Debit_t=\sum Credit_t \\]

For each balanced financial posting in a single currency.

\\[ Effects(OperationId)\leq 1 \\]

For each accepted idempotent business operation.

\\[ Balance_a=OpeningBalance_a+\sum PostingDelta_a \\]

For each account over the relevant ledger history.

The platform must also distinguish an identical command retry from a conflicting reuse of an existing operation identity.

## **2. Mathematical foundations of an integrated data platform**

### **2.1 End-to-end consistency boundaries**

Define four durable progress positions:

- \\(H\\): authoritative source journal head.
- \\(P\\): broker publication position.
- \\(T\\): target application position.
- \\(A\\): acknowledged consumer position.

Under normal operation of our dedicated, ordered CDC pipeline:

\\[ 0\leq A\leq T\leq P\leq H \\]

The target may be ahead of the acknowledgement position when a consumer commits its effect but fails before acknowledging the broker.

### **Distributed platform progress watermarks**

Authoritative journal

**100**

Broker publication

**95**

Target application

**90**

Consumer acknowledgement

**89**

Illustrative normalized transaction positions. Real broker offsets must be translated into their corresponding source positions.

The example contains:

| Backlog                    | Calculation | Transactions |
| -------------------------- | ----------- | ------------ |
| Unpublished                | H − P       | 5            |
| Published but unapplied    | P − T       | 5            |
| Applied but unacknowledged | T − A       | 1            |
| Total unacknowledged       | H − A       | 11           |

These distinctions help identify the actual failing subsystem.

### **2.2 Financial conservation**

For a transfer of amount \\(x\\) between accounts A and B:

\\[ A'=A-x \\]

\\[ B'=B+x \\]

Therefore:

\\[ A'+B'=A+B \\]

However, conservation alone is insufficient. Executing the transfer twice also preserves the total balance.

Correctness requires both conservation and operation-level uniqueness.

### **2.3 Signed accounting model**

BankDDS v1.0 introduces a signed clearing counterpart called `@cash`.

For a deposit of SGD 1,000:

| Account              | Signed change  |
| -------------------- | -------------- |
| Customer account A   | +100,000 cents |
| Clearing counterpart | −100,000 cents |
| Net change           | 0              |

For a withdrawal, the signs are reversed.

For an internal transfer, one customer account decreases while another increases.

This is a simplified balanced-posting model. It is not a complete general ledger with accounting classifications, settlement accounts and regulatory reporting.

### **2.4 Capacity model**

Consider an illustrative banking workload:

| Parameter                               | Assumption  |
| --------------------------------------- | ----------- |
| Average transaction rate                | 10,000 TPS  |
| Peak transaction rate                   | 40,000 TPS  |
| Average posting records per transaction | 2           |
| Serialized CDC transaction              | 1,024 bytes |
| Broker replication factor               | 3           |
| Retention                               | 7 days      |
| Compression ratio                       | 0.5         |

Daily transaction volume:

\\[ 10,000\times86,400=864,000,000 \\]

Daily posting volume:

\\[ 864,000,000\times2=1.728\ billion \\]

Daily logical CDC volume:

\\[ 864,000,000\times1024=884.736\ GB \\]

Estimated seven-day replicated broker payload storage:

\\[ 884.736\times7\times3\times0.5 =9,289.728\ GB \\]

Approximately 9.29 TB, excluding overhead and operational headroom.

### **2.5 Interactive platform capacity model**

Average transactions per second

**10,000**

CDC bytes per transaction

**1,024 B**

Retention

**7 days**

Replication factor

135

Daily transactions

# **864.0M**

Logical ingress

# **10.24 MB/s**

Daily logical volume

# **884.74 GB**

Replicated retention storage

# **9.29 TB**

Analytical sizing model assuming 50% compression, constant average throughput and decimal storage units. Not measured BankDDS performance.

### **2.6 Recovery capacity**

Assume the CDC pipeline stops for 30 minutes while the source continues processing 10,000 TPS.

\\[ Backlog=10,000\times1800=18,000,000 \\]

If recovery capacity is 25,000 TPS:

\\[ T\_{recovery}=\frac{18,000,000}{25,000-10,000} =1200s \\]

Recovery requires another 20 minutes after processing resumes.

0M5M10M15M20M010203035404550

### **2.7 Availability composition**

For four independent synchronous dependencies, each with availability 99.99%:

\\[ A\_{system}=0.9999^4\approx99.9600\\% \\]

This corresponds to approximately 3.5 hours of annual unavailability.

Real dependencies are not necessarily independent. Shared infrastructure and correlated failures can produce substantially different results.

A key design objective is to remove derived-state components from the authoritative financial write path wherever possible.

## **3. BankDDS v1.0 internal architecture**

### **3.1 Actual implementation results**

The actual BankDDS v0.13 archive was successfully accessed, extracted and tested before implementing the capstone.

## **BankDDS v1.0**

Integrated educational banking data platform

Download complete BankDDS v1.0 source package

Complete regression suite

# **207 / 207**

Actual execution time

# **4.590 s**

Inherited tests passed

# **195**

New capstone tests passed

# **12**

52 inherited files preserved byte-for-byte

Actual authoritative financial transaction implementation

CDC, messaging, cache, storage, index and query integration

57-file archive integrity verified

### **3.2 Baseline regression**

Actual execution before modification:

```plaintext
----------------------------------------------------------------------
Ran 195 tests in 3.674s

OK
```

The inherited CDC, caching, messaging, indexing, event-store and storage implementation paths were inspected. Earlier distributed-system modules were inspected at their interface level and exercised through their inherited regression tests.

### **3.3 Package structure**

```plaintext
bankdds_v1/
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
├── caching.py
├── messaging.py
│
├── platform_bank.py          NEW
├── test_platform_bank.py     NEW
├── README-v1.md              NEW
├── baseline-v1.txt           NEW
├── regression-v1.txt         NEW
│
└── All remaining inherited files
```

### **3.4 Actual runtime architecture**

\#chatgpt-mermaid-\_r_cpi\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cpi\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cpi\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cpi\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cpi\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cpi\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cpi\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cpi\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cpi\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cpi\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cpi\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cpi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cpi\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cpi\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cpi\_ p{margin:0;}#chatgpt-mermaid-\_r_cpi\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cpi\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cpi\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cpi\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_cpi\_ .label text,#chatgpt-mermaid-\_r_cpi\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cpi\_ .node rect,#chatgpt-mermaid-\_r_cpi\_ .node circle,#chatgpt-mermaid-\_r_cpi\_ .node ellipse,#chatgpt-mermaid-\_r_cpi\_ .node polygon,#chatgpt-mermaid-\_r_cpi\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_cpi\_ .rough-node .label text,#chatgpt-mermaid-\_r_cpi\_ .node .label text,#chatgpt-mermaid-\_r_cpi\_ .image-shape .label,#chatgpt-mermaid-\_r_cpi\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_cpi\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_cpi\_ .rough-node .label,#chatgpt-mermaid-\_r_cpi\_ .node .label,#chatgpt-mermaid-\_r_cpi\_ .image-shape .label,#chatgpt-mermaid-\_r_cpi\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_cpi\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_cpi\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cpi\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cpi\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_cpi\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_cpi\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cpi\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cpi\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cpi\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_cpi\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_cpi\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cpi\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cpi\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_cpi\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cpi\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_cpi\_ .icon-shape,#chatgpt-mermaid-\_r_cpi\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cpi\_ .icon-shape p,#chatgpt-mermaid-\_r_cpi\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_cpi\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_cpi\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cpi\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_cpi\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_cpi\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cpi\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cpi\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cpi\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cpi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cpi\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cpi\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cpi\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cpi\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cpi\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cpi\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cpi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cpi\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cpi\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cpi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cpi\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cpi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cpi\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cpi\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cpi\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_cpi\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_cpi\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_cpi\_ .node rect,#chatgpt-mermaid-\_r_cpi\_ .node circle,#chatgpt-mermaid-\_r_cpi\_ .node ellipse,#chatgpt-mermaid-\_r_cpi\_ .node polygon,#chatgpt-mermaid-\_r_cpi\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_cpi\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_cpi\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_cpi\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_cpi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cpi\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}AuthorityAuthoritative SQLitedatabaseAccount balancesCommand receiptsSigned financial postingsCDC journalBank platform facadeInherited BrokerInherited Cache consumerInherited CDC TargetPartitionStorageLSM stores A B CSecondary IndexDistributed Query EngineVolatile cache nodesAudit

### **3.5 Physical persistence layout**

A BankDDS instance creates a directory similar to:

```plaintext
bank-data/
├── authority.db
├── broker.db
├── target.db
├── storage/
│   ├── placement
│   └── Per-shard LSM directories
└── index/
    ├── identity
    └── Per-shard index LSM directories
```

| Component      | Persistence          | Authority                      |
| -------------- | -------------------- | ------------------------------ |
| `authority.db` | SQLite               | Financial source of truth      |
| `broker.db`    | SQLite               | Messaging progress and records |
| `target.db`    | SQLite               | Derived CDC state              |
| `storage/`     | Persistent LSM files | Derived                        |
| `index/`       | Persistent LSM files | Derived                        |
| Cache          | Process memory       | Disposable                     |

### **3.6 Integration capability matrix**

| Inherited subsystem      | v1.0 integration                           |
| ------------------------ | ------------------------------------------ |
| Simulator                | Preserved independent model                |
| Consistency register     | Preserved independent model                |
| Raft                     | Preserved independent model                |
| Replication              | Preserved independent model                |
| Two-phase commit         | Preserved independent model                |
| Partition map            | Direct integration                         |
| Distributed query engine | Direct integration                         |
| LSM storage              | Direct integration                         |
| Secondary indexing       | Direct integration                         |
| Event store              | Preserved independent implementation       |
| CQRS                     | Integrated through CDC-derived read models |
| CDC                      | Direct integration                         |
| Cache                    | Direct integration                         |
| Messaging                | Direct integration                         |

**Architectural decision:** I selected the inherited CDC Source database as the single authoritative financial transaction boundary.

I did not use the inherited event store or two-phase commit coordinator as a second financial authority. Doing so without a correct coordination protocol would introduce dual-write and partial-visibility risks.

## **4. Authoritative financial transaction engineering**

### **4.1 Financial database schema**

The inherited CDC Source already provides:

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

BankDDS v1.0 adds three tables to the same authoritative database.

```sql
CREATE TABLE bank_config
(
    currency TEXT,
    history TEXT
);
```

```sql
CREATE TABLE postings
(
    op TEXT,
    account TEXT,
    delta INTEGER NOT NULL,
    PRIMARY KEY(op, account)
);
```

```sql
CREATE TABLE commands
(
    op TEXT PRIMARY KEY,
    request TEXT NOT NULL,
    pos INTEGER NOT NULL
);
```

These tables participate in the same local SQLite transaction.

### **4.2 Why use a single authoritative transaction?**

Consider the unsafe alternative:

CDC databaseLedger databaseApplicationCDC databaseLedger databaseApplication#chatgpt-mermaid-\_r_cqm\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cqm\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cqm\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cqm\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cqm\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cqm\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cqm\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cqm\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cqm\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cqm\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cqm\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cqm\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cqm\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cqm\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cqm\_ p{margin:0;}#chatgpt-mermaid-\_r_cqm\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_cqm\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cqm\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cqm\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cqm\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cqm\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_cqm\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cqm\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cqm\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cqm\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cqm\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cqm\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cqm\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cqm\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_cqm\_ .labelText,#chatgpt-mermaid-\_r_cqm\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cqm\_ .loopText,#chatgpt-mermaid-\_r_cqm\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cqm\_ .sectionTitle,#chatgpt-mermaid-\_r_cqm\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cqm\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_cqm\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cqm\_ .noteText,#chatgpt-mermaid-\_r_cqm\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_cqm\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cqm\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cqm\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cqm\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_cqm\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_cqm\_ .actor-man circle,#chatgpt-mermaid-\_r_cqm\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_cqm\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cqm\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cqm\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cqm\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cqm\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cqm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cqm\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cqm\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cqm\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cqm\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cqm\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cqm\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cqm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cqm\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cqm\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cqm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cqm\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cqm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cqm\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Process failsCommit transferSuccessCDC change never written

The ledger contains the transfer, but the downstream platform may never discover it.

BankDDS v1.0 instead commits balances, postings, command receipts and the CDC journal together.

\#chatgpt-mermaid-\_r_cqn\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cqn\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cqn\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cqn\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cqn\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cqn\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cqn\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cqn\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cqn\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cqn\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cqn\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cqn\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cqn\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cqn\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cqn\_ p{margin:0;}#chatgpt-mermaid-\_r_cqn\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cqn\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cqn\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cqn\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_cqn\_ .label text,#chatgpt-mermaid-\_r_cqn\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cqn\_ .node rect,#chatgpt-mermaid-\_r_cqn\_ .node circle,#chatgpt-mermaid-\_r_cqn\_ .node ellipse,#chatgpt-mermaid-\_r_cqn\_ .node polygon,#chatgpt-mermaid-\_r_cqn\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_cqn\_ .rough-node .label text,#chatgpt-mermaid-\_r_cqn\_ .node .label text,#chatgpt-mermaid-\_r_cqn\_ .image-shape .label,#chatgpt-mermaid-\_r_cqn\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_cqn\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_cqn\_ .rough-node .label,#chatgpt-mermaid-\_r_cqn\_ .node .label,#chatgpt-mermaid-\_r_cqn\_ .image-shape .label,#chatgpt-mermaid-\_r_cqn\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_cqn\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_cqn\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cqn\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cqn\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_cqn\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_cqn\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cqn\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cqn\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cqn\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_cqn\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_cqn\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cqn\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cqn\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_cqn\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cqn\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_cqn\_ .icon-shape,#chatgpt-mermaid-\_r_cqn\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cqn\_ .icon-shape p,#chatgpt-mermaid-\_r_cqn\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_cqn\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_cqn\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cqn\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_cqn\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_cqn\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cqn\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cqn\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cqn\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cqn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cqn\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cqn\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cqn\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cqn\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cqn\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cqn\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cqn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cqn\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cqn\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cqn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cqn\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cqn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cqn\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cqn\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cqn\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_cqn\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_cqn\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_cqn\_ .node rect,#chatgpt-mermaid-\_r_cqn\_ .node circle,#chatgpt-mermaid-\_r_cqn\_ .node ellipse,#chatgpt-mermaid-\_r_cqn\_ .node polygon,#chatgpt-mermaid-\_r_cqn\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_cqn\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_cqn\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_cqn\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_cqn\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cqn\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}BEGIN IMMEDIATEValidate commandUpdate balancesInsert signed postingsInsert CDC journalInsert command receiptCOMMITROLLBACKFailureFailureFailureFailure

### **4.3 Supported financial operations**

| Operation    | Preconditions                                    | Effects                               |
| ------------ | ------------------------------------------------ | ------------------------------------- |
| Open account | Account does not exist                           | Create zero balance                   |
| Deposit      | Existing account, positive amount                | Customer increase, clearing decrease  |
| Withdraw     | Existing account, sufficient balance             | Customer decrease, clearing increase  |
| Transfer     | Two distinct existing accounts, sufficient funds | Source decrease, destination increase |

The implementation uses integer minor currency units and a fixed SGD configuration.

Customer balances cannot become negative. The signed clearing counterpart can be negative.

### **4.4 Actual command identity implementation**

The request is serialized canonically:

```python
req = canonical([kind, a, amount, b])
```

Inside the transaction:

```python
old = c.execute(
    """
    SELECT request, pos
    FROM commands
    WHERE op=?
    """,
    (op,)
).fetchone()

if old:
    if old[0] != req:
        raise ValueError("command conflict")

    return old[1]
```

This ensures an identical successful command returns its original journal position.

A conflicting reuse of the operation identity is rejected.

Rejected business commands are not durably recorded in this implementation. A previously rejected command can therefore be retried and potentially succeed after account state changes.

### **4.5 Actual posting calculation**

The capstone constructs signed changes:

```python
if kind == "deposit":
    deltas = {
        a: amount,
        "@cash": -amount
    }

elif kind == "withdraw":
    deltas = {
        a: -amount,
        "@cash": amount
    }

elif kind == "transfer":
    deltas = {
        a: -amount,
        b: amount
    }
```

An account opening creates a zero-valued posting.

For each affected account:

```python
before = rows.get(k)
after = (before or 0) + d

if (
    not -(2**63) <= after < 2**63
    or (k != "@cash" and after < 0)
):
    raise ValueError("balance invariant")
```

The implementation checks signed 64-bit bounds before inserting the value into SQLite.

### **4.6 Atomic financial publication intent**

The actual implementation records the balance mutation and its posting evidence:

```python
c.execute(
    "INSERT OR REPLACE INTO rows VALUES(?,?)",
    (k, after)
)

c.execute(
    "INSERT INTO postings VALUES(?,?,?)",
    (op, k, d)
)

changes.append((k, before, after))
```

It then inserts the CDC journal entry:

```python
pos = c.execute(
    """
    INSERT INTO journal(op,request,changes)
    VALUES(?,?,?)
    """,
    (op, digest(req), canonical(changes))
).lastrowid
```

Finally:

```python
c.execute(
    "INSERT INTO commands VALUES(?,?,?)",
    (op, req, pos)
)
```

All operations share the inherited transaction helper, which uses `BEGIN IMMEDIATE` and `PRAGMA synchronous=FULL`.

### **4.7 Worked financial example**

Assume account A contains SGD 1,000 and account B contains SGD 500.

Transfer SGD 300 from A to B.

Total customer balances before

**SGD 1,500**

Total customer balances after

**SGD 1,500**

The corresponding CDC transaction contains both account changes in one envelope.

```json
{
  "operation": "TRANSFER-001",
  "changes": [
    ["A", 100000, 70000],
    ["B", 50000, 80000]
  ]
}
```

This preserves transaction grouping through the inherited messaging pipeline.

## **5. Event sourcing, CDC and CQRS integration**

### **5.1 Authoritative journal versus domain event store**

BankDDS v0.10 implemented a domain event store with stream revisions, command identities, event replay and snapshots.

BankDDS v1.0 retains that implementation but uses a transactionally maintained balance table and committed change journal for the capstone.

| Property                  | Inherited event store                   | v1.0 authority                  |
| ------------------------- | --------------------------------------- | ------------------------------- |
| Historical representation | Domain events                           | Signed postings and CDC changes |
| State reconstruction      | Event folding                           | Posting and command replay      |
| Concurrency boundary      | Stream append transaction               | Single authoritative database   |
| Transfer support          | Not a general multi-stream transfer API | Atomic local transfer           |
| Read model                | Event projection                        | CDC target projection           |

The capstone is therefore a hybrid transactional and journal-based architecture, not a pure event-sourced banking system.

### **5.2 Actual CDC publication**

The inherited `Broker.pump()` method reads committed batches from the authoritative source.

```python
while (
    self.broker.pump(self.source)
    < self.source.snapshot().pos
):
    pass
```

The broker commits each publication batch together with its publication cursor.

Stable message identities use:

```plaintext
cdc:<source-history>:<transaction-position>
```

A dedicated one-partition broker is used for this capstone.

This avoids the inherited cache adapter's partition-collision problem and preserves one source history's transaction order.

The trade-off is limited publication and consumption parallelism.

### **5.3 Actual consumer integration**

Storage and indexCDC targetCache adapterPersistent brokerAuthoritative sourceStorage and indexCDC targetCache adapterPersistent brokerAuthoritative source#chatgpt-mermaid-\_r_ct0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ct0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ct0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ct0\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ct0\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ct0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ct0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ct0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ct0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ct0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ct0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ct0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ct0\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ct0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ct0\_ p{margin:0;}#chatgpt-mermaid-\_r_ct0\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_ct0\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ct0\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ct0\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ct0\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ct0\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_ct0\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ct0\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ct0\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ct0\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ct0\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ct0\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ct0\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ct0\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_ct0\_ .labelText,#chatgpt-mermaid-\_r_ct0\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ct0\_ .loopText,#chatgpt-mermaid-\_r_ct0\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ct0\_ .sectionTitle,#chatgpt-mermaid-\_r_ct0\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ct0\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_ct0\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ct0\_ .noteText,#chatgpt-mermaid-\_r_ct0\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_ct0\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_ct0\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_ct0\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_ct0\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_ct0\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_ct0\_ .actor-man circle,#chatgpt-mermaid-\_r_ct0\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_ct0\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ct0\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ct0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ct0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ct0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ct0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ct0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ct0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ct0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ct0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ct0\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ct0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ct0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ct0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ct0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ct0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ct0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ct0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ct0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Publish committed batchDeliver current offsetApply complete batchCommit rows and receiptInvalidate cacheAcknowledgeExport derived stateRepair secondary index

The actual capstone synchronization method is:

```python
def sync(self, fail_after=False):
    while (
        self.broker.pump(self.source)
        < self.source.snapshot().pos
    ):
        pass

    try:
        while consume_cache(
            self.broker,
            self.cache,
            "bank",
            self.epoch,
            fail_after
        ):
            pass

    except BaseException:
        self.reset_cache()
        raise

    self.target.export_index(self.index)

    return self.target.state()[0][1]
```

### **5.4 Atomicity boundaries**

| Boundary                                        | Atomic?                       |
| ----------------------------------------------- | ----------------------------- |
| Financial balance and postings                  | Yes, local SQLite transaction |
| Financial state and CDC journal                 | Yes                           |
| CDC publication and publication cursor          | Yes, broker-local             |
| Target changes and target receipt               | Yes, target-local             |
| Target commit and broker acknowledgement        | No                            |
| Target commit and cache invalidation            | No                            |
| Target commit and LSM export                    | No                            |
| Primary LSM mutation and secondary index update | No                            |
| All platform components together                | No                            |

This table is the core correctness contract of BankDDS v1.0.

### **5.5 Eventual convergence**

Given:

- A finite authoritative journal.
- No new writes during recovery.
- Available local storage.
- A compatible source history.
- No unrecoverable corruption.
- Successful sequential processing.

The derived components should converge to the authoritative state after successful synchronization.

\\[ State\_{target}=State\_{authority} \\]

\\[ State\_{storage}=State\_{target} \\]

\\[ Index\_{actual}=Index\_{expected} \\]

This is a conditional convergence property, not a formal distributed consistency proof.

## **6. Persistent storage, secondary indexing and query execution**

### **6.1 Actual partitioned storage integration**

The capstone creates three logical storage shards.

```python
self.mapping = PartitionMap(
    ["A", "B", "C"]
)
```

```python
self.index = Index(
    self.root / "index",
    PartitionStorage(
        self.root / "storage",
        self.mapping
    )
)
```

The inherited partition map assigns keys to logical owners. Each owner has its own persistent LSM storage directory.

\#chatgpt-mermaid-\_r_ctp\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ctp\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ctp\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ctp\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ctp\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ctp\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ctp\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ctp\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ctp\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ctp\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ctp\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ctp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ctp\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ctp\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ctp\_ p{margin:0;}#chatgpt-mermaid-\_r_ctp\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ctp\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ctp\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ctp\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ctp\_ .label text,#chatgpt-mermaid-\_r_ctp\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ctp\_ .node rect,#chatgpt-mermaid-\_r_ctp\_ .node circle,#chatgpt-mermaid-\_r_ctp\_ .node ellipse,#chatgpt-mermaid-\_r_ctp\_ .node polygon,#chatgpt-mermaid-\_r_ctp\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ctp\_ .rough-node .label text,#chatgpt-mermaid-\_r_ctp\_ .node .label text,#chatgpt-mermaid-\_r_ctp\_ .image-shape .label,#chatgpt-mermaid-\_r_ctp\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ctp\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ctp\_ .rough-node .label,#chatgpt-mermaid-\_r_ctp\_ .node .label,#chatgpt-mermaid-\_r_ctp\_ .image-shape .label,#chatgpt-mermaid-\_r_ctp\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ctp\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ctp\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ctp\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ctp\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ctp\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ctp\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ctp\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ctp\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ctp\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_ctp\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ctp\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ctp\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ctp\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ctp\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ctp\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ctp\_ .icon-shape,#chatgpt-mermaid-\_r_ctp\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ctp\_ .icon-shape p,#chatgpt-mermaid-\_r_ctp\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_ctp\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ctp\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ctp\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ctp\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ctp\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ctp\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ctp\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ctp\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ctp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ctp\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ctp\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ctp\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ctp\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ctp\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ctp\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ctp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ctp\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ctp\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ctp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ctp\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ctp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ctp\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ctp\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ctp\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ctp\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ctp\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ctp\_ .node rect,#chatgpt-mermaid-\_r_ctp\_ .node circle,#chatgpt-mermaid-\_r_ctp\_ .node ellipse,#chatgpt-mermaid-\_r_ctp\_ .node polygon,#chatgpt-mermaid-\_r_ctp\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ctp\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ctp\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ctp\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ctp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ctp\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Account keyPartitionMapShard AShard BShard CWAL and MemTableWAL and MemTableWAL and MemTableSorted persistent filesSorted persistent filesSorted persistent files

The shards are not independent network servers.

### **6.2 Primary storage versus financial authority**

The LSM engine is used as a persistent read projection.

This is an intentional separation:

| Operation                        | Storage used         |
| -------------------------------- | -------------------- |
| Validate available funds         | Authoritative SQLite |
| Commit financial transfer        | Authoritative SQLite |
| Query derived account collection | Partitioned LSM      |
| Find accounts by balance         | Secondary index      |
| Rebuild missing derived records  | CDC target export    |

A failed secondary index update cannot reverse or invalidate an already committed authoritative financial transaction.

### **6.3 Secondary index recovery**

The inherited index can compare expected entries against actual entries.

```python
difference = self.index.validate()
```

The result contains:

```python
{
    "missing": ...,
    "extra": ...
}
```

The inherited rebuild method removes extra entries and inserts missing entries.

A successful synchronization exports the target state and repairs the index.

### **6.4 Actual distributed query integration**

```python
def query(self):
    table = self.index.primary.table()

    engine = Engine(self.mapping)

    return engine.gather(
        engine.scan(
            Scan(
                table,
                ("key", "value")
            )
        )
    )
```

The inherited query engine performs a logical scatter-gather operation.

\#chatgpt-mermaid-\_r_cui\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cui\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cui\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cui\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cui\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cui\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cui\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cui\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cui\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cui\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cui\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cui\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cui\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cui\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cui\_ p{margin:0;}#chatgpt-mermaid-\_r_cui\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cui\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cui\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cui\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_cui\_ .label text,#chatgpt-mermaid-\_r_cui\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cui\_ .node rect,#chatgpt-mermaid-\_r_cui\_ .node circle,#chatgpt-mermaid-\_r_cui\_ .node ellipse,#chatgpt-mermaid-\_r_cui\_ .node polygon,#chatgpt-mermaid-\_r_cui\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_cui\_ .rough-node .label text,#chatgpt-mermaid-\_r_cui\_ .node .label text,#chatgpt-mermaid-\_r_cui\_ .image-shape .label,#chatgpt-mermaid-\_r_cui\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_cui\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_cui\_ .rough-node .label,#chatgpt-mermaid-\_r_cui\_ .node .label,#chatgpt-mermaid-\_r_cui\_ .image-shape .label,#chatgpt-mermaid-\_r_cui\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_cui\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_cui\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cui\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cui\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_cui\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_cui\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cui\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cui\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cui\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_cui\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_cui\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cui\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cui\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_cui\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cui\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_cui\_ .icon-shape,#chatgpt-mermaid-\_r_cui\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cui\_ .icon-shape p,#chatgpt-mermaid-\_r_cui\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_cui\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_cui\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cui\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_cui\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_cui\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cui\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cui\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cui\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cui\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cui\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cui\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cui\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cui\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cui\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cui\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cui\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cui\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cui\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cui\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cui\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cui\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cui\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cui\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cui\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_cui\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_cui\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_cui\_ .node rect,#chatgpt-mermaid-\_r_cui\_ .node circle,#chatgpt-mermaid-\_r_cui\_ .node ellipse,#chatgpt-mermaid-\_r_cui\_ .node polygon,#chatgpt-mermaid-\_r_cui\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_cui\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_cui\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_cui\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_cui\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cui\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Query coordinatorScan shard AScan shard BScan shard CGather resultsAccount read model

The table is materialized from the persistent storage projection before query execution. This is not a fully streaming distributed storage execution engine.

### **6.5 Query correctness boundary**

A derived query can be stale while publication, consumption or index export is incomplete.

It can also observe a partially reconstructed projection if callers violate the sequential execution assumption.

Therefore:

```plaintext
Authoritative balance read:
    Appropriate for financial decisions.

Derived query:
    Appropriate for reporting and read-model exploration
    under an explicit freshness contract.
```

### **6.6 Production read-version contract**

A stronger production API should return metadata such as:

```json
{
  "accountId": "A",
  "balanceMinor": 70000,
  "currency": "SGD",
  "sourceHistory": "H1",
  "appliedPosition": 1042,
  "requiredPosition": 1042,
  "consistency": "minimum-version-satisfied"
}
```

The capstone exposes target progress through synchronization and audit methods, but does not implement this complete public read-token API.

## **7. Cache consistency and interruption recovery**

### **7.1 The inherited failure window**

Lesson 57 identified an important cache failure boundary:

\#chatgpt-mermaid-\_r_cus\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cus\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cus\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cus\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cus\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cus\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cus\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cus\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cus\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cus\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cus\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cus\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cus\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cus\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cus\_ p{margin:0;}#chatgpt-mermaid-\_r_cus\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cus\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cus\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cus\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_cus\_ .label text,#chatgpt-mermaid-\_r_cus\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cus\_ .node rect,#chatgpt-mermaid-\_r_cus\_ .node circle,#chatgpt-mermaid-\_r_cus\_ .node ellipse,#chatgpt-mermaid-\_r_cus\_ .node polygon,#chatgpt-mermaid-\_r_cus\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_cus\_ .rough-node .label text,#chatgpt-mermaid-\_r_cus\_ .node .label text,#chatgpt-mermaid-\_r_cus\_ .image-shape .label,#chatgpt-mermaid-\_r_cus\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_cus\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_cus\_ .rough-node .label,#chatgpt-mermaid-\_r_cus\_ .node .label,#chatgpt-mermaid-\_r_cus\_ .image-shape .label,#chatgpt-mermaid-\_r_cus\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_cus\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_cus\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cus\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cus\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_cus\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_cus\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cus\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cus\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cus\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_cus\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_cus\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cus\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cus\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_cus\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cus\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_cus\_ .icon-shape,#chatgpt-mermaid-\_r_cus\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cus\_ .icon-shape p,#chatgpt-mermaid-\_r_cus\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_cus\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_cus\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cus\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_cus\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_cus\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cus\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cus\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cus\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cus\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cus\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cus\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cus\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cus\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cus\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cus\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cus\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cus\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cus\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cus\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cus\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cus\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cus\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cus\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cus\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_cus\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_cus\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_cus\_ .node rect,#chatgpt-mermaid-\_r_cus\_ .node circle,#chatgpt-mermaid-\_r_cus\_ .node ellipse,#chatgpt-mermaid-\_r_cus\_ .node polygon,#chatgpt-mermaid-\_r_cus\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_cus\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_cus\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_cus\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_cus\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cus\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Apply CDC batchCommit durable targetRefresh volatile stateInvalidate affected entriesAcknowledge messagePotential stale cacheInterruption

If the target commits and the process stops before invalidating cached entries, the durable target and volatile cache can disagree.

### **7.2 Actual capstone mitigation**

The new platform wraps the consumption loop with exception handling.

```python
except BaseException:
    self.reset_cache()
    raise
```

The cache reconstruction method creates a fresh inherited cache instance:

```python
def reset_cache(self):
    self.cache = Cache(
        self.source,
        self.target,
        ["A", "B", "C"],
        128,
        30,
        time.monotonic
    )
```

The new instance reads the durable target state and begins with empty cache entries.

This removes potentially stale entries from the facade's active cache instance.

### **7.3 Recovery sequence**

Platform facadeCDC targetCache adapterBrokerPlatform facadeCDC targetCache adapterBroker#chatgpt-mermaid-\_r_cv9\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cv9\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cv9\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cv9\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cv9\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cv9\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cv9\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cv9\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cv9\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cv9\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cv9\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cv9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cv9\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cv9\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cv9\_ p{margin:0;}#chatgpt-mermaid-\_r_cv9\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_cv9\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cv9\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cv9\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cv9\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cv9\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_cv9\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cv9\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cv9\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cv9\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cv9\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cv9\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cv9\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cv9\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_cv9\_ .labelText,#chatgpt-mermaid-\_r_cv9\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cv9\_ .loopText,#chatgpt-mermaid-\_r_cv9\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cv9\_ .sectionTitle,#chatgpt-mermaid-\_r_cv9\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cv9\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_cv9\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cv9\_ .noteText,#chatgpt-mermaid-\_r_cv9\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_cv9\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cv9\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cv9\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cv9\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_cv9\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_cv9\_ .actor-man circle,#chatgpt-mermaid-\_r_cv9\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_cv9\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cv9\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cv9\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cv9\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cv9\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cv9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cv9\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cv9\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cv9\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cv9\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cv9\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cv9\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cv9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cv9\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cv9\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cv9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cv9\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cv9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cv9\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Injected failure before ACKDeliver batchApply transactionCommittedExceptionReconstruct cacheLoad durable target stateRedeliver batchCheck durable receiptAlready appliedAcknowledge

### **7.4 Actual verification and limitations**

The lost-acknowledgement regression verifies:

1. A financial transaction commits.
2. Its CDC batch reaches the target.
3. Failure is injected before broker acknowledgement.
4. The platform reconstructs its cache.
5. A subsequent synchronization replays the message.
6. The target recognizes the existing receipt.
7. The platform converges.

The precise inherited interruption between target commit and internal cache invalidation was not separately fault-injected.

The mitigation also does not invalidate external references to an obsolete cache object or protect concurrent callers. Those remain technical debt.

### **7.5 Cache performance model**

If a workload performs 100,000 reads/s with a 95% cache hit ratio:

\\[ SourceReads=100,000(1-0.95)=5,000/s \\]

A complete cache restart temporarily reduces the hit ratio toward zero.

030K60K90K120K95% hit80% hit50% hitCold cache

Production cache recovery therefore requires source protection, bounded cache warming and stampede prevention.

## **8. Consensus, replication and distributed transaction integration boundaries**

### **8.1 Why the inherited Raft implementation is not the financial authority**

The inherited Raft module models:

- Elections and terms.
- Majority voting.
- Log replication.
- Committed-prefix application.
- Conflicting suffix repair.
- Simulated communication failures.

It does not provide actual durable consensus storage, authenticated network transport or a complete linearizable read protocol.

Integrating its leader state directly with financial database writes would not establish replicated financial durability.

### **8.2 Production consensus-backed architecture**

\#chatgpt-mermaid-\_r_cvh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cvh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cvh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cvh\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cvh\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cvh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cvh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cvh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cvh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cvh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cvh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cvh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cvh\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cvh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cvh\_ p{margin:0;}#chatgpt-mermaid-\_r_cvh\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cvh\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cvh\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cvh\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_cvh\_ .label text,#chatgpt-mermaid-\_r_cvh\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cvh\_ .node rect,#chatgpt-mermaid-\_r_cvh\_ .node circle,#chatgpt-mermaid-\_r_cvh\_ .node ellipse,#chatgpt-mermaid-\_r_cvh\_ .node polygon,#chatgpt-mermaid-\_r_cvh\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_cvh\_ .rough-node .label text,#chatgpt-mermaid-\_r_cvh\_ .node .label text,#chatgpt-mermaid-\_r_cvh\_ .image-shape .label,#chatgpt-mermaid-\_r_cvh\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_cvh\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_cvh\_ .rough-node .label,#chatgpt-mermaid-\_r_cvh\_ .node .label,#chatgpt-mermaid-\_r_cvh\_ .image-shape .label,#chatgpt-mermaid-\_r_cvh\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_cvh\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_cvh\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cvh\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cvh\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_cvh\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_cvh\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cvh\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cvh\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cvh\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_cvh\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_cvh\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cvh\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cvh\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_cvh\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cvh\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_cvh\_ .icon-shape,#chatgpt-mermaid-\_r_cvh\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cvh\_ .icon-shape p,#chatgpt-mermaid-\_r_cvh\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_cvh\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_cvh\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cvh\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_cvh\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_cvh\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cvh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cvh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cvh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cvh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cvh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cvh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cvh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cvh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cvh\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cvh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cvh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cvh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cvh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cvh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cvh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cvh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cvh\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cvh\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cvh\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_cvh\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_cvh\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_cvh\_ .node rect,#chatgpt-mermaid-\_r_cvh\_ .node circle,#chatgpt-mermaid-\_r_cvh\_ .node ellipse,#chatgpt-mermaid-\_r_cvh\_ .node polygon,#chatgpt-mermaid-\_r_cvh\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_cvh\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_cvh\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_cvh\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_cvh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cvh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Client commandShard leaderDurable replicated logFollower 1Follower 2Quorum commitmentDeterministic state machineFinancial stateClient acknowledgement

A production implementation would need to establish that:

\\[ Committed(command)\Rightarrow DurableQuorum(command) \\]

Under its documented failure model.

BankDDS v1.0 does not establish this property.

### **8.3 Quorum and failure tolerance**

For \\(N\\) voting replicas:

\\[ Q=\left\lfloor\frac{N}{2}\right\rfloor+1 \\]

\\[ F=\left\lfloor\frac{N-1}{2}\right\rfloor \\]

| Replicas | Majority | Tolerated unavailable replicas |
| -------- | -------- | ------------------------------ |
| 1        | 1        | 0                              |
| 3        | 2        | 1                              |
| 5        | 3        | 2                              |
| 7        | 4        | 3                              |

These are quorum arithmetic results, not complete availability or durability guarantees.

### **8.4 Cross-shard transaction architecture**

The inherited transaction coordinator implements an educational persistent two-phase commit protocol.

Participant BParticipant ACoordinatorParticipant BParticipant ACoordinator#chatgpt-mermaid-\_r_cvo\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cvo\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cvo\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cvo\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cvo\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cvo\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cvo\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cvo\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cvo\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cvo\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cvo\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cvo\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cvo\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cvo\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cvo\_ p{margin:0;}#chatgpt-mermaid-\_r_cvo\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_cvo\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cvo\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cvo\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cvo\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cvo\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_cvo\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cvo\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cvo\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cvo\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cvo\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cvo\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cvo\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cvo\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_cvo\_ .labelText,#chatgpt-mermaid-\_r_cvo\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cvo\_ .loopText,#chatgpt-mermaid-\_r_cvo\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cvo\_ .sectionTitle,#chatgpt-mermaid-\_r_cvo\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cvo\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_cvo\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cvo\_ .noteText,#chatgpt-mermaid-\_r_cvo\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_cvo\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cvo\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cvo\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cvo\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_cvo\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_cvo\_ .actor-man circle,#chatgpt-mermaid-\_r_cvo\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_cvo\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cvo\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cvo\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cvo\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cvo\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cvo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cvo\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cvo\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cvo\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cvo\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cvo\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cvo\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cvo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cvo\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cvo\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cvo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cvo\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cvo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cvo\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}PreparePrepareYESYESPersist COMMIT decisionCommitCommitCompletedCompleted

Its known limitations include partial physical visibility and the absence of a replicated coordinator.

For this capstone, financial transfers remain inside one authoritative database transaction.

### **8.5 Comparison of transaction boundaries**

| Architecture           | Strength                                | Limitation                              |
| ---------------------- | --------------------------------------- | --------------------------------------- |
| Local ACID transaction | Simple atomic financial mutation        | Single authority scaling boundary       |
| Two-phase commit       | Atomic decision across participants     | Blocking and visibility complexity      |
| Consensus-backed shard | Replicated shard state                  | Cross-shard coordination still required |
| Saga                   | Independent service transactions        | Compensation, not global ACID           |
| Escrow                 | Local decisions within allocated rights | Complex allocation invariants           |

A distributed transaction protocol should be introduced only when the business and scaling requirements justify its additional correctness burden.

## **9. Financial reconciliation and independent correctness evidence**

### **9.1 Reconciliation architecture**

\#chatgpt-mermaid-\_r_cvp\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cvp\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cvp\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cvp\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cvp\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cvp\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cvp\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cvp\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cvp\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cvp\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cvp\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cvp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cvp\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cvp\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cvp\_ p{margin:0;}#chatgpt-mermaid-\_r_cvp\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cvp\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cvp\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cvp\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_cvp\_ .label text,#chatgpt-mermaid-\_r_cvp\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cvp\_ .node rect,#chatgpt-mermaid-\_r_cvp\_ .node circle,#chatgpt-mermaid-\_r_cvp\_ .node ellipse,#chatgpt-mermaid-\_r_cvp\_ .node polygon,#chatgpt-mermaid-\_r_cvp\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_cvp\_ .rough-node .label text,#chatgpt-mermaid-\_r_cvp\_ .node .label text,#chatgpt-mermaid-\_r_cvp\_ .image-shape .label,#chatgpt-mermaid-\_r_cvp\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_cvp\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_cvp\_ .rough-node .label,#chatgpt-mermaid-\_r_cvp\_ .node .label,#chatgpt-mermaid-\_r_cvp\_ .image-shape .label,#chatgpt-mermaid-\_r_cvp\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_cvp\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_cvp\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cvp\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cvp\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_cvp\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_cvp\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cvp\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cvp\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cvp\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_cvp\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_cvp\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cvp\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cvp\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_cvp\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cvp\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_cvp\_ .icon-shape,#chatgpt-mermaid-\_r_cvp\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cvp\_ .icon-shape p,#chatgpt-mermaid-\_r_cvp\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_cvp\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_cvp\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cvp\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_cvp\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_cvp\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cvp\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cvp\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cvp\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cvp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cvp\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cvp\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cvp\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cvp\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cvp\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cvp\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cvp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cvp\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cvp\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cvp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cvp\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cvp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cvp\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cvp\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cvp\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_cvp\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_cvp\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_cvp\_ .node rect,#chatgpt-mermaid-\_r_cvp\_ .node circle,#chatgpt-mermaid-\_r_cvp\_ .node ellipse,#chatgpt-mermaid-\_r_cvp\_ .node polygon,#chatgpt-mermaid-\_r_cvp\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_cvp\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_cvp\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_cvp\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_cvp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cvp\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Durable command historyReconstruct expectedpostingsCompare actual postingsReconstruct expectedbalancesCompare authoritativebalancesReconstruct expected CDCjournalCompare actual journalCompare CDC targetCompare persistentprojectionValidate secondary index

The actual capstone implements these internal reconciliation comparisons.

### **9.2 Operation-level validation**

For each recorded command, the audit independently derives the expected signed posting map.

```python
wanted = {
    "open": {
        a: 0
    },
    "deposit": {
        a: n,
        "@cash": -n
    },
    "withdraw": {
        a: -n,
        "@cash": n
    },
    "transfer": {
        a: -n,
        b: n
    }
}[kind]
```

It compares this map against the persisted postings.

```python
if (
    postings.get(op) != wanted
    or sum(wanted.values()) != 0
):
    errors.append("posting:" + op)
```

This can detect a duplicate or incorrect posting even when aggregate financial conservation remains satisfied.

### **9.3 Balance reconstruction**

The audit reconstructs expected balances from the command sequence and compares them with the authoritative balance table.

```python
if expected != rows:
    errors.append("balances")
```

It also reconstructs expected before-and-after CDC images and checks journal positions and operation identities.

### **9.4 Derived-state convergence**

The actual audit returns:

```python
{
    "authority_errors": errors,
    "head": head,
    "target": cursor[1],
    "broker": broker_checkpoint,
    "converged": ...
}
```

The convergence expression compares the source and target boundary, target rows, acknowledged broker progress, query results and index validation.

An authoritative audit error and derived-state convergence are separate conditions.

The correct interpretation is:

```python
result = bank.audit()

healthy = (
    not result["authority_errors"]
    and result["converged"]
)
```

### **9.5 Actual corruption-detection regression**

The new regression suite deliberately changes an authoritative balance without creating corresponding posting evidence.

```sql
UPDATE rows
SET v = 999
WHERE k = 'A';
```

The audit detects the resulting balance discrepancy.

This demonstrates internal inconsistency detection.

It does not provide tamper-proof auditing against an attacker who can consistently rewrite all command, posting and journal evidence.

### **9.6 External financial reconciliation**

Production banking requires additional independent evidence:

| Evidence                         | Purpose                                  |
| -------------------------------- | ---------------------------------------- |
| External settlement confirmation | Verify actual external movement          |
| Clearing statement               | Compare interbank obligations            |
| General ledger                   | Validate accounting classifications      |
| Customer transaction history     | Validate customer-visible effects        |
| Immutable audit archive          | Detect unauthorized history modification |
| Regulatory reports               | Verify reporting completeness            |

The capstone does not implement external settlement or independent external financial reconciliation.

## **10. Build from scratch — actual BankDDS v1.0 facade**

### **10.1 Public interface**

The new implementation is contained in `platform_bank.py`.

| Method             | Responsibility                                   |
| ------------------ | ------------------------------------------------ |
| `Bank(root)`       | Initialize or reopen platform                    |
| `command(...)`     | Execute authoritative financial operation        |
| `balance(account)` | Read authoritative balance                       |
| `sync(...)`        | Publish, consume and export derived state        |
| `reset_cache()`    | Reconstruct volatile cache                       |
| `query()`          | Execute inherited distributed read query         |
| `audit()`          | Validate financial and derived-state consistency |

### **10.2 Platform initialization**

```python
class Bank:
    def __init__(self, root):
        self.root = Path(root)

        self.root.mkdir(
            parents=True,
            exist_ok=True
        )

        self.source = Source(
            self.root / "authority.db"
        )

        # Initialize financial tables
        # in the authoritative database.

        self.broker = Broker(
            self.root / "broker.db",
            1
        )

        self.target = Target(
            self.root / "target.db"
        )
```

The target is initialized at position zero for a new dedicated platform.

The existing target is retained when reopening.

### **10.3 Persistent configuration**

The authoritative database records the fixed SGD currency and source history.

The inherited broker persists its partition count.

The inherited storage and index components persist their placement identities.

These mechanisms reject certain incompatible configurations, but there is no complete platform-wide configuration registry or disaster-recovery manifest.

### **10.4 Ownership acquisition**

```python
self.epoch = self.broker.claim(
    "bank",
    0
)
```

Reopening the platform claims a new consumer ownership epoch.

The previous consumer can no longer acknowledge messages using its obsolete epoch.

This protects broker operations only. It does not fence every authoritative or derived-state resource.

### **10.5 End-to-end usage**

```python
from platform_bank import Bank

bank = Bank("bank-data")

bank.command(
    "OPEN-A",
    "open",
    "A"
)

bank.command(
    "OPEN-B",
    "open",
    "B"
)

bank.command(
    "DEPOSIT-A",
    "deposit",
    "A",
    100000
)

bank.command(
    "DEPOSIT-B",
    "deposit",
    "B",
    50000
)

bank.command(
    "TRANSFER-001",
    "transfer",
    "A",
    30000,
    "B"
)

assert bank.balance("A") == 70000
assert bank.balance("B") == 80000

bank.sync()

result = bank.audit()

assert not result["authority_errors"]
assert result["converged"]
```

### **10.6 Financial operation visualization**

### **Educational financial transaction simulator**

Account A

# **SGD 1,000.00**

Account B

# **SGD 500.00**

Transfer amount

**SGD 300**

New transfer A to B

Retry last command

Total customer balances

**SGD 1500.00**

Committed transfers

**0**

Ready to execute a transfer.

Reset simulatorThis browser-side illustration is separate from the actual downloadable Python implementation.

### **10.7 Implementation files**

| File                         | Download              |
| ---------------------------- | --------------------- |
| Platform facade              | platform_bank.py      |
| Capstone tests               | test_platform_bank.py |
| Documentation                | README-v1.md          |
| Baseline evidence            | baseline-v1.txt       |
| Complete regression evidence | regression-v1.txt     |

## **11. Cross-platform engineering and source-code investigation**

### **11.1 SQL Server production equivalent**

A SQL Server implementation could place these tables in one authoritative database:

```plaintext
dbo.Account
dbo.FinancialCommand
dbo.LedgerPosting
dbo.Outbox
```

A stored procedure would:

```plaintext
BEGIN TRANSACTION
    Validate command identity
    Acquire account locks in deterministic order
    Validate available funds
    Update both account balances
    Insert balanced postings
    Insert command receipt
    Insert outbox event
COMMIT
```

SQL Server CDC or an outbox relay can then propagate committed changes.

Representative account schema:

```sql
CREATE TABLE dbo.Account
(
    AccountId BIGINT NOT NULL PRIMARY KEY,
    Currency CHAR(3) NOT NULL,
    BalanceMinor BIGINT NOT NULL,
    Version ROWVERSION,

    CONSTRAINT CK_Account_Balance
        CHECK (BalanceMinor >= 0)
);
```

The clearing counterpart would require a separate accounting classification or a different balance constraint.

### **11.2 PostgreSQL production equivalent**

```sql
BEGIN;

SELECT account_id, balance_minor
FROM account
WHERE account_id IN (101, 202)
ORDER BY account_id
FOR UPDATE;

-- Validate both accounts and available funds.

UPDATE account
SET balance_minor = balance_minor - 30000
WHERE account_id = 101;

UPDATE account
SET balance_minor = balance_minor + 30000
WHERE account_id = 202;

-- Insert postings, command receipt and outbox.

COMMIT;
```

PostgreSQL logical decoding can propagate committed changes through replication slots and an appropriate CDC connector.

### **11.3 MySQL InnoDB production equivalent**

```sql
START TRANSACTION;

SELECT account_id, balance_minor
FROM account
WHERE account_id IN (101, 202)
ORDER BY account_id
FOR UPDATE;

-- Validate command identity and financial constraints.
-- Apply account changes and insert posting evidence.
-- Insert outbox record.

COMMIT;
```

MySQL row-based binary logging and GTID-based recovery can support CDC and replication workflows.

The displayed SQL fragments illustrate transaction structure; they are not complete deployable payment procedures.

### **11.4 Database platform comparison**

| Capability                | SQL Server               | PostgreSQL                | MySQL InnoDB            |
| ------------------------- | ------------------------ | ------------------------- | ----------------------- |
| Local financial atomicity | ACID transaction         | ACID transaction          | ACID transaction        |
| Primary storage           | Page-oriented            | Heap-oriented             | Clustered B-tree        |
| Recovery mechanism        | Transaction log          | WAL                       | Redo and undo           |
| Change propagation        | CDC / outbox             | Logical decoding / outbox | Binlog / outbox         |
| Concurrency control       | Locks and row versioning | MVCC and locks            | MVCC and locks          |
| Replication options       | Availability Groups      | Streaming/logical         | Async/group replication |
| Application deduplication | Unique constraints       | Unique constraints        | Unique constraints      |

### **11.5 C# platform service contract**

A production .NET application could expose explicit authoritative and derived read interfaces.

```csharp
public interface IFinancialAuthority
{
    Task<TransferResult> TransferAsync(
        TransferCommand command,
        CancellationToken cancellationToken);

    Task<AccountBalance> GetAuthoritativeBalanceAsync(
        string accountId,
        CancellationToken cancellationToken);
}

public interface IAccountReadModel
{
    Task<VersionedBalance> GetAsync(
        string accountId,
        long minimumVersion,
        CancellationToken cancellationToken);
}
```

This separation prevents callers from accidentally treating an eventually consistent cache as the authoritative available-funds source.

### **11.6 Representative Azure architecture**

\#chatgpt-mermaid-\_r_d3n\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_d3n\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_d3n\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_d3n\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_d3n\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3n\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_d3n\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_d3n\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_d3n\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_d3n\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_d3n\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_d3n\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d3n\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d3n\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_d3n\_ p{margin:0;}#chatgpt-mermaid-\_r_d3n\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3n\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3n\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3n\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_d3n\_ .label text,#chatgpt-mermaid-\_r_d3n\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3n\_ .node rect,#chatgpt-mermaid-\_r_d3n\_ .node circle,#chatgpt-mermaid-\_r_d3n\_ .node ellipse,#chatgpt-mermaid-\_r_d3n\_ .node polygon,#chatgpt-mermaid-\_r_d3n\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_d3n\_ .rough-node .label text,#chatgpt-mermaid-\_r_d3n\_ .node .label text,#chatgpt-mermaid-\_r_d3n\_ .image-shape .label,#chatgpt-mermaid-\_r_d3n\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_d3n\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_d3n\_ .rough-node .label,#chatgpt-mermaid-\_r_d3n\_ .node .label,#chatgpt-mermaid-\_r_d3n\_ .image-shape .label,#chatgpt-mermaid-\_r_d3n\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_d3n\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_d3n\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d3n\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d3n\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_d3n\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_d3n\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_d3n\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_d3n\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_d3n\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_d3n\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_d3n\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3n\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3n\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_d3n\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3n\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_d3n\_ .icon-shape,#chatgpt-mermaid-\_r_d3n\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_d3n\_ .icon-shape p,#chatgpt-mermaid-\_r_d3n\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_d3n\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_d3n\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_d3n\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_d3n\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_d3n\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_d3n\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_d3n\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_d3n\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_d3n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d3n\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_d3n\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_d3n\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_d3n\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d3n\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_d3n\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_d3n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d3n\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_d3n\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_d3n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d3n\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_d3n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d3n\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_d3n\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_d3n\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_d3n\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_d3n\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_d3n\_ .node rect,#chatgpt-mermaid-\_r_d3n\_ .node circle,#chatgpt-mermaid-\_r_d3n\_ .node ellipse,#chatgpt-mermaid-\_r_d3n\_ .node polygon,#chatgpt-mermaid-\_r_d3n\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_d3n\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_d3n\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_d3n\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_d3n\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d3n\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Azure API ManagementASP.NET Core bankingserviceAzure SQL Database orManaged InstanceLedger and transactionaloutboxService Bus commandworkflowsCDC pipelineEvent HubsOperational projectionsDatabricks LakehouseManaged RedisRegulatory analyticsAzure Monitor andOpenTelemetry

This is a proposed production reference architecture, not an Azure deployment performed for this capstone.

### **11.7 Source-code investigation map**

| System     | Representative investigation target               |
| ---------- | ------------------------------------------------- |
| PostgreSQL | `src/backend/access/transam/`                     |
| PostgreSQL | `src/backend/replication/logical/`                |
| MySQL      | `storage/innobase/trx/`                           |
| MySQL      | `storage/innobase/log/`                           |
| RocksDB    | `db/`, `table/`, `utilities/transactions/`        |
| Kafka      | Producer state, log storage and coordinators      |
| Redis      | Stream and replication implementation             |
| etcd Raft  | Consensus state machine and log progression       |
| SQLite     | Pager, B-tree, transaction and WAL implementation |

The important source-code investigation technique is to trace a complete transaction from acceptance through durable commit, publication, derived application and recovery.

These upstream locations are investigation guides. No upstream repository was downloaded or traced during this capstone, and the C# examples were not compiled.

## **12. Performance engineering and operational observability**

### **12.1 End-to-end latency model**

Separate authoritative latency from projection freshness.

\\[ L\_{authoritative}= L\_{validation}+L\_{locking}+L\_{mutation}+L\_{commit} \\]

\\[ L\_{projection}= L\_{publication}+L\_{queue}+L\_{target}+L\_{index} \\]

A payment may commit successfully while its analytical projection remains behind.

### **12.2 Illustrative latency budget**

0 ms7 ms14 ms21 ms28 msValidationDB transactionCDC publicationBroker waitTarget applyIndex export

In this illustrative budget, authoritative completion takes 10 ms while the complete derived path takes 80 ms from the original request.

These values are not actual measurements.

### **12.3 Actual implementation performance limitations**

| Component              | Current cost or bottleneck                    |
| ---------------------- | --------------------------------------------- |
| Financial command      | Materializes authoritative balance rows       |
| SQLite authority       | Single-writer transaction boundary            |
| CDC publication        | Serialized broker writes                      |
| Consumer               | Sequential single-partition processing        |
| Cache application      | Reloads target state                          |
| LSM projection         | Full desired-state export                     |
| Secondary index repair | Compares complete expected and actual entries |
| Distributed query      | Materializes partitioned table                |
| Audit                  | Replays complete command history              |

The capstone intentionally favors correctness visibility over scalability.

For \\(N\\) accounts and \\(M\\) historical commands, a complete audit requires at least:

\\[ O(N+M) \\]

Logical work, excluding index access, serialization and storage overhead.

The current financial command path also reads all account rows, making it unsuitable for a large production account population without optimization.

### **12.4 Optimization roadmap**

| Current implementation         | Production-oriented improvement                       |
| ------------------------------ | ----------------------------------------------------- |
| Full account scan per command  | Indexed reads of affected accounts                    |
| Full projection export         | Incremental changed-key application                   |
| Full index validation          | Incremental validation plus scheduled full audit      |
| Single CDC partition           | Multiple independent ordered histories                |
| Unbounded synchronization loop | Bounded work and explicit cutoff                      |
| Unlimited message retention    | Retention with archive and replay contract            |
| Full audit replay              | Incremental reconciliation with immutable checkpoints |
| Sequential processing          | Controlled concurrency and resource fencing           |

### **12.5 Proposed operational metrics**

```plaintext
bank_commands_committed_total
bank_commands_rejected_total
bank_command_duplicates_total
bank_transaction_duration_seconds

bank_source_journal_head
bank_publication_position
bank_target_position
bank_consumer_checkpoint

bank_reconciliation_errors
bank_projection_converged
bank_index_missing_entries
bank_index_extra_entries

bank_cache_hits_total
bank_cache_misses_total
bank_cache_rebuilds_total

bank_storage_wal_bytes
bank_storage_compaction_bytes
bank_storage_read_amplification
bank_storage_write_amplification
```

These are proposed metric contracts. BankDDS does not implement a complete metrics exporter.

### **12.6 Operational dashboard design**

### **Banking data platform**

Illustrative telemetry

Authoritative throughput

# **10,000 TPS**

Transaction p99

# **18 ms**

Unpublished transactions

# **2,400**

Unapplied transactions

# **7,100**

Financial reconciliation errors

# **0**

Cache hit ratio

# **96.2%**

Source position (millions)Target position (millions)

61218243009:0009:0509:1009:1509:2009:25

### **12.7 Actual measurement evidence**

| Measurement                     | Result  |
| ------------------------------- | ------- |
| Inherited baseline tests        | 195     |
| Baseline runtime                | 3.674 s |
| New tests, isolated initial run | 12      |
| Isolated new-test runtime       | 1.679 s |
| Final complete regression tests | 207     |
| Final complete runtime          | 4.590 s |

The runtimes come from separate executions and should not be used to calculate a reliable per-transaction performance improvement.

No sustained throughput benchmark or production load test was executed.

## **13. Failure engineering, disaster recovery and resilience**

### **13.1 Failure-domain analysis**

| Failure                                  | Expected behavior                        |
| ---------------------------------------- | ---------------------------------------- |
| Failure before authoritative commit      | Transaction rolls back                   |
| Failure after commit, before publication | Journal remains available                |
| Duplicate publication                    | Stable message identity protects append  |
| Failure before target commit             | Target transaction rolls back            |
| Failure after target commit, before ACK  | Replay through durable receipt           |
| Cache processing exception               | Facade reconstructs cache                |
| Missing secondary index entry            | Subsequent synchronization repairs index |
| Consumer ownership changes               | Obsolete broker epoch rejected           |
| Authoritative balance corruption         | Audit detects tested inconsistency       |
| Complete authority disk loss             | Requires backup or replicated authority  |
| Complete broker or target database loss  | Requires controlled reconstruction       |

The last two cases are not automatically recovered by the current facade.

### **13.2 Failure boundary matrix**

### **Failure containment**

Authoritative transaction

Local rollback

CDC publication

Retry from journal

Consumer acknowledgement

Replay receipt

Volatile cache

Reconstruct

Secondary index

Repair projection

Authority storage loss

External recovery required

Network replica failure

Not implemented

### **13.3 Recovery state machine**

A production recovery coordinator should maintain durable workflow states.

\#chatgpt-mermaid-\_r_d5f\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_d5f\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_d5f\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_d5f\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_d5f\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d5f\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_d5f\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_d5f\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_d5f\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_d5f\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_d5f\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_d5f\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d5f\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d5f\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_d5f\_ p{margin:0;}#chatgpt-mermaid-\_r_d5f\_ defs [id$="-barbEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d5f\_ g.stateGroup text{fill:rgb(31, 78, 148);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_d5f\_ g.stateGroup text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_d5f\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d5f\_ g.stateGroup rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_d5f\_ g.stateGroup line{stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_d5f\_ .transition{stroke:rgb(175, 175, 175);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_d5f\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_d5f\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_d5f\_ .state-note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_d5f\_ .state-note text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_d5f\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_d5f\_ .edgeLabel .label rect{fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_d5f\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_d5f\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_d5f\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_d5f\_ .edgeLabel .label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d5f\_ .label div .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d5f\_ .stateLabel text{fill:rgb(237, 237, 237);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_d5f\_ .node circle.state-start{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d5f\_ .node .fork-join{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d5f\_ .node circle.state-end{fill:rgb(31, 78, 148);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_d5f\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_d5f\_ .node rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_d5f\_ .node polygon{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_d5f\_ [id$="-barbEnd"]{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d5f\_ .statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_d5f\_ .cluster-label,#chatgpt-mermaid-\_r_d5f\_ .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d5f\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_d5f\_ .statediagram-state .divider{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_d5f\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_d5f\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_d5f\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_d5f\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_d5f\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_d5f\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_d5f\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_d5f\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_d5f\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_d5f\_ .statediagram-note text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d5f\_ .statediagram-note .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d5f\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_d5f\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_d5f\_ [id$="-dependencyEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_d5f\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d5f\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:url(#chatgpt-mermaid-\_r_d5f\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_d5f\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d5f\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_d5f\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_d5f\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_d5f\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_d5f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d5f\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_d5f\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_d5f\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_d5f\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d5f\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_d5f\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_d5f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d5f\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_d5f\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_d5f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d5f\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_d5f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d5f\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}InspectValidateAuthorityHaltPublishApplyRebuildReconcileReadyFinancial inconsistencyAuthority validConsistentUnresolved mismatch

BankDDS v1.0 implements explicit synchronization and audit operations, but not this complete durable recovery state machine.

### **13.4 Recovery time objective**

\\[ RTO= T\_{detect}+T\_{isolate}+T\_{restore} +T\_{replay}+T\_{validate}+T\_{resume} \\]

Suppose a production platform requires:

| Stage          | Illustrative duration |
| -------------- | --------------------- |
| Detection      | 2 minutes             |
| Isolation      | 3 minutes             |
| Restore        | 10 minutes            |
| Replay         | 20 minutes            |
| Reconciliation | 5 minutes             |
| Resume         | 2 minutes             |
| Total          | 42 minutes            |

A 30-minute RTO would not be satisfied.

Reducing broker restart time alone would not solve the entire recovery problem.

### **13.5 Backup architecture**

The authoritative database is the highest-priority recovery asset.

Production backups must preserve:

- Financial balances and postings.
- Command identities.
- Source history.
- Committed CDC journal.
- Required transaction and recovery metadata.

Derived state can often be rebuilt, provided authoritative history is complete.

For SQLite, use a supported consistent backup mechanism rather than blindly copying active database files.

### **13.6 Recovery point objective**

A local successful SQLite commit does not imply zero RPO after complete disk or regional loss.

A production zero-RPO claim requires a suitable replicated durability contract across the relevant failure domains.

BankDDS v1.0 has no such replication guarantee.

## **14. Practical laboratories and complete regression testing**

### **14.1 Environment setup**

Download the BankDDS v1.0 package.

```bash
unzip bankdds_v1.zip -d bankdds_v1

cd bankdds_v1

python3 -m unittest -v
```

Run the new capstone suite:

```bash
python3 -m unittest -v test_platform_bank
```

The implementation uses Python's standard library.

### **14.2 Lab A — Initialize accounts**

```python
from platform_bank import Bank

bank = Bank("lab-bank")

bank.command("open-a", "open", "A")
bank.command("open-b", "open", "B")

assert bank.balance("A") == 0
assert bank.balance("B") == 0
```

Use a fresh directory for an independent laboratory run.

### **14.3 Lab B — Deposit funds**

```python
bank.command(
    "deposit-a",
    "deposit",
    "A",
    100000
)

assert bank.balance("A") == 100000
```

The deposit creates corresponding signed clearing evidence.

### **14.4 Lab C — Execute an atomic transfer**

```python
position = bank.command(
    "transfer-1",
    "transfer",
    "A",
    30000,
    "B"
)

assert bank.balance("A") == 70000
assert bank.balance("B") == 30000
```

### **14.5 Lab D — Retry the same command**

```python
retry_position = bank.command(
    "transfer-1",
    "transfer",
    "A",
    30000,
    "B"
)

assert retry_position == position
assert bank.balance("A") == 70000
assert bank.balance("B") == 30000
```

### **14.6 Lab E — Conflicting command identity**

```python
try:
    bank.command(
        "transfer-1",
        "transfer",
        "A",
        50000,
        "B"
    )
except ValueError as error:
    print(error)
```

Expected:

```plaintext
command conflict
```

### **14.7 Lab F — Insufficient funds**

```python
try:
    bank.command(
        "transfer-2",
        "transfer",
        "A",
        999999,
        "B"
    )
except ValueError:
    pass

assert bank.balance("A") == 70000
assert bank.balance("B") == 30000
```

No partial transfer is committed.

### **14.8 Lab G — Authoritative transaction rollback**

```python
try:
    bank.command(
        "rollback-test",
        "transfer",
        "A",
        10000,
        "B",
        fail=True
    )
except RuntimeError:
    pass

assert bank.balance("A") == 70000
assert bank.balance("B") == 30000
```

The injected exception occurs before the authoritative transaction commits.

### **14.9 Lab H — End-to-end publication**

```python
position = bank.sync()

print(position)
print(bank.query())
print(bank.audit())
```

After successful synchronization, the authoritative state, CDC target, persistent projection and secondary index should converge.

### **14.10 Lab I — Secondary index lookup**

```python
accounts = bank.index.lookup(70000)

assert ("A", 70000) in accounts
```

The index operates over derived persistent storage, not directly over the financial authority.

### **14.11 Lab J — Lost acknowledgement**

```python
bank.command(
    "transfer-3",
    "transfer",
    "A",
    10000,
    "B"
)

try:
    bank.sync(fail_after=True)
except RuntimeError:
    pass

bank.sync()

result = bank.audit()

assert not result["authority_errors"]
assert result["converged"]
```

The replay must not repeat the authoritative transfer or duplicate the target mutation.

### **14.12 Lab K — Persistent restart**

```python
reopened = Bank("lab-bank")

reopened.sync()

assert reopened.balance("A") == 60000
assert reopened.balance("B") == 40000

assert reopened.audit()["converged"]
```

This is persistent database reopening, not a process-kill or power-loss experiment.

### **14.13 Lab L — Index inconsistency and repair**

```python
reopened.index.remove("A", 60000)

assert not reopened.audit()["converged"]

reopened.sync()

assert reopened.audit()["converged"]
```

The authoritative balance remains unchanged while the derived index is repaired.

### **14.14 Actual new regression results**

| Test                | Verified behavior                                 | Result |
| ------------------- | ------------------------------------------------- | ------ |
| `test_transfer`     | Balanced atomic transfer                          | Pass   |
| `test_duplicate`    | Stable command deduplication                      | Pass   |
| `test_conflict`     | Conflicting identity rejected                     | Pass   |
| `test_insufficient` | Insufficient funds rejected                       | Pass   |
| `test_rollback`     | Authoritative rollback                            | Pass   |
| `test_pipeline`     | CDC, broker, storage, index and query convergence | Pass   |
| `test_restart`      | Persistent reopening                              | Pass   |
| `test_lost_ack`     | Cache reconstruction and duplicate-safe replay    | Pass   |
| `test_index_repair` | Missing index entry repaired                      | Pass   |
| `test_withdraw`     | Withdrawal and posting reconciliation             | Pass   |
| `test_tamper`       | Authoritative balance inconsistency detected      | Pass   |
| `test_stale_owner`  | Obsolete broker ownership rejected                | Pass   |

Actual final execution:

```plaintext
----------------------------------------------------------------------
Ran 207 tests in 4.590s

OK
```

The standalone examples are instructional reproductions. The executed evidence is the actual regression suite, not separate execution of every displayed laboratory.

### **14.15 Extended production laboratory plan**

| Laboratory                                   | Status   |
| -------------------------------------------- | -------- |
| Complete inherited regression suite          | Executed |
| New financial facade regression suite        | Executed |
| Persistent database reopening                | Executed |
| Lost acknowledgement injection               | Executed |
| Missing index entry repair                   | Executed |
| Financial inconsistency detection            | Executed |
| Stale consumer epoch rejection               | Executed |
| Concurrent financial writers                 | Proposed |
| Randomized financial reference-model testing | Proposed |
| Internal cache invalidation interruption     | Proposed |
| Actual process termination                   | Proposed |
| Power-loss recovery                          | Proposed |
| Complete derived database reconstruction     | Proposed |
| Backup and restore validation                | Proposed |
| Replicated financial authority               | Proposed |
| Cross-shard financial serializability        | Proposed |
| External settlement reconciliation           | Proposed |
| Native SQL Server/PostgreSQL/MySQL execution | Proposed |
| .NET integration and profiling               | Proposed |
| Sustained workload and saturation benchmark  | Proposed |

## **15. Production readiness, architecture decisions and technical debt**

### **15.1 Architecture decision records**

| ADR         | Decision                                                     |
| ----------- | ------------------------------------------------------------ |
| ADR-DDS-123 | Establish one financial authority                            |
| ADR-DDS-124 | Use integer minor currency units                             |
| ADR-DDS-125 | Persist signed financial postings                            |
| ADR-DDS-126 | Commit balances, postings, receipts and CDC journal together |
| ADR-DDS-127 | Reject conflicting successful-command identities             |
| ADR-DDS-128 | Use a dedicated ordered CDC broker stream                    |
| ADR-DDS-129 | Keep LSM storage and indexes derived                         |
| ADR-DDS-130 | Separate authoritative and derived reads                     |
| ADR-DDS-131 | Reconstruct cache on consumption failure                     |
| ADR-DDS-132 | Reuse inherited CDC receipts                                 |
| ADR-DDS-133 | Validate financial state independently of projection state   |
| ADR-DDS-134 | Repair secondary indexes through target export               |
| ADR-DDS-135 | Preserve Raft and 2PC as independent educational models      |
| ADR-DDS-136 | Do not claim unsupported distributed financial atomicity     |
| ADR-DDS-137 | Preserve all inherited regression evidence                   |

### **15.2 Production incident runbook**

\#chatgpt-mermaid-\_r_d8h\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_d8h\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_d8h\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_d8h\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_d8h\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d8h\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_d8h\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_d8h\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_d8h\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_d8h\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_d8h\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_d8h\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d8h\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d8h\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_d8h\_ p{margin:0;}#chatgpt-mermaid-\_r_d8h\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d8h\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d8h\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d8h\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_d8h\_ .label text,#chatgpt-mermaid-\_r_d8h\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d8h\_ .node rect,#chatgpt-mermaid-\_r_d8h\_ .node circle,#chatgpt-mermaid-\_r_d8h\_ .node ellipse,#chatgpt-mermaid-\_r_d8h\_ .node polygon,#chatgpt-mermaid-\_r_d8h\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_d8h\_ .rough-node .label text,#chatgpt-mermaid-\_r_d8h\_ .node .label text,#chatgpt-mermaid-\_r_d8h\_ .image-shape .label,#chatgpt-mermaid-\_r_d8h\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_d8h\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_d8h\_ .rough-node .label,#chatgpt-mermaid-\_r_d8h\_ .node .label,#chatgpt-mermaid-\_r_d8h\_ .image-shape .label,#chatgpt-mermaid-\_r_d8h\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_d8h\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_d8h\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d8h\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d8h\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_d8h\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_d8h\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_d8h\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_d8h\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_d8h\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_d8h\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_d8h\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d8h\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d8h\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_d8h\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d8h\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_d8h\_ .icon-shape,#chatgpt-mermaid-\_r_d8h\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_d8h\_ .icon-shape p,#chatgpt-mermaid-\_r_d8h\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_d8h\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_d8h\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_d8h\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_d8h\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_d8h\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_d8h\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_d8h\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_d8h\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_d8h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d8h\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_d8h\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_d8h\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_d8h\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d8h\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_d8h\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_d8h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d8h\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_d8h\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_d8h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d8h\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_d8h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d8h\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_d8h\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_d8h\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_d8h\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_d8h\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_d8h\_ .node rect,#chatgpt-mermaid-\_r_d8h\_ .node circle,#chatgpt-mermaid-\_r_d8h\_ .node ellipse,#chatgpt-mermaid-\_r_d8h\_ .node polygon,#chatgpt-mermaid-\_r_d8h\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_d8h\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_d8h\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_d8h\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_d8h\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d8h\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Platform inconsistency alertInspect authoritativefinancial stateAuthority valid?Stop affected financialoperationsPreserve evidence andinvestigateInspect source andpublication positionsInspect target and consumercheckpointsRecover message processingReconstruct cache andprojectionsValidate secondary indexesReconcile authoritative andderived stateResume affected readservicesNoYes

An authoritative financial inconsistency must not be repaired by blindly copying values from a derived cache or reporting database.

### **15.3 Risk register**

| Risk                            | Severity | Control                                 |
| ------------------------------- | -------- | --------------------------------------- |
| Duplicate financial posting     | Critical | Durable business identity               |
| Unbalanced financial posting    | Critical | Atomic balanced mutation                |
| Negative customer balance       | Critical | Authoritative validation                |
| Lost committed CDC intent       | Critical | Same-transaction journal                |
| Complete authority loss         | Critical | Backup and replicated durability        |
| Obsolete financial writer       | Critical | Resource-level fencing                  |
| Stale derived authorization     | Critical | Authoritative read contract             |
| Incomplete index reconstruction | High     | Validation and controlled repair        |
| Cache interruption              | High     | Cache reconstruction                    |
| Consumer checkpoint corruption  | Critical | History-aware reconciliation            |
| Broker retention exhaustion     | High     | Archive and capacity controls           |
| Unbounded synchronization       | High     | Bounded recovery workflows              |
| Source-history mismatch         | Critical | Persistent lineage validation           |
| External settlement mismatch    | Critical | Independent reconciliation              |
| Unauthorized data modification  | Critical | Authentication, authorization and audit |
| Sensitive data leakage          | Critical | Data governance and encryption          |

### **15.4 Technical debt register**

Continuing from DDS-TD317:

| ID        | Outstanding capability                          | Priority |
| --------- | ----------------------------------------------- | -------- |
| DDS-TD318 | Replicated authoritative financial state        | Critical |
| DDS-TD319 | Durable consensus integration                   | Critical |
| DDS-TD320 | Distributed financial serializability           | Critical |
| DDS-TD321 | Authoritative resource fencing                  | Critical |
| DDS-TD322 | Durable recovery workflow coordinator           | High     |
| DDS-TD323 | Persisted rejected-command outcomes             | High     |
| DDS-TD324 | Complete account and currency metadata          | High     |
| DDS-TD325 | General ledger accounting classifications       | Critical |
| DDS-TD326 | External settlement integration                 | Critical |
| DDS-TD327 | Independent external reconciliation             | Critical |
| DDS-TD328 | Incremental financial audit                     | High     |
| DDS-TD329 | Incremental projection export                   | High     |
| DDS-TD330 | Atomic projection generation publication        | High     |
| DDS-TD331 | Full derived database reconstruction            | Critical |
| DDS-TD332 | Minimum-version read API                        | High     |
| DDS-TD333 | Bounded synchronization and cancellation        | High     |
| DDS-TD334 | Platform-wide persistent configuration manifest | High     |
| DDS-TD335 | Concurrent workload testing                     | Critical |
| DDS-TD336 | Randomized reference-model testing              | High     |
| DDS-TD337 | Process-kill and power-loss testing             | Critical |
| DDS-TD338 | Internal cache interruption injection           | High     |
| DDS-TD339 | Complete broker receipt reconciliation          | High     |
| DDS-TD340 | Financial command indexed point access          | High     |
| DDS-TD341 | Tamper-resistant financial audit evidence       | Critical |
| DDS-TD342 | Backup and disaster-recovery orchestration      | Critical |
| DDS-TD343 | Native database and .NET integration            | High     |
| DDS-TD344 | End-to-end performance benchmarking             | High     |
| DDS-TD345 | OpenTelemetry and metrics exporters             | High     |
| DDS-TD346 | Authentication and authorization                | Critical |

Inherited technical debt remains outstanding unless explicitly resolved.

### **15.5 Implemented versus proposed architecture**

| Capability             | Actual v1.0                     | Production requirement                |
| ---------------------- | ------------------------------- | ------------------------------------- |
| Financial transactions | Local SQLite ACID               | Replicated, hardened authority        |
| Financial postings     | Signed integer changes          | Full accounting ledger                |
| Command deduplication  | Successful-command receipts     | Complete durable workflow identity    |
| Partitioning           | Logical fixed ownership         | Distributed placement management      |
| Storage                | Persistent local LSM projection | Replicated distributed storage        |
| Query                  | Materialized scatter-gather     | Networked cost-based execution        |
| Index                  | Rebuildable secondary index     | Concurrent consistent maintenance     |
| CDC                    | Application transaction journal | Native log capture or hardened outbox |
| Messaging              | Single persistent broker        | Replicated messaging cluster          |
| Cache                  | Sequential version-aware cache  | Distributed coherent cache policy     |
| Recovery               | Reopen, sync and audit          | Automated durable orchestration       |
| Reconciliation         | Internal evidence comparison    | Independent financial evidence        |
| Security               | Trusted local caller            | Enterprise security controls          |

### **15.6 Final implementation disclosures**

The following decisions and limitations are important when reviewing the deliverable:

- The authoritative transaction boundary is a single SQLite database, selected instead of attempting unsupported atomic coordination across inherited databases.
- The inherited event store, Raft, replication and two-phase commit implementations remain separate educational models. They are preserved and regression-tested, not integrated into the financial commit protocol.
- The broker uses one dedicated logical partition to preserve source-history ordering.
- The cache reconstruction mitigation was implemented, but the exact internal target-commit/invalidation interruption window was not separately tested.
- Synchronization repairs existing derived projections; complete reconstruction after deletion of arbitrary subsystem databases is not automated.
- The audit does not independently validate every broker record and target receipt, and it is not external financial reconciliation.
- The implementation assumes trusted sequential use. Concurrent stress testing, real network failures, abrupt process termination and power-loss testing were not performed.
- Upstream source-code tracing, native database execution, cloud deployment and C# compilation were not performed.
- All 207 tests passed, but this does not establish production readiness or formally prove distributed correctness.

### **15.7 Production readiness checklist**

- Establish replicated financial durability.
- Implement resource-level writer fencing.
- Define complete accounting and currency semantics.
- Establish durable accepted and rejected command outcomes.
- Implement independent settlement reconciliation.
- Validate concurrent transaction correctness.
- Establish consistent backup and restoration.
- Implement bounded recovery orchestration.
- Validate complete derived-state reconstruction.
- Implement version-aware public read contracts.
- Execute process-crash and power-loss tests.
- Establish security and audit controls.
- Benchmark throughput, latency and recovery capacity.
- Validate production SLOs and failure-domain assumptions.

## **16. Phase 04 retrospective, references and next milestone**

### **16.1 Complete BankDDS evolution**

0551101652200.10.20.30.40.50.60.70.80.90.100.110.120.131.0

| Version  | Lesson | Engineering achievement                     |
| -------- | ------ | ------------------------------------------- |
| v0.1     | 45     | Distributed communication simulator         |
| v0.2     | 46     | Consistency models                          |
| v0.3     | 47     | Educational consensus                       |
| v0.4     | 48     | Committed-state replication                 |
| v0.5     | 49     | Persistent transaction coordination         |
| v0.6     | 50     | Partition ownership                         |
| v0.7     | 51     | Distributed query execution                 |
| v0.8     | 52     | Persistent LSM storage                      |
| v0.9     | 53     | Secondary indexing                          |
| v0.10    | 54     | Event sourcing and CQRS                     |
| v0.11    | 55     | Persistent CDC                              |
| v0.12    | 56     | Version-aware caching                       |
| v0.13    | 57     | Persistent messaging                        |
| **v1.0** | **58** | **Integrated educational banking platform** |

### **16.2 Relationship between the three capstone projects**

**MiniDB v1.0 — Phase 02**

Database engine internals: storage, indexing, execution, optimization, transactions and recovery.

35 passing integration regression tests

**BankDBRE v1.0 — Phase 03**

Database reliability: availability, backups, disaster recovery, observability and operational orchestration.

122 passing regression tests

**BankDDS v1.0 — Phase 04**

Distributed-system mechanisms, financial authority, persistent messaging and recoverable derived state.

207 passing regression tests

Together, these projects cover three complementary engineering layers.

They are separate educational implementations, not one integrated production software product.

### **16.3 Phase 04 engineering principles**

| Principle                                     | Engineering consequence                 |
| --------------------------------------------- | --------------------------------------- |
| Networks are unreliable                       | Design for uncertain outcomes           |
| Clocks are not globally authoritative         | Use explicit ordering contracts         |
| Consistency has a scope                       | Document the visibility boundary        |
| Consensus is not replication alone            | Define commitment and recovery          |
| Replication is not backup                     | Preserve independent recovery assets    |
| Two-phase commit is not global isolation      | Protect visibility separately           |
| Partitioning creates ordering domains         | Design routing around invariants        |
| Distributed joins move data                   | Optimize locality and communication     |
| LSM engines trade amplification dimensions    | Model compaction and caching            |
| Secondary indexes are derived state           | Validate and repair                     |
| Events require stable identity                | Make replay safe                        |
| CDC requires committed history                | Preserve transaction boundaries         |
| Caches are disposable                         | Never make them the sole authority      |
| Broker delivery is not business completion    | Use durable receipts                    |
| Financial correctness requires reconciliation | Compare independent evidence            |
| Integration requires explicit boundaries      | Avoid unsupported guarantee composition |

### **16.4 Official references**

| Technology or subject    | Reference                                                                                                 |
| ------------------------ | --------------------------------------------------------------------------------------------------------- |
| Distributed systems      | [Raft consensus paper](https://raft.github.io/raft.pdf?utm_source=chatgpt.com)                            |
| Consensus implementation | [etcd Raft](https://github.com/etcd-io/raft?utm_source=chatgpt.com)                                       |
| SQLite durability        | [Atomic commit](https://www.sqlite.org/atomiccommit.html?utm_source=chatgpt.com)                          |
| SQLite backup            | [Online backup API](https://www.sqlite.org/backup.html?utm_source=chatgpt.com)                            |
| PostgreSQL               | [Official documentation](https://www.postgresql.org/docs/?utm_source=chatgpt.com)                         |
| SQL Server               | [Microsoft SQL documentation](https://learn.microsoft.com/en-us/sql/?utm_source=chatgpt.com)              |
| MySQL                    | [Reference documentation](https://dev.mysql.com/doc/?utm_source=chatgpt.com)                              |
| RocksDB                  | [Source repository](https://github.com/facebook/rocksdb?utm_source=chatgpt.com)                           |
| Kafka                    | [Official documentation](https://kafka.apache.org/documentation/?utm_source=chatgpt.com)                  |
| Debezium                 | [CDC documentation](https://debezium.io/documentation/?utm_source=chatgpt.com)                            |
| Redis                    | [Official documentation](https://redis.io/docs/?utm_source=chatgpt.com)                                   |
| Azure architecture       | [Azure Architecture Center](https://learn.microsoft.com/en-us/azure/architecture/?utm_source=chatgpt.com) |
| OpenTelemetry            | [Official documentation](https://opentelemetry.io/docs/?utm_source=chatgpt.com)                           |

These reference entry points were not live-verified for release-specific changes during this lesson.

Recommended foundational books include *Designing Data-Intensive Applications*, *Database Internals*, and *Database Reliability Engineering*.

### **16.5 Final capstone verification**

| Verification                      | Actual result      |
| --------------------------------- | ------------------ |
| Actual BankDDS v0.13 accessed     | Successful         |
| Inherited baseline                | 195 tests passed   |
| Inherited files preserved         | 52 of 52           |
| New implementation                | `platform_bank.py` |
| New regression suite              | 12 tests passed    |
| Complete regression suite         | 207 tests passed   |
| Complete runtime                  | 4.590 seconds      |
| Financial transfer and rollback   | Passed             |
| Duplicate command handling        | Passed             |
| Insufficient funds handling       | Passed             |
| CDC and messaging integration     | Passed             |
| Cache redelivery recovery         | Passed             |
| Persistent restart                | Passed             |
| Index repair                      | Passed             |
| Internal financial reconciliation | Passed             |
| Archive contents                  | 57 files           |
| Archive integrity                 | Verified           |

### **16.6 Master curriculum progress**

Overall curriculum

# **55.77%**

58 of 104 lessons covered

Phase 04

# **100%**

14 of 14 lessons covered

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

14/14

05 — Application & System Performance Engineering

0/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

4 of 8 phases covered. 46 lessons remaining. Curriculum coverage is not an independent assessment of mastery.

# **Phase 05 — Application & System Performance Engineering**

The next phase moves from database and distributed data-system internals into the complete application execution path.

The focus expands to operating systems, hardware, networks, .NET runtime internals, application frameworks and end-to-end performance diagnosis.

## **Phase 05 roadmap**

| Lesson | Topic                                  |
| ------ | -------------------------------------- |
| 59     | End-to-End Performance Engineering     |
| 60     | Operating System Performance           |
| 61     | CPU & Memory Performance               |
| 62     | Network Performance Engineering        |
| 63     | .NET Runtime & CLR Internals           |
| 64     | .NET Garbage Collection                |
| 65     | C# Async/Await & Thread Pool Internals |
| 66     | ASP.NET Core Performance               |
| 67     | EF Core Performance Engineering        |
| 68     | ADO.NET & Connection Pooling           |
| 69     | Redis Performance Engineering          |
| 70     | Messaging Performance Engineering      |
| 71     | API & Microservices Performance        |
| 72     | Container & Kubernetes Performance     |
| 73     | Distributed Tracing & Profiling        |
| 74     | End-to-End Performance Capstone        |

## **Proposed Phase 05 project — BankPerf**

I propose introducing **BankPerf**, a versioned application and system performance engineering laboratory, rather than extending BankDDS indefinitely.

BankPerf would progress from v0.1 in Lesson 59 to v1.0 in Lesson 74.

\#chatgpt-mermaid-\_r_dbe\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_dbe\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_dbe\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_dbe\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_dbe\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dbe\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_dbe\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_dbe\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_dbe\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_dbe\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_dbe\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_dbe\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dbe\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dbe\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_dbe\_ p{margin:0;}#chatgpt-mermaid-\_r_dbe\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dbe\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dbe\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dbe\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_dbe\_ .label text,#chatgpt-mermaid-\_r_dbe\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dbe\_ .node rect,#chatgpt-mermaid-\_r_dbe\_ .node circle,#chatgpt-mermaid-\_r_dbe\_ .node ellipse,#chatgpt-mermaid-\_r_dbe\_ .node polygon,#chatgpt-mermaid-\_r_dbe\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_dbe\_ .rough-node .label text,#chatgpt-mermaid-\_r_dbe\_ .node .label text,#chatgpt-mermaid-\_r_dbe\_ .image-shape .label,#chatgpt-mermaid-\_r_dbe\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_dbe\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_dbe\_ .rough-node .label,#chatgpt-mermaid-\_r_dbe\_ .node .label,#chatgpt-mermaid-\_r_dbe\_ .image-shape .label,#chatgpt-mermaid-\_r_dbe\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_dbe\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_dbe\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dbe\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dbe\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_dbe\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_dbe\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_dbe\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dbe\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dbe\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_dbe\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_dbe\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dbe\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dbe\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_dbe\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dbe\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_dbe\_ .icon-shape,#chatgpt-mermaid-\_r_dbe\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_dbe\_ .icon-shape p,#chatgpt-mermaid-\_r_dbe\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_dbe\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_dbe\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dbe\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_dbe\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_dbe\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_dbe\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_dbe\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_dbe\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_dbe\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dbe\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_dbe\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_dbe\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_dbe\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dbe\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_dbe\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_dbe\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dbe\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_dbe\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_dbe\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dbe\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_dbe\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dbe\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_dbe\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_dbe\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_dbe\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_dbe\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_dbe\_ .node rect,#chatgpt-mermaid-\_r_dbe\_ .node circle,#chatgpt-mermaid-\_r_dbe\_ .node ellipse,#chatgpt-mermaid-\_r_dbe\_ .node polygon,#chatgpt-mermaid-\_r_dbe\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_dbe\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_dbe\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_dbe\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_dbe\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dbe\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Load generatorNetwork and TLSASP.NET Core APICLR and Thread PoolApplication business logicEF Core / ADO.NETDatabaseRedisMessage brokerOperating system andhardwareMetrics traces and profiles

The project will emphasize actual measurement, controlled workload generation, profiling, bottleneck isolation and regression detection.

## **Next lesson prompt**

Start Lesson 59 — End-to-End Performance Engineering.

Begin Phase 05 — Application & System Performance Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Teach me in full technical detail, following our established 16-section learning standard.

Include end-to-end application execution architecture, client latency, DNS, TCP, TLS, HTTP, load balancers, API gateways, ASP.NET Core, CLR execution, thread pools, asynchronous programming, application queues, database connection pools, SQL execution, Redis, message brokers, operating system scheduling, CPU, memory, storage and network bottlenecks.

Include latency decomposition, throughput, concurrency, utilization, service time, response time, queueing time, Little's Law, Amdahl's Law, Universal Scalability Law, percentile mathematics, tail latency, fan-out amplification, coordinated omission, saturation, backpressure, load shedding, workload characterization, critical-path analysis and bottleneck migration.

Explain performance engineering methodology, baseline establishment, reproducible experiments, workload generation, open-loop versus closed-loop load, warm-up, steady-state measurement, statistical uncertainty, profiling, observability, regression detection, capacity planning and SLO-driven optimization.

Compare SQL Server, PostgreSQL, MySQL, Redis, Kafka, RabbitMQ, ASP.NET Core and representative cloud deployment architectures. Include source-code investigation of representative .NET runtime and application execution components, clearly distinguishing verified source behavior from conceptual architecture.

Introduce BankPerf v0.1 as a new educational performance engineering project. Implement a reproducible Python workload generator, latency recorder, percentile calculations, throughput measurement, bounded concurrency, queue-time and service-time separation, workload configuration, bottleneck simulation, structured benchmark output and automated regression tests.

Where technically feasible, use the actual BankDDS v1.0 package as an optional benchmark workload without modifying its inherited financial correctness guarantees. Do not claim native .NET or database performance measurements unless those environments are actually available and executed.

Include representative C# ASP.NET Core instrumentation, Stopwatch, ActivitySource, Meter, OpenTelemetry, dotnet-counters, dotnet-trace, dotnet-dump, PerfView, Linux perf, macOS Instruments and database diagnostic examples.

Execute the actual BankPerf implementation tests and controlled benchmark experiments. Provide downloadable source code, documentation, test evidence and measured results. Distinguish synthetic workload results, analytical models and actual native-platform measurements.

Include enterprise banking scenarios, payment API latency budgets, transaction throughput, downstream saturation, queue backlog, performance incident investigation, internal diagrams, worked calculations, practical laboratories, operational dashboards, engineering decision matrices, architecture decision records, risk register and technical debt.

Build upon Lessons 01–58, particularly MiniDB v1.0, BankDBRE v1.0 and BankDDS v1.0, without unnecessary repetition.

No knowledge assessment. Maximum 5,000 lines.

Start Lesson 59 — Begin Phase 05&#x20;

## **Final Phase 04 deliverables**

**BankDDS v1.0 — Complete capstone package**

57 files, all thirteen inherited development versions and the integrated banking platform facade.

**BankDDS platform implementation**

Financial transactions, command identities, signed postings, synchronization and reconciliation.

**Capstone regression tests**

12 new executable integration and correctness tests.

**BankDDS v1.0 documentation**

Execution instructions, architecture boundaries and outstanding limitations.

**Complete regression evidence**

207 tests passed in 4.590 seconds.

**Lesson 58 completed. Phase 04 completed. BankDDS v1.0 delivered as a tested educational capstone.**

The next milestone is Phase 05 — Application & System Performance Engineering, where we will connect database behavior and distributed-system architecture to the complete application performance stack.
