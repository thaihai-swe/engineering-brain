# **Lesson 46 — Distributed Consistency Models**

**Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum**

Phase 04 — Distributed Data Systems & Architecture

Curriculum coverage after this lesson

# **46 / 104**

44.2% of master curriculum

Phase 04 coverage

# **2 / 14**

Distributed consistency foundations

Capstone evolution

**BankDDS v0.1 → v0.2**

Previous lesson

Distributed Systems Fundamentals

Primary engineering objective

Consistency guarantees and verification

Engineering level

Senior / Principal Engineer

In Lesson 45, we established distributed communication, partial failures, logical clocks, causal relationships, quorum foundations and unknown operation outcomes.

In Lesson 46, we investigate a deeper question:

**When multiple machines maintain copies of shared data, what guarantees can the system make about the values that clients observe?**

This question is central to database replication, distributed transactions, caching, consensus, financial correctness and distributed storage engine design.

## **1. Fundamental theory of distributed consistency**

### **1.1 What is a consistency model?**

A consistency model is a contract defining which observable execution histories are permitted when multiple clients access shared data.

It specifies relationships between:

- Read operations.
- Write operations.
- Concurrent operations.
- Completed operations.
- Replica versions.
- Causal dependencies.
- Real-time ordering.
- Transaction boundaries.

A consistency model does not necessarily prescribe how the system implements those guarantees.

Two systems may provide the same consistency contract using completely different replication and coordination protocols.

### **1.2 The fundamental replication problem**

Replica A has accepted an update, but Replica B has not applied it.

Whether Client B is allowed to observe the old value depends on the consistency guarantee.

If the write completed before the read began:

- Linearizability prohibits the stale read.
- Sequential consistency may permit it.
- Eventual consistency may permit it.
- Read-your-writes prohibits it for the writing session, but not necessarily for unrelated sessions.

### **1.3 Consistency versus related database properties**

| Property                | Fundamental question                                  |
| ----------------------- | ----------------------------------------------------- |
| Distributed consistency | Which values may clients observe?                     |
| ACID consistency        | Are application and database invariants preserved?    |
| Isolation               | How may concurrent transactions interact?             |
| Atomicity               | Does a transaction happen completely or not at all?   |
| Durability              | Will committed effects survive specified failures?    |
| Availability            | Can the system continue serving operations?           |
| Freshness               | How far behind authoritative state is an observation? |
| Convergence             | Will replicas eventually reach equivalent state?      |

A database can provide durable writes while permitting stale reads.

A replicated system can converge while violating a financial invariant.

A serializable transaction on one database does not automatically establish serializability across independent databases.

### **1.4 Why consistency is a business decision**

Consider the requirements of an enterprise banking platform.

| Operation                 | Consequence of stale or inconsistent state       |
| ------------------------- | ------------------------------------------------ |
| Debit authorization       | Overdraft or double spending                     |
| Payment deduplication     | Duplicate financial posting                      |
| Available balance inquiry | Incorrect spending decision                      |
| Payment status            | Customer sees a completed payment become pending |
| Product catalog           | Outdated product information                     |
| Historical reporting      | Delayed reporting data                           |
| Customer notification     | Duplicate or out-of-order notification           |

Different operations require different consistency contracts. Selecting the strongest possible consistency model for everything may introduce unnecessary coordination, latency and availability costs.

Selecting a weak model for a financial invariant may introduce unacceptable correctness risks.

## **2. Mathematical foundations and execution histories**

### **2.1 Operations and histories**

Represent an operation as:

\\[ o=(id,client,type,key,input,output,t\_{inv},t\_{res}) \\]

Where:

- \\(t\_{inv}\\) is the invocation event time.
- \\(t\_{res}\\) is the response event time.
- `type` identifies a read, write or other operation.
- `input` and `output` define its observable behavior.

A history \\(H\\) is a sequence of invocation and response events.

For a register initially containing zero:

```plaintext
invoke(A, write(10))
respond(A, OK)

invoke(B, read())
respond(B, 10)
```

This history is consistent with a simple sequential register.

### **2.2 Real-time precedence**

Operation \\(a\\) precedes operation \\(b\\) in real time when:

\\[ a\prec_H b \iff response(a)\<invocation(b) \\]

Operations whose execution intervals overlap are concurrent for this purpose.

Overlapping operations may admit multiple legal orderings, depending on their observed results and the object specification.

### **2.3 Sequential specification**

For a simple read/write register, the sequential specification is:

\\[ write(v): S\leftarrow v \\]

\\[ read(): return\ S \\]

A consistency checker determines whether an observed concurrent history can be explained by a legal ordering under the selected consistency model.

For linearizability, the ordering must additionally preserve real-time precedence.

### **2.4 Partial orders versus total orders**

A partial order permits incomparable events.

For example:

\\[ A\rightarrow C,\quad B\rightarrow C \\]

But neither A nor B necessarily precedes the other.

A total order must order every distinct pair of events.

Both of these total orders satisfy the above partial order:

```plaintext
A → B → C
B → A → C
```

Distributed algorithms frequently convert partial information into agreed total orders through coordination.

Logical clocks help describe ordering. Consensus establishes agreement about an ordered sequence.

### **2.5 Consistency verification complexity**

For \\(n\\) unconstrained operations, there may be as many as:

\\[ n! \\]

candidate sequential orderings.

| Operations | Maximum permutations |
| ---------- | -------------------- |
| 5          | 120                  |
| 8          | 40,320               |
| 10         | 3,628,800            |
| 12         | 479,001,600          |
| 15         | 1,307,674,368,000    |

Practical history checkers prune candidates using real-time precedence, object semantics, state memoization and decomposition.

This is why BankDDS v0.2 will use a bounded checker rather than claim unrestricted verification of arbitrary distributed workloads.

## **3. Strong consistency models**

### **3.1 Linearizability**

Linearizability, introduced by Herlihy and Wing, requires every operation to appear as if it occurred atomically at some point between its invocation and response.

That hypothetical instant is called the **linearization point**.

A legal linearization must:

1. Satisfy the sequential specification of the object.
2. Preserve real-time precedence between non-overlapping operations.
3. Account for completed operations and appropriately handle pending operations.

Each operation is assigned a conceptual atomic point inside its execution interval.

Suppose a register initially contains zero.

```plaintext
Client A: write(100) → OK
Client B:                    read() → 0
```

If B's read begins after A's write completes, this history is not linearizable.

However:

```plaintext
Client A: |--------- write(100) ---------|
Client B:       |-- read() → 0 --|
```

This history can be linearizable because the read overlaps the write. The read can logically occur before the write.

### **3.2 Interactive linearizability laboratory**

### **Single-register consistency simulator**

Initial value = 0. Client A writes 100.Read execution interval

Read begins after write completes

Read overlaps the write

Observed read result

0100

## **Linearizability violation**

The completed write must precede the read, so the old value is illegal.

### **3.3 Linearizability is not instantaneous replication**

A linearizable system does not require every replica to contain the newest value at every instant.

It requires that the system prevent clients from observing histories that violate the contract.

Possible implementation mechanisms include leader reads, read-index protocols, quorum algorithms and carefully implemented leases.

A replica may remain behind the leader while being temporarily ineligible to serve linearizable reads.

### **3.4 Locality of linearizability**

Linearizability is compositional across independently specified objects.

If every object is linearizable, their combined object history is linearizable under the corresponding object specifications.

However, this does not make a sequence of operations across multiple objects an atomic transaction.

For example:

```plaintext
Account A: Debit 100
Account B: Credit 100
```

Both operations might be individually linearizable while the transfer as a whole is not atomic.

Multi-object financial invariants require additional transaction semantics.

### **3.5 Sequential consistency**

Sequential consistency, introduced by Lamport, requires that operations appear in a common sequential order preserving each client's program order.

Unlike linearizability, it does not require that this order preserve real-time precedence between different clients.

Consider:

```plaintext
Client A: write(x, 100) → OK

Client B:                     read(x) → 0
```

A sequentially consistent interpretation may order the operations as:

```plaintext
B: read(x) → 0
A: write(x, 100)
```

This preserves each client's local order, despite contradicting the actual cross-client real-time order.

### **3.6 Linearizability versus sequential consistency**

| Property                                     | Linearizability          | Sequential consistency |
| -------------------------------------------- | ------------------------ | ---------------------- |
| Common legal sequential order                | Yes                      | Yes                    |
| Per-client program order                     | Yes                      | Yes                    |
| Cross-client real-time precedence            | Yes                      | No                     |
| Completed-write freshness for later reads    | Yes, absent later writes | Not necessarily        |
| Coordination requirements                    | Usually stronger         | Workload-dependent     |
| Suitable for authoritative balance registers | Often                    | Insufficient by itself |

### **3.7 Linearizability versus serializability**

These concepts operate at different abstraction levels.

**Linearizability** concerns operations on concurrent objects.

**Serializability** concerns transactions containing multiple operations.

A transaction history is serializable if its effects and relevant observations are equivalent to some legal serial transaction execution.

Consider two transactions:

```sql
-- Transaction T1
UPDATE accounts
SET balance = balance - 100
WHERE account_id = 1;

UPDATE accounts
SET balance = balance + 100
WHERE account_id = 2;
```

```sql
-- Transaction T2
SELECT SUM(balance)
FROM accounts
WHERE account_id IN (1, 2);
```

A serializable execution must be explainable by an appropriate serial transaction order.

It does not inherently require that the serialization order respect external real-time transaction completion.

### **3.8 Strict serializability**

Strict serializability combines:

\\[ \text{Serializability}+\text{Real-time precedence} \\]

It is a strong transaction-level guarantee.

Google Spanner's external consistency is commonly understood in this strict-serializability sense.

| Guarantee              | Single-object operation semantics | Multi-operation transaction semantics | Real-time order |
| ---------------------- | --------------------------------- | ------------------------------------- | --------------- |
| Linearizability        | Yes                               | Not inherently                        | Yes             |
| Sequential consistency | Yes                               | Not inherently                        | No              |
| Serializability        | Not its primary scope             | Yes                                   | Not necessarily |
| Strict serializability | Compatible with                   | Yes                                   | Yes             |

## **4. Causal consistency and session guarantees**

### **4.1 Causal consistency**

Causal consistency requires causally related operations to be observed in causal order.

Concurrent operations may be observed in different orders by different participants, subject to the precise model.

Consider a payment lifecycle:

```plaintext
PaymentCreated
    ↓
PaymentAuthorized
    ↓
LedgerPosted
    ↓
SettlementRequested
```

If a consumer observes `SettlementRequested`, causal consistency requires it to observe the relevant preceding causal effects.

It should not see a settlement request without the causally preceding ledger posting.

### **4.2 Causal consistency implementation**

A causal delivery protocol typically requires:

- Dependency metadata.
- Local applied-version tracking.
- A mechanism to identify missing dependencies.
- Buffering or fetching missing versions.
- Controlled publication of dependent effects.

For a message from process \\(i\\), a conventional vector-clock causal broadcast algorithm can deliver it at process \\(j\\) when:

\\[ V_m[i]=V_j[i]+1 \\]

and:

\\[ \forall k\ne i,\quad V_m[k]\le V_j[k] \\]

These rules assume the corresponding causal broadcast model, including suitable process identities and delivery semantics. They are not a universal rule for arbitrary database version vectors.

### **4.3 FIFO and PRAM consistency**

FIFO consistency, also commonly associated with PRAM consistency, requires writes from a particular process to be observed in that process's write order.

Different processes' writes need not be observed in a common global order.

