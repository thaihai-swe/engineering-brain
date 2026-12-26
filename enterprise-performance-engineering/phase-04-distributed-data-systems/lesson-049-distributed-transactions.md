# **Lesson 49 — Distributed Transactions**

**Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum**

Phase 04 — Distributed Data Systems & Architecture

Master curriculum coverage

# **49 / 104**

47.12% of curriculum

Phase 04 coverage

# **5 / 14**

35.71% of distributed systems phase

**Capstone:** BankDDS v0.4 → v0.5\
**Previous lesson:** Distributed Replication Architecture\
**Next lesson:** Advanced Partitioning & Sharding

Lesson 47 established consensus within a replication group. Lesson 48 established replication, committed-state projections and snapshot recovery.

This lesson introduces the next architectural layer: coordinating transactions across independently managed resources while preserving atomicity, isolation, durability and financial correctness.

## **1. Fundamental theory of distributed transactions**

### **1.1 The central problem**

Consider a banking transfer of SGD 500 between two accounts stored on different database shards.

```plaintext
Shard A                         Shard B
Account A: SGD 1,000            Account B: SGD 200

Debit: SGD 500                  Credit: SGD 500

Expected final state:
Account A: SGD 500              Account B: SGD 700
```

Each shard can independently provide local ACID transactions. Each shard may also be replicated through Raft.

Neither local ACID nor Raft alone guarantees that both financial effects occur atomically.

The coordinator must establish a common transaction outcome across both participants.

### **1.2 Local versus distributed ACID**

| Property    | Local transaction         | Distributed transaction                    |
| ----------- | ------------------------- | ------------------------------------------ |
| Atomicity   | One resource manager      | All participating resources                |
| Consistency | Local constraints         | Local and cross-resource invariants        |
| Isolation   | Local concurrency control | Globally compatible concurrency control    |
| Durability  | Local recovery log        | Participant logs and authoritative outcome |
| Recovery    | Local crash recovery      | Coordinated outcome resolution             |

Distributed atomicity does not automatically establish distributed isolation. Both require explicit mechanisms.

### **1.3 Consensus versus atomic commitment**

| Dimension           | Consensus                                  | Atomic commitment                                                  |
| ------------------- | ------------------------------------------ | ------------------------------------------------------------------ |
| Objective           | Agree on an authoritative value or history | Agree whether a transaction commits                                |
| Participants        | Replicas of a logical service              | Independent transactional resources                                |
| Successful decision | Usually requires a quorum                  | Commit requires every required participant to prepare successfully |
| Negative vote       | Protocol-dependent                         | A required participant's rejection prevents commit                 |
| Example             | Raft                                       | Two-phase commit                                                   |
| Failure handling    | Elect or recover authority                 | Recover transaction decision and prepared state                    |

Consensus can replicate a transaction coordinator's decision log, but it cannot make a participant with insufficient funds vote to commit.

### **1.4 Distributed transaction terminology**

| Term                 | Responsibility                                         |
| -------------------- | ------------------------------------------------------ |
| Transaction manager  | Coordinates transaction lifecycle                      |
| Resource manager     | Manages a transactional resource                       |
| Participant          | Executes and prepares its local transaction branch     |
| Coordinator          | Collects votes and establishes the outcome             |
| Transaction ID       | Identifies a distributed transaction                   |
| Branch ID            | Identifies one participant's transaction branch        |
| Prepare record       | Records a participant's durable commitment to its vote |
| Decision record      | Authoritative commit or abort outcome                  |
| Transaction intent   | Unresolved transactional modification                  |
| In-doubt transaction | Prepared transaction without a known final outcome     |

### **1.5 Safety and liveness**

The principal safety properties are atomic agreement, valid commitment, stable decisions and preservation of financial invariants.

Liveness concerns whether transactions eventually complete, whether prepared locks are eventually released and whether the system can recover after failures.

A protocol may preserve safety while temporarily losing liveness. Two-phase commit is a classic example.

## **2. Mathematical foundations of distributed transactions**

### **2.1 Atomic commitment**

Let a transaction \\(T\\) involve \\(n\\) participants:

\\[ P(T)=\\{P_1,P_2,\ldots,P_n\\} \\]

Each participant produces a vote:

\\[ v_i\in\\{\text{YES},\text{NO}\\} \\]

The coordinator may commit only when:

\\[ \bigwedge\_{i=1}^{n}(v_i=\text{YES}) \\]

All required participants must agree to prepare.

Unlike consensus among interchangeable replicas, a majority of transaction participants is insufficient.

For example, if a transfer involves an account database, a ledger database and an idempotency database, two successful prepare votes cannot override the third participant's rejection.

### **2.2 Atomic agreement**

For any two participants that reach terminal states:

\\[ Decision(P_i)=Decision(P_j) \\]

A participant must never commit while another participant definitively aborts the same transaction.

Temporary differences in physical application are possible during recovery. Preventing applications from observing inconsistent intermediate states requires additional isolation and visibility mechanisms.

### **2.3 Decision stability**

Once a transaction's authoritative outcome has been recorded:

\\[ COMMIT\not\rightarrow ABORT \\]

\\[ ABORT\not\rightarrow COMMIT \\]

A committed transaction can be reversed through a new compensating transaction, but its original outcome cannot be rewritten.

### **2.4 Financial conservation**

For a same-currency transfer of amount \\(x\\):