```plaintext
Process A: W1 → W2
Process B: W3 → W4
```

One observer might see:

```plaintext
W1, W3, W2, W4
```

Another might see:

```plaintext
W3, W4, W1, W2
```

Both preserve each writer's order.

FIFO consistency does not necessarily preserve causal dependencies between different writers.

### **4.4 Session guarantees**

Session guarantees provide useful consistency properties scoped to a client's session.

| Guarantee           | Requirement                                              |
| ------------------- | -------------------------------------------------------- |
| Read-your-writes    | Observe the effects of your completed writes             |
| Monotonic reads     | Do not move backward through observed state              |
| Monotonic writes    | Preserve ordering between your writes                    |
| Writes-follow-reads | A write must respect the dependencies of preceding reads |

The classic session guarantees are often combined to provide session-level causal behavior under appropriate system assumptions.

### **4.5 Read-your-writes**

A customer updates their payment limit.

The write is accepted by the primary, but a subsequent request is routed to a lagging replica.

```plaintext
Update limit: 5,000 → 10,000
Read limit: 5,000
```

This violates read-your-writes if both operations belong to the same guaranteed session.

Possible solutions:

- Route the session to the primary.
- Carry a consistency token.
- Wait for replica application progress.
- Select an eligible replica.
- Return a controlled unavailable response if no replica qualifies.

### **4.6 Monotonic reads**

Suppose a customer reads payment status from two replicas.

```plaintext
Read 1: COMPLETED, version 12
Read 2: PROCESSING, version 10
```

The second read regresses to an older version.

Monotonic reads prevent this behavior.

This guarantee is particularly valuable for workflow status, payment tracking and customer-facing transaction histories.

### **4.7 Monotonic writes**

A customer performs two updates:

```plaintext
W1: Set payment limit = 5,000
W2: Set payment limit = 10,000
```

A replica should not apply W2 and subsequently allow W1 to overwrite it as if W1 were the newer update.

A versioned write protocol can preserve this order.

### **4.8 Writes-follow-reads**

Suppose a payment service reads a risk assessment and subsequently approves a payment based on that assessment.

The approval depends on the observed risk assessment.

A writes-follow-reads guarantee requires that the write be ordered consistently with the data dependencies of the preceding read.

It does not, by itself, prove that the risk assessment is sufficiently recent for regulatory or business purposes.

### **4.9 Consistency tokens**

A consistency token represents the minimum state that a subsequent operation requires.

```plaintext
Session token:
    History: primary-history-17
    Required version: 10542
```

For a compatible scalar history, a replica is eligible when:

\\[ ReplicaAppliedVersion\ge RequiredVersion \\]

For a vector-based history:

\\[ V\_{replica}\ge V\_{session} \\]

componentwise.

#### **Replica eligibility example**

Required session version: 105

Primary

110

Replica A

108

Replica B

105

Replica C

101

Assumes all replicas belong to the same compatible history. Replica C cannot satisfy the session requirement.

This extends the consistency-token design introduced during BankDBRE replication engineering.

## **5. Eventual consistency, convergence and bounded staleness**

### **5.1 Eventual consistency**

A replicated system is eventually consistent when replicas converge after updates stop and the necessary communication and processing conditions are satisfied.

Informally:

\\[ \lim\_{t\to\infty}S_i(t)=S^\* \\]

for every participating replica \\(i\\), under the model's convergence assumptions.

Eventual consistency does not specify:

- How long convergence takes.
- Which intermediate values clients may observe.
- Whether reads are monotonic.
- Whether financial invariants hold during divergence.
- Whether conflicting writes are preserved or discarded.

### **5.2 Strong eventual consistency**

Strong eventual consistency adds a stronger convergence condition: replicas that have received the same set of updates reach equivalent state.

For example, a properly designed CRDT can satisfy:

\\[ Updates_i=Updates_j\implies State_i=State_j \\]

The complete guarantee also depends on eventual delivery and termination assumptions.

Strong eventual consistency is not strong consistency in the linearizability sense.

### **5.3 Bounded staleness**

Bounded staleness limits how far an observation may lag behind authoritative state.

Common bounds include:

- A maximum number of versions.
- A maximum elapsed time.
- A combination of version and time limits.

For a version bound \\(K\\):

\\[ Version\_{primary}-Version\_{replica}\le K \\]

For a time bound \\(T\\), the system must define and enforce an appropriate visibility or commit-time freshness contract.

Physical-clock uncertainty must be considered when using time-based bounds.

### **Replica staleness calculator**

Primary update rate

2,000 updates/s

Replica visibility lag

5 seconds

Estimated version gap

# **10,000 updates**

Illustrative estimate assuming a constant update rate. Real replication lag must be measured using compatible progress positions and visibility evidence.

At 2,000 updates per second, a replica lagging by five seconds may be approximately 10,000 updates behind.

A small time delay can therefore represent a substantial state difference.

### **5.4 Consistent prefix**

Consistent prefix guarantees that a reader observes an appropriate prefix of an ordered update history rather than an arbitrary reordering.

Given:

```plaintext
W1 → W2 → W3 → W4
```

Permitted prefixes include:

```plaintext
[]
[W1]
[W1, W2]
[W1, W2, W3]
[W1, W2, W3, W4]
```

A reader should not observe W3 while missing a required preceding W2 under that prefix contract.

Consistent prefix does not inherently require that every reader observe the newest prefix.

### **5.5 Consistency hierarchy**

A simplified implication hierarchy for conventional shared-memory models. Convergence and freshness are separate dimensions rather than universal positions in one linear hierarchy.

The complete consistency landscape is a partial order of guarantees, not a single strong-to-weak scale.

## **6. Distributed transactions and isolation anomalies**

### **6.1 Isolation versus replica consistency**

Transaction isolation controls interactions between concurrent transactions.

Replica consistency controls observations across distributed state holders.

A database may provide serializable transactions on its primary while serving stale snapshot reads from asynchronous replicas.

These guarantees must be evaluated independently.

### **6.2 Snapshot isolation**

Snapshot isolation generally provides transactions with a consistent snapshot and prevents conflicting concurrent writes to the same item from both committing under the standard model.

However, transactions can modify different items while violating a shared invariant.

This anomaly is called **write skew**.

### **6.3 Banking write-skew example**

Assume a customer has two accounts and a combined credit exposure limit of SGD 10,000.

Initial state:

```plaintext
Account A exposure = 3,000
Account B exposure = 3,000

Total exposure = 6,000
Remaining capacity = 4,000
```

Two concurrent transactions each authorize another SGD 3,000.

The two transactions write different rows, so ordinary write-write conflict detection may not reject either transaction.

Possible solutions include:

- Serializable transaction isolation.
- Explicit locking of an authoritative credit-limit row.
- Atomic conditional updates to a shared exposure aggregate.
- Escrow-style allocation of authorization rights.
- Distributed transaction coordination when data spans shards.

### **6.4 Transaction dependency graphs**

A serialization graph represents transactions as vertices and dependencies as edges.

Important dependencies include:

| Dependency         | Meaning                                                                      |
| ------------------ | ---------------------------------------------------------------------------- |
| Write-read (`wr`)  | A transaction reads another transaction's written version                    |
| Write-write (`ww`) | A transaction overwrites another transaction's version                       |
| Read-write (`rw`)  | A transaction reads a version subsequently superseded by another transaction |

Read-write dependencies are also called anti-dependencies.

The write-skew example can create:

\#chatgpt-mermaid-\_r_b80\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b80\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b80\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b80\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b80\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b80\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b80\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b80\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b80\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b80\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b80\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b80\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b80\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b80\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b80\_ p{margin:0;}#chatgpt-mermaid-\_r_b80\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b80\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b80\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b80\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b80\_ .label text,#chatgpt-mermaid-\_r_b80\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b80\_ .node rect,#chatgpt-mermaid-\_r_b80\_ .node circle,#chatgpt-mermaid-\_r_b80\_ .node ellipse,#chatgpt-mermaid-\_r_b80\_ .node polygon,#chatgpt-mermaid-\_r_b80\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b80\_ .rough-node .label text,#chatgpt-mermaid-\_r_b80\_ .node .label text,#chatgpt-mermaid-\_r_b80\_ .image-shape .label,#chatgpt-mermaid-\_r_b80\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b80\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b80\_ .rough-node .label,#chatgpt-mermaid-\_r_b80\_ .node .label,#chatgpt-mermaid-\_r_b80\_ .image-shape .label,#chatgpt-mermaid-\_r_b80\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b80\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b80\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b80\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b80\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b80\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b80\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b80\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b80\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b80\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_b80\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b80\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b80\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b80\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b80\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b80\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b80\_ .icon-shape,#chatgpt-mermaid-\_r_b80\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b80\_ .icon-shape p,#chatgpt-mermaid-\_r_b80\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_b80\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b80\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b80\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b80\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b80\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b80\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b80\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b80\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b80\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b80\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b80\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b80\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b80\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b80\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b80\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b80\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b80\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b80\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b80\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b80\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b80\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b80\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b80\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b80\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b80\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b80\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b80\_ .node rect,#chatgpt-mermaid-\_r_b80\_ .node circle,#chatgpt-mermaid-\_r_b80\_ .node ellipse,#chatgpt-mermaid-\_r_b80\_ .node polygon,#chatgpt-mermaid-\_r_b80\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b80\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b80\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b80\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b80\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b80\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transaction T1Transaction T2rw dependencyrw dependency

The cycle demonstrates a nonserializable dependency pattern in the appropriate serialization graph.

PostgreSQL Serializable Snapshot Isolation uses dependency tracking to detect dangerous structures and abort transactions when necessary to preserve serializability.

### **6.5 Common distributed anomalies**

| Anomaly            | Description                                             |
| ------------------ | ------------------------------------------------------- |
| Dirty read         | Observe uncommitted effects                             |
| Nonrepeatable read | Repeated read observes a changed value                  |
| Phantom            | Predicate query returns a changed qualifying set        |
| Lost update        | One update incorrectly overwrites another               |
| Write skew         | Disjoint writes violate a shared invariant              |
| Read skew          | Related values come from incompatible snapshots         |
| Fractured read     | Observe only part of a transaction's effects            |
| Stale read         | Observe an older committed version                      |
| Causal reversal    | Observe a dependent effect before its cause             |
| Session regression | Observe an older state after a newer one                |
| Duplicate effect   | Retry or delivery duplication repeats a business action |

Not every stale read is a transaction isolation violation. The applicable consistency contract determines whether it is illegal.

### **6.6 Distributed snapshots**

Consider a transfer:

```plaintext
Account A: 1,000 → 900
Account B: 1,000 → 1,100
```

A reader querying independent replicas might observe:

| Observation           | A     | B     | Total |
| --------------------- | ----- | ----- | ----- |
| Before transfer       | 1,000 | 1,000 | 2,000 |
| After transfer        | 900   | 1,100 | 2,000 |
| Fractured observation | 900   | 1,000 | 1,900 |
| Fractured observation | 1,000 | 1,100 | 2,100 |

A consistent distributed snapshot must prevent incompatible combinations when the contract requires atomic visibility.

Using the same wall-clock timestamp in two unrelated database queries does not automatically establish a consistent distributed snapshot.

## **7. CAP, PACELC and quorum consistency**

### **7.1 Revisiting CAP**

CAP establishes that a distributed read/write service cannot guarantee both linearizability and formal CAP availability during arbitrary communication partitions.

CAP availability is not equivalent to an operational 99.99% availability SLO.

A system can have excellent measured availability while deliberately rejecting unsafe writes during partitions.

For banking, the critical design question is which operations may continue when authoritative state cannot be established.

### **7.2 PACELC**

PACELC extends the design analysis:

- If there is a partition, consider availability versus consistency.
- Otherwise, consider latency versus consistency.

For example, synchronous replication across regions may preserve a stronger durability or consistency contract but increase foreground transaction latency.

The normal-operation cost of coordination is often as important as partition behavior.

### **7.3 Read and write quorums**

Define:

- \\(N\\): number of replicas.
- \\(W\\): number of replicas participating in a successful write.
- \\(R\\): number of replicas participating in a successful read.

Read-write quorum intersection requires:

\\[ R+W>N \\]

Write-write quorum intersection requires:

\\[ 2W>N \\]

These conditions establish intersection, not complete correctness.

Additional requirements may include version ordering, conflict resolution, durable acknowledgment, membership consistency and read/write-back protocols.

### **Quorum configuration laboratory**

Replica count N

**5**

Write quorum W

**3**

Read quorum R

**3**

Minimum read-write intersection

# **1**

Minimum write-write intersection

# **1**

Read failures tolerated

## **2**

Write failures tolerated

## **2**

Read-write intersection

Guaranteed

Write-write intersection

Guaranteed

Fixed membership and simple quorum cardinality model. Intersection alone does not prove linearizability.

### **7.4 Quorum configuration comparison**

| N | W | R | Read-write intersection | Write-write intersection |
| - | - | - | ----------------------- | ------------------------ |
| 3 | 1 | 1 | No                      | No                       |
| 3 | 2 | 2 | Yes                     | Yes                      |
| 3 | 3 | 1 | Yes                     | Yes                      |
| 5 | 3 | 3 | Yes                     | Yes                      |
| 5 | 4 | 2 | Yes                     | Yes                      |
| 5 | 2 | 4 | Yes                     | No                       |
| 5 | 1 | 5 | Yes                     | No                       |

A configuration with \\(W=1,R=N\\) favors write availability but requires all replicas for reads.

A configuration with \\(W=N,R=1\\) favors read availability but requires every replica for successful writes.

### **7.5 Why quorum intersection is insufficient**

Consider a three-replica register using \\(R=2,W=2\\).

A writer sends a new version to A but has not completed its write quorum.

A read from A and B observes the new version.

A subsequent read from B and C observes the old version.

```plaintext
Incomplete write W(10)
    → A receives 10
    → Read(A,B) returns 10
    → Read(B,C) returns 0
```

This can produce a new-old inversion and violate linearizability.

A correct atomic register protocol must address this behavior.

### **7.6 ABD atomic register algorithm**

The Attiya–Bar-Noy–Dolev family of algorithms demonstrates how atomic registers can be implemented using quorum communication.

A simplified multi-writer version uses ordered tags such as:

\\[ tag=(counter,writerID) \\]

A write performs:

1. Query a quorum for existing tags.
2. Choose a new tag greater than the maximum observed tag.
3. Propagate the tagged value to a quorum.
4. Return success after the required acknowledgments.

A read performs:

1. Query a quorum.
2. Select the value with the highest tag.
3. Write that tagged value back to a quorum.
4. Return the selected value.

The read write-back phase prevents certain new-old inversions.

Conceptual two-phase quorum read. The actual protocol requires explicit failure and membership assumptions.

ABD is an atomic register algorithm, not a general-purpose replicated transaction manager or a consensus implementation.

### **7.7 Quorum availability mathematics**

Under an illustrative independent-node availability model:

\\[ P\_{quorum}= \sum\_{k=Q}^{N} \binom Nk p^k(1-p)^{N-k} \\]

For three nodes, each independently available with probability 0.99, and majority quorum two:

\\[ P\_{quorum}=0.999702 \\]

That is approximately 99.9702%.

Correlated failures, shared network infrastructure, software defects and common administrative actions can make actual availability substantially lower.

### **7.8 Sloppy quorum**

Dynamo-style systems may use a sloppy quorum when intended replicas are unavailable.

Instead of writing only to the designated replica set, the coordinator can use alternative healthy nodes.

This improves availability but complicates quorum reasoning.

A write quorum and a later read quorum may not intersect if they operate on different physical replica sets.

Consequently, the ordinary \\(R+W>N\\) formula cannot be applied blindly.

### **7.9 Hinted handoff**

A temporary node stores an update intended for an unavailable replica.

```plaintext
Intended replica B unavailable
    → Temporary node D stores update and hint
    → Replica B recovers
    → D forwards update to B
```

Hinted handoff reduces the time replicas remain inconsistent after transient failures.

It is not a substitute for permanent anti-entropy repair, and hints may expire or be lost depending on implementation.

## **8. Versioning, conflict detection and CRDTs**

### **8.1 Version vectors**

A version vector records causal knowledge associated with replicated data.

Consider:

```plaintext
Version X = {A: 2, B: 1}
Version Y = {A: 1, B: 3}
```

Neither dominates the other.

The versions represent concurrent updates under the appropriate version-vector model.

Unlike event vector clocks, version vectors are generally associated with replicated object versions and update histories rather than every process event.

### **8.2 Dominance and conflict detection**

Version \\(v\\) dominates version \\(u\\) when:

\\[ \forall i,\quad v_i\ge u_i \\]

and:

\\[ \exists j,\quad v_j>u_j \\]

A dominated version can be discarded when the data type's semantics permit it.

Concurrent versions require explicit conflict handling.

### **8.3 Dotted version vectors**

Ordinary version vectors can become difficult to manage when a server coordinates writes from many clients.

Dotted version vectors separate:

- A causal context representing previously observed updates.
- A dot representing one particular update event.

Conceptually:

```plaintext
Context = {A: 5, B: 3}
Dot     = (A, 6)
```

This identifies the new event independently of its causal history.

Dotted version vectors help distinguish concurrent updates and manage causal metadata without requiring a separate long-lived vector component for every client.

They still require careful handling of replica identity, garbage collection and missing history.

### **8.4 Last-write-wins**

Last-write-wins, or LWW, resolves conflicting updates using an ordering rule.

For example:

\\[ winner=\arg\max(timestamp,writerID) \\]

This can produce deterministic convergence.

However, a physical timestamp does not necessarily represent actual causal order.

Suppose:

```plaintext
Replica A clock: 12:00:05
Replica B clock: 12:00:01
```

A writes first, but its clock is ahead. B writes later in actual time, yet A's value may win.

LWW may silently discard a legitimate update.

It can be acceptable for some preferences or replaceable metadata. It is generally unsuitable for independently merging authoritative financial balances.

### **8.5 Multi-value registers**

A multi-value register preserves concurrent versions instead of arbitrarily selecting a winner.

For versions:

```plaintext
100 @ [1,0]
200 @ [0,1]
```

The register returns:

```plaintext
{100, 200}
```

A later operation that has observed both versions can explicitly resolve the conflict:

```plaintext
150 @ [2,1]
```

The new version dominates both previous versions.

BankDDS v0.2 implements this basic approach.

### **8.6 CRDT fundamentals**

Conflict-free replicated data types provide convergence through mathematically defined merge or operation semantics.

State-based CRDTs typically use a merge operation satisfying:

**Commutativity**

\\[ merge(a,b)=merge(b,a) \\]

**Associativity**

\\[ merge(merge(a,b),c)=merge(a,merge(b,c)) \\]

**Idempotence**

\\[ merge(a,a)=a \\]

These properties allow duplicate and reordered state exchanges without changing the eventual merged result.

A state-based CRDT generally also requires monotonic state evolution in an appropriate join-semilattice and eventual dissemination.

### **8.7 G-Counter**

A grow-only counter maintains one component per replica.

```python
def merge(a, b):
    return {
        k: max(a.get(k, 0), b.get(k, 0))
        for k in a.keys() | b.keys()
    }

def value(state):
    return sum(state.values())
```

Each replica increments only its own component.

### **Grow-only counter laboratory**

Replica A

# **3**

State: [3, 0]

Increment A

Replica B

# **5**

State: [0, 5]

Increment B

Result after exchanging and merging states

# **8**

Merged vector: [3, 5]

Repeated merging of the same state does not increase the count.Reset

### **8.8 PN-Counter**

A positive-negative counter combines two grow-only counters.

\\[ Value=\sum_i P_i-\sum_i N_i \\]

Positive operations increment \\(P\\). Negative operations increment \\(N\\).

The merge independently takes componentwise maxima.

However, convergence does not guarantee that the counter remains nonnegative.

### **8.9 CRDT decision matrix**

| CRDT                 | Suitable use                           | Important limitation                  |
| -------------------- | -------------------------------------- | ------------------------------------- |
| G-Counter            | Monotonic usage counts                 | Cannot decrement                      |
| PN-Counter           | Distributed increment/decrement counts | Does not enforce nonnegative balances |
| G-Set                | Append-only membership                 | Cannot remove elements                |
| OR-Set               | Concurrent additions and removals      | Requires causal metadata              |
| LWW register         | Replaceable preferences                | Can discard concurrent updates        |
| Multi-value register | Preserve conflicting versions          | Requires conflict resolution          |
| Sequence CRDT        | Collaborative editing                  | Metadata and ordering complexity      |
| Bounded counter      | Allocated distributed rights           | Requires rights-management protocol   |

### **8.10 Invariant confluence**

Invariant confluence asks whether independently valid states can be merged while preserving an invariant.

For invariant \\(I\\):

\\[ I(S_1)\land I(S_2) \\]

does not necessarily imply:

\\[ I(merge(S_1,S_2)) \\]

For example, two independently authorized withdrawals can each preserve a nonnegative local balance while their merged result violates the global nonnegative-balance invariant.

When operations are not invariant-confluent, coordination or a redesigned allocation protocol may be necessary.

This is one of the most important theoretical connections between distributed consistency and banking correctness.

## **9. Replication repair and internal consistency architecture**

### **9.1 Read repair**

A read coordinator queries multiple replicas and detects differing versions.

```plaintext
Replica A → version 15
Replica B → version 12
Replica C → version 15
```

The coordinator may return the selected version and repair Replica B.

Repair can be blocking or asynchronous, depending on the system.

Read repair is workload-driven: data that is never read may remain inconsistent.

### **9.2 Anti-entropy**

Anti-entropy periodically compares replica state and transfers missing or divergent data.

Common mechanisms include:

- Full state exchange.
- Version summaries.
- Range checksums.
- Merkle trees.
- Change logs.
- Incremental repair.

Merkle-tree comparison can localize divergent data ranges using hierarchical hashes.

### **9.3 Tombstones and deleted data**

Deletion in an eventually consistent system frequently requires a tombstone rather than immediate removal.

Suppose:

```plaintext
Replica A deletes key X.
Replica B is offline.
Replica A removes all deletion evidence.
Replica B reconnects with old key X.
```

Without suitable version or deletion metadata, the deleted value may be resurrected.

Tombstone garbage collection must account for repair progress, replica membership and maximum tolerated offline duration.

This is especially important for privacy deletion workflows and financial reference-data lifecycle management.

### **9.4 Production consistency architecture**