\\[ B_A'=B_A-x \\]

\\[ B_B'=B_B+x \\]

Therefore:

\\[ B_A'+B_B'=B_A+B_B \\]

For an ordinary balanced journal:

\\[ \sum\_{i=1}^{n}Entry_i=0 \\]

This must be evaluated per currency and accounting context.

For accounts that prohibit overdrafts:

\\[ B_i\ge0 \\]

Conservation and nonnegative balances are necessary but insufficient. A duplicated transfer can preserve both properties while still being financially incorrect.

### **2.5 Distributed transaction availability**

Assuming independent availability \\(p\\) for each required participant:

\\[ A\_{participants}=p^n \\]

If the coordinator has availability \\(p_c\\):

\\[ A\_{transaction}\approx p_c p^n \\]

### **Distributed transaction availability model**

Required participants

**3**

Individual participant availability

**99.99%**

All participants available

# **99.97000%**

Equivalent unavailable time per 30 days

# **12.96 min**

Illustrative independence model. Excludes coordinator failures, contention, retries and correlated outages.

Increasing the number of participants increases the transaction's dependency surface.

This is one reason why data locality and transaction-aware partitioning are important.

### **2.6 Two-phase commit message complexity**

For \\(n\\) participants, conventional two-phase commit involves approximately:

| Message                       | Count    |
| ----------------------------- | -------- |
| Prepare requests              | \\(n\\)  |
| Prepare votes                 | \\(n\\)  |
| Commit or abort notifications | \\(n\\)  |
| Final acknowledgments         | \\(n\\)  |
| Total                         | \\(4n\\) |

Thus:

\\[ M\_{2PC}=O(n) \\]

This excludes application reads, writes, retries, discovery, replication within participants and coordinator consensus traffic.

### **2.7 Commit latency model**

With parallel participant communication:

\\[ T\_{2PC}\approx T\_{prepare} +T\_{decision} +T\_{finalize} \\]

Where:

\\[ T\_{prepare}\approx \max_i(RTT_i+F\_{prepare,i}) \\]

\\[ T\_{finalize}\approx \max_i(RTT_i+F\_{commit,i}) \\]

Here \\(F\\) represents local persistence or replicated-state commitment costs.

### **Illustrative transaction latency budget**

Application processing

3 ms

Participant prepare

12 ms

Coordinator decision persistence

5 ms

Participant finalization

12 ms

Response processing

2 ms

Modeled end-to-end latency

# **34 ms**

Synthetic example, not a BankDDS benchmark.

Some protocols acknowledge the client after the authoritative decision is durable, before every participant finishes applying it. That optimization requires appropriate recovery and visibility guarantees.

### **2.8 Lock residence and throughput**

Using Little's Law:

\\[ L=\lambda W \\]

At 5,000 distributed transactions per second with an average prepared-state residence of 40 ms:

\\[ L=5000\times0.04=200 \\]

Approximately 200 transactions are concurrently prepared on average.

If residence increases to 2 seconds:

\\[ L=5000\times2=10000 \\]

The number of outstanding transactions increases fiftyfold.

This can create substantial lock contention, retained versions, transaction metadata and recovery work.

## **3. Internal architecture and two-phase commit**

### **3.1 Transaction coordinator architecture**

### **3.2 Phase 1 — Prepare**

The coordinator asks each participant whether it can commit its local branch.

The participant must:

1. Validate transaction identity and payload.
2. Execute or stage its local changes.
3. Check constraints and conflicts.
4. Acquire required locks or transaction intents.
5. Persist sufficient recovery information.
6. Return a YES vote only after satisfying the prepare contract.

A YES vote is a promise that the participant can subsequently commit, even after a supported crash-and-recovery sequence.

It must not simply mean that validation succeeded in volatile memory.

### **3.3 Phase 2 — Commit or abort**

If all required participants vote YES, the coordinator may persist COMMIT.

If any participant rejects the transaction, the coordinator must choose ABORT.

The authoritative decision is then communicated to participants.

The critical ordering is:

```plaintext
All required participants prepared
    → Authoritative decision persisted
    → Final decision communicated
    → Participant effects finalized
```

### **3.4 Coordinator state machine**

\#chatgpt-mermaid-\_r_2oj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2oj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2oj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2oj\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2oj\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2oj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2oj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2oj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2oj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2oj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2oj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2oj\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2oj\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2oj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2oj\_ p{margin:0;}#chatgpt-mermaid-\_r_2oj\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2oj\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2oj\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2oj\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2oj\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2oj\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_2oj\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_2oj\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_2oj\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_2oj\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2oj\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2oj\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_2oj\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_2oj\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2oj\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2oj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2oj\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2oj\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2oj\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_2oj\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2oj\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2oj\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_2oj\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_2oj\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2oj\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2oj\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2oj\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2oj\_ .cluster-label,#chatgpt-mermaid-\_r_2oj\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2oj\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2oj\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2oj\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2oj\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_2oj\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2oj\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_2oj\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2oj\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2oj\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_2oj\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_2oj\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_2oj\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2oj\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2oj\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_2oj\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_2oj\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_2oj\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2oj\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_2oj\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_2oj\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2oj\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2oj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2oj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2oj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2oj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2oj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2oj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2oj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2oj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2oj\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2oj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2oj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2oj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2oj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2oj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2oj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2oj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2oj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ACTIVEPREPARINGABORT_DECIDEDCOMMIT_DECIDEDCOMMITTINGABORTINGCOMMITTEDABORTEDAll required votes YESReject or authorized abort

`COMMIT_DECIDED` is not necessarily the same as `COMMITTED` across every physical participant.

The former establishes the authoritative outcome. The latter indicates that required finalization has completed.

### **3.5 Participant state machine**

\#chatgpt-mermaid-\_r_2ok\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2ok\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ok\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ok\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2ok\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ok\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2ok\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2ok\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2ok\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2ok\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2ok\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2ok\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ok\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ok\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2ok\_ p{margin:0;}#chatgpt-mermaid-\_r_2ok\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ok\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2ok\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2ok\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ok\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2ok\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_2ok\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_2ok\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_2ok\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_2ok\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2ok\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2ok\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_2ok\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_2ok\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2ok\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ok\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ok\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ok\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ok\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_2ok\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ok\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ok\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_2ok\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_2ok\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2ok\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2ok\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ok\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2ok\_ .cluster-label,#chatgpt-mermaid-\_r_2ok\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ok\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2ok\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2ok\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2ok\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_2ok\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2ok\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_2ok\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2ok\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2ok\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_2ok\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_2ok\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_2ok\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ok\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ok\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_2ok\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_2ok\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_2ok\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ok\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_2ok\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_2ok\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ok\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2ok\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2ok\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2ok\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2ok\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ok\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2ok\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2ok\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2ok\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ok\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2ok\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2ok\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ok\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2ok\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2ok\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ok\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2ok\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ok\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ACTIVEPREPAREDABORTEDCOMMITTEDDurable YESValidation failureAuthoritative COMMITAuthoritative ABORTOutcome unavailableDuplicate COMMITDuplicate ABORT

A prepared participant cannot safely interpret a timeout as permission to abort.

### **3.6 Durable transaction records**

A production coordinator typically requires records containing:

```json
{
  "transaction_id": "payment-2026-000123",
  "operation_digest": "canonical-payload-digest",
  "participants": [
    "accounts-shard-17",
    "accounts-shard-42"
  ],
  "coordinator_epoch": 19,
  "state": "COMMIT_DECIDED",
  "decision_version": 105420,
  "prepared_participants": [
    "accounts-shard-17",
    "accounts-shard-42"
  ],
  "finalized_participants": [
    "accounts-shard-17"
  ]
}
```

The transaction identifier, participant set and operation payload must remain stable across retries.

### **3.7 Two-phase commit optimizations**

| Optimization              | Principle                                                        |
| ------------------------- | ---------------------------------------------------------------- |
| One-phase commit          | Avoid prepare round when only one suitable resource participates |
| Read-only participant     | Release participant after read-only prepare response             |
| Presumed abort            | Reduce abort-path logging and acknowledgment overhead            |
| Presumed commit           | Optimize commitment-oriented recovery conventions                |
| Parallel prepare          | Prepare independent participants concurrently                    |
| Group commit              | Batch durable log persistence                                    |
| Asynchronous finalization | Return after durable decision under a suitable protocol          |

Presumed abort and presumed commit are complete protocol conventions. They are not permission to infer arbitrary outcomes from missing records.

## **4. Distributed isolation and concurrency control**

### **4.1 Atomicity does not imply serializability**

Suppose every transaction uses two-phase commit, but each participant independently schedules its local operations.

The global execution can still contain a dependency cycle.

```plaintext
Shard A orders T1 before T2.
Shard B orders T2 before T1.
```

The global serialization graph contains:

\\[ T_1\rightarrow T_2\rightarrow T_1 \\]

Each local schedule might appear valid while the combined schedule is not globally serializable.

### **4.2 Isolation models**

| Model                  | Guarantee                                                                                    |
| ---------------------- | -------------------------------------------------------------------------------------------- |
| Read committed         | Reads avoid uncommitted values under the engine's semantics                                  |
| Repeatable read        | Repeated reads receive stronger stability guarantees                                         |
| Snapshot isolation     | Transactions read a consistent snapshot; conflicting writes are controlled                   |
| Serializability        | Equivalent to some serial execution                                                          |
| Strict serializability | Serializability plus real-time ordering                                                      |
| External consistency   | Commonly used to describe transaction ordering consistent with externally observed real time |

Snapshot isolation can permit write skew.

Strict serializability is stronger than ordinary serializability because the serial order must respect nonoverlapping real-time operations.

### **4.3 Distributed write skew**

Two accounts jointly secure a financial obligation.

```plaintext
Account A balance: SGD 600
Account B balance: SGD 600

Required combined reserve: SGD 1,000
```

Two concurrent transactions independently read the same snapshot:

```plaintext
T1: Withdraw SGD 200 from A.
T2: Withdraw SGD 200 from B.
```

Each transaction observes a combined balance of SGD 1,200 and independently concludes that its withdrawal is safe.

Both modify different rows.

The final combined balance is SGD 800, violating the cross-account invariant.

Atomic commitment alone cannot prevent this anomaly.

Solutions include serializable transactions, locking a shared invariant record, predicate protection, exclusive aggregate ownership or an appropriate escrow protocol.

### **4.4 Distributed two-phase locking**

Two-phase locking (2PL) has two conceptual phases:

- Growing phase: acquire locks.
- Shrinking phase: release locks without acquiring new ones.

Strict 2PL retains exclusive locks until transaction completion.

Do not confuse 2PL with 2PC:

| Protocol | Responsibility      |
| -------- | ------------------- |
| 2PL      | Concurrency control |
| 2PC      | Atomic commitment   |

A distributed transaction system may use both.

### **4.5 Distributed deadlocks**

Neither local resource manager necessarily sees the entire cycle.

Distributed deadlock detection can use centralized wait-for graphs, hierarchical detectors, edge-chasing algorithms or transaction priority policies.

### **4.6 Deadlock prevention**

Two classical timestamp-based policies are:

| Policy     | Older transaction requests lock held by younger | Younger requests lock held by older |
| ---------- | ----------------------------------------------- | ----------------------------------- |
| Wait-die   | Wait                                            | Abort requester                     |
| Wound-wait | Abort younger holder                            | Wait                                |

A stable global resource acquisition order is another useful prevention technique.

However, a prepared transaction cannot be arbitrarily selected as a victim if its outcome has already been committed by the coordinator.

### **4.7 Optimistic versus pessimistic concurrency control**

| Dimension                  | Pessimistic                         | Optimistic                            |
| -------------------------- | ----------------------------------- | ------------------------------------- |
| Conflict handling          | Reserve or lock before modification | Validate before commit                |
| Low contention             | Lock overhead may dominate          | Often efficient                       |
| High contention            | Blocking and queueing               | Repeated aborts and retries           |
| Long transactions          | Extended lock residence             | Large validation sets                 |
| Distributed implementation | Lock coordination                   | Timestamp and validation coordination |

BankDDS v0.5 uses a deliberately conservative reservation model: one prepared transaction per participant account.

It does not implement general distributed serializable concurrency control.

## **5. Distributed timestamps, MVCC and transaction ordering**

### **5.1 Why wall-clock timestamps are insufficient**

Independent machine clocks can differ because of drift, synchronization delays, clock adjustments and infrastructure faults.

If two events receive timestamps:

```plaintext
Node A: 10:00:00.010
Node B: 10:00:00.005
```

Their timestamp order does not necessarily establish their actual causal or real-time order.

Distributed databases need an explicit timestamp model.

### **5.2 Timestamp mechanisms**

| Mechanism               | Primary purpose                                       |
| ----------------------- | ----------------------------------------------------- |
| Lamport clock           | Preserve causal ordering implication                  |
| Vector clock            | Detect causal ordering and concurrency                |
| Hybrid logical clock    | Combine physical-time proximity with logical ordering |
| Timestamp oracle        | Allocate globally ordered timestamps                  |
| TrueTime-style interval | Represent bounded physical-clock uncertainty          |
| Consensus log index     | Order operations within a replication group           |

The inherited BankDDS simulator already implements Lamport and vector clocks.

These are useful for event reasoning but are not, by themselves, distributed transaction isolation protocols.

### **5.3 Hybrid logical clocks**

A hybrid logical clock typically represents:

\\[ HLC=(l,c) \\]

Where \\(l\\) is a physical-time-related component and \\(c\\) is a logical counter.

On local events:

- Advance the physical component when physical time moves ahead.
- Otherwise increment the logical counter.

On message receipt:

- Incorporate the remote clock.
- Incorporate local physical time.
- Advance the logical counter appropriately.

HLCs help establish ordered timestamps without requiring a centralized timestamp allocation for every operation.

They do not eliminate the need for concurrency control or clock-offset policies.

### **5.4 Distributed MVCC**

A distributed MVCC system must coordinate:

- Read timestamps.
- Commit timestamps.
- Write intents.
- Transaction status.
- Conflict detection.
- Version garbage collection.
- Cross-partition visibility.

A common read timestamp across shards is insufficient unless every shard can serve a compatible snapshot at that timestamp.

### **5.5 Transaction intents**

An intent represents an unresolved modification associated with a transaction identity.

When a reader encounters an intent, the system may wait, push the conflicting transaction, resolve its status, read an older eligible version or restart the reader.

The exact behavior depends on the isolation protocol.

### **5.6 TrueTime and commit wait**

Google Spanner's TrueTime abstraction represents current time as an uncertainty interval:

\\[ TT.now()=[earliest,latest] \\]

A transaction chooses a suitable commit timestamp \\(s\\), then waits until:

\\[ TT.now().earliest>s \\]

This contributes to externally consistent ordering.

For a simplified uncertainty interval of width 8 ms, a timestamp selected near its upper boundary may require approximately 8 ms of commit wait, depending on elapsed processing time and uncertainty behavior.

Spanner combines timestamp uncertainty, replication, locking and distributed transaction coordination. Commit wait alone is not a complete transaction protocol.

### **5.7 Percolator-style transaction architecture**

Percolator uses distributed MVCC, a timestamp service and a primary/secondary lock mechanism.

\#chatgpt-mermaid-\_r_2pa\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2pa\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2pa\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2pa\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2pa\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pa\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2pa\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2pa\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2pa\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2pa\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2pa\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2pa\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pa\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pa\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2pa\_ p{margin:0;}#chatgpt-mermaid-\_r_2pa\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pa\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pa\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pa\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2pa\_ .label text,#chatgpt-mermaid-\_r_2pa\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pa\_ .node rect,#chatgpt-mermaid-\_r_2pa\_ .node circle,#chatgpt-mermaid-\_r_2pa\_ .node ellipse,#chatgpt-mermaid-\_r_2pa\_ .node polygon,#chatgpt-mermaid-\_r_2pa\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2pa\_ .rough-node .label text,#chatgpt-mermaid-\_r_2pa\_ .node .label text,#chatgpt-mermaid-\_r_2pa\_ .image-shape .label,#chatgpt-mermaid-\_r_2pa\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2pa\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2pa\_ .rough-node .label,#chatgpt-mermaid-\_r_2pa\_ .node .label,#chatgpt-mermaid-\_r_2pa\_ .image-shape .label,#chatgpt-mermaid-\_r_2pa\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2pa\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2pa\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pa\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pa\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2pa\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2pa\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2pa\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2pa\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2pa\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2pa\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2pa\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pa\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pa\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2pa\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pa\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2pa\_ .icon-shape,#chatgpt-mermaid-\_r_2pa\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2pa\_ .icon-shape p,#chatgpt-mermaid-\_r_2pa\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2pa\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2pa\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2pa\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2pa\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2pa\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2pa\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2pa\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2pa\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2pa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pa\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2pa\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2pa\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2pa\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pa\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2pa\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2pa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pa\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2pa\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2pa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pa\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2pa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pa\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2pa\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2pa\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2pa\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2pa\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2pa\_ .node rect,#chatgpt-mermaid-\_r_2pa\_ .node circle,#chatgpt-mermaid-\_r_2pa\_ .node ellipse,#chatgpt-mermaid-\_r_2pa\_ .node polygon,#chatgpt-mermaid-\_r_2pa\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2pa\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2pa\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2pa\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2pa\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pa\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Allocate start timestampRead snapshotPrewrite primary andsecondary keysAllocate commit timestampCommit primary keyResolve secondary keysTransaction completion

The primary transaction record helps resolve secondary locks when a client or coordinator fails.

TiKV builds distributed transactional capabilities on related concepts, with additional optimizations and protocol mechanisms.

## **6. Atomic commitment protocols and failure recovery**

### **6.1 Why two-phase commit can block**

Consider:

```plaintext
Participant A: PREPARED
Participant B: PREPARED
Coordinator: unavailable
```

Participant A cannot determine whether the coordinator:

- Persisted COMMIT.
- Persisted ABORT.
- Failed before recording either decision.

If A independently aborts, it might contradict a durable COMMIT.

If A independently commits, it might contradict a durable ABORT.

The safe response may therefore be to retain prepared state until authoritative evidence becomes available.

### **6.2 Failure timeline explorer**

### **Two-phase commit failure explorer**

Coordinator fails before prepare

Coordinator fails after participants prepare

Coordinator fails after durable COMMIT

Coordinator fails after one participant commits

Client loses final response

Coordinator

COMMIT persisted

Participant A

PREPARED

Participant B

PREPARED

Safe recovery action

Recover the durable COMMIT decision and retry finalization.

### **6.3 Coordinator recovery algorithm**

```plaintext
Recover transaction record
    |
    +-- Durable COMMIT
    |      Replay COMMIT to unresolved participants
    |
    +-- Durable ABORT
    |      Replay ABORT to unresolved participants
    |
    +-- No final decision
           Recover votes and authority
           Follow the protocol's permitted decision rule
```

An important distinction exists between an authoritative record proving that no decision was made and a coordinator that is merely unreachable.

### **6.4 Participant recovery algorithm**

```plaintext
Recover local transaction branch
    |
    +-- COMMITTED → Return existing result
    |
    +-- ABORTED   → Return existing result
    |
    +-- PREPARED
           Query authoritative transaction status
           |
           +-- COMMIT → Finalize exactly once locally
           +-- ABORT  → Release staged effects
           +-- Unknown → Retain prepared state
```

Recovery operations must be idempotent.

### **6.5 Three-phase commit**

Three-phase commit introduces an additional intermediate phase:

```plaintext
CanCommit?
    → PreCommit
    → DoCommit
```

Its objective is to reduce blocking under stronger assumptions about communication and failure detection.

However, unrestricted network partitions and asynchronous failures undermine those assumptions.

3PC should not be treated as a universally nonblocking replacement for 2PC.

### **6.6 Paxos Commit**

Paxos Commit uses consensus to establish participant preparation outcomes.

Rather than relying exclusively on one coordinator's volatile availability, it uses replicated agreement to improve the availability of commitment decisions.

Its key distinction is that consensus is incorporated into the atomic commitment protocol itself.

This still does not allow commitment when a required participant cannot validly prepare.

### **6.7 Consensus-backed coordinator**

\#chatgpt-mermaid-\_r_2pr\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2pr\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2pr\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2pr\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2pr\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pr\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2pr\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2pr\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2pr\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2pr\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2pr\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2pr\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pr\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pr\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2pr\_ p{margin:0;}#chatgpt-mermaid-\_r_2pr\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pr\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pr\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pr\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2pr\_ .label text,#chatgpt-mermaid-\_r_2pr\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pr\_ .node rect,#chatgpt-mermaid-\_r_2pr\_ .node circle,#chatgpt-mermaid-\_r_2pr\_ .node ellipse,#chatgpt-mermaid-\_r_2pr\_ .node polygon,#chatgpt-mermaid-\_r_2pr\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2pr\_ .rough-node .label text,#chatgpt-mermaid-\_r_2pr\_ .node .label text,#chatgpt-mermaid-\_r_2pr\_ .image-shape .label,#chatgpt-mermaid-\_r_2pr\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2pr\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2pr\_ .rough-node .label,#chatgpt-mermaid-\_r_2pr\_ .node .label,#chatgpt-mermaid-\_r_2pr\_ .image-shape .label,#chatgpt-mermaid-\_r_2pr\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2pr\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2pr\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pr\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pr\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2pr\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2pr\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2pr\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2pr\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2pr\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2pr\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2pr\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pr\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pr\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2pr\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pr\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2pr\_ .icon-shape,#chatgpt-mermaid-\_r_2pr\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2pr\_ .icon-shape p,#chatgpt-mermaid-\_r_2pr\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2pr\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2pr\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2pr\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2pr\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2pr\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2pr\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2pr\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2pr\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2pr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pr\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2pr\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2pr\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2pr\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pr\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2pr\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2pr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pr\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2pr\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2pr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pr\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2pr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pr\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2pr\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2pr\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2pr\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2pr\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2pr\_ .node rect,#chatgpt-mermaid-\_r_2pr\_ .node circle,#chatgpt-mermaid-\_r_2pr\_ .node ellipse,#chatgpt-mermaid-\_r_2pr\_ .node polygon,#chatgpt-mermaid-\_r_2pr\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2pr\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2pr\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2pr\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2pr\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pr\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transaction clientCoordinator leaderCoordinator replica 1Coordinator replica 2Participant AParticipant BShard A Raft groupShard B Raft group

A production implementation needs:

- Durable participant registration.
- Consensus-backed decision records.
- Coordinator leadership fencing.
- Recoverable participant votes.
- Durable transaction intents.
- Idempotent finalization.
- Decision garbage-collection rules.

Replicating the coordinator improves its failure tolerance. It does not remove participant unavailability or transaction contention.

### **6.8 Heuristic outcomes**

Some transaction managers support exceptional heuristic completion, where an administrator or participant makes a local outcome decision without the normal authoritative protocol.

Possible outcomes include heuristic commit, heuristic rollback, mixed outcome and hazard or uncertainty.

For banking transactions, heuristic completion must be treated as a high-risk exception requiring reconciliation, approval and retained evidence.

It is not routine timeout handling.

## **7. Cross-platform distributed transaction architecture**

### **7.1 Technology comparison**

| Technology     | Mechanism                                   | Architectural role                             |
| -------------- | ------------------------------------------- | ---------------------------------------------- |
| SQL Server     | MSDTC-supported distributed transactions    | Coordinated resource managers                  |
| PostgreSQL     | Prepared transactions                       | External 2PC coordinator integration           |
| MySQL InnoDB   | XA transactions                             | External XA transaction manager                |
| .NET           | `System.Transactions`                       | Application transaction coordination           |
| CockroachDB    | Distributed MVCC and transaction protocols  | Native distributed SQL                         |
| TiKV           | Percolator-derived transactions             | Distributed transactional KV                   |
| Google Spanner | Replication, 2PC and timestamp coordination | Globally distributed transactions              |
| Calvin         | Deterministic transaction ordering          | Preordered distributed execution               |
| Kafka          | Broker-scoped transactional processing      | Atomic Kafka operations within supported scope |
| Saga           | Compensating local transactions             | Long-running business workflows                |

### **7.2 XA architecture**

XA defines a standard interface between transaction managers and resource managers.

\#chatgpt-mermaid-\_r_2ps\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2ps\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ps\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ps\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2ps\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ps\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2ps\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2ps\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2ps\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2ps\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2ps\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2ps\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ps\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ps\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2ps\_ p{margin:0;}#chatgpt-mermaid-\_r_2ps\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ps\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ps\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ps\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2ps\_ .label text,#chatgpt-mermaid-\_r_2ps\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ps\_ .node rect,#chatgpt-mermaid-\_r_2ps\_ .node circle,#chatgpt-mermaid-\_r_2ps\_ .node ellipse,#chatgpt-mermaid-\_r_2ps\_ .node polygon,#chatgpt-mermaid-\_r_2ps\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2ps\_ .rough-node .label text,#chatgpt-mermaid-\_r_2ps\_ .node .label text,#chatgpt-mermaid-\_r_2ps\_ .image-shape .label,#chatgpt-mermaid-\_r_2ps\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2ps\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2ps\_ .rough-node .label,#chatgpt-mermaid-\_r_2ps\_ .node .label,#chatgpt-mermaid-\_r_2ps\_ .image-shape .label,#chatgpt-mermaid-\_r_2ps\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2ps\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2ps\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ps\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ps\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2ps\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2ps\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2ps\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ps\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ps\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2ps\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2ps\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ps\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ps\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2ps\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ps\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2ps\_ .icon-shape,#chatgpt-mermaid-\_r_2ps\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2ps\_ .icon-shape p,#chatgpt-mermaid-\_r_2ps\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2ps\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2ps\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ps\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2ps\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2ps\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2ps\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2ps\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2ps\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2ps\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2ps\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ps\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2ps\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2ps\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2ps\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2ps\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2ps\_ .node rect,#chatgpt-mermaid-\_r_2ps\_ .node circle,#chatgpt-mermaid-\_r_2ps\_ .node ellipse,#chatgpt-mermaid-\_r_2ps\_ .node polygon,#chatgpt-mermaid-\_r_2ps\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2ps\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2ps\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2ps\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2ps\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ps\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ApplicationTransaction managerXA resource manager AXA resource manager BDatabase ADatabase B

A global transaction identifier is associated with resource-specific branches.

The transaction manager coordinates start, end, prepare, commit, rollback and recovery operations.

XA support does not mean that every combination of drivers, databases, operating systems and cloud services interoperates automatically.

### **7.3 SQL Server distributed transactions**

A conceptual T-SQL example involving a configured linked server:

```sql
SET XACT_ABORT ON;

BEGIN TRY
    BEGIN DISTRIBUTED TRANSACTION;

    UPDATE dbo.Accounts
    SET BalanceMinorUnits = BalanceMinorUnits - 50000
    WHERE AccountId = 1001
      AND BalanceMinorUnits >= 50000;

    IF @@ROWCOUNT <> 1
        THROW 50001, 'Debit rejected', 1;

    UPDATE [BankShardB].[Banking].[dbo].[Accounts]
    SET BalanceMinorUnits = BalanceMinorUnits + 50000
    WHERE AccountId = 2001;

    IF @@ROWCOUNT <> 1
        THROW 50002, 'Credit account not found', 1;

    COMMIT TRANSACTION;
END TRY
BEGIN CATCH
    IF XACT_STATE() <> 0
        ROLLBACK TRANSACTION;

    THROW;
END CATCH;
```

This requires a supported distributed transaction environment, including appropriate MSDTC configuration, network access, provider capabilities and security settings.

It is not a complete payment implementation because it lacks durable operation identity, ledger posting and external settlement handling.

### **7.4 SQL Server diagnostics**

```sql
SELECT
    transaction_id,
    name,
    transaction_begin_time,
    transaction_type,
    transaction_state,
    transaction_uow
FROM sys.dm_tran_active_transactions
WHERE transaction_type = 4;
```

Inspect related locks:

```sql
SELECT
    request_session_id,
    resource_type,
    resource_description,
    request_mode,
    request_status,
    request_owner_type,
    request_owner_guid
FROM sys.dm_tran_locks;
```

An unresolved distributed transaction may hold locks independently of the original application session.

Operational resolution must use authoritative transaction outcome evidence.

### **7.5 PostgreSQL prepared transactions**

On participant A:

```sql
BEGIN;

UPDATE accounts
SET balance_minor_units =
    balance_minor_units - 50000
WHERE account_id = 1001
  AND balance_minor_units >= 50000;

-- External coordinator verifies affected row count.

PREPARE TRANSACTION 'payment-49-A';
```

On participant B:

```sql
BEGIN;

UPDATE accounts
SET balance_minor_units =
    balance_minor_units + 50000
WHERE account_id = 2001;

-- External coordinator verifies affected row count.

PREPARE TRANSACTION 'payment-49-B';
```

After both participants have prepared and the coordinator has durably established COMMIT:

```sql
COMMIT PREPARED 'payment-49-A';
```

```sql
COMMIT PREPARED 'payment-49-B';
```

If the authoritative decision is ABORT, use `ROLLBACK PREPARED` instead.

PostgreSQL does not automatically coordinate these two independent transactions. The external transaction manager is responsible for the global outcome.

### **7.6 PostgreSQL monitoring**

```sql
SELECT
    transaction,
    gid,
    prepared,
    owner,
    database,
    clock_timestamp() - prepared AS prepared_age
FROM pg_prepared_xacts
ORDER BY prepared;
```

Prepared transactions can retain locks and impede cleanup of old transaction state.

The `max_prepared_transactions` setting must be configured appropriately. Long-lived prepared transactions require explicit monitoring and recovery procedures.

### **7.7 MySQL XA transactions**

Participant A:

```sql
XA START 'payment-49', 'A', 1;

UPDATE accounts
SET balance_minor_units =
    balance_minor_units - 50000
WHERE account_id = 1001
  AND balance_minor_units >= 50000;

XA END 'payment-49', 'A', 1;

XA PREPARE 'payment-49', 'A', 1;
```

Participant B follows the corresponding credit branch.

After the coordinator persists COMMIT:

```sql
XA COMMIT 'payment-49', 'A', 1;
```

Inspect unresolved prepared XA transactions:

```sql
XA RECOVER CONVERT XID;
```

The coordinator must validate local statement outcomes before requesting prepare.

MySQL's internal coordination between InnoDB redo and binary logging is related to atomic commitment, but it is distinct from an application-managed distributed XA transaction.

### **7.8 C# and System.Transactions**

```csharp
using System.Data;
using System.Transactions;
using Microsoft.Data.SqlClient;

public static async Task TransferAsync(
    string sourceConnection,
    string targetConnection,
    long sourceAccount,
    long targetAccount,
    long amountMinorUnits,
    CancellationToken cancellationToken)
{
    if (amountMinorUnits <= 0)
        throw new ArgumentOutOfRangeException(
            nameof(amountMinorUnits));

    var options = new TransactionOptions
    {
        IsolationLevel =
            System.Transactions.IsolationLevel.Serializable,
        Timeout = TimeSpan.FromSeconds(15)
    };

    using var scope = new TransactionScope(
        TransactionScopeOption.Required,
        options,
        TransactionScopeAsyncFlowOption.Enabled);

    await using var source =
        new SqlConnection(sourceConnection);

    await using var target =
        new SqlConnection(targetConnection);

    await source.OpenAsync(cancellationToken);
    await target.OpenAsync(cancellationToken);

    await using var debit = source.CreateCommand();

    debit.CommandText = """
        UPDATE dbo.Accounts
        SET BalanceMinorUnits = BalanceMinorUnits - @amount
        WHERE AccountId = @id
          AND BalanceMinorUnits >= @amount;
        """;

    debit.Parameters.Add(
        "@amount", SqlDbType.BigInt).Value = amountMinorUnits;

    debit.Parameters.Add(
        "@id", SqlDbType.BigInt).Value = sourceAccount;

    if (await debit.ExecuteNonQueryAsync(
        cancellationToken) != 1)
        throw new InvalidOperationException("Debit rejected");

    await using var credit = target.CreateCommand();

    credit.CommandText = """
        UPDATE dbo.Accounts
        SET BalanceMinorUnits = BalanceMinorUnits + @amount
        WHERE AccountId = @id;
        """;

    credit.Parameters.Add(
        "@amount", SqlDbType.BigInt).Value = amountMinorUnits;

    credit.Parameters.Add(
        "@id", SqlDbType.BigInt).Value = targetAccount;

    if (await credit.ExecuteNonQueryAsync(
        cancellationToken) != 1)
        throw new InvalidOperationException("Credit rejected");

    scope.Complete();
}
```

Important implementation considerations:

- Opening multiple enlisted connections can promote a local transaction to a distributed transaction.
- `Complete()` indicates successful scope completion; actual transaction completion occurs as the scope is disposed.
- An exception or lost connection during completion may leave the application uncertain about the outcome.
- Distributed transaction support depends on the operating system, .NET runtime, provider and database configuration.
- Do not assume this MSDTC-oriented example works on macOS or Linux.

The C# example was not compiled or executed during this lesson.

### **7.9 Azure platform considerations**

| Service                    | Engineering consideration                                                                  |
| -------------------------- | ------------------------------------------------------------------------------------------ |
| Azure SQL Database         | Supported elastic/distributed transaction capabilities have specific scope and limitations |
| Azure SQL Managed Instance | Distributed transaction capabilities depend on configuration and supported topology        |
| Azure PostgreSQL           | Verify prepared-transaction settings and managed-service restrictions                      |
| Azure MySQL                | Verify XA support and operational constraints                                              |
| Azure Service Bus          | Messaging transactions do not automatically include arbitrary database transactions        |
| Azure Cosmos DB            | Transactional batch operations are generally scoped to a logical partition                 |

Cloud services often deliberately constrain distributed transaction scope.

This makes aggregate ownership, partition-local transactions, outbox patterns and business workflow coordination especially important.

## **8. Modern distributed transaction engines**

### **8.1 CockroachDB**

CockroachDB combines distributed SQL, replicated ranges, MVCC, transaction metadata, intents and distributed concurrency control.

A conceptual transaction path is:

```plaintext
SQL transaction
    → Distributed key-value requests
    → Transaction intents across ranges
    → Replicated transaction status
    → Commit protocol
    → Intent resolution
```

Each range has its own replication group.

Modern commit optimizations can reduce coordination overhead under suitable conditions, but their correctness depends on transaction metadata and replicated intent guarantees.

### **8.2 TiKV and Percolator**

The primary key's transaction status provides an authoritative recovery reference for resolving secondary locks.

A secondary lock cannot be safely discarded merely because it is old.

### **8.3 Google Spanner**

Spanner combines:

- Partitioned data.
- Consensus-replicated groups.
- Distributed transaction coordination.
- Timestamp assignment.
- Clock uncertainty management.
- Commit wait.
- MVCC snapshots.

A cross-group read-write transaction requires coordination above the individual consensus groups.

This is the architectural relationship between Lessons 47, 48 and 49.

### **8.4 Calvin and deterministic transactions**

Calvin explores an alternative approach: establish a deterministic transaction order before execution.

\#chatgpt-mermaid-\_r_2rt\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2rt\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2rt\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2rt\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2rt\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rt\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2rt\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2rt\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2rt\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2rt\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2rt\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2rt\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rt\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rt\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2rt\_ p{margin:0;}#chatgpt-mermaid-\_r_2rt\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rt\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rt\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rt\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2rt\_ .label text,#chatgpt-mermaid-\_r_2rt\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rt\_ .node rect,#chatgpt-mermaid-\_r_2rt\_ .node circle,#chatgpt-mermaid-\_r_2rt\_ .node ellipse,#chatgpt-mermaid-\_r_2rt\_ .node polygon,#chatgpt-mermaid-\_r_2rt\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2rt\_ .rough-node .label text,#chatgpt-mermaid-\_r_2rt\_ .node .label text,#chatgpt-mermaid-\_r_2rt\_ .image-shape .label,#chatgpt-mermaid-\_r_2rt\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2rt\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2rt\_ .rough-node .label,#chatgpt-mermaid-\_r_2rt\_ .node .label,#chatgpt-mermaid-\_r_2rt\_ .image-shape .label,#chatgpt-mermaid-\_r_2rt\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2rt\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2rt\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rt\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rt\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2rt\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2rt\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2rt\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2rt\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2rt\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2rt\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2rt\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rt\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rt\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2rt\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rt\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2rt\_ .icon-shape,#chatgpt-mermaid-\_r_2rt\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2rt\_ .icon-shape p,#chatgpt-mermaid-\_r_2rt\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2rt\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2rt\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2rt\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2rt\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2rt\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2rt\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2rt\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2rt\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2rt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rt\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2rt\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2rt\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2rt\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rt\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2rt\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2rt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rt\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2rt\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2rt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rt\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2rt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rt\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2rt\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2rt\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2rt\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2rt\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2rt\_ .node rect,#chatgpt-mermaid-\_r_2rt\_ .node circle,#chatgpt-mermaid-\_r_2rt\_ .node ellipse,#chatgpt-mermaid-\_r_2rt\_ .node polygon,#chatgpt-mermaid-\_r_2rt\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2rt\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2rt\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2rt\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2rt\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rt\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incoming transactionsSequencerReplicated transaction orderDeterministic schedulerPartition execution

If the necessary read/write sets and execution ordering are established appropriately, the system can reduce some runtime coordination costs.

Trade-offs include sequencing infrastructure, handling data-dependent access patterns and the need for deterministic execution.

### **8.5 Architecture decision matrix**

| Architecture               | Main strength                                  | Main cost                                       |
| -------------------------- | ---------------------------------------------- | ----------------------------------------------- |
| External XA/2PC            | Integrates independent resource managers       | Blocking and operational complexity             |
| Replicated 2PC coordinator | Improved decision availability                 | Additional consensus overhead                   |
| Percolator-style           | Distributed MVCC and recoverable intents       | Timestamp and lock-resolution complexity        |
| Spanner-style              | Externally consistent distributed transactions | Geographic coordination and time infrastructure |
| Deterministic execution    | Reduced runtime ordering uncertainty           | Sequencing and workload constraints             |
| Partition-local ACID       | Low coordination cost                          | Requires suitable data ownership                |

## **9. Sagas, compensation and asynchronous business workflows**

### **9.1 Distributed transaction versus distributed workflow**

Not every multi-service business operation should use a globally atomic database transaction.

Consider an international payment:

```plaintext
Validate customer
    → Reserve funds
    → Perform compliance checks
    → Submit settlement instruction
    → Await external confirmation
    → Finalize accounting
```

This workflow may take minutes or hours.

Holding database locks throughout that process is generally inappropriate.

### **9.2 Saga orchestration**

A saga orchestrator persists workflow progress and determines the next action.

Each step is normally a separate local transaction.

### **9.3 Saga choreography**

In choreography, services react to events rather than receiving all commands from one central orchestrator.

```plaintext
PaymentRequested
    → FundsReserved
    → ComplianceApproved
    → SettlementSubmitted
    → SettlementConfirmed
```

Advantages include loose coupling and independent service ownership.

Challenges include hidden dependencies, event cycles, difficult end-to-end visibility and complex compensation behavior.

### **9.4 Compensation is not rollback**

| Rollback                                                 | Compensation                                    |
| -------------------------------------------------------- | ----------------------------------------------- |
| Removes uncommitted transactional effects                | Creates a new business effect                   |
| Normally not externally visible as a committed operation | Original operation remains historically visible |
| Controlled by database transaction manager               | Controlled by business rules                    |
| Releases transaction resources                           | May require external approval or settlement     |

A financial reversal must generally retain the original posting and create linked correcting entries.

Deleting the original committed journal record is not an acceptable substitute.

### **9.5 Transactional outbox**

```sql
BEGIN TRANSACTION;

INSERT INTO Payments (
    PaymentId,
    AmountMinorUnits,
    Currency,
    Status
)
VALUES (
    @PaymentId,
    @Amount,
    @Currency,
    'Accepted'
);

INSERT INTO Outbox (
    EventId,
    AggregateId,
    EventType,
    Payload
)
VALUES (
    @EventId,
    @PaymentId,
    'PaymentAccepted',
    @Payload
);

COMMIT TRANSACTION;
```

The payment and outbox event are persisted atomically in the same local transaction.

A separate publisher sends the event.

Duplicate publication remains possible if the publisher crashes after sending but before recording delivery.

### **9.6 Transactional inbox**

The consumer records a stable event identity and applies the corresponding local business effect in the same transaction.

```plaintext
Begin local transaction
    → Check or insert unique event identity
    → Apply business effect if new
    → Commit
    → Acknowledge message
```

A repeated delivery must not create a repeated financial effect.

### **9.7 Try-Confirm-Cancel**

TCC is an explicit reservation-oriented business protocol.

| Phase   | Banking example                            |
| ------- | ------------------------------------------ |
| Try     | Reserve available funds                    |
| Confirm | Convert reservation into a finalized debit |
| Cancel  | Release reservation                        |

TCC requires durable reservation identities, idempotent confirm/cancel operations, expiration semantics and protection against late or conflicting messages.

It is not automatically equivalent to distributed database ACID.

### **9.8 Escrow techniques**

Escrow can distribute limited rights to modify a constrained resource.

Suppose an account has SGD 1,000 of spendable capacity.

```plaintext
Region A allocation: SGD 600
Region B allocation: SGD 400
```

Each region can authorize withdrawals within its assigned rights without coordinating every individual withdrawal.

The invariant is:

\\[ \sum_i Rights_i\le AvailableFunds \\]

Rights transfer and replenishment require their own correctness protocol.

Escrow is valuable for specific bounded-resource invariants, not arbitrary distributed transactions.

### **9.9 Selecting the appropriate pattern**

| Requirement                                 | Preferred approach               |
| ------------------------------------------- | -------------------------------- |
| Immediate atomic cross-shard ledger posting | Distributed ACID transaction     |
| Single aggregate modification               | Local ACID                       |
| Database update plus event publication      | Transactional outbox             |
| Duplicate event protection                  | Transactional inbox              |
| Long-running external settlement            | Saga or durable workflow         |
| Temporary funds reservation                 | TCC                              |
| Distributed bounded spending rights         | Escrow                           |
| Correction of committed accounting entry    | Compensating journal transaction |

## **10. Source-code investigation**

### **10.1 Representative source map**

| Engine       | Source area                             | Investigation target                |
| ------------ | --------------------------------------- | ----------------------------------- |
| PostgreSQL   | `src/backend/access/transam/twophase.c` | Prepared transaction lifecycle      |
| PostgreSQL   | `src/backend/access/transam/xact.c`     | Transaction state and completion    |
| PostgreSQL   | `src/backend/storage/lmgr/`             | Lock management                     |
| PostgreSQL   | `src/backend/access/transam/xlog.c`     | WAL persistence                     |
| MySQL        | `sql/xa/` and XA-related SQL files      | XA transaction coordination         |
| MySQL        | `storage/innobase/trx/`                 | InnoDB transaction internals        |
| MySQL        | `sql/binlog.cc`                         | Binary-log transaction coordination |
| CockroachDB  | `pkg/kv/kvclient/kvcoord/`              | Transaction coordination            |
| CockroachDB  | `pkg/kv/kvserver/`                      | Replicated KV execution             |
| CockroachDB  | `pkg/storage/`                          | MVCC storage                        |
| TiKV         | `src/storage/txn/`                      | Transaction processing              |
| TiKV         | `components/raftstore/`                 | Replicated regions                  |
| TiKV         | `src/storage/mvcc/`                     | MVCC implementation                 |
| .NET Runtime | `System.Transactions.Local`             | Transaction scope and enlistment    |

These are representative source investigation entry points. Exact file layouts and implementation details vary by release.

### **10.2 PostgreSQL prepared transaction investigation**

A useful source-reading sequence is:

```plaintext
PREPARE TRANSACTION command
    → Transaction manager
    → Two-phase state serialization
    → WAL and durable recovery information
    → Prepared transaction registration
    → Crash recovery
    → COMMIT PREPARED / ROLLBACK PREPARED
```

Focus on how transaction identity, locks and recovery information survive the original session.

### **10.3 MySQL investigation**

Trace the relationship between:

```plaintext
SQL XA command
    → XA transaction state
    → Storage-engine prepare
    → Transaction coordinator
    → Binary-log coordination
    → Commit or rollback
    → Recovery
```

Distinguish externally coordinated XA transactions from internal storage-engine and binary-log coordination.

### **10.4 Distributed engine investigation**

For CockroachDB or TiKV, investigate:

- How a transaction receives its identity and timestamp.
- How transaction intents are stored.
- How intents become replicated.
- How authoritative transaction status is established.
- How conflicting readers resolve intents.
- How transaction records are garbage-collected.
- How failed coordinators are recovered.

No upstream repository was checked out or executed in this lesson. SQL Server internal source code is proprietary; its behavior must be investigated through supported diagnostic interfaces and documentation.

## **11. Build from scratch — BankDDS v0.5**

### **11.1 Actual implementation deliverable**

**BankDDS v0.5 — Distributed Transactions**

Built from the actual BankDDS v0.4 archive

Download complete BankDDS v0.5 package

Complete regression suite

# **64 / 64**

Actual test execution time

# **0.625 s**

Inherited tests passed

# **49**

New tests passed

# **15**

All 16 inherited files preserved byte-for-byte

SQLite-backed coordinator and participant journals

ZIP integrity verified

Unlike the previous in-memory replication milestone, BankDDS v0.5 introduces actual local persistent transaction storage.

The implementation uses separate SQLite database files for the coordinator and each participant.

It integrates the inherited deterministic network's online and partition state to simulate participant and coordinator availability.

### **11.2 Inherited module review**

I extracted the actual `bankdds_v04.zip` and inspected its four implementation modules.

| Module           | Existing capability                                               | Limitation relevant to Lesson 49                               |
| ---------------- | ----------------------------------------------------------------- | -------------------------------------------------------------- |
| `simulator.py`   | Deterministic network, clocks, partitions, duplicate delivery     | No real transport or durable node state                        |
| `consistency.py` | Multi-value register, session guarantees, bounded history checker | No general multi-key transactional isolation                   |
| `raft.py`        | Fixed-membership consensus and replicated integer commands        | No durable disk log or financial command state machine         |
| `replication.py` | Committed-prefix projections and snapshot validation              | No transaction intents or voting-replica snapshot installation |

The inherited Raft implementation accepts integer commands. A genuine Raft-backed transaction coordinator would require a richer command representation, durable recovery and authoritative state-machine application.

Encoding transaction decisions as arbitrary integers without durably binding the transaction payload would introduce unsafe assumptions.

### **11.3 Implementation decision**

For this milestone, I chose to implement:

- Actual local SQLite transaction journals.
- Independent participant databases.
- Durable prepare records.
- Stable coordinator decisions.
- Idempotent participant finalization.
- Account-level reservations.
- Operation identity and payload conflict detection.
- Recovery after database connection closure and reopening.
- Simulated partitions using the inherited network.

I did not modify the inherited Raft protocol or claim that the SQLite coordinator is replicated.

This decision prioritizes meaningful transaction recovery over a superficial consensus integration.

### **11.4 Actual implementation architecture**

The network layer is used for reachability checks. The new transaction messages are direct Python calls, not messages delivered through the simulator's asynchronous queue.

### **11.5 Package structure**

```plaintext
bankdds_v05/
├── simulator.py
├── consistency.py
├── raft.py
├── replication.py
├── transactions.py             NEW
├── test_simulator.py
├── test_consistency.py
├── test_raft.py
├── test_replication.py
├── test_transactions.py        NEW
├── README.md
├── README-v01.md
├── README-v03.md
├── README-v04.md
├── README-v05.md               NEW
├── regression-v01.txt
├── regression.txt
├── regression-v03.txt
├── regression-v04.txt
└── regression-v05.txt          NEW
```

All 16 inherited archive files remain unchanged.

### **11.6 Persistent storage design**

Each participant maintains two SQLite tables:

```sql
CREATE TABLE account (
    id INTEGER PRIMARY KEY CHECK(id = 1),
    balance INTEGER NOT NULL CHECK(balance >= 0)
);

CREATE TABLE branch (
    tx TEXT PRIMARY KEY,
    delta INTEGER NOT NULL,
    state TEXT NOT NULL
);
```

The coordinator maintains:

```sql
CREATE TABLE tx (
    id TEXT PRIMARY KEY,
    payload TEXT NOT NULL,
    decision TEXT NOT NULL
);
```

The implementation enables:

```python
self.db.execute('PRAGMA synchronous=FULL')
```

SQLite transactions provide actual local atomicity and persistence under the filesystem and SQLite durability assumptions.

This is materially stronger than merely retaining Python objects after a simulated crash.

It is not equivalent to independent machine-level durable storage or replicated disaster recovery.

### **11.7 Transaction identity**

The actual coordinator canonicalizes a transfer into a participant-to-delta mapping:

```python
payload = json.dumps(
    {source: -amount, target: amount},
    sort_keys=True
)
```

For example:

```json
{
  "A": -50000,
  "B": 50000
}
```

The transaction ID identifies the complete payload.

The implementation inserts the operation only if it does not already exist:

```python
with self.db:
    self.db.execute(
        'INSERT OR IGNORE INTO tx VALUES (?,?,?)',
        (tx, payload, 'PENDING')
    )

    if self.record(tx)[0] != json.loads(payload):
        raise ValueError('operation conflict')
```

A repeated operation with the same payload is accepted as a retry.

A repeated operation ID with a different payload is rejected.

### **11.8 Actual participant prepare implementation**

```python
def prepare(self, tx, delta):
    with self.db:
        self.db.execute('BEGIN IMMEDIATE')

        old = self.branch(tx)

        if old:
            if old[0] != delta:
                raise ValueError('branch conflict')

            return old[1] in (
                'PREPARED',
                'COMMITTED'
            )

        busy = self.db.execute(
            "SELECT 1 FROM branch "
            "WHERE state='PREPARED'"
        ).fetchone()

        yes = (
            not busy
            and 0 <= self.balance() + delta <= 2**63 - 1
        )

        self.db.execute(
            'INSERT INTO branch VALUES (?,?,?)',
            (
                tx,
                delta,
                'PREPARED' if yes else 'ABORTED'
            )
        )

        return yes
```

This implementation:

- Uses a local SQLite transaction for prepare validation.
- Detects conflicting transaction payloads.
- Prevents another transaction from preparing against an already reserved account.
- Rejects insufficient funds.
- Checks the supported integer range.
- Persists the prepare or rejection record before returning.

The balance is not changed during prepare.

The durable branch record acts as an educational logical reservation. It is not a native distributed SQLite prepared transaction.

### **11.9 Actual coordinator decision implementation**

```python
def decide(self, tx):
    if not self.net.nodes['coordinator'].online:
        raise Unavailable('coordinator')

    branches, decision = self.record(tx)

    if decision != 'PENDING':
        return decision

    decision = 'COMMIT'

    for n, d in branches.items():
        self.reachable(n)

        if not self.parts[n].prepare(tx, d):
            decision = 'ABORT'
            break

    with self.db:
        self.db.execute(
            "UPDATE tx SET decision=? "
            "WHERE id=? AND decision='PENDING'",
            (decision, tx)
        )

    return self.record(tx)[1]
```

A COMMIT decision is persisted only after all required prepare calls return successfully.

If communication fails before that point, the transaction remains PENDING and may have unresolved prepared branches.

The coordinator can subsequently resume preparation or establish an authorized abort under the single-driver model.

### **11.10 Actual participant finalization**

```python
def finish(self, tx, delta, decision):
    if decision not in ('COMMIT', 'ABORT'):
        raise ValueError('decision')

    final = (
        'COMMITTED'
        if decision == 'COMMIT'
        else 'ABORTED'
    )

    with self.db:
        self.db.execute('BEGIN IMMEDIATE')

        old = self.branch(tx)

        if old and old[0] != delta:
            raise ValueError('branch conflict')

        if old and old[1] == final:
            return

        if decision == 'COMMIT':
            if old != (delta, 'PREPARED'):
                raise ValueError('not prepared')

            self.db.execute(
                'UPDATE account SET balance=balance+?',
                (delta,)
            )

        elif old and old[1] == 'COMMITTED':
            raise ValueError('already committed')

        self.db.execute(
            'INSERT INTO branch VALUES (?,?,?) '
            'ON CONFLICT(tx) DO UPDATE '
            'SET state=excluded.state',
            (tx, delta, final)
        )
```

The local balance modification and branch completion record are committed in the same SQLite transaction.

If the same COMMIT is delivered again, the branch's terminal state prevents the balance from being changed a second time.

### **11.11 Recovery and bounded finalization**

```python
def resolve(self, tx, limit=None):
    branches, decision = self.record(tx)

    if decision == 'PENDING':
        raise Unavailable('unknown decision')

    for n, d in list(branches.items())[:limit]:
        self.reachable(n)
        self.parts[n].finish(tx, d, decision)

    return self.status(tx)
```

The optional limit enables controlled partial-finalization experiments.

For example:

```python
coordinator.resolve("payment-49", limit=1)
```

This can finalize one participant while leaving the other prepared.

Subsequent calls replay the same authoritative decision.

### **11.12 Actual state representation**

| Coordinator decision | Participant state            | Derived transaction status |
| -------------------- | ---------------------------- | -------------------------- |
| PENDING              | Missing or prepared          | PENDING                    |
| COMMIT               | Some participants unresolved | COMMIT_PENDING             |
| COMMIT               | All participants committed   | COMMITTED                  |
| ABORT                | Some participants unresolved | ABORT_PENDING              |
| ABORT                | All participants aborted     | ABORTED                    |

The implementation intentionally separates the authoritative decision from physical completion.

### **11.13 Important isolation limitation**

Suppose the debit has been finalized but the credit has not:

```plaintext
Account A: 500
Account B: 200
Physical total: 700
Authoritative decision: COMMIT
```

After recovery:

```plaintext
Account A: 500
Account B: 700
Physical total: 1,200
```

BankDDS v0.5 can expose the intermediate physical state through direct balance reads.

Therefore, it demonstrates durable decision recovery and eventual completion, but **does not provide globally atomic read visibility or full distributed ACID isolation**.

A production distributed transaction engine needs intent-aware reads, coordinated snapshots, locking or another mechanism that prevents invalid intermediate observations.

### **11.14 Actual audit capability**

The coordinator's `audit()` method reports:

```python
{
    "pending": [...],
    "total": 1200,
    "balanced": True,
    "journal": [
        ("payment-49", "A", -500),
        ("payment-49", "B", 500)
    ]
}
```

The audit checks unresolved transactions, aggregate balance conservation and nonnegative balances.

Its journal is derived from coordinator decisions.

It is not an independently persisted double-entry ledger, and it does not prove acknowledged-payment completeness or external settlement correctness.

### **11.15 Running BankDDS v0.5**

```bash
unzip bankdds_v05.zip -d bankdds_v05

cd bankdds_v05

python3 -m unittest -v
```

Python 3.10 or later is required. The implementation uses only the Python standard library.

Individual deliverables:

| File                 | Purpose                                           |
| -------------------- | ------------------------------------------------- |
| transactions.py      | Actual coordinator and participant implementation |
| test_transactions.py | Fifteen new executable tests                      |
| README-v05.md        | Usage and implementation limitations              |
| regression-v05.txt   | Complete actual regression evidence               |

## **12. Practical implementation laboratories**

### **12.1 Laboratory A — Successful cross-participant transfer**

Create a file named `lab_transfer.py` in the extracted package:

```python
from pathlib import Path
from tempfile import TemporaryDirectory

from simulator import Network
from transactions import Coordinator, Participant

with TemporaryDirectory() as directory:
    root = Path(directory)

    network = Network([
        "coordinator",
        "A",
        "B"
    ])

    participants = {
        "A": Participant(root / "A.sqlite", 100000),
        "B": Participant(root / "B.sqlite", 20000)
    }

    coordinator = Coordinator(
        root / "coordinator.sqlite",
        participants,
        network
    )

    coordinator.start(
        "payment-49",
        "A",
        "B",
        50000
    )

    print(coordinator.decide("payment-49"))
    print(coordinator.resolve("payment-49"))

    print("A:", participants["A"].balance())
    print("B:", participants["B"].balance())

    print(coordinator.audit(120000))

    coordinator.db.close()

    for participant in participants.values():
        participant.db.close()
```

Expected output:

```plaintext
COMMIT
COMMITTED
A: 50000
B: 70000
```

The audit should report total balance `120000`, no pending transactions and `balanced=True`.

Equivalent behavior was executed in the regression suite.

### **12.2 Laboratory B — Insufficient funds**

Change the transfer amount to:

```python
coordinator.start(
    "payment-insufficient",
    "A",
    "B",
    150000
)
```

Expected decision:

```plaintext
ABORT
```

Finalization releases or records aborted branches without changing either balance.

### **12.3 Laboratory C — Duplicate operation identity**

```python
coordinator.start("payment-49", "A", "B", 50000)
coordinator.decide("payment-49")
coordinator.resolve("payment-49")

# Retry exactly the same operation.
coordinator.start("payment-49", "A", "B", 50000)
coordinator.decide("payment-49")
coordinator.resolve("payment-49")
```

The second invocation does not debit the account again.

If the repeated operation changes the amount:

```python
coordinator.start("payment-49", "A", "B", 10000)
```

The coordinator raises:

```plaintext
ValueError: operation conflict
```

### **12.4 Laboratory D — Partition during prepare**

```python
from transactions import Unavailable

coordinator.start("payment-49", "A", "B", 50000)

network.partition("coordinator", "B")

try:
    coordinator.decide("payment-49")
except Unavailable:
    print("Outcome not established")

print(participants["A"].branch("payment-49"))
```

Expected branch state:

```python
(-50000, "PREPARED")
```

Heal the partition:

```python
network.heal("coordinator", "B")

coordinator.decide("payment-49")
coordinator.resolve("payment-49")
```

The original operation completes without duplicating the prepared debit.

### **12.5 Laboratory E — Partial finalization**

### **Cross-shard transfer state simulation**

Illustrative visualization of the implemented recovery behavior

InitialPreparedPartialRecovered

Shard A

# **SGD 1,000**

No branch

Shard B

# **SGD 200**

No branch

Coordinator decision

**PENDING**

Physical balance total

## **SGD 1,200**

Actual experiment:

```python
coordinator.start("payment-49", "A", "B", 50000)
coordinator.decide("payment-49")

print(coordinator.resolve("payment-49", limit=1))
print(coordinator.audit(120000))

print(coordinator.resolve("payment-49"))
print(coordinator.audit(120000))
```

Expected status progression:

```plaintext
COMMIT_PENDING
COMMITTED
```

### **12.6 Laboratory F — Persistent coordinator recovery**

After persisting COMMIT and finalizing only one participant:

```python
coordinator.db.close()

for participant in participants.values():
    participant.db.close()
```

Reopen the existing files:

```python
participants = {
    "A": Participant(root / "A.sqlite"),
    "B": Participant(root / "B.sqlite")
}

coordinator = Coordinator(
    root / "coordinator.sqlite",
    participants,
    network
)

print(coordinator.resolve("payment-49"))
```

The persisted decision and participant branch records allow finalization to resume.

The actual tests close and reopen SQLite connections. They do not simulate abrupt operating-system termination or power loss.

### **12.7 Actual regression results**

# **64 tests passed**

Actual complete regression execution

49 inherited tests15 new tests

test_commit

Successful transfer and balance conservation

PASS

test_insufficient

Reject insufficient funds

PASS

test_duplicate

Prevent duplicate financial effects

PASS

test_conflict

Reject operation identity reuse with changed payload

PASS

test_partition_prepare

Recover partially prepared transaction after partition

PASS

test_pending_abort

Abort unresolved preparation safely in the single-driver model

PASS

test_partial_commit

Detect incomplete finalization and recover

PASS

test_reopen

Recover durable COMMIT after reopening journals

PASS

test_prepared_reopen

Recover persisted prepare state

PASS

test_lock

Reject competing reservation

PASS

test_unknown

Prevent finalization without a known decision

PASS

test_stable_decision

Prevent changing COMMIT into ABORT

PASS

test_coordinator_crash

Resume after simulated coordinator outage

PASS

test_invalid

Reject invalid transfer amounts

PASS

test_unprepared_commit

Reject commitment of an unprepared branch

PASS

Actual terminal output from the final regression run:

```plaintext
----------------------------------------------------------------------
Ran 64 tests in 0.625s

OK
```

The measured time is the local regression execution duration, including SQLite operations. It is not a distributed transaction performance benchmark.

### **12.8 Implementation capability assessment**

| Capability                           | Status          |
| ------------------------------------ | --------------- |
| Independent participant storage      | Implemented     |
| Persistent coordinator decisions     | Implemented     |
| Persistent prepare records           | Implemented     |
| Local atomic balance modification    | Implemented     |
| Stable operation identity            | Implemented     |
| Payload conflict detection           | Implemented     |
| Idempotent commit and abort          | Implemented     |
| Account reservation                  | Implemented     |
| Simulated network partition          | Implemented     |
| Connection-reopen recovery           | Tested          |
| Quiescent balance conservation       | Tested          |
| Actual network RPC                   | Not implemented |
| Raft-backed transaction coordinator  | Not implemented |
| Distributed read isolation           | Not implemented |
| Global serializability               | Not established |
| Concurrent coordinator fencing       | Not implemented |
| Independent financial ledger         | Not implemented |
| External settlement reconciliation   | Not implemented |
| Abrupt process or power-loss testing | Not executed    |

## **13. Distributed transaction performance and observability**

### **13.1 Cross-shard transaction amplification**

A local transaction might involve:

```plaintext
Application request
    → One database transaction
    → One local or replicated commit
```

A distributed transaction can involve:

```plaintext
Application request
    → Coordinator
    → Multiple participant transactions
    → Multiple prepare records
    → Coordinator decision persistence
    → Multiple finalization records
    → Replication within each resource
```

The resulting costs include network amplification, storage amplification, coordination latency, lock residence and additional recovery metadata.

### **13.2 Participant fan-out and tail latency**

Assuming independent participant response times with identical cumulative distribution \\(F(t)\\):

\\[ P(\max(T_1,\ldots,T_n)\le t)=F(t)^n \\]

If every participant has a 99% probability of responding within 10 ms:

| Participants | Probability all respond within 10 ms |
| ------------ | ------------------------------------ |
| 1            | 99.00%                               |
| 2            | 98.01%                               |
| 4            | 96.06%                               |
| 8            | 92.27%                               |
| 16           | 85.15%                               |
| 32           | 72.50%                               |

The slowest required participant influences transaction completion.

This makes fan-out particularly important for p99 and p99.9 latency objectives.

### **13.3 Illustrative local versus distributed latency**

p50

p99

0 ms75 ms150 ms225 ms300 msLocal ACIDLocal replicated2-shard 2PC4-shard 2PCCross-region 2PC

These are synthetic values intended to illustrate coordination and tail-latency amplification. They are not measured engine comparisons.

### **13.4 Contention amplification**

Consider a hot account whose exclusive reservation is held for 40 ms.

Its simplified serialized throughput ceiling is:

\\[ TPS\_{hot}\le\frac{1}{0.04}=25 \\]

If distributed coordination extends reservation time to 200 ms:

\\[ TPS\_{hot}\le5 \\]

Adding more application instances does not eliminate contention on the same authoritative account.

Potential solutions include shorter transactions, partition-local processing, reservation batching where semantically valid, escrow or redesigning aggregate ownership.

### **13.5 Retry amplification**

For retryable failure probability \\(p\\) and at most \\(r\\) retries:

\\[ E[Attempts]=\sum\_{i=0}^{r}p^i \\]

With three retries and failure probability 0.5:

\\[ E[Attempts]=1+0.5+0.25+0.125=1.875 \\]

An original workload of 4,000 operations per second can generate approximately 7,500 attempts per second.

Retries must therefore use bounded budgets, backoff, jitter and stable operation identities.

### **13.6 Proposed production metrics**

| Metric                               | Meaning                                 |
| ------------------------------------ | --------------------------------------- |
| `dds_tx_started_total`               | Transaction attempts started            |
| `dds_tx_decisions_total`             | Authoritative outcomes                  |
| `dds_tx_duration_seconds`            | End-to-end transaction latency          |
| `dds_tx_prepare_duration_seconds`    | Prepare-phase latency                   |
| `dds_tx_decision_duration_seconds`   | Decision persistence latency            |
| `dds_tx_finalize_duration_seconds`   | Finalization latency                    |
| `dds_tx_prepared_current`            | Current prepared branches               |
| `dds_tx_oldest_prepared_age_seconds` | Age of oldest prepared branch           |
| `dds_tx_in_doubt_current`            | Unresolved transaction outcomes         |
| `dds_tx_finalize_pending_current`    | Known decisions awaiting finalization   |
| `dds_tx_retries_total`               | Retry attempts                          |
| `dds_tx_deadlocks_total`             | Deadlock events                         |
| `dds_tx_idempotency_conflicts_total` | Conflicting operation identity reuse    |
| `dds_tx_recovery_failures_total`     | Failed recovery attempts                |
| `dds_tx_invariant_violations_total`  | Detected financial invariant violations |

These are proposed instrumentation names. BankDDS v0.5 does not include a Prometheus exporter.

### **13.7 PromQL examples**

Commit decision rate:

```promql
sum(
  rate(dds_tx_decisions_total{
    decision="commit"
  }[5m])
)
```

Abort ratio:

```promql
sum(
  rate(dds_tx_decisions_total{
    decision="abort"
  }[5m])
)
/
sum(
  rate(dds_tx_decisions_total[5m])
)
```

Production alerting must handle zero denominators and missing series.

p99 prepare latency:

```promql
histogram_quantile(
  0.99,
  sum by (le) (
    rate(
      dds_tx_prepare_duration_seconds_bucket[5m]
    )
  )
)
```

Old prepared transaction detection:

```promql
max(
  dds_tx_oldest_prepared_age_seconds
) > 60
```

The 60-second threshold is illustrative. Appropriate thresholds depend on transaction type and operational recovery policy.

### **13.8 Illustrative Grafana dashboard**

### **Distributed payment transactions**

Synthetic data

Committed transactions

# **4,820/s**

Abort ratio

# **0.42%**

Prepared branches

# **248**

Oldest prepared branch

# **18.4 s**

Unknown outcomes

# **7**

Financial invariant violations

# **0**

**Prepare and finalization latency**

Prepare p99Finalize p99

0 ms40 ms80 ms120 ms160 ms10:0010:0510:1010:1510:2010:2510:30

Prepare latency rises first, followed by finalization pressure. Investigate contention, participant health and storage latency.

### **13.9 OpenTelemetry transaction tracing**

A distributed transaction trace should distinguish:

```plaintext
payment.transfer
├── transaction.register
├── participant.A.prepare
├── participant.B.prepare
├── coordinator.persist_decision
├── participant.A.finalize
├── participant.B.finalize
└── transaction.reconcile
```

Useful attributes include participant role, transaction phase, outcome, coordinator epoch and retry classification.

Transaction IDs may be useful in restricted trace or audit records, but should not be unbounded metric labels.

### **13.10 Azure Monitor diagnostic example**

Illustrative KQL for instrumented application dependencies:

```kusto
AppDependencies
| where TimeGenerated > ago(1h)
| where Name startswith "transaction."
| summarize
    Calls = sum(ItemCount),
    Failures = sumif(ItemCount, Success == false),
    P99Ms = percentilew(
        DurationMs,
        ItemCount,
        99
    )
    by Name, bin(TimeGenerated, 5m)
| order by TimeGenerated asc
```

The query assumes the application emits compatible dependency names and uses the corresponding Azure Monitor schema.

### **13.11 Performance optimization hierarchy**

| Priority | Optimization                                        |
| -------- | --------------------------------------------------- |
| 1        | Eliminate unnecessary cross-resource transactions   |
| 2        | Co-locate data that shares transactional invariants |
| 3        | Reduce transaction participant count                |
| 4        | Shorten transaction duration                        |
| 5        | Avoid external calls while holding database locks   |
| 6        | Parallelize independent prepare operations          |
| 7        | Optimize durable logging and group commit           |
| 8        | Improve hot-key concurrency control                 |
| 9        | Introduce bounded retry and admission policies      |
| 10       | Optimize coordinator placement and recovery         |

The most effective distributed transaction optimization is often an architectural change that avoids the distributed transaction entirely.

## **14. Enterprise banking case study and recovery engineering**

### **14.1 Banking transaction architecture**

This is the proposed production architecture. It extends the reliability control-plane concepts from BankDBRE and the distributed storage concepts from BankDDS.

The actual v0.5 implementation covers only a restricted subset.

### **14.2 Financial operation identity**

A payment identity should bind immutable business information:

```json
{
  "operation_id": "payment-2026-000049",
  "debit_account": "account-A",
  "credit_account": "account-B",
  "amount_minor_units": 50000,
  "currency": "SGD",
  "payment_type": "internal-transfer",
  "schema_version": 1
}
```

A canonical payload digest can help detect conflicting identity reuse.

A digest is not a substitute for authentication, authorization or validation of the original payment instruction.

### **14.3 Financial ledger invariants**

A production payment transaction must establish more than balance conservation.

| Invariant                   | Required validation                                       |
| --------------------------- | --------------------------------------------------------- |
| Unique operation            | One authoritative effect per payment identity             |
| Payload integrity           | Original instruction matches committed transaction        |
| Balanced journal            | Signed amounts sum to zero per currency                   |
| Correct accounts            | Debit and credit accounts match authorization             |
| Amount correctness          | Journal amount matches original instruction               |
| Currency correctness        | No unintended cross-currency mixing                       |
| Nonnegative available funds | Where overdrafts are prohibited                           |
| Acknowledgment preservation | Acknowledged payments survive required recovery scenarios |
| Settlement consistency      | External settlement matches internal financial state      |
| Audit completeness          | Original and corrective operations remain traceable       |

### **14.4 Double-entry example**

For an internal same-currency transfer:

| Payment ID | Account | Signed amount | Currency |
| ---------- | ------- | ------------- | -------- |
| P49        | A       | -50,000       | SGD      |
| P49        | B       | +50,000       | SGD      |

Amounts are represented in minor units.

The sum is zero, and the transfer amount is SGD 500.

A production accounting model must also define debit/credit conventions according to account type rather than assuming signed balance movements universally represent accounting debits and credits.

### **14.5 Independent ledger validation query**

For an ordinary two-leg internal transfer:

```sql
SELECT
    p.payment_id,
    p.amount_minor_units,
    p.currency
FROM payments AS p
LEFT JOIN ledger_entries AS l
    ON l.payment_id = p.payment_id
WHERE p.status = 'COMMITTED'
GROUP BY
    p.payment_id,
    p.amount_minor_units,
    p.currency,
    p.debit_account_id,
    p.credit_account_id
HAVING
    COUNT(l.entry_id) <> 2
    OR COALESCE(SUM(l.amount_minor_units), 0) <> 0
    OR SUM(
        CASE
            WHEN l.account_id = p.debit_account_id
             AND l.currency = p.currency
             AND l.amount_minor_units =
                 -p.amount_minor_units
            THEN 1 ELSE 0
        END
    ) <> 1
    OR SUM(
        CASE
            WHEN l.account_id = p.credit_account_id
             AND l.currency = p.currency
             AND l.amount_minor_units =
                 p.amount_minor_units
            THEN 1 ELSE 0
        END
    ) <> 1;
```

This query is deliberately scoped to two-leg same-currency transfers.

Fees, FX, clearing accounts, taxes and multi-leg accounting require different expected posting structures.

### **14.6 Unknown client outcome**

A client sends a transfer request.

The transaction commits, but the network connection fails before the client receives the response.

```plaintext
Client request
    → Durable COMMIT
    → Participant finalization
    → Response lost
```

The client must not assume that the transaction failed.

The correct recovery path is:

\#chatgpt-mermaid-\_r_336\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_336\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_336\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_336\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_336\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_336\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_336\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_336\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_336\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_336\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_336\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_336\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_336\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_336\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_336\_ p{margin:0;}#chatgpt-mermaid-\_r_336\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_336\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_336\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_336\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_336\_ .label text,#chatgpt-mermaid-\_r_336\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_336\_ .node rect,#chatgpt-mermaid-\_r_336\_ .node circle,#chatgpt-mermaid-\_r_336\_ .node ellipse,#chatgpt-mermaid-\_r_336\_ .node polygon,#chatgpt-mermaid-\_r_336\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_336\_ .rough-node .label text,#chatgpt-mermaid-\_r_336\_ .node .label text,#chatgpt-mermaid-\_r_336\_ .image-shape .label,#chatgpt-mermaid-\_r_336\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_336\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_336\_ .rough-node .label,#chatgpt-mermaid-\_r_336\_ .node .label,#chatgpt-mermaid-\_r_336\_ .image-shape .label,#chatgpt-mermaid-\_r_336\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_336\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_336\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_336\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_336\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_336\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_336\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_336\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_336\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_336\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_336\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_336\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_336\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_336\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_336\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_336\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_336\_ .icon-shape,#chatgpt-mermaid-\_r_336\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_336\_ .icon-shape p,#chatgpt-mermaid-\_r_336\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_336\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_336\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_336\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_336\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_336\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_336\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_336\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_336\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_336\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_336\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_336\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_336\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_336\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_336\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_336\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_336\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_336\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_336\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_336\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_336\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_336\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_336\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_336\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_336\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_336\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_336\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_336\_ .node rect,#chatgpt-mermaid-\_r_336\_ .node circle,#chatgpt-mermaid-\_r_336\_ .node ellipse,#chatgpt-mermaid-\_r_336\_ .node polygon,#chatgpt-mermaid-\_r_336\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_336\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_336\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_336\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_336\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_336\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Client timeoutQuery original operationidentityAuthoritative statusReturn existing successReturn existing rejectionWait or continue recoveryInvestigate authoritativehistoryDo not create a new paymentidentity blindlyCommittedAbortedPendingUnknown

A stale replica reporting that the payment is absent does not prove the payment never committed.

### **14.7 Acknowledged payment preservation**

Let:

- \\(A\\): independently acknowledged payments.
- \\(R\\): recovered committed payments.
- \\(S\\): externally settled payments.

Then:

\\[ Missing=A\setminus R \\]

\\[ Uncertain=R\setminus A \\]

\\[ SettlementGap=S\setminus R \\]

Financial recovery should also compare payload digests:

\\[ Mismatch= \\{i\in A\cap R:H(A_i)\ne H(R_i)\\} \\]

A transaction coordinator reporting successful recovery is insufficient if acknowledged payments are missing from the restored financial history.

### **14.8 Exactly-once boundaries**

| Boundary                   | Realistic guarantee                                                |
| -------------------------- | ------------------------------------------------------------------ |
| Local participant commit   | Atomic local effect                                                |
| Distributed transaction    | One authoritative commit or abort under its protocol               |
| Network delivery           | May be repeated or lost                                            |
| Message processing         | Idempotent or deduplicated effect within defined scope             |
| External settlement        | Depends on external provider identity and reconciliation contracts |
| Complete business workflow | Requires coordinated evidence across all boundaries                |

Exactly-once financial effects are achieved through a composition of durable identity, transactional state, idempotency, recovery and reconciliation—not by a single messaging or transaction configuration.

### **14.9 Illustrative banking workload**

Suppose a payment platform processes 10,000 transactions per second:

| Transaction category          | Proportion | Rate    |
| ----------------------------- | ---------- | ------- |
| Partition-local transfers     | 70%        | 7,000/s |
| Cross-shard transfers         | 20%        | 2,000/s |
| External settlement workflows | 10%        | 1,000/s |

If transaction-aware partitioning reduces cross-shard transfers from 20% to 5%:

\\[ Reduction=\frac{2000-500}{2000}=75\\% \\]

The distributed coordination workload falls from 2,000 to 500 transactions per second.

This is a major architectural motivation for Lesson 50.

### **14.10 Production failure runbooks**

| Incident                                           | Required recovery behavior                            |
| -------------------------------------------------- | ----------------------------------------------------- |
| Coordinator unavailable                            | Recover authoritative decision storage and leadership |
| Participant unavailable before prepare             | Wait or establish permitted abort                     |
| Participant unavailable after prepare              | Preserve reservation and resolve outcome              |
| COMMIT decision persisted, finalization incomplete | Replay COMMIT idempotently                            |
| ABORT decision persisted, cleanup incomplete       | Replay ABORT idempotently                             |
| Client timeout                                     | Resolve original operation identity                   |
| Prepared transaction lock pressure                 | Identify transaction owner and authoritative outcome  |
| Coordinator history divergence                     | Stop unsafe recovery and establish trusted authority  |
| Conflicting transaction payload                    | Reject operation and investigate identity misuse      |
| Ledger invariant violation                         | Restrict affected financial operations and reconcile  |
| External settlement uncertainty                    | Query provider using original settlement identity     |
| Missing transaction telemetry                      | Treat status as unknown, not healthy                  |

### **14.11 Runbook — In-doubt financial transaction**

\#chatgpt-mermaid-\_r_337\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_337\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_337\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_337\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_337\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_337\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_337\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_337\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_337\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_337\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_337\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_337\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_337\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_337\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_337\_ p{margin:0;}#chatgpt-mermaid-\_r_337\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_337\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_337\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_337\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_337\_ .label text,#chatgpt-mermaid-\_r_337\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_337\_ .node rect,#chatgpt-mermaid-\_r_337\_ .node circle,#chatgpt-mermaid-\_r_337\_ .node ellipse,#chatgpt-mermaid-\_r_337\_ .node polygon,#chatgpt-mermaid-\_r_337\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_337\_ .rough-node .label text,#chatgpt-mermaid-\_r_337\_ .node .label text,#chatgpt-mermaid-\_r_337\_ .image-shape .label,#chatgpt-mermaid-\_r_337\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_337\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_337\_ .rough-node .label,#chatgpt-mermaid-\_r_337\_ .node .label,#chatgpt-mermaid-\_r_337\_ .image-shape .label,#chatgpt-mermaid-\_r_337\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_337\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_337\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_337\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_337\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_337\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_337\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_337\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_337\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_337\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_337\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_337\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_337\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_337\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_337\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_337\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_337\_ .icon-shape,#chatgpt-mermaid-\_r_337\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_337\_ .icon-shape p,#chatgpt-mermaid-\_r_337\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_337\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_337\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_337\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_337\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_337\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_337\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_337\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_337\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_337\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_337\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_337\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_337\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_337\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_337\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_337\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_337\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_337\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_337\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_337\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_337\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_337\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_337\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_337\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_337\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_337\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_337\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_337\_ .node rect,#chatgpt-mermaid-\_r_337\_ .node circle,#chatgpt-mermaid-\_r_337\_ .node ellipse,#chatgpt-mermaid-\_r_337\_ .node polygon,#chatgpt-mermaid-\_r_337\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_337\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_337\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_337\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_337\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_337\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Detect unresolved preparedtransactionIdentify global transactionand branchesVerify coordinator authorityDurable decision available?Replay authorized COMMITReplay authorized ABORTRecover decision storage andpreserve intentsValidate participantcompletionReconcile payment andsettlement evidenceRelease incident restrictionsCOMMITABORTNo

Never resolve a prepared financial transaction solely because it is old or holds expensive locks.

### **14.12 Runbook — Coordinator failover**

A production coordinator failover should establish the replacement's authority, fence the previous coordinator, recover durable decisions, discover unresolved branches and resume idempotent finalization.

The system must prevent two coordinator instances from issuing contradictory decisions.

BankDDS v0.5 does not implement this authority protocol. Its coordinator recovery assumes one trusted driver.

## **15. Controlled laboratories, architecture decisions and production readiness**

### **15.1 Laboratory roadmap**

| Lab | Experiment                           | Status   |
| --- | ------------------------------------ | -------- |
| 01  | Successful distributed transfer      | Executed |
| 02  | Insufficient-funds rejection         | Executed |
| 03  | Duplicate transfer retry             | Executed |
| 04  | Conflicting operation identity       | Executed |
| 05  | Partition during prepare             | Executed |
| 06  | Abort partially prepared transaction | Executed |
| 07  | Partial commit finalization          | Executed |
| 08  | Reopen durable coordinator decision  | Executed |
| 09  | Reopen prepared participant state    | Executed |
| 10  | Competing account reservation        | Executed |
| 11  | Unknown decision rejection           | Executed |
| 12  | Stable COMMIT decision               | Executed |
| 13  | Simulated coordinator crash          | Executed |
| 14  | Invalid transfer amounts             | Executed |
| 15  | Reject unprepared commit             | Executed |
| 16  | PostgreSQL prepared transactions     | Proposed |
| 17  | MySQL XA recovery                    | Proposed |
| 18  | SQL Server MSDTC                     | Proposed |
| 19  | .NET TransactionScope promotion      | Proposed |
| 20  | Distributed deadlock detection       | Proposed |
| 21  | Distributed write-skew reproduction  | Proposed |
| 22  | Abrupt process termination recovery  | Proposed |
| 23  | Raft-backed transaction decisions    | Proposed |
| 24  | Coordinator fencing                  | Proposed |
| 25  | Distributed MVCC visibility          | Proposed |
| 26  | Cross-region latency benchmark       | Proposed |
| 27  | External settlement reconciliation   | Proposed |
| 28  | Kubernetes coordinator failover      | Proposed |

### **15.2 Proposed Docker laboratory**

A future infrastructure laboratory should contain:

```plaintext
docker-compose.yml
├── coordinator
├── postgres-shard-a
├── postgres-shard-b
├── mysql-shard-a
├── mysql-shard-b
├── toxiproxy
├── prometheus
├── grafana
└── otel-collector
```

The laboratory should use disposable databases and synthetic account data.

Required experiments include prepare-phase connection loss, coordinator termination after decision persistence, participant restart, duplicate finalization, prolonged prepared-state retention and recovery under network partition.

This infrastructure was not created or executed during the current lesson.

### **15.3 Proposed Kubernetes reference architecture**

| Component            | Deployment consideration                               |
| -------------------- | ------------------------------------------------------ |
| Transaction API      | Stateless Deployment                                   |
| Coordinator          | Replicated service with durable authority              |
| Participant database | Managed database or appropriately operated StatefulSet |
| Decision storage     | Consensus-backed persistent store                      |
| Recovery worker      | Idempotent execution with fencing                      |
| Telemetry collector  | OpenTelemetry Collector                                |
| Secrets              | Workload identity and managed secret storage           |
| Availability         | Failure-domain-aware placement                         |
| Network              | Explicit connectivity and security policies            |

A Kubernetes StatefulSet provides stable identities and storage attachment behavior. It does not automatically provide database consensus, transaction recovery or fencing.

### **15.4 Architecture decision records**

| ADR         | Decision                                                             |
| ----------- | -------------------------------------------------------------------- |
| ADR-DDS-024 | Separate consensus, atomic commitment and distributed isolation      |
| ADR-DDS-025 | Persist participant prepare state before returning YES               |
| ADR-DDS-026 | Persist authoritative decisions before finalization                  |
| ADR-DDS-027 | Bind stable operation identity to immutable payload                  |
| ADR-DDS-028 | Recover uncertain outcomes rather than blindly retrying              |
| ADR-DDS-029 | Prefer partition-local ACID for financial aggregates                 |
| ADR-DDS-030 | Use sagas for long-running external business workflows               |
| ADR-DDS-031 | Keep financial reconciliation independent of transaction completion  |
| ADR-DDS-032 | Use SQLite-backed transaction journals for the educational milestone |

**ADR-DDS-032 — Persistent educational transaction coordination**

**Context:** BankDDS v0.4 provides an in-memory Raft simulator with integer commands and committed-state projections.

**Decision:** Preserve inherited modules and introduce independent SQLite-backed transaction participants and coordinator decision storage.

**Consequences:** The implementation supports actual local persistence, durable branch records, idempotent finalization and recovery after reopening databases.

**Trade-off:** The coordinator is not consensus-replicated. Distributed read isolation, authenticated authority, concurrent coordinators and production financial correctness remain incomplete.

### **15.5 Unified risk register additions**

| Risk ID     | Risk                                | Severity | Required control                         |
| ----------- | ----------------------------------- | -------- | ---------------------------------------- |
| DDS-R049-01 | Contradictory transaction decisions | Critical | Durable authority and fencing            |
| DDS-R049-02 | Duplicate payment effect            | Critical | Durable operation identity               |
| DDS-R049-03 | Partial financial visibility        | Critical | Distributed isolation                    |
| DDS-R049-04 | Prepared transaction abandoned      | High     | Recovery and age monitoring              |
| DDS-R049-05 | Global deadlock                     | High     | Distributed concurrency policy           |
| DDS-R049-06 | Coordinator storage loss            | Critical | Replicated decision storage and recovery |
| DDS-R049-07 | External settlement mismatch        | Critical | Independent reconciliation               |
| DDS-R049-08 | Incorrect compensation              | Critical | Domain-specific reversal controls        |
| DDS-R049-09 | Retry storm                         | High     | Retry budgets and backpressure           |
| DDS-R049-10 | Excessive cross-shard coordination  | High     | Transaction-aware partitioning           |
| DDS-R049-11 | Unauthenticated decision delivery   | Critical | Trusted RPC and decision provenance      |
| DDS-R049-12 | Unsafe transaction record cleanup   | High     | Recovery-aware retention                 |

### **15.6 Technical debt register**

| ID       | Outstanding capability                         | Priority |
| -------- | ---------------------------------------------- | -------- |
| DDS-TD62 | Raft-backed transaction decision state machine | Critical |
| DDS-TD63 | Persistent consensus log                       | Critical |
| DDS-TD64 | Coordinator authority and fencing              | Critical |
| DDS-TD65 | Authenticated transaction RPC                  | Critical |
| DDS-TD66 | Distributed MVCC and atomic read visibility    | Critical |
| DDS-TD67 | Global serializability                         | Critical |
| DDS-TD68 | General multi-account participants             | High     |
| DDS-TD69 | Concurrent coordinator correctness             | Critical |
| DDS-TD70 | Distributed deadlock detection                 | High     |
| DDS-TD71 | Durable transaction recovery scheduler         | High     |
| DDS-TD72 | Independent financial ledger                   | Critical |
| DDS-TD73 | Acknowledged-payment evidence                  | Critical |
| DDS-TD74 | External settlement reconciliation             | Critical |
| DDS-TD75 | Real asynchronous transaction messages         | High     |
| DDS-TD76 | Abrupt process and power-loss experiments      | High     |
| DDS-TD77 | Transaction record garbage collection          | High     |
| DDS-TD78 | Production telemetry exporter                  | Medium   |
| DDS-TD79 | Formal protocol and invariant verification     | High     |

### **15.7 Production readiness checklist**

### **Distributed transaction production readiness**

0/20

Define transaction boundaries and required participants

Document global isolation guarantees

Persist transaction identity and immutable payload

Persist participant prepare records before YES

Persist authoritative decisions before finalization

Prevent contradictory terminal outcomes

Implement coordinator fencing and failover

Authenticate participant identities and decisions

Implement idempotent commit and abort

Resolve unknown outcomes using authoritative evidence

Prevent partial financial visibility

Detect and resolve distributed deadlocks safely

Bound transaction timeouts and retry budgets

Monitor prepared branches and recovery age

Validate ledger completeness and financial invariants

Preserve independently acknowledged payments

Reconcile external settlement evidence

Test abrupt failures and regional recovery

Implement recovery-aware transaction retention

Complete capacity, security and operational validation

Copy production checklist

### **15.8 Operational maturity model**

| Level | Capability                                                              |
| ----- | ----------------------------------------------------------------------- |
| 1     | Manual coordination and recovery                                        |
| 2     | Durable transaction identities and decisions                            |
| 3     | Automated idempotent recovery                                           |
| 4     | Replicated authority and distributed isolation                          |
| 5     | Continuously validated financial correctness and operational resilience |

BankDDS v0.5 demonstrates selected Level 2 capabilities and a manually driven recovery mechanism.

It should not be classified as a production-ready Level 3–5 platform.

## **16. References, summary and next milestone**

### **16.1 Foundational research**

| Paper or research area                             | Contribution                                            |
| -------------------------------------------------- | ------------------------------------------------------- |
| Gray and Lamport — Consensus on Transaction Commit | Relationship between consensus and atomic commitment    |
| Sagas — Garcia-Molina and Salem                    | Long-lived transactions and compensation                |
| Spanner                                            | Globally distributed externally consistent transactions |
| Percolator                                         | Distributed transactions over large-scale storage       |
| Calvin                                             | Deterministic distributed transaction processing        |
| The Dangers of Replication and a Solution          | Replication and transactional consistency challenges    |
| Highly Available Transactions                      | Availability limits of transaction guarantees           |
| Hybrid Logical Clocks                              | Logical and physical timestamp integration              |
| Raft                                               | Replicated authoritative state                          |
| Distributed deadlock detection research            | Global dependency and wait-for analysis                 |

Selected research references:

- [Consensus on Transaction Commit](https://arxiv.org/abs/cs/0408036?utm_source=chatgpt.com)
- [Google Spanner](https://research.google/pubs/spanner-googles-globally-distributed-database/?utm_source=chatgpt.com)
- [Google Percolator](https://research.google/pubs/large-scale-incremental-processing-using-distributed-transactions-and-notifications/?utm_source=chatgpt.com)
- [Calvin](https://cs.yale.edu/homes/thomson/publications/calvin-sigmod12.pdf?utm_source=chatgpt.com)
- [Raft](https://raft.github.io/raft.pdf?utm_source=chatgpt.com)

### **16.2 Official technical references**

| Technology    | Documentation                                                                                                                                                    |
| ------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| SQL Server    | [BEGIN DISTRIBUTED TRANSACTION](https://learn.microsoft.com/en-us/sql/t-sql/language-elements/begin-distributed-transaction-transact-sql?utm_source=chatgpt.com) |
| PostgreSQL    | [PREPARE TRANSACTION](https://www.postgresql.org/docs/current/sql-prepare-transaction.html?utm_source=chatgpt.com)                                               |
| PostgreSQL    | [COMMIT PREPARED](https://www.postgresql.org/docs/current/sql-commit-prepared.html?utm_source=chatgpt.com)                                                       |
| PostgreSQL    | [Prepared transaction monitoring](https://www.postgresql.org/docs/current/view-pg-prepared-xacts.html?utm_source=chatgpt.com)                                    |
| MySQL         | [XA Transactions](https://dev.mysql.com/doc/refman/8.4/en/xa.html?utm_source=chatgpt.com)                                                                        |
| .NET          | [System.Transactions](https://learn.microsoft.com/en-us/dotnet/framework/data/transactions/?utm_source=chatgpt.com)                                              |
| .NET          | [TransactionScope](https://learn.microsoft.com/en-us/dotnet/api/system.transactions.transactionscope?utm_source=chatgpt.com)                                     |
| CockroachDB   | [Transaction layer](https://www.cockroachlabs.com/docs/stable/architecture/transaction-layer?utm_source=chatgpt.com)                                             |
| TiKV          | [Official documentation](https://tikv.org/docs/?utm_source=chatgpt.com)                                                                                          |
| SQLite        | [Atomic commit](https://www.sqlite.org/atomiccommit.html?utm_source=chatgpt.com)                                                                                 |
| SQLite        | [Transaction semantics](https://www.sqlite.org/lang_transaction.html?utm_source=chatgpt.com)                                                                     |
| Azure         | [Saga design pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/saga?utm_source=chatgpt.com)                                                 |
| OpenTelemetry | [Official documentation](https://opentelemetry.io/docs/?utm_source=chatgpt.com)                                                                                  |

These are established documentation entry points. Their current contents and version-specific support details were not live-verified during this lesson.

### **16.3 Actual implementation verification**

| Verification                               | Result        |
| ------------------------------------------ | ------------- |
| Actual v0.4 archive accessed               | Successful    |
| Inherited implementation modules inspected | Completed     |
| Inherited files preserved                  | 16 of 16      |
| New transaction module                     | Implemented   |
| New transaction tests                      | 15 passed     |
| Inherited regression tests                 | 49 passed     |
| Complete regression suite                  | 64 passed     |
| Final measured regression duration         | 0.625 seconds |
| Actual SQLite persistence                  | Implemented   |
| Database connection-reopen recovery        | Tested        |
| ZIP integrity                              | Verified      |

### **16.4 Implementation limitations and decisions**

The main architectural decision made without explicit guidance was to use independent SQLite journals rather than extend the inherited Raft implementation into a fully replicated transaction coordinator.

This gives the milestone actual local persistence while preserving all previous functionality.

Important limitations remain:

- The coordinator and participants run under one trusted, sequential Python driver.
- Network failures are modeled through reachability flags rather than actual transaction-message delivery.
- The coordinator is not replicated or fenced against competing instances.
- Raw balance reads can observe partial finalization.
- Each participant contains only one account.
- All amounts use an implicit single currency.
- The audit is a quiescent conservation check, not an independently verified financial ledger.
- Participant decision delivery is not authenticated.
- Transaction records have no garbage-collection policy.
- SQLite connection-reopen tests do not establish power-loss durability.
- Native SQL Server, PostgreSQL, MySQL, cloud, Docker and Kubernetes experiments were not executed.
- The C# implementation examples were not compiled.

Consequently, BankDDS v0.5 is a working educational transaction coordination model, not a production distributed ACID database.

### **16.5 Essential engineering principles**

**Consensus is not atomic commitment.** Replicas agreeing within one shard does not guarantee atomic modification of multiple shards.

**Atomic commitment is not isolation.** A stable COMMIT decision does not automatically prevent readers from observing partial effects.

**Prepared is not committed.** A prepared participant must retain sufficient state to obey the eventual authoritative decision.

**Timeout is not abort.** An unavailable coordinator or lost client response does not prove that a transaction failed.

**Compensation is not rollback.** A committed financial effect must be corrected through an authorized new business transaction.

**Idempotency is a durable state property.** Repeated messages must not create repeated financial effects.

**Replication and transaction recovery are not financial reconciliation.** Acknowledged-payment preservation, ledger correctness and external settlement evidence require independent validation.

**Data locality is a performance feature.** Reducing cross-partition transaction frequency reduces coordination, contention and failure dependencies.

### **16.6 BankDDS implementation evolution**

020406080v0.2v0.3v0.4v0.5

| Version | Core capability                                     |
| ------- | --------------------------------------------------- |
| v0.1    | Deterministic distributed network simulation        |
| v0.2    | Consistency models and history checking             |
| v0.3    | Educational Raft consensus                          |
| v0.4    | Committed-state replication and snapshot validation |
| v0.5    | Persistent transaction coordination and recovery    |
| v0.6    | Advanced partitioning and sharding — planned        |

### **16.7 Master curriculum progress**

# **47.12%**

49 covered · 55 remaining

Phase 01 — Database Performance Engineering

20/20

Phase 02 — Advanced Database Internals Engineering

12/12

Phase 03 — Database Reliability Engineering

12/12

Phase 04 — Distributed Data Systems & Architecture

5/14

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
| 50     | Advanced Partitioning & Sharding     | v0.6    | Next     |
| 51     | Distributed Query Optimizer          | v0.7    | Pending  |
| 52     | Distributed Storage Engine Internals | v0.8    | Pending  |
| 53     | Distributed Indexing Architecture    | v0.9    | Pending  |
| 54     | Event Sourcing & CQRS                | v0.10   | Pending  |
| 55     | Change Data Capture Engineering      | v0.11   | Pending  |
| 56     | Distributed Caching Architecture     | v0.12   | Pending  |
| 57     | Distributed Messaging Architecture   | v0.13   | Pending  |
| 58     | Distributed Data Platform Capstone   | v1.0    | Pending  |

## **Next lesson — Lesson 50: Advanced Partitioning & Sharding**

The first five lessons of Phase 04 have established the foundations of distributed data systems.

We now understand how independent nodes communicate, how consistency is defined, how consensus establishes authoritative state, how replication maintains copies and how distributed transactions coordinate multiple resources.

The next problem is determining **where data should reside in the first place**.

Partitioning decisions directly influence transaction frequency, load distribution, query fan-out, replication topology, data movement and operational resilience.

### **Complete Lesson 50 prompt**

Start Lesson 50 — Advanced Partitioning & Sharding.

Continue Phase 04 — Distributed Data Systems & Architecture. Include horizontal and vertical partitioning, database partitioning versus distributed sharding, shared-nothing architecture, partition keys, shard keys, composite keys, range partitioning, hash partitioning, modulo hashing, consistent hashing, virtual nodes, rendezvous hashing, directory-based partitioning, geographic partitioning, tenant-based partitioning, time-based partitioning, hierarchical partitioning, hybrid partitioning, partition pruning, data locality, transaction locality, aggregate ownership, co-partitioning, co-location, reference tables, global and local indexes, scatter-gather queries, cross-shard joins, cross-shard transactions, shard routing, routing metadata, partition maps, shard catalogs, metadata consensus, routing epochs, stale routing detection, resource-level fencing, partition splits, partition merges, shard rebalancing, online resharding, consistent snapshots, incremental change capture, dual writes, transactional outbox, migration checkpoints, cutover barriers, single-writer authority, data movement validation, rollback limitations, replica placement, failure domains, hot partitions, hot keys, skew detection, workload-aware partitioning, adaptive partitioning, salting, bucketing, capacity-aware routing, weighted placement, noisy-neighbor isolation, tenant isolation, shard capacity planning, distributed uniqueness, globally unique identifiers, Snowflake-style IDs, sequence allocation, financial account partitioning, payment transaction locality, ledger partitioning, cross-shard balance transfers, acknowledged-payment preservation, financial reconciliation and production operational resilience.

Include mathematical models for hash distribution, occupancy, skew, coefficient of variation, expected maximum shard load, consistent hashing movement, rendezvous hashing, rebalancing cost, network amplification, scatter-gather tail latency, transaction locality, partition capacity, hot-key throughput and migration catch-up.

Compare SQL Server table partitioning, PostgreSQL declarative partitioning, MySQL partitioning, Citus, Vitess, CockroachDB ranges, TiKV regions, Cassandra token ranges, MongoDB sharding, Redis Cluster hash slots, Kafka partitions, Azure Cosmos DB logical and physical partitions, Azure SQL sharding approaches and managed cloud data platforms.

Implement BankDDS v0.5 to v0.6 using the actual previous package. Inspect inherited simulator, consistency, Raft, replication and transaction modules. Preserve working functionality. Implement an educational partition map, deterministic key routing, hash or rendezvous placement, routing epochs, stale-route rejection, per-shard ownership, partition-aware transfer routing, transaction-locality measurement, workload-skew metrics, controlled shard movement and validation of migration safety. Integrate the actual SQLite-backed transaction coordinator where appropriate without claiming production distributed isolation or consensus-backed authority. Clearly document migration, fencing, durability and concurrency limitations. Add meaningful end-to-end tests and execute the complete inherited and new regression suite.

Include internal architecture diagrams, source-code investigation, SQL examples, Python and C# implementations, performance analysis, observability, enterprise banking case studies, controlled failure laboratories, production runbooks, engineering decision matrices, architecture decision records, risk register and technical debt.

Build upon Lessons 14, 18, 37, 39, 43 and 45–49 without unnecessary repetition. Follow our established 16-section learning standard. Distinguish actual measurements from illustrative examples. No knowledge assessment. Maximum 5,000 lines.

Start Lesson 50&#x20;

## **Lesson 49 deliverables**

**BankDDS v0.5 — Complete package**

20 files, including all inherited modules, persistent transaction implementation, documentation and tests

**Distributed transaction implementation**

SQLite-backed coordinator, prepare records, idempotent finalization and recovery

**Transaction regression tests**

15 new executable tests

**Complete regression evidence**

64 tests passed in 0.625 seconds — actual execution

**Lesson 49 completed. BankDDS v0.5 is ready as the educational implementation baseline for Lesson 50 — Advanced Partitioning & Sharding.**