\#chatgpt-mermaid-\_r_bae\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bae\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bae\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bae\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bae\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bae\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bae\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bae\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bae\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bae\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bae\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bae\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bae\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bae\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bae\_ p{margin:0;}#chatgpt-mermaid-\_r_bae\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bae\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bae\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bae\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bae\_ .label text,#chatgpt-mermaid-\_r_bae\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bae\_ .node rect,#chatgpt-mermaid-\_r_bae\_ .node circle,#chatgpt-mermaid-\_r_bae\_ .node ellipse,#chatgpt-mermaid-\_r_bae\_ .node polygon,#chatgpt-mermaid-\_r_bae\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bae\_ .rough-node .label text,#chatgpt-mermaid-\_r_bae\_ .node .label text,#chatgpt-mermaid-\_r_bae\_ .image-shape .label,#chatgpt-mermaid-\_r_bae\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bae\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bae\_ .rough-node .label,#chatgpt-mermaid-\_r_bae\_ .node .label,#chatgpt-mermaid-\_r_bae\_ .image-shape .label,#chatgpt-mermaid-\_r_bae\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bae\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bae\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bae\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bae\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bae\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bae\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bae\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bae\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bae\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bae\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bae\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bae\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bae\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bae\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bae\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bae\_ .icon-shape,#chatgpt-mermaid-\_r_bae\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bae\_ .icon-shape p,#chatgpt-mermaid-\_r_bae\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bae\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bae\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bae\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bae\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bae\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bae\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bae\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bae\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bae\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bae\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bae\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bae\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bae\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bae\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bae\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bae\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bae\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bae\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bae\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bae\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bae\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bae\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bae\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bae\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bae\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bae\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bae\_ .node rect,#chatgpt-mermaid-\_r_bae\_ .node circle,#chatgpt-mermaid-\_r_bae\_ .node ellipse,#chatgpt-mermaid-\_r_bae\_ .node polygon,#chatgpt-mermaid-\_r_bae\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bae\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bae\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bae\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bae\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bae\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Client with operation identityConsistency-aware routerPolicy evaluatorAuthoritative leaderEligible read replicaQuorum coordinatorDurable transaction logReplication transportReplica applyReplica version storeConflict resolutionRead repairAnti-entropySession token registryFinancial evidenceConsistency telemetry

### **9.5 Consistency-aware replica routing**

A conceptual routing algorithm:

```python
def select_replica(replicas, token):
    eligible = [
        replica
        for replica in replicas
        if replica.healthy
        and replica.history == token.history
        and replica.applied_version >= token.version
    ]

    if not eligible:
        raise ConsistencyUnavailable()

    return min(
        eligible,
        key=lambda replica: replica.estimated_latency
    )
```

This example assumes compatible scalar versions.

A production implementation must additionally address:

- Replica role changes.
- Authority epochs.
- Token authenticity.
- Snapshot visibility.
- Replication progress changing between selection and execution.
- Bounded waiting and fallback.
- Database-specific position semantics.

A pre-query freshness check alone may be insufficient if the subsequent query is routed to a different backend.

## **10. Cross-platform consistency engineering**

### **10.1 Technology comparison**

| Technology           | Consistency mechanism                                         | Important qualification                                                     |
| -------------------- | ------------------------------------------------------------- | --------------------------------------------------------------------------- |
| SQL Server           | Locking, row versioning, primary transactions, AG replication | Secondary visibility can lag durable acknowledgment                         |
| PostgreSQL           | MVCC, SSI, WAL streaming                                      | Synchronous commit modes have different guarantees                          |
| MySQL InnoDB         | MVCC, locking, binlog and Group Replication                   | Replica apply and group consistency settings matter                         |
| Redis                | Atomic primary operations and replication                     | Failover may lose acknowledged writes                                       |
| Cassandra            | Tunable consistency and lightweight transactions              | Ordinary quorum operations are not universally linearizable                 |
| Dynamo-style systems | Versioning, quorums and repair                                | Concurrent updates and sloppy quorums complicate semantics                  |
| etcd                 | Raft-based consensus                                          | Serializable reads may be stale; linearizable reads are available           |
| Kafka                | Partition-local replicated log                                | No universal total order across partitions                                  |
| Google Spanner       | Distributed transactions and bounded clock uncertainty        | Strong transaction guarantees depend on supported transaction/read modes    |
| CockroachDB          | Distributed transactional KV and consensus                    | Isolation, historical reads and transaction retries must be considered      |
| Azure Cosmos DB      | Configurable consistency levels                               | Account topology, operation type and selected consistency affect guarantees |

### **10.2 SQL Server**

SQL Server offers several transaction isolation modes:

| Isolation mode   | Mechanism or behavior                                                 |
| ---------------- | --------------------------------------------------------------------- |
| READ UNCOMMITTED | Allows dirty reads                                                    |
| READ COMMITTED   | Locking or statement-level row versioning, depending on configuration |
| REPEATABLE READ  | Retains relevant read locks                                           |
| SNAPSHOT         | Transaction-level versioned snapshot                                  |
| SERIALIZABLE     | Stronger locking including relevant key-range protection              |

Read Committed Snapshot Isolation (RCSI) is a database option that changes the implementation of READ COMMITTED.

It is not equivalent to transaction-level SNAPSHOT isolation.

Example:

```sql
SET TRANSACTION ISOLATION LEVEL SERIALIZABLE;

BEGIN TRANSACTION;

DECLARE @Exposure decimal(19, 4);

SELECT @Exposure = SUM(exposure)
FROM dbo.AccountExposure
WHERE customer_id = 1001;

IF @Exposure + 3000 <= 10000
BEGIN
    UPDATE dbo.AccountExposure
    SET exposure = exposure + 3000
    WHERE customer_id = 1001
      AND account_id = 2001;
END;

COMMIT TRANSACTION;
```

This illustrates a serializable transaction boundary. Production code must include appropriate indexes, error handling, retry policies and validation of every write path.

For a frequently updated financial invariant, an authoritative aggregate row with an atomic conditional update may be simpler and more efficient.

```sql
UPDATE dbo.CustomerExposure
SET exposure = exposure + @Amount
WHERE customer_id = @CustomerId
  AND exposure + @Amount <= credit_limit;

IF @@ROWCOUNT = 0
    THROW 50001, 'Exposure limit exceeded or customer missing', 1;
```

The exposure update and the associated financial operation must occur within the same transaction.

### **10.3 SQL Server Availability Groups**

Synchronous-commit mode coordinates transaction log hardening with synchronous secondaries under the applicable configuration.

It does not necessarily wait for every secondary to redo the transaction.

```plaintext
Primary commit
    → Log sent
    → Secondary log hardened
    → Acknowledgment
    → Secondary redo
    → Secondary read visibility
```

Inspect progress using:

```sql
SELECT
    database_id,
    is_local,
    synchronization_state_desc,
    last_hardened_lsn,
    last_redone_lsn,
    log_send_queue_size,
    redo_queue_size
FROM sys.dm_hadr_database_replica_states;
```

Do not treat SQL Server LSN values as ordinary byte counters or globally comparable timestamps.

A synchronous secondary may still be inappropriate for an immediate read-your-writes request if its redo progress is behind.

### **10.4 PostgreSQL**

PostgreSQL uses MVCC snapshots and supports:

- READ COMMITTED.
- REPEATABLE READ, based on snapshot isolation.
- SERIALIZABLE, implemented using SSI.

PostgreSQL treats READ UNCOMMITTED as READ COMMITTED.

Example:

```sql
BEGIN TRANSACTION ISOLATION LEVEL SERIALIZABLE;

SELECT SUM(exposure)
FROM account_exposure
WHERE customer_id = 1001;

UPDATE account_exposure
SET exposure = exposure + 3000
WHERE account_id = 2001;

COMMIT;
```

The application must be prepared to retry an entire transaction after a serialization failure, commonly identified by SQLSTATE `40001`.

It must not retry a non-idempotent external side effect merely because the database transaction was retried.

### **10.5 PostgreSQL replication visibility**

Relevant synchronous commit modes include:

| Mode           | Relevant acknowledgment behavior                              |
| -------------- | ------------------------------------------------------------- |
| `off`          | Does not wait for local WAL flush at commit                   |
| `local`        | Waits for local WAL durability, not remote acknowledgment     |
| `remote_write` | Waits for configured synchronous standby write acknowledgment |
| `on`           | Waits for configured synchronous standby WAL flush            |
| `remote_apply` | Waits for configured synchronous standby application          |

Remote behavior depends on synchronous replication being configured appropriately.

Inspect primary-side replication:

```sql
SELECT
    application_name,
    state,
    sent_lsn,
    write_lsn,
    flush_lsn,
    replay_lsn,
    sync_state
FROM pg_stat_replication;
```

On a standby:

```sql
SELECT
    pg_is_in_recovery(),
    pg_last_wal_receive_lsn(),
    pg_last_wal_replay_lsn();
```

For compatible WAL histories:

```sql
SELECT pg_wal_lsn_diff(
    '0/3000000'::pg_lsn,
    '0/2000000'::pg_lsn
);
```

The result is a WAL byte-position difference, not necessarily a direct measure of transaction count or customer-visible staleness.

### **10.6 MySQL InnoDB**

InnoDB supports transaction isolation through MVCC and locking.

Its default REPEATABLE READ behavior differs in important ways from PostgreSQL's snapshot isolation, especially when mixing consistent nonlocking reads with locking reads and writes.

Example:

```sql
START TRANSACTION;

SELECT exposure, credit_limit
FROM customer_exposure
WHERE customer_id = 1001
FOR UPDATE;

UPDATE customer_exposure
SET exposure = exposure + 3000
WHERE customer_id = 1001
  AND exposure + 3000 <= credit_limit;

COMMIT;
```

The authoritative row lock can serialize conflicting exposure changes.

Correctness still depends on all relevant writers using the same invariant-enforcement protocol.

### **10.7 MySQL GTID consistency tokens**

MySQL GTID sets can represent transaction execution history.

Conceptual replica eligibility:

```sql
SELECT GTID_SUBSET(
    @required_gtid_set,
    @@GLOBAL.gtid_executed
);
```

A bounded wait can use:

```sql
SELECT WAIT_FOR_EXECUTED_GTID_SET(
    @required_gtid_set,
    2
);
```

The application must interpret the result and handle timeouts and errors.

GTID sets are not interchangeable with scalar sequence numbers. Compatible topology, transaction identity and absence of divergent or errant history remain important.

MySQL Group Replication provides additional consistency settings, including modes that coordinate transactions before or after execution. Their precise behavior and performance trade-offs must be evaluated against the deployed version.

### **10.8 Redis**

A Redis primary can atomically execute commands and supported scripts.

However:

```plaintext
Client writes key
    → Primary acknowledges
    → Primary fails before sufficient replication
    → Replica promoted
    → Acknowledged key may be missing
```

The `WAIT` command can improve replication acknowledgment guarantees, but it does not turn ordinary Redis replication into a universally linearizable, lossless consensus system.

Do not rely on Redis alone as the authoritative registry for irreversible financial effects without a carefully validated durability and consistency design.

### **10.9 Cassandra**

Cassandra exposes tunable consistency levels such as:

```plaintext
ONE
LOCAL_ONE
QUORUM
LOCAL_QUORUM
ALL
```

It also supports lightweight transactions using Paxos-related coordination and serial consistency levels.

Example CQL:

```sql
INSERT INTO payment_registry (
    payment_id,
    payload_hash,
    status
)
VALUES (
    'PAY-001',
    'hash-example',
    'ACCEPTED'
)
IF NOT EXISTS;
```

This conditional operation is materially different from an ordinary eventually consistent write.

Its scope does not automatically make an external ledger transaction or settlement operation atomic with the registry insertion.

### **10.10 etcd**

etcd provides a replicated key-value store based on Raft.

Its default linearizable range-read behavior can coordinate with the leader to establish an appropriate committed state.

Serializable range reads can be served locally and may be stale.

A conceptual compare-and-swap transaction:

```plaintext
IF version(key) == expected_version
THEN put(key, new_value)
ELSE reject
```

This is useful for coordination and metadata ownership.

However, using etcd to issue a fencing token does not protect an external database unless the database or protected resource enforces that token.

### **10.11 Kafka**

Kafka provides ordering within a partition.

Producer idempotence and Kafka transactions can provide stronger guarantees within supported Kafka workflows.

For consumers:

```plaintext
read_committed
```

prevents reading aborted transactional records and respects the relevant transaction visibility boundaries.

Kafka exactly-once processing semantics do not automatically extend to arbitrary external database writes or payment gateways.

External effects require appropriate idempotency, transactional integration or reconciliation.

### **10.12 Azure Cosmos DB**

Azure Cosmos DB exposes five named consistency levels.

Strong

Linearizable read semantics within the supported configuration.

Bounded staleness

Limits permitted staleness according to configured bounds.

Session

Session-scoped consistency guarantees.

Consistent prefix

Preserves the appropriate ordered prefix of writes.

Eventual

Convergence without the stronger freshness and ordering guarantees.

Conceptual ordering of the five service-defined levels, not a quantitative performance or latency comparison.

Session tokens are particularly relevant when requests from one logical session are distributed across multiple application instances.

The token's scope and SDK behavior must be respected; it should not be treated as a universal global database timestamp.

### **10.13 Spanner and CockroachDB**

Google Spanner combines distributed replication, transactions and TrueTime clock uncertainty to provide external consistency for its supported transaction model.

A simplified commit-wait condition is:

\\[ TT.now().earliest > commitTimestamp \\]

Waiting until the assigned commit timestamp is definitely in the past helps preserve external real-time ordering.

CockroachDB uses distributed transactional storage, Raft replication and hybrid logical clocks, together with additional transaction and timestamp-management mechanisms.

Hybrid logical clocks alone do not establish strict serializability.

Both systems demonstrate that strong distributed transaction guarantees emerge from complete protocols, not from a single clock or replication feature.

## **11. Consistency verification and source-code investigation**

### **11.1 History-based verification**

A distributed system should be tested against its observable contract, not merely whether every component reports healthy.

A history recorder captures:

```json
{
  "operation_id": "op-42",
  "client": "client-7",
  "type": "read",
  "key": "account-version",
  "invocation": 105,
  "response": 109,
  "result": 15
}
```

The checker then asks whether a legal execution explains the observations.

### **11.2 Linearizability checking algorithm**

For a bounded single-register history:

```plaintext
Input:
    Completed operations
    Initial register value

Build:
    Real-time precedence constraints

Search:
    Select an operation whose predecessors
    have already been scheduled.

    If operation is a write:
        Update candidate register state.

    If operation is a read:
        Reject candidate if result differs
        from current candidate state.

    Continue until all operations are placed.

Return:
    A legal ordering, or no legal ordering.
```

This is a constrained state-space search.

### **11.3 Worked example**

Consider:

| Operation | Type  | Value | Invocation | Response |
| --------- | ----- | ----- | ---------- | -------- |
| A         | Write | 10    | 0          | 4        |
| B         | Read  | 0     | 1          | 2        |
| C         | Read  | 10    | 5          | 6        |

Initial value is zero.

A legal ordering is:

```plaintext
B → A → C
```

B overlaps A, so B may be placed before A.

C begins after A completes and must observe a state consistent with A's completed write.

Now change C's result to zero.

No legal ordering exists for this three-operation register history.

### **11.4 Unknown outcomes and incomplete histories**

Real distributed tests include operations whose responses are missing.

```plaintext
invoke write(100)
timeout
invoke read()
respond read(100)
```

The write might have taken effect.

A general-purpose linearizability checker must consider permitted completions or omission of pending operations according to the formal model.

Treating every timeout as a failed operation can incorrectly report violations.

Conversely, discarding all timed-out operations can conceal violations.

BankDDS v0.2 deliberately restricts its checker to completed operations. It does not resolve unknown outcomes in arbitrary histories.

### **11.5 Jepsen methodology**

Jepsen-style testing combines concurrent client workloads, controlled faults and history checking.

\#chatgpt-mermaid-\_r_bec\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bec\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bec\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bec\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bec\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bec\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bec\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bec\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bec\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bec\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bec\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bec\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bec\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bec\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bec\_ p{margin:0;}#chatgpt-mermaid-\_r_bec\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bec\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bec\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bec\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bec\_ .label text,#chatgpt-mermaid-\_r_bec\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bec\_ .node rect,#chatgpt-mermaid-\_r_bec\_ .node circle,#chatgpt-mermaid-\_r_bec\_ .node ellipse,#chatgpt-mermaid-\_r_bec\_ .node polygon,#chatgpt-mermaid-\_r_bec\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bec\_ .rough-node .label text,#chatgpt-mermaid-\_r_bec\_ .node .label text,#chatgpt-mermaid-\_r_bec\_ .image-shape .label,#chatgpt-mermaid-\_r_bec\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bec\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bec\_ .rough-node .label,#chatgpt-mermaid-\_r_bec\_ .node .label,#chatgpt-mermaid-\_r_bec\_ .image-shape .label,#chatgpt-mermaid-\_r_bec\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bec\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bec\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bec\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bec\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bec\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bec\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bec\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bec\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bec\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bec\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bec\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bec\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bec\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bec\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bec\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bec\_ .icon-shape,#chatgpt-mermaid-\_r_bec\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bec\_ .icon-shape p,#chatgpt-mermaid-\_r_bec\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bec\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bec\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bec\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bec\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bec\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bec\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bec\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bec\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bec\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bec\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bec\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bec\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bec\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bec\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bec\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bec\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bec\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bec\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bec\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bec\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bec\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bec\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bec\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bec\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bec\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bec\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bec\_ .node rect,#chatgpt-mermaid-\_r_bec\_ .node circle,#chatgpt-mermaid-\_r_bec\_ .node ellipse,#chatgpt-mermaid-\_r_bec\_ .node polygon,#chatgpt-mermaid-\_r_bec\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bec\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bec\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bec\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bec\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bec\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Workload generatorConcurrent clientsDistributed system undertestFault injectorOperation historyFault historyConsistency checkerLegal history orcounterexample

Typical fault scenarios include network partitions, process pauses, restarts, leader changes and delayed messages.

The objective is to expose incorrect observable histories under realistic failure conditions.

Passing a finite test suite is evidence, not a mathematical proof of correctness for every possible execution.

### **11.6 Testing methods comparison**

| Method                   | Strength                                | Limitation                                      |
| ------------------------ | --------------------------------------- | ----------------------------------------------- |
| Unit tests               | Validate individual protocol rules      | Limited interaction coverage                    |
| Deterministic simulation | Reproducible failure sequences          | Model may omit real behavior                    |
| Property-based testing   | Broad generated inputs                  | Requires good properties and generators         |
| Model checking           | Exhaustive exploration within bounds    | State-space explosion                           |
| History checking         | Validates observed consistency          | Limited to recorded histories                   |
| Jepsen-style tests       | Real system behavior under faults       | Expensive and nondeterministic                  |
| Formal verification      | Strong evidence against a specification | Specification and implementation correspondence |

### **11.7 Source-code investigation map**

| Project     | Representative source area               | Investigation objective                       |
| ----------- | ---------------------------------------- | --------------------------------------------- |
| PostgreSQL  | `src/backend/storage/lmgr/predicate.c`   | SSI and predicate dependency tracking         |
| PostgreSQL  | `src/backend/utils/time/snapmgr.c`       | Snapshot management                           |
| PostgreSQL  | `src/backend/replication/syncrep.c`      | Synchronous acknowledgment                    |
| MySQL       | `storage/innobase/read/`                 | Read views                                    |
| MySQL       | `storage/innobase/lock/`                 | Transaction locking                           |
| MySQL       | `plugin/group_replication/`              | Group coordination and certification          |
| Cassandra   | `src/java/org/apache/cassandra/service/` | Request coordination                          |
| Cassandra   | `src/java/org/apache/cassandra/repair/`  | Anti-entropy repair                           |
| etcd        | Server and Raft integration              | Linearizable reads and committed state        |
| CockroachDB | `pkg/kv/`, `pkg/util/hlc/`               | Distributed transactions and clock management |
| Redis       | `src/replication.c`                      | Replication and acknowledgment                |

SQL Server's proprietary engine source is not generally available. Investigate its observable behavior through documentation, DMVs, execution plans, Extended Events and controlled experiments.

These are representative investigation paths, not findings from an upstream source-code checkout performed in this lesson.

## **12. Build from scratch — BankDDS v0.2**

### **12.1 Actual implementation deliverable**

**BankDDS v0.2 — Distributed Consistency Simulator**

Actual v0.1 package extended with new consistency modules.

Download complete BankDDS v0.2 package

Complete regression suite

# **27 / 27**

Actual test execution time

# **0.002 s**

Inherited tests

# **12 passed**

New consistency tests

# **15 passed**

Original simulator and test source preserved byte-for-byte

ZIP archive integrity verified

I opened the actual `bankdds_v01.zip` archive, inspected its simulator implementation, extracted the original files and extended them. The inherited simulator and test source were verified against the original archive using byte comparisons.

### **12.2 Package structure**

```plaintext
bankdds_v02/
├── simulator.py
├── test_simulator.py
├── consistency.py
├── test_consistency.py
├── README.md
├── README-v01.md
├── regression.txt
└── regression-v01.txt
```

| File                | Purpose                                             |
| ------------------- | --------------------------------------------------- |
| simulator.py        | Inherited deterministic network and clocks          |
| consistency.py      | Replicated register, versions, sessions and checker |
| test_simulator.py   | Original 12 tests                                   |
| test_consistency.py | New 15 tests                                        |
| regression.txt      | Actual complete test output                         |
| README.md           | Execution instructions and limitations              |

### **12.3 Internal implementation architecture**

### **12.4 Actual version representation**

The new implementation uses immutable version objects:

```python
from dataclasses import dataclass


@dataclass(frozen=True)
class Version:
    value: int
    vector: tuple

    def wire(self):
        return {
            "value": self.value,
            "vector": dict(self.vector)
        }

    @classmethod
    def parse(cls, x):
        return cls(
            x["value"],
            tuple(sorted(x["vector"].items()))
        )
```

The tuple representation permits versions to be stored in sets and compared without mutable dictionary state.

The register is deliberately restricted to integer values in this version.

### **12.5 Actual multi-value merge**

The implementation reuses the `precedes` function from BankDDS v0.1.

```python
from simulator import precedes


def merge(versions):
    unique = set(versions)

    return frozenset(
        v for v in unique
        if not any(
            precedes(
                dict(v.vector),
                dict(w.vector)
            )
            for w in unique
        )
    )
```

The merge retains versions that are not causally dominated by another version.

For \\(m\\) candidate versions with vectors containing up to \\(n\\) components, this straightforward implementation has approximately:

\\[ O(m^2n) \\]

comparison cost.

A production implementation would require more efficient metadata representation and conflict management.

### **12.6 Asynchronous replicated register**

```python
from consistency import Register

r = Register(["A", "B", "C"])

r.write("A", 100)

print({v.value for v in r.read("A")})
print({v.value for v in r.read("B")})

r.run()

print({v.value for v in r.read("B")})
```

Expected output:

```plaintext
{100}
{0}
{100}
```

The write initially modifies Replica A.

Replication is scheduled through the inherited network simulator.

Replica B remains stale until the scheduled message is delivered and merged.

This is intentional eventual-consistency behavior, not linearizable register behavior.

### **12.7 Concurrent writes and conflict preservation**

```python
from consistency import Register

r = Register(["A", "B", "C"])

r.write("A", 100)
r.write("B", 200)

r.run()

for node in ["A", "B", "C"]:
    print(
        node,
        sorted(v.value for v in r.read(node))
    )
```

Expected:

```plaintext
A [100, 200]
B [100, 200]
C [100, 200]
```

Both writes were created without observing the other.

Neither version dominates the other, so the merge preserves both.

Now resolve the conflict from Replica C:

```python
r.write("C", 150)
r.run()

for node in ["A", "B", "C"]:
    print(
        node,
        sorted(v.value for v in r.read(node))
    )
```

Expected:

```plaintext
A [150]
B [150]
C [150]
```

The new write includes the causal context known by Replica C.

This is an explicit register overwrite resolving concurrent versions, not an algorithm for reconciling financial amounts.

### **12.8 Actual session dependency enforcement**

The implementation maintains a vector context for each simulated replica and session.

```python
def covers(a, b):
    return all(
        a.get(k, 0) >= v
        for k, v in b.items()
    )
```

A session-aware read requires the selected replica to cover the session's previously observed context.

The actual read method:

```python
def read(self, n, session=None, mode="local"):
    self._online(n)

    if mode not in ("local", "session"):
        raise ValueError("mode")

    ctx = self.context[n]

    if mode == "session":
        if session is None:
            raise ValueError("session required")

        if not covers(
            ctx,
            self.sessions.get(session, {})
        ):
            raise Unavailable(
                "session dependency missing"
            )

        self.sessions[session] = dict(ctx)

    return self.state[n]
```

This provides a simple fail-closed session dependency mechanism for the simulated register.

It does not automatically wait for replication or route the request elsewhere.

### **12.9 Read-your-writes experiment**

```python
from consistency import Register, Unavailable

r = Register(["A", "B", "C"])

r.write(
    "A",
    100,
    session="customer-1"
)

try:
    r.read(
        "B",
        session="customer-1",
        mode="session"
    )
except Unavailable as error:
    print(error)

r.run()

result = r.read(
    "B",
    session="customer-1",
    mode="session"
)

print({v.value for v in result})
```

Expected output:

```plaintext
session dependency missing
{100}
```

The first read is rejected because Replica B does not yet satisfy the session context.

After replication, the same replica becomes eligible.

### **12.10 Partition and repair**

```python
r = Register(["A", "B", "C"])

r.net.partition("A", "B")

r.write("A", 500)
r.run()

print({v.value for v in r.read("B")})

r.net.heal("A", "B")

r.repair("A")
r.run()

print({v.value for v in r.read("B")})
```

Expected:

```plaintext
{0}
{500}
```

The implementation uses manual state dissemination through `repair()`.

It does not implement automatic anti-entropy scheduling, hinted handoff or durable retransmission.

### **12.11 Actual history recorder**

```python
@dataclass(frozen=True)
class Operation:
    kind: str
    value: int
    start: int
    end: int


class History:
    def __init__(self):
        self.operations = []

    def record(self, kind, value, start, end):
        op = Operation(
            kind,
            value,
            start,
            end
        )

        self.operations.append(op)
        return op
```

The recorder is explicit. Register operations are not automatically instrumented into a history.

This keeps the checker independent of the simulated storage implementation.

### **12.12 Actual bounded linearizability checker**

The following is the core search algorithm implemented in `consistency.py`.

```python
from functools import lru_cache


def linearizable(operations, initial=0, limit=12):
    ops = tuple(operations)
    n = len(ops)

    if n > limit:
        raise ValueError("history exceeds bound")

    if any(
        o.kind not in ("read", "write")
        or o.start >= o.end
        or type(o.value) is not int
        for o in ops
    ):
        raise ValueError("invalid operation")

    pred = [
        sum(
            1 << j
            for j, p in enumerate(ops)
            if p.end < o.start
        )
        for o in ops
    ]

    @lru_cache(None)
    def search(done, value):
        if done == (1 << n) - 1:
            return ()

        for i, o in enumerate(ops):
            bit = 1 << i

            if done & bit:
                continue

            if pred[i] & ~done:
                continue

            if o.kind == "read" and o.value != value:
                continue

            tail = search(
                done | bit,
                o.value if o.kind == "write" else value
            )

            if tail is not None:
                return (i,) + tail

        return None

    return search(0, initial)
```

The `done` bitmask records which operations have been placed in the candidate sequential history.

The `pred` bitmasks encode real-time precedence.

Memoization avoids repeating searches that reach the same completed-operation set and register value.

### **12.13 Checker usage**

```python
from consistency import History, linearizable

history = History()

history.record("write", 100, 0, 1)
history.record("read", 0, 2, 3)

result = linearizable(history.operations)

print(result)
```

Expected:

```plaintext
None
```

For a legal history:

```python
history = History()

history.record("write", 100, 0, 1)
history.record("read", 100, 2, 3)

print(linearizable(history.operations))
```

Expected:

```plaintext
(0, 1)
```

The returned tuple contains operation indices representing a legal linearization.

An empty history returns an empty tuple, which is a successful result. Callers should therefore test `result is not None`, rather than relying on ordinary truthiness.

### **12.14 Complexity and correctness boundaries**

The checker explores combinations of completed operations and possible register values.

For this restricted register, the number of distinct memoized states is bounded approximately by:

\\[ O(2^n(n+1)) \\]

because the current value is either the initial value or a value from one of the writes.

Each state may inspect up to \\(n\\) operations.

This remains exponential, which is why the default history limit is twelve operations.

The checker does not support:

- Pending operations.
- Unknown write outcomes.
- Multi-key transactions.
- Compare-and-swap.
- Multi-value read results.
- Automatic session program-order reconstruction.
- General distributed object specifications.

Use unique ordered event indices when recording invocation and response events. Equal endpoint times are treated as unordered by the implemented precedence rule.

## **13. Performance engineering and consistency observability**

### **13.1 Coordination latency**

Suppose a leader requires acknowledgments from two out of three remote participants.

Illustrative response times:

| Replica | Acknowledgment latency |
| ------- | ---------------------- |
| A       | 3 ms                   |
| B       | 8 ms                   |
| C       | 35 ms                  |

If the required two acknowledgments can come from any two of these replicas, the quorum latency contribution is approximately 8 ms.

Waiting for all three increases it to 35 ms.

For independent, identically distributed acknowledgment times with CDF \\(F(t)\\), the probability that at least \\(q\\) of \\(n\\) replicas respond by time \\(t\\) is:

\\[ P(T_q\le t)= \sum\_{k=q}^{n} \binom nk F(t)^k(1-F(t))^{n-k} \\]

Actual commit latency also includes local processing, logging, scheduling and protocol overhead.

### **13.2 Cross-region consistency cost**

Consider an illustrative deployment:

| Operation                        | Network coordination |
| -------------------------------- | -------------------- |
| Local stale-capable replica read | 1 ms                 |
| Local leader read                | 3 ms                 |
| Regional quorum operation        | 8 ms                 |
| Cross-region coordination        | 45 ms                |
| Two-round cross-region protocol  | 90 ms                |

0 ms25 ms50 ms75 ms100 msLocal replicaLeaderRegional quorumCross-regionTwo rounds

These are hypothetical values, not benchmark measurements.

The design objective is not to eliminate strong consistency. It is to place coordination at the correct business boundary.

### **13.3 Metadata overhead**

For an uncompressed vector containing one 64-bit counter per replica:

\\[ MetadataBytes=8N \\]

| Vector components | Counter bytes |
| ----------------- | ------------- |
| 3                 | 24            |
| 10                | 80            |
| 100               | 800           |
| 1,000             | 8,000         |

At 100,000 messages per second with 100-component vectors:

\\[ 100000\times800=80\text{ MB/s} \\]

This excludes replica identifiers, serialization overhead and message payloads.

Version metadata design can therefore materially affect storage, network and CPU costs.

### **13.4 Proposed consistency telemetry**

| Metric                                  | Type      | Purpose                              |
| --------------------------------------- | --------- | ------------------------------------ |
| `dds_replica_version_gap`               | Gauge     | Compatible scalar version lag        |
| `dds_replica_visibility_lag_seconds`    | Gauge     | Read visibility delay                |
| `dds_consistency_read_rejections_total` | Counter   | Unsatisfied consistency requirements |
| `dds_session_dependency_wait_seconds`   | Histogram | Session wait latency                 |
| `dds_session_regressions_total`         | Counter   | Monotonic-read violations            |
| `dds_conflicting_versions`              | Gauge     | Unresolved version conflicts         |
| `dds_read_repair_total`                 | Counter   | Read-driven repair activity          |
| `dds_anti_entropy_pending_bytes`        | Gauge     | Repair backlog                       |
| `dds_quorum_operation_duration_seconds` | Histogram | Coordination latency                 |
| `dds_consistency_probe_failures_total`  | Counter   | Failed correctness probes            |
| `dds_history_checker_violations_total`  | Counter   | Detected illegal histories           |

These are proposed telemetry contracts, not exporters implemented in BankDDS v0.2.

### **13.5 Prometheus examples**

Session consistency rejection rate:

```promql
sum by (service) (
  rate(dds_consistency_read_rejections_total[5m])
)
```

P99 quorum latency:

```promql
histogram_quantile(
  0.99,
  sum by (le, service) (
    rate(dds_quorum_operation_duration_seconds_bucket[5m])
  )
)
```

Persistent replica freshness violation:

```promql
dds_replica_visibility_lag_seconds > 5
```

Consistency probe violations:

```promql
increase(dds_consistency_probe_failures_total[10m]) > 0
```

A confirmed financial correctness violation should trigger incident handling independently of the ordinary availability error budget.

### **13.6 Proposed production dashboard**

### **Distributed consistency dashboard**

Illustrative data

Session consistency violations

# **0**

Replica visibility lag

# **2.4 s**

Quorum latency P99

# **18 ms**

Unresolved conflicts

# **12**

**Replica visibility lag**

Replica AReplica B

0 s2 s4 s6 s10:0010:0510:1010:1510:2010:25

All dashboard values are synthetic examples for a proposed Grafana dashboard.

## **14. Enterprise banking architecture and production runbooks**

### **14.1 Case study — Multi-region debit authorization**

A bank operates in two regions.

An account has SGD 1,000 available.

Both regions become isolated and independently authorize SGD 800 withdrawals.

```plaintext
Initial available balance: 1,000

Region A approves: 800
Region B approves: 800

Total authorized: 1,600
Remaining balance: -600
```

Eventual consistency cannot prevent this violation after the authorization decisions have already occurred.

### **14.2 Escrow-style allocation**

One alternative is to allocate spending rights in advance.

The invariant becomes:

\\[ \sum_i Rights_i\le AvailableFunds \\]

Each region may authorize only against its allocated rights.

This can preserve a global bound while allowing some operations to continue without synchronous cross-region coordination.

The rights-allocation protocol itself must prevent duplication, loss and unsafe transfer of rights.

### **14.3 Case study — Payment idempotency**

A payment request reaches Region A and commits.

The response is lost.

The client retries in Region B before asynchronous replication completes.

If the idempotency registry in Region B is stale, it may accept the same payment again.

A robust architecture requires an authoritative uniqueness decision.

```sql
CREATE TABLE payment_registry (
    payment_id varchar(100) PRIMARY KEY,
    payload_hash varchar(128) NOT NULL,
    status varchar(30) NOT NULL
);
```

The registry insertion and ledger effect should be atomic within the appropriate authoritative transaction boundary.

If the operation crosses independent services or external settlement systems, additional protocol and reconciliation mechanisms are required.

### **14.4 Case study — Payment status consistency**

Consider:

```plaintext
CREATED
    → AUTHORIZED
    → POSTED
    → SETTLED
```

A customer should not observe:

```plaintext
SETTLED → AUTHORIZED
```

unless the domain explicitly models a separate reversal or correction event.

A status model can use:

```plaintext
payment_id
workflow_version
workflow_state
authority_epoch
```

A subsequent state transition must satisfy the workflow specification and expected version.

A reversal should be represented as an explicit new business transition rather than silently restoring an older status.

### **14.5 Case study — Reporting and consistent snapshots**

A bank generates an end-of-day balance sheet using multiple databases.

If each database is read at an unrelated snapshot, the report may include a debit without its corresponding credit.

A correct reporting design may require:

- A coordinated business cutoff.
- Consistent snapshot or event-watermark contracts.
- Completion tracking for dependent data feeds.
- Immutable settlement and ledger evidence.
- Reconciliation before report publication.

A timestamp filter alone is not proof of a complete financial reporting boundary.

### **14.6 Consistency contract catalog**

| Banking capability     | Recommended contract direction         | Failure behavior                      |
| ---------------------- | -------------------------------------- | ------------------------------------- |
| Ledger posting         | Serializable authoritative transaction | Reject unsafe writes                  |
| Debit authorization    | Strong invariant enforcement           | Fail closed or use allocated rights   |
| Payment identity       | Atomic durable uniqueness              | Resolve unknown outcome               |
| Payment status         | Monotonic session observations         | Wait or route                         |
| Balance inquiry        | Strong or explicitly bounded freshness | Disclose stale status where permitted |
| Settlement integration | Durable identity and reconciliation    | Preserve unresolved outcome           |
| Regulatory reporting   | Consistent business snapshot           | Delay publication if incomplete       |
| Product catalog        | Eventual or bounded staleness          | Serve acceptable cached data          |
| Notifications          | Idempotent asynchronous processing     | Retry within policy                   |

These are architectural recommendations for an illustrative banking system, not institution-specific regulatory determinations.

### **14.7 Runbook — Suspected stale authoritative read**

| Step | Action                                                            |
| ---- | ----------------------------------------------------------------- |
| 1    | Identify the affected operation and required consistency contract |
| 2    | Preserve operation identity, trace and response evidence          |
| 3    | Verify actual database endpoint, role and authority epoch         |
| 4    | Compare required and applied replication progress                 |
| 5    | Verify compatible replication history                             |
| 6    | Restrict routing to eligible authoritative endpoints              |
| 7    | Reconcile affected financial operations                           |
| 8    | Validate consistency probes before restoring normal routing       |

Do not automatically promote a lagging replica to address a stale-read incident.

Promotion may introduce additional data-loss and split-brain risks.

### **14.8 Runbook — Conflicting replicated values**

First establish whether the conflict is permitted by the data type.

A multi-value register containing concurrent preferences may be functioning correctly.

Two independently committed financial postings using the same payment identity are a different class of incident.

Preserve all conflicting versions, payloads, authority evidence and transaction identities. Avoid destructive last-write-wins resolution for financial records.

Use an approved reconciliation procedure to determine valid business effects and any necessary compensating transactions.

### **14.9 Runbook — Consistency checker violation**

A checker counterexample should trigger:

```plaintext
Preserve history
    → Validate recorder correctness
    → Validate object specification
    → Verify clock and event ordering assumptions
    → Reproduce minimal counterexample
    → Correlate replication and authority events
    → Mitigate affected operation
    → Correct implementation
    → Repeat regression and fault tests
```

The counterexample is valuable evidence. Do not discard it merely because the cluster appears healthy afterward.

## **15. Controlled laboratories, regression results and architecture decisions**

### **15.1 Running the actual implementation**

```bash
unzip bankdds_v02.zip -d bankdds_v02

cd bankdds_v02

python3 -m unittest -v
```

Python 3.10 or later is recommended. No third-party packages are required.

### **15.2 Actual regression execution**

# **27 tests passed**

Actual execution · 0 failures · 0 errors

12 inherited

15 new

#### **New consistency tests**

test_stale

Stale read before replication and convergence afterward

PASS

test_conflict

Concurrent version preservation

PASS

test_resolution

Causally informed conflict resolution

PASS

test_ryw

Read-your-writes dependency enforcement

PASS

test_monotonic

Reject session regression

PASS

test_writes_follow_reads

Enforce preceding read dependencies

PASS

test_partition_repair

Manual repair after partition healing

PASS

test_reorder

Old message cannot replace dominating version

PASS

test_offline

Reject write to offline replica

PASS

test_merge_idempotent

Duplicate version merge

PASS

test_history_good

Accept legal sequential history

PASS

test_history_stale

Reject illegal stale-read history

PASS

test_history_overlap

Accept legal overlapping operations

PASS

test_bound

Reject oversized history

PASS

test_history_empty

Accept empty history

PASS

Actual terminal output:

```plaintext
----------------------------------------------------------------------
Ran 27 tests in 0.002s

OK
```

All twelve inherited simulator tests also passed.

The elapsed time measures the small local Python regression suite. It is not a distributed database throughput or latency benchmark.

### **15.3 Controlled laboratory catalog**

| Lab | Experiment                               | Execution status      |
| --- | ---------------------------------------- | --------------------- |
| 01  | Observe stale replica read               | Executed in tests     |
| 02  | Replication convergence                  | Executed in tests     |
| 03  | Concurrent version conflict              | Executed in tests     |
| 04  | Causal conflict resolution               | Executed in tests     |
| 05  | Read-your-writes                         | Executed in tests     |
| 06  | Monotonic reads                          | Executed in tests     |
| 07  | Writes-follow-reads                      | Executed in tests     |
| 08  | Network partition and repair             | Executed in tests     |
| 09  | Reordered replication messages           | Executed in tests     |
| 10  | Duplicate merge                          | Executed in tests     |
| 11  | Legal and illegal linearizable histories | Executed in tests     |
| 12  | SQL Server snapshot write skew           | Proposed native lab   |
| 13  | PostgreSQL SSI serialization failure     | Proposed native lab   |
| 14  | MySQL GTID-based replica eligibility     | Proposed native lab   |
| 15  | Cassandra tunable consistency            | Proposed native lab   |
| 16  | etcd linearizable versus local reads     | Proposed native lab   |
| 17  | Jepsen-style partition testing           | Proposed native lab   |
| 18  | Azure Cosmos DB session consistency      | Proposed cloud lab    |
| 19  | ABD quorum register implementation       | Future implementation |
| 20  | Distributed banking invariant validation | Future implementation |

### **15.4 PostgreSQL native laboratory**

Use an isolated disposable database.

```sql
CREATE TABLE exposure (
    account_id integer PRIMARY KEY,
    amount integer NOT NULL
);

INSERT INTO exposure VALUES
    (1, 3000),
    (2, 3000);
```

Open two sessions.

Session A:

```sql
BEGIN ISOLATION LEVEL REPEATABLE READ;

SELECT SUM(amount) FROM exposure;

UPDATE exposure
SET amount = amount + 3000
WHERE account_id = 1;
```

Session B, before A commits:

```sql
BEGIN ISOLATION LEVEL REPEATABLE READ;

SELECT SUM(amount) FROM exposure;

UPDATE exposure
SET amount = amount + 3000
WHERE account_id = 2;
```

Commit both transactions.

```sql
COMMIT;
```

Then inspect:

```sql
SELECT SUM(amount) FROM exposure;
```

The expected result under the intended write-skew schedule is 12,000.

Repeat from the original state using SERIALIZABLE isolation in both sessions. Under the corresponding conflicting execution, PostgreSQL should prevent the nonserializable outcome, potentially aborting a transaction with a serialization failure.

This laboratory was not executed against a live PostgreSQL instance in this lesson.

### **15.5 Production engineering decision matrix**

| Requirement                    | Preferred mechanism                                         | Avoid                                    |
| ------------------------------ | ----------------------------------------------------------- | ---------------------------------------- |
| Real-time register correctness | Linearizable protocol                                       | Uncoordinated stale reads                |
| Multi-row financial invariants | Serializable transaction or explicit invariant coordination | Assuming per-key atomicity is sufficient |
| Session freshness              | Consistency tokens                                          | Arbitrary replica routing                |
| Causal event processing        | Dependency tracking and ordered publication                 | Wall-clock ordering alone                |
| Concurrent metadata updates    | Version vectors or suitable CRDT                            | Unexamined LWW                           |
| Financial balance updates      | Authoritative ledger or allocated rights                    | Generic merge of balances                |
| Replica convergence            | Anti-entropy and repair                                     | Assuming reconnect guarantees repair     |
| Unknown write outcomes         | Durable identity and reconciliation                         | Blind retries with new identities        |
| Consistency validation         | History checking and invariant tests                        | Health checks alone                      |

### **15.6 Architecture decision records**

**ADR-DDS-005 — Explicit consistency contracts**

Define consistency requirements per operation rather than assigning one vague consistency label to an entire platform. Document transaction scope, real-time ordering, session guarantees, freshness and failure behavior.

**ADR-DDS-006 — Causal version metadata**

Use version vectors for the educational replicated register. Preserve concurrent versions rather than resolving conflicts through physical timestamps. Accept metadata overhead for clarity and correctness investigation.

**ADR-DDS-007 — Fail-closed session dependency checks**

Reject session-aware reads and writes when required causal context is missing. Production routing, bounded waiting and fallback remain future capabilities.

**ADR-DDS-008 — Bounded history verification**

Introduce a deterministic completed-history linearizability checker for single-register reads and writes. Return a legal witness ordering when possible and reject histories exceeding the configured bound.

**ADR-DDS-009 — Financial invariants override generic convergence**

Do not treat CRDT convergence, quorum intersection or eventual consistency as proof of financial correctness. Require explicit invariant-preserving protocols.

**ADR-DDS-010 — Separate repair from consensus**

Manual replica repair and causal version merging are appropriate for the current educational model. Strong replicated write authority will be implemented separately during the consensus milestone.

### **15.7 Technical debt register**

| ID       | Limitation                                            | Planned treatment                    |
| -------- | ----------------------------------------------------- | ------------------------------------ |
| DDS-TD15 | No consensus or leader election                       | Lesson 47                            |
| DDS-TD16 | No actual quorum read/write protocol                  | Consensus and replication milestones |
| DDS-TD17 | No durable version storage                            | Lessons 48 and 52                    |
| DDS-TD18 | Single integer register only                          | Distributed storage extension        |
| DDS-TD19 | No automatic history instrumentation                  | Future verification framework        |
| DDS-TD20 | No incomplete-history checking                        | Advanced consistency verification    |
| DDS-TD21 | No automatic session routing or waiting               | Distributed caching and routing      |
| DDS-TD22 | No automatic anti-entropy                             | Replication milestone                |
| DDS-TD23 | No multi-key causal delivery                          | Messaging and CDC                    |
| DDS-TD24 | Trusted static membership                             | Consensus and membership             |
| DDS-TD25 | Quadratic candidate-version merge                     | Metadata optimization                |
| DDS-TD26 | No comprehensive CRDT property testing                | Future hardening                     |
| DDS-TD27 | No real engine adapters                               | Integration capstone                 |
| DDS-TD28 | No durable financial invariant enforcement            | Distributed transactions             |
| DDS-TD29 | Limited validation of wire metadata and event indices | Implementation hardening             |

### **15.8 Implementation coverage**

| Capability                           | BankDDS v0.2 status                              |
| ------------------------------------ | ------------------------------------------------ |
| Inherited deterministic network      | Preserved and tested                             |
| Replicated multi-value register      | Implemented and tested                           |
| Version-vector dominance             | Implemented and tested through register behavior |
| Concurrent conflict preservation     | Implemented and tested                           |
| Asynchronous state dissemination     | Implemented and tested                           |
| Session context enforcement          | Implemented and tested                           |
| Manual repair                        | Implemented and tested                           |
| Explicit history recording           | Implemented and tested                           |
| Bounded linearizability checker      | Implemented and tested                           |
| Quorum consistency protocols         | Explained, not implemented                       |
| Full causal broadcast                | Explained, not implemented                       |
| Dotted version vectors               | Explained, not implemented                       |
| G-Counter and PN-Counter             | Educational examples, not package modules        |
| General-purpose history verification | Not implemented                                  |
| Native database fault testing        | Not executed                                     |

## **16. References, lesson summary and next milestone**

### **16.1 Foundational research papers**

| Paper                                                                                                                 | Contribution                   |
| --------------------------------------------------------------------------------------------------------------------- | ------------------------------ |
| Linearizability: A Correctness Condition for Concurrent Objects — Herlihy and Wing                                    | Formal linearizability         |
| How to Make a Multiprocessor Computer That Correctly Executes Multiprocess Programs — Lamport                         | Sequential consistency         |
| Time, Clocks, and the Ordering of Events in a Distributed System — Lamport                                            | Causal ordering                |
| Sharing Memory Robustly in Message-Passing Systems — Attiya, Bar-Noy and Dolev                                        | Atomic registers               |
| Session Guarantees for Weakly Consistent Replicated Data — Terry et al.                                               | Session consistency            |
| Dynamo: Amazon's Highly Available Key-value Store                                                                     | Quorums, versioning and repair |
| A Comprehensive Study of Convergent and Commutative Replicated Data Types — Shapiro et al.                            | CRDT foundations               |
| Coordination Avoidance in Database Systems — Bailis et al.                                                            | Invariant confluence           |
| Spanner: Google's Globally-Distributed Database                                                                       | External consistency           |
| Brewer's Conjecture and the Feasibility of Consistent, Available, Partition-Tolerant Web Services — Gilbert and Lynch | Formal CAP result              |

Selected reference links:

- [Lamport — Sequential Consistency](https://lamport.azurewebsites.net/pubs/multi.pdf?utm_source=chatgpt.com)
- [Lamport — Time, Clocks and Ordering](https://lamport.azurewebsites.net/pubs/time-clocks.pdf?utm_source=chatgpt.com)
- [Jepsen consistency model reference](https://jepsen.io/consistency?utm_source=chatgpt.com)
- [Google Spanner research](https://research.google/pubs/spanner-googles-globally-distributed-database/?utm_source=chatgpt.com)
- [Raft research paper](https://raft.github.io/raft.pdf?utm_source=chatgpt.com)

### **16.2 Official technology documentation**

| Technology      | Reference                                                                                                                                                                           |
| --------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| SQL Server      | [Transaction locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide?utm_source=chatgpt.com) |
| PostgreSQL      | [Transaction isolation](https://www.postgresql.org/docs/current/transaction-iso.html?utm_source=chatgpt.com)                                                                        |
| PostgreSQL      | [Replication configuration](https://www.postgresql.org/docs/current/runtime-config-replication.html?utm_source=chatgpt.com)                                                         |
| MySQL           | [MySQL 8.4 Reference Manual](https://dev.mysql.com/doc/refman/8.4/en/?utm_source=chatgpt.com)                                                                                       |
| Redis           | [Replication documentation](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/?utm_source=chatgpt.com)                                                      |
| Cassandra       | [Apache Cassandra documentation](https://cassandra.apache.org/doc/latest/?utm_source=chatgpt.com)                                                                                   |
| etcd            | [API guarantees](https://etcd.io/docs/v3.5/learning/api_guarantees/?utm_source=chatgpt.com)                                                                                         |
| Kafka           | [Apache Kafka documentation](https://kafka.apache.org/documentation/?utm_source=chatgpt.com)                                                                                        |
| Azure Cosmos DB | [Consistency levels](https://learn.microsoft.com/en-us/azure/cosmos-db/consistency-levels?utm_source=chatgpt.com)                                                                   |
| CockroachDB     | [Transaction layer](https://www.cockroachlabs.com/docs/stable/architecture/transaction-layer?utm_source=chatgpt.com)                                                                |
| Spanner         | [External consistency](https://cloud.google.com/spanner/docs/true-time-external-consistency?utm_source=chatgpt.com)                                                                 |
| Jepsen          | [Jepsen source repository](https://github.com/jepsen-io/jepsen?utm_source=chatgpt.com)                                                                                              |

These are established reference entry points. I have not live-verified their current contents or checked out the upstream engine repositories during this lesson.

### **16.3 Recommended books**

**Designing Data-Intensive Applications** — particularly the chapters on replication, transactions, distributed-system problems, consistency and consensus.

**Distributed Systems** — formal consistency models, replica management and coordination.

**Database Internals** — distributed storage, failure detection, replication and consensus foundations.

### **16.4 Implementation disclosure**

The BankDDS v0.2 package is an actual working extension of the previous package, rather than a reconstruction based on the earlier lesson's description.

The implementation decisions made for this milestone were:

- Preserve the inherited simulator and tests unchanged.
- Use one integer multi-value register with static membership.
- Implement asynchronous state dissemination and manual repair.
- Enforce session dependencies by rejection instead of automatic waiting or routing.
- Restrict linearizability checking to completed single-register histories, with a default bound of twelve operations.

The implementation is single-threaded and in-memory. It has no real distributed processes, durable replica recovery, authenticated communication, consensus, quorum register protocol or transactional financial ledger. The inherited crash model retains memory. Session checks depend on trusted simulator context and are not a complete multi-object causal consistency protocol.

All 27 regression tests were actually executed successfully. Archive integrity and inherited-source preservation were verified. Native SQL Server, PostgreSQL, MySQL, Cassandra, etcd, Azure and Jepsen laboratories were not executed.

The mathematical examples, performance comparisons and dashboard values are illustrative.

### **16.5 Key engineering principles**

The most important conclusions from Lesson 46 are:

**Consistency is an observable contract, not a replication setting.**

Linearizability preserves real-time operation ordering. Serializability protects transaction execution semantics. Strict serializability combines transaction serialization with real-time precedence.

Causal consistency preserves dependencies without requiring one universal order for unrelated events. Session guarantees provide useful client-scoped consistency.

Quorum intersection is a mathematical building block, not proof of a complete correct protocol.

Version vectors detect concurrent updates. CRDTs provide convergence under defined conditions. Neither automatically preserves banking invariants.

Strong financial correctness requires explicit coordination, transactional authority or a carefully designed invariant-preserving alternative.

### **16.6 Curriculum progress**

# **44.2%**

46 completed · 58 remaining

Phase 01 — Database Performance Engineering

20/20

Phase 02 — Advanced Database Internals Engineering

12/12

Phase 03 — Database Reliability Engineering

12/12

Phase 04 — Distributed Data Systems & Architecture

2/14

Phase 05 — Application & System Performance Engineering

0/16

Phase 06 — Cloud Data Platform Engineering

0/10

Phase 07 — Financial & Banking Data Engineering

0/12

Phase 08 — Advanced Performance Engineering Masterclass

0/8

Curriculum coverage, not independently assessed mastery.

### **16.7 Phase 04 roadmap**

| Lesson | Topic                                | BankDDS | Status   |
| ------ | ------------------------------------ | ------- | -------- |
| 45     | Distributed Systems Fundamentals     | v0.1    | Complete |
| 46     | Distributed Consistency Models       | v0.2    | Complete |
| 47     | Consensus Algorithms                 | v0.3    | Next     |
| 48     | Distributed Replication Architecture | v0.4    | Pending  |
| 49     | Distributed Transactions             | v0.5    | Pending  |
| 50     | Advanced Partitioning & Sharding     | v0.6    | Pending  |
| 51     | Distributed Query Optimizer          | v0.7    | Pending  |
| 52     | Distributed Storage Engine Internals | v0.8    | Pending  |
| 53     | Distributed Indexing Architecture    | v0.9    | Pending  |
| 54     | Event Sourcing & CQRS                | v0.10   | Pending  |
| 55     | Change Data Capture Engineering      | v0.11   | Pending  |
| 56     | Distributed Caching Architecture     | v0.12   | Pending  |
| 57     | Distributed Messaging Architecture   | v0.13   | Pending  |
| 58     | Distributed Data Platform Capstone   | v1.0    | Pending  |

## **Next lesson — Lesson 47: Consensus Algorithms**

Lesson 45 established communication and failure models.

Lesson 46 established the consistency contracts that distributed systems must satisfy.

Lesson 47 will investigate the algorithms that allow independent processes to agree on shared decisions despite partial failures.

The central transition is from **describing legal execution histories** to **engineering protocols that establish a common authoritative history**.

Start Lesson 47 — Consensus Algorithms.

Continue Phase 04 — Distributed Data Systems & Architecture with distributed agreement, consensus problem formulation, validity, agreement, integrity, termination, safety, liveness, crash-stop and crash-recovery models, Byzantine failures, synchronous and asynchronous systems, partial synchrony, FLP impossibility, failure detectors, quorum intersection, majority voting limitations, distributed leader election, split-brain prevention, fencing tokens, epochs, terms, ballots, proposals, acceptors, learners, Basic Paxos, Multi-Paxos, Raft consensus, Raft leader election, randomized election timeouts, RequestVote, AppendEntries, log matching, leader completeness, election safety, state-machine safety, commit index, last applied index, current-term commitment rules, conflicting log reconciliation, durable term and vote state, replicated state machines, linearizable reads, ReadIndex, leader leases, membership changes, joint consensus, learners, log compaction, snapshots, InstallSnapshot, Zab, Viewstamped Replication, Byzantine fault tolerance fundamentals, PBFT, quorum mathematics, consensus latency, throughput, batching, pipelining, slow followers, network partitions, leader crashes, stale leaders, recovery and reconfiguration.

Compare etcd, ZooKeeper, Consul, CockroachDB, TiKV, Kafka KRaft, MySQL Group Replication, SQL Server Availability Groups and PostgreSQL with external consensus-based orchestration. Distinguish consensus from replication, distributed locking, atomic registers and distributed transaction commit.

Implement BankDDS v0.2 to v0.3 based on the actual previous package. Preserve inherited functionality and extend the deterministic simulator with an educational Raft consensus implementation, terms, voting, leader election, replicated logs, conflict repair, majority commitment, deterministic state-machine application, stale-leader rejection, explicit persistence assumptions, safety invariant checks and controlled failure scenarios. Add executable tests and run the complete regression suite. Clearly distinguish implemented protocol features from proposed production capabilities.

Include mathematical models, internal architecture diagrams, message-sequence diagrams, source-code investigation, executable Python and C# examples, enterprise banking scenarios, financial write-authority guarantees, production runbooks, controlled laboratories, engineering decision matrices, technical debt and architecture decision records.

Follow our established 16-section learning standard. Distinguish actual measurements from illustrative examples. No knowledge assessment. Maximum 5,000 lines.

Start Lesson 47&#x20;

**Lesson 46 deliverable:** Download BankDDS v0.2 — complete implementation, inherited modules and regression evidence.
